#!/usr/bin/env python3
"""(Stage 525) What a step and a frame cost by the size of the species table: nothing to speak of (GAME_SPEC §19 "Cost by
what a cell holds"; docs/TDD_525_COST_BY_WHAT_IS_HELD.md).

    python3 tools/check_table_cost.py TOOL        ctest table_cost
    python3 tools/check_table_cost.py --self-test the rule fires on a table that costs, and on one that changes the play

Each of PLAYS is played through twice: on the table itself, and on one ten times the size (`chem_tool pace ID
--no-samples --table 10`: the table and nine copies of it under ids of their own, none of which anything holds). The two
must be one play: the same steps, the same clock, every cell holding the same to the quantum. And the larger table's
must cost no more than MOST times the work. A frame alike: FRAME's play, its scene composed (`chem_tool study compose
--table 10`), no more than MOST_FRAME times.

Work is the instructions retired where the machine counts them (macOS): the same under any load. Elsewhere it is the
thread's own time, which a busy machine stretches: the least of TURNS runs of each, taken turn about, and a looser
limit. Before this stage ten times the table cost 2.8 to 4.2 times as much. Run from the repository's root.
"""
import json
import re
import subprocess
import sys

TIMES = 10
PLAYS = ["titration", "standard"]  # solutions and their equilibria, a burette; a solution made up by weight
FRAME = "data/plays/complexes.json"
FRAMES = 200
MOST, MOST_FRAME = 1.25, 1.05  # by instructions
LOOSE, LOOSE_FRAME = 1.7, 1.4  # by time
TURNS = 3


def play(tool, name, times):
    run = subprocess.run([tool, "pace", name, "--no-samples", "--table", str(times)], capture_output=True, text=True)
    if run.returncode != 0:
        sys.exit(f"table_cost: {name} on {times} times the table: {run.stderr.strip() or run.stdout.strip()}")
    return json.loads(run.stdout.strip().splitlines()[-1])


def frame(tool, times):
    run = subprocess.run([tool, "study", "compose", "--play", FRAME, "--still", "--frames", str(FRAMES), "--table", str(times)],
                         capture_output=True, text=True)
    found = re.search(r"compose all +frames +\d+ mean +[\d.]+ median +([\d.]+) .*work +([\d.]+) M", run.stdout)
    if run.returncode != 0 or not found:
        sys.exit(f"table_cost: {FRAME} on {times} times the table: {run.stderr.strip() or run.stdout.strip()}")
    return float(found[1]), float(found[2])


def wrong(name, one, many, most):
    """what is wrong with a play on a table many times the size, against the table's own: none, an empty list"""
    out = [f"{name}: {key} {one[key]} on the table, {many[key]} on {TIMES} times it" for key in ("ended", "steps", "ticks", "state")
           if one[key] != many[key]]
    if many["species"] < TIMES * one["species"]:
        out.append(f"{name}: {many['species']} species, not {TIMES} times {one['species']}")
    if many["work"] > most * one["work"]:
        out.append(f"{name}: {many['work'] / one['work']:.2f} times the work on {TIMES} times the table, over {most}")
    return out


def self_test():
    one = {"ended": "complete", "steps": 10, "ticks": 100, "state": "a", "species": 218, "work": 100.0}
    many = dict(one, species=2180, work=110.0)
    assert wrong("x", one, many, MOST) == []
    assert "times the work" in wrong("x", one, dict(many, work=300.0), MOST)[0]
    assert "steps" in wrong("x", one, dict(many, steps=11), MOST)[0]
    assert "state" in wrong("x", one, dict(many, state="b"), MOST)[0]
    assert "species" in wrong("x", one, dict(many, species=300), MOST)[0]
    print("table_cost: the rule fires")
    return 0


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    if sys.argv[1] == "--self-test":
        return self_test()
    tool, bad = sys.argv[1], []
    for name in PLAYS:
        one, many = play(tool, name, 1), play(tool, name, TIMES)
        counted = one["instructions"]
        for _ in range(0 if counted else TURNS - 1):
            one["work"] = min(one["work"], play(tool, name, 1)["work"])
            many["work"] = min(many["work"], play(tool, name, TIMES)["work"])
        print(f"table_cost: {name}: {one['species']} species, then {many['species']}: {one['steps']} steps each, "
              f"{many['work'] / one['work']:.3f} times the work")
        bad += wrong(name, one, many, MOST if counted else LOOSE)
    at = [frame(tool, 1), frame(tool, TIMES)]
    counted = at[0][1] > 0.0
    if not counted:
        for _ in range(TURNS - 1):
            at = [min(at[0], frame(tool, 1)), min(at[1], frame(tool, TIMES))]
    ratio = at[1][1] / at[0][1] if counted else at[1][0] / at[0][0]
    most = MOST_FRAME if counted else LOOSE_FRAME
    print(f"table_cost: a frame composed: {ratio:.3f} times")
    if ratio > most:
        bad.append(f"a frame composed: {ratio:.2f} times on {TIMES} times the table, over {most}")
    for line in bad:
        print("table_cost: " + line, file=sys.stderr)
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
