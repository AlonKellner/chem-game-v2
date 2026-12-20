#!/usr/bin/env python3
"""(Stage 396, docs/WORKFLOW.md "CI") A branch's commit gate runs the tooling's self-tests as a train's and main's gates
check them out, so a self-test that passes only in a branch's checkout fails the branch, not a train of several.

A branch's gate checks out its merge with main, the whole history, `main` among its refs, at the commit level; a train's
checks out one commit (fetch-depth 1) on its own branch, no `main`, at the full level; main's sanitizer gates at both
levels under the asan tree's settings (tools/ci/gate_env.sh). Three of nine failed trains from 2026-12-08 on were a
self-test that passed on its branch: test_gate_cache.py's plan under the full level's environment, train.py's
self-test with no `main` ref (twice). Each of those shapes is made here: a fetch of HEAD alone into a new repository
on the branch the shape's gate is on, the build reached at its own path in it (a link), and each self-test of the
build's ctest (a name ending in `_self_test`, a tool's `--self-test`, or a `tools/test_*.py`) run in it under the shape's environment: about
a minute of entries a shape, run in parallel. Only where the branch changes what a self-test's shape is made of
(--since main's commit: the tools, the workflows, the Makefile, ctest's lists): a game stage's gate runs none.

    train_shape.py BUILD_DIR [--since REV] [--only NAME,...]     (exit 1 on any failure; each failure's output printed)
    train_shape.py --self-test
"""
import concurrent.futures
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
# (tree, level, the branch its gate runs on): a train's full gate, main's sanitizer gate (verify-main.yml's full;
# Stage 469: main.yml's commit level gone)
SHAPES = (("core", "full", "land/train"), ("asan", "full", "main"))
ENTRY_MOST_S = 300
# what a self-test's shape is made of: a change elsewhere leaves every self-test as main's gates ran it
TOOLING = ("tools/", ".github/", "Makefile", "native/CMakeLists.txt", "native/cmake/")


def tooling_changed(since, root=ROOT):
    """The files of TOOLING that HEAD changes from SINCE (every file where git cannot say)."""
    r = subprocess.run(["git", "-C", root, "diff", "--name-only", since, "HEAD"], capture_output=True, text=True)
    if r.returncode != 0:
        return ["(git diff failed: every self-test run)"]
    return [f for f in r.stdout.split() if f.startswith(TOOLING)]


def chosen(listing, only=None):
    """The listing's self-tests: (name, command, working directory, its ENVIRONMENT's pairs)."""
    out = []
    for t in listing.get("tests", []):
        name, command = t.get("name", ""), t.get("command") or []
        script = next((a for a in command if a.endswith(".py")), "")
        tool = os.path.basename(os.path.dirname(script)) == "tools"
        if not (name.endswith("_self_test") or tool and ("--self-test" in command or "self-test" in command
                                                         or re.match(r"test_.*\.py$", os.path.basename(script)))):
            continue
        if only and name not in only:
            continue
        props = {p["name"]: p["value"] for p in t.get("properties", [])}
        env = [e.split("=", 1) for e in props.get("ENVIRONMENT", []) if "=" in e]
        out.append((name, command, props.get("WORKING_DIRECTORY", ""), env))
    return out


def moved(path, root, clone):
    """PATH under ROOT, under CLONE instead (anything else as it is)."""
    if path == root:
        return clone
    if path.startswith(root + os.sep):
        return clone + path[len(root):]
    return path


def shape_env(tree, level, branch, base=None, root=ROOT):
    """The environment a shape's gate runs its entries in: the runner's (BASE), what tools/ci/gate_env.sh exports for
    TREE and LEVEL, and the ref of BRANCH."""
    out = subprocess.run(["bash", "-c", f'. tools/ci/gate_env.sh "{tree}" "{level}" && env -0'], cwd=root,
                         env=dict(base if base is not None else os.environ), capture_output=True, check=True).stdout
    env = dict(e.split("=", 1) for e in out.decode().split("\0") if "=" in e)
    env.update(GITHUB_REF=f"refs/heads/{branch}", GITHUB_REF_NAME=branch, GITHUB_HEAD_REF="")
    return env


def make_clone(clone, branch, build, root=ROOT):
    """CLONE as a gate on BRANCH checks out ROOT's HEAD: one commit, BRANCH's alone among its refs, origin as ROOT's,
    BUILD at its own path in it."""
    git = ["git", "-C", clone]
    subprocess.run(["git", "init", "-q", clone], check=True)
    subprocess.run(git + ["fetch", "-q", "--depth", "1", f"file://{root}", f"HEAD:refs/remotes/origin/{branch}"],
                   check=True)
    subprocess.run(git + ["checkout", "-q", "-B", branch, f"refs/remotes/origin/{branch}"], check=True)
    url = subprocess.run(["git", "-C", root, "remote", "get-url", "origin"], capture_output=True, text=True).stdout.strip()
    subprocess.run(git + ["remote", "add", "origin", url or f"file://{root}"], check=True)
    rel = os.path.relpath(build, root)
    if not rel.startswith(".."):
        os.makedirs(os.path.dirname(os.path.join(clone, rel)), exist_ok=True)
        os.symlink(build, os.path.join(clone, rel))


def run_one(entry, root, clone, env):
    name, command, cwd, own = entry
    command = [moved(a, root, clone) for a in command]
    # (a -D define's value too: cmake -P's scripts are given their paths so)
    command = [re.sub(r"^(-D[A-Za-z_]+=)(.*)$", lambda m: m.group(1) + moved(m.group(2), root, clone), a)
               for a in command]
    env = dict(env)
    env.update({k: moved(v, root, clone) for k, v in own})
    try:
        r = subprocess.run(command, cwd=moved(cwd, root, clone) or clone, env=env, capture_output=True, text=True,
                           timeout=ENTRY_MOST_S)
        return name, r.returncode, r.stdout + r.stderr
    except subprocess.TimeoutExpired as e:
        return name, -1, f"{e}\n"
    except OSError as e:
        return name, -1, f"{e}\n"


def run(build, only=None, shapes=SHAPES, root=ROOT, listing=None, jobs=None):
    """Every shape's self-tests; returns the failures as (shape, name, code, output)."""
    build = os.path.abspath(build)
    if listing is None:
        listing = json.loads(subprocess.run(["ctest", "--test-dir", build, "--show-only=json-v1"], check=True,
                                            capture_output=True, text=True).stdout)
    entries = chosen(listing, only)
    failures = []
    for tree, level, branch in shapes:
        label = f"{tree} {level} on {branch}"
        with tempfile.TemporaryDirectory(prefix="train_shape.") as d:
            clone = os.path.join(os.path.realpath(d), "repo")
            make_clone(clone, branch, build, root)
            env = shape_env(tree, level, branch, root=root)
            with concurrent.futures.ThreadPoolExecutor(jobs or os.cpu_count() or 4) as pool:
                done = list(pool.map(lambda e: run_one(e, root, clone, env), entries))
        bad = [(label, n, c, o) for n, c, o in done if c != 0]
        print(f"train_shape: {label}: {len(done) - len(bad)} of {len(done)} self-tests passed", flush=True)
        failures += bad
    for label, name, code, output in failures:
        tail = "\n".join(output.rstrip().splitlines()[-40:])
        # (Stage 618) the branch's own build and checkout, in that gate's shape: not main's tree (2026-12-20, Torch read
        # "as asan full on main's gate checks it out" as main's record gone stale; it was the branch's)
        print(f"\ntrain_shape: {name} failed ({code}) with this branch's build and files, checked out as {label}'s "
              f"gate would:\n{tail}", flush=True)
    return failures


def self_test():
    listing = {"tests": [
        {"name": "a_self_test", "command": ["python3", "-I", "/r/tools/a.py", "--self-test"],
         "properties": [{"name": "WORKING_DIRECTORY", "value": "/r/native/build-core"},
                        {"name": "ENVIRONMENT", "value": ["X=/r/data"]}]},
        {"name": "gate_cache_fingerprint", "command": ["python3", "-I", "/r/tools/test_gate_cache.py"]},
        {"name": "tests_only", "command": ["python3", "-I", "/r/native/tests/test_x.py"]},
        {"name": "a", "command": ["python3", "-I", "/r/tools/a.py"]},
        {"name": "land_refresh", "command": ["python3", "-I", "/r/tools/land.py", "self-test"]},
        {"name": "verify_main_rule", "command": ["python3", "-I", "/r/tools/verify_main.py", "--self-test"]},
        {"name": "g_self_test", "command": ["cmake", "-DDIR=/r/native/build-core/g", "-P", "/r/native/cmake/g.cmake"]}]}
    names = [e[0] for e in chosen(listing)]
    assert names == ["a_self_test", "gate_cache_fingerprint", "land_refresh", "verify_main_rule", "g_self_test"], names
    assert chosen(listing, {"a_self_test"})[0][3] == [["X", "/r/data"]]
    assert moved("/r/tools/a.py", "/r", "/c") == "/c/tools/a.py" and moved("/r", "/r", "/c") == "/c"
    assert moved("/rx/a", "/r", "/c") == "/rx/a" and moved("--self-test", "/r", "/c") == "--self-test"
    env = shape_env("asan", "full", "main", base={"PATH": os.environ.get("PATH", "/usr/bin:/bin")})
    assert env["GATE_LEVEL"] == "merge" and env["GATE_LIMIT_MAX_S"] == "7200" and env["GITHUB_REF"] == "refs/heads/main"
    env = shape_env("core", "commit", "x", base={"PATH": os.environ.get("PATH", "/usr/bin:/bin")})
    assert env["GATE_LEVEL"] == "commit" and "GATE_LIMIT_MAX_S" not in env and env["GITHUB_REF_NAME"] == "x"
    # a repository of two commits on a branch and main: the shape's clone holds the newest alone, on its own branch,
    # no main; a self-test that asks for main fails in it, one that does not passes; the build reached at its path
    with tempfile.TemporaryDirectory() as d:
        d = os.path.realpath(d)
        root, build = os.path.join(d, "root"), os.path.join(d, "root", "native", "build-core")
        git = ["git", "-C", root, "-c", "user.name=t", "-c", "user.email=t@t", "-c", "commit.gpgsign=false"]
        subprocess.run(["git", "init", "-q", "-b", "main", root], check=True)
        os.makedirs(os.path.join(root, "tools"))
        for n, body in (("needs_main.py", "import subprocess, sys\n"
                         "sys.exit(subprocess.run(['git', 'rev-parse', '--verify', '-q', 'main']).returncode)\n"),
                        ("test_level.py", "import os, sys\nsys.exit(0 if os.environ.get('GATE_LEVEL') == 'commit' "
                         "else 3)\n"),
                        ("reads_build.py", "import os, sys\nhere = os.path.dirname(os.path.dirname(os.path.abspath("
                         "__file__)))\nsys.exit(0 if os.path.exists(os.path.join(here, 'native', 'build-core', 'kit'))"
                         " and os.path.isdir(os.path.join(here, '.git')) else 4)\n")):
            open(os.path.join(root, "tools", n), "w").write(body)
        os.makedirs(os.path.join(root, "tools", "ci"))
        shutil.copy(os.path.join(HERE, "ci", "gate_env.sh"), os.path.join(root, "tools", "ci", "gate_env.sh"))
        subprocess.run(git + ["add", "-A"], check=True)
        subprocess.run(git + ["commit", "-q", "-m", "one"], check=True)
        subprocess.run(git + ["checkout", "-q", "-b", "stage-1"], check=True)
        subprocess.run(git + ["commit", "-q", "--allow-empty", "-m", "two"], check=True)
        os.makedirs(build)
        open(os.path.join(build, "kit"), "w").write("")
        py = sys.executable
        listing = {"tests": [
            {"name": f"{n}_self_test", "command": [py, "-I", os.path.join(root, "tools", f"{n}.py")],
             "properties": [{"name": "WORKING_DIRECTORY", "value": build if n != "needs_main" else root}]}
            for n in ("needs_main", "reads_build")] + [
            {"name": "gate_cache_fingerprint", "command": [py, "-I", os.path.join(root, "tools", "test_level.py")]}]}
        import contextlib
        import io
        with contextlib.redirect_stdout(io.StringIO()):
            failed = run(build, root=root, listing=listing, jobs=2,
                         shapes=(("core", "full", "land/train"), ("core", "commit", "main")))
        got = sorted((label, name, code) for label, name, code, _ in failed)
        assert got == [("core full on land/train", "gate_cache_fingerprint", 3),
                       ("core full on land/train", "needs_main_self_test", 1)], got
        # (the shape's clone gone, the build as it was)
        assert os.listdir(build) == ["kit"]
        one = subprocess.run(git + ["rev-parse", "main"], capture_output=True, text=True).stdout.strip()
        assert tooling_changed(one, root) == []
        open(os.path.join(root, "tools", "x.py"), "w").write("")
        open(os.path.join(root, "README"), "w").write("")
        subprocess.run(git + ["add", "-A"], check=True)
        subprocess.run(git + ["commit", "-q", "-m", "three"], check=True)
        assert tooling_changed(one, root) == ["tools/x.py"], tooling_changed(one, root)
        assert tooling_changed("0" * 40, root)[0].startswith("(git diff failed")
    print("train_shape: self-test ok")
    return 0


def main(argv):
    if argv[1:] == ["--self-test"]:
        return self_test()
    args, opts = [], {}
    rest = argv[1:]
    while rest:
        if rest[0] in ("--since", "--only") and len(rest) > 1:
            opts[rest[0]], rest = rest[1], rest[2:]
        else:
            args, rest = args + [rest[0]], rest[1:]
    if len(args) != 1:
        print(__doc__, file=sys.stderr)
        return 2
    if opts.get("--since"):
        changed = tooling_changed(opts["--since"])
        if not changed:
            print(f"train_shape: nothing of the tooling changed since {opts['--since']}: no self-test run")
            return 0
        print(f"train_shape: the tooling changed since {opts['--since']} ({', '.join(changed[:6])}"
              f"{', ...' if len(changed) > 6 else ''})", flush=True)
    only = set(opts["--only"].split(",")) if "--only" in opts else None
    return 1 if run(args[0], only) else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
