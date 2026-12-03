# TDD 166: A gas, by who reads it (Stage 166)

GAME_SPEC §3 (The step's length). The redesign's T-CORE-4, the guide's part, its second piece
(`docs/roadmap/REDESIGN.md`; the first was Stage 161's, for what is condensed); R-CORE-1. **Behaviour changes**: an
experiment whose steps were held by a gas no rate read takes fewer of them, and what it reads moves within its
instruments' resolutions (§5).

## 1. What held the steps

After Stage 164 (`tools/pace_survey.py` on main at b131ac006) 38 of 72 experiments were under 100x at the 100x
step's cap with the steps on their thread. An experiment at 100x asks six steps of its ten seconds; these took 80
to 2400. What held them, by the guide's own account of each step (the species whose change was the largest share of
what a step may change):

- **hidden heat** (a phase change's, a reaction's): alum, combustion, heating_curve, dumas, demo, freezing_point,
  activity_series, buffer, and half the steps of every titration (T-CORE-3, T-CORE-9: not this stage);
- **a rated solid or its ion**: ammine, copper_cycle, standard, prepare, quota, rates, solubility (T-CORE-7);
- **a gas**: a draining pipette's or burette's nitrogen, oxygen and steam (titration, vinegar, ksp,
  redox_titration, carbonate_curve, buffer), a syringe's steam and nitrogen (peroxide, molar_volume,
  hydrogen_volume, siphon), a beaker's nitrogen as it warms or is pumped (copper_cycle, bell_jar, specific_heat,
  torricelli), a vessel's carbon dioxide (crystal_violet, carbonate_curve, yield).

The guide holds a species to 2 % of its own amount a step because a rate that reads the amount is taken as the cell
stood when the step began. This stage asks, of each gas so held, what reads it.

## 2. The rule

- **A vessel open to its parent** (rigid, not sealed, with a parent in the step's tree) is made up to its free
  volume at the parent's pressure as every step ends (`Simulation::fill`). How much gas it holds is its volume's,
  no state of its own; its state is what that gas is made of, and that is what its mouth's exchange reads
  (`exchange_gases`: each gas by its fraction, relaxed exactly over any step). So a gas there is held by its
  **fraction of the gas**: the fraction may change by 2 % of itself (the old floor, a millionth of the cell's
  matter or 1000 quanta, taken as a fraction of the gas). The air a draining pipette takes in and the steam that
  keeps that air wet change no fraction.
- **A vessel no mouth exchanges gas with** (`guide_mouthed_`: no open edge of `exchange_gases`' kind touches it: a
  syringe, a stoppered flask, a balloon) is read through its pressure alone, by the closure and a pump. A gas there
  may change by 2 % of **all the gas its cell holds**, a tube's cells as one, and by 2 % of itself only for what
  the cell's own reactions made or took of it in the step (the settling's, a solve's and the rated ones' extents).
- **Of itself, as before**, in every other cell (the room's own air, which every mouth reads; a vessel within a
  sealed one, which has a mouth and no fill), and in any cell where a rated reaction with a gas among its species
  had a rate in the step (`guide_rated_gas_`: its affinity and its orders read that gas).
- `Simulation::GuideLimits::gas_of_whole` (true as built; `Lab::set_guide_limits`' last argument) puts every gas
  back to the share of itself, for a test's or a calibration's comparison.

## 3. What was tried first, and why it was not kept

Three wider forms were built and measured before this one. Each is recorded because its failure says where the
share of itself is doing real work.

1. **Every gas by its share of its cell's whole gas.** crystal_violet's worst ten seconds went from 283 steps to
   12 and bell_jar's from 732 to 120. But `converge`'s case of the iodine clock's water taking the room's carbon
   dioxide went from 0.96 of a resolution to 1.29: the room's own air had become "a vessel" whose steam no longer
   held a step, and that case's 23 steps of half a minute stand at the edge already (below).
2. **In an open vessel, a gas's fraction by 0.02 of the whole** (absolute, not of itself). A gas at 400 parts in a
   million never holds a step then. But a liquid that takes a gas as its mouth brings it drains, within the step,
   the difference the mouth's exchange reads: the exchange gives at most one headspace's worth of the difference a
   step, so over a long step the uptake is understated. The share of itself is what keeps those steps short.
3. **In an open vessel, the gas's own change less what its make-up flow moved** (a tally kept in `fill()`). It
   freed the nitrogen and the oxygen and left the steam: a draining burette's steam grows with its headspace by
   evaporation, not by the make-up flow. The fraction says it in one measure and needs no tally.

## 4. What is still held, and what would free it

- **A liquid taking a gas through a mouth** (crystal_violet's base taking carbon dioxide: 283 steps in ten seconds;
  carbonate_curve; yield's funnel). The exchange is exact for the gas alone and blind to the liquid under it. What
  frees it is the exchange solved with the cell's capacity for the gas, its liquid's equilibrium with it: the same
  form as heat's (T-CORE-9), for matter. `converge`'s iodine_clock case in guided steps stands at 0.96 of a
  resolution on main and here, by this.
- **A vessel within a sealed one** (bell_jar's beaker: 598 of 732 steps): its air leaves to the jar as the pump
  takes the jar down, a few percent of it in a sixtieth of a second. That is a fast change of a real state; it
  wants the pump, the jar and the beaker solved together over the step (the solver's sealed standing).
- **Steam driving a beaker's air out** as it comes to the boil (copper_cycle: 326 steps): the nitrogen's fraction
  does fall by a fiftieth a step there.

## 5. What moved

### The convergence cases

`native/tests/game/test_converge.cpp`, every case as on main to the digit (demo's flask over the burner in guided
steps 0.33 of a resolution, the ice bath 0.75, the iodine clock's water 0.96).

`chem_tool converge` on the stored sessions, guided steps against 1/60 s, main and this stage: syringes 2.05 and
2.05 of a resolution (as it stood: Stage 132's Open), sides 0.755 and 0.755, solution_heat 0.039 and 0.039,
heating_curve 1.57 and 1.57 (as it stood), lechatelier 0.371 and 0.371; hydrogen_volume 0.331 in 1995 steps and
0.365 in 1624.

### The sessions against main's records

`chem_tool bench SESSION --check RECORD`:

- **demo**: every reading within its instrument's resolution; 871 moved, the most by 0.035 of one (the flask's
  pentahydrate at the end of the crystallising, 9.57485 g to 9.57450).
- **pressure**: 277 moved, **two beyond a resolution**, both one reading at two commands: the flask's pressure
  after its thirty seconds of warming stoppered, 36.734 kPa to 36.599 (1.35 of the gauge's 0.1 kPa); its
  temperature there 73.961 C to 73.873 (0.88). Every reading before that command is the record's to five figures,
  and every one after it within 0.66.

That reading is not converged on main either, and where it falls is the step's chance. Main's own build with the
guide's limits scaled (`LAB_GUIDE_SCALE`):

| guide's limits x | 1.2 | 1.0 (the record) | 0.9 | 0.8 | 0.7 | 0.5 | 0.3 | 0.2 | 0.1 | 0.05 |
|---|---|---|---|---|---|---|---|---|---|---|
| flask, C | 74.003 | 73.961 | 73.994 | 73.896 | 73.975 | 73.987 | 73.974 | 74.004 | 74.004 | 74.004 |
| flask, kPa | 36.798 | 36.734 | 36.785 | 36.635 | 36.756 | 36.773 | 36.753 | 36.800 | 36.800 | 36.799 |

So the converged reading is 36.800 kPa; main's record stands 0.66 of a resolution from it, main at 0.8 of its
limits 1.65, this stage 2.01. In those thirty seconds both builds take 23 steps, every one held by the flask's
temperature (0.5 K a step, steps of 2 to 5 s), and they differ in four of them by half a second. What differs
before is the boiling out of the flask's air (its nitrogen's fraction, where it was its amount), which leaves the
flask's readings the record's and something else of the bench a little other. The sealed warming is where a
change that small shows: it wants the temperature's limit looked at for a sealed cell at its boil (Open).

### Every test

`native/tests/game/test_guided.cpp`, three cases: a burette draining thirty seconds into a flask takes 35 steps for
55 with every gas held to itself, and reads within the burette's 0.05 mL (26.907 mL for 26.926); water left open
ten minutes takes the room's carbon dioxide in the same 366 steps to the same pH (what changes a fraction is held
as it was); magnesium in acid, whose rate reads its hydrogen, takes the same steps to the same digest.

The core's tests in the sanitizer build (`make asan-build`, `ctest -R "^chem_tests"`: an invariant's failure
aborts there): 517 of 517.


Release, every ctest entry (1609): all pass but the five that hold the two sessions to their records' digests
(`lab_tests.demo_record.1` and the 40 entries that read its fixture, `lab_tests.record.1`, `lab_tests.tables.1`,
`pressure_session`, `session_record`), which pass with the records made again.

### The pace

`tools/pace_survey.py`, main at b131ac006 and this stage (three surveys). The steps are exact; a speed is the
machine's that minute (this stage's three surveys against main's, over the experiments whose steps did not change:
a median of 1.01, 0.98 and 1.02).

All 72 experiments complete. 38 take a different number of steps somewhere; every experiment's steps together,
243,805 to 239,432. The worst ten seconds at the 100x step's cap:

| Experiment | Steps in its worst ten seconds | All its steps |
|---|---|---|
| hydrogen_volume | 545 to 86 | 5388 to 4910 |
| peroxide | 533 to 188 | 3053 to 1037 |
| ksp | 263 to 117 | 2821 to 2331 |
| molar_volume | 521 to 292 | 1563 to 1105 |
| fizz | 469 to 280 | 1284 to 906 |
| carbonate | 1040 to 641 | 4826 to 4830 |
| titration, titration_curve, vinegar, hardness, conductivity, redox_titration | 163 to 116 | by 40 to 130 fewer (redox_titration 16 more) |
| separate | 264 to 205 | 1822 to 1820 |
| carbonate_curve | 326 to 297 | 1531 to 1513 |

A few take a few more in their worst ten seconds, their steps falling otherwise (yield 304 to 333, charles 12 to
16, quota 687 to 692).

At 100x or more at the 100x cap with the steps on their own thread (0.75 of a frame): 34 of 72 in main's survey;
38, 38 and 39 in this stage's three. `data/pace.json` is made again from the three (Stage 163's rule: each
experiment's steps, the same in all three, and the slowest of its CPU's figures; by those floors, 36).

## Phases

| Phase | Topic | Status |
|---|---|---|
| 166.1 | The survey after Stage 164: what holds each experiment under 100x | Done |
| 166.2 | The rule; its three wider forms tried and measured | Done |
| 166.3 | The spec (§3); `test_guided.cpp`'s three cases; every test (release, and the core's in the sanitizer build); the sessions against their records and a near-converged run; the pace | Done |
| 166.4 | The user's approval of the change; the records made again; the gate; the pre-land; the sign-off | Done: "Approved, re-record, land 166 and proceed" (2026-12-03) |

## Open

- The three kinds of gas still held (§4).
- **A sealed cell warmed at its boil** is not converged at the guide's 0.5 K a step: the pressure session's flask,
  thirty seconds stoppered over a low flame, reads from 36.63 to 36.80 kPa as the guide's limits go from 0.8 to
  0.1 of themselves (§5). No converge case holds it yet.
- A pipette or a burette taking liquid up, and a pour by command: what is condensed in the taker is still held to a
  fiftieth (Stage 161's rule is for an outlet's and an overflow's taker only).
