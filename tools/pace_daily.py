#!/usr/bin/env python3
"""The long experiments' cost held once a day (Stage 678, docs/TDD_678_WHAT_THE_BUDGET_LEAVES.md).

`make land` holds the short experiments' instructions (Stage 676, `make pace-hold`); the eleven of over 30 s and the parts of
those in parts are held here, and (Stage 1181) the four longest waits, by `verify --pace-out` as their records were made: on main's tip, once a day, when this Mac is quiet (no slot held or waited for), and after two
days whether it is or not. GitHub's runners count no instructions. A miss is put to the Inbox as an alarm with the stages
landed since the last that held (tools/alarms.py).

(Stage 910, docs/TDD_910_HELD_AFTER_A_LAND.md) Also after a land that changes the simulation (MOVERS), without waiting for the day:
when the Mac is quiet, MOVED_S after the last hold at the soonest, and MOVED_LATEST_S after that land whether it is quiet or not.
One found dearer with several lands to blame is held again at the middle one, the dearer experiments alone, until one is left.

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

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))  # (Stage 1586) python3 -I leaves the script's own directory out
import playing  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
EVERY_S = 20 * 3600     # (a day less what a quiet hour moves)
LATEST_S = 48 * 3600    # then whether the Mac is quiet or not
MOVED_S = 2 * 3600         # (Stage 910) a land changed the simulation: held no sooner than this after the last hold
MOVED_LATEST_S = 6 * 3600  # and this long after that land whether the Mac is quiet or not
MOVERS = ("native/core/src", "native/core/include", "native/tables", "native/game/src/lab*.cpp", "native/game/src/state_tables.cpp")
NARROW_MOST = 6            # holds at a middle land at most (2^6 lands)
NARROW_S = 90 * 60         # no further one is begun after this long
NARROW_WAIT_S = 2 * 3600   # the alarm waits for them this long at most (a run that died)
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


def due(s, tip, now, busy, moved=lambda: 0):
    """Whether a run is due at main's TIP: a newer main than the last run's, a day after it, the Mac quiet (BUSY() false);
    (Stage 910) or MOVED(), when the first land since that changed the simulation landed (0: none did)."""
    age = now - s.get("at", 0)
    if not tip or tip == s.get("sha") or age < MOVED_S or now - s.get("failed_at", 0) < RETRY_S:
        return False
    if age < EVERY_S:
        first = moved()
        return bool(first) and (now - first >= MOVED_LATEST_S or not busy())
    return age >= LATEST_S and bool(s.get("at")) or not busy()


def busy():
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    import slots
    s = slots.Slots()
    return bool(s.holders() or s.queue())


def git(*args, cwd=ROOT):
    return subprocess.run(["git", "-C", cwd, *args], capture_output=True, text=True)


def moved_at(sha, tip):
    """(Stage 910) When the first land after SHA up to TIP that changed what the simulation does was made; 0 with none."""
    log = git("log", "--first-parent", "--format=%ct", f"{sha}..{tip}", "--", *MOVERS).stdout.split() if sha else []
    return int(log[-1]) if log else 0


def narrowed(lands, dearer, now=time.time):
    """(Stage 910) The first of LANDS (oldest first; the last is known dearer, the one before the first held) that is dearer, by
    halves, and the ones still to blame: DEARER(land) True, False, or None where it cannot be told (halving ends there, and
    after NARROW_S by the clock NOW)."""
    began = now()
    for _ in range(NARROW_MOST):
        if len(lands) < 2 or now() - began >= NARROW_S:
            break
        mid = (len(lands) - 1) // 2
        got = dearer(lands[mid])
        if got is None:
            break
        lands = lands[:mid + 1] if got else lands[mid + 1:]
    return lands


def judged(code, out, s, sha, now):
    """The state after a hold of SHA that exited CODE and said OUT: held, dearer, or nothing said (tried again)."""
    ended = re.search(r"check_pace: (\d+) of (\d+) experiments' instructions held", out)
    if not ended or ended.group(1) == "0" or playing.WOKE in out:  # (Stage 1872) a game that slept beside it woke: whatever it said, not judged
        return {**s, "failed_at": now, "why": out.strip()[-300:]}
    lines = [l.strip()[3:] for l in out.splitlines() if l.startswith("  !! pace:")]
    new = {"at": now, "sha": sha, "ok": code == 0, "said": lines, "held": sha if code == 0 else s.get("held", "")}
    # (Stage 1501) the rows at the edge of their limit, as the last passing hold left them: an alarm on one names who left it there
    edge = re.search(r"^check_pace: edge (\{.*\})$", out, re.M)
    if code == 0 and edge:
        new["edge"] = json.loads(edge.group(1))
    elif code != 0 and s.get("edge"):
        new["edge"] = s["edge"]
    if code != 0:
        same = s.get("ok") is False and s.get("since")
        new["since"] = s["since"] if same else sha
        if same and s.get("blamed"):
            new["blamed"] = s["blamed"]  # (Stage 910: the same slowdown, found already)
    return new


def held_at(sha, ids):
    """(code, what it said) of IDS' instructions held at SHA, in a tree of its own (kept, its build with it)."""
    tree = os.path.join(folder(), "tree")
    made = git("checkout", "-q", "--detach", "--force", sha, cwd=tree) if os.path.exists(os.path.join(tree, ".git")) else git(
        "worktree", "add", "-q", "--force", "--detach", tree, sha)
    if made.returncode != 0:
        return 1, "the tree: " + made.stderr
    env = dict(os.environ, LOCAL="only", REASON="the long experiments' instructions held on main: this Mac alone counts them")
    built = subprocess.run(["make", "-s", "chem-tool"], cwd=tree, env=env, capture_output=True, text=True)
    if built.returncode != 0:
        return 1, "the build: " + (built.stdout + built.stderr)
    r = subprocess.run([sys.executable, "-I", "tools/slots.py", "run", "--slots", str(SLOTS), "--kind", "test", "--name", "pace-daily", "--",
                        sys.executable, "-I", "tools/check_pace.py", "--hold", "native/build-core/chem_tool", *ids], cwd=tree, env=env,
                       capture_output=True, text=True)
    return r.returncode, r.stdout + r.stderr


def dearer_ids(said):
    """The experiments (or parts) that SAID's lines name, each once."""
    return list(dict.fromkeys(m.group(1) for m in (re.match(r"pace: ([\w:.-]+?): ", l) for l in said) if m))


def run():
    """Main's tip held in a tree of its own (kept, its build with it)."""
    os.makedirs(folder(), exist_ok=True)
    lock = open(os.path.join(folder(), "daily.lock"), "a")
    try:
        fcntl.flock(lock, fcntl.LOCK_EX | fcntl.LOCK_NB)
    except OSError:
        return 0
    s, sha = state(), git("rev-parse", "origin/main").stdout.strip()
    code, out = held_at(sha, ["long"])
    new = judged(code, out, s, sha, time.time())
    print(out[-3000:])
    lands = lands_between(new.get("held"), sha) if new.get("sha") == sha and not new["ok"] else []
    if new.get("since") == sha and len(lands) > 1:  # (Stage 910: a slowdown not known before, more than one land to blame)
        state({**new, "narrowing": time.time()})
        ids = dearer_ids(new["said"])

        def dearer(land):
            got = judged(*held_at(land, ids), {}, land, 0)
            print(f"pace_daily: {land[:9]}: " + ("dearer" if got.get("ok") is False else "held" if got.get("ok") else "nothing held"), flush=True)
            return None if "ok" not in got else not got["ok"]
        new["blamed"] = narrowed(lands, dearer)
    state(new)
    print(f"pace_daily: main at {sha[:9]}: " + ("held" if new.get("ok") and new.get("sha") == sha else "dearer" if new.get("sha") == sha
                                                else f"nothing held, tried again: {new.get('why')}"))
    return code


def held_off(people=None, short=None):
    """(Stage 1586) Whether it is not begun now: a person plays on this Mac, or its memory is short. The next make asks again."""
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    import memory_cap
    import playing
    return bool((people or playing.people)()) or (short or memory_cap.short)()


def banner():
    """At a make: a run started (its own process) where one is due."""
    if sys.platform != "darwin" or os.environ.get("CI"):
        return False
    s = state()
    if time.time() - s.get("at", 0) < MOVED_S:
        return False
    tip = git("rev-parse", "origin/main").stdout.strip()
    if not due(s, tip, time.time(), busy, lambda: moved_at(s.get("sha"), tip)):
        return False
    if held_off():
        return False
    os.makedirs(folder(), exist_ok=True)
    with open(os.path.join(folder(), "daily.log"), "a") as log:
        subprocess.Popen(["nice", "-n", "10", sys.executable, "-I", os.path.abspath(__file__), "run"], cwd=ROOT, stdout=log, stderr=log,
                         stdin=subprocess.DEVNULL, start_new_session=True)
    return True


def lands_between(held, sha):
    """The commits of main after HELD up to SHA that changed the game or its data, the oldest first."""
    log = git("log", "--first-parent", "--format=%H", f"{held}..{sha}", "--", "native/core", "native/game", "native/tables", "data") if held else None
    return log.stdout.split()[::-1] if log else []


def stages_of(lands):
    """The stages whose merges LANDS are, the newest first."""
    said = git("log", "--no-walk=unsorted", "--format=%s", *lands[::-1]).stdout.splitlines() if lands else []
    return [int(m.group(1)) for m in (re.match(r"Merge Stage (\d+)", l) for l in said) if m]


def alarm(s, owner_said, stages=None, now=None):
    """[(key, owner branches, summary, question)] as tools/alarms.py's, where the last run found an experiment dearer."""
    if s.get("ok") is not False or (time.time() if now is None else now) - s.get("narrowing", 0) < NARROW_WAIT_S:
        return []
    stages = stages_of(s.get("blamed") or lands_between(s.get("held"), s["sha"])) if stages is None else stages
    # (Stage 1501, q1523) a row found dearer that stood at the edge: the stage that last owed it, beside those that tipped it
    edged = [(i, e) for i, e in ((i, (s.get("edge") or {}).get(i)) for i in dearer_ids(s.get("said") or [])) if e and e.get("owed_by")]
    left = "".join(f" {i} stood at {e['of_limit']} of its limit since Stage {e['owed_by']} (its debt paid there); the stage that "
                   f"tipped it may own only its last part." for i, e in edged)
    owners = [f"stage-{n}" for n in stages] + [f"stage-{e['owed_by']}" for _, e in edged if e["owed_by"] not in stages]
    # (Stage 908) the newest six named, and the others said: request 555 named six of 32, read as all there were
    who = ", ".join(owner_said(n) for n in stages[:6]) + (f", or {len(stages) - 6} more landed since it held" if len(stages) > 6 else "") or "Dev (no run before it held: which stage made it dearer is to be found)"
    return [(f"pace:{s['since'][:12]}", list(dict.fromkeys(owners)),
             f"ALARM: on main at {s['sha'][:9]} a long experiment costs over a quarter more than its record: {'; '.join(s['said'][:4])}"
             + (f" and {len(s['said']) - 4} more" if len(s["said"]) > 4 else "") + f". Last held at {s.get('held', '')[:9] or 'none'}. Owner: "
             + ("one of: " if len(stages) > 1 else "") + who + "." + left,
             "Tell the owner to make it cheaper (a new stage); a slower pace is the user's alone to accept.")]


def self_test():
    assert held_off(lambda: [(1, "a game")], lambda: False) and held_off(list, lambda: True) and not held_off(list, lambda: False)
    day, never = 86400, lambda: (_ for _ in ()).throw(AssertionError("asked"))
    s = {"at": 10 * day, "sha": "a", "ok": True, "held": "a"}
    assert not due(s, "b", 10 * day + 3600, never), "a day has not passed"
    assert not due(s, "a", 20 * day, never), "main where it was"
    assert due(s, "b", 11 * day, lambda: False) and not due(s, "b", 11 * day, lambda: True), "only when quiet"
    assert due(s, "b", 12 * day + 1, never), "two days: whether quiet or not"
    assert due({}, "b", 11 * day, lambda: False) and not due({}, "b", 11 * day, lambda: True)
    assert not due({**s, "failed_at": 11 * day - 60}, "b", 11 * day, never), "one that came to nothing: not at once"
    # (Stage 910) a land changed the simulation: two hours after the last hold, the Mac quiet; six after the land whatever it does
    H, quiet, loud = 3600, lambda: False, lambda: True
    assert due(s, "b", 10 * day + 2 * H, quiet, lambda: 10 * day + H), "quiet, two hours on"
    assert not due(s, "b", 10 * day + 2 * H - 1, never, never), "two hours have not passed: git not asked"
    assert not due(s, "b", 10 * day + 5 * H, quiet, lambda: 0), "no land changed the simulation: the day's hold"
    assert not due(s, "b", 10 * day + 6 * H, loud, lambda: 10 * day + H), "busy, five hours after the land"
    assert due(s, "b", 10 * day + 7 * H, never, lambda: 10 * day + H), "six hours after the land: whether quiet or not"
    assert not due({**s, "failed_at": 10 * day + 6 * H}, "b", 10 * day + 7 * H, quiet, lambda: 10 * day + H)
    lands = list("abcdefgh")  # the last known dearer; each first dearer one found, in three holds of eight
    for first in lands:
        asked = []
        got = narrowed(lands, lambda l: asked.append(l) or l >= first)
        assert got == [first] and len(asked) <= 3 and "h" not in asked, (first, got, asked)
    assert narrowed(lands, lambda l: None) == lands and narrowed(["a"], never) == ["a"]
    assert narrowed(lands, lambda l: True if l == "d" else None) == list("abcd"), "not told further: those left"
    clock = iter([0, 0, NARROW_S]).__next__
    assert narrowed(lands, lambda l: True, clock) == list("abcd"), "an hour and a half gone: the range left"
    ok = "check_pace: 18 of 18 experiments' instructions held to data/pace.json: ok\n"
    bad = "  !! pace: ksp: work_all 9 G\n!! pace: rates: known, x\ncheck_pace: 18 of 18 experiments' instructions held to data/pace.json: 1 dearer\n"
    h = judged(0, ok, s, "b", 5)
    assert (h["ok"], h["held"], h["said"]) == (True, "b", []), h
    b = judged(1, bad, s, "b", 5)
    assert (b["ok"], b["held"], b["since"], b["said"]) == (False, "a", "b", ["pace: ksp: work_all 9 G"]), b
    c = judged(1, bad, b, "c", 6)
    assert (c["held"], c["since"]) == ("a", "b"), "the same slowdown: one alarm, the last that held kept"
    assert judged(1, "ninja: failed", s, "b", 5) == {**s, "failed_at": 5, "why": "ninja: failed"}
    for out in (ok, bad):  # (Stage 1872) all held, or one dearer, and a game woke at its end (code 75): not judged, no alarm
        w = judged(playing.WOKE_RC, out + f"!! slots: pace-hold: {playing.WOKE}: ended, its timings thrown away", s, "b", 5)
        assert w.get("ok") == s.get("ok") and w["failed_at"] == 5 and "said" not in w, w
    said = lambda n: f"Stage {n}"
    assert alarm(h, said) == [] and alarm({}, said) == []
    got = alarm(c, said, [591, 645])
    assert got[0][0] == "pace:b" and got[0][1] == ["stage-591", "stage-645"] and "ksp" in got[0][2] and "one of: Stage 591" in got[0][2], got
    assert dearer_ids(["pace: battery: work_all 3 G", "pace: battery: at 100x's cap: work_all 7 G", "pace: alum:2: work_most 1 G"]) == ["battery", "alum:2"]
    assert alarm({**c, "narrowing": 1000}, said, [591, 645], now=1000 + NARROW_WAIT_S - 1) == [], "being narrowed: not yet"
    assert alarm({**c, "narrowing": 1000}, said, [591, 645], now=1000 + NARROW_WAIT_S), "a run that died: told all the same"
    assert judged(1, bad, {**b, "blamed": ["x"]}, "c", 6)["blamed"] == ["x"] and "blamed" not in judged(1, bad, s, "b", 5)
    many = alarm(c, said, list(range(601, 609)))[0]  # (Stage 908) the six newest named are not all: said
    assert "Stage 606, or 2 more landed since it held" in many[2] and "607" not in many[2] and len(many[1]) == 8 and "more landed" not in got[0][2], many
    # (Stage 1501, failing until built: TDD 1501) a row the last passing hold had at the edge names the stage that last owed it
    edge_out = ok + '\ncheck_pace: edge {"ksp": {"at": "x100 work_most", "of_limit": 0.983, "owed_by": 591}}'
    e = judged(0, edge_out, s, "b", 5)
    assert e["edge"] == {"ksp": {"at": "x100 work_most", "of_limit": 0.983, "owed_by": 591}}, e
    f = judged(1, bad, e, "c", 6)
    assert f["edge"] == e["edge"], "the last passing hold's edge kept"
    tipped = alarm(f, said, [1307])[0]
    assert "stage-591" in tipped[1] and "stage-1307" in tipped[1] and "ksp stood at 0.983 of its limit since Stage 591" in tipped[2], tipped
    assert "since Stage" not in alarm(c, said, [1307])[0][2], "not at the edge: as before"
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
