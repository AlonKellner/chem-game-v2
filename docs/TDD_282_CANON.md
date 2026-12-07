# TDD 282: The first-year canon, bench-only experiments: boiling-point elevation, sulfate by weight (Stage 282)

The user's choice after Stage 280 (2026-12-07): "First-year canon (R-Y1-1)". The roadmap's T-Y1-1 (bench-only,
batch A) holds five experiments whose chemistry and tools exist but whose lesson does not:
- 32, boiling-point elevation;
- 10, gravimetric sulfate;
- 1, 24 and 45, which are left to later stages.

This stage builds 32 and 10. GAME_SPEC §8, §10, §13.7; `docs/roadmap/EXPERIMENTS_FIRST_YEAR.md` rows 32 and 10.

**Bit:** no kernel or lab code changes. Every existing digest, record and session stays as it was. The new
experiments add their own records.

## 1. Boiling-point elevation (experiment 32)

**The model already had it.** A liquid's boiling point is the table's saturation at the pressure on it, lowered by
the solution's water activity (§8; Pitzer's activity, §10). It is the same path that gives Stage 71's freezing points.

**It was never held to a measurement.** The new gate test (`native/tests/test_measured.cpp`) finds the model's
boiling point in a cell of sodium chloride solution under steam at its standard: the temperature where water's
vaporisation stops being spontaneous. It compares the elevation with Clarke and Glew 1985, Table 18A, at
101.325 kPa (`docs/DATA_SOURCES.md`, "Boiling points of solutions"):

| mol/kg | Clarke and Glew (K) | the model (K) |
|---|---|---|
| 0.5 | 0.469 | 0.472 |
| 1.0 | 0.960 | 0.961 |
| 2.0 | 2.037 | 2.027 |

The test's margin is 3 %; the model is within 0.7 %. The activity model's 25 °C parameters hold this well at 100 °C;
at 0 °C they are 3 % off at 1 mol/kg (Stage 71).

**The experiment `boiling_point`** (`data/benches/boiling_point.json`, `data/tutorials/boiling_point.json`):
- **The bench:**
  - two 250 mL beakers side by side: 100 g of water, and 100 g of water with 0.100 mol of sodium chloride
    (1.00 mol/kg);
  - two of the lab's burners in the supplies. It is the first bench with two burners; its checks accept either
    burner under either beaker.
- **The tutorial:**
  1. A guess.
  2. A burner under each beaker, both valves a quarter open.
  3. Both temperatures logged every 5 s, at 60x.
  4. The water goes flat near 100 °C.
  5. The solution goes flat higher, then climbs.
- **Why a quarter-open flame:** a gentle boil drives off about 0.05 g of water a second. The solution keeps nearly
  its strength over the minute in which its line first flattens. At full flame (about 450 W) it would lose a tenth
  of its water in a minute.
- **What the run shows** (the strict run's notebook):
  - Before either boils, the solution runs about 1 K ahead. With the salt it takes about 2 % less heat a degree,
    which is real. A card says that gap counts for nothing.
  - The solution first flattens at 100.68 °C, 0.972 K above the water's 99.71 °C at the same tick. The water's line
    holds 99.74 to 99.88 °C over twenty minutes.
  - The gap widens to 1.8 K by 25 minutes, as the solution's water boils away.
- **The report:**
  - the elevation, guessed first: truth 0.96, ideal 0.960 (Clarke and Glew), tolerance 0.25;
  - the ebullioscopic constant from it, ΔT / (2 m): truth 0.48, ideal 0.512, tolerance 0.1.

  Each truth is the model's value at the bench's molality, a number, as `freezing_point`'s is. A truth is
  evaluated when the report is checked, and by then the solution has concentrated.
- **Its time at a person's pace:** about 4 minutes (`data/times.json`).

## 2. Sulfate by weight (experiment 10)

**The experiment `sulfate`** (`data/benches/sulfate.json`, `data/tutorials/sulfate.json`) is `gravimetric`'s
(Stage 85) with sulfate for chloride:
- **The unknown:** 25.00 mL of sodium sulfate, 0.040 to 0.060 M, drawn by the seed. It gives 0.23 to 0.35 g of
  barium sulfate.
- **The reagent:** 40 mL of 0.1 M barium chloride in 0.1 M hydrochloric acid, 4 mmol of barium against at most
  1.5 mmol of sulfate. The acid keeps carbonate from coming down with it.
- **The procedure:** the same weighed sintered crucible, suction flask, two washes and oven at 110 °C to constant
  mass.
- **The answer:** m(BaSO₄) / 233.39 g/mol / 25.00 mL.
- **The strict run:** the crucible 24.9903 g empty, 25.2356 g dried, 25.2356 g again. 0.04204 M found against a truth
  of 0.04205 M. The frit kept every crystal.
- **Its time at a person's pace:** about 11 minutes.

**What the model leaves out, kept as it is** (`data/simplifications.json`):
- A frit keeps every solid whatever its grain, so barium sulfate's fine crystals (`grain_um` 1) need no digestion,
  the hot hour a real procedure gives them to grow before they will stay on a filter.
- Nothing comes down with the precipitate: no chloride or barium chloride is occluded in it.

The tutorial says neither. A later stage that models a filter's pores would add digestion.

## 3. Tests

- `measured: sodium chloride solutions boil at Clarke and Glew's points, their elevation within 3 % at 0.5, 1 and
  2 mol/kg (Stage 282)` (chem_tests).
- `experiment boiling_point:` followed strict, its notebook's gap where the solution first flattens 0.96 K within
  15 %, the report checked within tolerance; played as a person; followed free (lab_tests).
- `experiment sulfate:` followed strict, three weighings, constant mass, found within 1 % of the truth, none through the
  frit, the report checked; played as a person; followed free (lab_tests).
- `verify_golden.boiling_point`, `verify_golden.sulfate` (`bench/verify/`), `times` (their entries in
  `data/times.json`).

## 4. Phases

| Phase | What | State |
|---|---|---|
| 1 | Clarke and Glew's elevation as a gate test | done |
| 2 | `boiling_point`: bench, tutorial, tests, records | done |
| 3 | The first year's status refreshed: 10 and 32 shipped; 48 partial (no Nernst or concentration cell); 49 and 51 shipped | done |
| 4 | Sulfate by weight (10): `sulfate`, tests, records | done |
| 5 | The two experiments' records under Stage 256 (the humid room, which moves 41 records): 256's session (55) re-records them with its own, under its approval; 282 lands first | 256's |

## 5. Open

- The water's flat line reads 99.7 to 99.9 °C, not 100.0 °C. The mean of a beaker heated from below, its surface
  cooled by what evaporates, sits under its floor's boiling point. A student reads the gap, which is unaffected.
