# TDD 1021: main probed before the first merge is blamed

Tooling only: no behaviour of the lab and no record moves.

## Why (Flow's scoping of 2026-12-23; (3) of the inbox's answer to q734 and q773)

The golden failures that sank whole trains today were not moved goldens. They were the Mac's instruction counts in `verify_golden` (kc 1.26x and vapour 1.65x against a 1.25x limit), found by the train's local tier. Train 2f35bff05 left out 921 for them, but its change (pace.json rows alone) reaches neither. The merge-by-merge search ends at the first merge without ever running main alone, so a failure main already has is blamed on whichever branch was merged first.

| Phase | What | Test |
|---|---|---|
| 1 | train culprit_of: where the search blames the first merge, main is run alone on the same entries first. Where it fails there too, it is main's own failure: kept in land/main_fails.jsonl and said in the log, no branch is left out for it, and the train is halved as when no culprit is found. LAND_MAIN_PROBE=0: as before. | train self-test: the first merge blamed after main passes alone (one more run); none blamed where main fails too |

## What it costs

One more local run, of the failed entries alone (seconds to a few minutes), only when the search lands on the first merge.
