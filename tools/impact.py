#!/usr/bin/env python3
"""What each ctest entry reaches (Stage 118, docs/WORKFLOW.md, "The result cache"): the result cache's key of an entry
by the files it reached, not by its whole binary, so a gate reruns an entry only where something it reached changed.
After a merge of main, that is the entries reaching what both sides changed.

  impact.py map BUILD_COV [--jobs N] [--regex RE] [--stale]   # (--stale: and every entry whose map is old) the coverage tree's entries run, each one's reach into the map
  impact.py map BUILD_COV --only-stale [--against MAP] [--most S]   # (Stage 772) the entries whose map
                                                    # (MAP, or the map here) is missing or old alone; S seconds at most
  impact.py fetch --force --run ID                  # (Stage 772) the map of that run of impact.yml, any branch's
  impact.py join DIR                                # (Stage 772) a run's shards' maps and covers into the map here
  impact.py show ENTRY                              # an entry's reach as the map holds it
  impact.py map BUILD_COV ... --shard I/N           # (Stage 210, impact.yml) the I-th of N shares of the entries
  impact.py check-map FILE                          # (Stage 274) a map made whole: sources ran and files read, traced
  impact.py fetch [--force] [--cover]               # (Stage 210) the map made on GitHub's runners (impact.yml, nightly
                                                    # on main) into this machine's, an entry where it is newer; at most
                                                    # once an hour (--force: now); (Stage 305) the map alone (--cover:
                                                    # the sanitizers' cover too, 64 MB), a failure tried again in ten
                                                    # minutes, a map over two days old said

The map (~/Library/Caches/chem-game-v2/impact.json, every worktree's; IMPACT_FILE over it): for each entry, the
sources with a line it executed (clang's source-based coverage, `llvm-cov export`), the repository's files
it opened (data/, bench/, docs/, ...) (tests/support/trace_reads.c), and its test file's content when it was mapped. The key (key_of, read by
tools/gate_cache.py) hashes, for each source reached, its content and every header its object was compiled from
(the release tree's `ninja -t deps`) and its compile command; every generated source (the embedded tables, which
are read as data, not run as code; a generated header only through the sources that include it, Stage 389); each data file read; and the entry's arguments and environment. An entry whose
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


LIB_SUFFIX = ".dylib" if sys.platform == "darwin" else ".so"


def llvm_tool(name):
    """(Stage 274) llvm's NAME for the compiler that built the tree: Xcode's on macOS; on Linux the one beside clang's
    version (llvm-cov-18 for clang 18: a profile is read only by its own version's tools), else NAME."""
    if sys.platform == "darwin":
        return subprocess.run(["xcrun", "-f", name], capture_output=True, text=True).stdout.strip() or name
    import shutil
    try:
        v = re.search(r"version (\d+)", subprocess.run(["clang", "--version"], capture_output=True, text=True).stdout)
    except OSError:
        v = None
    for candidate in ([f"{name}-{v.group(1)}"] if v else []) + [name]:
        if shutil.which(candidate):
            return candidate
    return name


def map_file():
    if os.environ.get("IMPACT_FILE"):
        return os.environ["IMPACT_FILE"]
    base = os.path.expanduser("~/Library/Caches") if sys.platform == "darwin" else (
        os.environ.get("XDG_CACHE_HOME") or os.path.expanduser("~/.cache"))
    return os.path.join(base, "chem-game-v2", "impact.json")


def load_all(path=None):
    """The map with its entries that gave none (STOPPED): what makes and joins the map reads."""
    try:
        return json.load(open(path or map_file()))
    except (OSError, ValueError):
        return {}


def load(path=None):
    """The map (or the cover) as every reader has it: an entry that gave no map is not in it (Stage 879)."""
    return {n: m for n, m in load_all(path).items() if m.get("version") != STOPPED}


def save(update, path=None):
    import fcntl
    path = path or map_file()
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path + ".lock", "w") as lock:
        fcntl.flock(lock, fcntl.LOCK_EX)
        m = load_all(path)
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


def test_file_of(args, entry=""):
    """An entry's test source, from its --source-file=*stem.cpp: native/tests/(game/)stem.cpp. (Stage 919) ENTRY its name:
    a file of both binaries (test_flames.cpp, five more) is its own binary's; the lab's were taken for the core's."""
    dirs = {"chem_tests": ("native/tests",), "lab_tests": ("native/tests/game",)}.get(entry.partition(".")[0], ("native/tests", "native/tests/game"))
    for a in args:
        m = re.match(r"--source-file=\*?(.+\.cpp)$", a)
        if m:
            for d in dirs:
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


# ------------------------------------------------------------------------------------------------ the cover
# (Stage 123) What the sanitizers run. A sanitizer finds a bad access where the code that makes it runs; a long play
# runs the same step ten thousand times, and its later steps run nothing new. So main's verification runs, under the
# sanitizers, the cheapest of the entries to run that between them run every line and branch of the game's code (not
# the tests' own) that all of them run; the others' every line is run there by one chosen. A line is known by its
# text and its neighbours' (and which of the same it is in its file), not by its number: a map made at an earlier
# commit still names the same lines after code above them moved. The week's uncached run runs every entry.

COVER_VERSION = "cover-1"
PRODUCT = re.compile(r"^native/(core|game|capi|datagen|hosts/headless)/")


def cover_file(beside=None):
    return os.path.join(os.path.dirname(beside or map_file()), "cover.json")


_line_keys = {}


def line_keys(path):
    """A source's lines' keys (by number, from 1): its path, the line's text and its neighbours', which of the same."""
    if path not in _line_keys:
        try:
            lines = [l.strip() for l in open(os.path.join(ROOT, path), errors="replace").read().split("\n")]
        except OSError:
            lines = []
        seen, keys = {}, [0]
        for i, l in enumerate(lines):
            ctx = (lines[i - 1] if i else "", l, lines[i + 1] if i + 1 < len(lines) else "")
            n = seen.get(ctx, 0)
            seen[ctx] = n + 1
            keys.append(hashlib.blake2b(json.dumps([path, ctx, n]).encode(), digest_size=8).digest())
        _line_keys[path] = keys
    return _line_keys[path]


def item(key, *more):
    return int.from_bytes(hashlib.blake2b(key + json.dumps(more).encode(), digest_size=4).digest(), "little")


def items_of_lcov(text):
    """The lines run (DA, a count over 0) and the branches taken (BRDA) of the game's code, from llvm-cov's lcov."""
    out, keys, path = set(), None, None
    for line in text.splitlines():
        if line.startswith("SF:"):
            path = rel(line[3:])
            keys = line_keys(path) if path and PRODUCT.match(path) else None
        elif keys is None:
            continue
        elif line.startswith("DA:"):
            no, count = line[3:].split(",")[:2]
            if count != "0" and int(no) < len(keys):
                out.add(item(keys[int(no)]))
        elif line.startswith("BRDA:"):
            no, block, branch, taken = line[5:].split(",")[:4]
            if taken not in ("-", "0") and int(no) < len(keys):
                out.add(item(keys[int(no)], block, branch))
    return out


def encode_items(items):
    import array
    import base64
    import zlib
    xs, prev, deltas = sorted(items), 0, array.array("I")
    for x in xs:
        deltas.append(x - prev)
        prev = x
    return base64.b64encode(zlib.compress(deltas.tobytes(), 6)).decode()


def decode_items(text):
    import array
    import base64
    import itertools
    import zlib
    deltas = array.array("I")
    deltas.frombytes(zlib.decompress(base64.b64decode(text)))
    return set(itertools.accumulate(deltas))


def cover_of(entry, cover):
    """An entry's lines and branches as the cover map holds them, or None: none, an old one, or its test file changed."""
    c = cover.get(entry)
    if not c or c.get("version") != COVER_VERSION:
        return None
    m = load_cached().get(entry) or {}
    if m.get("test_file") and sha_file(os.path.join(ROOT, m["test_file"])) != c.get("test_sha"):
        return None
    return decode_items(c["items"])


_map = None


def load_cached():
    global _map
    if _map is None:
        _map = load()
    return _map


def cover_select(pool, items, cost_of, done=frozenset()):
    """Of POOL (entries, each with ITEMS[name], a set), the cheapest by COST_OF that between them hold every item any
    of them holds that DONE does not (DONE: what entries that passed at their current inputs ran). Greedy by items
    gained a second, lazily (a gain only falls), then each chosen dropped, the dearest first, whose every item another
    chosen holds. In POOL's order."""
    import heapq
    from collections import Counter
    left = set().union(*(items[n] for n in pool)) - done if pool else set()
    heap = [(-len(items[n] & left) / max(cost_of(n), 0.05), n) for n in pool]
    heapq.heapify(heap)
    chosen = []
    while left and heap:
        _, n = heapq.heappop(heap)
        gain = len(items[n] & left) / max(cost_of(n), 0.05)
        if gain <= 0:
            continue
        if heap and -heap[0][0] > gain + 1e-12:
            heapq.heappush(heap, (-gain, n))  # (stale: back with its gain now)
            continue
        chosen.append(n)
        left -= items[n]
    held = Counter(x for n in chosen for x in items[n] - done)
    for n in sorted(chosen, key=lambda n: (-cost_of(n), n)):
        mine = items[n] - done
        if all(held[x] > 1 for x in mine):
            chosen.remove(n)
            held.subtract(mine)
    keep = set(chosen)
    return [n for n in pool if n in keep]


# ------------------------------------------------------------------------------------------------ a case alone


# (Stage 919, docs/TDD_919_A_TESTS_OWN_TEXT.md) A test case is its own text and what its file holds outside every case (the
# headers, the helpers): where both are as they were when it was mapped, it reaches what it reached, whatever other case of
# the file was added, changed or moved
def cases_of(text):
    """[(a case's text, with its `// ctest:` marks)] by their order in a test file (ctest's --first), and the rest's text;
    None where the file is not of the shape every one of ours has: a case opens at a line's start and closes at a line that
    starts with a brace, with nothing else at a line's start between."""
    lines = text.split("\n")
    cases, rest, marks, i = [], [], [], 0
    while i < len(lines):
        line = lines[i]
        if line.startswith("// ctest: "):
            marks.append(line)
        elif line.startswith("TEST_CASE("):
            body = [line]
            if not (line.rstrip().endswith("}") and line.count("{") == line.count("}")):
                i += 1
                while i < len(lines) and not lines[i].startswith("}"):
                    if lines[i] and not lines[i][0].isspace() and not lines[i].startswith("//"):
                        return None
                    if lines[i].lstrip().startswith("#"):
                        return None  # (a directive in a case holds for the cases after it)
                    body.append(lines[i])
                    i += 1
                if i == len(lines) or lines[i].rstrip() != "}":
                    return None
            cases.append("\n".join(marks + body))
            marks = []
        elif re.match(r"\s*TEST_CASE", line):
            return None
        else:
            rest += marks + [line]
            marks = []
        i += 1
    rest += marks
    if not any('R"' in l for l in rest):  # (no raw string: an empty line or a comment's is no code)
        rest = [l for l in rest if l.strip() and not (l.startswith("//") and not l.endswith("\\"))]
    return cases, "\n".join(rest)


_cases = {}


def case_of(test_file, args, environment, root=None):
    """The case an entry runs, as a hash of its text, its file's outside every case and its part (LAB_PART), or None."""
    first = next((a[len("--first="):] for a in args if a.startswith("--first=")), "")
    if not test_file or not first.isdigit():
        return None
    path = os.path.join(root or ROOT, test_file)
    if path not in _cases:
        try:
            _cases[path] = cases_of(open(path, encoding="utf-8").read())
        except (OSError, ValueError):
            _cases[path] = None
    got = _cases[path]
    if got is None or not 1 <= int(first) <= len(got[0]):
        return None
    part = sorted(e for e in environment or [] if e.startswith("LAB_PART="))
    return hashlib.sha256(json.dumps([test_file, got[0][int(first) - 1], got[1], part]).encode()).hexdigest()


# ------------------------------------------------------------------------------------------------ the map


# (Stage 879) an entry that ran STOPPED_LEAST_S or more under coverage and gave no map (stopped, or failed) is written down:
# it is keyed as one the map does not hold (no reader takes this version), and not run by the stale ones' runs again until
# its test file changes or STOPPED_AGAIN_S has passed (carry_record, 150 minutes to its stop at each of them, every three hours)
STOPPED = "stopped-1"
STOPPED_AGAIN_S = 7 * 86400
STOPPED_LEAST_S = 900.0  # (one begun just before the run's stop is run again)


def seconds_in(log):
    """What each entry a ctest run began took, by its LastTest.log (one past its stop time was never begun: not in it)."""
    out, name = {}, None
    for line in log.splitlines():
        if m := re.match(r"\d+/\d+ Testing: (\S+)", line):
            name = m[1]
        elif name and (m := re.match(r"Test time =\s*([\d.]+) sec", line)):
            out[name], name = float(m[1]), None
    return out


def environment_of(t):
    """A listed entry's environment (ctest's JSON)."""
    return next((p["value"] for p in t.get("properties", []) if p["name"] == "ENVIRONMENT"), None)


def stale(name, args, impact, cover, now_s=None):
    """(Stage 126) An entry whose map is missing, of another version, or made before its test file last changed (its
    reach, or its lines, may have moved): mapped again though it did not run (its pass came from the cache)."""
    m, c = impact.get(name), cover.get(name)
    test_file = test_file_of(args, name)
    now = sha_file(os.path.join(ROOT, test_file)) if test_file else None
    if m and m.get("version") == STOPPED and m.get("test_sha") == now:
        return (time.time() if now_s is None else now_s) - m.get("at", 0) >= STOPPED_AGAIN_S
    return (not m or m.get("version") != VERSION or m.get("test_sha") != now or not c
            or c.get("version") != COVER_VERSION or c.get("test_sha") != now)


def carried(entries, impact, cover, now_s=None):
    """(Stage 929) Of ENTRIES (name, arguments, environment), those whose test file changed since they were mapped while
    their case did not (case_of), by the map's entry of that case, whatever its name was: ({name: map}, {name: cover}), as
    they would be written at the file as it is. One without a cover of the same moment is left out, and one measured over
    MAP_OLD_S ago (`mapped`, kept from one carrying to the next): they are mapped again, as what it calls may call more."""
    by, now_s = {}, time.time() if now_s is None else now_s
    for n, m in impact.items():
        c = cover.get(n)
        if (m.get("case") and m.get("version") == VERSION and c and c.get("version") == COVER_VERSION
                and c.get("test_sha") == m.get("test_sha") and now_s - m.get("mapped", m.get("at", 0)) <= MAP_OLD_S):
            by[m["case"]] = n
    maps, covers = {}, {}
    for name, args, environment in entries:
        if not stale(name, args, impact, cover):
            continue
        test_file = test_file_of(args, name)
        was = by.get(case_of(test_file, args, environment))
        if was is not None:
            now = sha_file(os.path.join(ROOT, test_file))
            maps[name] = {"mapped": impact[was].get("at", 0), **impact[was], "test_sha": now, "at": int(now_s)}
            covers[name] = {**cover[was], "test_sha": now}
    return maps, covers


def binaries_of(cmd, build):
    """(Stage 772) The tree's binaries an entry's command runs: its first word, or, a script's (sh -c, an experiment's golden
    record; the carry's), the executables of the tree its words name."""
    if os.path.abspath(cmd[0]).startswith(build + os.sep):
        return [cmd[0]] if os.path.isfile(cmd[0]) else []
    found = []
    for a in cmd[1:]:
        for p in re.findall(re.escape(build + os.sep) + r"[\w./+-]+", a):
            if p not in found and os.path.isfile(p) and os.access(p, os.X_OK):
                found.append(p)
    return found


def seconds_of():
    """(Stage 772) What an entry takes on a runner, by what a cost is kept under (tools/ci/costs_seed.json: a case's own
    label, else the entry's name)."""
    try:
        return json.load(open(os.path.join(ROOT, "tools", "ci", "costs_seed.json")))["build-core"]
    except (OSError, ValueError, KeyError):
        return {}


def share_of(tests, i, n, seconds):
    """(Stage 772) Share I of N of TESTS: the longest first, each to the share with least (every N-th by name gave one
    shard 27 minutes and another 206)."""
    def cost(t):
        labels = next((p["value"] for p in t.get("properties", []) if p["name"] == "LABELS"), []) or []
        return seconds.get(next((l for l in labels if l.startswith("case:")), t["name"]), 1.0) + 0.5  # (its coverage read)
    load_of, mine = [0.0] * n, []
    for t in sorted(tests, key=lambda t: (-cost(t), t["name"])):
        k = min(range(n), key=lambda k: (load_of[k], k))
        load_of[k] += cost(t)
        if k == i:
            mine.append(t)
    return mine


ENTRY = re.compile(r"^(?:lab|chem)_tests\.\w+\.(\d+)(?:\.(\d+))?$")  # (native/CMakeLists.txt, chem_add_cases)


def cases_told(m, root=None):
    """(Stage 919) The entries of map M that have no `case` yet, with it, where this checkout holds their test file as it
    was when they were mapped: {name: entry}. The case's place is in the entry's name, its part of N by the case's mark."""
    out = {}
    for name, e in m.items():
        at = ENTRY.match(name)
        path = os.path.join(root or ROOT, e.get("test_file") or "")
        own = "native/tests" + ("/game" if name.startswith("lab_tests.") else "")
        if not at or not e.get("test_file") or os.path.dirname(e["test_file"]) != own or e.get("case") or e.get("version") != VERSION or sha_file(path) != e.get("test_sha"):
            continue
        env = None
        if at[2] is not None:
            texts = (cases_of(open(path, encoding="utf-8").read()) or [[]])[0]
            parts = re.search(r"^// ctest: parts (\d+)$", (texts[int(at[1]) - 1:] or [""])[0], re.M)
            if not parts:
                continue
            env = [f"LAB_PART={at[2]}/{parts[1]}"]
        case = case_of(e["test_file"], [f"--first={at[1]}"], env, root)
        if case:
            out[name] = {**e, "case": case}
    return out


def join_shards(d):
    """(Stage 772) The maps and covers under D (a run's shards' artifacts) into this map, an entry where it is newer."""
    maps, covers = {}, {}
    for root, _, files in os.walk(d):
        if "impact.json" in files:
            maps.update(load_all(os.path.join(root, "impact.json")))
        if "cover.json" in files:
            covers.update(load(os.path.join(root, "cover.json")))
    save(newer(maps, load_all()))
    save(newer(covers, load(cover_file())), cover_file())
    told = cases_told(load_all())
    save(told)
    print(f"impact: {len(told)} entries told their case (Stage 919)")
    print(f"impact: {len(maps)} entries joined, {len(load())} in the map")
    return 0 if load() else 1


def map_tree(build, jobs, regex, also_stale=False, shard=None, most=0, only_stale=False, against=None):
    """The coverage tree's entries run (tools/cov_launcher.sh: a profile and a read log each), then each one's reach."""
    build = os.path.abspath(build)
    out_dir = os.path.join(build, "Testing", "impact")
    listing = json.loads(subprocess.run(["ctest", "--test-dir", build, "--show-only=json-v1"], check=True,
                                        capture_output=True, text=True).stdout)
    impact_now, cover_now = (load_all(against), load(cover_file(against))) if also_stale else ({}, {})

    def own(t):
        """An entry's binary of the tree (its launcher left out) and its arguments, or None: not a binary (a script)."""
        cmd = t.get("command") or []
        cmd = cmd[1:] if cmd and cmd[0].endswith("cov_launcher.sh") else cmd
        return cmd if cmd and binaries_of(cmd, build) else None
    if only_stale:  # (Stage 929) a case as it was when it was mapped keeps its map: said by the first share, for all
        maps, covers = carried([(t["name"], own(t)[1:], environment_of(t)) for t in listing["tests"] if own(t)], impact_now, cover_now)
        print(f"impact: {len(maps)} entries keep their map, their file changed and their case not (Stage 929)", flush=True)
        impact_now.update(maps)
        cover_now.update(covers)
        if not shard or shard[0] == 0:
            save(maps)
            save(covers, cover_file())
    tests = [t for t in listing["tests"] if (not regex and not only_stale) or (regex and re.search(regex, t["name"]))
             or (also_stale and own(t) and stale(t["name"], own(t)[1:], impact_now, cover_now))]
    if shard:  # (Stage 210) one of N shares, every N-th by name
        i, n = shard
        tests = share_of(tests, i, n, seconds_of())
    for t in tests:  # (a fresh profile for each: an earlier run's would add to it)
        for f in glob.glob(os.path.join(out_dir, t["name"], "*")):
            os.unlink(f)
        os.makedirs(os.path.join(out_dir, t["name"]), exist_ok=True)  # (Stage 772: a script entry's, no launcher's)
    env = dict(os.environ, CHEM_COV_DIR=out_dir, CHEM_TRACE_READS_LIB=os.path.join(build, "libtrace_reads" + LIB_SUFFIX),
               LAB_CHECK="1")
    # (Stage 190) by a file of their names: a regular expression of past about 1,500 is "too big" for ctest, which then
    # runs nothing (the week's whole map and the stale ones' were empty)
    listed = os.path.join(build, "Testing", "impact_run.txt")
    os.makedirs(os.path.dirname(listed), exist_ok=True)
    with open(listed, "w") as f:
        f.write("".join(t["name"] + "\n" for t in tests))
    t0 = time.time()
    # (Stage 772) MOST seconds for them all: what has not run by then is keyed as before, and what has is mapped (a shard
    # that met its job's limit, 2026-12-21, lost its 412 entries of 414, and the night's seven other shards with it)
    until = ["--stop-time", time.strftime("%H:%M:%S", time.localtime(t0 + most))] if most else []
    subprocess.run(["ctest", "--test-dir", build, "-j", str(jobs), "--tests-from-file", listed, "--output-on-failure"] + until, env=env)
    print(f"impact: {len(tests)} entries run under coverage in {int(time.time() - t0)} s", flush=True)
    failed = set()
    try:
        with open(os.path.join(build, "Testing", "Temporary", "LastTestsFailed.log")) as f:
            failed = {line.strip().partition(":")[2] for line in f}
    except OSError:
        pass
    profdata, llvm_cov = llvm_tool("llvm-profdata"), llvm_tool("llvm-cov")
    objects = sorted(set(glob.glob(os.path.join(build, "*" + LIB_SUFFIX)) + glob.glob(os.path.join(build, "**", "*" + LIB_SUFFIX), recursive=True)))
    objects = [o for o in objects if not o.endswith("libtrace_reads" + LIB_SUFFIX)]
    def one(t):
        """An entry's reach from its profiles and its read log, or None."""
        name, cmd = t["name"], t.get("command") or []
        if cmd and cmd[0].endswith("cov_launcher.sh"):
            cmd = cmd[1:]  # (the launcher, then the entry's own command)
        d = os.path.join(out_dir, name)
        raws = glob.glob(os.path.join(d, "*.profraw"))
        own_binaries = [os.path.abspath(b) for b in binaries_of(cmd, build)] if cmd else []
        if not own_binaries or not raws:
            return None  # (no binary of the tree run, or no profile: keyed as before)
        # (Stage 772) a script's reach is of all it ran: one that failed or was stopped, or whose reads were not traced
        # (macOS's sh takes no inserted library), is keyed as before
        script = os.path.abspath(cmd[0]) not in own_binaries
        if script and (name in failed or not os.path.exists(os.path.join(d, "reads.txt"))):
            return None
        merged = os.path.join(d, "merged.profdata")
        if subprocess.run([profdata, "merge", "-sparse", "-o", merged] + raws, capture_output=True).returncode != 0:
            return None
        binaries = own_binaries + [b for b in (os.path.join(build, "chem_tool"),) if os.path.isfile(b) and b not in own_binaries]
        args = [binaries[0]] + sum((["-object", b] for b in binaries[1:] + objects), [])
        r = subprocess.run([llvm_cov, "export", "-summary-only", "-instr-profile", merged] + args,
                           capture_output=True, text=True)
        if r.returncode != 0:
            return None
        # (Stage 123) the lines and branches of the game's code it ran, for which entries the sanitizers run
        lc = subprocess.run([llvm_cov, "export", "-format=lcov", "-instr-profile", merged] + args,
                            capture_output=True, text=True)
        cover = encode_items(items_of_lcov(lc.stdout)) if lc.returncode == 0 else None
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
        test_file = test_file_of(cmd[1:], name)
        test_sha = sha_file(os.path.join(ROOT, test_file)) if test_file else None
        return name, {"sources": sorted(sources), "data": sorted(data), "test_file": test_file,
                      "test_sha": test_sha, "version": VERSION, "at": int(time.time()),
                      "case": case_of(test_file, cmd[1:], environment_of(t))}, (
            {"items": cover, "test_sha": test_sha, "version": COVER_VERSION} if cover is not None else None)
    from concurrent.futures import ThreadPoolExecutor
    with ThreadPoolExecutor(max_workers=jobs) as pool:
        mapped = [r for r in pool.map(one, tests) if r]
    update = {n: m for n, m, _ in mapped}
    if only_stale:  # (Stage 879) the whole map's run keeps what the map before it says of one that failed there
        try:
            took = seconds_in(open(os.path.join(build, "Testing", "Temporary", "LastTest.log"), errors="replace").read())
        except OSError:
            took = {}
        for t in tests:
            if took.get(t["name"], 0.0) >= STOPPED_LEAST_S and t["name"] in failed and t["name"] not in update:
                f = test_file_of(own(t)[1:], t["name"]) if own(t) else None
                update[t["name"]] = {"version": STOPPED, "test_file": f, "at": int(time.time()),
                                     "test_sha": sha_file(os.path.join(ROOT, f)) if f else None}
                print(f"impact: {t['name']} gave no map in {took[t['name']]:.0f} s: not run again for it within {STOPPED_AGAIN_S // 86400} days", flush=True)
    save(update)
    save({n: c for n, _, c in mapped if c is not None}, cover_file())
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

    def closure(self, src, itself=True):
        """A source's content (not where ITSELF is False: Stage 919) and its headers', and its compile command."""
        h = hashlib.sha256()
        deps = self.of.get(src)
        if deps is None:
            h.update(sha_file(os.path.join(ROOT, src) if not src.startswith("gen:") else
                              os.path.join(self.build, "generated", src[4:])).encode())
        else:
            for line in sorted(self.line_of(d) for d in deps):
                if itself or not line.startswith(src + ":"):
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


GENERATED_SOURCES = (".cpp", ".cc", ".c")


def key_of(entry, impact, deps, args, environment, env, also=()):
    """An entry's key by its reach, or None: no map, an old map, or its test file changed since it was mapped."""
    m = impact.get(entry)
    if not m or m.get("version") != VERSION:
        return None
    if m.get("test_file") and sha_file(os.path.join(ROOT, m["test_file"])) != m.get("test_sha"):
        return None
    h = hashlib.sha256()
    # (Stage 772: the arguments and the environment without the worktree's own path: a script entry names its binary whole)
    said = [[a.replace(ROOT, "<root>") for a in v] if isinstance(v, list) else v for v in (args, environment)]
    h.update(json.dumps([VERSION, *said, env, deps.compiler]).encode())
    for src in m["sources"]:
        h.update(f"S {src} {deps.closure(src)}\n".encode())
    for g in deps.generated:
        # (Stage 389) a generated source alone: its tables are read as data, never a line run, so no map holds them;
        # a generated header or .inc enters by the closure of each source that includes it (ninja -t deps)
        if not g.endswith(GENERATED_SOURCES):
            continue
        h.update(f"G {os.path.relpath(g, deps.build)} {sha_file(g)}\n".encode())
    for d in sorted(set(m["data"]) | set(also)):  # (Stage 772: ALSO, the files a script entry's labels say it reads)
        h.update(f"D {d} {sha_read(entry, d)}\n".encode())
    return h.hexdigest()


_by_case = {}


def case_key_of(entry, impact, deps, args, environment, env):
    """(Stage 919) An entry's key by its case's own text and what the case reaches, or None: the map has no such case (by
    its text, not its name: a case added above it moves its name), or its test source's headers are not known. Beside
    key_of's, never in its place: a pass at either is a pass."""
    test_file = test_file_of(args, entry)
    case = case_of(test_file, args, environment)
    if case is None or test_file not in deps.of:
        return None
    if _by_case.get("map") is not impact:
        _by_case.update(map=impact, by={m["case"]: m for m in impact.values() if m.get("case") and m.get("version") == VERSION})
    m = _by_case["by"].get(case)
    if m is None:
        return None
    said = [a.replace(ROOT, "<root>") for a in args if not a.startswith(("--first=", "--last="))]
    h = hashlib.sha256()
    h.update(json.dumps(["case", VERSION, case, said, [e.replace(ROOT, "<root>") for e in environment or []], env, deps.compiler]).encode())
    for src in m["sources"]:
        h.update(f"S {src} {deps.closure(src, src != test_file)}\n".encode())
    for g in deps.generated:
        if g.endswith(GENERATED_SOURCES):
            h.update(f"G {os.path.relpath(g, deps.build)} {sha_file(g)}\n".encode())
    for d in sorted(m["data"]):
        h.update(f"D {d} {sha_file(os.path.join(ROOT, d))}\n".encode())
    return h.hexdigest()


# (Stage 772, docs/TDD_772_THE_MAP_WHOLE.md) The files that hold every experiment's row, by experiment: an experiment's
# replay (verify_golden.ID, its parts and person run, verify_keys.ID) is played from its own row alone (lab::verify
# with ids given opens no other's), so its key holds its row and the file's other fields. One experiment added moved every
# replay's key (Stage 719: 100 replays, 127 minutes of a runner's cores)
BY_EXPERIMENT = ("data/experiments.json", "data/times.json", "data/pace.json", "bench/verify/parts.json")
REPLAY = re.compile(r"^verify_(?:golden|keys)\.([^.]+)(?:\.|$)")
_docs = {}


def sha_read(entry, d):
    """A file ENTRY read, as its key holds it: an experiment's replay's shared files by its own row, any other whole."""
    path = os.path.join(ROOT, d)
    replay = REPLAY.match(entry)
    if replay is None or d not in BY_EXPERIMENT:
        return sha_file(path)
    if sha_file(path) not in _docs:
        try:
            _docs[sha_file(path)] = json.load(open(path))
        except (OSError, ValueError):
            _docs[sha_file(path)] = None
    own = row_of(_docs[sha_file(path)], replay.group(1), d.endswith("parts.json"))
    return sha_file(path) if own is None else hashlib.sha256(json.dumps(own, sort_keys=True).encode()).hexdigest()


def row_of(doc, experiment, bare=False):
    """DOC (a file of BY_EXPERIMENT) with EXPERIMENT's row alone (BARE: the rows are the document itself), or None
    where it is not of the shape known: the file whole."""
    if not isinstance(doc, dict):
        return None
    if bare:
        return {experiment: doc.get(experiment)}
    rows = doc.get("experiments")
    if isinstance(rows, dict):
        return {**doc, "experiments": {experiment: rows.get(experiment)}}
    if isinstance(rows, list) and all(isinstance(r, dict) for r in rows):
        return {**doc, "experiments": [r for r in rows if r.get("id") == experiment]}
    return None


def newer(theirs, ours):
    """(Stage 210) The entries of THEIRS (a map or a cover) newer than OURS' (by `at`; a cover entry by its test file's
    content and version, taken when ours has none or differs)."""
    out = {}
    for name, e in theirs.items():
        mine = ours.get(name)
        if mine is None or ("at" in e and e.get("at", 0) > mine.get("at", 0)) or (
                "at" not in e and (e.get("test_sha"), e.get("version")) != (mine.get("test_sha"), mine.get("version"))):
            out[name] = e
    return out


FETCH_EVERY_S = 3600   # a fetched map is asked again after an hour
FETCH_RETRY_S = 600    # (Stage 305) a failed fetch, after ten minutes (it was tried at every make quick)
FETCH_LIST_S = 30      # the newest run asked
FETCH_DOWNLOAD_S = 120  # its artifacts fetched (the map alone: a few MB; Stage 210's 20 s held the map and the cover,
                        # 64 MB, and never once finished: this machine's map stood at 2026-12-05 until Stage 305)
MAP_OLD_S = 2 * 86400  # (Stage 305) a map older than this is said: a key by reach on an old map can miss what an
                       # entry has come to reach since


FETCH_RUNS = 12  # (Stage 415) how many of impact.yml's newest runs are looked through for a map


def fetch(force=False, cover=False, now=None, gh=None, run=None):
    """(Stage 210) The newest map impact.yml made into this machine's (IMPACT_FILE, the runners' gates: their own):
    main's verification no longer runs here. (Stage 305) The map alone, unless COVER; returns 0, or 1 where it was not
    fetched (said); the map's age said where it is over MAP_OLD_S. (Stage 772) RUN: that run's, on any branch (a map is
    good wherever its entries' test files are the same)."""
    now = time.time() if now is None else now
    stamp = os.path.join(os.path.dirname(map_file()), "impact_fetched.json")
    try:
        last = json.load(open(stamp))
    except (OSError, ValueError):
        last = {}
    if not force and (now - last.get("checked", 0) < FETCH_EVERY_S or now - last.get("failed", 0) < FETCH_RETRY_S):
        return 0

    def run_gh(*args, timeout=FETCH_LIST_S):
        return subprocess.run(["gh", *args], cwd=ROOT, capture_output=True, text=True, timeout=timeout)
    gh = gh or run_gh

    def failed(why):
        print(f"impact: the map not fetched ({why})" + age_said(now))
        os.makedirs(os.path.dirname(stamp), exist_ok=True)
        json.dump({**last, "failed": now}, open(stamp, "w"))
        return 1
    try:
        # (Stage 415) the newest run that holds a map: a night whose main was mapped already ends with no map made, its
        # run a success (impact.yml's decide); 12-12's was taken as the newest, and every gate that day keyed every entry
        # by its binary (407's train ran 2,313 entries of 2,476)
        r = subprocess.CompletedProcess([], 0, json.dumps([{"databaseId": int(run)}])) if run else gh("run", "list", "--workflow", "impact.yml", "--branch", "main", "--status", "completed", "--limit",
               str(FETCH_RUNS), "--json", "databaseId,createdAt")
        runs = json.loads(r.stdout) if r.returncode == 0 else []
        if not runs:
            return failed("no map made on GitHub's runners yet (impact.yml), or GitHub not reached")
        tried, took = [], None
        for one in runs:
            run = one["databaseId"]
            if run == last.get("run") and not force:
                took = one  # (the newest with a map is the one here already)
                break
            import tempfile
            with tempfile.TemporaryDirectory() as d:
                pattern = ["-p", "impact-*"] + (["-p", "cover-*"] if cover else [])
                if gh("run", "download", str(run), *pattern, "-D", d, timeout=FETCH_DOWNLOAD_S).returncode != 0:
                    tried.append(f"run {run}'s artifacts")
                    continue
                maps, covers = {}, {}
                for root, _, files in os.walk(d):
                    if "impact.json" in files:
                        maps.update(load_all(os.path.join(root, "impact.json")))
                    if "cover.json" in files:
                        covers.update(load(os.path.join(root, "cover.json")))
                if not maps:
                    tried.append(f"run {run} holds no map")
                    continue
                m = newer(maps, load_all())
                save(m)
                if covers:
                    save(newer(covers, load(cover_file())), cover_file())
                print(f"impact: run {run}'s map ({one.get('createdAt', '')}): {len(m)} entries, {len(maps)} in "
                      f"the run" + (f", the cover's {len(covers)}" if covers else "")
                      + (f" (newer, without one: {', '.join(tried)})" if tried else ""))
                took = one
                break
        if took is None:
            return failed("; ".join(tried))
        os.makedirs(os.path.dirname(stamp), exist_ok=True)
        json.dump({"checked": now, "run": took["databaseId"], "made": took.get("createdAt", "")}, open(stamp, "w"))
    except (OSError, ValueError, subprocess.TimeoutExpired) as e:
        return failed(e)
    return 0


def age_said(now):
    """(Stage 305) ': the map here is N days old' where the newest entry mapped is over MAP_OLD_S old, else ''."""
    m = load()
    newest = max((e.get("mapped", e.get("at", 0)) for e in m.values()), default=0)
    if not m or now - newest <= MAP_OLD_S:
        return ""
    return f"; !! the map here is {(now - newest) / 86400:.1f} days old: a key by reach may miss what an entry reaches now"


def check_map(path):
    """(Stage 274) A shard's map is whole: entries mapped, most with the sources they ran, and the files they read
    traced (on this machine a third of the entries read data; a tracer not inserted gives none, and then a change to
    data would leave every entry's key as it was)."""
    m = load(path)
    n = len(m)
    ran = sum(1 for v in m.values() if v.get("sources"))
    read = sum(1 for v in m.values() if v.get("data"))
    print(f"impact: {n} entries mapped, {ran} with the sources they ran, {read} with the files they read")
    if n == 0 or ran < 0.8 * n or read < 0.1 * n:
        print("impact: !! the map is not whole: the coverage's profiles or the reads' tracer did not reach the entries")
        return 1
    return 0


def main(argv):
    if not argv or argv[0] not in ("map", "show", "fetch", "check-map", "join"):
        print(__doc__)
        return 2
    if argv[0] == "show":
        print(json.dumps(load().get(argv[1]), indent=1))
        return 0
    if argv[0] == "fetch":
        return fetch("--force" in argv, "--cover" in argv,
                     run=argv[argv.index("--run") + 1] if "--run" in argv else None)
    if argv[0] == "join":
        return join_shards(argv[1])
    if argv[0] == "check-map":
        return check_map(argv[1])
    build, jobs, regex, also_stale, shard = argv[1], os.cpu_count() or 4, "", False, None
    most, only_stale, against = 0, False, None
    rest = argv[2:]
    while rest:
        if rest[0] == "--shard":
            i, _, n = rest[1].partition("/")
            shard, rest = (int(i), int(n)), rest[2:]
        elif rest[0] == "--jobs":
            jobs, rest = int(rest[1]), rest[2:]
        elif rest[0] == "--regex":
            regex, rest = rest[1], rest[2:]
        elif rest[0] == "--most":
            most, rest = int(rest[1]), rest[2:]
        elif rest[0] == "--against":
            against, rest = rest[1], rest[2:]
        elif rest[0] == "--only-stale":
            also_stale, only_stale, rest = True, True, rest[1:]
        elif rest[0] == "--stale":
            also_stale, rest = True, rest[1:]
        else:
            print(f"unknown option {rest[0]}")
            return 2
    return map_tree(build, jobs, regex, also_stale, shard, most, only_stale, against)


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
