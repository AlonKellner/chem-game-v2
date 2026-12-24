#!/usr/bin/env python3
"""(Stage 1068, docs/TDD_1068_FREE_PLAY_DAILY.md) Every experiment played to its end in free mode, its answer held to its truth
(chem_tool verify ID --modes free): samples.yml's job `free play`, once a day on main. The experiments are read from the
catalogue (each with a bench and a tutorial), so a new one is played too.

  free_play.py TOOL [ID...]     TOOL: chem_tool's path; four at once (FREE_AT_ONCE), each FREE_LIMIT_S (3600) at most.
                                1: one failed, was cut or could not run, or there was none to play
  free_play.py --self-test
"""
import concurrent.futures
import json
import os
import subprocess
import sys
import tempfile
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
AT_ONCE = int(os.environ.get("FREE_AT_ONCE") or 4)
LIMIT_S = float(os.environ.get("FREE_LIMIT_S") or 3600)


def to_play(catalogue, pace):
    """The ids of CATALOGUE's experiments with a bench and a tutorial, the most steps first (PACE's record)."""
    ids = [e["id"] for e in catalogue["experiments"] if e.get("bench") and e.get("tutorial")]
    steps = {i: (row or {}).get("all_steps") or 0 for i, row in pace.get("experiments", {}).items()}
    return sorted(ids, key=lambda i: (-steps.get(i, 0), i))


def played(tool, one, limit=None):
    """(ID, passed, its last lines, seconds)"""
    began = time.time()
    try:
        done = subprocess.run([tool, "verify", one, "--modes", "free"], cwd=ROOT, stdout=subprocess.PIPE,
                              stderr=subprocess.STDOUT, text=True, errors="replace", timeout=limit or LIMIT_S)
        ok, said = done.returncode == 0, done.stdout.strip().split("\n")[-6:]
        if not ok:
            said.append(f"(exit {done.returncode})")
    except subprocess.TimeoutExpired:
        ok, said = False, [f"cut after {limit or LIMIT_S:.0f} s"]
    except OSError as e:
        ok, said = False, [f"could not run: {e}"]
    return one, ok, "\n".join(said), time.time() - began


def play(tool, ids, limit=None):
    began, failed = time.time(), []
    with concurrent.futures.ThreadPoolExecutor(AT_ONCE) as pool:
        for one, ok, said, took in pool.map(lambda i: played(tool, i, limit), ids):
            print(f"{'ok    ' if ok else 'FAILED'} {one} ({took:.0f} s)" + ("" if ok else f"\n{said}"), flush=True)
            if not ok:
                failed.append((one, said))
    line = "free play: no experiment to play"
    if ids:
        line = (f"free play: {len(ids)} experiments, {len(failed)} failed"
                + (": " + ", ".join(i for i, _ in failed) if failed else "") + f" ({(time.time() - began) / 60:.1f} min)")
    print(("!! " if failed or not ids else "") + line)
    if os.environ.get("GITHUB_STEP_SUMMARY"):
        with open(os.environ["GITHUB_STEP_SUMMARY"], "a") as f:
            f.write(line + "\n" + "".join(f"\n**{i}**\n```\n{said}\n```\n" for i, said in failed))
    return 1 if failed or not ids else 0


def self_test():
    catalogue = {"experiments": [{"id": "a", "bench": "b", "tutorial": "t"}, {"id": "no_bench", "tutorial": "t"},
                                 {"id": "no_guide", "bench": "b"}, {"id": "slow", "bench": "b", "tutorial": "t"}]}
    assert to_play(catalogue, {"experiments": {"slow": {"all_steps": 9}, "a": {"all_steps": 2}}}) == ["slow", "a"]
    assert to_play(catalogue, {}) == ["a", "slow"], "one with no record is played too"
    with open(os.path.join(ROOT, "data", "experiments.json")) as f:
        assert to_play(json.load(f), {}), "the lab's own"
    os.environ.pop("GITHUB_STEP_SUMMARY", None)
    with tempfile.TemporaryDirectory() as d:
        tool = os.path.join(d, "tool")
        with open(tool, "w") as f:
            f.write('#!/bin/sh\n[ "$1 $3 $4" = "verify --modes free" ] || exit 9\n[ "$2" = hangs ] && exec sleep 20\n'
                    'echo "the answer of $2"; [ "$2" != wrong ]\n')
        os.chmod(tool, 0o755)
        assert play(tool, ["a", "b"]) == 0
        assert play(tool, ["a", "wrong"]) == 1 and "the answer of wrong" in played(tool, "wrong")[2]
        one = played(tool, "hangs", 0.5)
        assert not one[1] and "cut after" in one[2] and one[3] < 10, one
        assert play(os.path.join(d, "none"), ["a"]) == 1 and play(tool, []) == 1, "nothing played is no pass"
    print("free_play: self-test ok")
    return 0


def main(argv):
    if argv == ["--self-test"]:
        return self_test()
    if not argv or argv[0].startswith("-"):
        print(__doc__)
        return 2
    ids = argv[1:]
    if not ids:
        with open(os.path.join(ROOT, "data", "experiments.json")) as c, open(os.path.join(ROOT, "data", "pace.json")) as p:
            ids = to_play(json.load(c), json.load(p))
    return play(os.path.abspath(argv[0]), ids)


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
