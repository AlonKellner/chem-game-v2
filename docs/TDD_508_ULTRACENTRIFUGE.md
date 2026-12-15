# TDD 508: the ultracentrifuge, part 1 (Stage 508)

T-SEP-10 (`docs/roadmap/SEPARATION.md`; R-SEP-2, R-SEP-4, R-SEP-6). The user's choice (2026-12-15): **part 1**, the
rotor (about 100,000 g, in vacuum, refrigerated), caesium chloride, and a salt gradient that forms by itself with beads
banding in it (year 3, `isopycnic`). Part 2, a stage of its own: the scan against radius (absorbance, interference), a
protein, `sedimentation_velocity` and `sedimentation_equilibrium`.

Built on Stage 485 (floating and banding), 474 (a column read by height), 468 (the bench centrifuge) and 452 (the
column's implicit solve).

## Phases

| Phase | What | Status |
|---|---|---|
| 508.1 | Sources read and verified: the rotor, its gradients, caesium's data; spec (GAME_SPEC §13, §18, §20) | In progress |
| 508.2 | Caesium: the element, Cs⁺, CsCl, its crystallization, activity, volumes, diffusion, refraction; each held to its source | Planned |
| 508.3 | The gradient in a rotor's rising field: the kernel against the maker's equilibrium curves (§2) | Planned |
| 508.4 | The machine: a second rotor in `data/centrifuges.json`, its tubes, vacuum and refrigeration | Planned |
| 508.5 | `isopycnic` (year 3): its bench, tutorial, golden record | Planned |
| 508.6 | Records, docs, the user's look | Planned |

## 1. The rotor (read)

Beckman Coulter, *SW 55 Ti Rotor*, L5-TB-062M, August 2006 (the maker's manual, read in full text):

| What | Value | Where |
|---|---|---|
| Most speed | 55,000 rpm | p. 3 |
| Radii | 60.8 mm (least), 84.6 (mean), 108.5 (most) | p. 3 |
| Field at the most speed | 368,000 × g at 108.5 mm, 206,000 at 60.8 | p. 3 |
| Field at 30,000 rpm | 109,000 × g at 108.5 mm | Table 2 |
| Places, tubes | 6 swinging buckets; 13 × 51 mm, 5 mL, open-topped, filled to 2 or 3 mm of the top | pp. 3, 10 |
| Up to speed, and down, full | 3.5 min each in an Optima XL | p. 3 |
| Contents' density at the most speed | 1.2 g/mL; denser, at most 55,000 √(1.2/ρ) rpm | pp. 3, 12 |
| The buckets | sealed by O-rings: one atmosphere inside, the chamber's vacuum outside | p. 4 |
| Tubes' temperature | tested from 2 to 25 °C | p. 8 |

A misprint in the manual: Table 2's heads give the radii as 153.1, 110.2 and 67.4 mm. Its fields, and p. 3 and p. 17,
are of 108.5, 84.6 and 60.8 (1.12 · 108.5 · 55² = 367,600).

## 2. The gate: the maker's equilibrium gradients (read)

Figure 3 (p. 17): the density of caesium chloride's solution at equilibrium against radius, at 20 °C and 4 °C, read off
its grid (0.010 g/mL by 1.27 mm a square). At 20 °C, a full tube:

| rpm | 60.8 mm | 72.7 | 84.6 | 96.6 | 108.5 |
|---|---|---|---|---|---|
| 40,000 | 1.31 | 1.41 | 1.55 | 1.69 | 1.86 |
| 45,000 | 1.21 | 1.30 | 1.45 | 1.64 | 1.86 |
| 50,000 | 1.12 | 1.20 | 1.37 | 1.59 | 1.86 |

(read by eye from the page's picture, to some 0.01; to be read again against its grid before a test holds them)

- **Its worked example (p. 15):** 1.39 g/mL at first, 50,000 rpm, 20 °C, a full tube: particles of 1.39 and 1.45 g/mL
  band at about 86 and 90 mm from the axis.
- **Saturation (Figure 2, p. 16):** the curves meet 0 rpm at 1.86 g/mL (20 °C) and 1.81 (4 °C): a saturated solution's
  density. Past a speed and a first density, caesium chloride crystallizes at the tube's foot; the maker warns of it
  because the crystals (4 g/mL) can break the rotor.

## 3. Caesium's data (to read)

What the tables hold of potassium chloride, and so what caesium's needs: the element; Cs⁺ (its volume, its enthalpy of
formation, entropy and heat capacity); CsCl (density, thermo); its crystallization; Pitzer's activity terms and their
temperature's; Pitzer's volume terms; diffusion; the Born radius; molar refraction; the flame's lines.

- PHREEQC's `pitzer.dat` and `phreeqc.dat` (read 2026-12-15) hold no caesium.
- To read: Pitzer and Mayorga 1973 (the table this project's chlorides are from), Krumgalz, Pogorelsky and Pitzer 1996
  (volumes), Li and Gregory 1974 (diffusion), Ifft's thesis (Caltech 1962: the density gradients at equilibrium, his
  with Voet and Vinograd; its server did not answer on 2026-12-15).
- **A range to mind:** Pitzer and Mayorga's fits stop near 5 mol/kg for salts like these, and the gate's 40,000 rpm
  curve ends at saturation, some 11 mol/kg. The terms must be fitted that far or the test kept to where they hold.

## Open

- A bead's band inside one layer's profile (Stage 485's Open): a column of 32 layers places a bead to the nearest layer's
  face, some 1.5 mm of this tube's 48.
