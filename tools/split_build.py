#!/usr/bin/env python3
"""(Stage 1034, docs/TDD_1034_COMPILED_SIDE_BY_SIDE.md) A game train's build dealt to four runners: gate.yml's build-linux
compiles the first part, three `compile` jobs the others, each into its compiler cache; the build takes theirs and links.
An object is keyed by all it is compiled of, so a part that never comes, or comes wrong, is compiled where it is missing.

  split_build.py due REF SHA                 "go=true" where SPLIT_LEAST sources or more must be compiled: those whose own
                                             file, or a file they include, no build whose objects are taken has as it is here
  split_build.py compile REF SHA K N [OUT]   part K of N of them, by the seconds each took before (tools/ci/compile_s.json);
                                             what was compiled is left in OUT
  split_build.py build REF SHA N             part 0, then the other parts as they come: a part is waited for no longer than
                                             part 0 took here, and not at all where its job waits for a runner or is over
  split_build.py --self-test
"""
import json
import os
import re
import subprocess
import sys
import tarfile
import tempfile
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import ci  # noqa: E402

BUILD = os.path.join(ROOT, "native", "build-core")
CACHE = os.path.expanduser("~/.cache/chem-game-v2/ccache")
SPLIT_LEAST = int(os.environ.get("CI_SPLIT_LEAST") or 150)
WAIT_LEAST_S = 45.0  # a part is waited for this long at least: its job ends with an upload
POLL_S = 8.0
MADE_OF = {"builtin_ids.hpp": "data/species.json"}  # a header made at build of a file of data/


def includes(files, read):
    """{file: the files of FILES it includes}, by the end of the path an #include names, its own folder first."""
    ends, out = {}, {}
    for f in files:
        parts = f.split("/")
        for i in range(1, len(parts)):
            ends.setdefault("/".join(parts[i:]), f)
    known = set(files)
    for f in files:
        out[f] = set()
        for name in re.findall(r'^\s*#\s*include\s+"([^"]+)"', read(f), re.M):
            beside = os.path.normpath(os.path.join(os.path.dirname(f), name))
            got = beside if beside in known else ends.get(name) or MADE_OF.get(name.split("/")[-1])
            if got:
                out[f].add(got)
    return out


def reach(f, graph):
    seen, left = {f}, [f]
    while left:
        for g in graph.get(left.pop(), ()):
            if g not in seen:
                seen.add(g)
                left.append(g)
    return seen


def to_compile(here, builds, graph):
    """The sources of HERE ({file: blob}) that none of BUILDS ([{(file, blob)}]) compiled as they are."""
    out = []
    for f in sorted(here):
        if f.startswith("native/") and f.endswith(".cpp"):
            made_of = {(g, here.get(g)) for g in reach(f, graph)}
            if not any(made_of <= b for b in builds):
                out.append(f)
    return out


def parts_of(sources, seconds, n):
    """SOURCES dealt to N parts, the dearest first, each to the part with the least so far."""
    usual = sorted(seconds.values())[len(seconds) // 2] if seconds else 1.0
    cost = lambda f: seconds.get(f, usual)
    parts, sums = [[] for _ in range(n)], [0.0] * n
    for f in sorted(sources, key=lambda f: (-cost(f), f)):
        k = min(range(n), key=lambda k: (sums[k], k))
        parts[k].append(f)
        sums[k] += cost(f)
    return parts, sums


def wanted(ref, sha):
    """The sources this checkout's build must compile, by the builds whose objects it takes."""
    lookup = lambda path: json.loads(ci.gh("api", path))
    _, of = ci.objects_picked(ref, sha, "core", lookup, str(os.environ.get("GITHUB_RUN_ID", "")))
    trees = ci.trees_of(sorted(set(filter(None, of.values()))))
    here = dict(ci.tree_here())

    def read(f):
        with open(os.path.join(ROOT, f), encoding="utf-8", errors="replace") as h:
            return h.read()
    code = [f for f in here if f.startswith("native/") and f.endswith((".cpp", ".hpp", ".h", ".inc"))]
    return to_compile(here, list(trees.values()), includes(code, read))


def objects_of(sources, database=None):
    """{source: its objects} in the build's tree, of what its programs are made of."""
    ninja = lambda *a: subprocess.run(["ninja", "-C", BUILD, *a], capture_output=True, text=True, check=True).stdout
    if database is None:
        said = ninja("-t", "compdb")
        database = json.loads(said[said.index("["):])
        used = set(ninja("-t", "inputs", "all").split("\n"))
        database = [e for e in database if e["output"] in used]
    out, want = {}, set(sources)
    for e in database:
        if e["output"].endswith(".o"):
            f = os.path.relpath(os.path.realpath(os.path.join(e.get("directory", BUILD), e["file"])), os.path.realpath(ROOT))
            if f in want:
                out.setdefault(f, []).append(e["output"])
    return out


def kept(cache):
    """The files of the compiler cache CACHE that are objects."""
    return {os.path.join(d, f) for one in os.listdir(cache) if re.fullmatch(r"[0-9a-f]", one)
            for d, _, files in os.walk(os.path.join(cache, one)) for f in files
            if f != "stats" and ".lock" not in f and ".tmp" not in f}


def compile_part(sources, jobs=4):
    objects = [o for some in objects_of(sources).values() for o in some]
    if not objects:
        return 0
    return subprocess.run(["ninja", "-C", BUILD, "-j", str(jobs), "-k", "0", *objects], stdout=subprocess.DEVNULL).returncode


def gather(waiting, state, take, limit, clock=time.time, sleep=time.sleep):
    """Each part of WAITING taken once its job is done (TAKE(k)), none waited for past LIMIT seconds, nor one whose job
    has no runner or ended with nothing. STATE(): {k: its job's status}. ([taken], {k: why not})"""
    began, got, left, why = clock(), [], list(waiting), {}
    while left:
        try:
            now = state()
        except Exception as e:  # GitHub silent: nothing to wait on
            why.update({k: f"not asked ({str(e)[:80]})" for k in left})
            break
        for k in list(left):
            if now.get(k) == "completed":
                left.remove(k)
                if take(k):
                    got.append(k)
                else:
                    why[k] = "left nothing"
            elif now.get(k) != "in_progress":
                left.remove(k)
                why[k] = f"its job is {now.get(k) or 'not there'}"
        if left and clock() - began + POLL_S > limit:
            why.update({k: f"not done after {clock() - began:.0f} s" for k in left})
            break
        if left:
            sleep(POLL_S)
    return got, why


def split(ref, sha, k, n):
    path = os.path.join(ROOT, "tools", "ci", "compile_s.json")
    seconds = json.load(open(path)) if os.path.exists(path) else {}
    sources = wanted(ref, sha)
    parts, sums = parts_of(sources, seconds, n)
    print(f"split: {len(sources)} sources to compile, part {k} of {n}: {len(parts[k])} ({sums[k]:.0f} of {sum(sums):.0f} s)", flush=True)
    return sources, parts[k]


def build(ref, sha, n):
    began = time.time()
    sources, mine = split(ref, sha, 0, n)
    if len(sources) < SPLIT_LEAST:
        print(f"split: under {SPLIT_LEAST}: the build compiles them itself", flush=True)
        return
    compile_part(mine)
    took = time.time() - began
    run, r = os.environ["GITHUB_RUN_ID"], os.environ.get("GITHUB_REPOSITORY") or ci.repo()

    def state():
        jobs = json.loads(ci.gh("api", f"repos/{r}/actions/runs/{run}/jobs?per_page=100&filter=latest"))["jobs"]
        return {int(m[1]): j["status"] for j in jobs for m in [re.search(r"compile \((\d+)\)$", j["name"])] if m}

    def take(k):
        with tempfile.TemporaryDirectory() as d:
            try:
                if subprocess.run(["gh", "run", "download", run, "-R", r, "-n", f"compiled-{k}", "-D", d], capture_output=True,
                                  timeout=120).returncode != 0:
                    return False
                with tarfile.open(os.path.join(d, "compiled.tar")) as t:
                    t.extractall(CACHE, filter="data")
            except (OSError, tarfile.TarError, subprocess.TimeoutExpired):
                return False
        print(f"split: part {k} taken", flush=True)
        return True
    got, why = gather(range(1, n), state, take, max(WAIT_LEAST_S, took))
    print(f"split: part 0 in {took:.0f} s, {len(got)} of {n - 1} parts taken in {time.time() - began - took:.0f} s more"
          + "".join(f"; part {k}: {w}" for k, w in sorted(why.items())), flush=True)


def self_test():
    """(Stage 1034)"""
    files = {"native/a/x.hpp": '#include "a/y.hpp"\n', "native/a/y.hpp": "", "native/s/one.cpp": '#include "a/x.hpp"\n',
             "native/s/two.cpp": '# include "z.hpp"\n#include <vector>\n', "native/s/z.hpp": "", "native/s/ids.cpp": '#include "chem/builtin_ids.hpp"\n'}
    graph = includes(list(files), files.get)
    assert reach("native/s/one.cpp", graph) == {"native/s/one.cpp", "native/a/x.hpp", "native/a/y.hpp"}, graph
    assert graph["native/s/two.cpp"] == {"native/s/z.hpp"} and graph["native/s/ids.cpp"] == {"data/species.json"}, graph
    here = {**{f: "1" for f in files}, "data/species.json": "1"}
    old = set(here.items())
    assert to_compile(here, [old], graph) == [] and len(to_compile(here, [], graph)) == 3
    deep = (old - {("native/a/y.hpp", "1")}) | {("native/a/y.hpp", "0")}
    assert to_compile(here, [deep], graph) == ["native/s/one.cpp"], "a header of a header"
    ids = (old - {("data/species.json", "1")}) | {("data/species.json", "0")}
    assert to_compile(here, [deep, ids], graph) == [], "each held by one build or the other"
    parts, sums = parts_of(["a", "b", "c", "d", "new"], {"a": 9.0, "b": 5.0, "c": 4.0, "d": 1.0}, 2)
    assert sorted(sum(parts, [])) == ["a", "b", "c", "d", "new"] and max(sums) - min(sums) <= 5.0, (parts, sums)
    assert parts_of([], {}, 3) == ([[], [], []], [0.0] * 3)

    def tried(states, limit, holds=(1, 2, 3)):
        now, left = [0.0], list(states)

        def state():
            one = left.pop(0) if len(left) > 1 else left[0]
            if one is None:
                raise RuntimeError("no answer")
            return dict(zip((1, 2, 3), one))
        got, why = gather((1, 2, 3), state, lambda k: k in holds, limit, lambda: now[0], lambda s: now.__setitem__(0, now[0] + s))
        return got, sorted(why), now[0]
    go, done, queued = "in_progress", "completed", "queued"
    assert tried([(go, go, go), (done, go, go), (done, done, done)], 100) == ([1, 2, 3], [], 16.0)
    assert tried([(done, queued, go), (done, queued, done)], 100) == ([1, 3], [2], 8.0), "one with no runner is not waited for"
    assert tried([(go, go, done)], 30)[:2] == ([3], [1, 2]) and tried([(go, go, done)], 30)[2] <= 30, "no longer than the limit"
    assert tried([(done, done, done)], 100, holds=(1,)) == ([1], [2, 3], 0.0), "a job that left nothing"
    assert tried([None], 100) == ([], [1, 2, 3], 0.0), "GitHub silent"
    with tempfile.TemporaryDirectory() as d:
        for f in ("0/ab/1R", "0/ab/stats", "f/2M", "chem-gen/9", "tmp/3"):
            os.makedirs(os.path.dirname(os.path.join(d, f)), exist_ok=True)
            open(os.path.join(d, f), "w").close()
        assert {os.path.relpath(f, d) for f in kept(d)} == {"0/ab/1R", "f/2M"}, kept(d)
    print("split_build: self-test ok")
    return 0


def main(argv):
    if argv == ["--self-test"]:
        return self_test()
    if len(argv) == 3 and argv[0] == "due":
        n = len(wanted(*argv[1:]))
        print(f"split: {n} sources to compile, dealt from {SPLIT_LEAST}", file=sys.stderr)
        print(f"go={'true' if n >= SPLIT_LEAST else 'false'}")
        return 0
    if len(argv) == 6 and argv[0] == "compile":
        ref, sha, k, n, out = argv[1], argv[2], int(argv[3]), int(argv[4]), argv[5]
        had = kept(CACHE)
        began = time.time()
        _, mine = split(ref, sha, k, n)
        rc = compile_part(mine)
        new = sorted(kept(CACHE) - had)
        with tarfile.open(out, "w") as t:
            for f in new:
                t.add(f, os.path.relpath(f, CACHE), recursive=False)
        print(f"split: part {k} in {time.time() - began:.0f} s (exit {rc}): {len(new)} files, {os.path.getsize(out) / 1e6:.0f} MB")
        return 0
    if len(argv) == 4 and argv[0] == "build":
        build(argv[1], argv[2], int(argv[3]))
        return 0
    print(__doc__)
    return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
