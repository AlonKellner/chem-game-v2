# TDD 1048: The cells-and-profiles rule written where every kernel session reads it

Docs only: no behaviour of the lab and no record moves.

## Why (the user, 2026-12-23, through the inbox)

First the user saw seven cells between two liquids and asked that "nothing may create many cells to simulate the interaction of two". Then, on Stage 1041's design:

> Yes, profiles as few-parameter shapes, make it a rule. However - I think it's also required that cells are created when profiles fail to be realistic. ... The changes on a centrifuge are the bounds of the cells, their internal profiles, their connections, and merging and splitting - just like anywhere in the code. Do we really need special treatment? Can't we just use the same model which works everywhere else?

## What

| Phase | What | Test |
|---|---|---|
| 1 | GAME_SPEC §6 "Cells and profiles: one model, everywhere", in the user's words. It sets out: a cell's state (bounds, whole numbers, a few-parameter profile of a known shape); the link's gradient; the measured tests for a split (a new phase, a packing at a sourced fraction, a parting, a fit residual past a bound written first); merging where one shape fits both; no stored fine grid; no special path. CC1's events are named for Stage 1041 | docs |
| 2 | docs/roadmap/REDESIGN.md §3, what every stage keeps: the same rule in brief, and each kernel design names its profile family, its parameter count, and its split and merge tests with their bounds | docs |

## Where the code stands against it

- **Stage 909** (on the train) holds a front on the link between two layers, with no step-splits.
- **Stage 1041** (next) carries out the rest:
  - it removes Stage 444's and 508's field split and Stage 546's free 512-part Lamm grid;
  - it replaces them with few-parameter shapes (Mason–Weaver modes; CsCl's equilibrium solution, its transient's amplitudes measured against today's grid before the choice; a Gaussian band for beads);
  - it adds CC1 to §18.

## The stored grids still to fold (REDESIGN §3)

Found by a search of the kernel and the lab for fixed-size state arrays that evolve:

- Stage 444's and 508's field split (cells by a field) and Stage 546's 512-part Lamm grid (`lamm::PARTS`, saved): Sep,
  Stage 1041.
- Stage 591's 32 wall knots for dew and deposit (`walls::KNOTS`: `Item::lying`, `FaceKnots`, saved): Wall, Stage 1049.
- Stage 1045's link grid: withdrawn before it was built (Chem: one number per reaction on the link).
- Stage 265's rivulet way, 32 cells of liquid on a wall (`rivulet::WAY_CELLS`, `Way::m3`, likely not saved): Wall, Stage 1049 (with the knots: one front position and one film thickness).
- Stage 473's sediment strata, up to 8 (`STRATA_MOST`, `Item::strata`, likely not saved): Sep; first measured whether fewer cells with a profile hold
  strata that are truly distinct deposits.
- GAME_SPEC §6 "Grown as it needs" (Stage 47): layers grown where a steep step wants one, a split by steepness: Sep,
  Stage 909 (its step-splitting removed); the bullet marked superseded once 909 lands.
