#!/usr/bin/env python3
"""Each reason's share recorded or checked (Stage 332, GAME_SPEC §13.7 Each reason's share; docs/TDD_332_SHARES.md).

  shares.py record [--ids A,B] [--local]
      each experiment named (every one of data/experiments.json where none is) measured by `chem_tool shares` and
      merged into data/shares.json (an experiment kept there with the same reasons keeps its players). On the runners
      by default, the experiments spread over the shards (the user's choice, 2026-12-08: some hours of CPU; Linux's
      bits are the Mac's, R-CORE-3), each shard's file fetched and its experiment's entry merged here; --local: on this
      Mac, through the slots (LOCAL=only REASON='...'). Then data/shares.json held to the golden records (--drift).
  shares.py check [--ids A,B] [--local]
      each measured again with its players kept and held to data/shares.json (chem_tool shares --check)
  shares.py --self-test
"""
import json
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
TOOL = "native/build-core/chem_tool"
KEPT = "data/shares.json"
JOBS = 4  # a Linux runner's cores (remote.py CORES)


def ids_of(arg):
    if arg:
        return [i for i in re.split(r"[ ,]+", arg) if i]
    with open(os.path.join(ROOT, "data/experiments.json")) as f:
        return [e["id"] for e in json.load(f)["experiments"]]


def remote(command, ids):
    """COMMAND for each id on the runners; the directory its files came back to (None where it failed)."""
    p = subprocess.Popen([sys.executable, "-I", "tools/remote.py", "cmd", "--items", " ".join(ids), "--", command], cwd=ROOT,
                         stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
    out = None
    for line in p.stdout:
        sys.stdout.write(line)
        sys.stdout.flush()
        m = re.search(r"files in (\S+?);", line)
        if m:
            out = m.group(1)
    code = p.wait()
    return out, code == 0


def merged(kept, measured):
    """KEPT's experiments with MEASURED's over them, by id in order."""
    all_ = dict(kept.get("experiments", {}))
    all_.update(measured)
    return {"format": "chem-shares/1", "note": kept.get("note", ""), "experiments": {k: all_[k] for k in sorted(all_)}}


def write(doc):
    with open(os.path.join(ROOT, KEPT), "w") as f:
        f.write(json.dumps(doc, indent=1, ensure_ascii=False) + "\n")


def read_kept():
    try:
        with open(os.path.join(ROOT, KEPT)) as f:
            return json.load(f)
    except FileNotFoundError:
        return {"format": "chem-shares/1", "experiments": {}}


def fetched(out, ids):
    """Each id's entry from the shard files under OUT (each OUT/.../<id>/shares.json)."""
    found = {}
    for root, _, files in os.walk(out):
        if "shares.json" in files and os.path.basename(root) in ids:
            with open(os.path.join(root, "shares.json")) as f:
                doc = json.load(f)
            e = doc.get("experiments", {}).get(os.path.basename(root))
            if e is not None:
                found[os.path.basename(root)] = (e, doc.get("note", ""))
    return found


def drift():
    return subprocess.call([os.path.join(ROOT, TOOL), "shares", "--drift", KEPT], cwd=ROOT)


def record(ids, local):
    if local:
        code = subprocess.call([sys.executable, "-I", "tools/slots.py", "run", "--slots", str(JOBS), "--kind", "test", "--name", "shares-record",
                                "--hint", "make shares-record (the runners)", "--", TOOL, "shares", *ids, "--record", KEPT, "--jobs", str(JOBS)], cwd=ROOT)
        return code if code != 0 else drift()
    command = (f"mkdir -p $OUT && cp {KEPT} $OUT/shares.json 2>/dev/null; "
               f"{TOOL} shares {{item}} --record $OUT/shares.json --jobs {JOBS}")
    out, ok = remote(command, ids)
    if out is None:
        print("shares: the runners' run brought nothing back: nothing merged")
        return 1
    found = fetched(out, set(ids))  # (a shard that failed on one experiment still brings the others)
    missing = sorted(set(ids) - set(found))
    kept = read_kept()
    doc = merged(kept, {i: e for i, (e, _) in found.items()})
    if not doc["note"]:
        doc["note"] = next((n for _, n in found.values() if n), "")
    write(doc)
    print(f"shares: {len(found)} merged into {KEPT}" + (f"; missing: {', '.join(missing)}" if missing else ""))
    return 1 if missing or not ok else drift()


def check(ids, local):
    if local:
        return subprocess.call([sys.executable, "-I", "tools/slots.py", "run", "--slots", str(JOBS), "--kind", "test", "--name", "shares-check",
                                "--hint", "make shares-check (the runners)", "--", TOOL, "shares", *ids, "--check", KEPT, "--jobs", str(JOBS)], cwd=ROOT)
    command = f"{TOOL} shares {{item}} --check {KEPT} --jobs {JOBS}; c=$?; [ $c = 0 ] || [ $c = 3 ]"
    return 0 if remote(command, ids)[1] else 1


def self_test():
    kept = {"format": "chem-shares/1", "note": "n", "experiments": {"b": {"runs": 1}, "a": {"runs": 2}}}
    doc = merged(kept, {"c": {"runs": 3}, "a": {"runs": 4}})
    assert list(doc["experiments"]) == ["a", "b", "c"] and doc["experiments"]["a"]["runs"] == 4 and doc["note"] == "n", doc
    assert ids_of("x, y") == ["x", "y"]
    assert "calorimeter" in ids_of(None)
    print("shares: self-test ok")
    return 0


def main(argv):
    if argv[:1] == ["--self-test"]:
        return self_test()
    if not argv or argv[0] not in ("record", "check"):
        print(__doc__)
        return 2
    ids = ids_of(argv[argv.index("--ids") + 1] if "--ids" in argv else None)
    local = "--local" in argv
    return record(ids, local) if argv[0] == "record" else check(ids, local)


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
