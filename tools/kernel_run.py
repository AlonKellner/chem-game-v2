#!/usr/bin/env python3
"""(Stage 1599, docs/TDD_1599_THE_KERNEL_RUNS_EVERY_PUZZLE.md; the user, 2026-12-26) A stage that changes the kernel (native/core)
runs every puzzle's and every experiment's test on the runners before its ask: a branch's gate leaves out the entries over
10 s, and Stage 1393's change to the solver broke puzzle 40 in one of those, found on main.

`make kernel-check` asks for the run. `make ask` names it in the request, or says there is none; the inbox's decide looks
again and warns where a stage that changes the kernel has none that passed at the commit asked. It refuses nothing.

A run counts for a commit where it ran just these tests (RE), as committed, on that commit or on one that differs from it by a
clean merge of main and generated files alone (tools/follow.py, as the review gate and the train judge it).

    kernel_run.py re            # the entries, as a regex
    kernel_run.py [COMMIT]      # what would be said of COMMIT (default: HEAD)
"""
import json
import os
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))
KERNEL = "native/core/"
# (Stage 1657) and the two-layer beaker's boil (some 9 runner-minutes): Stage 890 broke it, and a train leaves it out as too long
RE = r"^lab_tests\.([a-z_]*(puzzle|experiment)|layers_boil)"
REQUEST = ".remote/request.json"
NARROWS = ("tc", "ltc", "lsf", "sparse", "asan")  # a request with one of these ran fewer, or something else
MAIN = "origin/main"


def git(*args, cwd=ROOT):
    r = subprocess.run(["git", *args], cwd=cwd, capture_output=True, text=True)
    if r.returncode != 0:
        raise OSError(f"git {args[0]}: {r.stderr.strip()[:120]}")
    return r.stdout.strip()


def kernel_files(tip, cwd=ROOT):
    """The kernel's files TIP changes since main."""
    return [f for f in git("diff", "--name-only", git("merge-base", MAIN, tip, cwd=cwd), tip, cwd=cwd).splitlines() if f.startswith(KERNEL)]


def requests():
    """The remote runs asked on this Mac (tools/remote.py's own list), the newest first."""
    import remote
    out = []
    try:
        with open(remote.runs_log()) as f:
            for line in f:
                try:
                    out.append(json.loads(line))
                except ValueError:
                    continue  # (two written at once)
    except OSError:
        pass
    return out[::-1]


def asked_all(sha, cwd=ROOT):
    """Whether the remote run at SHA asked for every one of the tests (RE), of a tree as committed."""
    try:
        q = json.loads(git("show", f"{sha}:{REQUEST}", cwd=cwd))
        return (q.get("kind") == "check" and q.get("regex") == RE and not any(q.get(k) for k in NARROWS)
                and git("diff", "--name-only", f"{sha}^", sha, cwd=cwd).split() == [REQUEST])
    except (OSError, ValueError):
        return False


def moved(sha, tip, cwd=ROOT):
    """Whether TIP is another change than SHA: more than main merged and generated files made again."""
    if sha == tip:
        return False
    try:
        git("merge-base", "--is-ancestor", sha, tip, cwd=cwd)
    except OSError:
        return True
    import follow
    return bool(follow.follow(sha, tip, MAIN, cwd)[0])


def state(ref):
    """The newest run of REF on GitHub: (its id, "running" | "success" | "failure" ..., the entries it failed), None: none."""
    import ci
    got = json.loads(ci.gh("run", "list", "--branch", ref, "--limit", "1", "--json", "databaseId,status,conclusion"))
    if not got:
        return None
    r = got[0]
    if r["status"] != "completed":
        return r["databaseId"], "running", []
    failed = [] if r["conclusion"] == "success" else sorted({n for ns in ci.run_failures(r["databaseId"]).get("entries", {}).values() for n in ns})
    return r["databaseId"], r["conclusion"], failed


def said(tip="HEAD", cwd=ROOT, asked=None, look=None):
    """(ok, words) of TIP: (True, "") where it leaves the kernel alone; OK where every one of the tests passed on it."""
    try:
        tip = git("rev-parse", tip, cwd=cwd)
        files = kernel_files(tip, cwd)
        if not files:
            return True, ""
        what = f"it changes the kernel ({len(files)} file{'s' if len(files) > 1 else ''} of native/core)"
        line = {tip, *git("rev-list", f"{MAIN}..{tip}", cwd=cwd).split()}
        older = False
        for n in (requests if asked is None else asked)():
            if n.get("head") not in line or not asked_all(n["sha"], cwd):
                continue
            if moved(n["head"], tip, cwd):
                older = older or n["head"][:9]
                continue
            got = (look or state)(n["ref"])
            if got is None:
                continue
            run, how, failed = got
            where = f"run {run} on {n['head'][:9]}, every puzzle and experiment"
            if how == "success":
                return True, f"{what}: {where}: passed"
            if how == "running":
                return False, f"{what}: {where}: still running"
            return False, f"{what}: {where}: {how}" + (f", {len(failed)} failed: {', '.join(failed[:8])}" if failed else ", no entry named")
        return False, (f"{what} and no run of every puzzle and experiment is found at {tip[:9]}"
                       + (f" (the last was on {older}, changed since)" if older else "") + ": make kernel-check")
    except (OSError, ValueError, KeyError, RuntimeError, subprocess.CalledProcessError) as e:
        return False, f"whether it ran every puzzle and experiment could not be read ({str(e)[:120]})"


def self_test():
    import re
    import tempfile
    assert all(re.search(RE, n) for n in ("lab_tests.puzzles_1301.2", "lab_tests.puzzle_help.1", "lab_tests.experiments.7",
                                          "lab_tests.experiments_e.3", "lab_tests.tap_experiment.1",
                                          "lab_tests.layers_boil.1", "lab_tests.layers_boil_line.1", "lab_tests.layers_boil_user.3"))
    assert not any(re.search(RE, n) for n in ("lab_tests.lay.10", "lab_tests.layers.2", "chem_tests.solve.1", "verify_golden.alum.0"))
    import remote
    names = {"lab_tests.puzzles.1", "lab_tests.experiments.7", "lab_tests.layers_boil.1"}
    assert not remote.regex_unmatched(RE, names), "the remote tool reads the regex, and finds its entries"
    with tempfile.TemporaryDirectory() as d:
        g = lambda *a: git("-c", "user.name=t", "-c", "user.email=t@t", *a, cwd=d)

        def put(path, text):
            os.makedirs(os.path.dirname(os.path.join(d, path)), exist_ok=True)
            with open(os.path.join(d, path), "w") as f:
                f.write(text)
            g("add", "-A")

        def commit(path, text):
            put(path, text)
            g("commit", "-qm", path)
            return g("rev-parse", "HEAD")

        def run_at(head, dirty=False, **more):
            g("checkout", "-q", "--detach", head)
            if dirty:
                put("native/core/x.cpp", "dirty")
            put(REQUEST, json.dumps({"kind": "check", "regex": RE, **more}))
            g("commit", "-qm", "remote")
            sha = g("rev-parse", "HEAD")
            return {"head": head, "sha": sha, "ref": sha[:9]}
        g("init", "-q", "-b", "main")
        base = commit("native/core/x.cpp", "1")
        g("update-ref", "refs/remotes/origin/main", base)
        lab = commit("native/game/y.cpp", "1")
        assert said(lab, d, lambda: [], None) == (True, ""), "the kernel left alone: nothing asked"
        tip = commit("native/core/x.cpp", "2")
        full, passed = run_at(tip), lambda ref: (7, "success", [])
        ok, words = said(tip, d, lambda: [], passed)
        assert not ok and "no run of every puzzle" in words and "make kernel-check" in words, words
        ok, words = said(tip, d, lambda: [full], passed)
        assert ok and "run 7" in words and "passed" in words, words
        for less in (run_at(tip, sparse=3), run_at(tip, ltc="puzzle*"), run_at(tip, regex="^lab_tests\\.puzzles"), run_at(tip, dirty=True)):
            assert not said(tip, d, lambda: [less], passed)[0], "fewer tests, or another tree"
        ok, words = said(tip, d, lambda: [full], lambda ref: (7, "failure", ["lab_tests.puzzles_1301.2"]))
        assert not ok and "lab_tests.puzzles_1301.2" in words, words
        ok, words = said(tip, d, lambda: [full], lambda ref: (7, "running", []))
        assert not ok and "still running" in words, words
        g("checkout", "-q", "--detach", tip)
        later = commit("native/core/x.cpp", "3")
        ok, words = said(later, d, lambda: [full], passed)
        assert not ok and f"the last was on {tip[:9]}, changed since" in words, words

        def down(ref):
            raise OSError("offline")
        ok, words = said(tip, d, lambda: [full], down)
        assert not ok and "could not be read" in words, words
        g("checkout", "-q", "main")
        g("reset", "-q", "--hard", base)
        main = commit("docs/z.md", "1")
        g("update-ref", "refs/remotes/origin/main", main)
        g("checkout", "-q", "--detach", tip)
        g("merge", "-q", "--no-edit", main)
        merged = g("rev-parse", "HEAD")
        assert said(merged, d, lambda: [full], passed)[0], "main merged cleanly since: the run stands"
    print("kernel_run: self-test ok")
    return 0


def main(argv):
    if argv[:1] == ["--self-test"]:
        return self_test()
    if argv[:1] == ["re"]:
        print(RE)
        return 0
    ok, words = said(argv[0] if argv else "HEAD", os.getcwd())
    print(("" if ok else "!! ") + (words or "it leaves the kernel alone: no run is asked of it"))
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
