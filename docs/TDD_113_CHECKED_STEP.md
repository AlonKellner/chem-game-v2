# TDD 113: A checked step within the budget (Stage 113)

## The request

The user, testing Stage 83 in Le Chatelier's experiment (2026-11-29): "trying to speed up does nothing, in fact it
plays slower than realtime. Why?" Documented in `docs/TDD_83_NEXT_BODY.md` (Open) and agreed as a stage of its own.

## Found

- The screen runs a frame's lab steps under the host's budget, 3 ms (`LAB_STEP_BUDGET_MS`, Stage 36), and checks every
  invariant on the frame's first step (`Ui`: `set_checking(first || check_every_step)`), the rest unchecked.
- Le Chatelier's bench (a water bath, six small solutions, seven test tubes: about 180 cells with the tubes' rings):
  0.17 ms a step unchecked, 3.4 ms checked. The first step spent the budget: one step a frame, at most 1x, less below
  60 frames a second. (TDD 83's first account, the empty test tubes' chemistry, measured the tests' build, which
  checks every step: in the game a tube's cells are at rest, `project`'s counts 17 of 616 steps.)
- Sampled: 85 % of a checked step in P1, in `stands`: for every cell, for every fast equilibrium of the tables
  (hundreds since Stages 76 to 92), the cell's mixtures were made (`cell_mixtures`, the activity model's `mix_of`) to
  ask whether it stands past the activity model's range, before asking whether it can go at all
  (`feasible_extent`). `Simulation::project` asks in the cheap order and keeps a cell's mixtures.

## The change

- `check_P1` (`native/core/src/invariants.cpp`): whether the equilibrium can go either way first; the cell's mixtures
  made once, on the first that can, and used for `stands` and `within_range`. The same verdicts: both are skips, and
  `stands` of a cell is `stands` of its mixtures (`ionic_strength`, Stage 81).
- Measured (best of five, side by side): Le Chatelier's bench 0.72 ms checked against 2.0 before (0.17 unchecked);
  the freezing point's 0.45 against 1.1; the demo's 0.49 against 1.3. About ten steps a frame for Le Chatelier's at
  60 frames a second: its 60x and 600x keep about 10x ("keeping" in the top bar).
- Held: `native/tests/game/test_checked.cpp`, a checked step at most eight unchecked ones (4.3 now; 11.8 before).

## Phases

| Phase | Topic | Status |
|---|---|---|
| 113.1 | Diagnosis (counts in `project`, samples), the change, its test | done |
| 113.2 | GAME_SPEC 0.93.1 (§19), CHANGELOG, `make gates` (passed 2026-11-29: the step -0.0 % against main's), the user's sign-off | gates passed |

## Open

- The rest of a checked step is spread over every invariant and the step's two snapshots (copies and compares): a
  check costs about four unchecked steps of this bench.
