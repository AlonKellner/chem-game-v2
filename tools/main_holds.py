#!/usr/bin/env python3
"""(Stage 776, docs/TDD_776_HOLDS_ON_MAIN.md; the user, 2026-12-22: "reduce the amount of jobs which need to run per
stage and move them to be on main") The land's Mac-only holds, run on main after a land, not on each branch before it:

  - the short experiments' instructions held to data/pace.json (make pace-hold, about a minute; Stage 676), where the
    lands since main last held changed what an experiment costs (land.pace_moved);
  - the GPU carry record (make carry-gpu, some 3 min, no window shown; Stage 708), where they changed how a carried
    body is shown (land.carry_moved).

Each runs in a worktree of its own (.claude/worktrees/main-holds), under the machine's slots, one run at a time, the
newest tip of main taken (a land meanwhile: run once more on it). A hold that fails is the lands' since the tip that
last held: asked of the inbox as an ALARM (a fix-forward stage; a slower pace record is still the user's alone).

  main_holds.py run SHA     (verify_main.py merged starts it, in the background, after each land on the Mac)
  main_holds.py status
  main_holds.py --self-test

MAIN_HOLDS=0: none run.
"""
import fcntl
import json
import os
import re
import subprocess
import sys
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))


def cache_dir():
    base = os.path.expanduser("~/Library/Caches") if sys.platform == "darwin" else (
        os.environ.get("XDG_CACHE_HOME") or os.path.expanduser("~/.cache"))
    d = os.environ.get("MAIN_HOLDS_DIR") or os.path.join(base, "chem-game-v2", "verify")
    os.makedirs(d, exist_ok=True)
    return d


def path(name):
    return os.path.join(cache_dir(), name)


def read(name, default):
    try:
        return json.load(open(path(name)))
    except (OSError, ValueError):
        return default


def write(name, value):
    tmp = path(name) + ".tmp"
    json.dump(value, open(tmp, "w"), indent=1)
    os.replace(tmp, path(name))


def git(*args, cwd=None):
    return subprocess.run(["git", *args], cwd=cwd or ROOT, capture_output=True, text=True)


def primary():
    out = git("worktree", "list", "--porcelain").stdout
    return out.split("\n", 1)[0].split(" ", 1)[1] if out.startswith("worktree ") else ROOT


def lands_between(a, b):
    """The stages that landed on main after A up to B (their merges' subjects)."""
    subjects = git("log", "--first-parent", "--format=%s", f"{a}..{b}" if a else f"{b}^..{b}").stdout.splitlines()
    return [m.group(1) for s in subjects if (m := re.match(r"Merge Stage (\d+)", s))]


def needed(files):
    """The holds FILES can move: [(name, make target)]."""
    import land
    out = []
    if land.pace_moved(files):
        out.append(("pace", ["make", "-s", "pace-hold", "LOCAL=only", "REASON=main's holds after a land (Stage 776)"]))
    if land.carry_moved(files):
        out.append(("carry", ["make", "-s", "carry-gpu", "LOCAL=only", "REASON=main's holds after a land (Stage 776)"]))
    return out


def hold_once(sha, held, changed, run, tell, log):
    """The holds on SHA where the files changed since HELD (the tip that last held) can move them: the new state."""
    files = changed(held, sha)
    todo = needed(files)
    state = {"sha": sha, "at": int(time.time()), "ran": [n for n, _ in todo], "failed": []}
    for name, argv in todo:
        log(f"main_holds: {sha[:9]}: {name} ({' '.join(argv[2:3])})")
        if run(argv) != 0:
            state["failed"].append(name)
    if state["failed"]:
        stages = lands_between(held, sha)
        tell(f"ALARM: main's {', '.join(state['failed'])} hold failed at {sha[:9]}, after the lands of Stage "
             f"{', '.join(stages) or '?'} (since {str(held)[:9]} last held); its lines: {path('holds.log')}",
             "a fix-forward stage by the stage that moved it (a slower pace record only with the user's word)")
    else:
        state["held"] = sha
    return state


def run_holds(sha, run=None, tell=None, changed=None, log=print, tree=None):
    """One run at a time, on the newest tip asked for; then once more if a newer one came meanwhile."""
    if os.environ.get("MAIN_HOLDS", "1") == "0" or (sys.platform != "darwin" and run is None):
        return 0
    write("holds_next.json", {"sha": sha})
    lock = open(path("holds.lock"), "w")
    try:
        fcntl.flock(lock, fcntl.LOCK_EX | fcntl.LOCK_NB)
    except OSError:
        log(f"main_holds: a run goes on: {sha[:9]} is taken after it")
        return 0
    tree = tree or os.path.join(primary(), ".claude", "worktrees", "main-holds")
    if run is None:
        if not os.path.isdir(tree):
            git("worktree", "add", "--detach", tree, sha, cwd=primary())

        def run(argv):
            with open(path("holds.log"), "a") as f:
                return subprocess.run(argv, cwd=tree, stdout=f, stderr=subprocess.STDOUT).returncode
    changed = changed or (lambda a, b: git("diff", "--name-only", f"{a}..{b}" if a else f"{b}^..{b}").stdout.split())
    if tell is None:
        def tell(summary, question):
            subprocess.run([sys.executable, "-I", os.path.join(ROOT, "tools", "inbox.py"), "ask", "--kind", "question",
                            "--summary", summary, "--question", question], cwd=ROOT, capture_output=True)
    done = None
    while True:
        want = read("holds_next.json", {}).get("sha")
        if not want or want == done:
            return 0
        if tree and os.path.isdir(tree):
            git("checkout", "-q", "--detach", "--force", want, cwd=tree)
        state = read("holds.json", {})
        new = hold_once(want, state.get("held"), changed, run, tell, log)
        write("holds.json", {**state, **new, "held": new.get("held", state.get("held"))})
        done = want


def status():
    s = read("holds.json", {})
    print(f"main_holds: last run on {str(s.get('sha'))[:9]}: ran {', '.join(s.get('ran') or []) or 'none'}, "
          f"failed {', '.join(s.get('failed') or []) or 'none'}; held through {str(s.get('held'))[:9]}")
    return 0


def self_test():
    import tempfile
    d = tempfile.mkdtemp(prefix="main_holds.")
    os.environ["MAIN_HOLDS_DIR"] = d
    told, ran = [], []
    files = {"native/game/src/lab.cpp": True}
    rc = {"pace": 0, "carry": 0}

    def run(argv):
        name = "pace" if "pace-hold" in argv else "carry"
        ran.append(name)
        return rc[name]
    changed = lambda a, b: list(files)
    assert run_holds("s1", run=run, tell=lambda *a: told.append(a), changed=changed, log=lambda *a: None, tree="") == 0
    assert ran == ["pace"] and not told and read("holds.json", {})["held"] == "s1", (ran, told)
    rc["pace"] = 1
    run_holds("s2", run=run, tell=lambda *a: told.append(a), changed=changed, log=lambda *a: None, tree="")
    s = read("holds.json", {})
    assert s["failed"] == ["pace"] and s["held"] == "s1" and told and told[0][0].startswith("ALARM: main's pace hold"), (s, told)
    files.clear()
    files["tools/x.py"] = True
    ran.clear()
    run_holds("s3", run=run, tell=lambda *a: told.append(a), changed=changed, log=lambda *a: None, tree="")
    assert ran == [] and read("holds.json", {})["held"] == "s3", "nothing that moves a hold: held, none run"
    os.environ["MAIN_HOLDS"] = "0"
    assert run_holds("s4", run=lambda a: 1 / 0) == 0
    os.environ.pop("MAIN_HOLDS")
    print("main_holds: self-test ok")
    return 0


def main(argv):
    if argv[:1] == ["--self-test"]:
        return self_test()
    if argv[:1] == ["run"] and len(argv) > 1:
        return run_holds(argv[1])
    if argv[:1] == ["status"]:
        return status()
    print(__doc__)
    return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
