# TDD 752: A metal unknown (Stage 752)

A first-year experiment of T-Y1-2 (R-Y1-2; `docs/roadmap/EXPERIMENTS_FIRST_YEAR.md`, "A metal unknown by density or
reactivity"), in the order of the inbox's question 255 and built as question 281 chose (option B: density first, then
a reactivity test for the near ones; two unknowns, one of them zinc; the lesson a measurement's limit settled by a
second property). GAME_SPEC §13.

**What moves:** no kernel or lab code. A new experiment (`metal_unknown`) with its records.

## 1. The bench

- Unknown A, 10 g of zinc; unknown B, 12 g of copper; each with its own 25 mL measuring cylinder (0.5 mL marks) of
  12 g of water. The analytical balance; about 1 M hydrochloric acid and 0.5 M iron(II) sulfate. Seed 752.
- The candidates' densities (data/species.json): aluminium 2.70, zinc 7.13, iron 7.87, copper 8.96, silver 10.5, lead
  11.34 g/cm³. The lab has no tin.

## 2. What the engine gives (seed 752, strict)

| Piece | Volume read | Density | Truth | Within half a graduation |
|---|---|---|---|---|
| A | about 1.40 mL | 7.14 | 7.133 | 6.06 to 8.70 |
| B | about 1.35 mL | 8.89 | 8.96 | 7.50 to 10.91 |

Both take in iron's 7.87: the cylinder cannot tell either from iron. The report's tolerance is 12 %, what the readings
support.

- **B in the acid:** no gas in 15 s, the copper whole (12.000 g), the acid's H⁺ unchanged: copper does not take
  hydrogen from a dilute acid; iron would.
- **A in the iron(II) sulfate:** iron deposited (zinc_displaces_iron), 0.5 mg when the step passes, at 10x.

## 3. Found on the way

- **Iron in acid is not the test that tells zinc from iron.** Since Stage 731 iron in 1 M hydrochloric acid dissolves at
  pure iron's measured rate (0.5 A/m²): it fizzes, slowly. "Brisk or slow" is a judgement, not a measurement, so zinc
  is told from iron by iron(II) sulfate (the inbox, question 281).
- **The displacement is slow:** some 1.6 µg of iron a second on the stirred 10 g lump, about 7 A/m² over its surface;
  5 mg would take some 50 minutes. The step asks for 0.5 mg, as `activity_series` does: a faint grey coat. The rate is
  the engine's own and is not tuned here.
- **No bubble height can be recorded:** a check that waited on one hung `verify` until its time limit, with no error.
  The gas step checks the copper and the acid instead.

## 4. Tests

- `test_first_year.cpp`: followed strict, both densities within their tolerances, iron formed on A, no hydrogen from
  B; played as a person, strict, it completes; followed free, it completes.
- `chem_tool verify metal_unknown --modes strict,person,free`: ok, no tolerance warnings.

## 5. Records

- `bench/verify/metal_unknown.jsonl` and its readings; `data/times.json` (about 11 min at a person's pace).
- `bench/smooth/metal_unknown.json` holds no row. The walk (run 51077312000) found four, each a lump tipped in arriving
  at once (into cylinder A, step 3; into cylinder B, step 7; B into the acid, step 10; A into the iron(II) sulfate, step
  12). The user would not have them recorded standing (inbox request 294: "I don't like exceptions to smoothness, they
  should be rare and deliberate"): they are left for main's walk to find and Screen's Stage 764 (the general easing of
  an arrival into a vessel) to make smooth (the inbox, 2026-12-22).
- **Main's, not this stage's:** `entropy`'s and `nernst`'s records made again, every reading within its resolution
  (main's lab moved since Stage 673), and `data/pace.json`'s parts gain `work_all` and `work_most`.
- Its tip steps say "right-click" (the pour menu's button since Stage 691, which landed while this was built).

## 6. Phases

| Phase | What | State |
|---|---|---|
| 1 | Bench, tutorial, experiments.json and sources entries | done |
| 2 | Tests, verify in three modes | done |
| 3 | Records (`make records`), the smooth walk once on the final commit | done |
| 4 | Sign-off | the inbox, on the user's behalf, 2026-12-22 (inbox request 328; request 294 rejected for its four rows recorded standing, now none recorded) |
