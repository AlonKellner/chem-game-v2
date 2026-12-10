# TDD 383: a mixture's excess, kept (Stage 383)

Since Stage 341 landed (f5a58d90e), CI's solution-chemistry entries have run 2.5 to 4 times slower: pace_solubility
109 → 405 s, verify_golden.solubility 138 → 438 s, pace_alum.0 199 → 685 s, pace_ksp 32 → 121 s. That is 46 entries
over twice their cost, every one of them aqueous, and the suite 31 % dearer (Dev's measure, CI's history of runner
seconds). The step counts hardly moved, so the cost is per step.

**Behaviour:** none. Every digest, record and session is as it was, bit for bit.

## 1. The cause

- Stage 341 gave the excess three layers: its value, its slope and its curve in T, each at 25 °C. It also gave the
  excess a soft edge past an ionic strength of 10. Past an ionic strength of about 0.1, the edge's share differs from 1
  in a double, so `excess_of` makes two passes of Pitzer's model:
  - the slope and curve at the edge's scale, with E-θ at three values of A_φ for its central differences;
  - the value at the mixture's own.
- Before 341 there was one pass and one layer. A pass now costs about three times as much: `mixing_j`, E-θ's
  integral, is called four times where it was called once.
- Stage 341 also put the excess's heat in every energy sum. `matter_sums` ran a whole pass on every call, and its
  callers ask for one cell's sums again and again in a step: `thermal_state`, `kept_thermal`, the walls, the pressure,
  the T1 check.
- A profile of `chem_tool pace ksp` on 341's build: `excess_pass` was the top function. Through `matter_sums` alone it
  took about 4 % of the step; with the settling's entropy and the solve, about a fifth.

## 2. The fix

- `excess_of_kept` (`thermo.cpp`): `excess_of` of a whole mixture, kept in 16 slots a thread.
  - Its layers are each at 25 °C, a function of the table and the mixture's particles and solvent alone. The
    temperature comes after, in `warm()`.
  - It is keyed by the table's serial, the solvent and every particle's amount, compared in full, not by a hash alone.
  - The same inputs give the same bits, so no digest moves.
- It serves `mix_from` at a temperature (every affinity, the walls' activities, the settling's entropy and thermal
  state), `excess_heat_from` (`matter_sums`), and `enthalpy_carried`.
- A probe's and the solve's subsets (Stage 64) are not kept: each extent is a state of its own.
- `SpeciesTable::serial()`: a number no other table has had. It is drawn when a table is made, and again for each
  copy or move. A copy may be changed after it is made, as Stage 362's `idealised()` changes one's solution model, so
  a copy is never taken for its original. Knob confirmed this with Stages 362 and 370 (2026-12-10).

## 3. Tests

- `test_solution.cpp`, a mixture's excess is kept by its table and amounts alone:
  - a copied table has a serial of its own;
  - a table with no pairs gives the same amounts another excess;
  - two brines on two tables, asked in turn three times, read what each read first on a fresh thread (an empty memo).
- The test fires when the table is left out of the key: three failures with it taken out by hand.
- Bit for bit:
  - `chem_tool verify ksp` and `verify solubility` were the same, digest for digest;
  - `make sessions-check` reproduced both sessions digest for digest;
  - the commit gate's goldens.

## 4. Measured

This Mac (M3 Pro), the user CPU seconds of `chem_tool pace ID`. Before 341 is d6af9e268, built in a scratch
worktree. The runs alternated, twice each.

| Experiment | before 341 | 341 | 383 |
|---|---|---|---|
| ksp | 29.6 | 60.6 | 53.6 (35.5 on a quieter machine) |
| solubility | 61.5 | 127.3 | 93.7 (92.2) |

The 341 and 383 columns were taken side by side, under the same load; the earlier 383 figure was taken beside the
before-341 build.

The step's cost in instructions (`chem_tool bench data/sessions/demo.json`, Stage 75's measure: the same on any
load): before 341, 2,997,413 a step; 341, 4,355,959 (+45 %); 383, 3,827,416 (+28 %). The memo takes away 39 % of
what 341 added to the demo.

On GitHub's runners, the 11 entries Dev listed (one shard, ctest's own parallelism) took 1,883 runner seconds at
341's build and 876 at 383's (642 and 270 s of wall). An earlier pair of runs, on other runners, read 1,902 and
2,234. Runners differ more than these builds do, so the instruction count is the measure.

## 5. Phases

| Phase | What | State |
|---|---|---|
| P1 | profile 341's cost; a pre-341 build to time against | done |
| P2 | the excess kept by table and amounts; the table's serial | done |
| P3 | tests; bit for bit; ASan on the core (Linux); the step's instructions | done |
| P4 | the user's look | waiting |

## 6. Open

- **What no memo serves**: what is left of 341's cost is in states that are each asked once:
  - a crystal's Newton steps in `surface_steps`, two affinities each;
  - an `AffinityProbe`'s extents;
  - the solve's iterations.

  A pass costs about three times what it did before 341. Making it cheaper would move bits, though not readings, so it
  would be a stage of its own: for example, E-θ's slope and curve from its series' own derivatives in place of the
  central differences (two of the three `mixing_j` calls a layered pass makes).
