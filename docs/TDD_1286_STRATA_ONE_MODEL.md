# TDD 1286: a sediment's strata, measured against the one model

Docs and one test. No behaviour of the lab changes and no record moves.

## The question

REDESIGN §3 lists Stage 473's sediment strata among the stored layerings to fold into the one model (GAME_SPEC §6 "Cells and profiles: one model, everywhere"). The inbox asked Sep to measure first whether fewer cells with a profile would hold them, or whether they are truly distinct deposits (inbox request 892, 2026-12-23).

## What a stratum is (`native/game/src/lab_pouring.cpp`, the strata pass)

- **A few-parameter shape:** each stratum holds its solids (each species' volume and grain count), its volume, where its pile's apex stands across the floor, its slope, its packing share, and whether it rained or fell at a point. That is a shape of known form (Stage 473's pile on a level), not a grid.
- **Split only where the shape cannot hold the deposit.** A new stratum stands only where a deposit arrives that its neighbour cannot hold:
  - other solids;
  - the same solid in grains apart (Stage 500's `grains_apart`, by `ALIKE_SHARE`);
  - another arrival (a point against rain);
  - another slope (a sludge against a heap).

  Solids do not diffuse into one another, so two such deposits stay distinct: it is history the shape of one cannot carry.
- **Merged wherever one shape fits both.** Like neighbours (`alike`: the same arrival, slope, solids and grains) are made one. Past `STRATA_MOST` (4), the two thinnest neighbours join, as the greater of them lies (Stage 482).
- **Never split by steepness:** no rule splits a stratum for its size or its slope's steepness.

## Measured

- **The new test,** "strata: the same solid tipped twice onto the same point is one stratum" (test_strata_lab.cpp): two tips of copper oxide onto one point make one stratum of both grams.
- **Stage 476's test:** copper oxide set out under the copper hydroxide rained on it stays two strata.
- **The other strata tests** (Stages 473, 476 and 500) pass unchanged.

## Verdict

The strata already are the one model's cells: few parameters each, split by a measured difference, merged where alike. Nothing is folded. REDESIGN §3's list says so.
