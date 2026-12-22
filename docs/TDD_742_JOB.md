# TDD 742: Job's method (Stage 742)

A first-year experiment of T-Y1-2 (R-Y1-2; `docs/roadmap/EXPERIMENTS_FIRST_YEAR.md`, "Job's method"), chosen by the
inbox's question 255 (option b: bench-only, its chemistry all on main) and built as question 259 chose (option C: nine
prepared cuvettes, the middle mixture made by the pupil once). GAME_SPEC §13.7.

**What moves:** no kernel or lab code. A new experiment (`job`) with its records.

## 1. The bench

- Kc's medium (Below, Connick and Coppel: 0.10 M nitric acid, the ionic strength held at 0.40 by sodium nitrate).
  Iron(III) and thiocyanate adding to 2.00 mM, 3.5 mL in each cuvette, x(Fe) = 0.1 to 0.9 but 0.5; a blank of the
  medium. Seed 742.
- The middle mixture by the pupil: 5 mL of each 2.00 mM stock by the lab's 5 mL pipettes into a beaker, stirred, and
  3.5 mL of it poured into the empty cuvette. (The lab has no 1.75 mL pipette; the two halves are equal, which is what
  x = 0.5 asks, and the cuvette's volume does not enter.)
- 460 nm: the top of the engine's FeSCN²⁺ band (5000 L/(mol cm)); free iron(III) has no visible band there.

## 2. What the engine gives (seed 742, strict)

| x(Fe) | 0.1 | 0.2 | 0.3 | 0.4 | 0.5 | 0.6 | 0.7 | 0.8 | 0.9 |
|---|---|---|---|---|---|---|---|---|---|
| A | 0.216 | 0.383 | 0.502 | 0.573 | 0.595 | 0.568 | 0.495 | 0.375 | 0.210 |

The two arms' least-squares lines (x = 0.1 to 0.3 and 0.7 to 0.9) cross at 0.497. The curve is near symmetric: the
engine's Fe(SCN)₂⁺ is too little at 1 mM to pull the top toward thiocyanate. The arms bend (a weak complex, K about 146
in this medium), alike on both sides, so their lines still cross at the ratio.

## 3. Found on the way

- **A report's answer cannot use a written label as an axis.** `slope`, `intercept` and `x_at_most` take `item.what`
  quantities; the x a pupil writes in the notebook is not one. The crossing is therefore written out from
  `entry(spec.absorbance, k)` (the same least-squares lines), and "where the top is" is a choice. The notebook's own
  plot of A against x fits lines over a window as before. A notebook row for fits against a written value belongs with
  R-TOOL-1's statistics, not here.

## 4. Tests

- `test_first_year.cpp`: followed strict, the arms cross within 0.05 of a half and the report holds; played as a
  person, strict, it completes; followed free, it completes.
- `chem_tool verify job --modes strict,person,free`: ok, no tolerance warnings.

## 5. Records

- `bench/verify/job.jsonl` and its readings; `bench/smooth/job.json` (run 51055904100: no row stands);
  `data/times.json` (about 10 min at a person's pace).
- **Main's, not this stage's:** `entropy`'s and `nernst`'s records made again, every reading within its resolution
  (main's lab moved since Stage 673; Stage 719 carries the same), and `data/pace.json`'s parts gain `work_all` and
  `work_most`.

## 6. Phases

| Phase | What | State |
|---|---|---|
| 1 | Bench, tutorial, experiments.json and sources entries | done |
| 2 | Tests, verify in three modes | done |
| 3 | Records (`make records`), the smooth walk once on the final commit | done |
| 4 | Sign-off | the inbox, on the user's behalf, 2026-12-22 (inbox request 280); the layout look offered to the user after |
