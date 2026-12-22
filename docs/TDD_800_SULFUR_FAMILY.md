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

## 2. Tests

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
- `data_sources`, `credits_drift`, `simplifications_drift`.

## 3. Phases

| Phase | What | State |
|---|---|---|
| 800.1 | The data and its sources (Goldberg and Parker read from the scan, by OCR and by eye) | Done |
| 800.2 | The tests | Done |
| 800.3 | Docs; every record held (runners) | Done |
| 800.4 | The sign-off | Open |
