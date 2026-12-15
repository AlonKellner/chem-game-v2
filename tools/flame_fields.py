#!/usr/bin/env python3
"""(Stage 481, docs/TDD_481_FLAME_SOLVE_KEYS.md) The flame fields' rungs this machine's cache lacks, solved on GitHub's
runners and put into the cache, so the build takes them and solves nothing here (`make flame-fields`).

chem_flamegen keeps each rung by what it is made of (the solver's source text, the values of data/flame.json it read,
its burner, parameter and floor), never by the machine: a rung a runner solved is the one this Mac would (the same
bits, Stage 257). So: the missing columns (a burner's parameter: its free rung and the floors over it, which need its
height) are listed by chem_flamegen --missing, each solved in a shard of tools/remote.py cmd (--column), and what comes
back is copied into the cache.

  flame_fields.py [--build DIR] [--dry-run] [--no-wait]   the missing columns solved on the runners, then kept here
  flame_fields.py fetch RUN [--build DIR]                 a run's rungs (wait for it, then keep them)
  flame_fields.py --self-test
"""
import glob
import os
import re
import shutil
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
REMOTE = os.path.join(ROOT, "tools", "remote.py")


def cache_dir(build):
    """The rungs' directory: the build's CHEM_GEN_CACHE_DIR (CMakeCache.txt), its flame-rungs."""
    path = os.path.join(build, "CMakeCache.txt")
    if not os.path.exists(path):
        raise SystemExit(f"flame_fields: no {path}: configure it first (make core-config)")
    for line in open(path):
        m = re.match(r"CHEM_GEN_CACHE_DIR:PATH=(.*)", line.strip())
        if m:
            return os.path.join(m.group(1), "flame-rungs")
    raise SystemExit(f"flame_fields: {path} has no CHEM_GEN_CACHE_DIR")


def generator(build):
    gen = os.path.join(build, "chem_flamegen")
    if not os.path.exists(gen):
        raise SystemExit(f"flame_fields: no {gen}: build it first (make flame-fields builds it)")
    return gen


def missing(build):
    out = subprocess.run([generator(build), "--missing", "--data", os.path.join(ROOT, "data", "flame.json"),
                          "--cache", cache_dir(build), "--root", ROOT], capture_output=True, text=True)
    if out.returncode != 0:
        raise SystemExit(f"flame_fields: chem_flamegen --missing failed:\n{out.stderr}")
    return [c for c in out.stdout.split() if c]


def shard_command():
    """What a runner runs for each column ({item}): its rungs solved into $OUT, which comes back."""
    return ('g=$(ls native/build*/chem_flamegen | head -1); '
            '"$g" --column "{item}" --data data/flame.json --cache "$OUT" --root .')


def keep(files, cache):
    """Each rung file into the cache (written beside, then renamed), those it holds already left; how many kept."""
    os.makedirs(cache, exist_ok=True)
    n = 0
    for f in sorted(files):
        name = os.path.basename(f)
        if not re.fullmatch(r"[0-9a-f]{64}\.rung", name):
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
    m = re.search(r"pushed (run/\S+?);?\s", text)
    return m.group(1) if m else None


def fetch(run, build):
    out = subprocess.run([sys.executable, "-I", REMOTE, "wait", run], text=True)
    if out.returncode != 0:
        raise SystemExit(f"flame_fields: the run {run} failed: nothing kept")
    d = os.path.expanduser(os.path.join("~/Library/Caches/chem-game-v2/wip/remote", run.replace("/", "_")))
    files = glob.glob(os.path.join(d, "**", "*.rung"), recursive=True)
    n = keep(files, cache_dir(build))
    left = missing(build)
    print(f"flame_fields: {n} rungs kept from {run} ({len(files)} came back); "
          f"{'none missing' if not left else str(len(left)) + ' columns still missing: ' + ' '.join(left)}")
    return 0 if not left else 1


def solve(build, dry_run, no_wait):
    cols = missing(build)
    if not cols:
        print("flame_fields: the cache holds every rung: nothing to solve")
        return 0
    print(f"flame_fields: {len(cols)} columns missing: {' '.join(cols)}")
    cmd = [sys.executable, "-I", REMOTE, "cmd", "--build", "chem_flamegen", "--items", " ".join(cols),
           "--shards", str(len(cols)), "--no-wait", "--", shard_command()]
    if dry_run:
        print("flame_fields: would run: " + " ".join(cmd))
        return 0
    out = subprocess.run(cmd, capture_output=True, text=True)
    sys.stderr.write(out.stdout + out.stderr)
    run = run_ref(out.stdout + out.stderr)
    if out.returncode != 0 or not run:
        raise SystemExit("flame_fields: the remote run did not start")
    if no_wait:
        print(f"flame_fields: started {run}; `python3 -I tools/flame_fields.py fetch {run}` keeps its rungs")
        return 0
    return fetch(run, build)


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
    assert run_ref("remote: pushed run/stage-481/728c0bfa8; `tools/remote.py wait ...`") == "run/stage-481/728c0bfa8"
    assert run_ref("nothing") is None
    assert "{item}" in shard_command() and "$OUT" in shard_command()
    print("ok: flame_fields")


def main(argv):
    if argv[:1] == ["--self-test"]:
        self_test()
        return 0
    build = os.path.join(ROOT, "native", "build-core")
    if "--build" in argv:
        i = argv.index("--build")
        build = os.path.abspath(argv[i + 1])
        del argv[i:i + 2]
    if argv[:1] == ["fetch"] and len(argv) == 2:
        return fetch(argv[1], build)
    flags = set(argv)
    if flags - {"--dry-run", "--no-wait"}:
        print(__doc__, file=sys.stderr)
        return 2
    return solve(build, "--dry-run" in flags, "--no-wait" in flags)


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
