#!/usr/bin/env python3
"""The long experiments' cost held once a day (Stage 678, docs/TDD_678_WHAT_THE_BUDGET_LEAVES.md).

`make land` holds the short experiments' instructions (Stage 676, `make pace-hold`); the eleven of over 30 s and the parts of
those in parts are held here: on main's tip, once a day, when this Mac is quiet (no slot held or waited for), and after two
days whether it is or not. GitHub's runners count no instructions. A miss is put to the Inbox as an alarm with the stages
landed since the last that held (tools/alarms.py).

  pace_daily.py banner      # at every make (tools/train.py): starts a run where one is due
  pace_daily.py run         # now: main's tip built in a tree of its own, held (some ten minutes of four slots)
  pace_daily.py --self-test
"""
import fcntl
import json
import os
import re
import subprocess
import sys
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
EVERY_S = 20 * 3600     # (a day less what a quiet hour moves)
LATEST_S = 48 * 3600    # then whether the Mac is quiet or not
RETRY_S = 2 * 3600      # a run that came to nothing (a build that failed) is tried again
SLOTS = 4


def folder():
    base = os.path.expanduser("~/Library/Caches") if sys.platform == "darwin" else (
        os.environ.get("XDG_CACHE_HOME") or os.path.expanduser("~/.cache"))
    return os.environ.get("PACE_DAILY_DIR") or os.path.join(base, "chem-game-v2", "pace")


def state(new=None):
    """The last run's {at, sha, ok, said, held (the last sha that held), failed_at}; NEW: written."""
    path = os.path.join(folder(), "daily.json")
    if new is not None:
        os.makedirs(folder(), exist_ok=True)
        with open(path + ".tmp", "w") as f:
            json.dump(new, f, indent=1, sort_keys=True)
        os.replace(path + ".tmp", path)
        return new
    try:
        return json.load(open(path))
    except (OSError, ValueError):
        return {}


def due(s, tip, now, busy):
    """Whether a run is due at main's TIP: a newer main than the last run's, a day after it, the Mac quiet (BUSY() false)."""
    age = now - s.get("at", 0)
    if not tip or tip == s.get("sha") or age < EVERY_S or now - s.get("failed_at", 0) < RETRY_S:
        return False
    return age >= LATEST_S and bool(s.get("at")) or not busy()


def busy():
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    import slots
    s = slots.Slots()
    return bool(s.holders() or s.queue())


def git(*args, cwd=ROOT):
    return subprocess.run(["git", "-C", cwd, *args], capture_output=True, text=True)


def judged(code, out, s, sha, now):
    """The state after a hold of SHA that exited CODE and said OUT: held, dearer, or nothing said (tried again)."""
    ended = re.search(r"check_pace: (\d+) of (\d+) experiments' instructions held", out)
    if not ended or ended.group(1) == "0":
        return {**s, "failed_at": now, "why": out.strip()[-300:]}
    lines = [l.strip()[3:] for l in out.splitlines() if l.startswith("  !! pace:")]
    new = {"at": now, "sha": sha, "ok": code == 0, "said": lines, "held": sha if code == 0 else s.get("held", "")}
    if code != 0:
        new["since"] = s["since"] if s.get("ok") is False and s.get("since") else sha
    return new


def run():
    """Main's tip held in a tree of its own (kept, its build with it)."""
    os.makedirs(folder(), exist_ok=True)
    lock = open(os.path.join(folder(), "daily.lock"), "a")
    try:
        fcntl.flock(lock, fcntl.LOCK_EX | fcntl.LOCK_NB)
    except OSError:
        return 0
    s, tree, sha = state(), os.path.join(folder(), "tree"), git("rev-parse", "origin/main").stdout.strip()
    made = git("checkout", "-q", "--detach", "--force", sha, cwd=tree) if os.path.exists(os.path.join(tree, ".git")) else git(
        "worktree", "add", "-q", "--force", "--detach", tree, sha)
    env = dict(os.environ, LOCAL="only", REASON="the long experiments' instructions, once a day: this Mac alone counts them")
    if made.returncode == 0:
        built = subprocess.run(["make", "-s", "chem-tool"], cwd=tree, env=env, capture_output=True, text=True)
        if built.returncode == 0:
            r = subprocess.run([sys.executable, "-I", "tools/slots.py", "run", "--slots", str(SLOTS), "--kind", "test", "--name", "pace-daily",
                                "--", sys.executable, "-I", "tools/check_pace.py", "--hold", "native/build-core/chem_tool", "long"], cwd=tree,
                               env=env, capture_output=True, text=True)
            code, out = r.returncode, r.stdout + r.stderr
        else:
            code, out = 1, "the build: " + (built.stdout + built.stderr)
    else:
        code, out = 1, "the tree: " + made.stderr
    new = state(judged(code, out, s, sha, time.time()))
    print(out[-3000:])
    print(f"pace_daily: main at {sha[:9]}: " + ("held" if new.get("ok") and new.get("sha") == sha else "dearer" if new.get("sha") == sha
                                                else f"nothing held, tried again: {new.get('why')}"))
    return code


def banner():
    """At a make: a run started (its own process) where one is due."""
    if sys.platform != "darwin" or os.environ.get("CI"):
        return False
    s = state()
    if time.time() - s.get("at", 0) < EVERY_S:
        return False
    if not due(s, git("rev-parse", "origin/main").stdout.strip(), time.time(), busy):
        return False
    os.makedirs(folder(), exist_ok=True)
    with open(os.path.join(folder(), "daily.log"), "a") as log:
        subprocess.Popen(["nice", "-n", "10", sys.executable, "-I", os.path.abspath(__file__), "run"], cwd=ROOT, stdout=log, stderr=log,
                         stdin=subprocess.DEVNULL, start_new_session=True)
    return True


def stages_between(held, sha):
    """The stages landed after HELD up to SHA that changed the game or its data."""
    if not held:
        return []
    log = git("log", "--first-parent", "--format=%s", f"{held}..{sha}", "--", "native/core", "native/game", "native/tables", "data").stdout
    return [int(m.group(1)) for m in (re.match(r"Merge Stage (\d+)", l) for l in log.splitlines()) if m]


def alarm(s, owner_said, stages=None):
    """[(key, owner branches, summary, question)] as tools/alarms.py's, where the last run found an experiment dearer."""
    if s.get("ok") is not False:
        return []
    stages = stages_between(s.get("held"), s["sha"]) if stages is None else stages
    # (Stage 908) the newest six named, and the others said: request 555 named six of 32, read as all there were
    who = ", ".join(owner_said(n) for n in stages[:6]) + (f", or {len(stages) - 6} more landed since it held" if len(stages) > 6 else "") or "Dev (no run before it held: which stage made it dearer is to be found)"
    return [(f"pace:{s['since'][:12]}", [f"stage-{n}" for n in stages],
             f"ALARM: on main at {s['sha'][:9]} a long experiment costs over a quarter more than its record: {'; '.join(s['said'][:4])}"
             + (f" and {len(s['said']) - 4} more" if len(s["said"]) > 4 else "") + f". Last held at {s.get('held', '')[:9] or 'none'}. Owner: "
             + ("one of: " if len(stages) > 1 else "") + who + ".",
             "Tell the owner to make it cheaper (a new stage); a slower pace is the user's alone to accept.")]


def self_test():
    day, never = 86400, lambda: (_ for _ in ()).throw(AssertionError("asked"))
    s = {"at": 10 * day, "sha": "a", "ok": True, "held": "a"}
    assert not due(s, "b", 10 * day + 3600, never), "a day has not passed"
    assert not due(s, "a", 20 * day, never), "main where it was"
    assert due(s, "b", 11 * day, lambda: False) and not due(s, "b", 11 * day, lambda: True), "only when quiet"
    assert due(s, "b", 12 * day + 1, never), "two days: whether quiet or not"
    assert due({}, "b", 11 * day, lambda: False) and not due({}, "b", 11 * day, lambda: True)
    assert not due({**s, "failed_at": 11 * day - 60}, "b", 11 * day, never), "one that came to nothing: not at once"
    ok = "check_pace: 18 of 18 experiments' instructions held to data/pace.json: ok\n"
    bad = "  !! pace: ksp: work_all 9 G\n!! pace: rates: known, x\ncheck_pace: 18 of 18 experiments' instructions held to data/pace.json: 1 dearer\n"
    h = judged(0, ok, s, "b", 5)
    assert (h["ok"], h["held"], h["said"]) == (True, "b", []), h
    b = judged(1, bad, s, "b", 5)
    assert (b["ok"], b["held"], b["since"], b["said"]) == (False, "a", "b", ["pace: ksp: work_all 9 G"]), b
    c = judged(1, bad, b, "c", 6)
    assert (c["held"], c["since"]) == ("a", "b"), "the same slowdown: one alarm, the last that held kept"
    assert judged(1, "ninja: failed", s, "b", 5) == {**s, "failed_at": 5, "why": "ninja: failed"}
    said = lambda n: f"Stage {n}"
    assert alarm(h, said) == [] and alarm({}, said) == []
    got = alarm(c, said, [591, 645])
    assert got[0][0] == "pace:b" and got[0][1] == ["stage-591", "stage-645"] and "ksp" in got[0][2] and "one of: Stage 591" in got[0][2], got
    many = alarm(c, said, list(range(601, 609)))[0]  # (Stage 908) the six newest named are not all: said
    assert "Stage 606, or 2 more landed since it held" in many[2] and "607" not in many[2] and len(many[1]) == 8 and "more landed" not in got[0][2], many
    print("pace_daily: self-test ok")
    return 0


if __name__ == "__main__":
    a = sys.argv[1:]
    if a == ["--self-test"]:
        sys.exit(self_test())
    if a == ["run"]:
        sys.exit(run())
    if a == ["banner"]:
        sys.exit(0 if banner() in (True, False) else 1)
    print(__doc__)
    sys.exit(0 if a in (["--help"], ["-h"]) else 2)
