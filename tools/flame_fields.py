#!/usr/bin/env python3
"""(Stage 481, docs/TDD_481_FLAME_SOLVE_KEYS.md) The flame fields' rungs this machine's cache lacks, solved on GitHub's
runners and put into the cache, so the build takes them and solves nothing here (`make flame-fields`).

chem_flamegen keeps each rung by what it is made of (the solver's source text, the values of data/flame.json it read,
its burner, parameter and floor), never by the machine: a rung a runner solved is the one this Mac would (the same
bits, Stage 257). So: the missing columns (a burner's parameter: its free rung and the floors over it, which need its
height) are listed by chem_flamegen --missing, each solved in a shard of tools/remote.py cmd (--column), and what comes
back is copied into the cache.

(Stage 505, docs/TDD_505_FLAMES_SHARED.md) And shared: GitHub's builds cannot see this Mac's cache, and theirs are a
branch's own and main's, so each solved a change's rungs again (25 builds, 521 minutes of it, 2026-12-14 19:00 to
12-15 12:00). The store is a ref of the repository, STORE_REF: one commit with no parent, a file a rung, the newest
STORE_KEEP, replaced whole. A branch's rungs are put there before its gate, a remote run or its land asks a runner to
build them (share_here: nothing asked of anything where these inputs were shared already); every build on GitHub takes
what it lacks from it (setup-linux, setup-mac). A rung's key is what it is made of, so a wrong one cannot be taken for
another's, and the weekly uncached run solves each again and holds the kept one to it (CHEM_GEN_CACHE=check).

  flame_fields.py [--build DIR] [--dry-run] [--no-wait]   the missing columns solved on the runners, kept here, shared
  flame_fields.py fetch RUN [--build DIR]                 a run's rungs (wait for it, then keep and share them)
  flame_fields.py share [--build DIR]                     this tree's rungs into the store (make flame-share builds first)
  flame_fields.py pull DIR                                the store's rungs DIR lacks, put there; never fails a build
  flame_fields.py --self-test

(Stage 716) And a drop's plumes' runs (--kind plume: chem_plumegen, data/drop_plume.json, the cache's plume-rungs, the
store's refs/store/plume-rungs), the same way: each solved once on a runner (a run a shard), kept, shared and pulled.

(Stage 1002, docs/TDD_1002_THE_STORE_IS_CHECKED.md) What this Mac shared is held to the store, not remembered: the rungs'
names are noted with the inputs' key, and before a runner builds they are looked for in the store; dropped since, they are
shared again. And the flames' store is refs/store/flame-rungs-2: a branch with the tool from before Stage 761 kept 300 rungs
or its own tree's alone, which emptied the store of main's; its shares go to the old ref, which nothing here reads.
"""
import glob
import hashlib
import io
import os
import re
import shutil
import subprocess
import sys
import tarfile
import tempfile
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
REMOTE = os.path.join(ROOT, "tools", "remote.py")
STORE_ORDER = "order"                 # the store's rungs, the longest since shared first
RUNG = re.compile(r"[0-9a-f]{64}\.rung")


class Kind:
    """(Stage 716) what is solved ahead and kept: the flames' rungs, or a drop's plumes' runs."""

    def __init__(self, name, gen, data, store_keep, sources, inputs, shard, make, minutes, store=""):
        self.name, self.gen, self.data, self.store_keep = name, gen, data, store_keep
        self.sub, self.ref = f"{name}-rungs", f"refs/store/{name}-rungs{store}"  # (Stage 505) not a branch: no workflow runs on it
        # the inputs the store was given (Stage 1002: beside it, in .d, each one's rungs' names)
        self.shared = os.path.expanduser(f"~/Library/Caches/chem-game-v2/{name}_shared{store}")
        self.sources, self.inputs, self.shard, self.make, self.minutes = sources, inputs, shard, make, minutes


# the solver's sources (Stage 635: no longer the flames' rungs' key, which is its declared revision; still what they are
# made of)
SOLVER_SOURCES = ["native/game/src/flame_solve.cpp", "native/game/include/lab/flame_solve.hpp", "native/core/include/chem/math.hpp",
                  "native/core/src/math.cpp"]
KINDS = {
    # (Stage 761) 1500, not 300: one version of the solver is 184 rungs now, so 300 held less than two (FLAME_STORE_KEEP)
    # (Stage 1293) its data the build's data/flame.json worked out (chem_datagen: its fuels' and air's numbers from the tables)
    "flame": Kind("flame", "chem_flamegen", "{build}/generated/flame.json", int(os.environ.get("FLAME_STORE_KEEP", "1500")), SOLVER_SOURCES,  # (rungs: some six of the solver's
                  [*SOLVER_SOURCES, "native/datagen/flamegen.cpp", "native/game/src/flame_solve_data.cpp", "data/flame.json",  # versions, 90 kB each)
                   "native/datagen/datagen.cpp", "data/species.json", "data/elements.json", "data/walls.json"],
                  "--column", "flame", 40, store="-2"),  # (Stage 1002: the first store is the tools' from before Stage 761)
    "plume": Kind("plume", "chem_plumegen", "data/drop_plume.json", 120,  # (runs: some three of the solver's versions, 36 each since Stage 1146)
                  ["native/game/src/drop_plume_solve.cpp", "native/game/src/drop_plume_pack.cpp", "native/game/include/lab/drop_plume.hpp",
                   "native/core/src/math.cpp", "native/core/include/chem/math.hpp"],
                  ["native/game/src/drop_plume_solve.cpp", "native/game/src/drop_plume_pack.cpp", "native/game/include/lab/drop_plume.hpp",
                   "native/core/src/math.cpp", "native/core/include/chem/math.hpp", "native/datagen/plumegen.cpp", "data/drop_plume.json"],
                  "--run", "plume", 60),
}
FLAME = KINDS["flame"]
STORE_REF, STORE_KEEP, SHARED = FLAME.ref, FLAME.store_keep, FLAME.shared  # (the flames', as before)


def cache_dir(build, k=FLAME):
    """The rungs' directory: the build's CHEM_GEN_CACHE_DIR (CMakeCache.txt), its flame-rungs (or plume-rungs)."""
    path = os.path.join(build, "CMakeCache.txt")
    if not os.path.exists(path):
        raise SystemExit(f"flame_fields: no {path}: configure it first (make core-config)")
    for line in open(path):
        m = re.match(r"CHEM_GEN_CACHE_DIR:PATH=(.*)", line.strip())
        if m:
            return os.path.join(m.group(1), k.sub)
    raise SystemExit(f"flame_fields: {path} has no CHEM_GEN_CACHE_DIR")


def generator(build, k=FLAME):
    gen = os.path.join(build, k.gen)
    if not os.path.exists(gen):
        raise SystemExit(f"flame_fields: no {gen}: build it first (make {k.make}-fields builds it)")
    return gen


def data_of(build, k=FLAME):
    """The data a kind's generator reads: the repository's file, or (Stage 1293, "{build}/...") the build's."""
    return k.data.replace("{build}", build) if k.data.startswith("{build}") else os.path.join(ROOT, k.data)


def missing(build, what="--missing", k=FLAME):
    out = subprocess.run([generator(build, k), what, "--data", data_of(build, k),
                          "--cache", cache_dir(build, k), "--root", ROOT], capture_output=True, text=True)
    if out.returncode != 0:
        raise SystemExit(f"flame_fields: {k.gen} {what} failed:\n{out.stderr}")
    return [c for c in out.stdout.split() if c]


# ---- (Stage 505) the store

def inputs_key(root=ROOT, k=FLAME):
    """What this tree's rungs are made of, by its files' bytes: the solver's sources, the generator, and
    data/flame.json (a change to any shares its rungs again: never one too few)."""
    h = hashlib.sha256()
    for f in k.inputs:
        data = open(os.path.join(root, f), "rb").read()
        h.update(f"{f} {len(data)}\n".encode() + data)
    return h.hexdigest()


def shared_already(key, path=None, k=FLAME):
    path = path or k.shared
    return os.path.exists(path) and key in open(path).read().split()


def note_shared(key, path=None, k=FLAME, names=()):
    """KEY's inputs shared, and the rungs' NAMES they are (dropped, below)."""
    path = path or k.shared
    os.makedirs(path + ".d", exist_ok=True)
    with open(os.path.join(path + ".d", key), "w") as f:
        f.write("\n".join(names) + "\n")
    if not shared_already(key, path):
        with open(path, "a") as f:
            f.write(key + "\n")


def forget_shared(key, path=None, k=FLAME):
    path = path or k.shared
    keys = [x for x in open(path).read().split() if x != key]
    with open(path + ".part", "w") as f:
        f.write("".join(x + "\n" for x in keys))
    os.replace(path + ".part", path)


def dropped(key, path=None, url=None, k=FLAME):
    """(Stage 1002) How many of the rungs noted for KEY the store holds no longer; a note with no names counts as one."""
    try:
        names = open(os.path.join((path or k.shared) + ".d", key)).read().split()
    except OSError:
        names = []
    if not names:
        return 1
    with tempfile.TemporaryDirectory() as t:
        there = set(Store(url or origin(), os.path.join(t, "store"), k).fetch())
    return sum(n not in there for n in names)


def origin():
    return subprocess.run(["git", "-C", ROOT, "config", "--get", "remote.origin.url"], capture_output=True, text=True).stdout.strip()


class Store:
    """The store's newest commit in a repository of its own (a temporary one: the runner's checkout is shallow or
    without its blobs, and this Mac's .git is every worktree's)."""

    def __init__(self, url, where, k=FLAME):
        self.url, self.dir, self.ref, self.name = url, where, k.ref, k.name
        self.git("init", "-q", "--bare", where, plain=True)
        self.tip = None

    def git(self, *a, env=None, plain=False, check=True):
        r = subprocess.run(["git", *([] if plain else ["-C", self.dir]), *a], capture_output=True,
                           env={**os.environ, "GIT_TERMINAL_PROMPT": "0", **(env or {})}, timeout=300)
        if check and r.returncode != 0:
            raise RuntimeError(f"git {a[0]}: {(r.stderr.decode(errors='replace').strip().splitlines() or ['failed'])[0][:200]}")
        return r

    def fetch(self):
        """The store's rungs' names, the longest since shared first ([]: no store yet)."""
        self.tip = None
        at = self.git("ls-remote", self.url, self.ref).stdout.decode().split()
        if not at:
            return []
        self.git("fetch", "-q", self.url, self.ref)
        self.tip = self.git("rev-parse", "FETCH_HEAD").stdout.decode().strip()
        there = self.git("ls-tree", "--name-only", self.tip).stdout.decode().split()
        order = [n for n in self.git("show", f"{self.tip}:{STORE_ORDER}", check=False).stdout.decode().split() if n in there]
        return [n for n in there if RUNG.fullmatch(n) and n not in order] + [n for n in order if RUNG.fullmatch(n)]

    def take(self, names, where):
        """NAMES' bytes into the directory WHERE."""
        with tarfile.open(fileobj=io.BytesIO(self.git("archive", "--format=tar", self.tip).stdout)) as tar:
            for n in names:
                with open(os.path.join(where, n), "wb") as f:
                    f.write(tar.extractfile(n).read())

    def put(self, names, files):
        """The store made NAMES (in their order), FILES {name: path} the ones it lacks; False where another's came first."""
        lines = []
        for n in names:
            blob = (self.git("hash-object", "-w", "--", os.path.abspath(files[n])) if n in files
                    else self.git("rev-parse", f"{self.tip}:{n}")).stdout.decode().strip()
            lines.append(f"100644 blob {blob}\t{n}")
        order = os.path.join(self.dir, "order.txt")
        with open(order, "w") as f:
            f.write("\n".join(names) + "\n")
        lines.append(f"100644 blob {self.git('hash-object', '-w', '--', os.path.abspath(order)).stdout.decode().strip()}\t{STORE_ORDER}")
        made = subprocess.run(["git", "-C", self.dir, "mktree"], input="\n".join(lines) + "\n", capture_output=True, text=True)
        if made.returncode != 0:
            raise RuntimeError(f"git mktree: {made.stderr.strip()[:200]}")
        who = {f"GIT_{w}_{k}": v for w in ("AUTHOR", "COMMITTER") for k, v in (("NAME", f"{self.name}-rungs"), ("EMAIL", f"{self.name}-rungs@localhost"))}
        commit = self.git("commit-tree", made.stdout.strip(), "-m", f"{len(names)} {self.name} rungs (tools/flame_fields.py, Stage 505)",
                          env=who).stdout.decode().strip()
        return self.git("push", "-q", f"--force-with-lease={self.ref}:{self.tip or ''}", self.url, f"{commit}:{self.ref}",
                        check=False).returncode == 0


def pull(cache, url=None, k=FLAME):
    """The store's rungs CACHE lacks, put there: (how many put, how many the store holds)."""
    with tempfile.TemporaryDirectory() as t:
        store = Store(url or origin(), os.path.join(t, "store"), k)
        names = store.fetch()
        new = [n for n in names if not os.path.exists(os.path.join(cache, n))]
        os.makedirs(os.path.join(t, "rungs"))
        if new:
            store.take(new, os.path.join(t, "rungs"))
        return keep([os.path.join(t, "rungs", n) for n in new], cache), len(names)


def pull_said(cache, k=FLAME):
    """pull for a build: what it cannot take, it solves (its own cache, else the solver), so it never fails."""
    t0 = time.time()
    for again in (True, False):
        try:
            n, of = pull(cache, k=k)
            print(f"flame_fields: {n} rungs taken from the store's {of} ({k.ref}), {time.time() - t0:.1f} s")
            break
        except (RuntimeError, OSError, subprocess.TimeoutExpired) as e:
            print(f"flame_fields: the store not read ({e}){'; once more' if again else ': the build solves what it lacks'}")
    return 0


def share(files, url=None, most=None, tries=4, k=FLAME):
    """FILES (rungs' paths) into the store, the newest in it: how many it lacked. Another's put between the reading and
    the push: read again."""
    most = most or k.store_keep
    files = {os.path.basename(f): f for f in files if RUNG.fullmatch(os.path.basename(f))}
    for _ in range(tries):
        with tempfile.TemporaryDirectory() as t:
            store = Store(url or origin(), os.path.join(t, "store"), k)
            names = store.fetch()
            new = [n for n in files if n not in names]
            if not new:
                return 0
            if store.put(([n for n in names if n not in files] + sorted(files))[-max(most, len(files)):],
                         {n: files[n] for n in new}):
                return len(new)
    raise RuntimeError(f"the store changed under {tries} tries, or its push is refused")


def share_tree(build, k=FLAME):
    """This tree's rungs, those its cache holds (its generator built), into the store: the columns nobody has solved."""
    cache = cache_dir(build, k)
    held = missing(build, "--held", k)
    n = share([os.path.join(cache, f) for f in held], k=k)
    left = missing(build, k=k)
    print(f"flame_fields: {n} of this tree's {len(held)} {k.name} rungs were new to the store ({k.ref})"
          + (f"; {len(left)} columns solved by nobody yet" if left else ""))
    if not left:
        note_shared(inputs_key(k=k), k=k, names=[os.path.basename(f) for f in held])
    return left


def share_here(solve_too=False, say=print, root=ROOT, run=None, key=None, path=None, k=FLAME, url=None):
    """Before a runner builds this tree (its gate, a remote run, its land): its rungs in the store. Nothing is done where
    these inputs' were shared already and the store holds them still (Stage 1002). SOLVE_TOO: the columns nobody solved are, on the runners, once (a build that
    lacks them all takes some 40 minutes to solve them, each of its two trees its own). Never stops its caller."""
    try:
        key = key or inputs_key(root, k)
        if os.environ.get("FLAME_SHARE", "1") == "0":
            return True
        if shared_already(key, path, k):
            try:
                lost = dropped(key, path, url, k)
            except (OSError, RuntimeError, subprocess.SubprocessError) as e:
                say(f"the {k.name}s' store not read ({e}): taken as it was noted")
                return True
            if not lost:
                return True
            say(f"{lost} of the {k.name}s' rungs shared from here are no longer in the store: shared again (Stage 1002)")
            forget_shared(key, path, k)
        say(f"the {k.name}s' solver or its data changed: their rungs shared with GitHub's builds first (Stage 505)")
        r = (run or (lambda target: subprocess.run(["make", "-s", target], cwd=root)))(f"{k.make}-fields" if solve_too else f"{k.make}-share")
        if shared_already(key, path, k):
            return True
        say(f"the {k.name}s' rungs are not all in the store"
            + (f" ({f'make {k.make}-fields' if solve_too else f'make {k.make}-share'}: exit {r.returncode})" if r.returncode else "")
            + f": each build on GitHub that lacks them solves them itself, some {k.minutes} minutes (make {k.make}-fields solves them once)")
    except (OSError, SystemExit, subprocess.SubprocessError) as e:
        say(f"the {k.name}s' rungs not shared ({e}): a build on GitHub solves what it lacks")
    return False


def shard_command(k=FLAME):
    """What a runner runs for each column ({item}): its rungs solved into $OUT, which comes back."""
    data = k.data.replace("{build}", '$(dirname "$g")')  # (Stage 1293: the build's, beside its generator)
    return (f'g=$(ls native/build*/{k.gen} | head -1); '
            f'"$g" {k.shard} "{{item}}" --data "{data}" --cache "$OUT" --root .')


def keep(files, cache):
    """Each rung file into the cache (written beside, then renamed), those it holds already left; how many kept."""
    os.makedirs(cache, exist_ok=True)
    n = 0
    for f in sorted(files):
        name = os.path.basename(f)
        if not RUNG.fullmatch(name):
            continue
        to = os.path.join(cache, name)
        if os.path.exists(to):
            continue
        part = f"{to}.{os.getpid()}.part"
        shutil.copyfile(f, part)
        os.replace(part, to)
        n += 1
    return n


def run_ref(text):
    m = re.search(r"(?:pushed |remote: )(run/[^\s:;]+)", text)  # (Stage 716: or given to the Mac's keeper)
    return m.group(1) if m else None


def fetch(run, build, k=FLAME):
    out = subprocess.run([sys.executable, "-I", REMOTE, "wait", run], text=True)
    if out.returncode != 0:
        raise SystemExit(f"flame_fields: the run {run} failed: nothing kept")
    d = os.path.expanduser(os.path.join("~/Library/Caches/chem-game-v2/wip/remote", run.replace("/", "_")))
    files = glob.glob(os.path.join(d, "**", "*.rung"), recursive=True)
    n = keep(files, cache_dir(build, k))
    left = missing(build, k=k)
    print(f"flame_fields: {n} rungs kept from {run} ({len(files)} came back); "
          f"{'none missing' if not left else str(len(left)) + ' columns still missing: ' + ' '.join(left)}")
    share_tree(build, k)  # (Stage 505)
    return 0 if not left else 1


def solve(build, dry_run, no_wait, k=FLAME):
    cols = missing(build, k=k)
    if cols and not dry_run:  # (Stage 505) another worktree's or session's, solved already
        pull_said(cache_dir(build, k), k)
        cols = missing(build, k=k)
    if not cols:
        print(f"flame_fields: the cache holds every {k.name} rung: nothing to solve")
        if not dry_run:
            share_tree(build, k)
        return 0
    print(f"flame_fields: {len(cols)} columns missing: {' '.join(cols)}")
    cmd = [sys.executable, "-I", REMOTE, "cmd", "--build", k.gen, "--items", " ".join(cols),
           "--shards", str(len(cols)), "--no-wait", "--", shard_command(k)]
    if dry_run:
        print("flame_fields: would run: " + " ".join(cmd))
        return 0
    out = subprocess.run(cmd, capture_output=True, text=True)
    sys.stderr.write(out.stdout + out.stderr)
    run = run_ref(out.stdout + out.stderr)
    if out.returncode != 0 or not run:
        raise SystemExit("flame_fields: the remote run did not start")
    if no_wait:
        print(f"flame_fields: started {run}; `python3 -I tools/flame_fields.py{'' if k is FLAME else ' --kind ' + k.name} fetch {run}` keeps its rungs")
        return 0
    return fetch(run, build, k)


def self_test_store():
    """(Stage 505) The store on a repository of its own: shared, taken, the oldest dropped, two sharing at once."""
    with tempfile.TemporaryDirectory() as t:
        url = os.path.join(t, "origin.git")
        subprocess.run(["git", "init", "-q", "--bare", url], check=True)
        name = lambda c: c * 64 + ".rung"

        def files(letters, d="mac"):
            os.makedirs(os.path.join(t, d), exist_ok=True)
            for c in letters:
                with open(os.path.join(t, d, name(c)), "wb") as f:
                    f.write(b"\0\xff" + c.encode() * 40)
            return [os.path.join(t, d, name(c)) for c in letters]

        def stored():
            with tempfile.TemporaryDirectory() as s:
                return "".join(n[0] for n in Store(url, os.path.join(s, "s")).fetch())
        runner = os.path.join(t, "runner")
        assert pull(runner, url) == (0, 0)                     # no store yet: nothing, and no failure
        assert share(files("ab"), url) == 2 and stored() == "ab"
        assert share(files("ab"), url) == 0                    # held already: nothing pushed
        assert pull(runner, url) == (2, 2) and pull(runner, url) == (0, 2)
        assert open(os.path.join(runner, name("a")), "rb").read() == b"\0\xff" + b"a" * 40  # (its bytes)
        assert share(files("bc") + [os.path.join(t, "notes.txt")], url) == 1 and stored() == "abc"
        assert share(files("ad"), url, most=3) == 1 and stored() == "cad"  # the longest since shared goes (b)
        assert share(files("ef09"), url, most=3) == 4 and stored() == "09ef"  # a tree's own all stay
        n = subprocess.run(["git", "-C", url, "rev-list", "--count", STORE_REF], capture_output=True, text=True).stdout.strip()
        assert n == "1", n                                     # one commit, no history kept
        # another's between the reading and the push: refused, read again, both kept
        put, met = Store.put, []

        def raced(self, names, fs):
            if not met:
                met.append(1)
                share(files("1", "other"), url)
            return put(self, names, fs)
        Store.put = raced
        try:
            assert share(files("2"), url) == 1 and stored() == "09ef12", stored()
        finally:
            Store.put = put
        assert pull_said_fails_nothing(t)
        # before a runner builds: nothing where these inputs were shared; a failure said, its caller not stopped
        path, ran, said = os.path.join(t, "x", "shared"), [], []
        done = lambda rc, key=None: (lambda target: (ran.append(target), note_shared(key, path, names=[name("e"), name("f")]) if key else None,
                                                     subprocess.CompletedProcess([], rc))[-1])
        assert share_here(say=said.append, run=done(0, "k1"), key="k1", path=path, url=url) and ran == ["flame-share"]
        assert share_here(say=said.append, run=done(0), key="k1", path=path, url=url) and ran == ["flame-share"] and len(said) == 1
        # (Stage 1002) another tree's share drops them: seen, and shared again; a failure to share is not taken for shared
        assert share(files("1234", "other"), url, most=4) and "e" not in stored()
        assert dropped("k1", path, url) == 2
        assert not share_here(say=said.append, run=done(2), key="k1", path=path, url=url) and "2 of the flames'" in said[1]
        assert not shared_already("k1", path) and ran == ["flame-share"] * 2
        again = lambda target: (share(files("ef"), url), done(0, "k1")(target))[-1]
        assert share_here(say=said.append, run=again, key="k1", path=path, url=url) and dropped("k1", path, url) == 0
        assert share_here(say=said.append, run=done(2), key="k1", path=path, url=url) and len(ran) == 3
        assert dropped("noted before", path, url) == 1         # (a note with no names: shared once more)
        assert share_here(say=said.append, run=done(2), key="k1", path=path, url=os.path.join(t, "no-such.git")) and len(ran) == 3
        assert "not read" in said[-1]                          # (offline: its caller goes on)
        assert STORE_REF == "refs/store/flame-rungs-2" and SHARED.endswith("flame_shared-2")  # (an old tool's ref is not read)
        assert not share_here(True, say=said.append, run=done(2), key="k2", path=path) and ran[-1] == "flame-fields"
        assert "exit 2" in said[-1] and "40 minutes" in said[-1]
    a = inputs_key()
    assert re.fullmatch(r"[0-9a-f]{64}", a) and a == inputs_key()


def pull_said_fails_nothing(t):
    global origin
    was, origin = origin, lambda: os.path.join(t, "no-such.git")
    try:
        return pull_said(os.path.join(t, "nowhere")) == 0
    finally:
        origin = was


def self_test():
    with tempfile.TemporaryDirectory() as t:
        src = os.path.join(t, "src", "a")
        os.makedirs(src)
        k1, k2 = "a" * 64 + ".rung", "b" * 64 + ".rung"
        for n in (k1, k2, "notes.txt", k1 + ".7.part"):
            open(os.path.join(src, n), "w").write(n)
        cache = os.path.join(t, "cache")
        assert keep(glob.glob(os.path.join(t, "src", "**", "*"), recursive=True), cache) == 2
        assert sorted(os.listdir(cache)) == [k1, k2], os.listdir(cache)
        assert keep([os.path.join(src, k1)], cache) == 0  # (one held already is left)
        os.makedirs(os.path.join(t, "b"))
        open(os.path.join(t, "b", "CMakeCache.txt"), "w").write(
            "X:BOOL=ON\nCHEM_GEN_CACHE_DIR:PATH=/somewhere/chem-gen\n")
        assert cache_dir(os.path.join(t, "b")) == "/somewhere/chem-gen/flame-rungs"
    self_test_store()
    assert run_ref("remote: pushed run/stage-481/728c0bfa8; `tools/remote.py wait ...`") == "run/stage-481/728c0bfa8"
    assert run_ref("nothing") is None
    assert run_ref("remote: run/stage-716/e2a5162a2: 18 jobs, given to this Mac's keeper: pushed at once ...") == "run/stage-716/e2a5162a2"
    assert "{item}" in shard_command() and "$OUT" in shard_command()
    plume = KINDS["plume"]  # (Stage 716) the plumes' the same, by their own names
    assert shard_command(plume).startswith("g=$(ls native/build*/chem_plumegen") and '--run "{item}"' in shard_command(plume)
    assert plume.ref == "refs/store/plume-rungs" and plume.ref != STORE_REF and plume.shared != SHARED
    with tempfile.TemporaryDirectory() as t:
        os.makedirs(os.path.join(t, "b"))
        open(os.path.join(t, "b", "CMakeCache.txt"), "w").write("CHEM_GEN_CACHE_DIR:PATH=/somewhere/chem-gen\n")
        assert cache_dir(os.path.join(t, "b"), plume) == "/somewhere/chem-gen/plume-rungs"
    assert re.fullmatch(r"[0-9a-f]{64}", inputs_key(k=plume)) and inputs_key(k=plume) != inputs_key()
    print("ok: flame_fields")


def main(argv):
    if argv[:1] == ["--self-test"]:
        self_test()
        return 0
    k = FLAME
    if "--kind" in argv:  # (Stage 716)
        i = argv.index("--kind")
        if i + 1 >= len(argv) or argv[i + 1] not in KINDS:
            print(__doc__, file=sys.stderr)
            return 2
        k = KINDS[argv[i + 1]]
        del argv[i:i + 2]
    build = os.path.join(ROOT, "native", "build-core")
    if "--build" in argv:
        i = argv.index("--build")
        build = os.path.abspath(argv[i + 1])
        del argv[i:i + 2]
    if argv[:1] == ["fetch"] and len(argv) == 2:
        return fetch(argv[1], build, k)
    if argv == ["share"]:
        share_tree(build, k)
        return 0
    if argv[:1] == ["pull"] and len(argv) == 2:
        return pull_said(os.path.expanduser(argv[1]), k)
    flags = set(argv)
    if flags - {"--dry-run", "--no-wait"}:
        print(__doc__, file=sys.stderr)
        return 2
    return solve(build, "--dry-run" in flags, "--no-wait" in flags, k)


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
