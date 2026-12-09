# TDD 340: a hand's miss follows what the hand did (Stage 340)

At Stage 321's records, every experiment poured by hand moved beyond its resolution, though 321 changed no pour.

**Behaviour:** a hand's amounts are drawn anew once. From then on, a change to the chemistry or the step no longer
re-draws them.

## 1. The cause

- A pour, tip or transfer by hand misses what was asked by `1 + 0.10 u`, with u drawn from the bench's seed and a key
  (Stage 50, `Lab::Impl::by_hand`, `lab_views.cpp`).
- The key held the world's step count, `world().step()`. Any change that moved the number of steps before a gesture
  drew a new u for it: a faster solve, a new guide rule, a new activity model.
- A record's readings then moved by up to 10 % of every amount poured by hand, apart from what the stage changed.
  321's records showed it, and so did Stage 342's guide rule (ammine's and carbonate_curve's burettes 3 g off).

## 2. The fix

- The key is the lab's own count of amounts drawn by hand, `hands`, which rises by one at each draw
  (`lab_impl.hpp`, `lab_views.cpp`). The same gestures in the same order give the same amounts, however many steps
  the world takes between them.
- A save keeps `hands` (`state_tables.cpp`, `data/schema/chem-save-2.json`; written only once it is not nought, so an
  older save without it loads as before), so a loaded lab draws on where it left off.
- GAME_SPEC §13.1, Readings: "the seed, the hand's count of amounts drawn before it".

## 3. Tests

- `test_balance_lab.cpp`, "a hand's miss follows what the hand did, not the steps the world took (Stage 340)":
  - a wait of 2 s or of 7 s before a tip gives the same amount;
  - a second tip draws its own miss;
  - a save holds `hands`, and a loaded lab goes on to the same digest;
  - a lab that drew nothing writes no `hands`.

## 4. Records

Every hand's amount is drawn anew once. The user approved re-recording them all (2026-12-08):

- **Golden records**, `bench/verify/`: activity_series, alum, ammine, antacid, buffer, calorimeter, carbonate,
  carbonate_curve, combustion_ideal, conductivity, copper_cycle, crystal_violet, gravimetric, hardness, hydrate,
  iodine_clock, ksp, magnesium_oxide, peroxide, prepare, quota, redox_titration, separate, specific_heat, standard,
  standardise, sulfate, thermometer_ideal, titration, titration_curve, vinegar, yield.
- **Pace floors**, `data/pace.json`:
  - alum's parts are recorded again, at 13574, 5100, 4723 and 7684 steps;
  - calorimeter at 100x's cap: 48 → 55 steps, the most in a sample 12 → 19 (its acid's pour drawn anew).
- **Shares**, `data/shares.json` (Stage 332, merged from main after the records): ammine, conductivity, quota,
  specific_heat, standardise and vinegar measured again on the runners (`make shares-record`), as `shares_drift`
  asked of their moved records.
- **After Stage 344 landed** (2026-12-09): 344 had made its 17 tutorials' golden records again with the old draws,
  and git mixed the lines of the two files both stages made (calorimeter, copper_cycle). Main's files were taken whole
  and every record made again on the merged code (the same approval): calorimeter and copper_cycle beyond resolution,
  boyle, siphon, syringes, quota and separate within it; alum's parts [13994, 4860, 4371, 7624] steps; seven
  experiments' shares measured again (ammine, calorimeter, conductivity, copper_cycle, specific_heat, standardise,
  vinegar). Calorimeter's pace holds main's floor (423 steps against 419).
- **Sessions:** unchanged. They read the truth, and their hands are typed amounts.

## 5. Phases

| Phase | What | State |
|---|---|---|
| 1 | `hands` as the key, saved; the test | done |
| 2 | Golden records and pace floors made again (approved) | done |
