#!/usr/bin/env python3
"""What each ctest entry reaches (Stage 118, docs/WORKFLOW.md, "The result cache"): the result cache's key of an entry
by the files it reached, not by its whole binary, so a gate reruns an entry only where something it reached changed.
After a merge of main, that is the entries reaching what both sides changed.

  impact.py map BUILD_COV [--jobs N] [--regex RE]   # the coverage tree's entries run, each one's reach into the map
  impact.py show ENTRY                              # an entry's reach as the map holds it

The map (~/Library/Caches/chem-game-v2/impact.json, every worktree's; IMPACT_FILE over it): for each entry, the
sources with a line it executed (clang's source-based coverage, `llvm-cov export`), the repository's files
it opened (data/, bench/, docs/, ...) (tests/support/trace_reads.c), and its test file's content when it was mapped. The key (key_of, read by
tools/gate_cache.py) hashes, for each source reached, its content and every header its object was compiled from
(the release tree's `ninja -t deps`) and its compile command; every generated source (the embedded tables, which
are read as data, not run as code); each data file read; and the entry's arguments and environment. An entry whose
test file has changed since it was mapped (its cases may have moved: an entry is its case's place in the file), or
that has no map, is keyed by its binary as before. Main's verification (tools/verify_main.py) maps everything again.
"""
import glob
import hashlib
import json
import os
import re
import shlex
import subprocess
import sys
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
VERSION = "impact-1"


def map_file():
    if os.environ.get("IMPACT_FILE"):
        return os.environ["IMPACT_FILE"]
    base = os.path.expanduser("~/Library/Caches") if sys.platform == "darwin" else (
        os.environ.get("XDG_CACHE_HOME") or os.path.expanduser("~/.cache"))
    return os.path.join(base, "chem-game-v2", "impact.json")


def load():
    try:
        return json.load(open(map_file()))
    except (OSError, ValueError):
        return {}


def save(update):
    import fcntl
    path = map_file()
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path + ".lock", "w") as lock:
        fcntl.flock(lock, fcntl.LOCK_EX)
        m = load()
        m.update(update)
        tmp = f"{path}.{os.getpid()}.tmp"
        with open(tmp, "w") as f:
            json.dump(m, f, sort_keys=True)
        os.replace(tmp, path)


_sha = {}


def sha_file(path):
    if path not in _sha:
        try:
            with open(path, "rb") as f:
                _sha[path] = hashlib.sha256(f.read()).hexdigest()
        except OSError:
            _sha[path] = "missing"
    return _sha[path]


def test_file_of(args):
    """An entry's test source, from its --source-file=*stem.cpp: native/tests/(game/)stem.cpp."""
    for a in args:
        m = re.match(r"--source-file=\*?(.+\.cpp)$", a)
        if m:
            for d in ("native/tests", "native/tests/game"):
                p = os.path.join(ROOT, d, m.group(1))
                if os.path.exists(p):
                    return os.path.relpath(p, ROOT)
    return None


def rel(path):
    """A path as the map keeps it: the repo's relative, a build tree's generated as gen:NAME, else None."""
    path = os.path.realpath(path)
    root = os.path.realpath(ROOT)
    if "/generated/" in path:
        return "gen:" + path.split("/generated/", 1)[1]
    if path.startswith(root + os.sep):
        r = os.path.relpath(path, root)
        return None if r.startswith(("native/build", "native/extern")) else r
    return None


# ------------------------------------------------------------------------------------------------ the map


def map_tree(build, jobs, regex):
    """The coverage tree's entries run (tools/cov_launcher.sh: a profile and a read log each), then each one's reach."""
    build = os.path.abspath(build)
    out_dir = os.path.join(build, "Testing", "impact")
    listing = json.loads(subprocess.run(["ctest", "--test-dir", build, "--show-only=json-v1"], check=True,
                                        capture_output=True, text=True).stdout)
    tests = [t for t in listing["tests"] if not regex or re.search(regex, t["name"])]
    for t in tests:  # (a fresh profile for each: an earlier run's would add to it)
        for f in glob.glob(os.path.join(out_dir, t["name"], "*")):
            os.unlink(f)
    env = dict(os.environ, CHEM_COV_DIR=out_dir, CHEM_TRACE_READS_LIB=os.path.join(build, "libtrace_reads.dylib"),
               LAB_CHECK="1")
    names = "^(" + "|".join(re.escape(t["name"]) for t in tests) + ")$"
    t0 = time.time()
    subprocess.run(["ctest", "--test-dir", build, "-j", str(jobs), "-R", names, "--output-on-failure"], env=env)
    print(f"impact: {len(tests)} entries run under coverage in {int(time.time() - t0)} s", flush=True)
    profdata = subprocess.run(["xcrun", "-f", "llvm-profdata"], capture_output=True, text=True).stdout.strip() or "llvm-profdata"
    llvm_cov = subprocess.run(["xcrun", "-f", "llvm-cov"], capture_output=True, text=True).stdout.strip() or "llvm-cov"
    objects = sorted(set(glob.glob(os.path.join(build, "*.dylib")) + glob.glob(os.path.join(build, "**", "*.dylib"), recursive=True)))
    objects = [o for o in objects if not o.endswith("libtrace_reads.dylib")]
    def one(t):
        """An entry's reach from its profiles and its read log, or None."""
        name, cmd = t["name"], t.get("command") or []
        if cmd and cmd[0].endswith("cov_launcher.sh"):
            cmd = cmd[1:]  # (the launcher, then the entry's own command)
        d = os.path.join(out_dir, name)
        raws = glob.glob(os.path.join(d, "*.profraw"))
        if not cmd or not raws or not os.path.isfile(cmd[0]):
            return None  # (not a binary of the tree, or no profile: keyed as before)
        merged = os.path.join(d, "merged.profdata")
        if subprocess.run([profdata, "merge", "-sparse", "-o", merged] + raws, capture_output=True).returncode != 0:
            return None
        binaries = [cmd[0]] + [b for b in (os.path.join(build, "chem_tool"),) if os.path.isfile(b) and b != cmd[0]]
        args = [binaries[0]] + sum((["-object", b] for b in binaries[1:] + objects), [])
        r = subprocess.run([llvm_cov, "export", "-summary-only", "-instr-profile", merged] + args,
                           capture_output=True, text=True)
        if r.returncode != 0:
            return None
        sources = set()
        for datum in json.loads(r.stdout).get("data", []):
            for f in datum.get("files", []):
                if f.get("summary", {}).get("lines", {}).get("covered", 0) > 0:
                    p = rel(f["filename"])
                    if p:
                        sources.add(p)
        data = set()
        try:
            for line in open(os.path.join(d, "reads.txt")):
                p = rel(line.strip())
                if p and not p.startswith("gen:") and os.path.isfile(os.path.join(ROOT, p)):
                    data.add(p)
        except OSError:
            pass
        test_file = test_file_of(cmd[1:])
        return name, {"sources": sorted(sources), "data": sorted(data), "test_file": test_file,
                      "test_sha": sha_file(os.path.join(ROOT, test_file)) if test_file else None,
                      "version": VERSION, "at": int(time.time())}
    from concurrent.futures import ThreadPoolExecutor
    with ThreadPoolExecutor(max_workers=jobs) as pool:
        update = dict(r for r in pool.map(one, tests) if r)
    save(update)
    print(f"impact: {len(update)} entries mapped into {map_file()}", flush=True)
    return 0


# ------------------------------------------------------------------------------------------------ the key


class Deps:
    """The release tree's dependencies: each source's headers (ninja -t deps), its compile command
    (compile_commands.json), and its generated sources."""

    def __init__(self, build):
        self.build = os.path.abspath(build)
        self.root = os.path.realpath(ROOT)
        self.lines = {}
        self.of = {}
        self.command = {}
        r = subprocess.run(["ninja", "-C", self.build, "-t", "deps"], capture_output=True, text=True)
        native = os.path.join(ROOT, "native")
        current = None
        for line in r.stdout.splitlines():
            if line and not line.startswith(" "):
                # an object, CMakeFiles/<target>.dir/<path>.o: its source <path> in native/ or in the tree (generated);
                # a source two targets compile has both objects' headers (the union: never fewer)
                current = None
                m = re.match(r"CMakeFiles/[^/]+\.dir/(.+)\.o: ", line)
                if m:
                    for base in (native, self.build):
                        src = rel(os.path.join(base, m.group(1)))
                        if src and os.path.exists(os.path.join(base, m.group(1))):
                            current = self.of.setdefault(src, [])
                            break
            elif line.strip() and current is not None:
                current.append(line.strip())
        try:
            for c in json.load(open(os.path.join(self.build, "compile_commands.json"))):
                src = rel(c["file"])
                if src:
                    # (the command without the worktree's own paths: every worktree's is the same, as the build cache's)
                    self.command[src] = c.get("command", " ".join(c.get("arguments", []))).replace(ROOT, "<root>")
        except (OSError, ValueError):
            pass
        self.compiler = ""
        try:
            for line in open(os.path.join(self.build, "CMakeCache.txt")):
                if line.startswith(("CMAKE_CXX_COMPILER:", "CMAKE_BUILD_TYPE:", "CMAKE_CXX_FLAGS")):
                    self.compiler += line.strip() + "\n"
            self.compiler += subprocess.run(["c++", "--version"], capture_output=True, text=True).stdout
        except OSError:
            pass
        self.generated = sorted(glob.glob(os.path.join(self.build, "generated", "**", "*.*"), recursive=True))

    def path_of(self, dep):
        return dep if os.path.isabs(dep) else os.path.normpath(os.path.join(self.build, dep))

    def closure(self, src):
        """A source's content and its headers', and its compile command."""
        h = hashlib.sha256()
        deps = self.of.get(src)
        if deps is None:
            h.update(sha_file(os.path.join(ROOT, src) if not src.startswith("gen:") else
                              os.path.join(self.build, "generated", src[4:])).encode())
        else:
            for line in sorted(self.line_of(d) for d in deps):
                h.update(line.encode())
        h.update(self.command.get(src, "").encode())
        return h.hexdigest()

    def line_of(self, dep):
        """A header's line in a closure: by its path in the repository (the same key in every worktree) and its
        content; the toolchain's own by name (they change with the compiler, whose version the key holds)."""
        if dep not in self.lines:
            path = self.path_of(dep)
            real = os.path.realpath(path)
            inside = real.startswith(self.root + os.sep)
            r = rel(path) or (os.path.relpath(real, self.root) if inside else real)
            self.lines[dep] = f"{r}:{sha_file(path) if inside else ''}\n"
        return self.lines[dep]


def key_of(entry, impact, deps, args, environment, env):
    """An entry's key by its reach, or None: no map, an old map, or its test file changed since it was mapped."""
    m = impact.get(entry)
    if not m or m.get("version") != VERSION:
        return None
    if m.get("test_file") and sha_file(os.path.join(ROOT, m["test_file"])) != m.get("test_sha"):
        return None
    h = hashlib.sha256()
    h.update(json.dumps([VERSION, args, environment, env, deps.compiler]).encode())
    for src in m["sources"]:
        h.update(f"S {src} {deps.closure(src)}\n".encode())
    for g in deps.generated:
        h.update(f"G {os.path.relpath(g, deps.build)} {sha_file(g)}\n".encode())
    for d in m["data"]:
        h.update(f"D {d} {sha_file(os.path.join(ROOT, d))}\n".encode())
    return h.hexdigest()


def main(argv):
    if not argv or argv[0] not in ("map", "show"):
        print(__doc__)
        return 2
    if argv[0] == "show":
        print(json.dumps(load().get(argv[1]), indent=1))
        return 0
    build, jobs, regex = argv[1], os.cpu_count() or 4, ""
    rest = argv[2:]
    while rest:
        if rest[0] == "--jobs":
            jobs, rest = int(rest[1]), rest[2:]
        elif rest[0] == "--regex":
            regex, rest = rest[1], rest[2:]
        else:
            print(f"unknown option {rest[0]}")
            return 2
    return map_tree(build, jobs, regex)


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
