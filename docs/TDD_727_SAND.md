# TDD 727: sand, white quartz

T-PUZ-4 (docs/roadmap/ROADMAP.md, the puzzles' track: a new element, sand). The inbox's choice on the user's behalf
(2026-12-22, request 218 a): sand as a lab's washed white sand, pure quartz, one substance with open data. (Stage 1753
replaced its colour: sand is now a beach's, tan, its reflectance the USGS library's Grand Isle dune sand, measured; the
0.85 below is what it was. `docs/TDD_1753_SAND_HAS_A_COLOUR.md`.)

## 1. What it is

- `quartz` in `data/species.json`: SiO2, solid, `"form": "quartz"`, the table's last row (a save counts species from
  the table's start). The glass wall's `glass` is SiO2 solid too, with no form: Stage 470's forms tell them apart
  (`same_substance` compares forms; no data file names `SiO2(s)`, which now names neither).
- Its numbers, each with its source (`data/sources.json`, `docs/DATA_SOURCES.md` "Sand (Stage 727)"):

| Quantity | Value | Source |
|---|---|---|
| ΔHf | −910.86 kJ/mol | NIST-JANAF (Chase 1998), the NIST WebBook |
| Cp, S at 298.15 K | 44.58, 41.46 J/(mol K) | the WebBook's Shomate fit (298 to 847 K) at 298.15 K |
| Density | 2.65 g/cm³ | the Handbook of Mineralogy, D(meas.) |
| Grains' index | 1.547 | the Handbook of Mineralogy, (2 × 1.544 + 1.553) / 3 |
| Reflectance | 0.85 (until Stage 1753: the Grand Isle dune sand's spectrum since) | design: the white powders' (Stage 76) |

- Inert: no reaction lists it. Its true solubility (some 6 mg/kg at 25 °C as silicic acid) and hot strong bases'
  slow attack are left out (GAME_SPEC §20 `sand_inert`).
- The cabinet gives a jar of it (every uncharged non-wall solid with thermo: `palette.cpp`), 5 g of 2,500,000 grains
  as every jar: some 113 µm.

## 2. Tests

- `sources: every species' thermodynamic row is the one cited ... (Stage 23)`: quartz's row; the Shomate fit at
  298.15 K gives the Cp and S used (to 1e-3).
- `sources: molar masses are IUPAC's ... (Stage 23)`: its molar mass and density.
- `sand: quartz lies on its floor and stays as it was in water, in hydrochloric acid and in sodium hydroxide, an hour
  long (Stage 727)` (`test_sand.cpp`): 20 g of 300 µm sand in each, an hour: every gram there, all of it on the floor,
  the glass wall its own.
- `data_sources`, `credits_drift`, `simplifications` (GAME_SPEC §20 written again).

## 3. Phases

| Phase | What | State |
|---|---|---|
| 727.1 | The data and its sources | Done |
| 727.2 | The tests | Done |
| 727.3 | Docs, the commit gate | Done |
| 727.4 | The sign-off: the inbox, on the user's behalf (request 242); Year1 told once it lands | Done |
