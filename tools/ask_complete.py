#!/usr/bin/env python3
"""(Stage 1001, docs/TDD_1001_ASKS_COME_COMPLETE.md; the inbox, 2026-12-23) A sign-off asked complete: what the train or
main would find late, found before the ask.

- A **behaviour stage** (its branch changes the kernel, the lab, the tables or the data the lab reads) is asked only after
  every short experiment's instructions were held on what it asks (`make pace-hold`, the Mac's counts: CI counts none).
  768 landed 26.5 % dearer and was found on main; 827, 924 and 946 were found at the train or asked piecemeal.
- A **screen stage** (the screen's code or the Godot host) is asked only with a test played at a person's pace that its
  branch adds or changes (the user, since 779: screen stages are signed with person-paced control tests). The inbox still
  judges whether that test moves as a person would: the mark alone passes nothing there.

`pace_seen(root, ids, rc)` is called by check_pace's hold: it stamps what was held (the content of native/ and data/,
records aside) in native/build-core/pace_held.json. `missing(root)` says what an ask lacks ([] when complete).

    ask_complete.py [--self-test]      # what this worktree's sign-off would lack; exit 1 when something
"""
import json
import os
import re
import subprocess
import sys
import tempfile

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


def pace_seen(root, ids, rc):
    """(check_pace's hold) what was held, stamped: every short experiment's (IDS empty) or some."""
    try:
        path = os.path.join(root, STAMP)
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with open(path, "w") as f:
            json.dump({"content": fingerprint(root), "every": not ids, "ids": list(ids or []), "rc": rc}, f)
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


def missing(root=None):
    """What a sign-off asked from ROOT lacks: [] when complete."""
    root = root or ROOT
    base = base_of(root)
    if not base:
        return []
    files = changed(root, base)
    said = []
    moved = behaviour(files)
    if moved:
        try:
            stamp = json.load(open(os.path.join(root, STAMP)))
        except (OSError, ValueError):
            stamp = {}
        what = f"a behaviour stage (it changes {', '.join(moved[:3])}{' ...' if len(moved) > 3 else ''})"
        if not stamp or stamp.get("content") != fingerprint(root):
            said.append(f"{what}: every short experiment's instructions not held on what is asked: make pace-hold "
                        "(the Mac's counts; CI counts none, and main would find it after the land)")
        elif not stamp.get("every"):
            said.append(f"{what}: only {', '.join(stamp.get('ids') or [])} held: make pace-hold (every short one)")
        elif stamp.get("rc"):
            said.append(f"{what}: make pace-hold failed on what is asked: cheaper, or the records made again "
                        "(make records), before the ask")
    shown = screen(files)
    if shown and not person_tests(root, base):
        said.append(f"a screen stage (it changes {', '.join(shown[:3])}{' ...' if len(shown) > 3 else ''}): no test "
                    "played at a person's pace added or changed (a TEST_CASE named 'at a person's pace' or "
                    "'person-paced': the cursor's path in the game's view, frame by frame; the user's rule since 779)")
    return said


def self_test():
    with tempfile.TemporaryDirectory() as d:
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
    print("ask_complete: self-test ok")
    return 0


def main(argv):
    if argv[:1] == ["--self-test"]:
        return self_test()
    said = missing()
    for s in said:
        print(f"!! ask: {s}")
    return 1 if said else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
