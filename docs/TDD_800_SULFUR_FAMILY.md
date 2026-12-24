# TDD 800: sulfur and sulfur dioxide join the tables

The first of three stages for the classroom experiment "sodium thiosulfate and acid" (the engine way, approved by the
user): S2O3 2- + 2 H+ -> S + SO2 + H2O, sulfur's cloud and the smell of sulfur dioxide. This stage is data alone: the
substances, their sources and the equilibria among them. No bench uses them, so no record moves.

## 1. What it is

- `data/species.json`, after `quartz`, the table's end (a save counts species from the table's start, as Stage 727's):
  `sulfur` (S, solid, rhombic), `sulfur_dioxide` (SO2, gas), `sulfur_dioxide_aq` (SO2, dissolved; basis SO3 2- and
  2 H+), `bisulfite_ion` (HSO3-; basis SO3 2- and H+), `sulfite_ion` (SO3 2-, the master).
- `data/reactions.json`, at its end: `sulfur_dioxide_dissolution` SO2(g) -> SO2(aq); `sulfurous_acid_dissociation`
  SO2(aq) + H2O(l) -> HSO3- + H+; `bisulfite_deprotonation` HSO3- + OH- -> SO3 2- + H2O(l) (written with the hydroxide,
  as a step whose pKa is near 7, H2PO4-'s, is: Stage 64). Each a fast equilibrium; no constant in the reaction
  (GAME_SPEC principle 3): the rows give it.
- Its numbers (`data/sources.json`, `docs/DATA_SOURCES.md` "Sulfur and sulfur dioxide (Stage 800)"):

| Quantity | Value | Source |
|---|---|---|
| ΔfH°, S°, Cp° of S(rh), SO2(g), SO2(aq), HSO3-, SO3 2- | Table 10's (DATA_SOURCES) | Goldberg and Parker 1985, J. Res. NBS 90, 341, Table 10 |
| The ions' Cp on the model's footing | HSO3- 214.35, SO3 2- 168.7 J/(mol K) | theirs less 216.35 z (Stage 64) |
| V° of SO2(aq), HSO3-, SO3 2- | 38.5, 33.3, -3.1 cm3/mol | OBIGT (Shock, Helgeson and Sverjensky 1989; Shock and Helgeson 1988; Shock et al. 1997) |
| Sulfur's density | 2.07 g/cm3 | the Handbook of Mineralogy, D(meas.) |
| Sulfur's grains' index | 2.080 | the Handbook of Mineralogy, (1.9579 + 2.0377 + 2.2452) / 3 |
| Sulfur's colour | 0.85 less a band at 430 nm: sRGB about 240, 236, 105 | design: pale sulfur-yellow, no measured reflectance read |
| SO2 in air | 0.12526 cm2/s at 298.15 K, power 1.75 | Tang, Cox and Kalberer 2014, Table 2: 94 Torr cm2/s at 296 K; Fuller's power |

- What the rows give, against Goldberg and Parker's Table 9 at 298.15 K: Henry's K 1.229 mol/(kg bar) (theirs 1.23 ±
  0.05), pKa1 1.857 (ΔG 10.60 ± 0.10 kJ: 1.857 ± 0.018), pKa2 7.173 (40.94 ± 0.20: 7.172 ± 0.035); the heats and ΔCp
  theirs. Their ΔfG° from the rows within 0.01 kJ/mol. Nothing adjusted.
- Left out (GAME_SPEC §20): pyrosulfite S2O5 2-, air's oxidation of sulfite, the dissolved species' diffusion
  coefficients and Born radii (`sulfur_dioxide_species`); sulfur's monoclinic form, melting and burning
  (`sulfur_unchanged`). Sulfur has no `grain_um`: no fast equilibrium makes it; the next stage's reaction decides its
  particles.
- The cabinet gives a jar of sulfur (every uncharged non-wall solid with thermo: `palette.cpp`), as it did quartz.
- Sulfur dioxide the species smells as the lab's settled `sulfur dioxide` row, which was there already
  (`tools/smell/lab_smells.json`: burnt matches, suffocating, pungent; its threshold Abraham et al. 2012's measured
  0.87 ppm, its irritation Ruth 1986's 1.9 ppm): `make smell-row ID=sulfur_dioxide` named the species in it, and
  `make smell-bake NAME=wide16` baked `data/smell/table.json` again (that row's `species` alone changed).

## 2. Records

No behaviour moved, yet two records moved by digest alone, 0 readings: `bench/sessions/pressure.jsonl` (from command 2)
and `bench/sessions/demo.jsonl`, made again by `make sessions`, and the demo's verify record `bench/verify/demo.jsonl`
(`tools/records_fan.py record ... --ids demo`; its readings file unchanged). The cause is the reaction list's layout: the three
equilibria listed in `reactions.json` come before the equilibria the build generates (the precipitations and
hydrolyses from `species.json`'s `dissolves` and `from_acid`), so those move three places down, and the save's lists
kept by a reaction's place (`flows/extent`, `notices/present`) hold the same numbers three places on. The pressure
session's save at command 2, read side by side with main's (each list put in one order), is the same in every other
value. Any reaction a later stage lists will move these digests the same way.

## 3. Left for part 2

- The dissolved species' diffusion coefficients (SO2(aq), HSO3-, SO3 2-) and their Born radii: none read yet. Part 2
  (thiosulfate in acid, sulfur dioxide leaving the solution) needs them: without one a species does not diffuse
  between cells (GAME_SPEC §20 `sulfur_dioxide_species`).
- Sulfur's particles: no `grain_um` here (no fast equilibrium makes it); part 2's reaction decides them.

## 4. Tests

- `measured: sulfur dioxide's Henry's constant and sulfurous acid's two constants are Goldberg and Parker's at 25 C,
  and carried by their heat capacities to 90 C as their model; the dissolved species' volumes OBIGT's (Stage 800)`
  (`test_weak_acids.cpp`): K, pKa1 and pKa2 within the paper's uncertainties; the three reactions' ΔH and ΔCp within
  theirs; Table 10's ΔfG° from the rows; log K at 5, 50 and 90 °C within 0.005 of their temperature form with ΔCp
  constant (their model's), within 0.06 with the slope of ΔCp they estimate; 0.01 mol/kg SO2(aq) settles to pH 2.19
  (2.17 ideal), sodium sulfite to 9.43 (9.59 ideal, its activity lowering it); the volumes OBIGT's.
- `sources: every species' thermodynamic row is the one cited ... (Stage 23)`: the five rows.
- `sources: molar masses are IUPAC's atomic weights, and molar volumes the cited densities (Stage 23)`: the five molar
  masses, sulfur's density.
- `measured: gases diffuse in air at NIST's and Incropera's coefficients (Stage 50)`: SO2's 94 Torr cm2/s at 296 K.
- `data_sources`, `credits_drift`, `simplifications_drift`, `smell_rows`, `smells` (every airborne species has a
  smell row).

## 5. Phases

| Phase | What | State |
|---|---|---|
| 800.1 | The data and its sources (Goldberg and Parker read from the scan, by OCR and by eye) | Done |
| 800.2 | The tests | Done |
| 800.3 | Docs; the smell row; two records made again by digest alone (0 readings); main merged | Done |
| 800.4 | The sign-off: the inbox's, on the user's behalf (request 413) | Signed |

- Made again on main with 766 (2026-12-23): heating_curve now equals main's readings line for line (the 4.4 and the 275 listed for the user were against stale records: nothing of 800's); alum's points chosen again by the merge (once), its parts' steps 6104/3840/3780/6141 against main's 6164/4080/3840/5781, every part within its ceiling.
