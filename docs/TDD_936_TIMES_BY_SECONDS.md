# Stage 936: data/times.json remade whole, and held by its seconds

Watch, 2026-12-23: Stage 800's records remake changed `screen_s` in 94 of 100 experiments (none shorter, the median
11.5 % longer), read first as this Mac's load. It is not: `screen_s` reads no clock, it is the sum of the frame seconds
the pupil asks for (`Pupil::frame`, `native/game/src/verify.cpp`), and two runs of manometer give 17.0 s each. The
cause is Stage 679 (landed 02:52): the person's hand reaches a thing through its panel's booknote, or off the panels
first, so every person run has longer moves. Main's file was not remade, and the check did not ask: `time_compare`
held the minutes alone, and 12.3 and 17.0 s are both "about 1 min". The stale rows then ate the tolerance of the next
stage: Stage 779's `verify_golden.job` failed with "about 12 min, kept 10", the true value on main about 11.

## What

- `lab::time_compare` holds each of the seconds (the screen's and the reading's), not the minutes: the same to the
  file's tenth of a second (0); within a tenth of what is kept (3, kept again by `--times`: `verify_golden` passes and
  says `time ~`); beyond it (1: `TIME MOVED`). Its test holds manometer's 12.3 against 17.0 as beyond.
- `data/times.json` made again whole on the Mac (`make times-record`): `screen_s` moved in 100 of 101 experiments,
  none shorter (median 1.13 of the kept, the most salts_ph 1.53, manometer 1.38, demo 1.36); `reading_s` in none.
  The minutes a player reads moved by one, up, in 34:

  activity_series 7 to 8, beer 6-7, boiling 7-8, boyle 4-5, buffer 5-6, conductivity 5-6, copper_cycle 5-6, demo
  14-15, dumas 28-29, electroplating 13-14, emulsion 9-10, entropy 11-12, extraction 20-21, freezing_ideal 3-4,
  freezing_point 5-6, hardness 9-10, hydrate 5-6, iodine_clock 17-18, job 10-11, kc 3-4, ksp 18-19,
  magnesium_oxide 9-10, rates 25-26, redox_titration 6-7, salts_ph 3-4, sedimentation_equilibrium 3-4,
  sedimentation_velocity 3-4, separate 3-4, solubility 111-112, specific_heat 5-6, spin_law 21-22, sulfate 12-13,
  vacuum 5-6, yield 5-6.
- `census_self_test` pinned capillary's 9.7 s read from the live file (now 10.1): `expected_s` takes a times table,
  and the self-test gives its own row, so a remake does not break it.
- Watch's land guard for rows of experiments a stage does not own is not built: it would refuse true values.

No behaviour of the lab changes and no digest moves; a player sees the minutes above. The stages that carry main's
old file (800, 786, 773, 675) are asked once by the new check when this is on main.

## Checks

- `test_times.cpp` (the rule), `test_play_person.cpp` (its plays as long as the new rows), `census.py --self-test`.

## Phases

| Phase | What | State |
|---|---|---|
| 1 | `time_compare` by seconds; census's own row | done |
| 2 | `data/times.json` made again whole | done |
| 3 | Sign-off (the inbox), land PRIORITY=1 | |
