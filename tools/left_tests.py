#!/usr/bin/env python3
"""(Stage 1947, docs/TDD_1947_LEFT_OUT_TESTS_AT_THE_ASK.md; the Judge, 2027-01-02) What a stage's gate left out for its time, of the
tests the stage is about: named at the ask, which waits until they ran by name. Stage 1897 broke stream.9 and landed: its own gate and
its train's had left it out, and its new test with it.

    left_tests.py [COMMIT]     # what is found for COMMIT (HEAD): exit 1 where some have not run
    left_tests.py --self-test
    left_tests.py --week       # how often an ask waited for this, and how many of the runs found a fault

A test is the stage's own where
  - the change touches its file, or a header of the tests that its file includes;
  - the branch's added lines name its file (the document, the CHANGELOG entry);
  - its title ends in a stage that the changed places of the code name ("Stage 1354: its stream on its glass's own layer").
None is where the branch changes tools and documents alone.
"""
import json
import os
import re
import subprocess
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
MOST_FILES = 40  # a header that so many test files include points at none of them
CODE = ("native/core/", "native/game/", "native/capi/", "native/hosts/", "native/tables/", "native/datagen/")
JUDGED = ("native", "data", "engines")  # a run by name counts where nothing under these differs
TEST = re.compile(r"(?<![\w/])test_\w+\.cpp\b")


def git(*a, root):
    r = subprocess.run(["git", *a], cwd=root, capture_output=True, text=True, errors="replace")
    return r.stdout if r.returncode == 0 else ""


def cases(tip, root):
    """{entry: (file, title)} of TIP's doctest cases, an entry named as native/CMakeLists.txt's chem_add_cases does, its part left off."""
    out, lines = {}, {}
    for l in git("grep", "-E", "^TEST_CASE\\(", tip, "--", "native/tests/*.cpp", root=root).splitlines():
        _, path, line = l.split(":", 2)
        lines.setdefault(path, []).append(line)
    for path, heads in lines.items():
        short = re.sub(r"^test_", "", os.path.basename(path)[:-4])
        target = "lab_tests" if "/game/" in path else "chem_tests"
        for n, line in enumerate(heads, 1):
            out[f"{target}.{short}.{n}"] = (path, line.partition('"')[2].rpartition('"')[0])
    return out


def own(name):
    """An entry's name without its part (lab_tests.walls.5.3: its case's)."""
    return ".".join(name.split(".")[:3])


def pointed(tip, root, main="origin/main"):
    """({test file: why}, {stage: where}, what was cut) the branch's change up to TIP points at."""
    base = git("merge-base", main, tip, root=root).strip()
    changed = git("diff", "--name-only", base, tip, root=root).split() if base else []
    if not any(f.startswith((*CODE, "native/tests/", "data/", "engines/")) for f in changed):
        return {}, {}, []  # (tools and documents alone: no test of the game reads them, whatever file the document names)
    files = {f: "changed" for f in changed if f.startswith("native/tests/") and f.endswith(".cpp")}
    tests = git("ls-tree", "-r", "--name-only", tip, "native/tests", root=root).split()
    named, stages = set(), {}
    for l in git("diff", "-U0", base, tip, "--", "docs", "CHANGELOG.md", "GAME_SPEC.md", root=root).splitlines() if base else ():
        if l.startswith("+"):
            named |= set(TEST.findall(l))
    for f in tests:
        if os.path.basename(f) in named:
            files.setdefault(f, "named in its document")
    mine = {n for m in git("log", "--first-parent", "--no-merges", "--format=%s", f"{base}..{tip}", root=root).splitlines() for n in re.findall(r"^Stage (\d+)", m)}
    code = [f for f in changed if f.startswith(CODE)]
    at = ""
    for l in git("diff", "-U3", base, tip, "--", *code, root=root).splitlines() if code else ():
        if l.startswith("+++ "):
            at = os.path.basename(l[6:])
        elif not l.startswith(("@@", "---", "diff ", "index ")):
            for n in re.findall(r"\bStage (\d+)", l):
                if n not in mine:
                    stages.setdefault(n, at)
    cut = []
    for h in (f for f in changed if f.startswith("native/tests/") and f.endswith(".hpp")):
        name = os.path.basename(h)
        by = git("grep", "-l", "-F", f'{name}"', tip, "--", "native/tests/*.cpp", root=root).split()
        by = [b.split(":", 1)[1] for b in by]
        if len(by) > MOST_FILES:
            cut.append(f"{name} is read by {len(by)} test files: those alone are named that the stage's tests and words point at")
            continue
        for b in by:
            files.setdefault(b, f"reads {name}")
    return files, stages, cut


def about(left, tip, root, main="origin/main"):
    """({entry: why} of LEFT that the stage is about, what was cut)."""
    files, stages, cut = pointed(tip, root, main)
    known, out = cases(tip, root), {}
    for name in left:
        path, title = known.get(own(name), ("", ""))
        ended = re.search(r"\(Stage (\d+)\)$", title)
        if path in files:
            out[name] = f"{os.path.basename(path)}, {files[path]}"
        elif ended and ended.group(1) in stages:
            out[name] = f"Stage {ended.group(1)}'s, named where {stages[ended.group(1)]} changed"
    return out, cut


def samples(path, tip, root):
    """(Stage 1969) Whether the test file PATH of TIP thins its comparisons at a sampled run: sparse() is the one reader of LAB_SPARSE."""
    return bool(re.search(r"\bsparse\(\)", git("show", f"{tip}:{path}", root=root)))


def covers(request, name, known, thins=lambda path: True):
    """Whether a remote run of REQUEST (.remote/request.json) ran entry NAME, at every sample its file (THINS) names."""
    import remote
    path, title = known.get(own(name), ("", ""))
    if request.get("kind") != "check":
        return False
    if int(request.get("sparse") or 1) > 1 and thins(path):  # (Stage 1969) a check by name takes its gate's build, and is sampled as it is
        return False
    if request.get("regex"):
        return re.search(request["regex"], name) is not None
    if request.get("entries"):
        return name in request["entries"]
    if request.get("tc"):
        return name.startswith("chem_tests.") and remote.filter_matches(request["tc"], title)
    if not (request.get("lsf") or request.get("ltc")) or not name.startswith("lab_tests."):
        return False
    return (not request.get("lsf") or remote.filter_matches(remote.lsf_pattern(request["lsf"]), path)) and (
        not request.get("ltc") or remote.filter_matches(request["ltc"], title))


def trees_alike(shas, tip, root):
    """Those of SHAS whose judged directories are TIP's, asked of git in one call."""
    shas = [s for s in dict.fromkeys(shas) if s]
    r = subprocess.run(["git", "cat-file", "--batch-check=%(objectname)"], cwd=root, capture_output=True, text=True,
                       input="".join(f"{s}:{d}\n" for s in [tip, *shas] for d in JUDGED))
    got = [l if re.fullmatch(r"[0-9a-f]{40,}", l) else "" for l in r.stdout.splitlines()]  # ("... missing": a directory it has not)
    k = len(JUDGED)
    return {s for i, s in enumerate(shas, 1) if got[i * k:i * k + k] == got[:k] and any(got[:k])}


def ran(names, tip, root, notes=None, run_of=None, failures=None):
    """({entry: run} that passed by name on a tree alike, {entry: run} that failed there, [runs still going])."""
    import remote
    if notes is None:
        import ci
        notes, run_of, failures = remote.notes(), remote.run_of, lambda run: ci.run_failures(run, newest=True)
    known, ok, bad, going, thin = cases(tip, root), {}, {}, [], {}

    def thins(path):
        if path not in thin:
            thin[path] = not path or samples(path, tip, root)
        return thin[path]
    alike = trees_alike([n.get("sha", "") for n in notes[-3000:]], tip, root)
    for n in reversed(notes[-3000:]):
        want = [x for x in names if x not in ok and x not in bad]
        if not want:
            break
        sha = n.get("sha", "")
        if sha not in alike:
            continue
        try:
            request = json.loads(git("show", f"{sha}:.remote/request.json", root=root) or "{}")
        except ValueError:
            continue
        want = [x for x in want if covers(request, x, known, thins)]
        run = run_of(sha) if want else None
        if not run:
            continue
        if run.get("status") != "completed":
            going.append(str(run["id"]))
        elif run.get("conclusion") == "success":
            ok.update({x: str(run["id"]) for x in want})
        elif request.get("regex") or request.get("entries"):  # (its entries told one by one)
            got = failures(str(run["id"]))
            failed = {x for xs in (got.get("entries") or {}).values() for x in xs}
            there = {x for xs in (got.get("ran") or {}).values() for x in xs} | failed
            for x in want:
                if x in failed:
                    bad[x] = str(run["id"])
                elif x in there:
                    ok[x] = str(run["id"])
        else:
            bad.update({x: str(run["id"]) for x in want})
    return ok, bad, going


def command(names, every=False):
    """The one command that runs exactly NAMES (EVERY: at every sample, where a file of theirs thins its own)."""
    return "make remote-check RE='^(" + "|".join(re.escape(x).replace("\\_", "_") for x in sorted(names)) + ")$'" + (" SPARSE=1" if every else "")


def ledger():
    import inbox
    return os.path.join(inbox.root(), "left_tests.jsonl")


def said(run, tip="HEAD", root=ROOT, main="origin/main", left=None, by_name=None, log=True):
    """"" or why an ask waits: what gate RUN left out for its time that the stage is about and that has not passed by name."""
    tip = git("rev-parse", "-q", "--verify", f"{tip}^{{commit}}", root=root).strip()
    if not run or not tip:
        return ""
    try:
        if left is None:
            import ci
            left = lambda r: ci.run_failures(r, newest=True).get("left") or {}
        mine, cut = about(left(run).get("limit") or (), tip, root, main)
        if not mine:
            return ""
        ok, bad, going = (by_name or ran)(list(mine), tip, root)
    except Exception as e:  # (GitHub away: said, and the author asks again or says INCOMPLETE)
        return f"what its gate (run {run}) left out could not be read ({type(e).__name__}: {str(e)[:120]})"
    owed = {x: w for x, w in mine.items() if x not in ok}
    if log and (bad or owed):
        with open(ledger(), "a") as f:
            f.write(json.dumps({"at": time.time(), "tip": tip, "branch": git("symbolic-ref", "--short", "-q", "HEAD", root=root).strip(),
                                "owed": sorted(owed), "failed": bad}) + "\n")
    if not owed:
        return ""
    lines = [f"its gate left out {len(owed)} tests for their time that this stage is about, and they have not passed by name:"]
    lines += [f"    {x}: {w}" + (f" (FAILED in run {bad[x]})" if x in bad else "") for x, w in sorted(owed.items())]
    lines += [f"    {c}" for c in cut]
    if going:
        lines.append(f"    still running: {', '.join(going)}")
    rest = [x for x in owed if x not in bad]
    if rest:
        known = cases(tip, root)
        paths = {known.get(own(x), ("", ""))[0] for x in rest}
        lines.append(f"    run them: {command(rest, any(not p or samples(p, tip, root) for p in paths))}")
    return "\n".join(lines)


def week(path, now):
    rows = []
    try:
        rows = [json.loads(l) for l in open(path) if l.strip()]
    except OSError:
        pass
    rows = [r for r in rows if r["at"] > now - 7 * 86400]
    found = {(r["branch"], x) for r in rows for x in r["failed"]}
    return (f"left_tests: in 7 days {len({r['tip'] for r in rows})} asks of {len({r['branch'] for r in rows})} stages waited; "
            f"{len(found)} tests run by name failed ({', '.join(sorted(f'{b}: {x}' for b, x in found)) or 'none'})")


def self_test():
    import tempfile
    with tempfile.TemporaryDirectory(prefix="left_tests.") as d:
        run = lambda *a: subprocess.run(["git", *a], cwd=d, check=True, capture_output=True, text=True).stdout.strip()

        def put(path, text, say=None):
            os.makedirs(os.path.dirname(os.path.join(d, path)), exist_ok=True)
            with open(os.path.join(d, path), "w") as f:
                f.write(text)
            if say:
                run("add", "-A")
                run("commit", "-q", "-m", say)
            return run("rev-parse", "HEAD") if say else ""
        run("init", "-q", "-b", "main")
        run("config", "user.email", "t@t")
        run("config", "user.name", "t")
        case = lambda title: f'TEST_CASE("{title}") {{\n}}\n'
        put("native/tests/game/test_stream.cpp", case("stream: a (Stage 7)") + "int x;\n" + case("stream: on its glass's \\\"own\\\" layer (Stage 1354)"))
        put("native/tests/game/test_rows.cpp", '#include "walk.hpp"\n' + case("rows: one (Stage 8)"))
        put("native/tests/game/test_other.cpp", case("other (Stage 9)"))
        put("native/tests/game/walk.hpp", "1\n")
        put("native/tests/test_core.cpp", case("core (Stage 10)"))
        put("native/game/src/ui_compose.cpp", "a\nb\n// Stage 1354: its stream on its glass's layer\nlayer = 1;\nc\nd\ne\nf\ng\n// Stage 9: far away\n", "main")
        run("update-ref", "refs/remotes/origin/main", "HEAD")
        run("checkout", "-q", "-b", "stage-20")
        names = ["lab_tests.stream.1", "lab_tests.stream.2", "lab_tests.rows.1.3", "lab_tests.other.1", "chem_tests.core.1", "verify_golden.alum.3"]
        tip = put("native/game/src/ui_compose.cpp", "a\nb\n// Stage 1354: its stream on its glass's layer\nlayer = 2; // (Stage 20)\nc\nd\ne\nf\ng\n// Stage 9: far away\n", "Stage 20: x")
        # 1897's case: the changed place names the stage whose test it breaks; one named seven lines off is not its own
        got, cut = about(names, tip, d)
        assert got == {"lab_tests.stream.2": "Stage 1354's, named where ui_compose.cpp changed"} and not cut, got
        # tools alone, its document telling of a test: none is its own
        run("checkout", "-q", "-b", "stage-21", "main")
        put("tools/x.py", "1\n")
        assert about(names, put("docs/TDD_21.md", "1897 broke `test_other.cpp`.\n", "Stage 21: x"), d) == ({}, [])
        run("checkout", "-q", "stage-20")
        put("docs/TDD_20.md", "Tests: `test_other.cpp`.\n", "Stage 20: y")
        tip = put("native/tests/game/walk.hpp", "2\n", "Stage 20: z")
        got, cut = about(names, tip, d)
        assert got["lab_tests.other.1"] == "test_other.cpp, named in its document" and got["lab_tests.rows.1.3"] == "test_rows.cpp, reads walk.hpp", got
        assert set(got) == {"lab_tests.stream.2", "lab_tests.other.1", "lab_tests.rows.1.3"}, got
        global MOST_FILES
        was, MOST_FILES = MOST_FILES, 0
        try:
            got, cut = about(names, tip, d)
            assert "lab_tests.rows.1.3" not in got and "walk.hpp is read by 1 test files" in cut[0], (got, cut)
        finally:
            MOST_FILES = was
        # ran by name: a file, a title, a pattern; on a tree alike alone, documents apart
        def asked(request, conclusion="success", status="completed", entries=None):
            put(".remote/request.json", json.dumps({"kind": "check", **request}))
            run("add", "-f", "-A")
            sha = run("commit-tree", run("write-tree"), "-p", "HEAD", "-m", "remote")
            run("rm", "-q", "-f", "--cached", ".remote/request.json")
            os.remove(os.path.join(d, ".remote/request.json"))
            runs[sha] = {"id": len(runs) + 1, "status": status, "conclusion": conclusion}
            told[str(len(runs))] = entries or {}
            notes.append({"sha": sha, "ref": "run/x"})
        runs, told, notes = {}, {}, []
        by = lambda xs, t, r: ran(xs, t, r, notes, runs.get, told.get)
        gate = lambda run_: {"limit": names, "cover": ["lab_tests.stream.1"]}
        ask = lambda: said("77", "HEAD", d, left=gate, by_name=by, log=False)
        first = ask()
        assert "left out 3 tests" in first and "RE='^(lab_tests\\.other\\.1|lab_tests\\.rows\\.1\\.3|lab_tests\\.stream\\.2)$'" in first, first
        asked({"lsf": "test_other.cpp,test_rows.cpp"})
        second = ask()
        assert "left out 1 tests" in second and "other" not in second, second
        asked({"ltc": "stream: on its glass*"}, status="in_progress", conclusion=None)
        assert "still running: 2" in ask()
        asked({"regex": r"lab_tests\.stream\."}, conclusion="failure", entries={"entries": {"core": ["lab_tests.stream.2"]}, "ran": {"core": ["lab_tests.stream.1"]}})
        assert "FAILED in run 3" in ask() and "run them" not in ask(), ask()
        put("docs/TDD_20.md", "Tests: `test_other.cpp`. More.\n", "Stage 20: words")
        assert "FAILED in run 3" in ask()
        put("native/game/src/ui_compose.cpp", "a\nb\n// Stage 1354: its stream on its glass's layer\nlayer = 3;\n", "Stage 20: mended")
        assert "left out 3 tests" in ask(), "the runs before the mend count no more"
        asked({"regex": r"^(lab_tests\.stream\.2|lab_tests\.other\.1|lab_tests\.rows\.1\.3)$"})
        assert ask() == "", ask()
        # (Stage 1969) the run the printed command makes takes its gate's build and its sampling: it counts where the file thins nothing
        # (1889's run 53306777469); a file that does is asked at every sample, and counts at that alone
        every = r"^(lab_tests\.stream\.2|lab_tests\.other\.1|lab_tests\.rows\.1\.3)$"
        put("native/game/src/ui_compose.cpp", "a\nb\n// Stage 1354: its stream on its glass's layer\nlayer = 4;\n", "Stage 20: again")
        assert "left out 3 tests" in ask() and "SPARSE" not in ask(), ask()
        asked({"regex": every, "sparse": 3, "reuse": {"run": 1}})
        assert ask() == "", ask()
        put("native/tests/game/test_other.cpp", case("other (Stage 9)") + "for (;; i += sparse()) {}\n", "Stage 20: thins")
        assert ask().endswith("$' SPARSE=1"), ask()
        asked({"regex": every, "sparse": 3, "reuse": {"run": 1}})
        assert "left out 1 tests" in ask() and "lab_tests.other.1:" in ask() and ask().endswith("$' SPARSE=1"), ask()
        asked({"regex": every, "sparse": 1, "reuse": {"run": 1}})
        assert ask() == "", ask()
        assert said("", "HEAD", d) == "" and said("77", "HEAD", d, left=lambda r: {}, log=False) == ""
        assert "could not be read" in said("77", "HEAD", d, left=lambda r: 1 / 0, log=False)
        path = os.path.join(d, "l.jsonl")
        with open(path, "w") as f:
            for r in ({"at": 100.0, "tip": "a", "branch": "stage-1", "owed": ["x"], "failed": {}}, {"at": 9e5, "tip": "b", "branch": "stage-2", "owed": ["y"], "failed": {"y": "3"}}):
                f.write(json.dumps(r) + "\n")
        assert week(path, 9e5 + 1) == "left_tests: in 7 days 1 asks of 1 stages waited; 1 tests run by name failed (stage-2: y)", week(path, 9e5 + 1)
    print("left_tests: self-test ok")
    return 0


def main(argv):
    if argv == ["--self-test"]:
        return self_test()
    if argv == ["--week"]:
        print(week(ledger(), time.time()))
        return 0
    import ask_gate
    tip = argv[0] if argv else "HEAD"
    gate = ask_gate.look(tip)
    why = said(gate.get("run"), tip, log=False) if gate.get("run") else gate["said"]
    print(why or f"left_tests: nothing owed (gate run {gate['run']})")
    return 1 if why else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
