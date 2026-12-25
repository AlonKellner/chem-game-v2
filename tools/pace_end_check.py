#!/usr/bin/env python3
"""(Stage 1300, docs/TDD_1300_A_PART_ENDS.md) chem_tool pace ID --part K ends at its point, or at the first moment past it, and then
says `missed_end`: python3 -I tools/pace_end_check.py CHEM_TOOL. The first part of an experiment in parts, its end moved to near its
beginning in a copy of its points (so the play is short), then to the very moment the play stands at there."""
import json
import os
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ID = "solubility"


def played(tool, d, points, step, ticks):
    """The first part's row, its end at TICKS in STEP's wait."""
    first = {**points[0], "mid": True, "step": step, "ticks": ticks}
    with open(os.path.join(d, "bench", "verify", ID + ".points.jsonl"), "w") as f:
        f.writelines(json.dumps(p) + "\n" for p in [first, *points[1:]])
    r = subprocess.run([tool, "pace", ID, "--part", "0"], cwd=d, capture_output=True, text=True, timeout=300)
    assert r.returncode == 0, (r.returncode, r.stdout[-300:], r.stderr[-300:])
    return json.loads(r.stdout.splitlines()[-1])


def main(tool):
    kept = os.path.join(ROOT, "bench", "verify")
    points = [json.loads(line) for line in open(os.path.join(kept, ID + ".points.jsonl")) if line.strip()]
    with tempfile.TemporaryDirectory(prefix="pace_end.") as d:
        os.makedirs(os.path.join(d, "bench", "verify"))
        os.symlink(os.path.join(ROOT, "data"), os.path.join(d, "data"))
        with open(os.path.join(d, "bench", "verify", "parts.json"), "w") as f:
            f.write(open(os.path.join(kept, "parts.json")).read())
        stood = None  # (the moment the first play stopped at)
        for name, at, ticks in (("a moment nobody stands at", 2, 1), ("the moment it stands at", 2, None), ("a step over before its end", 0, 1 << 60)):
            row = played(tool, d, points, at, stood if ticks is None else ticks)
            print(f"pace_end_check: {name}: {row['samples']} samples, {row['all_steps']} steps, missed_end {row.get('missed_end')}")
            assert row["ended"] == "complete" and row["samples"] < 37, row  # (37: the part as recorded; the whole has 114)
            assert ("missed_end" in row) == (ticks is not None), row
            stood = stood or row["missed_end"]
    return 0


if __name__ == "__main__":
    sys.exit(main(os.path.abspath(sys.argv[1])))
