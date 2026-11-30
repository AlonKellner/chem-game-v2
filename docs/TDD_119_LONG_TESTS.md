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
- `chem_tests.column.2` (13 cases' file, the second: a column's settling with every invariant checked each step):
  134 s, 2.27e12 instructions. Sampled (30 s): `check_all` 51 % of the samples, `check_P1` 45 %, nearly all of it
  `mix_of` under `stands`, `cell_mixtures` and `AffinityProbe`: P1 worked out a cell's mixtures (and its thermal
  state, its gas) again for each of its equilibria.

## The design

- **A layer's volume and density kept by its cell's revision** (`Simulation::column_m3`, `column_density`; the
  world's revisions, Stage 75: one counter for every world of the process, a write of a cell's state or meta, its
  energy alone too, a new revision). The memo returns what computing gives for the same state at the same
  temperature: every result, every digest the same.
- **The faced edges sorted and searched by halves** (`sideways`).
- **P1's per-cell work done once a cell** (`check_P1`): the cell's mixtures (`cell_mixtures`, passed to `stands`,
  `within_range` and `AffinityProbe`), its thermal state and its gas, worked out at most once for all its
  equilibria (the thermal state and the gas only once an equilibrium needs them). The same functions of the same
  state: every verdict the same.

## Measured (quiet machine, one process, `/usr/bin/time -l`)

| Entry | Before | After | Instructions |
|---|---|---|---|
| `sides.3` | 674 s user, 8.05e12 instr. | 334 s user, 2.99e12 instr. | 2.7x fewer |
| `column.2` | 131 s user, 2.27e12 instr. | 80 s user, 1.32e12 instr. | 1.7x fewer |

The goldens reproduce digest for digest (`make sessions-check`); the commit gate passes.

## The build's options, measured (Stage 118's plan, C4 and B5: adopted only if they pay)

Each measured on a quiet machine through the project's ccache (shared by the worktrees, its paths relative to the
worktree: `CCACHE_BASEDIR`, `CCACHE_NOHASHDIR`).

| Option | Measured | Verdict |
|---|---|---|
| `chem_datagen` writes only what changed | `data/species.json` touched: 60 objects rebuilt in 1 s, every one a ccache hit (it keys on contents, not times) | not adopted: nothing to save |
| A precompiled header of doctest and the common headers for the test binaries | uncached, a test file compiles in 6 to 23 s, its shared headers 2.5 s (core) to 4 s (lab) of it; a real change to `chem/sim.hpp`: 44 files, 117 s of wall, 1,324 s of CPU, the wall `lab.cpp`'s own 92 s (no test file) | not adopted: CPU saved, no wall; a PCH also asks ccache's sloppiness and a dependency of every test file |
| One release tree for the tests and the extension | the same `sim.hpp` change built in `build-core` (78 s), then the extension tree: 15 compiles in 1 s, every one a hit (the same flags, the paths relative) | not adopted: ccache already makes the second tree free |

What sets a rebuild's wall after a shared header changes is `game/src/lab.cpp`: one translation unit of 9,300 lines,
92 s to compile, the rest of the rebuild done well within it. Split by area (commands, the digest and save, signals),
the same change would take about the next longest file's time (20 to 25 s). That split conflicts with every open
branch, so it waits for a moment the user chooses (Stage 118's plan, C4).

## Phases

| Phase | What | Status |
|---|---|---|
| 1 | `sides.3` profiled; the volume memo, the sorted faced edges | done |
| 2 | `sides.3` timed; `column.2` profiled; P1's per-cell work once a cell | done |
| 3 | the build's options measured: datagen's writes, a PCH, one release tree | done (none adopted) |

## Open
