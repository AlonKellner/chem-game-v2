# TDD 587: the spirit burner's wick and its fuels (T-BURN-8b)

R-BURN-4; GAME_SPEC §13 (A spirit burner: Its wick and its fuel), §12.5 (a flame's fields); docs/DATA_SOURCES.md "The
spirit burner's wick (Stage 587)", "The spirit burner's fuels (Stage 587)". Split from Stage 565 (TDD 565 §5).

| Phase | What | Status |
|---|---|---|
| 587.1 | The wick: turned on the burner's slider, its rate by its burning surface | done (§1); `test_spirit_wick.cpp` |
| 587.2 | The sources: each alcohol's transfer number, film, autoignition, radiant share, flame | read and estimated (§2) |
| 587.3 | The lab: a spirit burner of methanol or propan-2-ol | done (§3) |
| 587.4 | Their flames' fields, solved without a rung of another's solved again | done (§4): 8 rungs on the runners |
| 587.5 | Records, docs, the look | done: no record moved (every bench burns as it did, the gate's goldens unchanged); signed off by the user 2026-12-19 |

## 1. The wick

A spirit burner's wick stands `wick_mm` out of its collar: 4.5 mm as it is made, turned from 1 to 9 mm. The burner's
slider (every burner has one) and its `valve` command set it: `to` its place between its least and its most, so the
journal, replays, tutorials, the keys and the screen reader move it as they move a valve. On the screen its slider says
"wick" and its height in mm; the screen reader "wick 4.5 mm".

Its rate. Stage 124 burns a wick at Spalding's rate for a sphere of the wick's radius, m = 4 pi r (k/c_p) ln(1 + B).
A wick's burning surface is its top and its sides, pi r^2 + 2 pi r h: a sphere's of the same surface has the radius
sqrt(r^2/4 + r h/2), and Spalding's rate goes as the radius. At 4.5 mm (r 3 mm) that radius is the wick's own, so a
wick as it is made burns at Stage 124's rate to the bit; `wick_share` is 1 there exactly (a bench that names no wick,
or 4.5 mm, burns on the same bits). At 1 mm it burns 0.65 of that, at 9 mm 1.32: within the flame's ladder, whose last
rung is 1.35 (10 mm would be 1.41, past it, so 9 is the most).

Saved: `wick_mm` (since 587, only where it was turned or named). Its view: `wick_mm`; `valve` its share between its
least and its most.

## 2. The sources

Read by a research agent and checked: NOAA's CAMEO Chemicals (autoignition), NIST TN 2162 and TN 2083r1 (methanol's
radiant fraction), Kim, Lee and Hamins 2019 (ethanol's and methanol's in 30 cm pools), NACA Report 1300's Table XXXII
(flame speeds and limits; no flame temperatures for the alcohols), the NIST WebBook (boiling points). The adiabatic
flame temperatures were computed at equilibrium with Cantera and NASA Glenn's data, as ethanol's 2196 K was for
Stage 124.

Not found: a transfer number or a burning constant of methanol or propan-2-ol in a source that could be read (Kanury's
book is not open; NPTEL's table has ethanol alone). Each B is Spalding's definition evaluated on the game's own table
at Kanury's conditions and scaled by his ethanol's measured 3.25 over the same evaluation for ethanol (2.95: his is a
tenth more). The test recomputes it from the table, so a change to the table moves it in the gate.

| | ethanol | methanol | propan-2-ol |
|---|---|---|---|
| B | 3.25 (Kanury) | 2.775 | 3.782 |
| its wick's rate, of ethanol's | 1 | 0.918 | 1.082 |
| autoignition, C | 363 | 464 | 399 |
| radiant share | 0.22 | 0.22 (measured) | 0.22 (ethanol's) |
| adiabatic flame, liquid, K | 2196 | 2151 | 2210 |
| boils, K | 351.4 | 337.8 | 355.5 |
| soot | methane's | none | ethanol's |

## 3. The lab

A bench's spirit burner takes `fuel` (ethanol unless named; a liquid `data/flame.json`'s `spirit` `fuels` gives a
burning, else refused). Its bottle holds that liquid; its make (`flame::spirit_of`) is ethanol's with the fuel's own B,
film, autoignition, radiant share and plume. Its heat of burning is the table's (`burnt_j_mol`, ethanol's own constant
kept to the bit), its plume's gas for the room's air its fuel's products (CxHyOz: x CO2, y/2 H2O and its oxygen's
nitrogen; ethanol's literal kept), its readout's and report's fuel its own. Saved: `spirit_fuel` (since 587). Its view:
`fuel`; its `make` its fuel's (none for ethanol).

Each fuel's plume (the air it entrains, `plume_mol_s`) is calibrated as ethanol's was: what holds its flame alone,
radiating nothing, at its fuel's adiabatic flame temperature (two runs each, fitted as the zone's rise over the room
going as one over the plume and what it burns into).

| A 30 g bottle, its wick as made | burns, g a minute | of ethanol's | its plume, mol/s | its flame alone, K (its adiabatic) |
|---|---|---|---|---|
| ethanol | 0.1807 | 1 | 0.000918 | 2196 (2196) |
| methanol | 0.1659 | 0.918 | 0.000579 | 2148 (2151) |
| propan-2-ol | 0.1954 | 1.082 | 0.00116 | 2209 (2210) |

Its wick, ethanol: 1 mm 0.117 g a minute, 4.5 mm 0.181, 9 mm 0.239 (0.645 and 1.323 of it, as `wick_share`).

On the screen its readout's match and cap stand under its wick's slider (they stood where the slider now is). The
author mode's palette holds a methanol and a propan-2-ol burner beside the ethanol one.

## 4. Their flames

Each fuel's flame is solved as the spirit burner's is (its wick's vapour at its boiling point, its own row of `field`
`fuels`), as `field` `spirit_methanol` and `spirit_isopropanol`: objects with a `spirit_fuel`. The solver's source
(`flame_solve.cpp`, `flame_solve.hpp`, in every rung's key) is not touched: `spirit_makes` (in `flame_solve_data.cpp`,
declared in `flame_sides.hpp`) reads them after the rest, and `spirit_data` gives the solver the spirit burner's data
with that fuel's row and wick. A make's rungs are keyed by what every rung shares and its own reads (its field, its
fuel's row, its film): `chem_flamegen --missing` listed the 8 new rungs and nothing else. On the screen each is drawn
with the spirit burner's look (its channels' units), at its own columns.

The generator's self-test leaves the other makes out (Stage 565's cartridge made its counts fail: found here, fixed on
Stage 565 before it landed).

## 5. Records

No record moved: a bench that names no wick and no fuel burns on the same bits (`wick_share` 1 exactly, ethanol's
heat and plume gas as they were). The commit gate's goldens and every session unchanged.

## 6. Open

- The procedure's words for a spirit burner's `valve` say "set the gas of": the procedure is worded from the command
  alone, which does not say what the burner is.
- Rigs (signals, control): a spirit burner's wick is not a control's target.
- A wick's flame over a cylinder is drawn as the spirit burner's over its sphere: the flame's shape on the wick's sides
  is left out.
