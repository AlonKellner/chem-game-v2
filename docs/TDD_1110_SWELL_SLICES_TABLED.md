# TDD 1110: a glassware's swell slices tabled once

No behaviour of the lab moves: every digest as it was. A payback of Stage 768's cost (boiling over), found for Watch
(main's holds measured mountain at 1.23 of its record, so a branch tripped the 25 % margin by noise).

## Why: mountain's cost, bisected on main

`chem_tool pace mountain`'s busiest window (`work_most`, instructions) at main's tips, a bisect over the first-parent
history from Stage 680 (the last that brought it under) to ec510706f:

| Main at | work_most | of the record (0.134 G) |
|---|---|---|
| Stage 680 (f88dce459) | 0.119 G, "Full flame" | 0.89 |
| Stage 768, boiling over (47420ba4d) | 0.153 G, "It boils" +180 s | 1.14 |
| Stage 714, glass cracks (5bb7a4c5b) | 0.159 G | 1.18 |
| main f294065b4 (802's bumping and others since) | 0.166 G | 1.24 |

The system's sampler over a run: a fifth of it in `swell_liquids`, half of that in `swell_walk`, Stage 768's walk up a
boiling vessel's inside, 64 slices, each asking the glassware for its volume under the slice's top and its radius at
the slice's middle, afresh at every step, for a shape that never changes.

## The change

`glass::Vessel::swell_below`, `swell_radius` (`SWELL_SLICES` 64): the same two readings per slice, made with the vessel
(`make_paths`) and so at build time (`chem_glassgen` writes them, as it writes the gas's path table); `swell_walk` reads
them where they are made, and asks the shape as before where they are not. The same arithmetic: the same swell, to the
bit.

## Tests

| What | Result |
|---|---|
| `test_glassware.cpp`: each built shape's tables equal to `glass::make`'s | pass |
| Goldens: mountain, boiling, boiling_point, dumas, mixtures | the same, digest for digest |

## Measured (`chem_tool pace`, instructions, main f294065b4 against this branch)

| Experiment | work_most | work_all |
|---|---|---|
| mountain | 0.1667 G → 0.1399 G (−16 %; 1.04 of its record) | 0.824 G → 0.757 G |
| boiling | 0.2526 G → 0.2227 G (−12 %) | 1.528 G → 1.422 G |
| boiling_point | 0.4239 G → 0.3768 G (−11 %) | 4.283 G → 3.944 G |
| dumas | 1.3634 G → 1.3617 G | 20.07 G → 19.70 G |

## Left over

- Stage 714's +3 % and the later +4 % (802's bumping and others) were not looked into.

## Boiling's owed line paid

Boiling had owed its pace since Stage 591 (Wall's: owed 252.3M / 1526.5M at 1x). On this branch it reads 222.5M /
1421.8M at 1x, within 25 % of its record (197.6M / 1404.0M), so `make pace-work ONLY=boiling` took the owed line out;
its 100x record was made again at 37.0M / 266.2M (was 37.8M / 270.3M), within its resolution.
