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
(Stage 868, docs/TDD_868_ONE_ALARM_A_CAUSE.md) Once a cause: while the same experiments fail and the error ledger names
an owner, no new request; again where another fails, one is dearer than asked by WORSE, or the owner's fix landed.

  main_holds.py run SHA     (verify_main.py merged starts it, in the background, after each land on the Mac)
  main_holds.py status
  main_holds.py --self-test

(Stage 1557, docs/TDD_1557_NOT_BESIDE_A_GAME.md) The carry waits while a person plays the game on this Mac, and one that
failed beside any Godot outside its lock is not judged: put off, and run again when the game is closed.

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
import playing as playing_tool  # noqa: E402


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


WORSE = 0.05  # (Stage 868) an experiment's cost over its record, this much over what was asked: asked again
# (Stage 991, docs/TDD_991_WON_BACK_WHOLE.md; the inbox, 2026-12-23) a pace alarm's experiments are held, once main holds
# again, to the tip that last held before the alarm, not only to their records' margin: 768 cost beer 26.5 % at 100x, its
# fix forward (867) won 5 % back and main held again under the 25 % margin, so the alarm closed with 22 % left, and the
# next stage to add 2 % (827) was refused for it. BACK: instruction counts are near-deterministic (a build's own figure
# again within a fraction of a percent), so a few percent is noise; chosen before any figure was looked at
BACK = 0.03


PACES = 12  # (Stage 1074) how many of main's tips keep their figures: some hours of lands, for branches merged since


def figures_of(said):
    """(Stage 991) The instructions check_pace's hold printed for each experiment ({} where none)."""
    m = re.search(r"^check_pace: figures (\{.*\})$", said or "", re.M)
    try:
        return json.loads(m[1]) if m else {}
    except ValueError:
        return {}


def over_before(now, was):
    """(Stage 991) How many times WAS (an experiment's figures on the tip before the alarm) NOW is, its dearest count."""
    keys = [k for k in now if k != "of_record" and was.get(k)]
    return max([now[k] / was[k] for k in keys] or [0.0])


def won_back(before, figures, partly, tell, log, sha):
    """(Stage 991) BEFORE ({"sha", "figures"}: the alarm's experiments on the tip before it) against FIGURES (main's, as
    it holds again): None once each is back within BACK of it; else BEFORE kept, the inbox told once a set of them
    (PARTLY: the set told) that the alarm was fixed forward in part. (before, partly)."""
    if not before or not figures:
        return before, partly  # (no pace played on this tip: nothing known of it)
    left = {e: (figures[e].get("of_record", 0.0), over_before(figures[e], was)) for e, was in before["figures"].items()
            if e in figures and over_before(figures[e], was) > 1.0 + BACK}
    if not left:
        log(f"main_holds: {sha[:9]}: {', '.join(sorted(before['figures']))} won back to the tip before the alarm "
            f"({before['sha'][:9]}): the alarm is over")
        return None, None
    said = ", ".join(f"{e} {r:.2f} of its record, {b:.2f} of {before['sha'][:9]}'s" for e, (r, b) in sorted(left.items()))
    log(f"main_holds: {sha[:9]}: holds, fixed forward in part: {said} (the tip before the alarm; within {BACK:.0%} closes it)")
    if sorted(left) != sorted(partly or []):
        tell(f"PARTLY: main's pace holds again at {sha[:9]}, but the alarm is fixed forward in part: {said} (the tip "
             f"before the alarm, {before['sha'][:9]}); its row stays open until each is within {BACK:.0%} of that tip",
             "the alarm's owner wins the rest back (a slower pace record only with the user's word)")
    return before, sorted(left)


def causes_of(name, said):
    """(Stage 868) What of hold NAME failed, by what it printed: {"pace beer": 1.28 (its worst, of the record's)}; a hold
    that names nothing is a cause itself. A slowdown known (`known, ...`: check_pace's owed) is none."""
    out = {}
    if name == "pace":
        for i, line in re.findall(r"^\s*!! pace: ([\w:.-]+?): (?!known,)(.*)$", said, re.M):
            ratio = max([float(x) for x in re.findall(r"([\d.]+) of the record's", line)] or [0.0])
            out[f"pace {i}"] = max(ratio, out.get(f"pace {i}", 0.0))
    return out or {name: 0.0}


def refused(said):
    """(Stage 876) Why a hold's run played nothing, by what it printed (a GPU run's snapshot refused, the slots refused):
    a tool's error, which says nothing of the hold; None where it played. (Stage 1557) Slots' warnings of a run that goes
    on are no refusal."""
    m = re.search(r"^(?:gpu_snapshot: refused: |!! slots: (?!.*(?:%s|started all the same)))(.*)$" % SHARED, said, re.M)
    return m[1][:200] if m else None


SHARED = "the GPU is shared with Godot outside the lock"  # (Stage 1557) tools/slots.py's own words
PLAYED_MOST_S = float(os.environ.get("MAIN_HOLDS_PLAYED_MOST_S") or 6 * 3600)  # a carry put off is waited for this long
TRIES = 4  # and a tip's holds are run this often at most: after that the next land's


def played(godots=None):
    """(Stage 1557) The games a person plays on this Mac (make run, the editor): a Godot with a window and no script of ours
    (every tool gives it one, -s). (Stage 1586) Or a Steam game, or the flag file (tools/playing.py)."""
    import playing
    if godots is None:
        return playing.people()
    return [(pid, cmd) for pid, cmd in godots if playing.godot_of_a_person(cmd)]


def ledger_entry():
    """(Stage 868) The error ledger's open main_hold (tools/errors.py, Stage 849), {} where there is none."""
    p = os.environ.get("ERRORS_LEDGER") or os.path.join(os.path.dirname(cache_dir()), "errors", "ledger.json")
    try:
        return json.load(open(p)).get("open", {}).get("main_hold") or {}
    except (OSError, ValueError, AttributeError):
        return {}


def ask_why(causes, asked, entry, landed):
    """(Stage 868) Why a failure of CAUSES is asked of the inbox (None: it was, and somebody has it). ASKED: the state's
    of the last ask ({"causes", "sha"}); ENTRY: the ledger's; LANDED: the stages on main since that ask."""
    if not asked:
        return "new"
    had = asked.get("causes") or {}
    new = sorted(c for c in causes if c not in had)
    if new:
        return f"new: {', '.join(new)}"
    worse = sorted(c for c in causes if causes[c] > had[c] + WORSE)
    if worse:
        return "dearer than asked: " + ", ".join(f"{c} {had[c]:.2f} to {causes[c]:.2f}" for c in worse)
    if entry.get("owner") in (None, "", "?"):
        return "no owner named yet"
    fixes = [s for s in landed if s in re.findall(r"\bStage (\d+)", entry.get("note") or "")]
    return f"it still fails with Stage {', '.join(fixes)} landed, its fix" if fixes else None


PLAY_JOBS = 2  # (Stage 1596) 2026-12-26 17:33: all four for 20 minutes, its last on one, a train's build behind it


def hold_once(sha, held, changed, run, tell, log, asked=None, entry=None, lands=lands_between, kept=None, keep=lambda paces: None,
              playing=lambda: []):
    """The holds on SHA where the files changed since HELD (the tip that last held) can move them: the new state. RUN
    gives a hold's exit code, or that and what it printed. ASKED: what the inbox was asked of the failure before.
    (Stage 991) KEPT: the state's "held_figures" (the pace on the tip that last held), "before" (an alarm's experiments
    on the tip before it) and "partly" (told fixed forward in part), carried on.
    (Stage 1088) KEEP is given the tips' paces once SHA's are counted: the pictures' holds after it take up to an hour.
    (Stage 1557) PLAYING gives the games a person plays: the carry is put off ("put_off") while there is one, and where it
    failed beside a Godot outside its lock; SHA is then not yet held, and nobody is told."""
    files = changed(held, sha)
    todo = needed(files)
    kept = kept or {}
    state = {"sha": sha, "at": int(time.time()), "ran": [n for n, _ in todo], "failed": [], "put_off": [], "asked": None,
             **{k: kept.get(k) for k in ("held_figures", "before", "partly", "paces")}}
    causes, figures = {}, {}
    for name, argv in todo:
        if name == "carry" and playing():
            log(f"main_holds: {sha[:9]}: carry put off: a person plays on this Mac")
            state["put_off"].append(name)
            continue
        if name == "pace" and playing():  # (Stage 1596) two of the four slots a person's play leaves: the train's build has the rest
            argv = [*argv, f"JOBS={PLAY_JOBS}"]
        log(f"main_holds: {sha[:9]}: {name} ({' '.join(argv[2:3])})")
        rc = run(argv)
        rc, said = rc if isinstance(rc, tuple) else (rc, "")
        if name == "carry" and rc != 0 and (SHARED in said or playing()):  # (Stage 1586: or a game opened as it ran)
            log(f"main_holds: {sha[:9]}: carry not judged: it failed beside a person's game or a Godot outside its lock")
            state["put_off"].append(name)
            continue
        if rc != 0 and playing_tool.WOKE in said:  # (Stage 1797) a game that slept as it began woke: run again once nobody plays
            log(f"main_holds: {sha[:9]}: {name} not judged: {playing_tool.WOKE}")
            state["put_off"].append(name)
            continue
        why_not = refused(said) if rc != 0 else None
        if why_not:
            state["failed"].append(f"{name} (not played, a tool's error)")
            causes[f"{name} not played: {why_not}"] = 0.0
        elif rc != 0:
            state["failed"].append(name)
            causes.update(causes_of(name, said))
        if name == "pace":
            figures = figures_of(said)
            if figures:  # (Stage 1074) as played on this very tip, held or not: a branch that merged it is held beside them
                state["paces"] = [{"sha": sha, "figures": figures}, *(state["paces"] or [])][:PACES]
                keep(state["paces"])
    if state["failed"]:
        # (Stage 991) the alarm's experiments as they stood on the tip that last held: what a fix forward wins back to
        was = state["held_figures"] or {}
        dear = {c[5:]: was[c[5:]] for c in causes if c.startswith("pace ") and c[5:] in was}
        if dear:
            before = state["before"] or {"sha": held, "figures": {}}
            state["before"] = {**before, "figures": {**dear, **before["figures"]}}
        why = ask_why(causes, asked, (ledger_entry if entry is None else entry)(), lands(asked["sha"], sha) if asked else [])
        if why:
            stages, tool = lands(held, sha), all("not played" in c for c in causes)
            tell(f"ALARM: main's {', '.join(state['failed'])} hold failed at {sha[:9]} "
                 f"({', '.join(c + (f' {r:.2f} of its record' if r else '') for c, r in sorted(causes.items()))}; {why}), after the "
                 f"lands of Stage {', '.join(stages) or '?'} (since {str(held)[:9]} last held); its lines: {path('holds.log')}",
                 "a fix of the tool that refused it: no stage has moved the hold" if tool else
                 "a fix-forward stage by the stage that moved it (a slower pace record only with the user's word)")
            state["asked"] = {"causes": causes, "sha": sha}
        else:  # (what holds again is forgotten; what still fails keeps the figure it was asked with, so none creeps up)
            log(f"main_holds: {sha[:9]}: still {', '.join(sorted(causes))}: asked already, its owner has it")
            state["asked"] = {"causes": {c: asked["causes"][c] for c in causes}, "sha": asked["sha"]}
    else:
        if not state["put_off"]:
            state["held"] = sha
        state["before"], state["partly"] = won_back(state["before"], figures, state["partly"], tell, log, sha)
        if figures:
            state["held_figures"] = figures
    return state


def run_holds(sha, run=None, tell=None, changed=None, log=print, tree=None, playing=None, sleep=time.sleep):
    """One run at a time, on the newest tip asked for; then once more if a newer one came meanwhile. (Stage 1557) A hold put
    off is run again once nobody plays (PLAYED_MOST_S at most), or on the newer tip."""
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
    playing = playing or (played if run is None else lambda: [])  # (a test's runs: beside nobody)
    if run is None:
        if not os.path.isdir(tree):
            git("worktree", "add", "--detach", tree, sha, cwd=primary())

        def run(argv):
            with open(path("holds.log"), "a") as f:
                at = f.tell()
                rc = subprocess.run(argv, cwd=tree, env=held_env(), stdout=f, stderr=subprocess.STDOUT).returncode
            with open(path("holds.log"), "rb") as f:
                f.seek(at)
                return rc, f.read().decode("utf-8", "replace")
    changed = changed or (lambda a, b: git("diff", "--name-only", f"{a}..{b}" if a else f"{b}^..{b}").stdout.split())
    if tell is None:
        def tell(summary, question):
            subprocess.run([sys.executable, "-I", os.path.join(ROOT, "tools", "inbox.py"), "ask", "--kind", "question",
                            "--summary", summary, "--question", question], cwd=ROOT, capture_output=True)
    done, at, put_off, tries = None, None, [], 0  # (AT: the tip last run, which DONE forgets where it is run again)
    while True:
        want = read("holds_next.json", {}).get("sha")
        waited = 0
        while put_off and want == done and waited < PLAYED_MOST_S and tries < TRIES:
            sleep(60)
            waited += 60
            want = read("holds_next.json", {}).get("sha")
            if not playing():
                done = None
        if not want or want == done:
            return 0
        if tree and os.path.isdir(tree):
            git("checkout", "-q", "--detach", "--force", want, cwd=tree)
        state = read("holds.json", {})
        new = hold_once(want, state.get("held"), changed, run, tell, log, state.get("asked"), kept=state,
                        keep=lambda paces: write("holds.json", {**state, "paces": paces}), playing=playing)
        write("holds.json", {**state, **new, "held": new.get("held", state.get("held"))})
        tries = tries + 1 if want == at else 1
        done, at, put_off = want, want, new["put_off"]


def status():
    s = read("holds.json", {})
    print(f"main_holds: last run on {str(s.get('sha'))[:9]}: ran {', '.join(s.get('ran') or []) or 'none'}, "
          f"failed {', '.join(s.get('failed') or []) or 'none'}"
          + (f", put off while a game is open {', '.join(s['put_off'])}" if s.get("put_off") else "") + f"; held through {str(s.get('held'))[:9]}")
    return 0


# (Stage 1129, docs/TDD_1129_MAIN_HOLDS_FIRST.md) main's own holds after a land take the slots ahead of other waiting
# runs, as the train's records steps do (SLOTS_TRAIN, Stage 981): each branch's land holds its pace beside main's own
# figures (Stage 1074), and where main's are not counted yet main's slow counts against the branch. At 05:36 on 12-24
# main's hold had waited 69 minutes behind 20 others; meanwhile 1080's and 1075's lands, riding a game train of ten,
# failed on main's known syringes and took themselves out, which would have voided that train (Stage 1035). In the 12
# hours to 05:45, pace holds used 50 of the Mac's 110 slot-hours and waited 17 hours. MAIN_HOLDS_FIRST=0: as before
FIRST = os.environ.get("MAIN_HOLDS_FIRST", "1")


def held_env():
    """(Stage 1129) The environment main's holds run in: the train's place in the slots' queue."""
    return dict(os.environ, **({"SLOTS_TRAIN": "1"} if FIRST == "1" else {}))


def self_test():
    import tempfile
    assert held_env().get("SLOTS_TRAIN") == "1"  # (Stage 1129)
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
    # (Stage 1074) each tip's figures kept, held or not, the newest first
    say = lambda n: (1, f'check_pace: figures {{"e": {{"work_all": {n}}}}}\n  !! pace: e: work_all 1.05 G, 1.39 of the record\'s\n')
    kept = None
    for n in range(PACES + 3):
        kept = hold_once(f"p{n}", "p", lambda a, b: ["native/game/src/lab.cpp"], lambda argv: say(n), lambda *a: None,
                         lambda *a: None, entry=dict, lands=lambda a, b: [], kept=kept)
    got = [(p["sha"], p["figures"]["e"]["work_all"]) for p in kept["paces"]]
    assert len(got) == PACES and got[0] == (f"p{PACES + 2}", PACES + 2), got
    # (Stage 1088) the paces stand in the file while the holds after them still run; the verdict there is the last run's
    files.clear()
    files.update({"native/game/src/lab.cpp": True, "engines/godot/project.godot": True})
    write("holds.json", {"sha": "q0", "held": "q0", "failed": []})
    seen = {}

    def slow(argv):
        if "pace-hold" in argv:
            return say(7)
        seen.setdefault("then", read("holds.json", {}))
        return 0, ""
    run_holds("q1", run=slow, tell=lambda *a: None, changed=changed, log=lambda *a: None, tree="")
    then = seen["then"]
    assert [p["sha"] for p in then["paces"]] == ["q1"] and then["sha"] == "q0" and then["failed"] == [], then
    after = read("holds.json", {})
    assert [p["sha"] for p in after["paces"]] == ["q1"] and after["sha"] == "q1" and after["failed"] == ["pace"], after
    # (Stage 868) one request a cause
    line = "  !! pace: {}: at 100x's cap: work_all 1.05 G instructions, {} of the record's 0.82 G and a 25% margin (step 4)\n"
    known = "!! pace: vapour: known, since Stage 591; Wall owes the fix: at 100x's cap: work_most 0.08 G, 1.35 of the record's 0.06 G\n"
    both = line.format("beer", "1.28") + line.format("beer", "1.30") + known + line.format("kc", "1.31")
    assert causes_of("pace", both) == {"pace beer": 1.3, "pace kc": 1.31}, causes_of("pace", both)
    assert causes_of("pace", "make: *** Error 1") == {"pace": 0.0} and causes_of("carry", both) == {"carry": 0.0}
    files.clear()
    files["native/game/src/lab.cpp"] = True
    told.clear()
    state, entry, lands = {}, {}, []

    def land(sha, said):
        n = len(told)
        new = hold_once(sha, "s3", changed, lambda argv: (1 if "!! " in said or "Error" in said else 0, said), lambda *a: told.append(a), lambda *a: None,
                        state.get("asked"), lambda: entry, lambda a, b: list(lands), kept=state)
        state.update(new)
        return told[n][0] if len(told) > n else None
    one = line.format("beer", "1.28")
    assert "new" in land("a1", one) and "pace beer 1.28" in told[-1][0]
    assert "no owner" in land("a2", one)
    entry.update(owner="Mishap", note="Stage 867 (Mishap) being built: Stage 768's look")
    lands[:] = ["866"]
    assert land("a3", one) is None and state["failed"] == ["pace"]  # (had, and its owner has it: failed still, none asked)
    assert land("a4", line.format("beer", "1.31")) is None and land("a5", line.format("beer", "1.33")) is None
    assert "dearer than asked: pace beer 1.28 to 1.34" in land("a6", line.format("beer", "1.34"))  # (no creep unseen)
    assert "new: pace kc" in land("a7", both)
    assert land("a8", one) is None and "new: pace kc" in land("a9", both)  # (kc held, then failed again)
    lands[:] = ["869", "867"]
    assert "with Stage 867 landed" in land("b1", both)
    lands[:] = []
    assert land("b2", both) is None
    assert land("b3", "") is None and state["asked"] is None and state["held"] == "b3"
    assert "new" in land("b4", one)
    # (Stage 876) a hold refused is a tool's error, not the hold's; it is held no further, and asked as one
    no = "ninja: no work to do.\ngpu_snapshot: refused: the extension (12-23 00:45) is older than native/CMakeLists.txt\nmake: *** Error 1\n"
    assert refused(no).startswith("the extension") and refused("!! slots: x would take 6 min") and refused(both) is None
    state.clear()
    said = land("c1", no)
    assert "not played: the extension" in said and "a tool's error" in said and "fix of the tool" in told[-1][1], told[-1]
    assert "held" not in state and state["failed"] == ["pace (not played, a tool's error)"]
    assert "new: pace beer" in land("c2", one) and "fix-forward" in told[-1][1]  # (played, and dearer: the hold's own)
    # (Stage 991) a fix forward that brings main back under the margin, not back to the tip before the alarm: told once
    # "fixed forward in part", kept open; within BACK of that tip: over
    fig = lambda beer, kc=100.0: "check_pace: figures " + json.dumps({"beer": {"work_all": beer, "x100_work_all": beer, "of_record": beer / 82},
                                                                      "kc": {"work_all": kc, "of_record": kc / 82}}) + "\n"
    state.clear()
    lands[:] = []
    told.clear()
    assert land("d1", fig(83.0)) is None and state["held_figures"]["beer"]["work_all"] == 83.0 and state["before"] is None
    assert "new" in land("d2", line.format("beer", "1.28") + fig(105.0)) and state["before"]["sha"] == "s3"
    assert state["before"]["figures"] == {"beer": {"work_all": 83.0, "x100_work_all": 83.0, "of_record": 83.0 / 82}}
    n = len(told)
    assert land("d3", fig(100.0)).startswith("PARTLY") and "beer 1.22 of its record, 1.20 of s3's" in told[-1][0], told[-1]
    assert state["held"] == "d3" and state["before"] and state["partly"] == ["beer"] and len(told) == n + 1
    assert land("d4", fig(99.0)) is None and state["before"], "said once a set"
    assert land("d5", "") is None and state["before"], "no pace played: nothing known"
    assert land("d6", fig(85.0)) is None and state["before"] is None and state["partly"] is None, "within 3 %: over"
    assert over_before({"work_all": 2.0, "x100_work_all": 3.3, "of_record": 9.0}, {"work_all": 2.0, "x100_work_all": 3.0}) == 3.3 / 3.0
    assert figures_of("x\n" + fig(1.0)) and figures_of("check_pace: figures {bad") == {}
    os.environ["ERRORS_LEDGER"] = os.path.join(d, "none.json")
    assert ledger_entry() == {}
    json.dump({"open": {"main_hold": {"owner": "Mishap"}}}, open(os.environ["ERRORS_LEDGER"], "w"))
    assert ledger_entry()["owner"] == "Mishap"
    os.environ.pop("ERRORS_LEDGER")
    # (Stage 1557) beside a person's game: put off, nobody told, the tip not held; run once the game is closed
    user, tool = (7, "godot --path engines/godot"), (8, "/x/Godot --disable-vsync --path /p -s tools/play.gd -- a b")
    assert played([user, tool, (9, "godot --headless --path x")]) == [user], played([user, tool])
    beside = f"!! slots: carry-gpu (main-holds): {SHARED}: 2240 (godot --path engines/godot) (its timings read both)\ncarry across: WORSE\n"
    assert refused(beside) is None and refused("!! slots: x: not quiet after 5 min, started all the same: 3 (g)") is None
    assert refused("!! slots: refused: 400 s\n") and refused(beside + "gpu_snapshot: refused: no tree\n") == "no tree"
    files.clear()
    files["native/game/shader/optics_pixel.glsl"] = True
    write("holds.json", {"sha": "g0", "held": "g0", "failed": []})
    write("holds_next.json", {})
    told.clear()
    ran.clear()
    games, slept, answer = [[user]] * 4 + [[]], [], {"carry": (0, "")}  # (asked twice a round, Stage 1596)

    def runs(argv):
        ran.append("pace" if "pace-hold" in argv else "carry")
        return (0, "") if "pace-hold" in argv else answer["carry"]
    run_holds("g1", run=runs, tell=lambda *a: told.append(a), changed=changed, log=lambda *a: None, tree="",
              playing=lambda: games.pop(0) if games else [], sleep=slept.append)
    s = read("holds.json", {})
    assert ran.count("carry") == 1 and len(slept) == 3 and s["held"] == "g1" and not s["put_off"] and not told, (ran, slept, s, told)
    answer["carry"] = (1, beside)  # a game opened while it ran: not judged; the wait is bounded
    slept.clear()
    run_holds("g2", run=runs, tell=lambda *a: told.append(a), changed=changed, log=lambda *a: None, tree="",
              playing=lambda: [user] if slept else [], sleep=slept.append)
    s = read("holds.json", {})
    assert s["held"] == "g1" and s["put_off"] == ["carry"] and not s["failed"] and not told, (s, told)
    assert sum(slept) == PLAYED_MOST_S, len(slept)
    asked_of = []  # (Stage 1596) the pace while a person plays: on two slots; else as it was
    for people in ([1], []):
        hold_once("w1", "w", lambda a, b: ["native/game/src/lab.cpp"], lambda argv: asked_of.append(argv) or 0, lambda *a: None, lambda *a: None,
                  entry=dict, lands=lambda a, b: [], playing=lambda: people)
    assert [("JOBS=2" in a) for a in asked_of] == [True, False], asked_of
    ran.clear()  # beside a tool's Godot at every try, nobody playing: a tip is tried TRIES times, not for ever
    run_holds("g2b", run=runs, tell=lambda *a: told.append(a), changed=changed, log=lambda *a: None, tree="", playing=lambda: [],
              sleep=slept.append)
    assert ran.count("carry") == TRIES and not told and read("holds.json", {})["held"] == "g1", (ran, told)
    answer["carry"] = (75, f"!! slots: carry-gpu-hold: {playing_tool.WOKE}: ended\n")  # (Stage 1797) a sleeping game woke: not judged
    run_holds("g2c", run=runs, tell=lambda *a: told.append(a), changed=changed, log=lambda *a: None, tree="", playing=lambda: [],
              sleep=slept.append)
    s = read("holds.json", {})
    assert s["held"] == "g1" and s["put_off"] == ["carry"] and not s["failed"] and not told, (s, told)
    answer["carry"] = (1, "carry across: WORSE\n")  # the same failure with nobody beside it: told
    run_holds("g3", run=runs, tell=lambda *a: told.append(a), changed=changed, log=lambda *a: None, tree="", playing=lambda: [])
    assert read("holds.json", {})["failed"] == ["carry"] and len(told) == 1, told
    os.environ["MAIN_HOLDS"] = "0"
    assert run_holds("s4", run=lambda a: 1 / 0) == 0
    os.environ.pop("MAIN_HOLDS")
    print("main_holds: self-test ok")
    return 0


def main(argv):
    if argv[:1] == ["--self-test"]:
        return self_test()
    if argv[:1] == ["run"] and len(argv) > 1:
        import memory_cap  # (Stage 1586) a loop that grows ends itself, said; the next land's holds take its tip up
        memory_cap.guard("main_holds.py")
        return run_holds(argv[1])
    if argv[:1] == ["status"]:
        return status()
    print(__doc__)
    return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
