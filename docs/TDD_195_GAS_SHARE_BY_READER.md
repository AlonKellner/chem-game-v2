# TDD 195: A gas's share by what reads it (Stage 195)

GAME_SPEC §3 (The step's length), §18 D2, D5. The roadmap's T-CORE-4 (the guide's part, its third piece after
Stages 161 and 166); R-CORE-1. **A behaviour change: a step may now carry a gas three times as far.** Every
experiment's readings stay within one instrument resolution of what they were at the convergence survey's points.

## 1. Why

Stage 166 measured a gas by who reads it: in a vessel open to its parent, by its fraction of the gas; in a vessel no
mouth reaches, by the whole gas; elsewhere by itself. Each measure still allowed a gas only 2 % a step (`share`),
the same as a dissolved species. Every reader of a gas integrates it over the step, though:
- a mouth's exchange reads its fraction exactly;
- the closure reads the whole gas;
- a measured rate reads its driver at both ends of the step (Stage 175).

In the convergence survey (`tools/converge_survey.py`, 72 experiments, each point run for 10 s), the gas share held
the steps of fizz, carbonate_curve, crystal_violet, specific_heat, yield, seed, iodide_electrolysis, peroxide,
antacid and others. With the share tenfold (`g10`), their readings did not move.

## 2. The rule

`GuideLimits::gas` (`chem::GUIDE_GAS`, 0.06: three times `share`) is the share a gas may change by a step, by Stage
166's measures. Two cases keep `share` (`Simulation::guide_after`):

1. **A vessel a pump draws on, and every vessel within it** (its `parent_` chain). The pump sweeps at the pressure
   the jar had as the step began. bell_jar read 10.5 resolutions from short steps with the jar loose (4.2 as built).
2. **A vapour over its own liquid**: a gas that a fast equilibrium of two terms joins to a liquid (water's
   evaporation; ethanol's, acetone's, cyclohexane's, mercury's, dodecane's). It keeps `share` where that liquid lies
   in its cell (as the step began or ends), in the layers under a column's top, or in a vessel within the cell.
   The liquid's evaporation carries the heat its temperature reads, at the pace the vapour is carried off. With the
   steam loose:
   - the rates experiment's cuvette warming to 25 C read 0.03 K further from short steps (0.74 → 1.06 resolutions);
   - iodine_clock's and crystal_violet's cuvettes, 0.74 → 0.90;
   - the demo's beaker at its boil, 0.77 → 1.13;
   - charles's cold bath, under the air that takes its steam, 0.38 → 0.85.

   A gas dissolving (carbon dioxide's, ammonia's equilibrium with its aqueous form) is not a vapour: those are the
   gases whose share the stage frees.

What the rule reads is computed from the table's own equilibria at the first step (`guide_vapour_bit_`), not named.
Up to 32 vapours have a bit each; any past that is held as one over its liquid everywhere.

## 3. Evidence

The survey at `g1` (every gas at `share`, as until this stage) against the rule as built, on main 37b6ee6f9
(`~/Library/Caches/chem-game-v2/wip/stage195/rule_b.json`):

- **Steps:** 129,625 → 116,746 over the 72 experiments (10 % fewer).
- **Over one resolution:** the same 18 experiments exceed one resolution beyond their spread at both shares (none
  newly, none fewer).

| Experiment | Steps | Worst reading beyond the spread (resolutions) |
|---|---|---|
| fizz | 831 → 347 | 0.00 → 0.01 |
| carbonate_curve | 1231 → 564 | 0.46 → 0.58 |
| crystal_violet | 1050 → 506 | 0.74 → 0.74 |
| yield | 3386 → 1941 | 1.83 → 1.80 |
| seed | 668 → 398 | 0.00 → 0.00 |
| specific_heat | 798 → 512 | 0.10 → 0.23 |
| iodide_electrolysis | 626 → 408 | 0.00 → 0.00 |
| prepare | 1627 → 1077 | 0.01 → 0.01 |
| peroxide | 798 → 540 | 0.07 → 0.17 |
| solution_heat | 2082 → 1415 | 0.09 → 0.09 |
| hydrate | 4718 → 3379 | 0.11 → 0.16 |
| antacid | 1370 → 1040 | 0.73 → 0.73 |
| quota | 3129 → 2365 | 0.21 → 0.21 |
| separate | 1300 → 984 | 7.58 → 7.58 |
| standard | 1006 → 776 | 1.07 → 1.07 |
| copper_cycle | 4692 → 3752 | 3.23 → 3.31 (its funnel's water, a filtration's: as before) |
| molar_volume | 990 → 809 | 0.04 → 0.04 |
| ammine | 5400 → 4494 | 23.71 → 23.71 |
| carbonate | 2993 → 2518 | 0.12 → 0.13 |
| mixtures | 345 → 294 | 0.14 → 0.29 |
| demo | 6441 → 5556 | 0.77 → 0.71 |
| bell_jar | 1197 → 1197 | 4.24 → 4.24 |

Forms tried and set aside (the same survey):
- **Every gas at 0.06, no exemption** (`rule_a.json`, an earlier form): bell_jar 4.24 → 10.46; charles 9.22 → 10.45; rates
  0.74 → 1.05; demo 0.77 → 1.09.
- **The pump exemption alone**: bell_jar held, but rates, iodine_clock, crystal_violet, demo and charles read worse,
  every one by its steam.
- **The vapour rule alone** (no pump exemption): bell_jar 10.86.
- **The pump's sweep integrated exactly over the step** (in place of the exemption): bell_jar 4.24 → 4.99.

**The sessions' records** (`chem_tool bench SESSION --check`), made again because every reading stayed within its
instrument's resolution:
- demo: 895 readings moved, the most by 0.13 of a resolution: the flask at 418.467 C → 418.480 C after the
  malachite's heating; the beaker's water 26.6794 g → 26.6789 g.
- pressure: 334 readings moved, the most by 0.83 of one: the flask's water from its first boil, 8 mg less
  (94.0042 g → 93.9958 g), and the warnings' times by up to 0.4 s of 1796 s.

## 4. Tests

`native/tests/game/test_guided.cpp`:
- malachite fizzing in an open flask: 43 steps, against 81 with every gas held to a fiftieth; malachite and
  temperature within a balance's half-resolution and a thermometer's of short steps;
- a cuvette warming in its holder: the same 23 steps and the same reading whatever share the other gases are given.
  Without the vapour rule it took 18 steps and read 0.03 K warmer;
- an empty bell jar pumped down: the same lab, digest for digest, as with every gas at `share`.

`native/tests/game/test_journal.cpp`: the guide's limits set with a gas's share are journalled with it (the
`guide` record's new optional `gas`) and replay to every record (D5).

`chem_tool pace ID --converge gN`: the gas's share alone, in fiftieths (`g1` as until this stage).

## Phases

| Phase | Topic | Status |
|---|---|---|
| 195.1 | The gas share as a limit of its own (`GuideLimits::gas`, `g` scales); the survey at g3, g10 | Done |
| 195.2 | The pump exemption; the vapour rule; the survey of the rule as built | Done |
| 195.3 | Tests; the journal's record; the schema; the full suite (release: 1710 of 1710 once the two records were made again); the sanitizers' chem_tests (518 of 518, the long entries among them) | Done |
| 195.4 | The user's approval of the behaviour change and sign-off | Done: "Approved, land 195 and proceed" (2026-12-05) |

## Open

- bell_jar: the pump's sweep and the jar's evaporation solved together would let the jar's gas go loose. Its 4.24
  resolutions (the beaker's nitrogen) are as before this stage.
- A vapour over its liquid is held as before: the mouth's exchange of a vapour solved with the liquid's evaporation
  and its heat (heat in enthalpy form, T-CORE-9) would free it.
