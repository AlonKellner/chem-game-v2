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
| 508.1 | Sources read and verified: the rotor, its gradients, caesium's data; spec (GAME_SPEC §13, §18, §20) | Sources done |
| 508.2 | Caesium: the element, Cs⁺, CsCl, its crystallization, activity, volumes, diffusion, refraction; each held to its source | Done |
| 508.3 | The gradient in a rotor's rising field: the kernel against the maker's equilibrium curves (§2) and Ifft's measure (§4) | Ifft's done |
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

## 3. Caesium's data (read)

Every number with its source and its confidence: `docs/DATA_SOURCES.md`, "Caesium chloride (Stage 508)". In short: the
NBS tables (the ion, the crystal, heats of dilution), Krumgalz, Pogorelsky and Pitzer 1996 (volumes, to 11.4 mol/kg), Hamer
and Wu 1972 (activities, to 11), Cohen-Adad's evaluation (solubility), NBS Circular 539 (the crystal's cell), OBIGT (the
ion's heat capacity), Boudreau 1997 (diffusion), Fajans and Lühdemann 1935 (refraction). PHREEQC's `pitzer.dat` and
`phreeqc.dat` hold no caesium.

**Why the activities are fitted here.** The 1973 set's values (known to 5 mol/kg; not read from their source here) run
12 % off in γ at 11 mol/kg and 18 % off in the gradient's measure below, so a fit to the whole of Hamer and Wu's table is
used.

**Solubility is the weak one off 25 °C**: 0.8 % under the measured molality at 25 °C, 1.4 at 20, 4.9 at 0.3. The kernel
tapers an activity's temperature terms past an ionic strength of 10 (Stage 341), where this salt saturates.

**The gradient's measure, the second gate** (Ifft, Voet and Vinograd, *J. Phys. Chem.* 65 (1961) 1138, as reprinted in
Ifft's thesis, Caltech 1962, read): at rest in a rotor d rho/dr = w2 r / beta(rho), with beta (x 1e-9, cgs units, 25 C,
compression left out) from their Table I:

| rho, g/mL | 1.15 | 1.20 | 1.25 | 1.30 | 1.35 | 1.40 | 1.45 | 1.50 | 1.55 | 1.60 | 1.65 | 1.70 | 1.75 | 1.80 | 1.85 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| beta | 2.491 | 1.984 | 1.715 | 1.546 | 1.430 | 1.346 | 1.286 | 1.245 | 1.216 | 1.197 | 1.190 | 1.190 | 1.199 | 1.215 | 1.236 |
| from the two sets above | +0.2 % | +1.1 | +0.5 | -0.1 | -0.2 | +0.1 | +0.5 | +0.8 | +1.2 | +1.6 | +1.5 | +1.2 | +0.2 | -1.5 | -3.7 |

- They measured the gradient itself at 1.287 g/mL and 56,100 rpm by schlieren optics: within 0.7 % of the table's.
- Compression adds 8 to 11 % to the density's gradient, and does not move the salt (Hearst, Ifft and Vinograd, *PNAS* 47
  (1961) 1015, Table 2, in the same thesis). A layer's volume stands at its column's top's pressure (GAME_SPEC §6 "Its
  head"), so a bead's band is compared with the gradient of composition.
- The last row is arithmetic done from the two sets, outside the game. In the engine: §4.

## 4. The kernel spun (508.3)

`native/tests/test_caesium.cpp`: 1.39 g/mL in the SW 55 Ti's tube at 40,000 rpm, the field rising with the radius, eleven
days in steps of 2,000 s. It rests after some six days in 33 cells, 1.19 g/mL at the top to 1.67 at the foot, where the
pressure is some 960 atm. Between each two layers the gradient is Ifft's within 2.3 %, once the pressure's share of it that
the kernel has (Hearst, Ifft and Vinograd's second term, up to 2 %) is taken. It took two changes to the kernel.

**A strong brine stayed four thick layers for eight days.** A layer whose field would order it is split a step at a time
(Stage 444). Its two halves are alike, and the lower a hair warmer, as what sinks warms what is under it: at the next step's
start the kernel read that as an overturn and merged them, before the drift had parted them. Now two halves the field orders
overturn only where the step's own drift would leave the lower the lighter (`drift_holds`, `drifted_half`).

**The world's entropy fell near rest**, by up to 1.8e-9 J/K a step against T2's 1e-9.
- The drift is not at fault. At rest, the exact free energy and weight of a little salt moved between two layers balance to
  5e-5 of 230 J/mol; on the way there each gap's flux times that force makes entropy, +7.2e-10 J/K in the step that lost
  1.6e-9.
- The rest is the weight's booking. As the salt parts from its water the column warms (some 1e-5 K a step), grows, and lifts
  its own weight: 6.9e-7 J in that step, 2.3e-9 J/K at 299 K. The kernel charges it to the column's heat.
- In a real liquid under its weight the heat of its compression, T (∂W/∂T), gives that back. The kernel's layers hold their
  entropy at their top's pressure (GAME_SPEC §6 "Its head"), which leaves it out.
- So the trace's row of a column's weight says what was lifted (`Weighed::lift`, J/K), and T2 counts it. No tolerance is
  wider, no amount, energy or digest moves. The worst fall is now 9e-11 J/K. The test also drops the row's lift and requires
  T2 to fire.

**What the kernel leaves out of the pressure** (Hearst's first term, 27 to 35 of 49 to 78 parts in a million an atmosphere): the
salt's own compressibility against its solution's. At 960 atm it would flatten the gradient by some 3 % more at the foot.

## Open

- A bead's band inside one layer's profile (Stage 485's Open): a column of 32 layers places a bead to the nearest layer's
  face, some 1.5 mm of this tube's 48.
