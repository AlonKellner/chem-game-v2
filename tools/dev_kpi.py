#!/usr/bin/env python3
"""(Stage 361) The dev cycle's waste as one number, the KPI: hours wasted per landed stage (docs/TDD_361_DEV_KPI.md).

    python3 -I tools/dev_kpi.py [--hours 72] [--until EPOCH] [--json FILE] [--record]   (make kpi)
    python3 -I tools/dev_kpi.py --trend                 the KPI's recorded history
    python3 -I tools/dev_kpi.py --self-test

Over a window (the last 72 hours), from what is logged already:

  KPI = (DELAY + CI + LOCAL) / the stages landed in the window      (hours; lower is better)

- DELAY, a landed stage's wait beyond what its tests need: from its branch's first queuing (the land queue's log) to
  its land (the train's log), less its floor, the tests' own minutes on the slowest shard of the train that landed it
  (CI's jobs). What is left is the build, the runners' waits, the shards' setting up, the train's making, trains that
  failed, the branch left out (by why: conflict, records, build, version) and the queue. Each is said apart.
- CI, runner-hours whose result bought nothing: runs cancelled, runs superseded (tools/ci.py's rule: a passed gate on a
  merge that never landed), and trains that failed (their every shard run again on the next train).
- LOCAL, hours this machine's runs waited for its slots (tools/slots.py's history), the train's own aside (in DELAY).

Each part is an hour of something: a stage waiting to land, a runner busy for nothing, a session waiting on this
machine. The user, 2026-12-09: "prioritize reducing CI resource usage waste and not just merge speed, both are
important": the three count alike. What is not in it (a session's own work, main's merges by hand) is said in the TDD.
"""
import argparse
import datetime
import json
import os
import re
import statistics
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)  # (python3 -I leaves the script's own directory out)


def cache_root():
    base = os.path.expanduser("~/Library/Caches") if sys.platform == "darwin" else (
        os.environ.get("XDG_CACHE_HOME") or os.path.expanduser("~/.cache"))
    return os.path.join(base, "chem-game-v2")


LINE = re.compile(r"^(\d\d)-(\d\d) (\d\d):(\d\d):(\d\d) train: (.*)$")
MADE = re.compile(r"the train ([0-9a-f]{9}) on (?:main's [0-9a-f]+|the train [0-9a-f]+ \(stacked\)): (.*)$")
VERDICT = re.compile(r"the train ([0-9a-f]{9}): CI (ok|failed) \S*?/runs/(\d+)")
LANDED = re.compile(r"landed ((?:stage-\d+(?:, )?)+): main at ([0-9a-f]{9})")
LEFT = re.compile(r"^(stage-\d+): (conflict|records|build|version) \(")
PUSHED = re.compile(r"([0-9a-f]{9}) pushed to land/train")
REASONS = ("conflict", "records", "build", "version")


def when(mo, d, h, mi, s, now):
    """A train log's local time (month-day, no year) as epoch: this year's, or last year's if that is in the future."""
    for year in (time.localtime(now).tm_year, time.localtime(now).tm_year - 1):
        t = time.mktime((year, int(mo), int(d), int(h), int(mi), int(s), 0, 0, -1))
        if t <= now + 86400:
            return t
    return t


def parse_train_log(lines, now):
    """The train log's trains ({sha: at, members, result, result_at, run}), lands ([(at, branches, sha)]) and branches
    left out ([(at, branch, why)])."""
    trains, landed, left = {}, [], []
    for line in lines:
        m = LINE.match(line.rstrip("\n"))
        if not m:
            continue
        at, text = when(*m.groups()[:5], now), m.group(6)
        if (x := MADE.match(text)):
            trains[x.group(1)] = {"at": at, "members": x.group(2).split(", "), "result": None, "result_at": None,
                                  "run": None}
        elif (x := VERDICT.match(text)):
            t = trains.setdefault(x.group(1), {"at": at, "members": [], "result": None, "result_at": None, "run": None})
            t.update(result=x.group(2), result_at=at, run=int(x.group(3)))
        elif (x := LANDED.match(text)):
            landed.append((at, x.group(1).split(", "), x.group(2)))
        elif (x := LEFT.match(text)):
            left.append((at, x.group(1), x.group(2)))
        elif (x := PUSHED.match(text)) and x.group(1) in trains:
            trains[x.group(1)]["pushed"] = at
    return trains, landed, left


def parse_queue_log(lines):
    """The land queue's log: [(at, {branches queued after the change})], in time's order."""
    out = []
    for line in lines:
        try:
            e = json.loads(line)
        except ValueError:
            continue
        out.append((e.get("at", 0), {a.split("@")[0] for a in e.get("after", [])}))
    return sorted(out, key=lambda x: x[0])


def stage_delay(b, landed_at, train_sha, queue, trains, left, floor_s):
    """One landed branch B's wait (seconds), by its parts: total (its first queuing to its land), floor (FLOOR_S), the
    times it was out of the queue by why, the trains it rode that failed, the rest (the queue, the trains' making,
    their CI beyond the floor). None where the queue's log never held it."""
    start = next((at for at, after in queue if b in after and at <= landed_at), None)
    if start is None:
        return None
    out, gone, last_back = {}, None, start
    for at, after in queue:
        if at < start or at > landed_at:
            continue
        if b not in after and gone is None and at < landed_at - 1:
            gone = at
        elif b in after and gone is not None:
            why = max((x for x in left if x[1] == b and last_back - 1 <= x[0] <= gone + 300), default=None)
            key = f"left out: {why[2]}" if why else "left out: by hand"
            out[key] = out.get(key, 0) + (at - gone)
            gone, last_back = None, at
    failed = sum(min(t["result_at"], landed_at) - t["at"] for t in trains.values()
                 if b in t["members"] and t["result"] == "failed" and t["result_at"] and start <= t["at"] <= landed_at)
    total = landed_at - start
    floor = min(floor_s, total)
    # the train that landed it: its making (merges, records, the estimate), its CI beyond the floor (the build, the
    # runners' waits, the shards' setting up, the slowest shard past the floor), its landing (the push)
    own = {}
    t = trains.get(train_sha)
    if t and start <= t["at"] <= landed_at:
        pushed = t.get("pushed") or t["at"]
        verdict = t.get("result_at") or landed_at
        own = {"train: making": max(0.0, pushed - t["at"]), "train: CI beyond the floor": max(0.0, verdict - pushed - floor),
               "train: landing": max(0.0, landed_at - verdict)}
    rest = max(0.0, total - floor - sum(out.values()) - failed - sum(own.values()))
    parts = {**out, "failed trains": failed, **own, "queue": rest}
    return {"branch": b, "start": start, "landed": landed_at, "train": train_sha, "total": total, "floor": floor,
            "waste": total - floor, "parts": parts}


def delays(queue, trains, landed, left, floor_of, since, until):
    """Every branch landed in [SINCE, UNTIL] with its wait (stage_delay); FLOOR_OF(train sha): its floor in seconds."""
    rows = []
    for at, branches, sha in landed:
        if not since <= at <= until:
            continue
        for b in branches:
            row = stage_delay(b, at, sha, queue, trains, left, floor_of(sha))
            if row:
                rows.append(row)
    return rows


def ci_waste(runs, use, minutes_of):
    """Runner-minutes by class: RUNS (completed, the window's), USE (ci.classify's), MINUTES_OF(run): its jobs' minutes.
    A train's run (land/train*) that failed is waste too: its shards all run again on the next train."""
    out = {"total": 0.0, "used": 0.0, "cancelled": 0.0, "superseded": 0.0, "failed train": 0.0, "open": 0.0}
    by_workflow = {}
    for r in runs:
        m = minutes_of(r)
        kind = use.get(r["id"], "used")
        if kind == "used" and (r.get("head_branch") or "").startswith("land/train") and r.get("conclusion") == "failure":
            kind = "failed train"
        out["total"] += m
        out[kind] = out.get(kind, 0.0) + m
        w = by_workflow.setdefault(r.get("name", "?"), {"minutes": 0.0, "waste": 0.0, "runs": 0})
        w["minutes"] += m
        w["runs"] += 1
        if kind in ("cancelled", "superseded", "failed train"):
            w["waste"] += m
    out["waste"] = out["cancelled"] + out["superseded"] + out["failed train"]
    return out, by_workflow


def local_waits(history, since, until):
    """Seconds this machine's runs waited for a slot in the window, by kind; the train's own aside (it is in DELAY)."""
    by_kind, total, refused = {}, 0.0, 0
    for h in history:
        if not since <= h.get("at", 0) <= until or h.get("worktree") == "train":
            continue
        w = float(h.get("wait_s") or 0)
        k = h.get("kind", "?") + (f" ({h['local']})" if h.get("local") else "")
        by_kind[k] = by_kind.get(k, 0.0) + w
        total += w
        refused += h.get("rc") == 75
    return total, by_kind, refused


def kpi(rows, ci_min, local_s):
    """The KPI and its parts, in hours: (DELAY + CI + LOCAL) per landed stage."""
    n = len(rows)
    delay_h = sum(r["waste"] for r in rows) / 3600
    ci_h = ci_min["waste"] / 60
    local_h = local_s / 3600
    return {"landed": n, "delay_h": round(delay_h, 2), "ci_h": round(ci_h, 2), "local_h": round(local_h, 2),
            "kpi": round((delay_h + ci_h + local_h) / n, 3) if n else None,
            "delay_per_stage_h": round(delay_h / n, 3) if n else None,
            "ci_per_stage_h": round(ci_h / n, 3) if n else None,
            "local_per_stage_h": round(local_h / n, 3) if n else None}


# ------------------------------------------------------------------ gathering (the logs, GitHub)

def covered_since(train_lines, queue, now):
    """The first moment every log covers: the train's log's first line and the queue's first change, whichever is later
    (a window reaching before them would count runs and waits for stages it cannot measure)."""
    first_train = next((when(*m.groups()[:5], now) for m in map(LINE.match, train_lines) if m), None)
    first_queue = queue[0][0] if queue else None
    known = [t for t in (first_train, first_queue) if t is not None]
    return max(known) if known else None


def gather(since, until, offline=False):
    import ci
    land = os.path.join(cache_root(), "land")
    train_lines = open(os.path.join(land, "train.log"), errors="replace").read().splitlines()
    trains, landed, left = parse_train_log(train_lines, until)
    queue = parse_queue_log(open(os.path.join(land, "queue.log"), errors="replace"))
    asked = since
    since = max(since, covered_since(train_lines, queue, until) or since)
    floors = {}

    def floor_of(sha):
        t = trains.get(sha)
        if not t or not t.get("run") or offline:
            return None
        if sha not in floors:
            try:
                floors[sha] = 60 * float((ci.run_cost_of(t["run"]).get("shards") or {}).get("max_min") or 0) or None
            except Exception:  # (GitHub down: said, the median floor taken)
                floors[sha] = None
        return floors[sha]
    known = []
    rows = delays(queue, trains, landed, left, lambda sha: floor_of(sha) or 0.0, since, until)
    for r in rows:
        f = floor_of(r["train"])
        if f:
            known.append(f)
    typical = statistics.median(known) if known else 0.0
    for r in rows:  # (a train whose run is not known: the median floor)
        if not floor_of(r["train"]):
            r["floor"] = min(typical, r["total"])
            r["waste"] = r["total"] - r["floor"]
            key = "train: CI beyond the floor" if "train: CI beyond the floor" in r["parts"] else "queue"
            r["parts"][key] = max(0.0, r["parts"][key] - r["floor"])
    ci_min, by_workflow = {"total": 0.0, "waste": 0.0, "cancelled": 0.0, "superseded": 0.0, "failed train": 0.0}, {}
    if not offline:
        day = time.strftime("%Y-%m-%d", time.gmtime(since - 86400))
        runs = [r for r in ci.runs_since(day) if r.get("status") == "completed"
                and since <= ci.iso_s(r["created_at"]) <= until]
        use = ci.classify(runs, ci.lands_since(day), ci.on_main_of())
        ci_min, by_workflow = ci_waste(runs, use, lambda r: sum(j[1] for j in ci.jobs_of(r)))
    history = []
    path = os.path.join(cache_root(), "slots", "history.jsonl")
    if os.path.exists(path):
        for line in open(path, errors="replace"):
            try:
                history.append(json.loads(line))
            except ValueError:
                pass
    local_s, local_by_kind, refused = local_waits(history, since, until)
    return {"since": since, "asked": asked, "until": until, "rows": rows, "ci": ci_min, "ci_by_workflow": by_workflow,
            "local_s": local_s, "local_by_kind": local_by_kind, "refused": refused,
            "kpi": kpi(rows, ci_min, local_s)}


def said(g):
    k, h = g["kpi"], lambda s: f"{s / 3600:.1f} h"
    span = (g["until"] - g["since"]) / 3600
    if g.get("asked", g["since"]) < g["since"] - 60:
        print(f"(the logs begin {time.strftime('%m-%d %H:%M', time.localtime(g['since']))}: the window is the "
              f"{span:.0f} h they cover, not the {(g['until'] - g['asked']) / 3600:.0f} h asked)")
    print(f"dev KPI over the last {span:.0f} h: {k['kpi'] if k['kpi'] is not None else '-'} h wasted per landed stage "
          f"({k['landed']} landed)")
    print(f"  delay {k['delay_h']:.1f} h ({k['delay_per_stage_h'] or 0:.2f} a stage) + CI {k['ci_h']:.1f} runner-h "
          f"({k['ci_per_stage_h'] or 0:.2f}) + local {k['local_h']:.1f} h ({k['local_per_stage_h'] or 0:.2f})")
    parts = {}
    for r in g["rows"]:
        for p, s in r["parts"].items():
            parts[p] = parts.get(p, 0.0) + s
    floor = sum(r["floor"] for r in g["rows"])
    total = sum(r["total"] for r in g["rows"])
    print(f"\n  delay: {h(total)} from queued to landed, {h(floor)} of it the tests' own (the floor); the rest by part:")
    for p, s in sorted(parts.items(), key=lambda kv: -kv[1]):
        if s > 0:
            print(f"    {p:28} {h(s):>8}")
    c = g["ci"]
    print(f"\n  CI: {c['total'] / 60:.1f} runner-h in all ({c['total'] / 60 / max(1, k['landed']):.1f} a landed stage, "
          f"used or not), {c['waste'] / 60:.1f} bought nothing: cancelled "
          f"{c['cancelled'] / 60:.1f}, superseded {c['superseded'] / 60:.1f}, failed trains {c['failed train'] / 60:.1f}")
    for name, w in sorted(g["ci_by_workflow"].items(), key=lambda kv: -kv[1]["waste"])[:6]:
        print(f"    {name:16} {w['runs']:4d} runs {w['minutes'] / 60:7.1f} runner-h, {w['waste'] / 60:6.1f} waste")
    print(f"\n  local: {h(g['local_s'])} waited for this machine's slots ({g['refused']} runs refused after a wait)")
    for k2, s in sorted(g["local_by_kind"].items(), key=lambda kv: -kv[1])[:6]:
        print(f"    {k2:28} {h(s):>8}")
    worst = sorted(g["rows"], key=lambda r: -r["waste"])[:8]
    if worst:
        print("\n  the stages that waited longest (waste, its largest part):")
        for r in worst:
            p, s = max(r["parts"].items(), key=lambda kv: kv[1])
            print(f"    {r['branch']:10} {h(r['waste']):>7}  ({p}: {h(s)})")


def history_path():
    return os.path.join(cache_root(), "kpi", "history.jsonl")


def trend():
    try:
        lines = [json.loads(l) for l in open(history_path())]
    except OSError:
        print("dev KPI: nothing recorded yet (make kpi records one)")
        return 0
    print(f"{'when':16} {'hours':>5} {'landed':>6} {'KPI':>6} {'delay':>6} {'CI':>6} {'local':>6}")
    for e in lines:
        k = e["kpi"]
        print(f"{time.strftime('%m-%d %H:%M', time.localtime(e['until'])):16} {e['hours']:5.0f} {k['landed']:6d} "
              f"{k['kpi'] if k['kpi'] is not None else '-':>6} {k['delay_per_stage_h'] or 0:6.2f} "
              f"{k['ci_per_stage_h'] or 0:6.2f} {k['local_per_stage_h'] or 0:6.2f}")
    return 0


# ------------------------------------------------------------------ self-test

def self_test():
    bad = []
    now = time.mktime((2026, 12, 9, 12, 0, 0, 0, 0, -1))
    T = lambda h, m=0: time.mktime((2026, 12, 9, h, m, 0, 0, 0, -1))
    log = [
        "12-09 08:00:00 train: the train aaaaaaaaa on main's 000000000: stage-1, stage-2",
        "12-09 08:00:01 train: stage-3: conflict (x.cpp): left out",
        "12-09 08:30:00 train: the train aaaaaaaaa: CI failed https://github.com/o/r/actions/runs/11",
        "12-09 08:31:00 train: the train bbbbbbbbb on main's 000000000: stage-1",
        "12-09 08:35:00 train: bbbbbbbbb pushed to land/train: CI's full gate runs on it",
        "12-09 09:00:00 train: the train bbbbbbbbb: CI ok https://github.com/o/r/actions/runs/12",
        "12-09 09:00:05 train: landed stage-1: main at bbbbbbbbb",
        "12-09 10:00:00 train: the train ccccccccc on main's bbbbbbbbb: stage-3",
        "12-09 10:20:00 train: the train ccccccccc: CI ok https://github.com/o/r/actions/runs/13",
        "12-09 10:20:05 train: landed stage-3: main at ccccccccc",
        "not a train line",
    ]
    trains, landed, left = parse_train_log(log, now)
    if trains["aaaaaaaaa"]["members"] != ["stage-1", "stage-2"] or trains["aaaaaaaaa"]["result"] != "failed" \
            or trains["bbbbbbbbb"]["run"] != 12 or landed[1] != (T(10, 20) + 5, ["stage-3"], "ccccccccc") \
            or left != [(T(8) + 1, "stage-3", "conflict")]:
        bad.append(f"the train log read wrong: {trains} {landed} {left}")
    if when("12", "31", "23", "00", "00", now) > now:
        bad.append("a date past now is last year's")
    q = [json.dumps({"at": a, "after": b}) for a, b in [
        (T(7, 50), ["stage-1@x"]), (T(7, 55), ["stage-1@x", "stage-2@y", "stage-3@z"]),
        (T(8), ["stage-1@x", "stage-2@y"]),          # stage-3 left out (a conflict)
        (T(9, 30), ["stage-2@y", "stage-3@z2"]),     # stage-1 landed; stage-3 queued again
        (T(10, 20), ["stage-2@y"])]] + ["{bad json"]
    queue = parse_queue_log(q)
    rows = delays(queue, trains, landed, left, lambda sha: 600.0, T(0), now)
    by = {r["branch"]: r for r in rows}
    s1 = by.get("stage-1")
    if not s1 or s1["total"] != T(9) + 5 - T(7, 50) or s1["floor"] != 600 or s1["parts"]["failed trains"] != 1800 \
            or s1["parts"]["train: making"] != 240 or s1["parts"]["train: CI beyond the floor"] != 25 * 60 - 600 \
            or s1["parts"]["train: landing"] != 5 \
            or abs(s1["parts"]["queue"] - (s1["total"] - 600 - 1800 - 240 - 900 - 5)) > 1e-6:
        bad.append(f"stage-1's wait: {s1}")
    s3 = by.get("stage-3")
    if not s3 or s3["parts"].get("left out: conflict") != T(9, 30) - T(8) or s3["parts"]["failed trains"] != 0:
        bad.append(f"stage-3's wait: {s3}")
    if "stage-2" in by:
        bad.append("a branch not landed counted")
    runs = [{"id": 1, "name": "stage", "conclusion": "success", "head_branch": "stage-1"},
            {"id": 2, "name": "stage", "conclusion": "cancelled", "head_branch": "stage-1"},
            {"id": 3, "name": "preland", "conclusion": "failure", "head_branch": "land/train"},
            {"id": 4, "name": "preland", "conclusion": "success", "head_branch": "land/train"}]
    use = {1: "used", 2: "cancelled", 3: "used", 4: "superseded"}
    c, w = ci_waste(runs, use, lambda r: {1: 10.0, 2: 5.0, 3: 100.0, 4: 60.0}[r["id"]])
    if (c["total"], c["waste"], c["failed train"], c["superseded"]) != (175.0, 165.0, 100.0, 60.0) \
            or w["preland"]["waste"] != 160.0:
        bad.append(f"CI's waste: {c} {w}")
    hist = [{"at": T(9), "wait_s": 100, "kind": "build", "worktree": "stage-1"},
            {"at": T(9), "wait_s": 50, "kind": "build", "worktree": "train"},
            {"at": T(9), "wait_s": 300, "kind": "test", "local": "only", "rc": 75, "worktree": "stage-2"},
            {"at": T(1) - 86400, "wait_s": 999, "kind": "build"}]
    total, by_kind, refused = local_waits(hist, T(0), now)
    if (total, refused, by_kind.get("test (only)")) != (400.0, 1, 300.0):
        bad.append(f"local waits: {total} {by_kind} {refused}")
    k = kpi(rows, c, total)
    want = (sum(r["waste"] for r in rows) / 3600 + 165 / 60 + 400 / 3600) / 2
    if k["landed"] != 2 or abs(k["kpi"] - want) > 1e-3:
        bad.append(f"the KPI: {k} (want {want:.3f})")
    if kpi([], c, 0)["kpi"] is not None:
        bad.append("no stage landed: no KPI")
    if covered_since(log, queue, now) != T(8):  # (the train log's first line, after the queue's first change)
        bad.append(f"the logs' cover: {covered_since(log, queue, now)}")
    print("dev_kpi --self-test:", "ok" if not bad else "; ".join(bad))
    return 1 if bad else 0


def main(argv):
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("--hours", type=float, default=72.0)
    p.add_argument("--until", type=float, default=None, help="the window's end (epoch; now)")
    p.add_argument("--json", help="the whole measure written here")
    p.add_argument("--record", action="store_true", help="appended to the KPI's history (--trend)")
    p.add_argument("--offline", action="store_true", help="the logs alone: no GitHub (no CI part, median floors 0)")
    p.add_argument("--trend", action="store_true")
    p.add_argument("--self-test", action="store_true")
    a = p.parse_args(argv)
    if a.self_test:
        return self_test()
    if a.trend:
        return trend()
    until = a.until or time.time()
    g = gather(until - a.hours * 3600, until, offline=a.offline)
    said(g)
    if a.json:
        json.dump(g, open(a.json, "w"), indent=1)
    if a.record:
        os.makedirs(os.path.dirname(history_path()), exist_ok=True)
        with open(history_path(), "a") as f:
            f.write(json.dumps({"at": int(time.time()), "since": g["since"], "until": g["until"],
                                "hours": round((g["until"] - g["since"]) / 3600, 1),
                                "kpi": g["kpi"], "ci": g["ci"], "local_s": g["local_s"],
                                "parts": {p: round(sum(r["parts"].get(p, 0) for r in g["rows"]) / 3600, 2)
                                          for p in sorted({p for r in g["rows"] for p in r["parts"]})}}) + "\n")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
