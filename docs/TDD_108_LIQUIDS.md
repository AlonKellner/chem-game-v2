# TDD 108: Other liquids and how they mix (Stage 108)

## The request

Curriculum step I (`docs/CURRICULUM.md`: C9 other liquids, C10 burning), chosen by the user on 2026-11-28. The user's
choices: NRTL fitted to measured pairs for liquids that mix (a pair with none mixes ideally); burning as a flame of
reacting gas, its temperature and its losses the physics' own; magnesium, a metal lump and experiment 51 in a later
stage (Stage 111). On 2026-11-30 the user split the spirit burner off into a stage of its own: this stage closes with
the liquids, their mixtures, the gas law and ethanol's combustion, and the experiments `mixtures` and `dumas`. Split
with chem-game-v2-8d's Stage 99: it keeps mercury's vapour, per-liquid compressibility and surface tension, and layers
of liquids that do not mix.

## The design

- **Each liquid's own** (GAME_SPEC §10): `data/liquids.json`, water first (its Kell density, compressibility,
  viscosity and Lienhard rows moved from `solutions.json` unchanged), then each other liquid: a density in Kell's form
  (a cubic fitted to its reference equation of state), its viscosity, its rows. A cell's expanding volume is one group
  per liquid (`Expanding`), each by its own expansion; a cell's liquid's viscosity Grunberg and Nissan's ideal mean, its
  rows a volume mean. Water alone computes as before to the bit: every sum over groups starts from nought, and a single
  group's term is written as Stage 67 and 88 wrote it.
- **The vapours**: the game holds heat capacities constant, so each vapour's rows are fitted to the measured vapour
  pressure (NIST's Antoine rows) over the range to the boiling point, the liquid's rows held: every boiling point within
  0.04 K, every pressure within 0.17 %.
- **NRTL**: each pair's tau and alpha held at every temperature (G^E/RT a function of composition: the excess
  entropic, consistent with the species table's enthalpy and with the entropy's −R ln a), fitted by `tools/nrtl_fit.py`
  to measured isobaric T-x-y with the game's own vapour pressures. In a liquid's activity beside Pitzer's solvent term.
  A pair that splits (water and cyclohexane, from IUPAC's mutual solubilities) mixes ideally until layers hold it apart:
  one liquid holding both would stand at activities to 254.
- **Burning**: a rated law among gases, Westbrook and Dryer's one-step global form, exact in its first ordered reactant
  over a step; ethanol's combustion at their published rate.
- **The lab**: a stopper with a bore (Dumas's capillary), a stoppered vessel moved with its stopper, one vessel standing
  alone in another wherever its profile fits; each liquid's own properties where the lab read water's (walls' films,
  filtration, a floor's bed, a pour's volume).

## Phases

| Phase | Topic | Status |
|---|---|---|
| 108.1 | Data: the three liquids, the vapours' calibration, the NRTL fits, sources and gates | done |
| 108.2 | Each liquid's own in the core (`liquids.json`, `Expanding`, the property functions); water to the bit | done |
| 108.3 | NRTL in a liquid's activity; L1, L2 | done |
| 108.4 | The gas law; ethanol's combustion | done |
| 108.5 | Each liquid's refractive index; the 1000 mL beaker; the stopper with a bore; standing | done |
| 108.6 | The experiments `mixtures` and `dumas` (strict, free, at a person's pace) | done |
| 108.7 | Documents, the commit gate and the pre-land, the user's sign-off | |

## Measured

- Vapour pressures within 0.17 % of NIST's Antoine rows; boiling points 351.49, 329.44, 353.91 K (351.45, 329.42,
  353.89).
- Ethanol and water at 101.3 kPa (Kamihama et al.): T rms 0.09 K, y rms 0.0015; azeotrope 351.30 K, x 0.887.
- Water and cyclohexane's heteroazeotrope from the vapour pressures alone: 342.55 K, y 0.702 (measured 342.55, 0.701).
- `mixtures`: 78.1, 81.5, 86.7 C (measured 78.3, 81.8, 86.6; Raoult 78.3, 92.0, 97.4).
- `dumas` (acetone): 522 mg at 98.0 C in 351 mL, M 45.2 g/mol (58.08): low by the air the vapour still keeps out at
  22 C, as a real Dumas flask's is.
- Both sessions print what they printed at 709dd1a and at main's tip, byte for byte; their digests move by the new
  rated reaction's remainders alone (the user approved re-recording them on 2026-11-28 and 2026-11-29).

## Open

- **A heat of mixing**: G^E/RT held at every temperature makes the excess entropic; ethanol and water's measured heat
  of mixing (some −0.8 kJ/mol at x 0.2) needs tau(T) and an excess enthalpy in the energy, as Pitzer's heat of dilution.
- **Ethanol and cyclohexane**: an alcohol in an alkane, its gamma held at every temperature, fits to 0.8 K rms; tau(T)
  would close it.
- **Salts in a mixed solvent** (experiment 51, Stage 111): molality is still per 55.51 mol of the cell's liquid, and
  water's ionisation reads water's activity without its NRTL share.
- **A liquid's compressibility and surface tension, mercury's vapour, layers of liquids that do not mix**: Stage 99.
- **Boiling's bubbles** are water's alone (`bubbles.cpp`): ethanol boils without the picture until Stage 99's surface
  tension.
- **In the long-wave** each liquid is water's.
- **The spirit burner**: the next stage (its data and laws drafted on branch `spirit-burner-wip`).
