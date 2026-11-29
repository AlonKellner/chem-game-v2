# TDD 119: The long tests made cheaper (Stage 119)

## The request

Stage 118's follow-up (the user, 2026-11-29: "Approved, merge and proceed"): the long tests shortened where their
claim allows, by their real compute, not their simulated time. The lab's long plays (`lab.14.*`, `trash.2`,
`ghost.1`, `tutorial.*`, `experiments.*`, `controller.4`, `demo_record`) spend their time in waits, which Stage 117
(adaptive steps, chem-game-v2-44) makes cheap by itself: held off. The core's long tests (`chem_tests.sides.3`,
`column.2`) run at their own fixed step and are this stage's.

## What it was

- `chem_tests.sides.3` (the lock exchange, Stage 112; 3,600 steps of a split beaker): 572 s on its own, the commit
  gate's whole wall time before Stage 118's fast tier. Sampled (macOS `sample`, 15 s): `Simulation::stratify` 3,338
  of the samples, at `levels_of` inside its loop over a column's interfaces (every layer's volume at its temperature,
  `solution_m3`, again for each interface: the step went as the square of the layers); `wmemchr` 2,416, a
  `std::find` over the faced edges for each of the split vessel's layer pairs (again the square).

## The design

- **A layer's volume and density kept by its cell's revision** (`Simulation::column_m3`, `column_density`; the
  world's revisions, Stage 75: one counter for every world of the process, a write of a cell's state or meta, its
  energy alone too, a new revision). The memo returns what computing gives for the same state at the same
  temperature: every result, every digest the same.
- **The faced edges sorted and searched by halves** (`sideways`).

## Phases

| Phase | What | Status |
|---|---|---|
| 1 | `sides.3` profiled; the volume memo, the sorted faced edges | done |
| 2 | `sides.3` timed; `column.2` profiled | in progress |

## Open
