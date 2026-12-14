# TDD 463: a rated reaction through a solution's own balance

GAME_SPEC §7 "Through a solution's own balance"; §3, the guide; R-CORE-1 (pace). After Stage 450 (the held rule's
quarter bound), alum's slowest stretch: its second ethanol wash.

## 1. What held alum's wash at the guide's least

After Stage 450 alum's worst sample was the second wash (steps 17 and 18): 2,397 steps a sample of ten lab seconds,
0.8x at 100x's cap, every step at 1/240 s (GUIDE_LEAST), the reasons "crucible potassium_ion 1533; hydrogen_ion 753;
sulfate_ion 110". The guide trace (`CHEM_GUIDE_TRACE=1`, `chem_tool pace alum -v --part 0`) showed the held rule
(Stage 125) cutting every step:

| t (s) | h (s) | potassium_sulfate_crystallization in the crucible |
|---|---|---|
| 1862.97 | 1/240 | took 2,250,351 of 3,952,123 asked |
| 1864.63 | 1/240 | took 178,963 of 504,917 |
| 1866.30 | 1/240 | took 115,825 of 359,218 |
| 1869.63 | 1/240 | took 69,988 of 248,869 |
| 1896.90 | 1/120, 1/60, 1/30 | took 997, 996, 993 (asked in proportion to the step) |

The crucible at 1,865 s: 146 mmol of water, 241 of ethanol, 0.76 of potassium ion, 0.17 of hydrogen ion, 0.96 of
hydrogen sulfate, **0.00015 of sulfate**, 0.38 of potassium sulfate's crystals. The crystals took the free sulfate
each step (asking three times it), and the fast equilibrium HSO₄⁻ ⇌ H⁺ + SO₄²⁻ made it again from the hydrogen
sulfate, 6,000 times as much, before the next step. So the salt grew by the free sulfate a step: what it took was the
same at every step's length (the last row), its growth a second in inverse proportion to the step. The held rule,
whose step would have to be a third of 1/240 s for the asking to fit, held the guide at its least for about 30 lab
seconds, half of alum's steps at 100x.

The same pattern elsewhere: water freezing on a trace of liquid that a vapour's condensation refills (the room's dew
on cold glass in torricelli, heating_curve, freezing_point).

## 2. The rule

`Simulation::buffered_take` (src/sim.cpp), called in `react()` after a rated reaction's take was held short of what
its rate asked (by what the cell held of a species, or by its affinity's end):

- For each species the reaction consumes, where the step asked more of it than the cell held as the step began,
  and each fast equilibrium that makes it **with no gas and no solid** (a solution's own balance: its speciation),
  from a store larger than the species itself:
- the combined reaction `a·rated + b·fast`, the species gone from it (a, b the least whole numbers that cancel it):
  `2 K⁺ + HSO₄⁻ → K₂SO₄ + H⁺`. Its affinity is the rated reaction's while the equilibrium stands at its balance;
- taken to the first of its own affinity's end (`reach`, the same probe as every rated take), what the cell holds
  of its reactants (and of the fast reaction's own, which goes first), and the rest of the rate's asking;
- as **one transform** of the combined reaction (built by `Reaction::make`, balanced as a sum of balanced ones).
  Invariant T1 holds each ledger transform to its own affinity: as two transforms, the fast one ran against its own
  (ammine, heating_curve failed T1 in the first version). The extents are counted as the parts': the rated
  reaction's tally and flow, the equilibrium's flow;
- the held record (`Simulation::held()`) takes what it took; a reaction that took all it asked is no longer held.
  The cell's solve then takes the equilibrium to its balance again.

**Why no gas or solid.** The first version took any fast equilibrium. Torricelli (38 resolutions), heating_curve
(20) and freezing_point (14) moved beyond their resolutions: water freezing through water's vaporisation, the
cell's steam deposited as ice through a film of a few nanomoles. A phase change goes through a surface (the film is a
liquid's trace, Stage 256's), not at once in the solution, and cutting their steps (a debug factor on every guided
step, ½, ⅓, ¼) moved torricelli's readings non-monotonically, the kernel's old and new alike (mercury 634.17, 638.13,
636.58, 634.53 g): no evidence the new was the step's limit there. With the rule held to a solution's speciation
the three are as they were, digest for digest.

## 3. Tests

- `test_alum.cpp`: "a crystal grows from a solution whose ion a fast balance keeps" (Stage 463): the crucible at
  1,865 s (as fine crystals, 1e15), two lab seconds at 1/240 s and at 1/6 s steps: 342.79 and 342.97 µmol of
  potassium sulfate grown (within 10 %; 0.05 %), the long steps' more than thirteen times the free sulfate (159 nmol):
  what a take of the species alone could not give (it gave at most the free sulfate a step).
- `test_displacement.cpp`, copper's hydroxo complexes (Stage 92): in water alone, copper hydroxide's blackening at
  90 C for five minutes came to 0.0526 (the train's CI gate, run 49333949323) against a bound of 0.05. The steps
  converge on 0.068 (main: 0.0389 at 1/60 s, 0.0625 at 1/240 s, 0.0682 at 1/960 s; 463: 0.0526, 0.0625, 0.0682): the
  bound was met only by 1/60 s's lag, a step's copper taken a step at a time where the complexes' balance gives it
  again. The bound is now 0.1, "hardly: a tenth"; the cold one (< 0.05) stays.
- The goldens: every experiment's strict run against its record (`make remote ... verify {item} --check`), and
  alum's pace record.

## 4. Records (approved by the user, 2026-12-14)

alum moved beyond its readings' resolutions (1,524 readings moved), approved; copper_cycle within (531 readings, the
most 6.6e-5 of a resolution); every other experiment digest for digest.

| alum's reading | recorded | now | resolutions |
|---|---|---|---|
| step 17 (washed again): crucible pH | 1.280 | 0.882 | 39.9 |
| step 18 (run through): crucible pH | −0.324 | −0.339 | 1.5 |
| steps 20–25: bath water, g | 422.146 | 422.489 | 34.3 |
| steps 20–25: bath ice, g | 37.988 | 37.645 | 34.2 |
| step 15 (washed): crucible conductivity, µS/cm | 4,744 | 4,922 | 7.2 |
| step 29: the report's alum collected (truth), g | 7.0054 | 7.0279 | 2.25 |
| step 21 (weighed): crucible potassium alum, g | 6.7363 | 6.7499 | 1.36 |
| step 21: crucible potassium sulfate, g | 0.1071 | 0.1160 | 0.89 |
| warnings 1, 2: s | 16,480.5, 16,550.5 | 16,498.5, 16,568.3 | 18 |

The mid-wash pH is a snapshot: the salt now grows at its rate, giving its hydrogen ion as it goes, and a step later
the two agree within 1.5 resolutions. The bath's 0.34 g is its ice's melting over a run 18 s longer. The product, the
alum collected, is 0.3 % more.

`data/times.json`: alum's screen time 1,811.0 → 1,812.2 s.

**On the train, merged with Stage 316 (flocs).** The train left 463 out: on the build merged with main, alum's
record moved beyond its resolutions of both sides' (1,594 readings against main's record; warning 1 at 16,377 →
16,514 s, 137 resolutions; the bath's ice 39.98 → 37.35 g, the most, 263: the ice's melting over a run 137 s
longer). Approved by the user (2026-12-14), the records made again on the merged build; copper_cycle within (the
most 1.9e-5 of a resolution).

### Pace (100x, alum's parts, `make records`)

| part | steps before | after | most in a sample, before | after |
|---|---|---|---|---|
| 0 | 7,651 | 2,768 | 2,397 | 421 |
| 1 | 1,428 | 607 | 278 | 12 |
| 2 | 1,004 | 663 | 16 | 10 |
| 3 | 2,269 | 2,332 | 439 | 440 |

## 5. Open

- **Gas and solid balances.** A vapour condensing to a film a rated freezing uses up still grows the ice by the
  film a step. Whether frost should deposit through the cell's vapour at the freezing's rate, or by the vapour's
  transport, wants its own stage, with a step-limit study the hand's gestures do not disturb.
- **A probe a held reaction.** `buffered_take` is asked after every take held short; it builds a probe only where a
  solution's balance makes a species the step asked more of than there was (585 probes in alum's first part, 273k
  calls of a few comparisons each).

## Phases

| Phase | What | State |
|---|---|---|
| P1 | The wash's trace: the held rule, the buffer (HSO₄⁻ 6,000 times SO₄²⁻) | done |
| P2 | `buffered_take`: one combined transform, T1; held to a solution's own balances | done |
| P3 | The test: the same growth at 1/240 s and 1/6 s | done |
| P4 | Records: alum beyond (approved), copper_cycle within; pace parts, times | done |
| P5 | The user's look and sign-off (2026-12-14); the train's fix: displacement's bound | done |
