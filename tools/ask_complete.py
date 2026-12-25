#!/usr/bin/env python3
"""(Stage 1001, docs/TDD_1001_ASKS_COME_COMPLETE.md; the inbox, 2026-12-23) A sign-off asked complete: what the train or
main would find late, found before the ask.

- A **behaviour stage** (its branch changes the kernel, the lab, the tables or the data the lab reads) is asked only after
  every short experiment's instructions were held on what it asks: by `make pace-hold`, the Mac's counts, or (Stage 1323;
  the inbox, q-Gate-1317b, 2026-12-25) by the pace job of the gate of the very commit asked, GitHub's ARM runner, where
  that job counted every one; those within 2 % of their ceiling there are held on the Mac still (ONLY='...').
  768 landed 26.5 % dearer and was found on main; 827, 924 and 946 were found at the train or asked piecemeal.
- A **screen stage** (the screen's code or the Godot host) is asked only with a test played at a person's pace that its
  branch adds or changes (the user, since 779: screen stages are signed with person-paced control tests). The inbox still
  judges whether that test moves as a person would: the mark alone passes nothing there.

`pace_seen(root, ids, rc)` is called by check_pace's hold: it stamps what was held (the content of native/ and data/,
records aside) in native/build-core/pace_held.json. `missing(root)` says what an ask lacks ([] when complete).

    ask_complete.py both               # (Stage 1323) the stages held on both machines, and what each said
    ask_complete.py understood WHY     # a disagreement of the two explained: the asks take ARM's word again
    ask_complete.py [--self-test]      # what this worktree's sign-off would lack; exit 1 when something
"""
import json
import os
import re
import subprocess
import sys
import tempfile
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
STAMP = os.path.join("native", "build-core", "pace_held.json")
# what a stage's pace reads: the simulation's code and its data. The records (data/pace.json, data/times.json) are
# written by `make records` after the hold; their change is the hold's outcome, not a new input
BEHAVIOUR = ("native/core/", "native/game/", "native/tables/", "native/datagen/", "data/")
RECORDS = ("data/pace.json", "data/times.json", "data/sources.json")
SCREEN = ("native/game/src/ui", "native/game/include/lab/ui", "native/hosts/godot/", "engines/godot/")
PERSON = re.compile(r"at a person's pace|person-paced", re.I)
CASE = re.compile(r'^\s*TEST_CASE\s*\(\s*"(.*)')


def git(*args, cwd=None, env=None):
    r = subprocess.run(["git", *args], cwd=cwd or ROOT, capture_output=True, text=True, env=env)
    return r.stdout if r.returncode == 0 else None


def base_of(root):
    main = "origin/main" if git("rev-parse", "-q", "--verify", "origin/main", cwd=root) else "main"
    return (git("merge-base", main, "HEAD", cwd=root) or "").strip()


def changed(root, base):
    """The files the branch changed from BASE, the working tree's own included."""
    files = (git("diff", "--name-only", base, cwd=root) or "").split()
    return sorted(set(files + (git("ls-files", "--others", "--exclude-standard", cwd=root) or "").split()))


def behaviour(files):
    return [f for f in files if f.startswith(BEHAVIOUR) and f not in RECORDS]


def screen(files):
    return [f for f in files if f.startswith(SCREEN) and "/tests/" not in f]


def fingerprint(root):
    """The content of what a stage's pace reads (BEHAVIOUR) as the working tree has it (the records aside): a tree id, the same before and
    after the commit that takes it."""
    with tempfile.TemporaryDirectory() as d:
        env = {**os.environ, "GIT_INDEX_FILE": os.path.join(d, "index")}
        if git("read-tree", "HEAD", cwd=root, env=env) is None:
            return None
        git("add", "-A", "--", *[p for p in BEHAVIOUR if os.path.exists(os.path.join(root, p))], cwd=root, env=env)
        git("rm", "--cached", "-q", "--ignore-unmatch", "--", *RECORDS, cwd=root, env=env)
        tree = (git("write-tree", cwd=root, env=env) or "").strip()
    parts = [(git("rev-parse", f"{tree}:{p.rstrip('/')}", cwd=root) or "").strip() for p in BEHAVIOUR]
    return "/".join(parts) if tree else None


def pace_seen(root, ids, rc, dearer=()):
    """(check_pace's hold) what was held, stamped: every short experiment's (IDS empty) or some."""
    try:
        path = os.path.join(root, STAMP)
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with open(path, "w") as f:
            json.dump({"content": fingerprint(root), "every": not ids, "ids": list(ids or []), "rc": rc, "dearer": list(dearer)}, f)
    except OSError:
        pass


def person_tests(root, base):
    """The test cases played at a person's pace that the branch adds or changes: their names."""
    names = []
    for f in (git("diff", "--name-only", base, "--", "native/tests", cwd=root) or "").split():
        if not f.endswith(".cpp") or not os.path.exists(os.path.join(root, f)):
            continue
        added = set()
        for m in re.finditer(r"^@@ -\S+ \+(\d+)(?:,(\d+))? @@", git("diff", "-U0", base, "--", f, cwd=root) or "", re.M):
            start, n = int(m[1]), int(m[2] if m[2] is not None else 1)
            added.update(range(start, start + n))
        lines = open(os.path.join(root, f)).read().split("\n")
        cases = [(k + 1, CASE.match(t)[1]) for k, t in enumerate(lines) if CASE.match(t)]
        for j, (at, name) in enumerate(cases):
            end = cases[j + 1][0] if j + 1 < len(cases) else len(lines) + 1
            if PERSON.search(name) and any(at <= a < end for a in added):
                names.append(name.split('"')[0][:80])
    return names


# (Stage 1323; the inbox's conditions, q-Gate-1317b) for a week SAMPLE_A_DAY stages a day are held on both machines, and one
# case of ARM passing what the Mac refuses ends ARM's word for the asks until it is explained (`understood`)
SAMPLE_A_DAY = 3
SAMPLE_UNTIL = 1798848000  # 2027-01-02 00:00 UTC


def both_path():
    if os.environ.get("PACE_BOTH_LOG"):
        return os.environ["PACE_BOTH_LOG"]
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    import land
    return os.path.join(land.cache_dir(), "pace_both.jsonl")


def both():
    try:
        return [json.loads(l) for l in open(both_path()) if l.strip()]
    except OSError:
        return []


def both_kept(kind, now=None, **row):
    with open(both_path(), "a") as f:
        f.write(json.dumps({"at": time.time() if now is None else now, "kind": kind, **row}) + "\n")


def disagreed(rows):
    """The newest row where ARM passed what the Mac refused, not explained since; None when none."""
    last = [r for r in rows if r["kind"] in ("disagreed", "understood")][-1:]
    return last[0] if last and last[0]["kind"] == "disagreed" else None


def sampled(rows, branch, now):
    """Whether BRANCH is one of the day's stages held on both machines and the Mac has not said yet."""
    if now >= SAMPLE_UNTIL or any(r["branch"] == branch for r in rows if r["kind"] == "agreed"):
        return False
    today = {r["branch"] for r in rows if r["kind"] == "asked" and int(r["at"] // 86400) == int(now // 86400)}
    return branch in today or len(today) < SAMPLE_A_DAY


def arm_held(root, job=None, counts=None, shorts=None):
    """(Stage 1323) The pace job of the gate of ROOT's very HEAD: ({"run", "near", "mains"}, "") where it passed and counted
    every short experiment, else (None, why)."""
    head = (git("rev-parse", "HEAD", cwd=root) or "").strip()
    loose = behaviour(changed(root, "HEAD"))
    if loose:
        return None, f"{loose[0]} is not committed"
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    if job is None or counts is None:
        import land
        job, counts = job or land.arm_job, counts or land.arm_counts
    got = job(head)
    if got["state"] != "passed":
        return None, got["said"]
    if got["sha"] != head:
        return None, f"its gate judged {str(got['sha'])[:9]}, not the {head[:9]} asked"
    said = counts(got["job"])
    if said is None:
        return None, "its gate's pace job does not say what it counted"
    if shorts is None:
        import check_pace
        shorts = check_pace.shorts(json.load(open(os.path.join(root, "data", "pace.json")))["experiments"])
    lost = [i for i in shorts if i not in said["counted"]]
    if lost:
        return None, f"its gate's pace job counted all but {len(lost)} ({', '.join(lost[:4])}{' ...' if len(lost) > 4 else ''})"
    return {"run": got["run"], "near": said["near"], "mains": said["mains"]}, ""


def pace_lacks(root, what, by, arm=arm_held, now=None):
    """What the ask of a behaviour stage lacks of its pace's hold: [] where the Mac or ARM held it (BY is told which)."""
    now = time.time() if now is None else now
    try:
        stamp = json.load(open(os.path.join(root, STAMP)))
    except (OSError, ValueError):
        stamp = {}
    here = bool(stamp) and stamp.get("content") == fingerprint(root)
    branch = (git("symbolic-ref", "--short", "-q", "HEAD", cwd=root) or "").strip()
    rows = both()
    mine = [r for r in rows if r.get("branch") == branch]
    if here and stamp.get("every") and not stamp.get("rc"):
        if any(r["kind"] == "asked" for r in mine) and not any(r["kind"] == "agreed" for r in mine):
            both_kept("agreed", now, branch=branch)
        by.append("Pace held by the Mac (make pace-hold).")
        return []
    got, why = arm(root)
    if here and stamp.get("rc"):
        dearer = [i for i in stamp.get("dearer") or [] if got and i not in got["mains"] + got["near"]]  # (a close one is the Mac's to judge)
        if dearer and not any(r["kind"] == "disagreed" and r.get("run") == got["run"] for r in mine):
            both_kept("disagreed", now, branch=branch, run=got["run"], dearer=dearer)
        return [f"{what}: make pace-hold failed on what is asked: cheaper, or the records made again (make records), before the ask"
                + (f". ARM's run {got['run']} passed {', '.join(dearer)}, which the Mac refuses: tell Gate (Stage 1323)" if dearer else "")]
    if not got:
        if here:
            return [f"{what}: only {', '.join(stamp.get('ids') or [])} held: make pace-hold (every short one)"]
        return [f"{what}: every short experiment's instructions not held on what is asked: make pace-hold, or its gate's "
                f"ARM pace job on this very commit ({why}); main would find it after the land"]
    apart = disagreed(rows)
    if apart:
        return [f"{what}: ARM's run {apart.get('run')} passed what the Mac refused ({apart.get('branch')}: "
                f"{', '.join(apart.get('dearer') or [])}), not explained yet: make pace-hold"]
    near = [i for i in got["near"] if not (here and i in (stamp.get("ids") or []))]
    if near:
        return [f"{what}: ARM's run {got['run']} held it, but {', '.join(near)} within 2 % of a ceiling: make pace-hold "
                f"ONLY='{' '.join(got['near'])}'"]
    if sampled(rows, branch, now):
        if not any(r["kind"] == "asked" and int(r["at"] // 86400) == int(now // 86400) for r in mine):
            both_kept("asked", now, branch=branch, run=got["run"])
        return [f"{what}: ARM's run {got['run']} held it; it is one of today's {SAMPLE_A_DAY} stages held on both machines "
                "(until 2027-01-02): make pace-hold too, then ask again"]
    by.append(f"Pace held by GitHub's ARM runner (run {got['run']}, on the commit asked)"
              + (f"; {', '.join(got['near'])}, close to a ceiling, by the Mac" if got["near"] else "") + ".")
    return []


def missing(root=None, by=None, arm=arm_held, now=None):
    """What a sign-off asked from ROOT lacks: [] when complete. BY, a list, is told which machine held the pace."""
    root = root or ROOT
    base = base_of(root)
    if not base:
        return []
    files = changed(root, base)
    said = []
    moved = behaviour(files)
    if moved:
        what = f"a behaviour stage (it changes {', '.join(moved[:3])}{' ...' if len(moved) > 3 else ''})"
        said += pace_lacks(root, what, by if by is not None else [], arm, now)
    shown = screen(files)
    if shown and not person_tests(root, base):
        said.append(f"a screen stage (it changes {', '.join(shown[:3])}{' ...' if len(shown) > 3 else ''}): no test "
                    "played at a person's pace added or changed (a TEST_CASE named 'at a person's pace' or "
                    "'person-paced': the cursor's path in the game's view, frame by frame; the user's rule since 779)")
    return said


def self_test():
    none = lambda root: (None, "no gate judges this tip")
    missing = lambda d, by=None, arm=none, now=0.0: globals()["missing"](d, by, arm, now)
    with tempfile.TemporaryDirectory() as d, tempfile.TemporaryDirectory() as e:
        os.environ["PACE_BOTH_LOG"] = os.path.join(e, "both.jsonl")
        run = lambda *a: subprocess.run(["git", *a], cwd=d, capture_output=True, check=True)
        run("init", "-q", "-b", "main")
        run("config", "user.email", "t@t")
        run("config", "user.name", "t")
        os.makedirs(os.path.join(d, "native", "game", "src"))
        os.makedirs(os.path.join(d, "native", "tests", "game"))
        os.makedirs(os.path.join(d, "data"))
        w = lambda p, t: open(os.path.join(d, p), "w").write(t)
        w("native/game/src/lab.cpp", "int a;\n")
        w("native/tests/game/test_ui.cpp", 'TEST_CASE("x (Stage 1)") {\n}\n')
        w("data/pace.json", "{}\n")
        w("tools.py", "\n")
        w(".gitignore", "native/build-core/\n")
        run("add", "-A")
        run("commit", "-q", "-m", "base")
        run("checkout", "-q", "-b", "stage")
        assert missing(d) == [], "nothing changed: complete"
        w("tools.py", "x\n")
        assert missing(d) == [], "tooling: complete"
        w("native/game/src/lab.cpp", "int b;\n")
        got = missing(d)
        assert len(got) == 1 and "not held" in got[0], got
        pace_seen(d, ["beer"], 0)
        assert "only beer held" in missing(d)[0]
        pace_seen(d, [], 1)
        assert "failed" in missing(d)[0]
        pace_seen(d, [], 0)
        assert missing(d) == [], "held on this content"
        w("data/pace.json", '{"x": 1}\n')  # (the records made after the hold: still the same content)
        run("add", "-A")
        run("commit", "-q", "-m", "stage")
        assert missing(d) == [], "committed: the same content"
        w("native/game/src/lab.cpp", "int c;\n")
        assert "not held" in missing(d)[0], "changed after the hold"
        pace_seen(d, [], 0)
        w("native/tests/game/test_lab.cpp", "int t;\n")
        assert missing(d) == [], "a test changed after the hold: what pace reads did not"
        w("native/game/src/ui_hud.cpp", "int h;\n")
        pace_seen(d, [], 0)
        got = missing(d)
        assert len(got) == 1 and "screen stage" in got[0], got
        w("native/tests/game/test_ui.cpp", 'TEST_CASE("x (Stage 1)") {\n}\nTEST_CASE("the HUD (Stage 2)") {\n\tint y;\n}\n')
        assert "screen stage" in missing(d)[0], "a test, but not at a person's pace"
        w("native/tests/game/test_ui.cpp", 'TEST_CASE("x at a person\'s pace (Stage 1)") {\n}\nTEST_CASE("the HUD (Stage 2)") {\n\tint y;\n}\n')
        w("native/tests/game/test_ui.cpp", 'TEST_CASE("x (Stage 1)") {\n}\nTEST_CASE("the HUD by a hand at a person\'s pace (Stage 2)") {\n\tint y;\n}\n')
        pace_seen(d, [], 0)
        assert missing(d) == [], missing(d)
        # (Stage 1323) ARM's word: of this very commit, every experiment counted, the close ones on the Mac
        w("native/game/src/lab.cpp", "int z;\n")
        run("add", "-A")
        run("commit", "-q", "-m", "z")
        head = git("rev-parse", "HEAD", cwd=d).strip()
        job = lambda **k: lambda tip: {"state": "passed", "said": "x", "sha": head, "run": 7, "job": 5, **k}
        counts = lambda **k: lambda j: {"counted": ["a", "b"], "near": [], "mains": [], **k}
        good = arm_held(d, job(), counts(), ["a", "b"])
        assert good == ({"run": 7, "near": [], "mains": []}, ""), good
        for j, c, why in ((job(state="running"), counts(), "x"), (job(sha="f" * 40), counts(), "not the"),
                          (job(), counts(counted=["a"]), "all but 1 (b)"), (job(), lambda j: None, "does not say")):
            got = arm_held(d, j, c, ["a", "b"])
            assert got[0] is None and why in got[1], got
        w("native/game/src/lab.cpp", "int loose;\n")
        assert "not committed" in arm_held(d, job(), counts(), ["a", "b"])[1]
        w("native/game/src/lab.cpp", "int z;\n")
        ok, late, day = lambda root: good, float(SAMPLE_UNTIL), 86400.0
        by = []
        assert "not held" in missing(d)[0] and missing(d, by, ok, late) == [] and "ARM runner (run 7" in by[0], by
        near = lambda root: ({"run": 7, "near": ["b"], "mains": []}, "")
        assert "ONLY='b'" in missing(d, None, near, late)[0]
        pace_seen(d, ["b"], 0)
        by = []
        assert missing(d, by, near, late) == [] and "b, close to a ceiling, by the Mac" in by[0], by
        # the week's sample: three stages a day, each asked of the Mac once
        os.remove(os.path.join(d, STAMP))
        for b in ("p", "q"):
            both_kept("asked", day, branch=b)
        assert "both machines" in missing(d, None, ok, day)[0] and "both machines" in missing(d, None, ok, day)[0]
        assert [r["kind"] for r in both()] == ["asked"] * 3 and not sampled(both(), "fourth", day) and sampled(both(), "fourth", 2 * day)
        pace_seen(d, [], 0)
        by = []
        assert missing(d, by, ok, day) == [] and "by the Mac" in by[0] and both()[-1]["kind"] == "agreed"
        os.remove(os.path.join(d, STAMP))
        assert missing(d, None, ok, day) == [], "sampled once"
        # the Mac refuses what ARM passed: kept, and ARM's word taken by no ask until it is explained; main's own is no such case
        pace_seen(d, [], 1, ["a"])
        assert "tell Gate" not in missing(d, None, lambda root: ({"run": 7, "near": [], "mains": ["a"]}, ""), late)[0] and not disagreed(both())
        assert "tell Gate" not in missing(d, None, lambda root: ({"run": 7, "near": ["a"], "mains": []}, ""), late)[0] and not disagreed(both())
        assert "tell Gate" in missing(d, None, ok, late)[0] and disagreed(both())["dearer"] == ["a"]
        os.remove(os.path.join(d, STAMP))
        assert "not explained yet" in missing(d, None, ok, late)[0]
        both_kept("understood", late, why="x")
        assert missing(d, None, ok, late) == []
        del os.environ["PACE_BOTH_LOG"]
    print("ask_complete: self-test ok")
    return 0


def main(argv):
    if argv[:1] == ["--self-test"]:
        return self_test()
    if argv[:1] == ["both"]:
        for r in both():
            print(time.strftime("%m-%d %H:%M", time.gmtime(r["at"])), r["kind"], *[f"{k}={v}" for k, v in r.items() if k not in ("at", "kind")])
        return 0
    if argv[:1] == ["understood"] and len(argv) == 2:
        both_kept("understood", why=argv[1])
        return 0
    by = []
    said = missing(by=by)
    print("\n".join(by))
    for s in said:
        print(f"!! ask: {s}")
    return 1 if said else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
