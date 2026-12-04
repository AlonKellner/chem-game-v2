# TDD 175: A rated reaction, by what its step held (Stage 175)

GAME_SPEC §3 (The step's length), §7 (A rate read at both ends of its step), §18 P1. The redesign's T-CORE-7 and
T-CORE-15, each a first part (`docs/roadmap/REDESIGN.md`); R-CORE-1. **Behaviour changes**: a scene with a rated
reaction takes fewer steps and its rates are second-order in the step; the demo's record moves, one reading by 1.07
of its resolution (§5); P1 is restated for a direction with no more left than its slack.

## 1. Why

Stage 173's table (`docs/TDD_173_CONVERGED_AT_100X.md`) said the guide's 2 % of an amount, loosened tenfold, costs
nothing in 22 experiments and is what keeps 28. In most of the 22 the species that held the step stood in a cell
with a rated reaction: a copper ion growing from none as its oxide dissolves, a sulfate as a clock reaction runs.
The guide held every amount of such a cell to a fiftieth "because a rate is taken as the cell stood when the step
began" (Stage 117). But each rated law integrates its own species over the step (a solid's cube root, an order's
exponential): what it takes as the step began is the rest, its **driver**, and that is what a long step misjudges.
An amount moving by a fiftieth says little of it: the oxide's copper ion grows a hundredfold while the flux that
dissolves the oxide moves by a part in a thousand.

## 2. What changed

- **The driver** (`Simulation::rate_driver`): of a rated reaction in a cell, by its law as `react()` reads it: a
  solution's and a gas's `k'` with the other orders, the activities and the affinity's factor (backwards, the rate
  itself: nothing of it is integrated); the first-order law's `k f(A)`; a surface's flux through its two steps in
  series; and its nuclei a second.
- **Read at both ends** (`react()`, `Simulation::close_rates`): a reaction that took what its rate asked (not cut at
  its affinity's end, in the activity model's range, or by what the cell held) has its driver read as it is taken
  and again as the step ends, after the settling and the overflow.
- **The trapezoid** (`close_rates`): half the driver's change, of what the step asked, goes to the reaction's
  remainder (state already: saved, digested), for the next step to take. A driver that turned counts as nought, one
  past threefold as threefold. What is carried against the direction takes from what the next step asks, to
  nothing at most (`react()`: until now a remainder against the direction was dropped; it was under a quantum).
- **The guide** (`guide_after`, `GuideLimits::rate` 0.02, `measured` 0.1): where every rated reaction of a cell took
  what its rate asked, each driver may change by `rate` of itself over the step, counted by how much of the cell
  the step's extent was (in full where it moved 2 % of one of the reaction's species or more), its nuclei alike by
  how many the step's were of the particles there; what is condensed in the cell may then change by `measured`, a
  tenth; and the gases those reactions make or take are no longer held of themselves on their account (Stage
  166's rule for a rated gas: the driver reads them). A cell where a reaction was held short keeps the fiftieth of
  everything, as before. `rate` 0: no rate is read, no trapezoid, every amount as until this stage
  (`LAB_GUIDE_RATE=0`; `--converge r0`).
- **The refill rule's floor** (`Lab::Impl::guided_step`): Stage 125 shortens a step where a rated reaction asked
  more than twice what its cell held, by what it took against what it asked; Stage 132, only where it took
  something. Now only where it took what the guide counts, 1000 quanta. The precipitate's oxide, for which the rule
  was made, takes 1e6 to 1e8 quanta a step (copper_cycle, precipitate: every one of 1,200 such steps); a dried
  cake's last film, asking a million and taking three as the air's damp refilled it, held 28,691 steps of alum's
  play and 55,953 of the ammine's at 1/240 s (all but 54 of them under 1000 quanta, seven in ten under ten).
- **P1** (`check_P1`): a direction with no more than the slack left to go by is spent (§4).
- **The tutorial of alum**: "about 20 mL poured" asks the beaker's water under 24 g, for 22 (§6).

## 3. What was tried, and what it showed

1. **The driver's change alone, no trapezoid, the cell's other amounts at a half.** 12 experiments' points from
   20,990 steps to 13,107 and every reading as it was but one: the blue salt dissolving (solution_heat) went from
   0.8 of a resolution to 1.8, a rate taken as the step began being first-order whatever holds the step. Halving
   `rate` gave 1.2.
2. **The trapezoid.** solution_heat 0.09 of a resolution, in fewer steps than main. Loosening `rate` to 0.05 and
   0.1 then changed no reading of those 12 and took 6 and 8 % fewer steps: the driver is seldom what holds a step
   once it is measured. It stays at 0.02.
3. **Near its balance** a reaction's driver is a small difference and changes by all of itself at every step, with
   an extent of nothing: a jar of hydrate crystals held its step so. Hence the weight by the step's extent.
4. **The refill rule on quanta.** With the first form the play of alum took 37,000 steps of its points for main's
   14,600: its course had changed by a few quanta in a dried cake, and Stage 125's rule held it at 1/240 s. The
   same rule held the ammine's crucible so on main. Hence the floor.
5. **Without the trapezoid, on every experiment** (the last form but for it): 136,478 steps for the trapezoid's
   140,275, and 20 experiments with a point beyond a resolution for its 19 (solution_heat again).

## 4. P1, restated

With the floor the play of alum reached, at a checked step, its sample dish as 31 µL of a film at 19.995 mol/kg:
the edge of the activity model's range (20). There every reaction that would strengthen the solution stands with an
affinity the edge holds (bisulfate's dissociation 22 kJ/mol, water's vaporisation 4): a balance its affinities do
not show, which P1 passes where the room left within the range is within its slack. Aluminium hydroxide's
dissolution had 13 quanta of hydrogen ion to go by, four of extent: the check asked the direction spent after four
quanta, found one quantum of the ion left with an affinity still (1.5 kJ/mol), and named it. Twelve quanta of the
ion, or fifteen, and the probe would have had nothing to read and passed. The cell is reproduced alone
(`test_invariants.cpp`): built and settled, it fails P1 on main.

Restated: a direction with no more than N quanta of extent left to go by is spent, whatever its affinity (N the
slack P1 has had since Stage 19, the table's species + 1). The test holds the dish at its balance, and three
thousand slacks of acid moved out of its bisulfate named.

## 5. What moved

### Every experiment (Stage 173's measure, `tools/converge_survey.py`; main at 138c10aea against this stage)

Ten seconds from each of 1,961 points, at the 100x step's cap, against short steps and their spread. All 72
complete. Steps over all points: 163,978 to 140,275 (on this stage's own plays with no rate measured, `r0`:
151,158). Experiments with a point beyond one resolution: 20 to 19 (gravimetric leaves; none joins); points beyond:
298 to 299. Those that moved by a tenth of their steps, or by half a resolution:

| Experiment | Steps, all its points | Its worst point | Farthest reading (resolutions) | Points beyond one |
|---|---|---|---|---|
| activity_series | 1699 to 1348 | 491 to 489 | 0.01 to 0.05 | 0 to 0 of 9 |
| alum | 14625 to 12906 | 2400 to 2400 | 13.36 to 11.47 | 182 to 191 of 321 |
| ammine | 20048 to 8519 | 2397 to 797 | 23.15 to 18.14 | 60 to 52 of 89 |
| antacid | 1886 to 1468 | 291 to 226 | 0.30 to 0.73 | 0 to 0 of 75 |
| buffer | 986 to 598 | 439 to 245 | 0.00 to 0.00 | 0 to 0 of 11 |
| freezing_point | 2421 to 3000 | 430 to 468 | 11.62 to 2.10 | 13 to 14 of 24 |
| gravimetric | 5853 to 5853 | 261 to 261 | 4.23 to 0.69 | 2 to 0 of 78 |
| heating_curve | 2222 to 1892 | 583 to 583 | 10.69 to 1.88 | 3 to 3 of 23 |
| iodine_clock | 1135 to 471 | 130 to 34 | 0.74 to 0.74 | 0 to 0 of 22 |
| magnesium_oxide | 13416 to 13426 | 2165 to 2160 | 4.94 to 2.69 | 2 to 2 of 62 |
| precipitate | 936 to 672 | 179 to 82 | 0.09 to 0.32 | 0 to 0 of 52 |
| prepare | 2350 to 1627 | 508 to 289 | 0.01 to 0.01 | 0 to 0 of 9 |
| rate | 1427 to 566 | 132 to 32 | 4.16 to 5.07 | 3 to 4 of 35 |
| rates | 2379 to 792 | 237 to 50 | 0.74 to 0.74 | 0 to 0 of 35 |
| separate | 1757 to 1300 | 289 to 289 | 8.27 to 7.58 | 3 to 3 of 11 |
| solubility | 3066 to 1560 | 290 to 94 | 0.28 to 0.36 | 0 to 0 of 82 |
| solution_heat | 2785 to 2082 | 284 to 257 | 0.84 to 0.09 | 0 to 0 of 11 |
| standard | 1769 to 1006 | 523 to 288 | 1.07 to 1.07 | 2 to 2 of 9 |
| standardise | 619 to 316 | 203 to 45 | 0.39 to 0.30 | 0 to 0 of 22 |
| thermometer | 332 to 332 | 118 to 118 | 3.94 to 4.54 | 2 to 2 of 6 |
| yield | 3846 to 3397 | 333 to 340 | 1.86 to 1.83 | 3 to 3 of 16 |

Two take more steps or read farther: **freezing_point** a quarter more steps (its ice's freezing, where it is not
held, is now measured) for a fifth of its error; **rate** 0.9 of a resolution farther at one point (a beaker
warming over a burner, 60.5 C for 60.0, its steps a quarter of what they were: the temperature's own limit, not a
rate's). A pH or a conductivity of a vessel with under a millilitre of liquid is no longer compared (a cake's last
film went through thousands of µS/cm as it dried: the ammine's 364 "resolutions").

### The sessions against main's records (`chem_tool bench SESSION --check RECORD`)

- **pressure**: digest for digest, as it was.
- **demo**: 947 readings moved, **one beyond its resolution**: the flask's pentahydrate as its crystallising ends
  (command 19), 9.5745 g to 9.5637 (1.07 of the balance's 0.01 g); next the flask's temperature as the malachite's
  decomposing ends (command 4), 418.54 C to 418.47 (0.76). 12,903 steps for 13,709.

  Against runs near converged (every limit a tenth and a thirtieth: `LAB_GUIDE_SCALE`):

  | | the crystals, g | the flask at command 4, C |
  |---|---|---|
  | main, limits x0.03 | 9.5722 | 418.561 |
  | this stage, limits x0.03 | 9.5719 | 418.525 |
  | main, as built (the record) | 9.5745 | 418.543 |
  | this stage, as built | 9.5637 | 418.467 |
  | this stage, no rate measured (`LAB_GUIDE_RATE=0`) | 9.5754 | 418.54 |
  | this stage, limits x0.3 | 9.5698 | 418.524 |

  So here this stage stands farther from the converged reading than main did (0.85 of a resolution for 0.23; 0.6
  for 0.2), within one. The crystals come out of a nucleation's burst and a slow growth after it; what the
  trapezoid changes is the growth in the burst, which sets how many crystals there are. The whole session's
  farthest reading from the converged run is 1.54 of a resolution on main (the condenser's temperature) and 1.56
  here (the beaker's water).

### The tests

- `test_displacement.cpp`, copper hydroxide blackening: its check that 1/240 and 1/480 s agree to 0.05 is restated
  (GAME_SPEC §7): 1/480 and 1/960 s within 0.02, 1/240 within 0.1 of them at the ramp's steepest, and at a minute
  1/120 and 1/480 s within 0.002. On main the two agreed to 0.002 without having converged (0.751, 0.749, 0.727,
  0.708 at 1/240 to 1/1920 s); here 0.766, 0.688, 0.697, 0.691.
- `test_guided.cpp`: Stage 166's case of magnesium in acid holds with no rate measured (its premise: the gas held
  of itself where a rated reaction makes it); two new: copper oxide in stirred acid, 15 steps of ten seconds for 70,
  the oxide left to the microgram of the 70's and of short steps'; the blue salt dissolving, 131 steps for 284,
  0.0002 g from short steps where the 284 stood 0.010 g.
- `test_invariants.cpp`: the dish (§4).
- `lab_tests.alum_lab.5` (alum followed freely): §6.
- The records: `lab_tests.demo_record.1` and the entries that read its fixture, `pace_freezing_point` (its steps a
  fifth over the record).

### The pace

`tools/pace_survey.py`, three surveys, and `data/pace.json` made again from them (each experiment's steps the same
in all three). At 100x or more at the 100x cap with the steps on their own thread: 51, 48 and 50 of 72 (Stage
168's three: 43, 48 and 48; the machine loaded by other sessions in both).

## 6. Alum's pour

"About 20 mL poured" held the beaker's water under 22 g after the pour. What 20 mL of the beaker's slurry carries
of water depends on how fine its crystals came (the pour takes the suspended ones with it), and that is a
nucleation's outcome: the beaker's water after the pour, by the play:

| | strict (the pace's play) | free (the test's) |
|---|---|---|
| main's guide | 21.10 g | 21.22 g |
| main's guide, limits a tenth | 16.68 g | |
| this stage | 17.44 g | 22.40 g |
| this stage, limits a tenth | 17.99 g | |

The check stood 0.8 g inside a quantity main's own plays put anywhere over 4.4 g. It asks under 24 g now (the
beaker holds 41 to 45 g before the pour).

## Phases

| Phase | Topic | Status |
|---|---|---|
| 175.1 | The driver measured; the first survey; solution_heat | Done |
| 175.2 | The trapezoid; the weight by the extent; the gases of a measured cell | Done |
| 175.3 | The refill rule's floor; alum's dish and P1 | Done |
| 175.4 | The surveys with and without the trapezoid; the sessions against near-converged runs; the tests | Done |
| 175.5 | The user's approval of the change ("Approved, re-record 175 and proceed", 2026-12-04); the records made again (the demo's, the pace's) | Done |
| 175.6 | The gate; the pre-land; the sanitizer build (538 of 538 of the kernel's, the guide's and the convergence cases); the user's sign-off | Done: "Approved, land 175 and proceed" (2026-12-04) |

## Open

- **A nucleation's burst** sets how many crystals a scene has, and every later reading of them: first-order in the
  step still (a nucleus is a count, not corrected), and what the demo's crystals and alum's slurry show. It wants
  the burst's own measure (the count a step makes against the count there) held tighter, or the nuclei integrated
  with the growth.
- **A gas over a cake or a jar of crystals** (steam at a hydrate's dissociation pressure) still holds steps: a fast
  relaxation of little capacity, the exchange solved with the cell's capacity for the gas (Stage 166's Open).
- **A cell the closure moves gas through** counts as read (molar_volume's flask under its syringe): the closure
  reads its pressure, not its solution.
- freezing_point is under 100x again by its steps (3000 of its points for 2421), for a reading five times nearer.
- The points off as built that no rate holds (Stage 173's heads: an outlet's flow, a phase change in the heat
  solve, a gas's vessel warming).
