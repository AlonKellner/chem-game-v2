# TDD 953: a vessel's floor and boil read once a step (Stage 953)

A fix forward of Stage 802's cost (main's pace hold after its land: `vapour` at 100x, `work_most` 1.63 of its record at
step 4 "Off", Watch's ledger; 1.42 of it before 802, known since Stage 591 and Wall's). Stage 802's `bump_liquids` read a
hot vessel's floor (`floor_now`: its fill, its pressure, its water's activity, its floor's heat) and its boil
(`bubbles::boil`) again each step, right after Stage 768's `swell_liquids` had read the same from the same state.

| Phase | What | Status |
|---|---|---|
| 953.1 | Where the cost is: `vapour`'s step 4 with `bump_liquids` left out, 88.0 M instructions of 100.5 M (39 steps of one sample at 100x) | Done |
| 953.2 | `swell_liquids` keeps its floor and boil for the step (`Item::boil_read_step`, not saved); `bump_liquids` takes them when they are this step's | Done |
| 953.3 | `make pace-hold ONLY=vapour`; the digests of vapour, boiling, heating_curve | Done |

## What it does now

`vapour` at 100x: `work_most` 88.0 M instructions (100.5 M before; 88.0 M with `bump_liquids` left out entirely), 1.43 of
its record: the hold's known row (Stage 591, Wall's) and no more. Nothing it computes changes: the same floor and boil
from the same state, read once (`verify_golden.vapour`, `.boiling`, `.heating_curve`: their digests as they were;
`test_bump.cpp` 6 of 6).

## Records

No behaviour changes and no record moves (`make pace-hold ONLY=vapour`: ok).
