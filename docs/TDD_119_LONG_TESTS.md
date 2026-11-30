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

## Landing kept under five minutes (the user's question, 2026-11-30: why a pre-land takes so long)

- **What it was**: a pre-land on a main that had just moved (Stage 96's `optics_scene.hpp`) took 509 s: the merged
  tree compiled (118 s, `lab.cpp` the wall), 796 entries ran again (what they reach had changed), under a load of 38
  (stage-116's `make gates`, stage-89's gate). And this session had chained its own pre-land behind `make gates`,
  queued behind stage-116's: a wait for nothing.
- **A pre-land kept current** (`tools/land.py`): one that finds main moved while it ran runs again on the new tip
  (`LAND_PRE_ROUNDS`, 3); each land starts `land.py refresh` in the background, which makes every other branch's
  pre-land again on the new main (a branch with a pre-land is waiting for its sign-off), one at a time, at `nice 5`;
  one pre-land of a branch at a time (a lock), and the records of merged or gone branches forgotten. `refresh_plan`'s
  choices are a ctest (`land_refresh`). Measured: a stale pre-land made again by the refresh on the same tree, 64 s,
  62 of them three script entries no cache kept.
- **Script entries keyed by what they read** (`gate_cache.py`, `reads:PATH` labels): `pictures_store` (40 s),
  `data_sources_self_test` (28 s) and `data_sources` (3 s), run at every gate before; kept now while their inputs are
  unchanged.
- **The stage's close** is the commit gate and the pre-land (CLAUDE.md, `docs/WORKFLOW.md`): `make gates` is optional;
  every stage's full gate repeated main's verification and loaded the machine for everyone's lands.

## Phases

| Phase | What | Status |
|---|---|---|
| 1 | `sides.3` profiled; the volume memo, the sorted faced edges | done |
| 2 | `sides.3` timed; `column.2` profiled; P1's per-cell work once a cell | done |
| 3 | the build's options measured: datagen's writes, a PCH, one release tree | done (none adopted) |
| 4 | pre-lands kept current (refresh on each land, again when main moved); script entries keyed by what they read; the stage's close without `make gates` | done |

## Sign-off

Signed off by the user, 2026-11-30: "Approved, merge and proceed to the next stage".

## Open
