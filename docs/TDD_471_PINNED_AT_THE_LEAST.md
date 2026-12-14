# TDD 471: the pinned note at the least step

GAME_SPEC §3, the guide ("a cell so foretold may be warmed"); R-CORE-1 (pace). After Stage 450, bell_jar's slowest
stretch: the jar's gas over the boiling beaker, held at the guide's least for fifteen seconds.

## 1. What held bell_jar at the least

`CHEM_GUIDE_TRACE=1 chem_tool pace bell_jar -v`, its part 3 (the beaker boils under the jar pumped down): from 20 s
to 36 s, some 3,000 steps of 1/240 s, every one held by the jar's own cell (its gas, a few millimoles):

- 2,302 by the pinned note (`note −3`, Stage 178): a foretold cell may be warmed, in the heat solve's own account, by
  `GUIDE_PINNED` (0.025) of its driving difference a step;
- 744 by the hidden heat (the steam's condensing on the jar's wall, which the jar's fast equilibria hide).

The jar's gas is 0.23 J/K; the steam condenses on its wall at 31 W, 0.13 J a step of 1/240 s against the hidden
heat's floor of 0.1 J. The pinned note is `foretold · |heat| / capacity` over the largest of the hidden kelvin,
`pinned · drive` and `hidden_joules / capacity`: the heat a step brings over what the cell may take. It grows with
the step, and at the least, 1/240 s, it stood at 1.29. No step the lab allows met it, and the guide held the floor
until the steam stopped.

## 2. The rule

The pinned note is the share of its limit a step of `step_seconds_` used. Where it would pass 1 even at the lab's
least step (`STEP_TICKS / 4`), no step from the least up is there to take: the note holds nothing, and the cell's
other limits (its hidden heat, its species, its gas) hold the step as they do any cell's. A note that would be met
by a step at or over the least is noted as before.

```
pinned_share = foretold · |heat| / C / max(HIDDEN, pinned · drive, hidden_joules / C)
noted only where pinned_share · least ≤ step
```

The note was calibrated on the demo's condenser (TDD 178 §3.5): its cell met the note at steps well above the least,
and holds as it did (converge, §3).

Measured on bell_jar, three ways (pace, 100x):

| Rule | Steps | Readings against the record |
|---|---|---|
| As until now | 3,721 | (the record) |
| The pinned note off for every cell | 1,323 | within (most 0.58 of a resolution) |
| This stage: off where the least cannot meet it | 2,085 | within (most 0.37) |

Off for every cell moved demo's converge from 3.22 to 61.1 resolutions (its beaker 32.66 C against 38.77): the
note is what holds the condenser. This stage keeps it there.

## 3. Tests

- `test_guided.cpp`: "a cell the heat solve foretells holds no step it could not meet at the least" (Stage 471):
  bell_jar's bench, the beaker stood under the jar, shut and pumped down, forty seconds: 3,071 steps (4,707 until
  now), the beaker 28.078 C and 29.4071 g of water against 28.075 C and 29.4070 g at short steps (6,435 steps).
- `chem_tool converge`, every case guided against 1/120 s, on the runners: each the same as before this stage (demo
  3.22 resolutions, its beaker 38.45 C against 38.77; freezing_point 2, syringes 2.02, heating_curve 0.898,
  lechatelier 0.707, seed 0.451, sides 0.387, hydrogen_volume 0.3, iodine_clock 0.241, solution_heat 0.186, rate
  0.12). The condenser's cell meets the note at steps over the least, and keeps it.
- The goldens: every experiment's strict run against its record (`make remote ... verify {item} --check`), and
  bell_jar's pace record.

## 4. Records

Every experiment's strict run against its golden record: the same, digest for digest, but bell_jar's, whose readings
moved within their resolutions (24 readings; the most, 0.373):

| Reading (step 3, after the boil) | Recorded | Now | Resolutions |
|---|---|---|---|
| beaker µS/cm | 0.07680 | 0.07666 | 0.373 |
| beaker pH | 6.8420 | 6.8437 | 0.164 |
| jar µS/cm | 0.08085 | 0.08090 | 0.125 |
| beaker °C | 29.633 | 29.642 | 0.093 |
| beaker water g | 29.4925 | 29.4931 | 0.054 |
| jar water g | 0.14338 | 0.14291 | 0.047 |
| jar pH | 6.8007 | 6.8003 | 0.041 |
| (17 more, each under 0.01) | | | |

Its record made again (`make records`, on main with Stage 463 merged: bell_jar's alone moved). Its pace record
(`data/pace.json`) stays: its three samples fall outside the held stretch (626 steps, at most 381 a sample, the
beaker's nitrogen, §5); the stretch is in the full run (`chem_tool pace bell_jar -v`, 3,721 → 2,085 steps). No part of
bell_jar is in `bench/verify/parts.json`, and no time in `data/times.json` moved.

## 5. Open

- The hidden heat's floor (0.1 J) holds the jar too (744 of its steps): a gas of 0.23 J/K misjudged by 0.4 K reaches
  nothing (GAME_SPEC §3, "a cell that holds almost nothing"); the same reading may lift it. Not this stage.
- The beaker's nitrogen in part 3 (381 steps a sample): steam flushes it from the beaker's headspace, a gas held to
  its share (GUIDE_SHARE) in a pumped vessel.

## Phases

| Phase | What | State |
|---|---|---|
| P1 | bell_jar's trace: the jar's pinned and hidden notes at the least | done |
| P2 | The pinned note holds nothing where the least cannot meet it | done |
| P3 | The test; converge; the goldens | done |
| P4 | Records: bell_jar's golden record (within); its pace and times unmoved | done |
| P5 | The user's look and sign-off (2026-12-14) | done |
