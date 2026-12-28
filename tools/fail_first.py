#!/usr/bin/env python3
"""A new test is run on main without the stage (Stage 1697, docs/TDD_1697_FAIL_FIRST.md; the inbox's order, request 1857 B): one that
passes there does not show what the stage mends, and until now a reviewer had to see that by reading.

  fail_first.py              # make fail-first: the cases HEAD adds or changes, run on GitHub's runners on main's code (some 15 min)
  fail_first.py show         # what is known of each, nothing run
  fail_first.py build|cases  # the runner's two steps (tools/remote.py: the request's "prepare" and command)
  fail_first.py --self-test

The tree run is main's, with the test files the stage changes as they stand in its merge with main. Each case ends as
  failed        as a test of something new should
  passed        it needs its line in the stage's TDD: passes on base: <the case's name>: <the reason>
  not compiled  it does not compile there (it alone is taken out, the other cases of its file run): it uses what the stage adds. Told to the reviewer apart from `failed`: nothing was seen to fail
  too long      no answer in 600 s: told to the reviewer, and not asked again
  not run       no case of that name ran: it is asked again
Kept by the case's own text (inbox/fail_first/): a case not touched since is not run again."""
import hashlib
import json
import os
import re
import subprocess
import sys
import tempfile
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
ROOT = os.environ.get("CHEM_REVIEW_REPO") or os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
TOOLS = os.path.dirname(os.path.abspath(__file__))
MAIN = "origin/main"
LIST = os.path.join(".remote", "fail_first.json")
BUILT = os.path.join("native", "build-core", "fail_first.json")  # (in the kit the shard unpacks)
CASE_MOST_S = 600
CASES_MOST_S = 45 * 60
ROUNDS_MOST = 6
REASON_LEAST = 20
OUTCOMES = ("failed", "passed", "not compiled", "too long", "not run")
CASE = re.compile(r'^TEST_CASE\s*\(\s*((?:"(?:[^"\\\n]|\\.)*"\s*)+)', re.M)


class Untold(Exception):
    """What the stage's cases do on main cannot be told, and why."""


def git(*a, ok=(0,), env=None, input=None):
    r = subprocess.run(["git", "-C", ROOT, *a], capture_output=True, text=True, env=env, input=input)
    if r.returncode not in ok:
        raise Untold(f"git {' '.join(a[:3])}: {r.stderr.strip()[:300]}")
    return r.stdout


# ---- the cases a stage adds or changes

def cases_in(text):
    """{a case's name: its text} of a test file; a name that cannot be read is left out. A case ends at the first line that is `}` alone."""
    import remote
    out = {}
    for m in CASE.finditer(text):
        name = remote.case_text("".join(re.findall(r'"((?:[^"\\\n]|\\.)*)"', m[1])))
        end = text.find("\n}", m.end())
        if name is not None:
            out[name] = text[m.start():end + 2 if end >= 0 else len(text)]
    return out


def bare(text):
    """A case's text by which it is changed or not: no comment, no white space."""
    return re.sub(r"\s+", "", re.sub(r"(?m)(^|\s)//.*$", "", text))


def key(file, name, text):
    return hashlib.sha256(json.dumps([file, name, bare(text)]).encode()).hexdigest()


def merged(tip):
    """The tree of TIP merged with main, as its gate judges it."""
    r = subprocess.run(["git", "-C", ROOT, "merge-tree", "--write-tree", MAIN, tip], capture_output=True, text=True)
    if r.returncode != 0:
        raise Untold("it does not merge with main: merge main first" if r.returncode == 1 else r.stderr.strip()[:200])
    return r.stdout.split()[0]


def changed(tip="HEAD"):
    """([{file, name, key}] of the cases TIP adds or changes on main, [the test files it changes], the merged tree)."""
    tree = merged(tip)
    files = [f for f in git("diff", "--name-only", "--no-renames", "--diff-filter=d", MAIN, tree, "--", "native/tests").splitlines() if f]
    out = []
    for f in files:
        if not re.fullmatch(r"native/tests/(game/)?[^/]+\.cpp", f):
            continue
        now, was = cases_in(git("show", f"{tree}:{f}")), cases_in(git("show", f"{MAIN}:{f}", ok=(0, 128)))
        out += [{"file": f, "name": n, "key": key(f, n, t)} for n, t in now.items() if n not in was or bare(was[n]) != bare(t)]
    return out, files, tree


# ---- what is known

def folder():
    import inbox
    return os.path.join(inbox.root(), "fail_first")


def known(case):
    try:
        got = json.load(open(os.path.join(folder(), f"{case['key']}.json"), encoding="utf-8"))
        return got if got["outcome"] in OUTCOMES else None
    except (OSError, ValueError, KeyError, TypeError):
        return None


def keep(case, outcome, **more):
    os.makedirs(folder(), exist_ok=True)
    path = os.path.join(folder(), f"{case['key']}.json")
    with open(path + ".tmp", "w", encoding="utf-8") as f:
        json.dump({**case, "outcome": outcome, "at": time.time(), **more}, f, indent=1, ensure_ascii=False)
    os.replace(path + ".tmp", path)


def reasons(tree):
    """[(what a line of the stage's TDDs names, its reason)]: passes on base: <case>: <reason>."""
    papers = [f for f in git("diff", "--name-only", "--no-renames", "--diff-filter=d", MAIN, tree, "--", "docs").splitlines() if re.match(r"docs/TDD_\d+", f)]
    return [line for f in papers for line in re.findall(r"(?mi)^[-*\s]*passes on base: *(.+)$", git("show", f"{tree}:{f}"))]


def reason_for(name, lines):
    """The reason a line gives for the case NAME, "" where none does: the name whole, white space and quotes aside, then a colon."""
    flat = lambda s: re.sub(r"[\s`\"]+", " ", s).strip()
    for line in map(flat, lines):
        if line.startswith(flat(name)) and (m := re.match(r"\s*:\s*(.+)", line[len(flat(name)):])) and len(m[1].strip()) >= REASON_LEAST:
            return m[1].strip()
    return ""


def state(tip="HEAD"):
    """[{file, name, key, outcome (None: never run), reason}] of TIP's cases."""
    cases, _, tree = changed(tip)
    lines = reasons(tree) if cases else []
    return [{**c, "outcome": (known(c) or {}).get("outcome"), "reason": reason_for(c["name"], lines)} for c in cases]


def lacks(tip="HEAD"):
    """What stands in the way of a review or an ask of TIP: []; else each in a line."""
    try:
        got = state(tip)
    except Untold as e:
        return [f"what its tests do on main is not told: {e}"]
    out, never = [], [c for c in got if c["outcome"] in (None, "not run")]
    if never:
        out.append(f"{len(never)} of the {len(got)} cases it adds or changes were not run on main without it: make fail-first, in the background "
                   f"({'; '.join(c['name'][:80] for c in never[:3])}{'; ...' if len(never) > 3 else ''})")
    out += [f"this case passes on main without the stage: \"{c['name']}\" ({c['file']}). Mend it, or say why it stands in the TDD, on a line of its own: "
            f"passes on base: {c['name']}: <the reason>" for c in got if c["outcome"] == "passed" and not c["reason"]]
    return out


def told(tip="HEAD"):
    """The same for the reviewer, as facts; "" where the stage has no such case."""
    try:
        got = state(tip)
    except Untold as e:
        return f"What the stage's tests do on main without it is not known ({e})."
    if not got:
        return ""
    word = {"failed": "fails there", "passed": "PASSES there", "not compiled": "does not compile there (it uses what the stage adds), so it was not seen to fail", "too long": "gave no answer in its 600 s, so it was not seen to fail", "not run": "not run", None: "not run"}
    return ("The test cases the stage adds or changes, run by a tool on main without the stage's code:\n" + "\n".join(
        f"- {c['file']}: \"{c['name']}\": {word[c['outcome']]}" + (f"; the author: {c['reason']}" if c["reason"] else "") for c in got))


def off_for_tests():
    """The self-tests of the tools that ask this (their stages and commits are made up)."""
    globals().update(lacks=lambda *a: [], told=lambda *a: "")


# ---- the run

def tree_to_run(cases, files, tree, request):
    """A commit of main's tree with FILES as TREE has them, the request and the cases in it."""
    with tempfile.TemporaryDirectory() as d:
        env = dict(os.environ, GIT_INDEX_FILE=os.path.join(d, "index"))
        git("read-tree", MAIN, env=env)
        rows = [git("ls-tree", tree, "--", f).split("\t")[0].split() + [f] for f in files]
        given = {".remote/request.json": request, LIST: {"cases": cases}}
        for name, what in given.items():
            rows.append(["100644", "blob", git("hash-object", "-w", "--stdin", input=json.dumps(what, indent=1, ensure_ascii=False) + "\n").strip(), name])
        if not git("ls-tree", MAIN, "--", "tools/fail_first.py").strip():  # (the stage that brings this tool: its own two)
            for f in ("tools/fail_first.py", "tools/remote.py"):
                rows.append(["100644", "blob", git("hash-object", "-w", os.path.join(TOOLS, os.path.basename(f))).strip(), f])
        for mode, _, blob, name in rows:
            git("update-index", "--add", "--cacheinfo", f"{mode},{blob},{name}", env=env)
        made = git("write-tree", env=env).strip()
    return git("-c", "user.name=fail-first", "-c", "user.email=fail-first@ci.invalid", "commit-tree", made, "-p", git("rev-parse", MAIN).strip(), "-m", "remote: the stage's tests on main without it").strip()


def run():
    import remote
    git("fetch", "-q", "origin", "main", ok=(0, 1, 128))
    cases, files, tree = changed()
    ask = [c for c in cases if (known(c) or {}).get("outcome") in (None, "not run")]
    if not ask:
        print(f"fail-first: {len(cases)} cases added or changed, each known")
        return show()
    branch = git("rev-parse", "--abbrev-ref", "HEAD").strip()
    request = {"kind": "cmd", "what": f"fail-first: {len(ask)} cases of {branch} on main", "build": ["none"], "prepare": "python3 -I tools/fail_first.py build",
               "command": "python3 -I tools/fail_first.py cases", "os": "auto", "os_split": {"linux": None}, "shards": 1, "branch": branch, "made": int(time.time()),
               "worktree": os.path.basename(ROOT)}
    sha = tree_to_run(ask, files, tree, request)
    ref = remote.ref_name(branch + "-fail-first", sha)
    print(f"fail-first: {len(ask)} of {len(cases)} cases, on main at {git('rev-parse', '--short=9', MAIN).strip()}: {ref}", flush=True)
    git("push", "-q", "origin", f"{sha}:refs/heads/{ref}")
    remote.note({"command": request["command"], "items": 1, "ref": ref, "sha": sha, "head": git("rev-parse", "HEAD").strip(), "what": request["what"], "made": request["made"],
                 "same": f"fail-first {branch}", "jobs": 1, "worktree": request["worktree"], "os": ["linux"]})
    rc = remote.wait(ref)
    path = os.path.join(remote.cache_dir(), "wip", "remote", ref.replace("/", "_"))
    found = [os.path.join(d, f) for d, _, fs in os.walk(path) for f in fs if f == "fail_first.json"]
    if not found:
        print(f"!! fail-first: no answer came back (exit {rc})")
        return 2
    said = {c["key"]: c for c in json.load(open(found[0], encoding="utf-8"))["cases"]}
    for c in ask:
        got = said.get(c["key"], {})
        keep(c, got.get("outcome", "not run"), said=got.get("said", ""), run=ref, main=git("rev-parse", MAIN).strip())
    return show()


def show():
    got = state()
    for c in got:
        print(f"- {c['outcome'] or 'never run'}: {c['name']} ({c['file']})" + (f"; passes on base: {c['reason']}" if c["reason"] else ""))
    left = lacks()
    for s in left:
        print(f"!! fail-first: {s}")
    return 1 if left else 0


# ---- on the runner

def main_files(target):
    """The test files of TARGET that hold no case (doctest's main): every build needs them."""
    import remote
    d = os.path.join(ROOT, remote.TEST_DIRS[target])
    return [f for f in sorted(os.listdir(d)) if f.endswith(".cpp") and not re.search(r"\bTEST_CASE\w*\s*\(", open(os.path.join(d, f), encoding="utf-8").read())]


def apart(files, build):
    """(the FILES that do not compile, whether the rest needs the other test files to link): BUILD([files]) -> (rc, its output)."""
    rc, _ = build(files)
    if rc == 0:
        return [], False
    bad, whole = [], False
    for f in files:
        rc, text = build([f])
        if rc and re.search(r"error:", re.sub(r"collect2: error:.*", "", text)):
            bad.append(f)
        elif rc and re.search(r"undefined reference|collect2: error", text):
            whole = True
        elif rc:
            raise Untold(f"the build of {f} ended {rc}, and not on its code: {text[-600:]}")
    return bad, whole


def without(text, file, said):
    """(TEXT, a test FILE's, without the cases the compiler's errors SAID stand in; their names), or (None, []) where an error stands outside
    every case, or in none of this file's lines."""
    at = {int(n) for n in re.findall(rf"(?m)(?:^|[/ ]){re.escape(file)}:(\d+):\d+: (?:fatal )?error:", said)}
    gone = []
    for name, case in cases_in(text).items():
        start = text.count("\n", 0, text.index(case)) + 1
        mine = {n for n in at if start <= n <= start + case.count("\n")}
        if mine:
            at -= mine
            gone.append((name, case))
    if at or not gone:
        return None, []
    for _, case in gone:
        text = text.replace(case, "\n" * case.count("\n"), 1)  # (the lines after it keep their numbers)
    return text, [name for name, _ in gone]


def runner_build():
    import remote
    cases = json.load(open(os.path.join(ROOT, LIST), encoding="utf-8"))["cases"]
    env, out = remote.run_env(remote.load_request(), "linux"), {}
    jobs = remote.CORES["linux"]
    for target, where in remote.TEST_DIRS.items():
        mine = sorted({os.path.basename(c["file"]) for c in cases if os.path.dirname(c["file"]) == where})
        if not mine:
            continue
        base = main_files(target)
        log = os.path.join(ROOT, ".ci", f"fail_first-{target}.log")

        def build(files):
            open(log, "w").close()
            rc = remote.sh(remote.CONFIGURE["core"].replace(" > /dev/null", f" '-DCHEM_TEST_FILES={';'.join(base + files)}' > /dev/null")
                           + f" && cmake --build native/build-core -j {jobs} --target {target} -- -k 0", env, log)
            text = open(log, encoding="utf-8", errors="replace").read()
            print(text[-3000:], flush=True)
            return rc, text
        if build([])[0]:
            raise Untold(f"main's own {target} does not build")
        bad, whole = apart(mine, build)
        taken = {}
        for f in list(bad):
            path = os.path.join(ROOT, where, f)
            for _ in range(ROUNDS_MOST):  # (an error may hide the next one's)
                rc, said = build([f])
                if not re.search(r"error:", re.sub(r"collect2: error:.*", "", said)):
                    bad.remove(f)
                    whole = whole or bool(rc)
                    break
                left, names = without(open(path, encoding="utf-8").read(), f, said)
                if left is None:
                    break
                taken.setdefault(f, []).extend(names)
                with open(path, "w", encoding="utf-8") as o:
                    o.write(left)
        for f in bad:
            open(os.path.join(ROOT, where, f), "w").close()
        good = [f for f in mine if f not in bad]
        if good and build(good if not whole else [f for f in os.listdir(os.path.join(ROOT, where)) if f.endswith(".cpp")])[0]:
            raise Untold(f"{target} does not build with {', '.join(good)}")
        out[target] = {"good": good, "bad": bad, "taken": taken}
    with open(os.path.join(ROOT, BUILT), "w", encoding="utf-8") as f:
        json.dump(out, f)
    print(f"fail-first: {out}", flush=True)
    return 0


def outcome_of(rc, text):
    """(outcome, a line of what was said) of one case's run: RC None, no answer in its time."""
    ran = re.search(r"\[doctest\] test cases: +(\d+) \|", text)
    if rc is None:
        return "too long", f"no answer in {CASE_MOST_S} s"
    if ran and int(ran[1]) != 1:
        return "not run", f"{ran[1]} cases of its name ran"
    if rc == 0:
        return ("passed", "") if ran else ("not run", "no summary")
    line = next((x.strip() for x in text.splitlines() if re.search(r"\b(ERROR|FATAL ERROR|Assertion)\b", x)), f"ended {rc}")
    return "failed", line[:300]


def runner_cases():
    import concurrent.futures

    import remote
    cases, built = json.load(open(os.path.join(ROOT, LIST), encoding="utf-8"))["cases"], json.load(open(os.path.join(ROOT, BUILT), encoding="utf-8"))
    env, end = dict(remote.run_env(remote.load_request(), "linux"), LAB_SPARSE="3"), time.time() + CASES_MOST_S  # (sampled as the gates do)
    env.pop("LAB_THREADS", None)

    def one(c):
        target = next(t for t, where in remote.TEST_DIRS.items() if where == os.path.dirname(c["file"]))
        file = os.path.basename(c["file"])
        if file in built[target]["bad"] or c["name"] in built[target]["taken"].get(file, []):
            return {**c, "outcome": "not compiled"}
        most = min(CASE_MOST_S, end - time.time())
        if most <= 0:
            return {**c, "outcome": "not run", "said": "the run's time was up"}
        try:
            r = subprocess.run([os.path.join(ROOT, "native", "build-core", target), "-tc=" + re.sub(r"([\\,])", r"\\\1", c["name"]), f"-sf=*{file}", "-nc"],
                               cwd=ROOT, env=env, capture_output=True, text=True, errors="replace", timeout=most)
            got = outcome_of(r.returncode, r.stdout + r.stderr)
        except subprocess.TimeoutExpired:
            got = outcome_of(None, "") if most >= CASE_MOST_S else ("not run", "the run's time was up")
        return {**c, "outcome": got[0], "said": got[1]}
    with concurrent.futures.ThreadPoolExecutor(max_workers=remote.CORES["linux"]) as pool:
        got = list(pool.map(one, cases))
    for c in got:
        print(f"{c['outcome']}: {c['name']} ({c['file']}) {c.get('said', '')}", flush=True)
    with open(os.path.join(os.environ["OUT"], "fail_first.json"), "w", encoding="utf-8") as f:
        json.dump({"cases": got}, f, ensure_ascii=False)
    return 0


def self_test():
    assert outcome_of(0, "[doctest] test cases:  1 | 1 passed") == ("passed", "") and outcome_of(0, "[doctest] test cases: 0 | 0 passed")[0] == "not run"
    assert outcome_of(1, "a.cpp:3: ERROR: CHECK( x ) is NOT correct!\n[doctest] test cases: 1 | 0 passed") == ("failed", "a.cpp:3: ERROR: CHECK( x ) is NOT correct!")
    assert outcome_of(-6, "lab: Assertion `x' failed.")[0] == "failed" and outcome_of(None, "")[0] == "too long" and outcome_of(0, "")[0] == "not run"
    # one file that does not compile, one that needs the others to link, one that is well
    says = {"bad.cpp": (1, "bad.cpp:2:3: error: 'x' was not declared"), "link.cpp": (1, "undefined reference to `f()'\ncollect2: error: ld returned 1 exit status"), "ok.cpp": (0, "")}
    build = lambda files: max((says[f] for f in files), key=lambda s: s[0], default=(0, ""))
    assert apart(["bad.cpp", "link.cpp", "ok.cpp"], build) == (["bad.cpp"], True) and apart(["ok.cpp"], build) == ([], False)
    try:
        apart(["x.cpp"], lambda files: (137, "Killed"))
        raise SystemExit("a build that died was called a file that does not compile")
    except Untold:
        pass
    # the cases an error stands in go, the rest keep their lines; an error outside them: the whole file
    text = '#include "x"\nTEST_CASE("a") {\n\tslurry();\n}\n\nTEST_CASE("b") {\n\tCHECK(b);\n}\n'
    left, names = without(text, "t.cpp", "../tests/game/t.cpp:3:2: error: no member\n../tests/game/other_t.cpp:7:1: error: x\n")
    assert names == ["a"] and "slurry" not in left and left.split("\n")[6] == "\tCHECK(b);", (names, left)
    assert without(text, "t.cpp", "t.cpp:1:2: fatal error: no x") == (None, []) == without(text, "t.cpp", "ninja: error: x")
    here, inbox_at = globals()["ROOT"], os.environ.get("CHEM_INBOX")
    with tempfile.TemporaryDirectory() as d:
        repo = os.path.join(d, "repo")
        globals()["ROOT"], os.environ["CHEM_INBOX"] = repo, os.path.join(d, "inbox")

        def g(*a):
            r = subprocess.run(["git", "-c", "user.name=t", "-c", "user.email=t@t", *a], cwd=repo, capture_output=True, text=True)
            assert r.returncode == 0, (a, r.stderr)
            return r.stdout.strip()

        def put(files):
            for f, text in files.items():
                os.makedirs(os.path.dirname(os.path.join(repo, f)), exist_ok=True)
                with open(os.path.join(repo, f), "w") as o:
                    o.write(text)
            g("add", "-A"); g("commit", "-qm", "x")
        try:
            os.makedirs(repo)
            g("init", "-q", "-b", "main")
            was = 'TEST_CASE("a, \\"b\\" (Stage 1)") {\n\tCHECK(a == 1);\n}\n\nstatic int h;\n\nTEST_CASE("c (Stage 1)") {\n\tCHECK(c);\n}\n'
            put({"native/tests/t.cpp": was, "native/core/k.cpp": "old\n", "tools/fail_first.py": "x\n"})
            g("update-ref", "refs/remotes/origin/main", "HEAD")
            g("checkout", "-qb", "stage-2")
            put({"native/tests/t.cpp": was.replace("static int h;", "static int h2;").replace("CHECK(a == 1);", "CHECK(a  ==  1); // said"), "native/core/k.cpp": "new\n"})
            assert changed()[0] == [] and lacks() == [] and told() == "", "a comment, a helper: no case changed"
            put({"native/tests/t.cpp": was.replace("a == 1", "a == 2") + 'TEST_CASE("n "\n\t"two (Stage 2)") {\n\tCHECK(n);\n}\n', "native/tests/game/u.cpp": 'TEST_CASE("u (Stage 2)" * doctest::may_fail()) {\n}\n'})
            cases, files, tree = changed()
            assert [c["name"] for c in cases] == ["u (Stage 2)", 'a, "b" (Stage 1)', "n two (Stage 2)"] or [c["name"] for c in cases] == ['a, "b" (Stage 1)', "n two (Stage 2)", "u (Stage 2)"], cases
            assert "3 of the 3 cases" in lacks()[0] and "make fail-first" in lacks()[0]
            sha = tree_to_run(cases, files, tree, {"kind": "cmd"})
            assert g("show", f"{sha}:native/core/k.cpp") == "old" and "a == 2" in g("show", f"{sha}:native/tests/t.cpp") and "u (Stage 2)" in g("show", f"{sha}:native/tests/game/u.cpp")
            assert len(json.loads(g("show", f"{sha}:{LIST}"))["cases"]) == 3 and g("show", f"{sha}:tools/fail_first.py") == "x"
            by = {c["name"][0]: c for c in cases}
            keep(by["a"], "failed"); keep(by["n"], "passed"); keep(by["u"], "too long")
            assert len(lacks()) == 1 and "n two (Stage 2)" in lacks()[0] and "not seen to fail" in told() and "PASSES there" in told(), (lacks(), told())
            for line, ok in (("passes on base: n two (Stage 2): it is so", False), ("passes on base: n two: it holds what stood, for the refactoring", False),
                             ("- passes on base: `n two (Stage 2)`: it holds what stood, for the refactoring", True)):
                put({"docs/TDD_2_X.md": f"# x\n\n{line}\n"})
                assert (lacks() == []) == ok, (line, lacks())
            assert "the author: it holds what stood" in told()
            put({"native/tests/t.cpp": was.replace("a == 1", "a == 3")})
            assert "1 of the 2 cases" in lacks()[0], "changed since it was run"
            g("checkout", "-q", "main"); put({"native/tests/t.cpp": was.replace("a == 1", "a == 9")}); g("update-ref", "refs/remotes/origin/main", "HEAD"); g("checkout", "-q", "stage-2")
            assert "merge main first" in lacks()[0]
        finally:
            globals()["ROOT"] = here
            os.environ.pop("CHEM_INBOX") if inbox_at is None else os.environ.__setitem__("CHEM_INBOX", inbox_at)
    print("fail_first: self-test ok")
    return 0


def main(argv):
    try:
        if argv[:1] == ["--self-test"]:
            return self_test()
        if argv in ([], ["show"], ["build"], ["cases"]):
            return {"": run, "show": show, "build": runner_build, "cases": runner_cases}["".join(argv)]()
    except Untold as e:
        print(f"!! fail-first: {e}")
        return 2
    print(__doc__)
    return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
