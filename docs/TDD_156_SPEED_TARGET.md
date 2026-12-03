# TDD 156: The speed target at 100x (Stage 156)

The user, 2026-12-03:
> "With your refactor, I expect to reach x100 for all experiments. Let me know if you think it's unachievable"

The answer given: not unachievable, and not promised for every experiment yet. Then: "Approved, make those plan
changes and proceed". Documents only.

## What 100x asks

A host gives the lab's steps 3 ms of a frame of 8.3 (`docs/TDD_132_SPEED.md`): 0.36 s of the CPU a second of the
screen. At 100x a second of the screen is a hundred of the lab's: **ten of the lab's seconds in 36 ms of the CPU**.
Two things decide it: how many steps the ten seconds take, and what a step costs.

## Where the experiments stand (`data/pace.json` after Stage 154)

Each experiment's worst ten seconds, its steps capped at 1/6 s (the 10x step):

| Worst moment's speed | Experiments |
|---|---|
| under 10x | 6 (ammine 0.6x, alum 2.6x, bell_jar 3.2x, copper_cycle 3.9x, activity_series 7.1x, peroxide 9.0x) |
| 10x to 30x | 33 |
| 30x to 100x | 22 |
| 100x or more | 10 |

| What holds them | Experiments | Steps in ten seconds | A step costs | 100x asks |
|---|---|---|---|---|
| The guide's least step, 1/240 s (ammine, alum, copper_cycle, combustion, magnesium_oxide) | 5 | about 2,400 | 0.08 to 2.5 ms | 15 µs a step at that count: what pins the guide has to go |
| The guide, short of its least (most titrations, bell_jar, demo, precipitate, heating_curve) | about 38 | 200 to 1,000 | 0.04 to 1.4 ms | 35 to 180 µs a step, or a third to a tenth of the steps |
| The survey's cap, 1/6 s a step (mixtures, lechatelier, syringes, flames, calorimeter) | 18 | 60 to 67 | 0.5 to 3.5 ms | not known: at 100x the cap is 1.67 s, and these were not sampled there |

A step's cost is worked out here as ten seconds over the worst sample's pace and the most steps a sample took, taken
to be the same sample.

## The changes

- **R-CORE-1 is 100x in every experiment** while no hand is at work (a hand at work holds the clock to 1x: the user's
  rule of 2026-11-29), where it was 10x.
- **T-DEV-4:** the pace survey's samples also at the 100x step's cap, so a stage is measured at the target and the
  18 at the cap get a number.
- **T-CORE-14:** the lab's steps on a thread of their own: a whole core in place of 3 ms of a frame, 2.8 times the
  steps, the same steps.
- **T-CORE-15:** a step of higher order with an estimate of its own error. The guide's limits (2 % of an amount a
  step) cost about 35 steps for each power of e of a real change; this is what the last third of the way rests on,
  and it changes how the convergence contract is kept, so it is the user's decision at its stage.

## What the planned stages are expected to bring (a forecast, not a measurement)

- T-CORE-6 and T-CORE-7 (the solver in the step; rates with the equilibria answering): the experiments pinned by
  equilibria that creep (ammine, alum, copper_cycle: `docs/TDD_152_EQUILIBRIUM.md` on its branch has the corpus's
  evidence), and the largest part of a step's cost (the equilibria are 46 to 92 % of an unchecked step in the scenes
  measured at Stage 149).
- T-CORE-4 (the guide watching components): a titration's end point.
- T-CORE-3 and T-CORE-9 (heat's sources; heat as enthalpy): hidden heat.

## Phases

| Phase | Topic | Status |
|---|---|---|
| 156.1 | The experiments against 100x from the pace record; the answer to the user | Done |
| 156.2 | `REQUIREMENTS.md` (R-CORE-1), `REDESIGN.md` and `ROADMAP.md` (T-CORE-14, T-CORE-15, T-DEV-4), CHANGELOG | Done |
| 156.3 | The commit gate; the user's approval | Done: "Approved, make those plan changes and proceed" (2026-12-03) |

## Open

- **Least sure of reaching 100x:** the flame's scenes (`combustion`, `magnesium_oxide`: a lit burner holds the step
  to 1/60 s by Stage 124's design; the flame's coupling would have to be solved over the step); `bell_jar` (a pump
  over boiling water); `ammine` (0.6x: more than two powers of ten).
- **Owed to the user** once the solver is in the step: a list, experiment by experiment: reached, reachable by a
  named stage, or needing a decision (a looser accuracy for a scene).
- **What holds `activity_series` and `peroxide`** has not been looked at.
