#!/usr/bin/env python3
"""Every bench run by chem_tool run, each to its closing report (Stage 1469, docs/TDD_1469_EVERY_BENCH_RUN.md).

`chem_tool run` printed nothing and aborted on any bench holding a balance (Stage 1446), and nobody knew until it was
tried. Here every bench in data/benches is run for a short wait, found in the directory itself (a new bench is in it
from its first day): each must exit 0 and print its closing report, its totals unchanged. Every bench that fails is
named, not only the first; fewer benches than --least fails too (an empty directory passes nothing: Stage 1453).

A short wait finds what aborts as a bench opens and in its closing report, not what a longer run comes to.

  tools/run_every_bench.py CHEM_TOOL [--benches DIR] [--least N] [--seconds S]   (ctest chem_tool_run_every_bench)
  tools/run_every_bench.py CHEM_TOOL --self-test                                    (ctest ..._self_test)
"""
import json
import os
import subprocess
import sys
import tempfile
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BENCHES = os.path.join(ROOT, "data", "benches")
LEAST = 100  # data/benches held 118 on 2026-12-25
SECONDS = 2.0
CLOSING = "measured after"  # run.cpp: the closing report's first line
UNCHANGED = "every element, the mass, the charge and the energy: unchanged"
TIMEOUT = 120


def run_one(tool, bench, seconds, work):
    """(ok, why, seconds taken) of one bench run for SECONDS of simulated time."""
    name = os.path.splitext(os.path.basename(bench))[0]
    session = os.path.join(work, name + ".json")
    with open(session, "w") as f:
        # the bench's path from where the work directory really is (on a Mac a temporary one is /var/..., a link to
        # /private/var/..., one level deeper: a ../ chain from its name ends in /private/Users)
        json.dump({"format": "chem-session/1", "bench": os.path.relpath(os.path.realpath(bench), os.path.realpath(work)),
                   "script": [{"do": "wait", "seconds": seconds}]}, f)
    t0 = time.monotonic()
    try:
        done = subprocess.run([tool, "run", session], capture_output=True, text=True, timeout=TIMEOUT)
    except subprocess.TimeoutExpired:
        return False, f"no end in {TIMEOUT} s", time.monotonic() - t0
    took = time.monotonic() - t0
    out = done.stdout + done.stderr
    last = (out.strip().splitlines() or ["(nothing printed)"])[-1].strip()
    if done.returncode != 0:
        return False, f"exit {done.returncode}: {last}", took
    if CLOSING not in done.stdout:
        return False, f"no closing report: {last}", took
    if UNCHANGED not in done.stdout:
        return False, f"its totals moved: {last}", took
    return True, "", took


def benches_in(directory):
    return sorted(os.path.join(directory, f) for f in os.listdir(directory) if f.endswith(".json")) \
        if os.path.isdir(directory) else []


def check(tool, found, least=LEAST, seconds=SECONDS, benches=BENCHES):
    """0 when every bench of FOUND ran to its closing report, else 1; prints what failed, each by name."""
    if len(found) < least:
        print(f"run_every_bench: !! {len(found)} benches in {benches}, fewer than {least}: nothing to vouch for")
        return 1
    failed, t0 = [], time.monotonic()
    with tempfile.TemporaryDirectory() as work:
        for bench in found:
            ok, why, _ = run_one(tool, bench, seconds, work)
            if not ok:
                failed.append(f"  {os.path.relpath(bench, ROOT) if bench.startswith(ROOT) else bench}: {why}")
    took = time.monotonic() - t0
    if failed:
        print(f"run_every_bench: !! {len(failed)} of {len(found)} benches did not run to their closing report "
              f"({seconds:g} s each):\n" + "\n".join(failed))
        return 1
    print(f"run_every_bench: {len(found)} benches, each run {seconds:g} s to its closing report, totals unchanged "
          f"({took:.1f} s)")
    return 0


def self_test(tool):
    import io
    real = [os.path.join(BENCHES, f) for f in ("antacid.json", "vinegar.json") if os.path.exists(os.path.join(BENCHES, f))]
    assert any(r.endswith("antacid.json") for r in real), "the bench with a balance (Stage 1446's fault) is there"
    with tempfile.TemporaryDirectory() as d:
        assert check(tool, benches_in(os.path.join(d, "none")), least=1) == 1, "an empty directory vouches for nothing"
        assert check(tool, real, least=len(real)) == 0, "good benches pass, a balance's among them"
        assert check(tool, real, least=len(real) + 1) == 1, "fewer than asked for fails"
        # (Stage 1469, on a Mac) a work directory reached through a link one level deeper than its name, as /var ->
        # /private/var: a relative path from where it is named fails from where it really is
        os.makedirs(os.path.join(d, "deep", "er"))
        os.symlink(os.path.join(d, "deep", "er"), os.path.join(d, "shallow"))
        ok, why, _ = run_one(tool, real[0], 0.1, os.path.join(d, "shallow"))
        assert ok, f"a bench run from a linked work directory: {why}"
        broken = []
        for name in ("broken", "also_broken"):  # every failure named, not only the first
            broken.append(os.path.join(d, name + ".json"))
            with open(broken[-1], "w") as f:
                f.write('{"format": "chem-bench/2", "items": [{"id": "x", "kind": "no such kind"}]}')
        said, stdout = io.StringIO(), sys.stdout
        sys.stdout = said
        try:
            code = check(tool, real + broken, least=1)
        finally:
            sys.stdout = stdout
        text = said.getvalue()
        assert code == 1 and f"2 of {len(real) + 2}" in text and "broken.json" in text and "also_broken.json" in text, text
    print("run_every_bench: self-test ok")
    return 0


def main(args):
    if not args:
        print(__doc__)
        return 2
    tool, rest = args[0], args[1:]
    if "--self-test" in rest:
        return self_test(tool)
    opts = {"--benches": BENCHES, "--least": LEAST, "--seconds": SECONDS}
    for i in range(0, len(rest) - 1, 2):
        if rest[i] in opts:
            opts[rest[i]] = type(opts[rest[i]])(rest[i + 1]) if not isinstance(opts[rest[i]], str) else rest[i + 1]
    return check(tool, benches_in(opts["--benches"]), opts["--least"], opts["--seconds"], opts["--benches"])


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
