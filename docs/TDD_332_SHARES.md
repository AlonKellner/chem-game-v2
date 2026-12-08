# TDD 332: each reason's share (T-KNOB-4 part 1)

The shadow lab (Stages 300–302) sets an experiment's real lab beside its ideal one. The roadmap's R-KNOB-5 asks for
more: how much of the difference each reason makes, measured. This stage measures that ahead for every experiment,
keeps it in `data/shares.json`, and shows it on each experiment's trust page and in its lab report.

The user's choices (2026-12-08):

- **Shapley shares**: each reason's share is its average effect over every order the reasons are turned off in. The
  shares add up to the whole, and what two reasons do together is split between them.
- **Every experiment**: each against the `textbook` preset, and the pair experiments against their own pair's knobs.
  A knob that stops a tutorial from playing is that experiment's subject. What is left with every reason off is
  "the method's own".
- **Recorded ahead, shown in the game**: in `data/shares.json`, on the trust page and in the report's Discussion. The
  shares are not measured live.
- **"34 now, answers next"**: only 34 of the 77 tutorials have a report item that can be measured. Such an item either
  works the answer out from the student's own entries, or reads a value the lab moves. Most of the other 43 are
  qualitative. About 20 are quantitative, but their student types the answer: `calorimeter`, `titration` and
  `solution_heat` have no report, and `freezing_point` and `boiling_point` compare a typed value with a constant. A
  next stage writes worked answers into those tutorials, and `make shares-record ID=...` then measures them.

**Nothing in the simulation changes.** Every digest, golden record and session is as it was.

## 1. What it adds

- **What is measured.** The report items it measures are numbers (a unit, not a choice) that read the real lab alone.
  For each one, `f(S)` is its value with the knobs of S off:
  - for an item with an answer, the student's error: the answer less the truth;
  - for an item without one, the truth itself.

  Both come from the strict run's report line, the last line of its golden record.
- **The parts.** The gap is `f(∅) − f(P)`, for P the experiment's reasons. The method's own is `f(P)`. Each reason's
  share is its Shapley value, so the method's own plus the shares equal `f(∅)` (D34).
- **Subjects and untouched reasons.**
  - Where the run with every reason off does not play, each reason is run off alone. A reason that stops the play is
    the experiment's subject (in `freezing_point`, nucleation).
  - A reason whose run alone moves no item by a hundredth of its tolerance is untouched.
  - An item is shown only where something moves it by a hundredth of its tolerance, or where its error is that large.
    Otherwise it shows noise: a weighing by difference matches its truth to 10⁻⁹ g.
- **The budget.**
  - An experiment plays at most 64 combinations (6 players), within some twenty minutes of a runner's CPU, judged
    from its first run.
  - Beyond 6 reasons, the smallest by their effect alone are grouped as "the rest".
  - Where even running each reason alone is too dear (alum, solubility), the players are the catalogue's groups:
    heat, kinetics, mixing and mechanics.
  - A measure made again keeps the players it kept, so another machine's speed does not regroup it.
- **Where it runs.**
  - `chem_tool shares` uses `lab::verify` with a reader that gives the bench its `knobs`.
  - Its runs go on `--jobs` threads. Four threads give the bits one does: `specific_heat` took 3 min on one, 50 s on
    four.
  - `tools/shares.py` (`make shares-record`) spreads the experiments over the runners' shards. Each shard keeps its
    experiment's entry, and the entries are merged here. `tools/remote.py` lets `chem_tool shares --record` through
    by the user's choice: Linux gives the Mac's bits (R-CORE-3).
- **Held.** ctest `shares_drift` plays nothing. It holds each experiment's `f(∅)` to its golden record's report line,
  within a tenth of its gap or a hundredth of its tolerance, whichever is larger, and checks D34. A record moved past
  that wants its shares measured again.
- **Shown.**
  - The trust page's second section, "Where it differs from the textbook, as reality does", gets a table for each
    item: each reason's share, in the item's unit and of the whole, then the method's own. The whole is the error for
    an answer and the difference for a truth. The section headings are as they were (D16).
  - The lab report's Discussion gets the same tables for the experiment the session plays.

## 2. Results

All 85 experiments, measured on the runners (about 1,000 strict runs; the longest shard took 53 min).

| Outcome | How many | Which |
|---|---|---|
| Measured | 24 | antacid, ammine, beer, bell_jar, carbonate_curve, combustion, combustion_ideal, conductivity, dumas, gravimetric, hardness, ksp, manometer, molar_volume, mountain, quota, separate, specific_heat, standardise, sulfate, thermometer_ideal, titration_curve, torricelli, vinegar |
| No reason moves an item by a hundredth of its tolerance | 28 | its items' truths are the lab's own numbers, or a constant the student types (boiling_point, freezing_point, electroplating, rates, solubility, ...) |
| No item of its report is a number of the real lab | 24 | a qualitative report, or none (calorimeter, titration, solution_heat: the next stage) |
| No tutorial | 8 | the scenes and the free lab |
| Unmeasured | 1 | alum: with exchange, nucleation, bubbling, settling, the wall's capacity and the floor's boiling off together, its crystals are not there to tip at step 24 |

What the measures say:

- **combustion**: the enthalpy measured, −241 kJ/mol against the table's −1367, misses by +1126.
  - The burner's losses, its plume and its light, make +625 of that.
  - Its hot exhaust makes +151, and the glass's heat capacity +109.
  - The method's own is −1148 kJ/mol, 84 % of the table. The rest is the steam's latent heat and the wick, as Stage 302 found.
- **specific_heat**: the specific heat is off by +0.039 J/g K.
  - The cup's glass taking heat makes +0.068.
  - The room's losses make −0.043, and evaporation at the mouth −0.020.
  - The method's own is +0.034, 88 %: the formula's own constants and the thermometer's step.
- **manometer**: the flask's pressure over the room's is 5.4 kPa real and 31 kPa ideal. Of the difference, the glass's
  heat capacity takes 15.1 kPa and the room's losses 10.6.
- **molar_volume**: 23.6 L/mol against 24.1 ideal. The glass's heat capacity makes −0.39 and the room's losses −0.11.
- **thermometer_ideal**: the whole 10.7 °C is the thermometer's own heat.
- **beer, conductivity, dumas, gravimetric, hardness, sulfate, titration_curve**: no reason moves the answer, so
  their error is wholly the method's own. Such an error comes from a reading's resolution, an end point read between
  drops, or a constant.
- **Subjects**: the room's losses in ammine, antacid, boyle, dumas and quota, each of which waits for something to cool;
  in gravimetric and sulfate, the room's losses, evaporation and the glass's capacity; nucleation in freezing_point.

## 3. Tests

- `lab_tests` (`test_shares.cpp`):
  - Shapley's closed forms: an additive f, an interaction split evenly, a dummy, efficiency over five players.
  - D34 and its self-test: a share changed, a knob named twice, one unknown, a share short.
  - The file read back; the drift within and beyond; the report line read.
  - `thermometer_ideal` measured end to end: one reason, the whole gap.
  - `freezing_point`: nucleation as its subject, nothing measured.
  - The trust page's and the report's tables.
- ctests `shares_drift`, `shares_self_test` and `remote_self_test` (the runners' exception).
- `test_schema.cpp`: `data/shares.json` against `chem-shares/1`.

## 4. Phases

| Phase | What | State |
|---|---|---|
| 1 | The user's choices: the method, the scope, where it is shown; 34 now | done |
| 2 | GAME_SPEC §13.7 (Each reason's share), §13.20, §18 D34 | done |
| 3 | `lab::shares`, `chem_tool shares`, the tests | done |
| 4 | The trust page, the report's Discussion, the schema, the sources | done |
| 5 | Recorded on the runners, merged; the gate | done |
| 6 | The user's look: signed off (2026-12-08) | done |

## 5. Open

- Worked answers for the quantitative tutorials, so their shares can be measured: the next stage.
- An experiment's shares are its strict run's. A person's own run differs, and its report shows the strict run's.
- alum is unmeasured. One combination of its reasons stops its tutorial, and its strict run, some ten minutes, makes a
  search for which reason it needs too dear for the budget. A subject search over the players' combinations, not only
  over all of them, would find it.
