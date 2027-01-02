#!/usr/bin/env python3
"""The gates' result cache (docs/WORKFLOW.md, "The result cache").

A test whose inputs hash the same as on a run where it passed passes again: the
native tests are deterministic functions of their binary, their command line,
their environment and the repo data they read. So `make gate` reruns only what a
change can affect. A change to the game layer leaves `chem_tests` (the core alone)
byte for byte the same, and its sweeps and goldens are not run again.

Two levels (Stage 68), GATE_LEVEL=commit (the default) or merge:
  - a pass at the merge level (`make gates`) is kept as one, and as a commit pass;
  - `make gates` takes only a merge-level pass for its own, `make gate` either.
So a `make gates` run again after one entry failed, or on main after a merge whose
binaries are the branch's, runs only what is not known to pass. GATE_CACHE=0 runs
everything (and still records what passed).

One cache for every worktree (Stage 68): GATE_CACHE_FILE, by default
~/Library/Caches/chem-game-v2/gate_cache.json (XDG_CACHE_HOME elsewhere), read and
written under a lock, so gates in several worktrees share what passed.

  gate_cache.py ctest BUILD_DIR [--jobs N] [--regex RE] [--no-cache] [--limit COSTS:SECONDS ...] [--budget S] [--cover]
      (--budget, Stage 120: a land's: of what is to run, the cheapest first as fit S seconds of N cores; the rest
      left to main's verification)
      (--cover, Stage 123: the sanitizers' in main's verification: of what is to run, the cheapest that between them
      run every line and branch of the game's code the rest run, tools/impact.py's cover; the rest to the week's run)
      ctest in BUILD_DIR, skipping the entries that passed with the same key.
      An entry is cacheable when its command is a binary of BUILD_DIR. Its key
      covers that binary and the shared libraries it links from BUILD_DIR, its
      arguments and ENVIRONMENT property, the CHEM_*/LAB_* variables of this
      process, and DATA (the repo data the tests read). (Stage 119) A script entry
      with `reads:PATH` labels is keyed by those paths' content, the scripts it
      runs and what they import (Stage 1520), and any binary of BUILD_DIR it is given. Others (lints, CMake scripts) always run.
      (--local S, Stage 210: this machine's share, `make quick`'s: what fits S seconds of N cores runs here, the
      cheapest first; the rest is named in BUILD_DIR/Testing/local_rest.txt and its remote run said, or started with
      LOCAL_REST=remote: tools/remote.py)
  gate_cache.py ctest BUILD_DIR [the selection's options] --estimate-out FILE [--cores C] [--shards N] [--ci-cores K]
      (Stage 307) what the run would hold, nothing run, as JSON: entries, cost_s (their seconds summed), here_s (its
      makespan on C cores here), longest_s (its longest fixture group), ci_shards and ci_shard_s (its longest shard as
      the plan cuts it for N runners of K cores, this machine's seconds). GATE_LEAVE=FILE (any run): FILE's entries,
      and what needs their fixtures, left to main's gate (tools/ci/main_only.txt)
  gate_cache.py ctest BUILD_DIR [the selection's options] --plan-out PLAN --shards N [--cores C]
      (Stage 192: N at most, as few as hold the work at about GATE_SHARD_S, 240, seconds a shard)
      (Stage 191) what the run would run, in N shards for CI (shard_plan: whole fixture groups, the longest first,
      each to the least loaded; an entry's cost its quietest measured, else tools/ci/costs_seed.json's, else its
      binary's median), with every key and the binaries' contents; nothing run
  gate_cache.py ctest BUILD_DIR --plan PLAN --index I [--jobs N] [--results-out FILE]
      (Stage 191; "first": the quick checks --quick-first set apart, Stage 938) shard I of PLAN, on a kit of the tree it was made on (its binaries, environment and level checked)
  gate_cache.py merge-state [--plan PLAN]... [--summary MD] RESULTS...
      (Stage 191) shards' --results-out files into this machine's cache, history and costs; fails when an entry
      failed or (with PLAN) never ran
  gate_cache.py union CACHE...
      (Stage 285) other runs' gate states (their gate_cache.json) into this one: each entry's passing keys theirs and
      this one's (a pass is of what the entry reaches, so it stands wherever that is the same); a train's gate starts
      from its branches' pre-lands
  gate_cache.py step NAME --inputs PATH... -- COMMAND...
      runs COMMAND unless it passed with the same inputs. A PATH is a repo
      directory or file (tracked content via git, edits and untracked files by
      content) or file:GLOB (untracked build products, by content).
  gate_cache.py stepcost BINARY SESSION
      (Stage 75) the simulation's step cost: `BINARY bench SESSION`'s instructions
      a step, kept in step_costs.json beside the cache by the binary's content and
      the data (an unchanged binary is not run again), with what it was built from
      (native, data, bench) when that has no edits. Printed against the count for
      what main built from where this branch left it (main's own: its first
      parent's; a commit of documents alone changes neither), with a `!!`
      line above GATE_STEPCOST_WARN percent (10). It fails only if the bench does.
  gate_cache.py clear
"""
import ast
import glob
import hashlib
import html
import itertools
import json
import os
import re
import statistics
import subprocess
import sys
import tempfile
import threading
import time
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def cache_file():
    if os.environ.get("GATE_CACHE_FILE"):
        return os.environ["GATE_CACHE_FILE"]
    if sys.platform == "darwin":
        base = os.path.expanduser("~/Library/Caches")
    else:
        base = os.environ.get("XDG_CACHE_HOME") or os.path.expanduser("~/.cache")
    return os.path.join(base, "chem-game-v2", "gate_cache.json")


CACHE = cache_file()
LEVEL = os.environ.get("GATE_LEVEL", "commit")
# (Stage 372) GATE_REACHED_MOST_S=S: an entry over a --limit runs all the same where it is keyed by what it reaches and
# has not passed at that key (the change reaches it: its sources, headers, data), the cheapest first, S seconds of
# their measured cost at most; CI's commit gate (tools/ci/gate_env.sh). 0 (the default): every entry over a limit left
REACHED_MOST_S = float(os.environ.get("GATE_REACHED_MOST_S", "0") or 0)
# (Stage 1299) GATE_UNTOLD_MOST_S=S: of those over a limit whose reach nobody can tell, the cheapest run within S seconds of
# their cost, and the rest are named. Counted alone, chem_tool_play_puzzle reached main failing and unseen (2026-12-25)
UNTOLD_MOST_S = float(os.environ.get("GATE_UNTOLD_MOST_S", "300") or 0)
# (Stage 1458, docs/TDD_1458_WHAT_THE_GATE_LEFT.md) a branch that changes what the bench can hold or do runs these whatever
# they cost: headless sessions that ask for every species (chemsim_folder, 26 s, was over the limit of 11, and failed on a
# train of seven, 2026-12-25)
SPECIES = ("data/species.json", "data/reactions.json")
SPECIES_ENTRIES = re.compile(r"chemsim_")
# (Stage 1543, docs/TDD_1543_EVERY_LESSON.md) a train plays every lesson its change reaches, at a person's pace, whatever
# it costs: ammine's, 94 s, was left out by three trains, and main could not be played from 2026-12-26 00:01
LESSONS = re.compile(r"^verify_golden\.\w+\.person$")
MUST_LINE = "Gate-Must:"
MUST_CHARS = re.compile(r"[A-Za-z0-9_.|()^$\\]+")


def must_of(message):
    """(Stage 815, docs/TDD_815_GATE_MUST.md) What a train's last merge MESSAGE says no limit leaves out: `Gate-Must: REGEX`
    on a line of its own, as a compiled regex; None where it has no such line. One that is empty, given twice, of other
    characters or no regex is not guessed at: everything (no entry is left out, the full tier)."""
    said = [l[len(MUST_LINE):].strip() for l in (message or "").splitlines() if l.startswith(MUST_LINE)]
    if not said:
        return None
    try:
        if len(said) == 1 and MUST_CHARS.fullmatch(said[0]):
            return re.compile(said[0])
    except re.error:
        pass
    print(f"gate_cache: !! {MUST_LINE} not understood ({said!r}): no entry is left out by a limit", flush=True)
    return re.compile("")


def species_must(listing, changed):
    """(Stage 1458) The entries of LISTING (ctest's) no limit leaves out where CHANGED (changed_since's) has the species or
    the reactions."""
    if not set(changed or ()) & set(SPECIES):
        return set()
    return must_names(listing, SPECIES_ENTRIES)


def lessons_must(listing, message, changed):
    """(Stage 1543) The lessons of LISTING (ctest's), each played whole at a person's pace, that no limit leaves out of a
    train: a gate given its last merge's MESSAGE (preland.yml; a branch's gate has none). None where CHANGED
    (changed_since's; None: not known) has no file of GAME's: what the game plays is as it was."""
    if not message or (changed is not None and not any(f.startswith(GAME) for f in changed)):
        return set()
    return must_names(listing, LESSONS)


SCREEN = re.compile(r"native/game/src/ui[^/]*\.(?:cpp|hpp)")
GESTURES = re.compile(r"^lab_tests\.gestures_\d+\.\d+$")


def screen_must(listing, changed, build=""):
    """(Stage 1915; the Judge, 2027-01-02) The shares of the gestures' scripts in LISTING (ctest's), some two minutes each, which neither a limit nor the cover
    leaves out of a release gate where CHANGED (changed_since's) has the screen's source: they hold each control to a row of data/gestures.json. Stage 1870
    added a control, its gate and its train left them out for time, and main was red."""
    if os.path.basename(build) == "build-asan" or not any(SCREEN.fullmatch(f) for f in changed or ()):
        return set()
    return must_names(listing, GESTURES)


def left_said(left, run=None):
    """(Stage 1458) What a gate left out of what the change reaches, in one line; "" where nothing. LEFT: {"limit": names,
    "cover": names}; RUN: its workflow run, to list them by."""
    limit, cover = len(left.get("limit") or ()), len(left.get("cover") or ())
    if not limit + cover:
        return ""
    return (f"{limit + cover} tests the change reaches were NOT run ({limit} over the time limit, {cover} left out by the cover): "
            f"left out is not passed: a train leaves them out as well, main alone runs them. Their names: python3 -I tools/ci.py left {run or 'RUN'}")


def must_names(listing, must):
    """The entries of LISTING (ctest's) that MUST names, and those that set up a fixture one of them needs."""
    if must is None:
        return set()
    props = {t["name"]: {p["name"]: p["value"] for p in t.get("properties", [])} for t in listing["tests"]}
    names = {n for n in props if must.search(n)}
    more = names
    while more:
        need = {f for n in more for f in (props[n].get("FIXTURES_REQUIRED") or [])}
        more = {n for n, p in props.items() if n not in names and need & set(p.get("FIXTURES_SETUP") or [])}
        names |= more
    return names
KEEP = 32  # passing keys kept per entry (a revert, a branch switch back, another worktree: still cached); (Stage 390)
#   32, not 16: a pass keeps two keys (its reach and its binary)
UNION_KEEP = 64  # (Stage 846) and in a union of states: a train of ten's joins some sixteen, two generations of each
# what the native tests read from the repo (CHEM_REPO_ROOT)
DATA = ["data", "bench"]


def sha_file(path, memo={}):
    if path not in memo:
        h = hashlib.sha256()
        with open(path, "rb") as f:
            for chunk in iter(lambda: f.read(1 << 20), b""):
                h.update(chunk)
        memo[path] = h.hexdigest()
    return memo[path]


def sha_binary(path, memo={}):
    """A built binary as it behaves (Stage 68): of a Mach-O binary, its sections' names and contents (its code and
    data), not its header nor its link-edit data, where its debug map names each object by its whole path, the
    worktree's among them, and its UUID and signature follow from those. So the same commit's binary in two
    worktrees reads the same here. Any other file: its whole content."""
    import struct
    if path not in memo:
        with open(path, "rb") as f:
            content = f.read()
        h = hashlib.sha256()
        if content[:4] == b"\xcf\xfa\xed\xfe":  # MH_MAGIC_64, little-endian
            ncmds, = struct.unpack_from("<I", content, 16)
            at = 32
            for _ in range(ncmds):
                cmd, size = struct.unpack_from("<II", content, at)
                if cmd == 0x19:  # LC_SEGMENT_64
                    segname = content[at + 8:at + 24]
                    nsects, = struct.unpack_from("<I", content, at + 64)
                    if not segname.startswith(b"__LINKEDIT"):
                        for k in range(nsects):
                            sec = at + 72 + 80 * k
                            names = content[sec:sec + 32]
                            sec_size, = struct.unpack_from("<Q", content, sec + 40)
                            offset, = struct.unpack_from("<I", content, sec + 48)
                            flags, = struct.unpack_from("<I", content, sec + 64)
                            h.update(names + struct.pack("<Q", sec_size))
                            if offset != 0 and (flags & 0xff) not in (0x1, 0xc, 0x12):  # zerofill sections hold no bytes
                                h.update(content[offset:offset + sec_size])
                at += size
        else:
            h.update(content)
        memo[path] = h.hexdigest()
    return memo[path]


def git(*args, root=None):
    return subprocess.run(["git", "-C", root or ROOT, *args], check=True, capture_output=True, text=True).stdout


def fingerprint(paths, root=None):
    """The content of repo paths as the working tree has it: each file's blob id, the index's where the file is as
    the index has it, the id git would give its content where it is edited or untracked; a deleted file left out.
    So it is the same before and after the same content is staged and committed: a gate, then the commit, then the
    next gate, and what passed is still known (it was not, 2026-11-28: the index's ids and the edited files' own
    hashes were two spellings of one tree, and a commit that touched data/ ran every entry again)."""
    root = root or ROOT
    h = hashlib.sha256()
    repo = [p for p in paths if not p.startswith("file:")]
    if repo:
        blobs = {}
        for row in git("ls-files", "-s", "-z", "--", *repo, root=root).split("\0"):
            if row:
                meta, path = row.split("\t", 1)
                if meta.split()[2] == "0":  # (not a side of a merge left unresolved: those are read as edits, below)
                    blobs[path] = meta.split()[1]
        changed = set(git("diff", "--name-only", "-z", "--", *repo, root=root).split("\0"))
        changed |= set(git("ls-files", "-o", "--exclude-standard", "-z", "--", *repo, root=root).split("\0"))
        there = sorted(c for c in changed if c and os.path.isfile(os.path.join(root, c)))
        for c in changed:
            blobs.pop(c, None)
        for at in range(0, len(there), 200):
            part = there[at:at + 200]
            ids = git("hash-object", "--", *part, root=root).split()
            blobs.update(zip(part, ids))
        for path in sorted(blobs):
            h.update(f"{blobs[path]}\t{path}\n".encode())
    for spec in sorted(p[5:] for p in paths if p.startswith("file:")):
        for f in sorted(glob.glob(os.path.join(root, spec))):
            h.update(f"\n{os.path.relpath(f, root)}:{sha_file(f)}".encode())
        h.update(f"\n{spec}".encode())
    return h.hexdigest()


def rc_env():
    return sorted((k, v) for k, v in os.environ.items() if k.startswith(("CHEM_", "LAB_")))


_libs = {}


def linked_libs(binary, build):
    """The shared libraries of BUILD_DIR the binary links (the C API's). (Stage 1385) Asked once a binary as it stands: a plan
    asked for each entry that runs it."""
    try:
        st = os.stat(binary)
        key = (binary, build, st.st_mtime_ns, st.st_size)
    except OSError:
        return linked_libs_read(binary, build)
    if key not in _libs:
        _libs[key] = linked_libs_read(binary, build)
    return list(_libs[key])


def linked_libs_read(binary, build):
    try:
        out = subprocess.run(["otool", "-L", binary], capture_output=True, text=True).stdout
    except FileNotFoundError:
        out = subprocess.run(["ldd", binary], capture_output=True, text=True).stdout
    libs = []
    for name in sorted(set(re.findall(r"(lib[\w.+-]+\.(?:dylib|so[\d.]*))", out))):
        for f in glob.glob(os.path.join(build, "**", name), recursive=True):
            libs.append(f)
    return sorted(libs)


def load():
    try:
        with open(CACHE) as f:
            return json.load(f)
    except (OSError, ValueError):
        return {}


def keys_of(cache, entry):
    v = cache.get(entry, [])
    return [v] if isinstance(v, str) else v


# (Stage 308) a merge run takes a commit-level pass too where both run alike (CI: the same sampling and image, so the
# same key; gate.yml sets it): a stage's pushes' gates pay its land's ahead
ANY_LEVEL = os.environ.get("GATE_ANY_LEVEL") == "1"


def key_list(key):
    """(Stage 390) An entry's keys: one, or its reach and its binary (a list, the reach first)."""
    return list(key) if isinstance(key, (list, tuple)) else [key]


def passed(cache, entry, key):
    """Passed at this run's level: a merge run takes only a merge-level pass (GATE_ANY_LEVEL: either). (Stage 390)
    KEY a list: passed at any of them."""
    if isinstance(key, (list, tuple)):
        return any(passed(cache, entry, k) for k in key)
    if LEVEL == "merge" and ANY_LEVEL and key in keys_of(cache, entry):
        return True
    return key in keys_of(cache, ("merge|" if LEVEL == "merge" else "") + entry)


def record_one(cache, entry, key, ok):
    keys = [k for k in keys_of(cache, entry) if k != key]
    cache[entry] = ([key] + keys)[:KEEP] if ok else keys


def record(cache, entry, key, ok):
    for k in reversed(key_list(key)):  # (Stage 390) every key the entry has; the first the newest
        record_one(cache, entry, k, ok)
        if LEVEL == "merge" or not ok:
            record_one(cache, "merge|" + entry, k, ok)


def update(changes):
    """Applies changes(cache) to the cache on disk under a lock: gates in other
    worktrees write it too."""
    import fcntl
    os.makedirs(os.path.dirname(CACHE), exist_ok=True)
    with open(CACHE + ".lock", "w") as lock:
        fcntl.flock(lock, fcntl.LOCK_EX)
        cache = load()
        changes(cache)
        tmp = f"{CACHE}.{os.getpid()}.tmp"
        with open(tmp, "w") as f:
            json.dump(cache, f, indent=0, sort_keys=True)
        os.replace(tmp, CACHE)


def entry_of(build, name):
    """A ctest entry by its tree's kind (build-core, build-asan) and name."""
    return f"ctest:{os.path.basename(build)}:{name}"


COSTS = os.path.join(os.path.dirname(CACHE), "costs")  # (Stage 68) ctest's measured costs, a tree's kind a file


def tree_costs(build):
    return os.path.join(build, "Testing", "Temporary", "CTestCostData.txt")


def shared_costs(kind):
    return os.path.join(COSTS, kind + ".txt")


def read_cost_file(path):
    """A CTestCostData.txt: its entries (name -> (runs, seconds)) and what follows its '---' (the last failures).
    (Stage 379) An entry of no runs ("name 0 0": none passed yet) is left out, so it never takes the place of one
    measured (a shard's, another worktree's) where files are merged."""
    entries, tail = {}, ""
    try:
        text = open(path).read()
    except OSError:
        return entries, tail
    head, sep, rest = text.partition("---")
    for line in head.splitlines():
        parts = line.split()
        if len(parts) == 3:
            try:
                if int(parts[1]) > 0:
                    entries[parts[0]] = (int(parts[1]), float(parts[2]))
            except ValueError:
                pass
    return entries, (sep + rest if sep else "")


def write_cost_file(path, entries, tail):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    tmp = f"{path}.{os.getpid()}.tmp"
    with open(tmp, "w") as f:
        for name in sorted(entries):
            runs, seconds = entries[name]
            f.write(f"{name} {runs} {seconds:g}\n")
        f.write(tail if tail else "---\n")
    os.replace(tmp, path)


def seed_costs(build):
    """(Stage 70) A tree's costs, its own and, for what it has not measured, what other worktrees' trees of its kind
    measured: a new worktree's ctest runs the longest first, and the gates' limits leave out the same entries."""
    kind = os.path.basename(build)
    own, tail = read_cost_file(tree_costs(build))
    shared, _ = read_cost_file(shared_costs(kind))
    missing = {k: v for k, v in shared.items() if k not in own}
    if missing:
        own.update(missing)
        write_cost_file(tree_costs(build), own, tail)


def share_costs(build):
    """(Stage 70) A tree's measured costs into its kind's shared file, under the cache's lock."""
    import fcntl
    kind = os.path.basename(build)
    own, _ = read_cost_file(tree_costs(build))
    if not own:
        return
    os.makedirs(COSTS, exist_ok=True)
    with open(CACHE + ".lock", "w") as lock:
        fcntl.flock(lock, fcntl.LOCK_EX)
        shared, tail = read_cost_file(shared_costs(kind))
        shared.update(own)
        write_cost_file(shared_costs(kind), shared, tail)


def history_path(kind):
    return os.path.join(COSTS, kind + ".history.json")


HISTORY = 8  # (Stage 118) the last runs of an entry kept, its quiet cost their least


def record_history(build, times):
    """(Stage 118) Each run entry's seconds into its kind's shared history (the last HISTORY), under the cache's lock:
    a limit reads an entry's quietest recent run, so the machine's load does not move what a tier holds."""
    import fcntl
    if not times:
        return
    kind = os.path.basename(build)
    os.makedirs(COSTS, exist_ok=True)
    with open(CACHE + ".lock", "w") as lock:
        fcntl.flock(lock, fcntl.LOCK_EX)
        try:
            hist = json.load(open(history_path(kind)))
        except (OSError, ValueError):
            hist = {}
        for name, t in times.items():
            hist[name] = (hist.get(name, []) + [round(t, 3)])[-HISTORY:]
        tmp = f"{history_path(kind)}.{os.getpid()}.tmp"
        with open(tmp, "w") as f:
            json.dump(hist, f, sort_keys=True)
        os.replace(tmp, history_path(kind))


def median_costs(kind):
    """(Stage 308) An entry's median of its recent runs (record_history), by name: CI's plan (GATE_PLAN_COST=median),
    where a runner's load is the rule and the quietest run underrated a shard."""
    try:
        return {k: statistics.median(v) for k, v in json.load(open(history_path(kind))).items() if v}
    except (OSError, ValueError):
        return {}


def quiet_costs(kind):
    """An entry's least time of its recent runs (record_history), by name."""
    try:
        return {k: min(v) for k, v in json.load(open(history_path(kind))).items() if v}
    except (OSError, ValueError):
        return {}


# (Stage 678, docs/TDD_678_WHAT_THE_BUDGET_LEAVES.md) An entry this machine never timed costs what GitHub's runners
# measured: the newest full gate's history, fetched once a day at most. Guessed at UNMEASURED_S, 484 of 3,320 entries
# went last in the budget and were left out of every commit gate, 319 of them of under a second.
RUNNERS_EVERY_S = 86400
RUNNERS_RETRY_S = 3600
RUNNERS_STATE = "gate-state-core-full"  # (the artifact of a passed full gate, preland.yml's: gate.yml)


def runners_path(kind):
    return os.path.join(COSTS, "runners-" + kind + ".json")


def runners_costs(kind):
    """An entry's least time on GitHub's runners, by its case: {} where none was fetched."""
    try:
        return json.load(open(runners_path(kind)))["costs"]
    except (OSError, ValueError, KeyError):
        return {}


def runners_fetch(kind="build-core", now=None, gh=None):
    """The newest passed full gate's costs into COSTS, where the last are over RUNNERS_EVERY_S old (a fetch that failed,
    tried again after RUNNERS_RETRY_S). Whether they were fetched; a failure is said and costs nothing: the old ones stay."""
    now = time.time() if now is None else now
    path = runners_path(kind)
    try:
        kept = json.load(open(path))
    except (OSError, ValueError):
        kept = {}
    if now - kept.get("made", 0) < RUNNERS_EVERY_S or now - kept.get("failed", 0) < RUNNERS_RETRY_S:
        return False

    def run_gh(*args):
        return subprocess.run([sys.executable, "-I", os.path.join(ROOT, "tools", "ci.py"), "gh", *args], cwd=ROOT,
                              capture_output=True, text=True, timeout=120)
    gh, why = gh or run_gh, ""
    try:
        r = gh("run", "list", "--workflow", "preland.yml", "--status", "success", "--limit", "5", "--json", "databaseId")
        for one in json.loads(r.stdout) if r.returncode == 0 else []:
            with tempfile.TemporaryDirectory() as d:
                if gh("run", "download", str(one["databaseId"]), "-n", RUNNERS_STATE, "-D", d).returncode != 0:
                    continue
                hist = json.load(open(os.path.join(d, "costs", kind + ".history.json")))
            kept = {"made": now, "run": one["databaseId"], "costs": {k: min(v) for k, v in hist.items() if v}}
            break
        else:
            why = "no run with its costs"
    except (OSError, ValueError, subprocess.TimeoutExpired) as e:
        why = str(e)[:120]
    if why:
        print(f"gate_cache: the runners' costs not fetched ({why})", flush=True)
        kept["failed"] = now
    os.makedirs(COSTS, exist_ok=True)
    tmp = f"{path}.{os.getpid()}.tmp"
    with open(tmp, "w") as f:
        json.dump(kept, f, sort_keys=True)
    os.replace(tmp, path)
    return not why


def costs_of(path):
    """ctest's measured seconds an entry (Testing/Temporary/CTestCostData.txt: name, runs, seconds). (Stage 379) An
    entry of no runs is not measured, not 0 s: ctest writes "name 0 0" for one it has never seen pass (a timeout
    included), and read as 0 s its limit was the least, 300 s, which it timed out at again, its line kept at 0 0."""
    out = {}
    try:
        for line in open(path):
            if line.startswith("---"):
                break
            parts = line.split()
            if len(parts) == 3 and parts[1] != "0":
                out[parts[0]] = float(parts[2])
    except OSError:
        pass
    return out


def by_name(costs, ident):
    """(Stage 1154, docs/TDD_1154_A_COST_IS_ITS_CASES.md) COSTS (ctest's file, by name) without the entries that are a case
    (IDENT's case:ID): a case put in above moves their names, and the seconds of the case that held the name before were
    taken for its own. An hour's column case at lab_tests.column_lab.2 had 300 s under the sanitizers for a short one's.
    A case's own seconds are in the history, by its case (record_history); one with none is not measured."""
    return {n: c for n, c in costs.items() if not ident.get(n, n).startswith("case:")}


UNMEASURED_S = 5.0  # an entry no run has measured: a guess at its cost
# (Stage 459, docs/TDD_459_TOOLS_TESTED.md) a branch that changed the tooling runs every entry of a tool's script,
# whatever the budget: 66 entries, some 90 s of CPU, none over 30 s (2026-12-14). Stage 456's own gate failed on
# merge_drivers, an entry the commit gate had left to CI by its budget (its script copies the drivers it changed)
TOOLING = ("tools/", ".gitattributes", "Makefile", "gates.sh", ".github/", "native/CMakeLists.txt")
TOOL_MOST_S = float(os.environ.get("GATE_TOOL_MOST_S", "60") or 0)


def tooling_changed(root=None, only=TOOLING):
    """(Stage 459) The files of the tooling (TOOLING) the branch changed since it left main, its edits too: []
    where none (or where it cannot be told). (Stage 678) ONLY (): every file."""
    bases = [b for b in (git_or_empty("merge-base", "HEAD", ref).strip() for ref in ("main", "origin/main")) if b]
    if not bases:
        return []
    # the newer of the two (a clone's main may stand behind origin's: what it has not seen is not the branch's)
    newer = len(bases) == 2 and subprocess.run(["git", "merge-base", "--is-ancestor", bases[0], bases[1]], cwd=ROOT,
                                               capture_output=True).returncode == 0
    base = bases[1] if newer else bases[0]
    names = set(git_or_empty("diff", "--name-only", base).split()) | set(git_or_empty("diff", "--name-only").split())
    names |= {l[3:].strip() for l in git_or_empty("status", "--porcelain").splitlines() if l.startswith("??")}
    return sorted(n for n in names if not only or n.startswith(only) or n in only)


COVER_OWN_S = float(os.environ.get("GATE_COVER_OWN_S", "300") or 0)  # (Stage 1340) of a branch's gate, over its shards
# (Stage 1672) a test case of this many seconds or fewer runs whatever the cover holds; 0: the cover chooses among all
COVER_QUICK_S = float(os.environ.get("GATE_COVER_QUICK_S", "1") or 0)
OWN_MOST = 150  # (Stage 678) a data file more entries read than this is no entry's own (data/benches/lab.json: 352)


def changed_files():
    """(Stage 678) The files the branch changed since it left main, its edits and new files too."""
    return tooling_changed(only=())


def own_first(run, impact_map, cost_of, changed, most_s):
    """(Stage 678) Of RUN, the entries the budget leaves alone because the branch CHANGED their own test file, or a data
    file of theirs (the impact map's: one at most OWN_MOST entries read), the cheapest first within MOST_S seconds: (those,
    the rest, how many of theirs did not fit). A stage that adds a number to data/sources.json runs the test that reads it
    (Stage 674's lab_tests.provenance.3 was left out, and failed on its train). (Stage 1340) And those whose test walks
    a directory, where a file of data/ changed: one added is in no row of the map."""
    if os.path.dirname(os.path.abspath(__file__)) not in sys.path:  # (python3 -I holds no script's directory)
        sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    import impact
    changed, readers = set(changed), {}
    for e in impact_map.values():
        for f in e.get("data") or []:
            if f in changed:
                readers[f] = readers.get(f, 0) + 1
    data, of_data = {f for f, n in readers.items() if n <= OWN_MOST}, any(f.startswith("data/") for f in changed)

    def owns(n):
        e = impact_map.get(n) or {}
        test_file = e.get("test_file") or test_file_of(n)
        return test_file in changed or any(f in data for f in e.get("data") or []) or (of_data and impact.walks(test_file))
    mine, took, own = [n for n in run if owns(n)], 0.0, set()
    for n in sorted(mine, key=lambda n: (cost_of(n), n)):
        if took + cost_of(n) <= most_s:
            took += cost_of(n)
            own.add(n)
    return [n for n in run if n in own], [n for n in run if n not in own], len(mine) - len(own)


def is_tool_entry(cmd):
    """(Stage 459) An entry that runs a script of tools/ (python3 or a shell with it, or the script itself)."""
    return any(os.sep + "tools" + os.sep in c and c.endswith((".py", ".sh")) for c in (cmd or [])[:3])


def tools_first(run, cmds, cost_of, changed, most=None):
    """(Stage 459) Of RUN, the tool entries (CMDS {name: its command}) the budget leaves alone where the branch CHANGED
    the tooling, each no costlier than MOST: (those, the rest)."""
    most = TOOL_MOST_S if most is None else most
    if not changed or most <= 0:
        return [], list(run)
    own = [n for n in run if is_tool_entry(cmds.get(n)) and cost_of(n) <= most]
    return own, [n for n in run if n not in own]


def budget_select(run, cost_of, budget_s, jobs, share=1.0):
    """(Stage 120) A land's budget: of the entries to RUN, the cheapest first (by their quietest measured seconds,
    COST_OF), as many as fit BUDGET_S seconds of the machine's JOBS cores, of which SHARE is the land's (the load of
    the machine's other work: 2026-11-30, a load of 36 stretched a land's 30 s to 81); none whose own cost is over
    the budget. Returns (chosen, deferred), each in RUN's order; what is deferred, main's verification runs."""
    capacity, used, chosen = budget_s * jobs * share, 0.0, set()
    for name in sorted(run, key=lambda n: (cost_of(n), n)):
        c = cost_of(name)
        if c > budget_s or used + c > capacity:
            continue
        used += c
        chosen.add(name)
    return [n for n in run if n in chosen], [n for n in run if n not in chosen]


class Selection:
    """(Stage 191) What a run of a tree is to run (select): the entries, each one's key and case, the tree's listing
    and its measured costs; execute runs it, here or (a CI shard) from a plan."""

    def __init__(self, build, listing, ident, keys, run, skipped, costs_for):
        self.build, self.listing, self.ident, self.keys = build, listing, ident, keys
        self.run, self.skipped, self.costs_for = run, skipped, costs_for
        self.left = {"limit": [], "cover": []}  # (Stage 1458) reached and not run: by a limit, by the cover


def reached_chosen(reached, cost_of, most):
    """(Stage 372) Of REACHED [(name, key)], the cheapest first while their cost stays within MOST seconds:
    (chosen, the rest, the chosen's seconds)."""
    took, chosen, over = 0.0, [], []
    for n, _ in sorted(reached, key=lambda nk: (cost_of(nk[0]), nk[0])):
        if took + cost_of(n) <= most:
            took += cost_of(n)
            chosen.append(n)
        else:
            over.append(n)
    return chosen, over, took


# (Stage 899, docs/TDD_899_THE_CHANGE_ALONE.md) what the game, its tests and its records are made of. A gate whose tree
# differs from main's (GATE_BASE) in none of it runs main's own binaries on main's own data
GAME = ("native/", "data/", "engines/", "bench/", ".gitmodules")


def changed_since(base):
    """(Stage 899) The files that differ between commit BASE and this checkout, or None where it cannot be told."""
    if not base:
        return None
    r = subprocess.run(["git", "diff", "--name-only", base, "--"], cwd=ROOT, capture_output=True, text=True)
    return r.stdout.split("\n")[:-1] if r.returncode == 0 else None


def reached_by(reached, changed, reads):
    """(Stage 899) Of REACHED [(name, key)], long entries with no pass at their inputs, (those this change can have
    moved, the names of the rest). CHANGED None or with a file of GAME: all of them. Else those that read a file changed
    (READS(name)): the others have no pass because of what landed before, and main's gate runs them."""
    if changed is None or any(f.startswith(GAME) for f in changed):
        return reached, []
    changed = set(changed)
    own = [(n, k) for n, k in reached if changed & set(reads(n))]
    mine = {n for n, _ in own}
    return own, [n for n, _ in reached if n not in mine]


def reached_key(name, t, props, cmd, build, deps, impact_map, env, cache, use_cache):
    """(Stage 372) An entry over a limit, its key where the change reaches it: keyed by what it reaches (the impact
    map has it), not passed at that key, and setting up no fixture (an entry that needs one runs it). Else None; (Stage 1299) "" where it runs a binary
    of the tree and nothing tells what it reaches: a script with no reads: label, or no row of the map's. (Stage 1543) A
    script that runs no binary of the tree: by what it reads, as it is keyed where no limit holds it (reads_key)."""
    import impact
    if props.get("FIXTURES_SETUP") or props.get("FIXTURES_REQUIRED"):
        return None
    also = []
    if not (cmd and os.path.isfile(cmd[0]) and os.path.abspath(cmd[0]).startswith(build + os.sep)):
        # (Stage 772) or a script that runs one (an experiment's golden record): a stage runs its own experiments' replays
        also = reads_of(cmd, props)  # (Stage 1520: its own scripts too)
        if not cmd or not tree_binaries(cmd[1:], build):
            key = reads_key(cmd, props, env, also, []) if also else None
            return None if key and use_cache and passed(cache, entry_of(build, name), key) else key
        if not also:
            return ""
        also = [r for r in also if os.path.isfile(os.path.join(ROOT, r))]
    reach = impact.key_of(name, impact_map, deps, cmd[1:], props.get("ENVIRONMENT"), env, also)
    case = None if also else impact.case_key_of(name, impact_map, deps, cmd[1:], props.get("ENVIRONMENT"), env)  # (Stage 919)
    key = (["reach:" + reach] if reach else []) + (["case:" + case] if case else [])
    if not key:
        return ""
    return None if use_cache and passed(cache, entry_of(build, name), key) else key


def untold_chosen(untold, changed, cost_of, most):
    """(Stage 1299) Of UNTOLD, the long entries nothing tells the reach of: (those that run, the cheapest within MOST
    seconds; the rest). None where the change is no file of GAME's (CHANGED; None: not known, taken for one)."""
    if changed is not None and not any(f.startswith(GAME) for f in changed):
        return [], list(untold)
    chosen, over, _ = reached_chosen([(n, "") for n in untold], cost_of, most)
    return chosen, over


_outside = {}


TEST_FILES = {"lab_tests": "native/tests/game/test_%s.cpp", "chem_tests": "native/tests/test_%s.cpp"}
NAMED = re.compile(r'"/?((?:native|tools|engines|docs|\.github)/[^"\s\\]*[^"\s\\/])/?"')


def test_file_of(name):
    """The source of a test binary's entry, by its name ("lab_tests.state.1": native/tests/game/test_state.cpp)."""
    binary, _, rest = name.partition(".")
    return TEST_FILES.get(binary, "%s") % rest.split(".")[0]


def named_outside(name, root=None, memo={}):
    """(Stage 678) The files and directories outside DATA that an entry's own test source names in its strings: an entry the
    impact map does not hold read them too, with nothing in its key to say so (the audit, tools/reads_audit.py: 13 entries,
    a corpus, two saves, the pass's host and the lab's sources among what they read)."""
    path = os.path.join(root or ROOT, test_file_of(name))
    if path not in memo:
        try:
            text = re.sub(r'"\s*/\s*"', "/", open(path, encoding="utf-8").read())  # (root / "native" / "game": one path)
        except OSError:
            text = ""
        memo[path] = sorted({f for f in NAMED.findall(text) if os.path.exists(os.path.join(root or ROOT, f))})
    return memo[path]


def read_outside(name, impact_map, root=None):
    """(Stage 390) The files outside DATA an entry read (the map's: a test of the sources, a corpus under native/tests;
    Stage 678: and what its own source names, mapped or not), as one fingerprint: a binary's key holds them, so a pass at
    it is a pass of what the entry read. [] where it read none (the key as before Stage 390)."""
    outside = sorted({d for d in (impact_map.get(name) or {}).get("data", []) if d.split("/")[0] not in DATA}
                     | set(named_outside(name, root)))
    if not outside:
        return []
    if tuple(outside) not in _outside:
        _outside[tuple(outside)] = fingerprint(outside)
    return [_outside[tuple(outside)]]


CASES = ("lab_tests.", "chem_tests.")


def cover_pool(run, held, build, failing=()):
    """The entries of RUN the cover chooses among (HELD: those its map holds). (Stage 889) In the release tree the C++ test
    cases alone: an experiment's record, a script, a tool's run judge what they print, not the lines they run (the map
    holds them since Stage 772, and a branch's gate, Stage 870's, left them out). The sanitizers' tree: all it holds,
    (Stage 1210) but for FAILING, those that failed there last: what the cover leaves out is not judged, and main went green
    over a failure it had left out (residue_dries.3, 2026-12-24). The release tree's are not kept: a branch's gate starts from
    main's state, and is not judged by what main fails."""
    asan = os.path.basename(build) == "build-asan"
    return [n for n in run if n in held and (n not in failing if asan else n.startswith(CASES))]


def quick_first(pool, held, cost_of, most_s):
    """(Stage 1672) Of POOL, the entries of MOST_S seconds or fewer, which the cover never leaves out: (those, the rest, what
    those run of HELD). The cover counts the lines a test runs, not what it judges of them: lab_tests.schema.4 (0.02 s) holds
    data/schema/ to the formats' own words, was left out where a stage changed a word, and failed on its train (2026-12-27)."""
    quick = [n for n in pool if cost_of(n) <= most_s] if most_s > 0 else []
    mine = set(quick)
    return quick, [n for n in pool if n not in mine], set().union(*(held[n] for n in quick)) if quick else set()


def select(build, jobs, regex, use_cache, limits=(), budget=0.0, cover=False, local=0.0):
    build = os.path.abspath(build)
    # (Stage 68) --limit FILE:S, as many as asked: no entry that took more than S seconds where FILE measured it
    # (ctest's CTestCostData.txt, a tree's); one no FILE has measured runs
    seed_costs(build)
    # a limit names a tree's costs by its file, or by its kind (build-core, build-asan): then this worktree's tree
    # of that kind and every other worktree's (the shared file)
    if (budget > 0 or local > 0) and not os.environ.get("CI"):
        runners_fetch()
    theirs = runners_costs("build-core")

    def costs_for(spec, seeded=True):
        if os.path.sep in spec or spec.endswith(".txt"):
            return costs_of(spec)
        # (Stage 191) the seed's first (this machine's quiet costs by case, tools/ci/costs_seed.json): a CI runner's
        # first run has measured nothing, and its limits would leave out nothing. (Stage 662) SEEDED False: what was
        # measured alone, for a time limit
        seed = seed_of(spec) if seeded else {}
        merged = {name: seed[i] for name, i in ident.items() if i in seed}
        if seeded:  # (Stage 678) then the runners' own, where this machine has measured none
            merged.update({name: theirs[i] for name, i in ident.items() if i in theirs})
        merged.update(by_name(costs_of(shared_costs(spec)), ident))
        merged.update(by_name(costs_of(tree_costs(os.path.join(os.path.dirname(build), spec))), ident))
        quiet = quiet_costs(spec)  # (Stage 118: an entry's quietest recent run, by its case, where it has one)
        merged.update({name: quiet[i] for name, i in ident.items() if i in quiet})
        return floored(merged, ident, spec)  # (Stage 385) an entry cut at its limit: at least that long
    listing = json.loads(subprocess.run(["ctest", "--test-dir", build, "--show-only=json-v1"], check=True,
                                        capture_output=True, text=True).stdout)
    # (Stage 118) an entry's case by its file and title (its LABELS' case:ID), for its measured costs: its name is its
    # place in the file, which a case added above it moves
    ident = {}
    for t in listing["tests"]:
        labels = next((p["value"] for p in t.get("properties", []) if p["name"] == "LABELS"), []) or []
        ident[t["name"]] = next((l for l in labels if l.startswith("case:")), t["name"])
    # (Stage 307) GATE_LEAVE=FILE: a land's gate leaves those entries, and every entry that needs a fixture one of them
    # sets up, to main's full gate (tools/ci/main_only.txt, as CI's land gate does: tools/remote.py share --leave)
    left_main = set()
    if os.environ.get("GATE_LEAVE"):
        sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
        import remote
        left_main = remote.mac_closure(listing, remote.mac_patterns(os.environ["GATE_LEAVE"]))
    measured = [(costs_for(f), most) for f, most in limits if most > 0]
    must = must_names(listing, must_of(os.environ.get("GATE_MESSAGE"))) if measured else set()  # (Stage 815)
    if must:
        print(f"gate_cache: {len(must)} entries no limit leaves out ({MUST_LINE[:-1]}): " + ", ".join(sorted(must)[:8])
              + (", ..." if len(must) > 8 else ""), flush=True)
    species = species_must(listing, changed_since(os.environ.get("GATE_BASE"))) if measured else set()
    if species:
        print(f"gate_cache: the species or the reactions changed: {len(species)} headless sessions no limit leaves out", flush=True)
        must |= species
    lessons = lessons_must(listing, os.environ.get("GATE_MESSAGE"), changed_since(os.environ.get("GATE_BASE"))) if measured else set()
    if lessons:
        print(f"gate_cache: a train: {len(lessons)} lessons at a person's pace no limit leaves out (each one its pass holds is a hit)", flush=True)
        must |= lessons
    screen = screen_must(listing, changed_since(os.environ.get("GATE_BASE")), build) if measured else set()
    if screen:
        print(f"gate_cache: the screen's source changed: {len(screen)} shares of the gestures no limit and no cover leaves out", flush=True)
        must |= screen
    left_out = {"limit": [], "cover": []}  # (Stage 1458)
    too_long = lambda name: name not in must and any(m.get(name, 0.0) > most for m, most in measured)
    left = []
    # an entry left out takes the fixtures it sets up with it, and every entry that needs one of them: ctest would
    # run a fixture's setup for any entry that needs it
    gone = set()
    if measured:
        for t in listing["tests"]:
            props = {p["name"]: p["value"] for p in t.get("properties", [])}
            if too_long(t["name"]):
                gone.update(props.get("FIXTURES_SETUP", []) or [])
    data = fingerprint(DATA)
    env = rc_env()
    cache = load()
    keys, run, skipped = {}, [], []
    lib_memo = {}
    # (Stage 118) an entry by what it reached (tools/impact.py's map: the sources it ran with their headers, the
    # generated tables, the data it read), where the map has it; else by its binary. GATE_IMPACT=0: by binary only
    impact_map, deps, by_reach = {}, None, 0
    if os.environ.get("GATE_IMPACT", "1") != "0":
        sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
        import impact
        impact_map = impact.load()
        if impact_map:
            deps = impact.Deps(build)
    reached = []  # (Stage 372) over a limit, reached by the change: (name, key)
    untold = []  # (Stage 1299) over a limit, and nothing tells what it reaches
    for t in listing["tests"]:
        name = t["name"]
        if regex and not re.search(regex, name):
            continue
        if name in left_main:
            continue
        cmd = t.get("command") or []
        props = {p["name"]: p["value"] for p in t.get("properties", [])}
        if measured and (too_long(name) or any(f in gone for f in (props.get("FIXTURES_REQUIRED", []) or []))):
            key = reached_key(name, t, props, cmd, build, deps, impact_map, env, cache, use_cache) \
                if REACHED_MOST_S > 0 and too_long(name) and deps is not None else None
            if key:
                reached.append((name, key))
            elif key == "":
                untold.append(name)
            else:
                left.append(name)
                if deps is None:  # (Stage 1950) no map of what each entry reaches: none is known to be past the change, so all are told
                    left_out["limit"].append(name)
            continue
        if cmd and os.path.isfile(cmd[0]) and os.path.abspath(cmd[0]).startswith(build + os.sep):
            if cmd[0] not in lib_memo:
                lib_memo[cmd[0]] = [(os.path.relpath(l, build), sha_binary(l)) for l in linked_libs(cmd[0], build)]
            # (Stage 390) its binary's key always; its reach's beside it where the map has it: passed at either, a pass
            # kept at both. A new map moves the reach keys of every entry whose reach a day's lands changed, and the
            # binary's key carries a pass across it (the same binaries, the same data: the same run)
            binary = hashlib.sha256(json.dumps([sha_binary(cmd[0]), lib_memo[cmd[0]], cmd[1:], props.get("ENVIRONMENT"),
                                                env, data] + read_outside(name, impact_map)).encode()).hexdigest()
            key = binary
            if deps is not None:
                reach = impact.key_of(name, impact_map, deps, cmd[1:], props.get("ENVIRONMENT"), env)
                # (Stage 919) and by its case's own text, where the map has the case: its key once its file has changed
                case = impact.case_key_of(name, impact_map, deps, cmd[1:], props.get("ENVIRONMENT"), env)
                key = (["reach:" + reach] if reach else []) + (["case:" + case] if case else []) + [binary]
                by_reach += reach is not None or case is not None
            keys[name] = key
            if use_cache and passed(cache, entry_of(build, name), key):
                skipped.append(name)
                continue
        elif cmd and any(l.startswith("reads:") for l in (props.get("LABELS") or [])):
            # (Stage 119) a script entry that names what it reads (CMake's `reads:PATH` labels): keyed by those paths'
            # content, its command (the repo's root left out), its environment, and any binary of the tree it is given
            # (Stage 1520) and the scripts it runs, whether a label names them or not
            reads = reads_of(cmd, props)
            given = tree_binaries(cmd[1:], build)
            key = reads_key(cmd, props, env, reads, given)
            # (Stage 668) one that runs a binary of the tree: by its reach where the map has it, as a binary's entry
            if given and deps is not None:
                reach = impact.key_of(name, impact_map, deps, cmd[1:], props.get("ENVIRONMENT"), env,
                                      [r for r in reads if os.path.isfile(os.path.join(ROOT, r))])
                if reach is not None:
                    key, by_reach = ["reach:" + reach, key], by_reach + 1
            keys[name] = key
            if use_cache and passed(cache, entry_of(build, name), key):
                skipped.append(name)
                continue
        run.append(name)
    cost_of = lambda n: max([m.get(n, 0.0) for m, _ in measured] + [UNMEASURED_S])
    if untold:  # (Stage 1299)
        chosen, over = untold_chosen(untold, changed_since(os.environ.get("GATE_BASE")), cost_of, UNTOLD_MOST_S)
        run += chosen
        left += over
        left_out["limit"] += over
        print(f"gate_cache: {len(untold)} entries over the limit that nothing tells the reach of (no reads: label, or no row in "
              f"the impact map): {len(chosen)} run" + (f" ({', '.join(chosen)})" if chosen else "")
              + (f"; left to main's gate: {', '.join(over)}" if over else ""), flush=True)
    if reached:  # (Stage 372) the long entries the change reaches: the cheapest first, within GATE_REACHED_MOST_S
        reads = {t["name"]: reads_of(t.get("command") or [], {p["name"]: p["value"] for p in t.get("properties", [])})
                 for t in listing["tests"]}
        reached, before = reached_by(reached, changed_since(os.environ.get("GATE_BASE")), lambda n: list(impact_map.get(n, {}).get("data", []))
                                     + list(impact_map.get(n, {}).get("sources", [])) + reads[n])
        left += before
        if before:
            print(f"gate_cache: nothing of the game differs from main's: {len(before)} long entries that wait for a pass since "
                  "earlier lands are main's gate's", flush=True)
        chosen, over, took = reached_chosen(reached, cost_of, REACHED_MOST_S)
        keys.update({n: k for n, k in reached if n in chosen})
        left += over
        left_out["limit"] += over
        run += chosen
        print(f"gate_cache: {len(chosen)} of the {len(reached)} entries over the limit the change reaches run all the same "
              f"({took:.0f} s of their measured cost, at most {REACHED_MOST_S:g} s)"
              + (": " + ", ".join(f"{n} {cost_of(n):.0f}s" for n in chosen[:6]) + (", ..." if len(chosen) > 6 else "") if chosen else ""),
              flush=True)
    print(f"gate_cache: {len(run)} ctest entries to run, {len(skipped)} unchanged since they passed"
          + (f" at the {LEVEL} level" if use_cache else " (cache off)") + f" ({os.path.basename(build)})"
          + (f"; {by_reach} keyed by what they reach" if by_reach else "")
          + (f"; {len(left_main)} left to main's gate ({os.path.basename(os.environ['GATE_LEAVE'])})" if left_main else "")
          + (f"; {len(left)} left to the full gates, each over its limit ("
             + ", ".join(f"{most:g} s in {f if os.path.sep not in f else os.path.basename(os.path.dirname(os.path.dirname(os.path.dirname(f))))}" for f, most in limits) + ")"
             if left else ""), flush=True)
    # (Stage 123) --cover: of what is to run, the cheapest that between them run every line and branch of the game's
    # code the others run and no entry that passed here at its inputs ran (tools/impact.py, "the cover"); an entry the
    # cover map does not hold runs. Those left are not recorded: a run keyed by binary runs them ((Stage 398) on CI
    # verify-main's daily backstop; the week's uncached run)
    if cover and run and deps is not None:
        cover_map = impact.load(impact.cover_file())
        held = {n: impact.cover_of(n, cover_map) for n in set(run) | set(skipped) if n in keys and key_list(keys[n])[0].startswith("reach:")}
        held = {n: c for n, c in held.items() if c is not None}
        done = set().union(*(held[n] for n in skipped if n in held)) if skipped else set()
        quiet = costs_for(os.path.basename(build))
        cost_of = lambda n: quiet.get(n, UNMEASURED_S)
        still = failing_of(os.path.basename(build))
        failing = {n for n in run if ident.get(n, n) in still}
        if failing:
            print(f"gate_cache: {len(failing)} failed when last run, and run whatever the cover holds: {', '.join(sorted(failing)[:6])}"
                  + (", ..." if len(failing) > 6 else ""), flush=True)
        pool = [n for n in cover_pool(run, held, build, failing) if n not in screen]
        # (Stage 1340) the cover chooses by the lines run; a test of the data judges what the data says: those that read
        # what the branch changed there run beside it (the sanitizers' tree looks for faults of the lines: as before)
        if COVER_OWN_S > 0 and os.path.basename(build) != "build-asan":
            told = [f for f in changed_since(os.environ.get("GATE_BASE")) or [] if f.startswith("data/")]
            mine, pool, over = own_first(pool, impact_map, cost_of, told, COVER_OWN_S)
            if mine or over:
                print(f"gate_cache: {len(mine)} entries that read the data the branch changed run whatever the cover holds "
                      f"({sum(map(cost_of, mine)):.0f} s of their quiet cost)"
                      + (f"; {over} more of them past {COVER_OWN_S:g} s" if over else ""), flush=True)
            # (Stage 1672) and the quick ones; what they run the others need not
            quick, pool, ran = quick_first(pool, held, cost_of, COVER_QUICK_S)
            done = done | ran
            if quick:
                print(f"gate_cache: {len(quick)} test cases of {COVER_QUICK_S:g} s or fewer run whatever the cover holds "
                      f"({sum(map(cost_of, quick)):.0f} s of their quiet cost)", flush=True)
        chosen = set(impact.cover_select(pool, held, cost_of, done))
        spared = [n for n in pool if n not in chosen]
        if spared:
            left_out["cover"] = spared
            run = [n for n in run if n not in set(spared)]
            heavy = sorted(spared, key=lambda n: -cost_of(n))[:6]
            longest = max(chosen, key=cost_of) if chosen else None
            print(f"gate_cache: the cover: {len(chosen)} of the {len(pool)} entries the cover map holds run every line and "
                  f"branch of the game's code the {len(pool)} run ({sum(map(cost_of, chosen)):.0f} s of their "
                  f"{sum(map(cost_of, pool)):.0f} s" + (f"; the longest {longest} {cost_of(longest):.0f}s" if longest else "")
                  + f"), {len(run) - len(chosen)} run that it does not hold or choose among; {len(spared)} left to a run without the cover (a branch's: its train; main's: the backstop): "
                  + ", ".join(f"{n} {cost_of(n):.0f}s" for n in heavy) + (", ..." if len(spared) > len(heavy) else "")
                  + ")", flush=True)
    # (Stage 120) a land's budget (GATE_BUDGET_S, tools/land.py): what fits, the cheapest first; the rest is main's
    # verification's, after the land (the user's rule: the fast tier, then verify, a failure fixed forward)
    if budget > 0 and run:
        quiet = costs_for("build-core")
        cost_of = lambda n: quiet.get(n, UNMEASURED_S)
        try:
            load1 = os.getloadavg()[0]
        except OSError:
            load1 = 0.0
        ncpu = os.cpu_count() or jobs
        share = min(1.0, ncpu / load1) if load1 > ncpu else 1.0
        changed = tooling_changed()
        own, rest = tools_first(run, {t["name"]: t.get("command") for t in listing["tests"]}, cost_of, changed)
        if own:
            print(f"gate_cache: the branch changed the tooling ({', '.join(changed[:4])}"
                  + (", ..." if len(changed) > 4 else "") + f"): its {len(own)} tool entries run whatever the budget "
                  f"({sum(map(cost_of, own)):.0f} s of their quiet cost)", flush=True)
        mine, rest, over = own_first(rest, impact_map, cost_of, changed_files(), budget * jobs)
        if mine:
            print(f"gate_cache: {len(mine)} entries whose own test or data file the branch changed run whatever the budget "
                  f"({sum(map(cost_of, mine)):.0f} s of their quiet cost)" + (f"; {over} more of them past {budget * jobs:g} s"
                                                                              if over else ""), flush=True)
        run, deferred = budget_select(rest, cost_of, budget, jobs, share)
        run = own + mine + run
        left_file = os.path.join(build, "Testing", "left_out.txt")
        os.makedirs(os.path.dirname(left_file), exist_ok=True)
        with open(left_file, "w") as f:  # (Stage 678) what the branch reaches and this gate did not run: a line each
            f.write("".join(f"{n} {cost_of(n):.1f}\n" for n in deferred))
        if deferred:
            heavy = sorted(deferred, key=lambda n: -cost_of(n))[:6]
            print(f"gate_cache: within the land's budget of {budget:g} s on {jobs} cores ({share:.0%} of them free of "
                  f"the machine's other work, a load of {load1:.0f}): {len(run)} run "
                  f"({sum(map(cost_of, run)):.0f} s of their quiet cost), {len(deferred)} left to main's verification "
                  f"({sum(map(cost_of, deferred)):.0f} s: {', '.join(f'{n} {cost_of(n):.0f}s' for n in heavy)}"
                  + (", ..." if len(deferred) > len(heavy) else "") + f"; every name: {os.path.relpath(left_file)})", flush=True)
    # (Stage 210) this machine's share (make quick: no local run past LOCAL_MOST_S): what fits, the cheapest first; the
    # rest on GitHub's runners (tools/remote.py), named in a file
    rest_file = os.path.join(build, "Testing", "local_rest.txt")
    if local > 0:
        try:
            os.unlink(rest_file)
        except OSError:
            pass
    if local > 0 and run:
        quiet = costs_for(os.path.basename(build))
        cost_of = lambda n: quiet.get(n, UNMEASURED_S)
        run, rest = budget_select(run, cost_of, local, jobs)
        if rest:
            os.makedirs(os.path.dirname(rest_file), exist_ok=True)
            with open(rest_file, "w") as f:
                f.write("".join(n + "\n" for n in rest))
            heavy = sorted(rest, key=lambda n: -cost_of(n))[:6]
            print(f"gate_cache: {len(run)} entries here (within {local:g} s on {jobs} cores, about "
                  f"{sum(map(cost_of, run)) / max(jobs, 1):.0f} s); {len(rest)} too long for this machine "
                  f"({sum(map(cost_of, rest)):.0f} s: {', '.join(f'{n} {cost_of(n):.0f}s' for n in heavy)}"
                  + (", ..." if len(rest) > len(heavy) else "") + ")" + ("" if os.environ.get("LOCAL_REST") == "remote" else
                  f": `tools/remote.py check --entries {os.path.relpath(rest_file)}` runs them on GitHub's runners"
                  " (LOCAL_REST=remote: at once)"), flush=True)
            if os.environ.get("LOCAL_REST") == "remote":
                subprocess.run([sys.executable, "-I", os.path.join(ROOT, "tools", "remote.py"), "check", "--entries",
                                rest_file, "--no-wait"])
    out = Selection(build, listing, ident, keys, run, skipped, costs_for)
    out.left = left_out
    return out


# (Stage 668) A path of the tree in a script's command: an argument of its own, or named inside one (`sh -c
# "\"BUILD/chem_tool\" verify ..."`, every golden record's and carry's entry). Before, only an argument of its own
# counted: a script that ran chem_tool inside its string was keyed by its labels alone, and a change to the game's code
# that touched no data left its key, and its cached pass, as they were (carry_record failed on main unseen, 2026-12-21).
TREE_PATH = r"[^\s\"';|&()<>]+"
LINKED = {}  # (a binary's libraries, read once a run: a hundred golden records name one chem_tool)


SCRIPT_PATH = re.compile(r"(?:tools|native/(?:tools|tests|cmake))/[\w./-]+\.(?:py|sh|cmake)\b")
_script_text = {}


def script_uses(path, root):
    """The scripts of the tree that PATH, one of them, uses: (the modules it imports, wherever in it; those it names by path)."""
    if (path, root) not in _script_text:
        there = lambda p: os.path.isfile(os.path.join(root, p))
        try:
            text = open(os.path.join(root, path), encoding="utf-8", errors="replace").read()
        except OSError:
            text = ""
        named = {os.path.normpath(p) for p in SCRIPT_PATH.findall(text)}
        found = set()
        try:
            nodes = list(ast.walk(ast.parse(text))) if path.endswith(".py") else []
        except SyntaxError:
            nodes = []
        for n in nodes:
            for m in [a.name for a in n.names] if isinstance(n, ast.Import) else [n.module or ""] if isinstance(n, ast.ImportFrom) else []:
                for d in dict.fromkeys((os.path.dirname(path), "tools", "tools/ci", "native/tools")):
                    f = os.path.join(d, *m.split(".")) + ".py"
                    if m and there(f):
                        found.add(f)
                        break
        _script_text[(path, root)] = found, {p for p in named if there(p)} - {path}
    return _script_text[(path, root)]


def own_scripts(cmd, root=None):
    """(Stage 1520, docs/TDD_1520_ITS_OWN_SCRIPT.md) The scripts of the tree that an entry's command runs: those it is given,
    whole or inside a word of it, what those import, at any depth, and what those it is given name by path."""
    root = root or ROOT
    given = set()
    for word in cmd:
        for p in re.findall(re.escape(root + os.sep) + r"([^\s\"';]+\.(?:py|sh|cmake))(?![\w.])", word):
            p = os.path.normpath(p)
            if os.path.isfile(os.path.join(root, p)) and not p.startswith("native/build"):
                given.add(p)
    seen, todo = set(), list(given)
    while todo:
        p = todo.pop()
        if p not in seen:
            seen.add(p)
            todo += script_uses(p, root)[0]
    # (a script named by path, itself alone: it may be a word in a comment, and what gate_cache.py imports would have the
    # 22 s of asan_frames run at every change of the tools)
    return seen | {p for g in given for p in script_uses(g, root)[1]}


def reads_of(cmd, props, root=None):
    """What a script entry reads: its `reads:PATH` labels, and (Stage 1520) the scripts it runs that no label holds. A label
    names what the script looks at, and the script itself was in no key: 1453 and 1481 changed tools/remote.py, and its
    self-test, whose labels name two other files, was taken from main's pass before them. [] where it has no label."""
    reads = {l[6:] for l in (props.get("LABELS") or []) if l.startswith("reads:")}
    if not reads:
        return []
    held = lambda p: any(p == r or p.startswith(r.rstrip("/") + "/") for r in reads)
    return sorted(reads | {p for p in own_scripts(cmd, root) if not held(p)})


def reads_key(cmd, props, env, reads, given):
    """(Stage 119) A script entry's key: the content of READS (reads_of's), its command (the repo's root left out), its
    environment, and GIVEN, the tree's binaries it is given."""
    return hashlib.sha256(json.dumps(["reads", [c.replace(ROOT, "") for c in cmd], props.get("ENVIRONMENT"), env,
                                      fingerprint(reads), given]).encode()).hexdigest()


def tree_binaries(args, build):
    """The files of BUILD that ARGS name, whole or inside them, and the shared libraries of BUILD they link, with their
    binaries' hashes: [(path in BUILD, sha)]."""
    out = {}
    for a in args:
        for p in [a] + re.findall(re.escape(build + os.sep) + TREE_PATH, a):
            if os.path.isfile(p) and os.path.abspath(p).startswith(build + os.sep):
                out.setdefault(os.path.relpath(p, build), p)
    for p in list(out.values()):
        if p not in LINKED:
            LINKED[p] = linked_libs(p, build)
        for lib in LINKED[p]:
            out.setdefault(os.path.relpath(lib, build), lib)
    return [(rel, sha_binary(p)) for rel, p in sorted(out.items())]


def ctest(build, jobs, regex, use_cache, limits=(), budget=0.0, cover=False, results_out=None, local=0.0):
    chosen = select(build, jobs, regex, use_cache, limits, budget, cover, local)
    if os.environ.get("GATE_DRY_RUN") == "1":  # (Stage 123) what would run, and nothing run
        print("gate_cache: dry run: " + " ".join(chosen.run), flush=True)
        return 0
    cost = plan_costs(chosen, os.path.basename(chosen.build), known_only=True) if LIMITS_ON == "1" and chosen.run else None
    return execute(chosen.build, chosen.run, chosen.keys, chosen.ident, jobs, results_out, cost)


# (Stage 346) Each entry's own time limit, from what it costs: LIMIT_FACTOR times its seconds, LIMIT_MIN_S at least
# and LIMIT_MAX_S at most (an entry's own TIMEOUT, a verify_keys' 900, kept). An entry that hangs fails in minutes,
# named, instead of holding its shard until the job's limit (two hours: on 2026-12-08 a train's shard ran half an
# hour past its eleven others). GATE_LIMITS=1 (CI's gates, tools/ci/gate_env.sh; the train's): on. (Stage 363) The
# sanitizers' tree's most is its job's two hours (GATE_LIMIT_MAX_S, gate_env.sh): its entries run ten to thirty times
# the release tree's, alum_lab.4 an hour, and 900 s cut eleven of them in main's verification of 2026-12-09
LIMITS_ON = os.environ.get("GATE_LIMITS", "0")
LIMIT_FACTOR = float(os.environ.get("GATE_LIMIT_FACTOR", "10"))
LIMIT_MIN_S = float(os.environ.get("GATE_LIMIT_MIN_S", "300"))
LIMIT_MAX_S = float(os.environ.get("GATE_LIMIT_MAX_S", "900"))
LIMIT_MARK = "# gate_cache: each entry's time limit (Stage 346)"
# (Stage 346) A failed entry run once more before it counts: one that passes then is a flake, said ("!! flaky") and
# in the results, and does not fail the run; its pass is not cached (it runs again next time). More than RETRY_MOST
# failed: something is broken, not flaky, and none is run again. GATE_RETRY=1 (CI's release tree, the train's gates;
# never the sanitizers': a memory error that shows now and then is a bug, not a flake).
RETRY = os.environ.get("GATE_RETRY", "0")
RETRY_MOST = int(os.environ.get("GATE_RETRY_MOST", "20"))


def limit_of(seconds):
    """(Stage 346) An entry's time limit from its seconds (None: not measured, the most)."""
    if seconds is None:
        return LIMIT_MAX_S
    return min(LIMIT_MAX_S, max(LIMIT_MIN_S, LIMIT_FACTOR * seconds))


def write_limits(build, names, cost, order=None):
    """(Stage 346) NAMES' time limits (COST: their seconds) written at the end of BUILD's CTestTestfile.cmake, where
    ctest reads them over the test's own properties (between LIMIT_MARK and the file's end: made again each run, and
    by cmake at its next configure). An entry with a TIMEOUT of its own keeps it. Returns {entry: limit}.
    (Stage 1728) ORDER, each entry's planned seconds: its COST, which ctest starts the longest of first."""
    path = os.path.join(build, "CTestTestfile.cmake")
    try:
        text = open(path).read()
    except OSError:
        return {}
    head = text.split("\n" + LIMIT_MARK + "\n")[0].rstrip("\n")
    # (a name as cmake writes it: [=[name]=] (this Mac's cmake), or "name" (the runners'))
    name = r'(?:\[=\[([^\]]+)\]=\]|"([^"]+)")'
    defined = {a or b for a, b in re.findall(r"add_test\(" + name, head)}
    own = {a or b for a, b in re.findall(r"set_tests_properties\(" + name + r" PROPERTIES[^\n]*\bTIMEOUT\b", head)}
    limits = {n: limit_of((cost or {}).get(n)) for n in names if n in defined and n not in own}
    body = "".join(f"set_tests_properties([=[{n}]=] PROPERTIES TIMEOUT {t:.0f})\n" for n, t in sorted(limits.items()))
    body += "".join(f"set_tests_properties([=[{n}]=] PROPERTIES COST {order[n]:.3f})\n" for n in sorted(names)
                    if n in defined and (order or {}).get(n, 0.0) > 0.0)
    tmp = f"{path}.{os.getpid()}.tmp"
    with open(tmp, "w") as f:
        f.write(head + "\n" + LIMIT_MARK + "\n" + body)
    os.replace(tmp, path)
    return limits


# (Stage 760) A hang names itself: an entry still running near its time limit (Stage 346) has its process's threads'
# stacks taken (gdb, else eu-stack) before ctest kills it, printed and kept in Testing/hangs/<entry>.txt. On 2026-12-22
# smooth_screen.18 was cut at 300 s under the sanitizers, a hundred times its 3.2 s, and nothing said where it stood.
# Linux alone (its /proc); GATE_STACKS=0: off. Taken LEAD_S before the limit (a tenth of it where that is less).
STACKS = os.environ.get("GATE_STACKS", "1")
STACKS_LEAD_S = float(os.environ.get("GATE_STACKS_LEAD_S", "30"))
STACKS_MOST_LINES = 600  # (printed of a process; the file has all)


def stacks_at(limit):
    """(Stage 760) The seconds an entry with LIMIT has run when its stacks are taken."""
    return limit - min(STACKS_LEAD_S, 0.1 * limit)


def commands_of(listing, names):
    """(Stage 760) {argv tuple: entry} of NAMES, from ctest's --show-only=json-v1 LISTING."""
    wanted = set(names)
    return {tuple(t["command"]): t["name"] for t in listing.get("tests", []) if t["name"] in wanted and t.get("command")}


def procs(proc="/proc"):
    """(Stage 760) {pid: (ppid, argv tuple)} of this machine's processes, from PROC."""
    out = {}
    for d in os.listdir(proc):
        if not d.isdigit():
            continue
        try:
            stat = open(os.path.join(proc, d, "stat")).read()
            argv = open(os.path.join(proc, d, "cmdline"), "rb").read().split(b"\0")
        except OSError:
            continue
        ppid = int(stat[stat.rindex(")") + 2:].split()[1])
        out[int(d)] = (ppid, tuple(a.decode(errors="replace") for a in argv if a))
    return out


def tree_of(pid, table):
    """(Stage 760) PID and every process under it, in TABLE ({pid: (ppid, argv)}), parents first."""
    out, frontier = [pid], [pid]
    while frontier:
        frontier = [p for p, (pp, _) in sorted(table.items()) if pp in frontier and p not in out]
        out += frontier
    return out


def due(running, commands, limits, now):
    """(Stage 760) Of RUNNING ({pid: (argv, first seen)}), the (pid, entry, seconds, limit) whose entry (COMMANDS) has run
    to its stacks' time under LIMITS."""
    out = []
    for pid, (argv, since) in sorted(running.items()):
        name = commands.get(argv)
        if name in limits and now - since >= stacks_at(limits[name]):
            out.append((pid, name, now - since, limits[name]))
    return out


def stack_command(pid):
    """(Stage 760) The command that prints PID's threads' stacks, or None: gdb (else eu-stack); through sudo where Yama
    lets only a process's ancestors trace it (a runner's default: ctest's child is no child of gdb's)."""
    import shutil
    if shutil.which("gdb"):
        cmd = ["gdb", "-batch", "-nx", "-p", str(pid), "-ex", "set pagination off", "-ex", "thread apply all bt", "-ex", "detach"]
    elif shutil.which("eu-stack"):
        cmd = ["eu-stack", "-p", str(pid)]
    else:
        return None
    try:
        scope = open("/proc/sys/kernel/yama/ptrace_scope").read().strip()
    except OSError:
        scope = "0"
    if scope != "0" and os.geteuid() != 0 and shutil.which("sudo"):
        cmd = ["sudo", "-n"] + cmd
    return cmd


class StackWatch:
    """(Stage 760) While a ctest runs (CTEST, its Popen): each of its entries' processes near its limit has its stacks
    taken, once, into BUILD's Testing/hangs/."""

    def __init__(self, build, ctest, commands, limits, every=2.0, table=procs, command=stack_command, say=print):
        self.build, self.ctest, self.commands, self.limits = build, ctest, commands, limits
        self.every, self.table, self.command, self.say = every, table, command, say
        self.taken, self.stop = [], threading.Event()
        self.thread = threading.Thread(target=self.run, daemon=True)

    def __enter__(self):
        self.thread.start()
        return self

    def __exit__(self, *exc):
        self.stop.set()
        self.thread.join(timeout=120)

    def run(self):
        running, done = {}, set()
        while not self.stop.wait(self.every):
            try:
                table = self.table()
            except OSError:
                continue
            now = time.monotonic()
            children = {p: argv for p, (pp, argv) in table.items() if pp == self.ctest.pid}
            running = {p: running.get(p, (argv, now)) for p, argv in children.items()}
            for pid, name, ran, limit in due(running, self.commands, self.limits, now):
                if pid not in done:
                    done.add(pid)
                    self.take(pid, name, ran, limit, table)

    def take(self, pid, name, ran, limit, table):
        head = f"!! gate_cache: {name} still running at {ran:.0f} s of its {limit:.0f} s limit: its threads' stacks"
        parts = []
        for p in tree_of(pid, table):
            cmd = self.command(p)
            if cmd is None:
                parts.append(f"(no gdb or eu-stack here: process {p} not read)")
                break
            try:
                done = subprocess.run(cmd, capture_output=True, text=True, timeout=90)
                text = done.stdout + done.stderr
            except (OSError, subprocess.TimeoutExpired) as e:
                text = f"({' '.join(cmd[:3])}: {e})"
            parts.append(f"== process {p}: {' '.join(table.get(p, (0, ()))[1])[:300]}\n{text}")
        folder = os.path.join(self.build, "Testing", "hangs")
        os.makedirs(folder, exist_ok=True)
        path = os.path.join(folder, re.sub(r"[^\w.-]", "_", name) + ".txt")
        with open(path, "w") as f:
            f.write(head + "\n" + "\n".join(parts))
        self.taken.append((name, path))
        shown = []
        for part in parts:
            lines = part.splitlines()
            shown += lines[:STACKS_MOST_LINES] + ([f"... ({len(lines) - STACKS_MOST_LINES} lines more in {path})"] if len(lines) > STACKS_MOST_LINES else [])
        self.say(head + f" (all in {path}):\n" + "\n".join(shown), flush=True)


# (Stage 958, docs/TDD_958_A_SHARD_ENDS_ITSELF.md) a shard of a plan ends itself after this many seconds, before its job's
# two hours are up (0: never; tools/ci/gate_env.sh): what it did not end is not passed, and what it measured is kept. Cut by
# the job, a shard left no results at all, so the entries that made it long were planned unmeasured at every run after
SHARD_MOST_S = float(os.environ.get("GATE_SHARD_MOST_S", "0"))


def run_ctest(build, names, jobs, tag="", limits=None, stop_at=None):
    """One ctest run of NAMES in BUILD: (its code, the entries seen, those passed, their seconds, (Stage 385) the failed
    ones' seconds), from its junit. (Stage 958) STOP_AT (time.time()'s): nothing started past it, what runs then cut."""
    junit = os.path.join(build, "Testing", f"gate_cache_junit{tag}.xml")
    # (Stage 190) the entries by a file of their names, not a regular expression of them: past about 1,500 names
    # ctest's expression is "too big", it finds no tests and returns 0 (main's verification ran no release entry
    # from 2026-12-03 11:28 on, its list grown past that)
    listed = os.path.join(build, "Testing", f"gate_cache_run{tag}.txt")
    os.makedirs(os.path.dirname(listed), exist_ok=True)
    with open(listed, "w") as f:
        f.write("".join(n + "\n" for n in names))
    try:
        os.unlink(junit)  # (a run that writes none leaves no earlier run's)
    except OSError:
        pass
    # (Stage 68) GATE_TEST_LOAD=n: no entry started while the machine's load is over n. Off unless asked: ctest
    # then starts none at all, its own first among them, while another's run keeps the load up, and a gate
    # waited out another worktree's whole run
    most_load = os.environ.get("GATE_TEST_LOAD", "")
    argv = (["ctest", "--test-dir", build, "-j", str(jobs)] + (["--test-load", most_load] if most_load else [])
            + (["--stop-time", time.strftime("%H:%M:%S", time.localtime(stop_at))] if stop_at else [])
            + ["--output-on-failure", "--tests-from-file", listed, "--output-junit", junit])
    if limits and STACKS == "1" and os.path.isdir("/proc"):  # (Stage 760) a hang names itself
        listing = json.loads(subprocess.run(["ctest", "--test-dir", build, "--show-only=json-v1"], capture_output=True, text=True).stdout or "{}")
        p = subprocess.Popen(argv)
        with StackWatch(build, p, commands_of(listing, names), limits):
            code = p.wait()
    else:
        code = subprocess.run(argv).returncode
    seen, ok, times, failed_times = set(), set(), {}, {}
    try:
        text = open(junit).read()
        seen = set(re.findall(r'<testcase name="([^"]+)"', text))
        ok = set(re.findall(r'<testcase name="([^"]+)"[^>]*status="run"', text))
        ok -= set(re.findall(r'<testcase name="([^"]+)"[^>]*status="fail"', text))
        for tag_ in re.findall(r"<testcase [^>]*>", text):
            n, t = re.search(r'name="([^"]+)"', tag_), re.search(r'time="([\d.]+)"', tag_)
            if n and t:
                (times if n.group(1) in ok else failed_times)[n.group(1)] = float(t.group(1))
        for line in pace_said(text):
            print(line, flush=True)
    except OSError:
        pass
    return code, seen, ok, times, failed_times


def pace_said(junit):
    """(Stage 668) The CPU floors missed in a ctest run, from its JUNIT's text: check_pace's `!! pace: ...` lines, of a
    floor known to be missed (its record's `owed`): the entry passes, and ctest prints nothing of one that passed."""
    return sorted({html.unescape(l) for l in re.findall(r"(?:^|>)(!! pace: [^<\n]*)", junit, re.M)})


def cut_by_the_end(failed_times, limits):
    """(Stage 958) Of the entries that failed in a run that reached its stop time (their seconds, ctest's "Timeout" alone),
    those not at their own limit: cut by the run's end, neither passed nor failed."""
    return {n: t for n, t in failed_times.items() if n not in timed_out(failed_times, limits)}


def timeouts_in(junit):
    """(Stage 958) The entries a junit file says ctest cut ("Timeout"), at their own limit or at the run's stop time."""
    try:
        text = open(junit).read()
    except OSError:
        return set()
    return {m.group(1) for m in re.finditer(r'<testcase name="([^"]+)"(?:(?!</testcase>).)*?<failure message="Timeout"', text, re.S)}


def execute(build, run, keys, ident, jobs, results_out=None, cost=None, most_s=0.0, order=None):
    """Runs RUN in BUILD's ctest (a file of their names), records each entry's pass or failure by its key at this
    run's level, its time in the history, the tree's costs; (Stage 191) RESULTS_OUT: the same as a file, for
    merge-state (a CI shard's). (Stage 346) COST, each entry's seconds: their time limits (GATE_LIMITS=1); a failed
    entry run once more (GATE_RETRY=1). (Stage 958) MOST_S: the run ends itself after that many seconds (0: never), and
    fails: what it cut or never started is left out of the results' "ran" (merge-state: "never ran")."""
    stop_at = time.time() + most_s if most_s > 0 else None
    unended = set()
    status = 0
    ok, times, flaky, cut = set(), {}, [], {}
    limits = {}
    if run:
        if LIMITS_ON == "1":
            limits = write_limits(build, run, cost, order)
            if limits:
                print(f"gate_cache: time limits for {len(limits)} entries, {min(limits.values()):.0f} to "
                      f"{max(limits.values()):.0f} s", flush=True)
        status, seen, ok, times, failed_times = run_ctest(build, run, jobs, limits=limits, stop_at=stop_at)
        ended = {}
        if stop_at and time.time() >= stop_at - 2:
            at_end = timeouts_in(os.path.join(build, "Testing", "gate_cache_junit.xml"))
            ended = cut_by_the_end({n: t for n, t in failed_times.items() if n in at_end}, limits)
            unended = set(ended) | {n for n in run if n not in seen}
            print(f"!! gate_cache: ended after {most_s:.0f} s, before its job is cut: {len(ok)} passed, {len(ended)} cut while "
                  f"they ran ({', '.join(f'{n} {t:.0f} s' for n, t in sorted(ended.items())) or 'none'}), "
                  f"{len(unended) - len(ended)} not started; the times measured are kept for the next plan", flush=True)
            status = status or 1
        failed = [n for n in run if n in seen and n not in ok and n not in unended]
        if RETRY == "1" and failed and len(failed) <= RETRY_MOST and not unended:
            print(f"gate_cache: {len(failed)} failed: run once more ({', '.join(failed[:6])}"
                  + (", ..." if len(failed) > 6 else "") + ")", flush=True)
            _, _, again_ok, _, _ = run_ctest(build, failed, jobs, tag="_retry", limits=limits)
            flaky = sorted(n for n in failed if n in again_ok)
            for n in flaky:
                print(f"!! flaky: {n} failed, then passed", flush=True)
            if len(flaky) == len(failed):
                status = 0
        # (Stage 190) every entry asked for ran, or the run fails: an entry not run is not a pass
        missing = [n for n in run if n not in seen]
        if missing:
            print(f"!! gate_cache: {len(missing)} of {len(run)} entries did not run ({', '.join(missing[:5])}"
                  + (", ..." if len(missing) > 5 else "") + ")", flush=True)
            status = status or 1
        record_history(build, {ident.get(n, n): t for n, t in times.items()})
        # (Stage 385) an entry cut at its limit took at least that long: its cost's floor until it passes
        cut = {ident.get(n, n): t for n, t in timed_out(failed_times, limits).items()}
        if cut:
            print(f"!! gate_cache: {len(cut)} cut at their time limits, their next limits from those seconds: "
                  + ", ".join(f"{n} {t:.0f} s" for n, t in sorted(timed_out(failed_times, limits).items())[:6]), flush=True)
        cut.update({ident.get(n, n): t for n, t in ended.items()})  # (Stage 958) it takes at least that long
        record_timeouts(os.path.basename(build), cut, {ident.get(n, n) for n in times})
        failing = sorted({ident.get(n, n) for n in failed if n not in flaky})
        record_failing(os.path.basename(build), failing, {ident.get(n, n) for n in ok})
        def changes(cache):
            for name in run:
                if name in keys and name not in unended:
                    record(cache, entry_of(build, name), keys[name], name in ok)  # (a flake's pass is not kept)
        update(changes)
        share_costs(build)
    if results_out:
        write_results(results_out, build, [n for n in run if n not in unended], keys, ident, ok, times, flaky, cut, failing if run else (), unended)
    return status


# ---------------------------------------------------------------- (Stage 191) CI: a plan in shards, run apart, merged

SEED = os.path.join(ROOT, "tools", "ci", "costs_seed.json")  # the quiet costs by case, where a runner has measured none


def seed_of(kind):
    try:
        return json.load(open(SEED)).get(kind, {})
    except (OSError, ValueError):
        return {}


def seed_said(chosen, kind):
    """(Stage 1728) Where a plan's seconds are the seed's: with no saved state of KIND's, or for the entries the state
    never timed; the seed's date, run and commit (its "from"), "" where every entry was measured."""
    try:
        whence = json.load(open(SEED)).get("from", {}).get(kind, {})
    except (OSError, ValueError):
        whence = {}
    known, seed = plan_costs(chosen, kind, known_only=True), seed_of(kind)
    seeded = sum(1 for n in chosen.run if n not in known and chosen.ident.get(n, n) in seed)
    guessed = sum(1 for n in chosen.run if n not in known and chosen.ident.get(n, n) not in seed)
    if not seeded and not guessed:
        return ""
    return (("no saved state: " if not median_costs(kind) else "") + f"{seeded} of {len(chosen.run)} entries planned from "
            f"the seeds of {whence.get('date', 'a date not kept')} (run {whence.get('run', 'not kept')}, commit "
            f"{whence.get('commit', 'not kept')}), {guessed} guessed")


# (Stage 1728) a shard is planned to end this share of its most (GATE_SHARD_MOST_S) before it: a runner's own spread
SHARD_MARGIN = 0.2


def past_most(shards, loads, cost, most_s):
    """What a plan holds that a shard cannot surely end: its shards past MOST_S less SHARD_MARGIN, and each entry past
    it alone, by name; [] where none, or with no most."""
    most = most_s * (1.0 - SHARD_MARGIN)
    if most <= 0:
        return []
    return [f"shard {i + 1} at {l:.0f} s" for i, l in enumerate(loads) if l > most] + [
        f"{n} alone {cost[n]:.0f} s" for shard in shards for n in shard if cost[n] > most]


def props_of(t):
    return {p["name"]: p["value"] for p in t.get("properties", [])}


def fixture_groups(listing, names):
    """NAMES in groups that share a fixture (FIXTURES_SETUP, FIXTURES_REQUIRED): a shard runs a group whole, or ctest
    would play the fixture's setup again in every shard that needs it. A group: a sorted list."""
    wanted = set(names)
    parent = {n: n for n in names}

    def find(n):
        while parent[n] != n:
            parent[n] = parent[parent[n]]
            n = parent[n]
        return n
    by_fixture = {}
    for t in listing["tests"]:
        if t["name"] not in wanted:
            continue
        props = props_of(t)
        for f in (props.get("FIXTURES_SETUP") or []) + (props.get("FIXTURES_REQUIRED") or []):
            by_fixture.setdefault(f, []).append(t["name"])
    for members in by_fixture.values():
        for m in members[1:]:
            a, b = find(members[0]), find(m)
            if a != b:
                parent[max(a, b)] = min(a, b)
    groups = {}
    for n in names:
        groups.setdefault(find(n), []).append(n)
    return sorted((sorted(g) for g in groups.values()), key=lambda g: g[0])


TIMEOUT_SHARE = 0.97  # (Stage 385) a failed entry that ran this share of its limit or more was cut at it


def timed_out(failed_times, limits):
    """(Stage 385) Of the failed entries' seconds, those cut at their time limit (LIMITS: {entry: seconds})."""
    return {n: t for n, t in failed_times.items() if n in limits and t >= TIMEOUT_SHARE * limits[n]}


def failing_path(kind):
    return os.path.join(COSTS, kind + ".failing.json")


def failing_of(kind):
    """(Stage 1210) The entries (by case) that failed when last run in the sanitizers' tree and have not passed since."""
    try:
        return set(json.load(open(failing_path(kind))))
    except (OSError, ValueError):
        return set()


def record_failing(kind, failed, passed):
    """(Stage 1210) FAILED added to those of KIND that failed when last run, PASSED taken out: the sanitizers' tree alone."""
    import fcntl
    if kind != "build-asan" or not (set(failed) - failing_of(kind) or set(passed) & failing_of(kind)):
        return
    os.makedirs(COSTS, exist_ok=True)
    with open(CACHE + ".lock", "w") as lock:
        fcntl.flock(lock, fcntl.LOCK_EX)
        now = (failing_of(kind) - set(passed)) | set(failed)
        tmp = f"{failing_path(kind)}.{os.getpid()}.tmp"
        with open(tmp, "w") as f:
            json.dump(sorted(now), f)
        os.replace(tmp, failing_path(kind))


def timeouts_path(kind):
    return os.path.join(COSTS, kind + ".timeouts.json")


def timeouts_of(kind):
    """(Stage 385) Each entry's floor (by its case): the seconds it was last cut at, until it passes."""
    try:
        return json.load(open(timeouts_path(kind)))
    except (OSError, ValueError):
        return {}


def record_timeouts(kind, cut, passed):
    """(Stage 385) CUT ({case: seconds}) as floors of their costs, the most of the floor and these; the PASSED cases'
    floors cleared. A timed-out entry records no cost (ctest's file: a pass's alone; the history: a pass's alone), so
    its limit, made from its cost before, never grew: chem_tests.solution.7 cut at 606 s at every verification once
    Stage 341 made it three times as long under the sanitizers."""
    import fcntl
    floors = timeouts_of(kind)
    if not cut and not (set(passed) & set(floors)):
        return
    os.makedirs(COSTS, exist_ok=True)
    with open(CACHE + ".lock", "w") as lock:
        fcntl.flock(lock, fcntl.LOCK_EX)
        floors = timeouts_of(kind)
        for n, t in cut.items():
            floors[n] = round(max(floors.get(n, 0.0), t), 3)
        for n in passed:
            floors.pop(n, None)
        tmp = f"{timeouts_path(kind)}.{os.getpid()}.tmp"
        with open(tmp, "w") as f:
            json.dump(floors, f, sort_keys=True)
        os.replace(tmp, timeouts_path(kind))


def floored(cost, ident, kind):
    """(Stage 385) COST ({entry: seconds}) with each entry's timeout floor: never less than it was cut at."""
    floors = timeouts_of(kind)
    if not floors:
        return cost
    out = dict(cost)
    for n, i in ident.items():
        if i in floors:
            out[n] = max(out.get(n, 0.0), floors[i])
    return out


def plan_costs(chosen, kind, known_only=False):
    """Each entry's seconds for a plan: its quietest measured (this machine's history and costs), else the seed's
    (tools/ci/costs_seed.json, by its case), else the median of its binary's entries, else UNMEASURED_S. (Stage 363)
    KNOWN_ONLY: the measured alone, what a time limit is made from (a guess, a median of a binary's entries, sets
    none: an entry of `sh` was given ten times the median of the lints, verify_golden.alum.person's 2168 s under the
    sanitizers cut at it). (Stage 662) Nor does the seed, this Mac's quiet costs of 12-12: under the sanitizers on a
    runner lab_tests.footprint.6 took 384 s (seeded 45) and next_body.7.0 568 s (seeded 12.4), and main's
    verification cut them at 450 and 300 s, their first runs there. Unmeasured, an entry is given the tree's most;
    once a run measures it (or cuts it: its floor, Stage 385), its own."""
    measured = chosen.costs_for(kind, seeded=not known_only)
    if os.environ.get("GATE_PLAN_COST") == "median":  # (Stage 308) by case, as costs_for's quiet ones
        typical = median_costs(kind)
        measured = dict(measured, **{n: typical[i] for n, i in chosen.ident.items() if i in typical})
        measured = floored(measured, chosen.ident, kind)  # (Stage 385) the median under a timeout's floor
    seed = seed_of(kind)
    binary = {t["name"]: os.path.basename((t.get("command") or ["?"])[0]) for t in chosen.listing["tests"]}
    cost = {}
    for n in chosen.run:
        if n in measured:
            cost[n] = measured[n]
        elif chosen.ident.get(n, n) in seed and not known_only:
            cost[n] = seed[chosen.ident.get(n, n)]
    if known_only:
        return cost
    for n in chosen.run:
        if n not in cost:
            same = sorted(c for m, c in cost.items() if binary.get(m) == binary.get(n))
            cost[n] = same[len(same) // 2] if same else UNMEASURED_S
    return cost


def group_weight(g, cost, processors, cores):
    """A group's seconds on a runner: its entries' seconds, each times the cores it holds (PROCESSORS, at most CORES)
    over CORES."""
    return sum(cost[n] * min(max(processors.get(n, 1), 1), cores) for n in g) / cores


# (Stage 192) a shard's least work worth a runner of its own (a runner's start, its checkout and the kit, is about a
# minute; a commit gate's four shards of 25 s each waited for runners in the five-job queue)
SHARD_S = float(os.environ.get("GATE_SHARD_S", "240"))


def shards_needed(groups, cost, processors, most, cores, shard_s=SHARD_S):
    """(Stage 192) As few shards as hold the work at about SHARD_S seconds each, MOST at most, one at least."""
    total = sum(group_weight(g, cost, processors, cores) for g in groups)
    return max(1, min(most, int(-(-total // shard_s)) if shard_s > 0 else most))


def shard_plan(groups, cost, processors, shards, cores):
    """(Stage 191) GROUPS in SHARDS by the longest processing time first: each group's weight its seconds on a runner
    (group_weight), a group to the shard least loaded so far (ties: the lower index). Deterministic: the same groups
    and costs give the same plan. Returns (shards' entries, shards' loads in seconds)."""
    def weight(g):
        return group_weight(g, cost, processors, cores)
    loads, out = [0.0] * shards, [[] for _ in range(shards)]
    for g in sorted(groups, key=lambda g: (-weight(g), g[0])):
        i = min(range(shards), key=lambda k: (loads[k], k))
        out[i].extend(g)
        loads[i] += weight(g)
    return [sorted(o) for o in out], loads


def binaries_of(build, listing, names):
    """The tree's binaries NAMES run and the libraries they link, each by its content (sha_binary): a shard checks its
    kit against the plan's."""
    wanted, out = set(names), {}
    for t in listing["tests"]:
        cmd = t.get("command") or []
        if t["name"] in wanted and cmd and os.path.isfile(cmd[0]) and os.path.abspath(cmd[0]).startswith(build + os.sep):
            for f in [cmd[0]] + linked_libs(cmd[0], build):
                out[os.path.relpath(f, build)] = sha_binary(f)
    return dict(sorted(out.items()))


# (Stage 938, docs/TDD_938_QUICK_CHECKS_FIRST.md) a branch gate's quick checks: what its build job runs before a shard starts
QUICK_S = 3.0        # an entry no longer than this, by a time measured
QUICK_ALL_S = 150.0  # and no more than this together, the cheapest first (100 s of CPU on 2026-12-23: half a minute there)
QUICK_NOT = ("godot_api_matches_binary",)  # (reads a submodule, which the build job has not)


def quick_of(run, groups, known, processors):
    """Of RUN, the entries that check the repository's lists, records and tools: no test case, alone in its fixture group,
    of one core, KNOWN to take QUICK_S at most; the cheapest first, QUICK_ALL_S together. In RUN's order."""
    alone = {g[0] for g in groups if len(g) == 1}
    can = [n for n in run if n in alone and not re.match(r"(lab|chem)_tests\.", n) and n not in QUICK_NOT
           and processors.get(n, 1) <= 1 and known.get(n, QUICK_S + 1) <= QUICK_S]
    held, total = set(), 0.0
    for n in sorted(can, key=lambda n: (known[n], n)):
        total += known[n]
        if total > QUICK_ALL_S:
            break
        held.add(n)
    return [n for n in run if n in held]


def write_plan(path, chosen, shards, cores, quick=False):
    kind = os.path.basename(chosen.build)
    cost = plan_costs(chosen, kind)
    processors = {}
    for t in chosen.listing["tests"]:
        try:
            processors[t["name"]] = int(props_of(t).get("PROCESSORS", 1))
        except (TypeError, ValueError):
            processors[t["name"]] = 1
    groups = fixture_groups(chosen.listing, chosen.run)
    known = plan_costs(chosen, kind, known_only=True)
    first = quick_of(chosen.run, groups, known, processors) if quick else []
    groups = [g for g in groups if g[0] not in set(first)]
    shards = shards_needed(groups, cost, processors, shards, cores)
    parts, loads = shard_plan(groups, cost, processors, shards, cores)
    plan = {"version": 1, "kind": kind, "level": LEVEL, "env": rc_env(), "cores": cores,
            "binaries": binaries_of(chosen.build, chosen.listing, chosen.run),
            "keys": {n: chosen.keys[n] for n in chosen.run if n in chosen.keys},
            "ident": {n: chosen.ident.get(n, n) for n in chosen.run},
            "cost": {n: round(c, 3) for n, c in known.items()}, "order": {n: round(c, 3) for n, c in cost.items()}, "first": first, "left": {k: sorted(v) for k, v in chosen.left.items()}, "shards": parts, "loads": [round(l, 1) for l in loads]}
    os.makedirs(os.path.dirname(os.path.abspath(path)), exist_ok=True)
    with open(path, "w") as f:
        json.dump(plan, f, indent=0, sort_keys=True)
    if quick:
        print(f"gate_cache: {len(first)} quick checks before a shard starts ({sum(known[n] for n in first):.0f} s of their measured cost)", flush=True)
    print(f"gate_cache: a plan of {len(chosen.run) - len(first)} entries in {shards} shards of {cores} cores, their loads "
          + ", ".join(f"{l:.0f} s" for l in loads) + f" ({path})", flush=True)
    said, long = seed_said(chosen, kind), past_most(parts, loads, cost, SHARD_MOST_S)
    if said:
        print(f"gate_cache: {said}", flush=True)
    if long:
        print(f"!! gate_cache: past {SHARD_MOST_S * (1.0 - SHARD_MARGIN):.0f} s, may be cut at {SHARD_MOST_S:.0f} s: " + ", ".join(long), flush=True)
    return 0


def estimate(chosen, cores, ci_shards, ci_cores):
    """(Stage 307) What a run of CHOSEN would hold, nothing run: its entries, their seconds summed, its makespan here on
    CORES (one shard: the plan's rule, fixture groups whole), its longest group, and its longest shard on CI (as the
    plan cuts it for CI_SHARDS runners of CI_CORES, this machine's seconds)."""
    kind = os.path.basename(chosen.build)
    cost = plan_costs(chosen, kind)
    processors = {}
    for t in chosen.listing["tests"]:
        try:
            processors[t["name"]] = int(props_of(t).get("PROCESSORS", 1))
        except (TypeError, ValueError):
            processors[t["name"]] = 1
    groups = fixture_groups(chosen.listing, chosen.run)
    _, here = shard_plan(groups, cost, processors, 1, max(cores, 1)) if groups else ([], [0.0])
    longest = max((sum(cost[n] for n in g) for g in groups), default=0.0)
    shards = shards_needed(groups, cost, processors, ci_shards, ci_cores) if groups else 0
    _, ci = shard_plan(groups, cost, processors, shards, ci_cores) if groups else ([], [0.0])
    return {"entries": len(chosen.run), "cost_s": round(sum(cost.values()), 1),
            "here_s": round(max(here[0], longest), 1), "longest_s": round(longest, 1),
            "ci_shards": shards, "ci_shard_s": round(max(ci), 1)}


def run_plan(build, path, index, jobs, results_out):
    """(Stage 191) One shard of a plan, on a kit of the tree the plan was made on: its binaries, its environment and
    its level checked against the plan's (a key is a promise about them), then its entries run and recorded."""
    global LEVEL
    build = os.path.abspath(build)
    plan = json.load(open(path))
    wrong = []
    if plan["kind"] != os.path.basename(build):
        wrong.append(f"the tree is {os.path.basename(build)}, the plan's {plan['kind']}")
    if plan["level"] != LEVEL:
        wrong.append(f"the level is {LEVEL}, the plan's {plan['level']}")
    mine, planned = dict(rc_env()), {k: v for k, v in plan["env"]}
    image = "CHEM_CI_IMAGE"
    if mine != planned and {k for k in set(mine) | set(planned) if mine.get(k) != planned.get(k)} == {image} \
            and image in planned:
        # (Stage 364) the runner's image alone differs (GitHub rolling a new one out: 2026-12-09, a train's shard on
        # 20261207 under a build on 20261129 refused, the train failed): the image is a key's word for what built the
        # binaries, read by no entry, so the shard runs as the plan's, its passes kept under the build's image
        print(f"gate_cache: this runner's image is {mine.get(image)}, the build's {planned[image]}: run as the "
              f"build's", flush=True)
        os.environ[image] = planned[image]
    if [list(e) for e in rc_env()] != [list(e) for e in plan["env"]]:
        wrong.append(f"the CHEM_/LAB_ environment is {rc_env()}, the plan's {plan['env']}")
    for rel, sha in plan["binaries"].items():
        f = os.path.join(build, rel)
        if not os.path.isfile(f) or sha_binary(f) != sha:
            wrong.append(f"{rel} is not the plan's")
    if index != "first" and not 0 <= index < len(plan["shards"]):
        wrong.append(f"no shard {index} of {len(plan['shards'])}")
    if wrong:
        print("!! gate_cache: the kit is not the plan's: " + "; ".join(wrong), flush=True)
        return 2
    if index == "first":  # (Stage 938)
        print(f"gate_cache: {len(plan.get('first', []))} quick checks first", flush=True)
        return execute(build, plan["first"], plan["keys"], plan["ident"], jobs, results_out, plan.get("cost")) if plan.get("first") else 0
    run = plan["shards"][index]
    print(f"gate_cache: shard {index + 1} of {len(plan['shards'])}: {len(run)} entries, about "
          f"{plan['loads'][index]:.0f} s on {plan['cores']} cores", flush=True)
    rc = execute(build, run, plan["keys"], plan["ident"], jobs, results_out, plan.get("cost"), most_s=SHARD_MOST_S,
                 order=plan.get("order"))
    if index == 0 and results_out and os.path.isfile(results_out) and any((plan.get("left") or {}).values()):
        with open(results_out) as f:  # (Stage 1458) one shard's results say what the plan left: ci.py keeps them by run
            got = json.load(f)
        with open(results_out, "w") as f:
            json.dump(dict(got, left=plan["left"]), f, indent=0, sort_keys=True)
    return rc


def union_history(files):
    """(Stage 346) Other gate states' recent seconds (their costs/<kind>.history.json beside each state's
    gate_cache.json) taken for every entry this one has none of: a stage's new entry, timed on its own branch's run,
    is planned by its own time, not its binary's median (2026-12-08: a new entry planned at 0.6 s held its shard half
    an hour). Ours are kept where we have them. Returns the entries taken."""
    theirs = {}
    for f in files:
        for path in glob.glob(os.path.join(os.path.dirname(os.path.abspath(f)), "costs", "*.history.json")):
            try:
                got = json.load(open(path))
            except (OSError, ValueError):
                continue
            kind = os.path.basename(path)[:-len(".history.json")]
            for ident, v in got.items():
                if isinstance(v, list) and v:
                    theirs.setdefault(kind, {}).setdefault(ident, v)
    taken = 0
    for kind, hist in theirs.items():
        try:
            ours = json.load(open(history_path(kind)))
        except (OSError, ValueError):
            ours = {}
        new = {i: v for i, v in hist.items() if not ours.get(i)}
        if new:
            os.makedirs(COSTS, exist_ok=True)
            tmp = f"{history_path(kind)}.{os.getpid()}.tmp"
            with open(tmp, "w") as out:
                json.dump({**ours, **new}, out, sort_keys=True)
            os.replace(tmp, history_path(kind))
            taken += len(new)
    if taken:
        print(f"gate_cache: union: {taken} entries' times taken from other states", flush=True)
    return taken


def union(files):
    """(Stage 285) Other gate states' passes added to this one's: a pass of a key elsewhere is a pass of what the key
    names. (Stage 846) An entry's keys by turns, each state's newest, then each one's next, at most UNION_KEEP: a state
    holds KEEP of an entry already, so one put before the others cut them all off, and only the last state joined was
    left (2026-12-22: Stage 840's train, three states joined, 474 entries of theirs run again). Returns the passes added."""
    others = []
    for f in files:
        try:
            others.append(json.load(open(f)))
        except (OSError, ValueError) as e:
            print(f"gate_cache: union: no state in {f} ({e})", flush=True)
    added = []

    def changes(cache):
        for entry in dict.fromkeys(e for other in others for e, v in other.items() if isinstance(v, (list, str))):
            ours = keys_of(cache, entry)
            states = [ours] + [keys_of(other, entry) for other in others if isinstance(other.get(entry), (list, str))]
            turns = dict.fromkeys(k for turn in itertools.zip_longest(*states) for k in turn if isinstance(k, str))
            kept = list(turns)[:UNION_KEEP]
            had = set(ours)
            new = [k for k in kept if k not in had]
            if new:
                cache[entry] = kept
                added.extend(new)
    update(changes)
    print(f"gate_cache: union of {len(others)} states: {len(added)} passes added", flush=True)
    union_history(files)  # (Stage 346) and their entries' times where we have none
    return len(added)


def write_results(path, build, run, keys, ident, ok, times, flaky=(), cut=None, failing=(), unended=()):
    """(Stage 191) A run's outcome for merge-state: each entry run, its key, whether it passed; the passed entries'
    seconds by case; the tree's measured costs of what ran. (Stage 346) FLAKY: failed, then passed when run once
    more: passed for the run's verdict (in "ok"), said apart ("flaky"), never cached as passed."""
    entries, _ = read_cost_file(tree_costs(build))
    out = {"version": 1, "kind": os.path.basename(build), "level": LEVEL, "ran": list(run), "ok": sorted(set(ok) | set(flaky)),
           "flaky": sorted(flaky),
           "keys": {n: keys[n] for n in run if n in keys}, "times": {ident.get(n, n): t for n, t in times.items()},
           "costs": {n: list(entries[n]) for n in run if n in entries},
           "timeouts": dict(cut or {})}  # (Stage 385) by case: the seconds each was cut at
    if failing:
        out["failing"] = list(failing)  # (Stage 1210) by case: those that failed
    if unended:
        out["unended"] = sorted(unended)  # (Stage 1659) asked for, and cut or never started when the shard ended itself
    os.makedirs(os.path.dirname(os.path.abspath(path)), exist_ok=True)
    with open(path, "w") as f:
        json.dump(out, f, indent=0, sort_keys=True)


def merge_state(files, plan_path=None, summary=None):
    """(Stage 191) Shards' results into this machine's state (the cache, the history, the shared costs), as if one run
    had run them all; with a plan, an entry of it no shard ran is a failure (a shard that died). Returns 1 if any
    entry failed or is missing, else 0; SUMMARY: the outcome in Markdown (a CI run's step summary)."""
    import fcntl
    global LEVEL
    results = []
    for f in files:
        try:
            results.append(json.load(open(f)))
        except (OSError, ValueError) as e:
            print(f"!! gate_cache: no results in {f} ({e})", flush=True)
    ran, failed, times, flaky = {}, [], {}, []
    for r in results:
        LEVEL = r["level"]
        kind, ok = r["kind"], set(r["ok"])
        flaky += r.get("flaky", [])  # (Stage 346) passed when run once more: the verdict's pass, never the cache's
        kept = ok - set(r.get("flaky", []))
        update(lambda cache: [record(cache, entry_of(kind, n), r["keys"][n], n in kept) for n in r["ran"] if n in r["keys"]])
        record_history(kind, r["times"])
        record_timeouts(kind, r.get("timeouts") or {}, r["times"])  # (Stage 385)
        record_failing(kind, r.get("failing") or [], r["times"])  # (Stage 1210)
        if r["costs"]:
            os.makedirs(COSTS, exist_ok=True)
            with open(CACHE + ".lock", "w") as lock:
                fcntl.flock(lock, fcntl.LOCK_EX)
                shared, tail = read_cost_file(shared_costs(kind))
                shared.update({n: (int(v[0]), float(v[1])) for n, v in r["costs"].items() if int(v[0]) > 0})
                write_cost_file(shared_costs(kind), shared, tail)
        for n in r["ran"]:
            ran[n] = n in ok
            if n not in ok:
                failed.append(n)
        times.update(r["times"])
    missing, left = [], {"limit": [], "cover": []}
    for path in ([plan_path] if isinstance(plan_path, str) else plan_path or []):
        plan = json.load(open(path))
        missing += [n for shard in plan["shards"] + [plan.get("first", [])] for n in shard if n not in ran]
        for k in left:
            left[k] += (plan.get("left") or {}).get(k, [])
    said = left_said(left, os.environ.get("GITHUB_RUN_ID"))
    slowest = sorted(times.items(), key=lambda kv: -kv[1])[:10]
    print(f"gate_cache: merged {len(results)} results: {len(ran)} entries ran, {len(failed)} failed"
          + (f", {len(missing)} of the plan's never ran" if missing else "") + f"; {sum(times.values()):.0f} s summed",
          flush=True)
    for n in failed:
        print(f"!! failed: {n}", flush=True)
    for n in flaky:
        print(f"!! flaky: {n} (failed, then passed when run once more)", flush=True)
    if missing:
        print("!! never ran: " + ", ".join(missing[:20]) + (", ..." if len(missing) > 20 else ""), flush=True)
    if summary:
        with open(summary, "a") as f:
            f.write(f"**{len(ran)} entries ran, {len(failed)} failed" + (f", {len(missing)} never ran" if missing else "")
                    + f"**; {sum(times.values()):.0f} s summed\n\n")
            for n in failed:
                f.write(f"- failed: `{n}`\n")
            for n in flaky:
                f.write(f"- flaky (failed, then passed): `{n}`\n")
            for n in missing[:50]:
                f.write(f"- never ran: `{n}`\n")
            if slowest:
                f.write("\nThe slowest: " + ", ".join(f"`{n}` {t:.0f} s" for n, t in slowest) + "\n")
            if said:
                f.write(f"\n**{said}**\n")
    if said:
        print(f"gate_cache: {said}", flush=True)  # (its last line)
    return 1 if failed or missing or not results else 0


def step(name, inputs, command, use_cache):
    key = hashlib.sha256(json.dumps([fingerprint(inputs), rc_env(), command]).encode()).hexdigest()
    if use_cache and passed(load(), "step:" + name, key):
        print(f"gate_cache: {name} unchanged since it passed", flush=True)
        return 0
    status = subprocess.run(command).returncode
    update(lambda cache: record(cache, "step:" + name, key, status == 0))
    return status


STEP_COSTS = os.path.join(os.path.dirname(CACHE), "step_costs.json")  # (Stage 75)


def git_or_empty(*args):
    try:
        return git(*args)
    except (subprocess.CalledProcessError, OSError):
        return ""


BUILT_FROM = ("native", "data", "bench")  # what the game and its sessions are made of: a document's commit is not


def built_from(commit):
    """The trees the game is built from at a commit, as one hash (a commit that changes only documents keeps it)."""
    trees = [git_or_empty("rev-parse", f"{commit}:{path}").strip() for path in BUILT_FROM]
    return hashlib.sha256(" ".join(trees).encode()).hexdigest() if all(trees) else ""


def clean_tree():
    """What HEAD builds from when it has no edits there, else None."""
    if git_or_empty("status", "--porcelain", "--", *BUILT_FROM).strip():
        return None
    return built_from("HEAD") or None


def main_base():
    """The tree where this branch left main: the merge base's, or on main itself, its first parent's."""
    head = git_or_empty("rev-parse", "HEAD").strip()
    for branch in ("main", "origin/main"):
        base = git_or_empty("merge-base", "HEAD", branch).strip()
        if base:
            if base == head:
                base = git_or_empty("rev-parse", "HEAD^1").strip()
            return base, built_from(base)
    return "", ""


def store(key, value):
    import fcntl
    os.makedirs(os.path.dirname(STEP_COSTS), exist_ok=True)
    with open(CACHE + ".lock", "w") as lock:
        fcntl.flock(lock, fcntl.LOCK_EX)
        try:
            with open(STEP_COSTS) as f:
                costs = json.load(f)
        except (OSError, ValueError):
            costs = {}
        costs[key] = value
        tmp = f"{STEP_COSTS}.{os.getpid()}.tmp"
        with open(tmp, "w") as f:
            json.dump(costs, f, indent=0, sort_keys=True)
        os.replace(tmp, STEP_COSTS)


def stepcost(binary, session, use_cache):
    key = hashlib.sha256(json.dumps([sha_binary(binary), fingerprint(DATA), os.path.normpath(session)]).encode()).hexdigest()
    def read():
        try:
            with open(STEP_COSTS) as f:
                return json.load(f)
        except (OSError, ValueError):
            return {}
    known = read().get(key) if use_cache else None
    if known is None:
        out = subprocess.run([binary, "bench", session], capture_output=True, text=True)
        if out.returncode != 0:
            print(out.stdout + out.stderr, flush=True)
            return out.returncode
        m = re.search(r"step cost: ([0-9.]+) (.+) a step", out.stdout)
        if not m:
            print("gate_cache: the bench printed no step cost", flush=True)
            return 1
        known = {"cost": float(m.group(1)), "unit": m.group(2), "session": os.path.normpath(session), "tree": clean_tree()}
        store(key, known)
    elif known.get("tree") is None and clean_tree():
        known["tree"] = clean_tree()  # measured on edits since committed: the same binary, now a tree's
        store(key, known)
    name = os.path.splitext(os.path.basename(session))[0]
    line = f"step cost: {known['cost']:.0f} {known['unit']} a step ({name})"
    base, tree = main_base()
    against = None
    for v in read().values():
        if tree and v.get("tree") == tree and v.get("session") == known["session"] and v.get("unit") == known["unit"]:
            against = v["cost"]
    if against:
        change = 100.0 * (known["cost"] / against - 1.0)
        line += f", {change:+.1f} % against main's at {base[:7]}"
        print(line, flush=True)
        warn = float(os.environ.get("GATE_STEPCOST_WARN", "10"))
        if change > warn:
            print(f"!! the step costs {change:+.1f} % more than main's at {base[:7]} ({name}): more than {warn:g} %", flush=True)
    else:
        print(line + (f"; none known for main's at {base[:7]} (a gate there gives one)" if base else ""), flush=True)
    return 0


def main(argv):
    use_cache = os.environ.get("GATE_CACHE", "1") != "0"
    if not argv:
        print(__doc__)
        return 2
    if argv[0] == "clear":
        if os.path.exists(CACHE):
            os.remove(CACHE)
        return 0
    if argv[0] == "ctest" and len(argv) >= 2:
        # (Stage 210) the slots its run holds (tools/slots.py, a gate's), else every core
        jobs, regex, args = int(os.environ.get("SLOTS_HELD") or 0) or os.cpu_count() or 4, None, argv[2:]
        limits, budget, cover, local = [], 0.0, False, 0.0
        plan_out, shards, cores, plan_in, index, results_out = None, 0, 3, None, None, None
        estimate_out, ci_cores, quick = None, 4, False
        while args:
            if args[0] == "--estimate-out":  # (Stage 307)
                estimate_out, args = args[1], args[2:]
                continue
            if args[0] == "--ci-cores":
                ci_cores, args = int(args[1]), args[2:]
                continue
            if args[0] == "--plan-out":
                plan_out, args = args[1], args[2:]
            elif args[0] == "--shards":
                shards, args = int(args[1]), args[2:]
            elif args[0] == "--cores":
                cores, args = int(args[1]), args[2:]
            elif args[0] == "--plan":
                plan_in, args = args[1], args[2:]
            elif args[0] == "--index":
                index, args = args[1] if args[1] == "first" else int(args[1]), args[2:]
            elif args[0] == "--quick-first":
                quick, args = True, args[1:]
            elif args[0] == "--results-out":
                results_out, args = args[1], args[2:]
            elif args[0] == "--jobs":
                jobs, args = int(args[1]), args[2:]
            elif args[0] == "--regex":
                # (Stage 210) @FILE: the regex a file holds (a remote run's share: too long for a command line)
                regex, args = (open(args[1][1:]).read().strip() if args[1].startswith("@") else args[1]), args[2:]
            elif args[0] == "--no-cache":
                use_cache, args = False, args[1:]
            elif args[0] == "--cover":
                cover, args = True, args[1:]
            elif args[0] == "--limit":
                f, _, most = args[1].rpartition(":")
                limits.append((f, float(most)))
                args = args[2:]
            elif args[0] == "--budget":
                budget, args = float(args[1]), args[2:]
            elif args[0] == "--local":
                local, args = float(args[1]), args[2:]
            else:
                print(f"unknown option {args[0]}")
                return 2
        if plan_in is not None:
            if index is None:
                print("--plan needs --index")
                return 2
            return run_plan(argv[1], plan_in, index, jobs, results_out)
        if estimate_out is not None:
            got = estimate(select(argv[1], jobs, regex, use_cache, limits, budget, cover), cores, shards or 8, ci_cores)
            with open(estimate_out, "w") as f:
                json.dump(got, f)
            print("gate_cache: estimate " + json.dumps(got), flush=True)
            return 0
        if plan_out is not None:
            return write_plan(plan_out, select(argv[1], jobs, regex, use_cache, limits, budget, cover), max(shards, 1), cores, quick)
        return ctest(argv[1], jobs, regex, use_cache, limits, budget, cover, results_out, local)
    if argv[0] == "merge-state" and len(argv) >= 2:
        args, plan_path, summary, files = argv[1:], [], None, []
        while args:
            if args[0] == "--plan":  # (Stage 224) one an OS's share
                plan_path, args = plan_path + [args[1]], args[2:]
            elif args[0] == "--summary":
                summary, args = args[1], args[2:]
            else:
                files, args = files + [args[0]], args[1:]
        return merge_state(files, plan_path, summary)
    if argv[0] == "union" and len(argv) >= 2:
        union(argv[1:])
        return 0
    if argv[0] == "stepcost" and len(argv) == 3:
        return stepcost(argv[1], argv[2], use_cache)
    if argv[0] == "step" and "--" in argv and len(argv) >= 4 and argv[2] == "--inputs":
        sep = argv.index("--")
        return step(argv[1], argv[3:sep], argv[sep + 1:], use_cache)
    print(__doc__)
    return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
