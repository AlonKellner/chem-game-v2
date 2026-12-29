"""(Stage 1728, docs/TDD_1728_THE_SANITIZERS_SEEDS.md) The seeds of a tree's costs (tools/ci/costs_seed.json: what a plan
reads where GitHub's cache has lost the measured ones), made from what the runners measured:

    python3 -I tools/ci/seed_costs.py RUN=COMMIT=DATE=DIR [RUN=COMMIT=DATE=DIR ...]

DIR: a run's shard results (gh run download RUN -p 'results-asan-full-*' -D DIR). An entry's seconds are the first run's
that passed it. One that no run passed has the seconds it had run when it was cut, the most of them, and stands in
"floors": it takes at least that long, nobody measured it. One never started, in any run, has no seed. The first run is the
one the seeds are named by ("from"), the others stand beside it ("and")."""
import glob
import json
import os
import sys

SEED = os.path.join(os.path.dirname(os.path.abspath(__file__)), "costs_seed.json")


def seeds_of(runs):
    """RUNS, each a list of shard results: (its tree's kind, {case: seconds}, the cases whose seconds are a floor)."""
    times, floors, kinds = {}, {}, set()
    for results in runs:
        mine = {}
        for r in results:
            kinds.add(r["kind"])
            mine.update(r["times"])
            for case, s in (r.get("timeouts") or {}).items():
                floors[case] = max(floors.get(case, 0.0), s)
        times = {**mine, **times}
    if len(kinds) != 1:
        raise SystemExit(f"seed_costs: one tree's results wanted, not {sorted(kinds)}")
    floors = {c: s for c, s in floors.items() if c not in times}
    return kinds.pop(), {c: round(s, 2) for c, s in {**times, **floors}.items()}, sorted(floors)


def main(args):
    named = [a.split("=", 3) for a in args]
    if not named or any(len(n) != 4 for n in named):
        raise SystemExit(__doc__)
    runs = [[json.load(open(f)) for f in sorted(glob.glob(os.path.join(d, "**", "*.json"), recursive=True))]
            for _, _, _, d in named]
    kind, costs, floors = seeds_of(runs)
    seed = json.load(open(SEED))
    seed[kind] = costs
    whence = [{"run": r, "commit": c, "date": d} for r, c, d, _ in named]
    seed.setdefault("from", {})[kind] = dict(whence[0], floors=floors, **({"and": whence[1:]} if whence[1:] else {}))
    with open(SEED, "w") as f:
        json.dump(seed, f, indent=0, sort_keys=True)
        f.write("\n")
    print(f"seed_costs: {kind}: {len(costs)} entries, {sum(costs.values()):.0f} s, {len(floors)} of them floors")


if __name__ == "__main__":
    main(sys.argv[1:])
