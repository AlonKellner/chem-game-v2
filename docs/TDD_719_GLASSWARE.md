# TDD 719: How accurate glassware is (Stage 719)

First-year experiment 1 (T-Y1-1, R-Y1-1; `docs/roadmap/EXPERIMENTS_FIRST_YEAR.md`), built as the user chose in the
inbox's question 220 (2026-12-22, option C): one bench and tutorial now, design A; replicates later (T-Y1-1b, once
T-TOOL-1's repeatability noise and R-TOOL-1's statistics land). GAME_SPEC §13 (Readings).

**What moves:** no kernel or lab code. A new experiment (`glassware`) with its records; no other experiment's digest.

## 1. The bench and the procedure

- A 50 mL beaker, a 25 mL measuring cylinder, a 50 mL burette and a 10 mL volumetric pipette; a bottle of water, an
  unknown liquid (0.4 mol of sodium chloride in 100 g of water), a receiving beaker on the analytical balance, the
  density meter (Stage 474) and the room's thermometer. Seed 719.
- Each glass is filled to about 10 mL and **read by its own marks** ("+ mL"), then delivered into the receiving beaker,
  tared before each, and the delivered water weighed. The burette as a burette is used: filled with about 40 mL, read,
  run drop by drop until its reading has gone some 10 mL further, shut and read again (its tip stays full). The pipette
  is rinsed once, then drawn to its mark and run out.
- A volume is the mass over water's apparent density in air, 0.9972 g/mL: 0.9982 at 20 °C less the 0.1 % by which the
  air buoys the water more than the balance's steel (ISO 4787). The lab's balance does read that buoyancy: with 0.9982
  the pipette's error came to 0.0208 mL in a free run, past its 0.02.

## 2. What was found on the way

- **A pour menu's typed amount is the source's guess, not the target's mark.** "type 10" pours what the bottle (marks
  good to 10 %) takes for 10 mL: 9.46 g went into the beaker, 9.72 g into the cylinder, 9.92 g into the burette. The
  first draft took the typed 10 as each glass's measure; the tutorial now has each glass read itself. Not a fault: it is
  how a bottle is poured.
- **A burette run out entirely keeps its tip:** 0.48 g stayed in it. Read between two readings, the tip does not count.
- **A dry pipette's first delivery is 0.046 mL short** (the film its wet glass keeps); rinsed once, it delivers within
  its class. The step says why.
- **The 50 mL beaker is marked every 10 mL:** its reading "10" stands for anything a half-mark round it. Its row's
  tolerance is that half-mark with its marks' 5 % (5.5 mL); 0.5 mL was tighter than its readings support (verify's
  warning), and at this seed it is 0.52 off. The lesson is that difference: hundredths for the pipette, mL for the
  beaker. (A draft had moved the seed to 720 to bring the beaker within 0.5 mL: fitting; put back.)

## 3. The numbers (seed 719, strict)

| Glass | Read | Weighed, g | Error, mL | Class, mL |
|---|---|---|---|---|
| Beaker | 10 | 9.4495 | +0.52 | ±5.5 (half a 10 mL mark) |
| Measuring cylinder | 9.8 | 9.7092 | +0.064 | ±0.25 |
| Burette | 17.6 to 27.5 | 9.8769 | −0.005 | ±0.05 |
| Pipette | 10.00 (its mark) | 9.9659 | +0.006 | ±0.02 |

The unknown: 11.3603 g by the pipette, 1.136 g/mL, against the density meter's 1.1373 (0.1 %).

## 4. Tests

- `test_first_year.cpp`: followed strict, the burette's and the pipette's errors within their classes and the
  pipette's density within 1 % of the meter's; played as a person, strict, it completes; followed free, it completes.
- `chem_tool verify glassware --modes strict,person,free`: ok (265 to 285 s each).

## 5. Records

- `bench/verify/glassware.jsonl` and its readings, `bench/smooth/glassware.json` (run 51045998140: three rows stand,
  the pipette's water arriving: the rinse run back into the bottle, step 12, and its two deliveries into the receiving
  beaker, steps 15 and 19; the kind Smooth carries from Stage 691), `data/times.json` (about 12 min at a person's pace).
- **Main's, not this stage's:** `entropy`'s and `nernst`'s records, made at Stage 673, were behind main's lab (Stages
  666, 689, 690, 695 since): made again here, every reading within its resolution (`entropy`'s steps two or three lab
  steps sooner, its largest move a tenth of a resolution; `nernst`'s none to speak of). `data/pace.json`'s parts gain
  main's pace tool's `work_all` and `work_most`.

- **After the sign-off:** Stage 691 landed (the pour menu by the right button, a strict tutorial holding each gesture
  to the button its card names), so the five pour steps' cards say "right-click": main merged, all three modes ok, the
  record the same digest for digest, the smooth walk the same three rows (run 51077388142).

## 6. Phases

| Phase | What | State |
|---|---|---|
| 1 | Bench, tutorial, experiments.json entry; sources | done |
| 2 | Each glass read by itself, the burette by two readings, the report's four errors | done |
| 3 | Tests (`test_first_year.cpp`), verify in three modes | done |
| 4 | Records (`make records`), the smooth walk once on the final commit; roadmap rows and T-Y1-1b | done |
| 5 | Sign-off | the user, 2026-12-22 (inbox request 249); the three SM1 rows recorded standing, Screen their owner |
