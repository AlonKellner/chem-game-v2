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
- `chem_tool converge`, every case guided against 1/120 s: CONVERGE.
- The goldens: every experiment's strict run against its record (`make remote ... verify {item} --check`), and
  bell_jar's pace record.

## 4. Records

RECORDS.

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
| P3 | The test; converge; the goldens | in progress |
| P4 | Records: bell_jar's pace, times | waiting |
| P5 | The user's look and sign-off | waiting |
