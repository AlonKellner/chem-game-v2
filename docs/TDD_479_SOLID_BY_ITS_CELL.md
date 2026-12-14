# TDD 479: a solid a rated reaction makes, by its cell

GAME_SPEC §3, the guide ("a rated reaction, by what its step held"); R-CORE-1 (pace). After Stages 463 and 471,
alum's slowest stretch: its crystals heated in the porcelain crucible (part 3, steps 25 to 28).

## 1. What held alum's crucible

`CHEM_GUIDE_TRACE=1 chem_tool pace alum -v --part 3`: steps 25 and 26 (the crucible over the burner) took 201 steps
a sample of ten seconds at 100x, 173 of them held by the crucible's alum (`potassium_alum`), its step 0.0277 s and
the note's share 0.8 at every one. The note is Stage 175's: a rated reaction's driver may change by 2 % of itself a
step, counted by the step's extent as a share of the reaction's species (`weight`, in full at 2 % of one or more).

`alum_dehydration` (KAl(SO4)2·12H2O → KAl(SO4)2·3H2O + 9 H2O) is first order in the alum, `k f(A)` its driver, with
96 kJ/mol over it: as the crucible warms, k grows by a share of itself a step (1.6 % at 0.2 K). The trace of the
weight's terms (a print, taken out):

| t (lab s) | driver (1/s) | extent (quanta) | alum | trihydrate | steam | weight |
|---|---|---|---|---|---|---|
| early | 6.5e-8 → 1.9e-7 | 15 | 2.259e9 | 0 → 15 | 1.18e7 | 0.21 |
| | 2.50e-6 → 2.54e-6 | 153 | 2.259e9 | 7,326 → 7,479 | 1.14e7 | 1.00 |
| | 8.54e-5 → 8.69e-5 | 5,385 | 2.259e9 | 294,570 → 299,955 | 1.12e7 | 0.90 |

The trihydrate, made from nothing, grows as the integral of a rate that grows exponentially: its share a step is
the driver's own change, and the weight stood at 1 the whole warming, while the reaction had moved two millionths of
the crucible. Its grains are nothing a law reads: no surface law grows on them (the trihydrate's own loss, past
250 C, is first order too).

## 2. The rule

In the weight, each term of the reaction is measured by the larger of its own amount and the floor (a millionth of
its cell, `GUIDE_FLOOR`). A solid term is now measured by a hundredth of its cell at least (`trace`, `GUIDE_TRACE`),
as a liquid's trace is since Stage 256, but the grains a surface law grows on or wears away (the law's `in`): those
are what a salt grows on, the reason Stage 256 left a solid its own. A gas and a dissolved species keep their own (a
mouth and a probe read them).

```
least(term) = solid and not (surface law and term = in) ? max(floor, trace · total) : floor
moved       = max over terms of |ν · extent| / max(least(term), held(term))
```

## 3. Tests

- `test_guided.cpp`: "a solid a rated reaction makes from nothing is weighed against a trace of its cell" (Stage
  479): a gram of alum in a porcelain crucible over a burner at full, a minute: 577 steps (789 until now), the
  crucible 162.33 C and 0.43188 g of trihydrate against 162.29 C and 0.43142 g at short steps (7,933).
- `chem_tool converge`, every case guided against 1/120 s, on the runners: each as it was or nearer (demo 3.22, its
  steps 15,822 → 14,778; freezing_point 2 → 1.35, its steps 1,570 → 1,537; the rest the same: syringes 2.02,
  heating_curve 0.898, lechatelier 0.707, seed 0.451, sides 0.387, hydrogen_volume 0.3, iodine_clock 0.241,
  solution_heat 0.186, rate 0.12).
- The goldens: every experiment's strict run against its record, on the runners (§4).

## 4. Records

Every experiment's strict run against its golden record: 74 the same, digest for digest; four moved, every reading
within its resolution:

| Experiment | Readings moved | The most (resolutions) |
|---|---|---|
| hydrate | 50 | 0.644 |
| alum | 298 | 0.235 |
| demo | 783 | 0.042 |
| carbonate | 24 | 0.020 |

Their records made again (`make records`, with alum's points and pace parts); the demo's session too (`make
sessions`: 839 readings moved, the most by 0.0424 of its resolution). No time in `data/times.json` moved.

### Pace (100x, its samples: `chem_tool pace`)

| Experiment | Steps (main) | Steps (479) | Most a sample |
|---|---|---|---|
| hydrate | 2,689 | 2,137 | 623 → 533 |
| carbonate | 2,533 | 2,237 | 956 → 808 |
| alum, part 3 | 2,201 | 1,971 | 445 → 449 |
| demo | 4,728 | 4,728 | 400 |

## 5. Open

- Alum's worst sample is still its step 27 (the flame off): some 449 steps of ten seconds, held about evenly by the
  trihydrate's driver (its extent weighed by the steam it makes, most of the crucible's gas) and the crucible's
  temperature (`GUIDE_KELVIN`, 0.5 K a step, as it cools from some 300 C). Both are the guide's own limits,
  calibrated against `chem_tool converge`; a case of a crucible cooling would show what they cost.

## Phases

| Phase | What | State |
|---|---|---|
| P1 | Alum's crucible traced: the trihydrate made from nothing holds the weight at 1 | done |
| P2 | A solid's measure, a trace of its cell, but a surface law's grains | done |
| P3 | The test; converge; the goldens | done |
| P4 | Records: alum, hydrate, demo, carbonate (within); alum's pace; demo's session (within) | done |
| P5 | The user's look and sign-off (2026-12-14) | done |
