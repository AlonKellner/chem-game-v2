#!/usr/bin/env python3
"""Main's own checks spaced out until 2027-01-03T11:00Z (Stage 1885, docs/TDD_1885_MAIN_SPACED.md; the Judge, 2027-01-02).

None is dropped: a tip not run is covered by the next run, which is of the newest main. Until UNTIL main's full run begins no sooner than 2 h after the last
one began, and its walks 8 h; main's verification keeps to 2 h by itself (tools/ci.py recheck_due). What landed since the last full run touching KERNEL has it
run at once, and the verification too. From UNTIL to BACK, the Mac offline, one of each on the newest main. From BACK on all is as before this stage.

A run that is not to go cancels itself: main's readers know a cancelled run for one that a newer covers, and one that ended well would clear a red. GitHub
not answering, or the cancel refused: it goes, as before.

  main_spacing.py gate main|smooth EVENT SHA [BEFORE]   # in the workflow: go=true on stdout, or the run cancelled; BEFORE: main before this push
  main_spacing.py --self-test
"""
import calendar
import json
import os
import subprocess
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import ci  # noqa: E402

iso = lambda s: calendar.timegm(time.strptime(s, "%Y-%m-%dT%H:%M:%SZ"))
UNTIL, BACK = iso("2027-01-03T11:00:00Z"), iso("2027-01-03T21:00:00Z")
EVERY_S = {"main": 2 * 3600, "smooth": 8 * 3600}
BUILD = {"main": "main (full) / build-linux", "smooth": "build"}  # (the job that says a run began)
KERNEL = ("native/core/", "native/game/shader/")
RUNS_READ = 15
ALIVE_S = 300  # a run that asked to be cancelled and still goes after so long runs its checks


def api_get(path):
    return json.loads(ci.gh("api", f"repos/{ci.repo()}/{path}"))


def files_between(a, b):
    """The files that differ from A to B; None where that cannot be told."""
    r = subprocess.run(["git", "diff", "--name-only", "--no-renames", a, b], cwd=ci.ROOT, capture_output=True, text=True)
    return r.stdout.splitlines() if r.returncode == 0 else None


def kernel(a, b, files=files_between):
    """Whether what came between A and B touches the kernel or the optics' shaders; so too where it cannot be told."""
    got = files(a, b)
    return got is None or any(f.startswith(KERNEL) for f in got)


def began(kind, api, own):
    """(when, sha) of the newest run of KIND but OWN whose build has a runner or had one; None where none of the newest has."""
    for r in api(f"actions/workflows/{kind}.yml/runs?branch=main&per_page={RUNS_READ}").get("workflow_runs", []):
        if str(r["id"]) == str(own):
            continue
        for j in api(f"actions/runs/{r['id']}/jobs?filter=latest&per_page=100").get("jobs", []):
            if j["name"] == BUILD[kind] and j.get("started_at") and (j["status"] == "in_progress" or j.get("conclusion") in ("success", "failure")):
                return iso(j["started_at"]), r["head_sha"]
    return None


def due(kind, event, sha, last, now, files=files_between):
    """(whether the run of KIND on SHA goes, why). LAST: began()'s."""
    if now >= BACK:
        return event != "schedule" or kind != "main", "the spacing is over"
    if event == "workflow_dispatch":
        return True, "asked for"
    if now >= UNTIL:
        if last and last[0] >= UNTIL and last[1] == sha:
            return False, "this main has had its run of today"
        return True, "the Mac is offline: one on the newest main"
    if last is None:
        return True, "none began lately"
    if last[1] == sha:
        return False, "this very main was run"
    if kind == "main" and kernel(last[1], sha, files):
        return True, "the kernel or a shader changed since the last run"
    left = last[0] + EVERY_S[kind] - now
    return left <= 0, f"the last began {(now - last[0]) / 60:.0f} min ago" + (f": the next in {left / 60:.0f} min covers this main" if left > 0 else "")


def others(event, sha, before, api, now, files=files_between):
    """The workflows main's own run starts: the verification at once after a land that touches the kernel; while the Mac is offline the walks and the
    verification, once."""
    if event == "push" and now < UNTIL and before and kernel(before, sha, files):
        return ["verify-main.yml"]
    if event != "schedule" or not UNTIL <= now < BACK:
        return []
    return [w for w in ("verify-main.yml", "smooth.yml")
            if not any(iso(r["created_at"]) >= UNTIL for r in api(f"actions/workflows/{w}/runs?branch=main&per_page=5").get("workflow_runs", []))]


def gate(kind, event, sha, before="", api=api_get, gh=ci.gh, now=None, sleep=time.sleep):
    now, own = time.time() if now is None else now, os.environ.get("GITHUB_RUN_ID", "")
    say = lambda s: print(f"main_spacing: {s}", file=sys.stderr)
    try:
        for w in others(event, sha, before, api, now) if kind == "main" else ():
            say(f"{w} started")
            gh("workflow", "run", w, "--ref", "main", "-R", ci.repo())
    except Exception as e:
        say(f"not started: {str(e)[:200]}")
    try:
        go, why = due(kind, event, sha, began(kind, api, own), now)
        say(f"{'goes' if go else 'does not go'}: {why}")
        if not go:
            gh("run", "cancel", own, "-R", ci.repo())
            sleep(ALIVE_S)
            say("still here: it goes")
    except Exception as e:
        say(f"goes, as what ran before could not be read: {str(e)[:200]}")
    print("go=true")
    return 0


def self_test():
    import contextlib
    import io
    t0, H = UNTIL - 20 * 3600, 3600
    plain, deep = lambda a, b: ["native/game/src/ui.cpp"], lambda a, b: ["docs/a.md", "native/core/src/sim.cpp"]
    for what, args, files, want in (
            ("a land an hour after the last run", ("main", "push", "b", (t0 - H, "a"), t0), plain, False), ("two hours after", ("main", "push", "b", (t0 - 2 * H, "a"), t0), plain, True),
            ("a land of the kernel's", ("main", "push", "b", (t0 - 60, "a"), t0), deep, True), ("what came between not known", ("main", "push", "b", (t0 - 60, "a"), t0), lambda a, b: None, True),
            ("nothing landed since", ("main", "schedule", "a", (t0 - 9 * H, "a"), t0), plain, False), ("a tip no land follows", ("main", "schedule", "b", (t0 - 2 * H, "a"), t0), plain, True),
            ("no run known", ("main", "push", "b", None, t0), plain, True),
            ("the walks after seven hours", ("smooth", "schedule", "b", (t0 - 7 * H, "a"), t0), deep, False), ("after eight", ("smooth", "schedule", "b", (t0 - 8 * H, "a"), t0), plain, True),
            ("the walks asked for", ("smooth", "workflow_dispatch", "b", (t0 - 60, "a"), t0), plain, True),
            ("offline, this main run before it began", ("main", "schedule", "a", (UNTIL - 60, "a"), UNTIL + 60), plain, True), ("offline, run already", ("main", "schedule", "a", (UNTIL + 60, "a"), UNTIL + H), plain, False),
            ("offline, a land", ("main", "push", "b", (UNTIL + 60, "a"), UNTIL + H), plain, True), ("offline, the walks twice", ("smooth", "schedule", "a", (UNTIL + 60, "a"), UNTIL + H), plain, False),
            ("after it, a land", ("main", "push", "b", (BACK - 60, "a"), BACK), plain, True), ("after it, main's own clock", ("main", "schedule", "b", (BACK - 9 * H, "a"), BACK), plain, False),
            ("after it, the walks", ("smooth", "schedule", "a", (BACK - 60, "a"), BACK), plain, True)):
        assert due(*args, files=files)[0] is want, (what, due(*args, files=files))
    at = lambda s: time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime(s))
    job = lambda status, conclusion=None, name="main (full) / build-linux", when=t0: {"name": name, "status": status, "conclusion": conclusion, "started_at": at(when)}
    runs = {9: [job("in_progress")], 8: [job("queued")], 7: [job("completed", "cancelled")], 6: [job("completed", "skipped")], 5: [job("completed", "success", "main / spent"), job("completed", "failure", when=t0 - H)]}
    asked = []

    def api(p):
        asked.append(p)
        if "/jobs" in p:
            return {"jobs": runs[int(p.split("/")[2])]}
        return {"workflow_runs": [{"id": k, "head_sha": f"s{k}", "created_at": at(made.get(p.split("/")[2], t0))} for k in runs]}
    made = {}
    assert began("main", api, "9") == (t0 - H, "s5"), "one that waits, was cancelled or ran no build has not begun"
    assert began("main", api, "") == (t0, "s9")
    assert others("push", "b", "a", api, t0, deep) == ["verify-main.yml"] and others("push", "b", "a", api, t0, plain) == [] == others("schedule", "b", "", api, t0, deep)
    assert others("schedule", "b", "", api, UNTIL + 60) == ["verify-main.yml", "smooth.yml"] and others("schedule", "b", "", api, BACK) == []
    made["smooth.yml"] = UNTIL + 30
    assert others("schedule", "b", "", api, UNTIL + 60) == ["verify-main.yml"], "once"
    # the run that is not to go cancels itself; refused, or GitHub not answering, it goes
    done, slept = [], []

    def played(api_, gh, now):
        os.environ["GITHUB_RUN_ID"] = "9"
        with contextlib.redirect_stdout(io.StringIO()) as out, contextlib.redirect_stderr(io.StringIO()):
            gate("smooth", "schedule", "s1", api=api_, gh=gh, now=now, sleep=slept.append)
        return out.getvalue()
    runs.clear()
    runs[5] = [job("completed", "success", "build")]
    was = os.environ.get("GITHUB_RUN_ID")
    try:
        assert played(api, lambda *a: done.append(a), t0 + H) == "go=true\n" and done[0][:3] == ("run", "cancel", "9") and slept == [ALIVE_S]
        done.clear()
        assert played(api, lambda *a: done.append(a), t0 + 8 * H) == "go=true\n" and not done
        assert played(lambda p: 1 / 0, lambda *a: done.append(a), t0 + H) == "go=true\n" and not done
    finally:
        os.environ.pop("GITHUB_RUN_ID") if was is None else os.environ.update(GITHUB_RUN_ID=was)
    print("main_spacing: self-test ok")
    return 0


if __name__ == "__main__":
    a = sys.argv[1:]
    if a == ["--self-test"]:
        ci.no_github()
        sys.exit(self_test())
    if a[:1] == ["gate"] and len(a) in (4, 5) and a[1] in BUILD:
        sys.exit(gate(*a[1:]))
    print(__doc__)
    sys.exit(2)
