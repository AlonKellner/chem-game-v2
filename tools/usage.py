#!/usr/bin/env python3
"""The week's use of the plan, by session (Stage 709; the inbox, question 186; the user, 2026-12-22: the weekly limit
is shared and going over it costs money).

Every call a session makes re-reads its context, and the plan's weekly limit is shared by every session, so the use is
read from the sessions' own transcripts (~/.claude/projects/*/*.jsonl, and their subagents' beside them): each answer's
`message.usage`, counted once (by its message id and request id: a transcript repeats an answer split over several
lines). It is weighed as the API's list prices weigh it (Opus 5.5's: input 4, a cache write for an hour 8, for five
minutes 5, a cache read 0.20, output 20 dollars a million tokens): a relative measure of the use, not a bill.

A session is named by its status line (`make status WHO=`, tools/status.py) where one of the worktrees it worked in has
one, else by its transcript's id. The plan's own percent is the client's cached figure (~/.claude.json,
cachedUsageUtilization), said with its age and left out where it is older than the week. The forecast at the reset
(Saturday 01:00 UTC) goes on at the last 24 hours' pace.

  usage.py [--since ISO] [--top N]     # the week (from the last reset) by session, by day, and the forecast
  usage.py --self-test
"""
import collections
import datetime as dt
import glob
import json
import os
import sys

PRICES = {"inp": 4.0, "w1h": 8.0, "w5m": 5.0, "read": 0.20, "out": 20.0}  # dollars a million tokens (Opus 5.5's list)
RESET_WEEKDAY, RESET_HOUR = 5, 1  # Saturday, 01:00 UTC
PROJECTS = os.path.expanduser("~/.claude/projects")
CLIENT = os.path.expanduser("~/.claude.json")


def week_start(now):
    """The last reset at or before NOW (a UTC datetime)."""
    back = (now.weekday() - RESET_WEEKDAY) % 7
    start = (now - dt.timedelta(days=back)).replace(hour=RESET_HOUR, minute=0, second=0, microsecond=0)
    return start if start <= now else start - dt.timedelta(days=7)


def weight(c):
    return sum(c[k] * p for k, p in PRICES.items()) / 1e6


def session_of(path, root):
    """A transcript's session: its own id, or its parent's for a subagent's (<id>/subagents/agent-*.jsonl)."""
    rel = os.path.relpath(path, root).split(os.sep)
    return rel[1] if len(rel) >= 4 and rel[2] == "subagents" else os.path.splitext(rel[-1])[0]


def read(root, since):
    """{session: {"use": Counter, "hours": {"YYYY-MM-DDTHH": Counter}, "cwds": Counter, "subagents": n}} from ROOT's
    transcripts."""
    seen, out = set(), {}
    for path in glob.glob(os.path.join(root, "**", "*.jsonl"), recursive=True):
        s = session_of(path, root)
        one = out.setdefault(s, {"use": collections.Counter(), "hours": collections.defaultdict(collections.Counter),
                                 "cwds": collections.Counter(), "subagents": 0, "models": collections.Counter()})
        if "subagents" in path:
            one["subagents"] += 1
        try:
            lines = open(path, errors="replace")
        except OSError:
            continue
        with lines:
            for line in lines:
                if ('"customTitle"' in line or '"agentName"' in line) and "subagents" not in path:
                    try:
                        e = json.loads(line)
                        one["title"] = e.get("customTitle") or e.get("agentName") or one.get("title")
                    except ValueError:
                        pass
                if '"usage"' not in line:
                    continue
                try:
                    e = json.loads(line)
                except ValueError:
                    continue
                m, ts = e.get("message"), e.get("timestamp", "")
                if not isinstance(m, dict) or not isinstance(m.get("usage"), dict) or ts < since:
                    continue
                key = (m.get("id"), e.get("requestId"))
                if key in seen:
                    continue
                seen.add(key)
                u = m["usage"]
                cc = u.get("cache_creation") or {}
                c = collections.Counter(inp=u.get("input_tokens", 0) or 0, read=u.get("cache_read_input_tokens", 0) or 0,
                                        out=u.get("output_tokens", 0) or 0, calls=1,
                                        w1h=cc.get("ephemeral_1h_input_tokens", 0) if cc else u.get("cache_creation_input_tokens", 0) or 0,
                                        w5m=cc.get("ephemeral_5m_input_tokens", 0) if cc else 0)
                one["use"] += c
                one["hours"][ts[:13]] += c
                one["models"][m.get("model", "?")] += weight(c)
                if e.get("cwd"):
                    one["cwds"][e["cwd"]] += 1
    return {s: v for s, v in out.items() if v["use"]["calls"]}


def names(status_dir):
    """{worktree: who} from the sessions' status lines."""
    got = {}
    for f in glob.glob(os.path.join(status_dir, "*.json")):
        try:
            d = json.load(open(f))
        except (OSError, ValueError):
            continue
        if d.get("who") and d.get("worktree"):
            got[os.path.abspath(d["worktree"])] = d["who"]
    return got


def name_of(session, one, who):
    if one.get("title"):
        return one["title"]  # (the session's own name, as it was given: /rename)
    for cwd, _ in one["cwds"].most_common():
        if os.path.abspath(cwd) in who:
            return who[os.path.abspath(cwd)]
    return session[:8]


def plan(client, start):
    """(percent, its age in hours) from the client's cached figure, or None where it is older than the week."""
    try:
        u = json.load(open(client)).get("cachedUsageUtilization") or {}
        week = (u.get("utilization") or {}).get("seven_day") or {}
        at = dt.datetime.fromtimestamp(u["fetchedAtMs"] / 1000, dt.timezone.utc)
        pct = float(week["utilization_precise"] if week.get("utilization_precise") is not None else week["utilization"])
    except (OSError, ValueError, KeyError, TypeError):
        return None
    return (pct, (dt.datetime.now(dt.timezone.utc) - at).total_seconds() / 3600) if at >= start else None


def forecast(used, last_day, pct, hours_left):
    """The percent at the reset, the last 24 hours' pace kept: PCT now, scaled by what USED (the week's weight) bought."""
    if not pct or used <= 0:
        return None
    return pct + pct / used * last_day * hours_left / 24.0


def report(sessions, who, now, start, got_plan, top=20, say=print):
    total = sum((v["use"] for v in sessions.values()), collections.Counter())
    used = weight(total)
    day_ago = (now - dt.timedelta(hours=24)).strftime("%Y-%m-%dT%H")
    last_day = sum(weight(c) for v in sessions.values() for h, c in v["hours"].items() if h > day_ago)
    say(f"usage: the week from {start:%a %Y-%m-%d %H:%M} UTC: {total['calls']} calls, {used:.0f} (the API's dollars, "
        f"a relative measure), {total['read'] / 1e6:.0f}M tokens read from caches, {total['w1h'] / 1e6:.0f}M written")
    hours_left = (start + dt.timedelta(days=7) - now).total_seconds() / 3600
    if got_plan:
        pct, age = got_plan
        f = forecast(used, last_day, pct, hours_left)
        say(f"usage: the plan at {pct:.0f} % ({age:.1f} h ago); at the last day's pace {f:.0f} % at the reset, "
            f"{hours_left:.0f} h from now" + (" (OVER: past 100 %)" if f and f > 100 else ""))
    else:
        say(f"usage: the plan's percent not known this week (the client's cached figure is older); the reset in {hours_left:.0f} h")
    rows = sorted(sessions.items(), key=lambda kv: -weight(kv[1]["use"]))
    say("usage: by session (share of the week, calls, the last day's share):")
    for s, v in rows[:top]:
        w = weight(v["use"])
        day = sum(weight(c) for h, c in v["hours"].items() if h > day_ago)
        say(f"  {name_of(s, v, who):12s} {100 * w / max(used, 1e-9):5.1f} %  {v['use']['calls']:6d} calls  "
            f"{100 * day / max(last_day, 1e-9):5.1f} % of the last day" + (f"  ({v['subagents']} subagents)" if v["subagents"] else ""))
    days = collections.defaultdict(collections.Counter)
    for v in sessions.values():
        for h, c in v["hours"].items():
            days[h[:10]] += c
    say("usage: by day: " + ", ".join(f"{d[5:]} {weight(c):.0f}" for d, c in sorted(days.items())))
    return used


def self_test():
    import tempfile
    assert week_start(dt.datetime(2026, 12, 22, 9, 0)) == dt.datetime(2026, 12, 19, 1, 0)
    assert week_start(dt.datetime(2026, 12, 19, 0, 30)) == dt.datetime(2026, 12, 12, 1, 0)
    assert week_start(dt.datetime(2026, 12, 19, 1, 0)) == dt.datetime(2026, 12, 19, 1, 0)
    with tempfile.TemporaryDirectory() as d:
        root = os.path.join(d, "projects", "p")
        os.makedirs(os.path.join(root, "s1", "subagents"))

        def line(mid, rid, ts, cwd, **u):
            return json.dumps({"timestamp": ts, "requestId": rid, "cwd": cwd, "message": {"id": mid, "model": "m", "usage": u}}) + "\n"
        with open(os.path.join(root, "s1.jsonl"), "w") as f:
            f.write(line("a", "r1", "2026-12-20T10:00:00Z", "/w/one", input_tokens=10, cache_read_input_tokens=1000000, output_tokens=1000))
            f.write(line("a", "r1", "2026-12-20T10:00:01Z", "/w/one", input_tokens=10, cache_read_input_tokens=1000000, output_tokens=1000))
            f.write(line("b", "r2", "2026-12-10T10:00:00Z", "/w/one", output_tokens=999999))  # (before the week)
            f.write(json.dumps({"timestamp": "2026-12-20T11:00:00Z", "message": {"role": "user", "content": "x"}}) + "\n")
        with open(os.path.join(root, "s3.jsonl"), "w") as f:
            f.write(json.dumps({"type": "custom-title", "customTitle": "Inbox"}) + "\n")
            f.write(line("f", "r6", "2026-12-21T12:00:00Z", "/w/one", output_tokens=10))
        with open(os.path.join(root, "s1", "subagents", "agent-x.jsonl"), "w") as f:
            f.write(line("c", "r3", "2026-12-21T10:00:00Z", "/w/one", cache_creation={"ephemeral_1h_input_tokens": 1000000}))
        with open(os.path.join(root, "s2.jsonl"), "w") as f:
            f.write(line("e", "r5", "2026-12-21T12:00:00Z", "/w/two", cache_creation_input_tokens=500000))
        got = read(os.path.join(d, "projects"), "2026-12-19T01:00")
        assert sorted(got) == ["s1", "s2", "s3"], got
        assert name_of("s3", got["s3"], {"/w/one": "Dev"}) == "Inbox"  # (its own name before a worktree's)
        assert got["s1"]["use"]["calls"] == 2 and got["s1"]["subagents"] == 1, got["s1"]  # (a repeated answer once)
        assert abs(weight(got["s1"]["use"]) - (10 * 4 + 1e6 * 0.2 + 1000 * 20 + 1e6 * 8) / 1e6) < 1e-9
        assert got["s2"]["use"]["w1h"] == 500000  # (no split: an hour's write, as the client writes)
        status = os.path.join(d, "status")
        os.makedirs(status)
        json.dump({"worktree": "/w/one", "who": "Dev"}, open(os.path.join(status, "a.json"), "w"))
        who = names(status)
        assert name_of("s1", got["s1"], who) == "Dev" and name_of("s2xxxxxxxxx", got["s2"], who) == "s2xxxxxx"
        client = os.path.join(d, "client.json")
        start = dt.datetime(2026, 12, 19, 1, 0, tzinfo=dt.timezone.utc)
        fetched = dt.datetime(2026, 12, 21, 1, 0, tzinfo=dt.timezone.utc).timestamp() * 1000
        json.dump({"cachedUsageUtilization": {"fetchedAtMs": fetched, "utilization": {"seven_day": {"utilization": 40, "utilization_precise": 41.5}}}}, open(client, "w"))
        assert plan(client, start)[0] == 41.5 and plan(client, start + dt.timedelta(days=7)) is None
        assert plan(os.path.join(d, "none.json"), start) is None
        assert forecast(100.0, 50.0, 40.0, 24.0) == 60.0 and forecast(0.0, 1.0, 40.0, 24.0) is None
        lines = []
        report(got, who, dt.datetime(2026, 12, 22, 1, 0, tzinfo=dt.timezone.utc), start, (41.5, 1.0), say=lines.append)
        assert lines[0].startswith("usage: the week from Sat 2026-12-19 01:00 UTC: 4 calls") and "42 %" in lines[1] and "OVER" in lines[1], lines
        assert any(l.strip().startswith("Dev") for l in lines) and lines[-1].startswith("usage: by day: 12-20"), lines
    print("usage: self-test ok")
    return 0


def main(argv):
    if argv == ["--self-test"]:
        return self_test()
    if "--help" in argv or "-h" in argv:
        print(__doc__)
        return 0
    now = dt.datetime.now(dt.timezone.utc)
    start = week_start(now)
    since = argv[argv.index("--since") + 1] if "--since" in argv else start.strftime("%Y-%m-%dT%H:%M")
    top = int(argv[argv.index("--top") + 1]) if "--top" in argv else 20
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    import status
    report(read(PROJECTS, since), names(status.status_dir()), now, start, plan(CLIENT, start), top)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
