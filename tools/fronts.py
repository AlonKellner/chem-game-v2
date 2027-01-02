#!/usr/bin/env python3
"""(Stage 1963, docs/TDD_1963_NO_RUN_TAKES_THE_FOCUS.md; the user, 2027-01-02: "Something which runs tests opens godot windows which
steal the focus. There should be a guarding mechanism") Which Godot came to the front of this Mac that was not the person's own game.

macOS's own log says each application that comes to the front (launchservicesd, "SETFRONT: pid=") and each Godot that starts, by its program's
path. A Godot that came to the front is the person's where it runs now with a window and no script (tools/playing.py), was seen so while it
ran (note(), at every read of the error ledger), or began just after `make run` looked at its build (mark()). Any other took the focus: the
run of tools/slots.py that it began in is named, or none, and then it was started by hand.

  fronts.py [--minutes M]     # the last M (60) minutes: each theft a line; exit 1 where there is one, 2 where the log could not be read
  fronts.py --self-test

The error ledger reads it once an hour (tools/errors.py, focus_taken); what it found is kept in ~/Library/Caches/chem-game-v2/fronts.
"""
import calendar
import json
import os
import re
import subprocess
import sys
import tempfile
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import memory_cap  # noqa: E402
import playing  # noqa: E402

EVERY_S = 3600.0
MOST_S = 24 * 3600.0      # so far back at most
KEPT_S = 6 * 3600.0       # a theft is said for so long
MARK_S = 30.0             # from make run's look at its build to its game
SLACK_S = 2.0             # a run's own times are whole seconds
LOG = ('(process == "launchservicesd" AND eventMessage BEGINSWITH "SETFRONT: pid=") OR '
       '(processImagePath ENDSWITH[c] "/Godot" AND eventMessage CONTAINS "cfprefsd.daemon")')


def cache():
    return os.environ.get("FRONTS_DIR") or os.path.expanduser("~/Library/Caches/chem-game-v2/fronts")


def load(path, default):
    try:
        with open(path, encoding="utf-8") as f:
            return json.load(f)
    except (OSError, ValueError):
        return default


def save(name, what):
    os.makedirs(cache(), exist_ok=True)
    fd, tmp = tempfile.mkstemp(dir=cache())
    with os.fdopen(fd, "w") as f:
        json.dump(what, f)
    os.replace(tmp, os.path.join(cache(), name))


def mark(now=None):
    """`make run` (tools/play_ready.py): the game that starts next is the person's."""
    now = time.time() if now is None else now
    save("marks.json", [t for t in load(os.path.join(cache(), "marks.json"), []) if now - t < MOST_S] + [now])


def note(people=None, started=memory_cap.started, now=None):
    """The person's game, seen while it runs: {its pid: when it began}."""
    now = time.time() if now is None else now
    was = load(os.path.join(cache(), "people.json"), {})
    got = {p: s for p, s in was.items() if now - s < 7 * MOST_S}
    for pid, _ in playing.people() if people is None else people:
        if pid and (s := started(pid)) is not None:
            got[str(pid)] = s
    if got != was:
        save("people.json", got)
    return got


def at_of(stamp):
    """The log's "2027-01-02 13:22:31.959123+0000", as seconds."""
    m = re.match(r"(\d+-\d+-\d+ \d+:\d+:\d+)(\.\d+)?([+-])(\d\d)(\d\d)$", stamp)
    away = (int(m[4]) * 60 + int(m[5])) * 60 * (1 if m[3] == "+" else -1)
    return calendar.timegm(time.strptime(m[1], "%Y-%m-%d %H:%M:%S")) + float(m[2] or 0) - away


def read_log(lines):
    """([(at, pid)] of what came to the front, [(at, pid)] of the Godots that began), from the log's lines of JSON."""
    fronts, began = [], []
    for line in lines:
        try:
            d = json.loads(line)
            at, pid, what = at_of(d["timestamp"]), d["processID"], d["eventMessage"]
        except (ValueError, KeyError, TypeError):
            continue
        if m := re.match(r"SETFRONT: pid=(\d+) ", what):
            fronts.append((at, int(m[1])))
        elif os.path.basename(d.get("processImagePath") or "").lower() == "godot":
            began.append((at, pid))
    return sorted(fronts), sorted(began)


def run_of(at, runs):
    """The run of slots.py that a Godot which began AT was in: of those under way then, one that is known to run a Godot before one
    that is not, then the one begun last. RUNS: [(from, to, name, worktree, whether it runs a Godot)]."""
    in_ = [r for r in runs if r[0] - SLACK_S <= at <= r[1] + SLACK_S]
    return max(in_, key=lambda r: (r[4], r[0])) if in_ else None


def thefts(fronts, began, runs, people, marks):
    """[{at, pid, run, worktree}], one a Godot, of those that came to the front and are not the person's."""
    out, told = [], set()
    for at, pid in fronts:
        since = [b for b, p in began if p == pid and b <= at + SLACK_S]
        if not since or (pid, since[0]) in told:
            continue  # no Godot, or said already
        # (a pid's first line is its start; one used again is another, hours on)
        start = since[0]
        told.add((pid, start))
        if abs(people.get(str(pid), -1e9) - start) < 60 or any(0 <= start - t <= MARK_S for t in marks):
            continue
        run = run_of(start, runs)
        out.append({"at": at, "pid": pid, "run": run and run[2], "worktree": run and run[3]})
    return out


def runs_of(history, holders, now):
    """The runs of slots.py, over and under way."""
    godots = lambda h: h.get("kind") == "gpu" or "godot" in (h.get("peak_of") or "").lower()
    got = [(h["at"] + (h.get("wait_s") or 0), h["at"] + (h.get("wait_s") or 0) + h["run_s"], h.get("key") or "?", h.get("worktree") or "", godots(h))
           for h in history if h.get("at") and h.get("run_s")]
    return got + [(h["started"], now, h.get("name") or "?", h.get("worktree") or "", godots(h) or "until" in h) for h in holders if h.get("started")]


def read(since, now):
    """thefts() of this Mac, from SINCE to NOW."""
    import slots
    when = lambda t: time.strftime("%Y-%m-%d %H:%M:%S", time.localtime(t))
    # (a Godot that came to the front may have begun before: the person's, hours ago; it is known by note() or by its command)
    r = subprocess.run(["/usr/bin/log", "show", "--start", when(since), "--end", when(now + 1), "--style", "ndjson", "--predicate", LOG],
                       capture_output=True, text=True, timeout=120)
    if r.returncode != 0:
        raise OSError(f"log show: {r.stderr.strip()[:200]}")
    fronts, began = read_log(r.stdout.splitlines())
    holders = list(slots.Slots().holders()) + [h for h in [load(os.path.join(slots.state_dir(), "gpu.json"), None)] if h]
    marks = load(os.path.join(cache(), "marks.json"), [])
    return [t for t in thefts(fronts, began, runs_of(slots.history(), holders, now), note(now=now), marks) if t["at"] >= since]


def hourly(now, reads=read):
    """What the error ledger asks: the thefts of the last KEPT_S, the log read once an hour."""
    if sys.platform != "darwin":
        return []
    note(now=now)
    path = os.path.join(cache(), "fronts.json")
    was = load(path, {})
    if now - was.get("read_at", 0) >= EVERY_S:
        found = {(t["pid"], t["at"]): t for t in was.get("thefts", []) + reads(max(was.get("read_at", now - EVERY_S), now - MOST_S), now)}
        was = {"read_at": now, "thefts": [t for t in found.values() if now - t["at"] < KEPT_S]}
        save("fronts.json", was)
    return [t for t in was["thefts"] if now - t["at"] < KEPT_S]


def said(t):
    return (f"{time.strftime('%H:%M:%S', time.gmtime(t['at']))}Z pid {t['pid']}: "
            + (f"the run {t['run'][:80]!r} in {t['worktree'] or '?'}" if t["run"] else "in no run of tools/slots.py: started by hand"))


def self_test():
    line = lambda at, pid, what, path="/System/launchservicesd": json.dumps({"timestamp": at, "processID": pid, "eventMessage": what, "processImagePath": path})
    front = lambda at, pid: line(at, 386, f"SETFRONT: pid={pid} asn=0x-0x1 foreground=1 oldFrontPid=674")
    godot = lambda at, pid: line(at, pid, "activating connection: name=com.apple.cfprefsd.daemon", "/Applications/Godot.app/Contents/MacOS/Godot")
    day = lambda s: f"2027-01-02 {s}+0000"
    t = lambda s: at_of(day(s))
    assert at_of("2027-01-02 15:00:00.5+0200") == t("13:00:00.5"), "the log's own zone"
    # 2027-01-02: Pack's picture at 13:22:31 over the person's game; a quiet run beside it that took nothing; Music
    fronts, began = read_log(["", "{", godot(day("13:04:15.9"), 66650), front(day("13:04:16.5"), 66650), front(day("13:22:16.5"), 38980),
                              godot(day("13:22:25.0"), 40), godot(day("13:22:30.7"), 39368), front(day("13:22:31.9"), 39368), front(day("13:22:37.6"), 39368),
                              godot(day("13:40:00.0"), 50), front(day("13:40:01.0"), 50)])
    runs = runs_of([{"at": int(t("13:21:43.0")), "wait_s": 47.4, "run_s": 12.3, "key": "shot", "worktree": "stage-1940", "kind": "gpu"},
                    {"at": int(t("13:22:30.0")), "run_s": 9, "key": "pictures-stored", "worktree": "stage-7", "kind": "pictures"},
                    {"at": int(t("13:22:00.0")), "wait_s": 20, "run_s": 60, "key": "pass-cost", "worktree": "stage-1926"},
                    {"at": int(t("13:20:00.0")), "rc": 75, "run_s": 0, "key": "refused"}], [], t("13:45:00.0"))
    got = thefts(fronts, began, runs, {"66650": t("13:04:15.0")}, [])
    assert [(g["pid"], g["run"], g["worktree"]) for g in got] == [(39368, "shot", "stage-1940"), (50, None, None)], got
    assert "'shot' in stage-1940" in said(got[0]) and "by hand" in said(got[1])
    assert [g["pid"] for g in thefts(fronts, began, runs, {}, [t("13:04:10.0")])] == [39368, 50], "make run's own, by its mark"
    assert [g["pid"] for g in thefts(fronts, began, runs, {}, [])] == [66650, 39368, 50], "with neither it is told"
    assert [g["pid"] for g in thefts(fronts, began, runs, {"39368": 5.0, "66650": t("13:04:15.0")}, [])] == [39368, 50], "a pid used again is another"
    going = runs_of([], [{"started": t("13:39:58.0"), "name": "long", "worktree": "w"}], t("13:45:00.0"))
    assert thefts(fronts, began, going, {}, [])[-1]["run"] == "long", "a run still under way"
    was = os.environ.get("FRONTS_DIR")
    with tempfile.TemporaryDirectory() as d:
        os.environ["FRONTS_DIR"] = d
        try:
            now = t("13:45:00.0")
            mark(now)
            mark(now + 1)
            assert load(os.path.join(d, "marks.json"), []) == [now, now + 1]
            assert note([(7, "godot"), (0, "the flag")], {7: now - 5}.get, now) == {"7": now - 5}
            assert note([], None, now) == {"7": now - 5}, "kept once it has ended"
            if sys.platform == "darwin":
                asked = []
                reads = lambda a, b: asked.append((a, b)) or [dict(got[0], at=b - 10)]
                assert len(hourly(now, reads)) == 1 and len(hourly(now + 600, reads)) == 1 and asked == [(now - EVERY_S, now)], asked
                assert len(hourly(now + EVERY_S, reads)) == 2 and asked[1] == (now, now + EVERY_S), "once an hour, from where it stopped"
                assert hourly(now + 10 * EVERY_S, lambda a, b: []) == [], "gone KEPT_S after"
        finally:
            os.environ.pop("FRONTS_DIR")
            if was is not None:
                os.environ["FRONTS_DIR"] = was
    print("fronts: self-test ok")
    return 0


def main(argv):
    if argv[:1] == ["--self-test"]:
        return self_test()
    if sys.platform != "darwin":
        print("fronts: this Mac's log alone says it")
        return 0
    minutes = float(argv[1]) if argv[:1] == ["--minutes"] and len(argv) > 1 else 60.0
    now = time.time()
    try:
        found = read(now - minutes * 60, now)
    except (OSError, subprocess.SubprocessError) as e:
        print(f"fronts: not read: {e}", file=sys.stderr)
        return 2
    for t in found:
        print("!! the focus taken: " + said(t))
    print(f"fronts: the last {minutes:g} min: {len(found)} Godots that are not the person's came to the front")
    return 1 if found else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
