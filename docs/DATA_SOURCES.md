# Data sources

Every physical constant and material property used by the game, with its source. A value enters
`data/species.json` or `data/reactions.json` only with a verified row here (GAME_SPEC §2,
principle 12). Molar masses are derived by the build from the formulas and the standard atomic
weights of `data/elements.json`.

**Atomic weights** (`data/elements.json`): the abridged standard atomic weights of CIAAW (IUPAC's
Commission on Isotopic Abundances and Atomic Weights), "Abridged Standard Atomic Weights 2024"
(ciaaw.org/abridged-atomic-weights.htm, after the "Atomic Weights 2021" report; read 2026-11-21):
H 1.0080, C 12.011, N 14.007, O 15.999, Si 28.085, S 32.06, Cu 63.546 g/mol, every one as printed;
Na 22.990 (Stage 43, the same table); Cl 35.45, K 39.098, P 30.974, Br 79.904 (Stage 64, the same table, read
2026-11-26).
Check: each molar mass the build derives is these summed by the formula (water 18.015, the
pentahydrate 249.677): `sources: molar masses are IUPAC's atomic weights`.

**Atomic numbers** (`data/elements.json`, `z`; Stage 1254, the element's hover card, GAME_SPEC §13.26): each element's
atomic number and its name as the IUPAC Periodic Table of the Elements (dated 4 May 2022,
iupac.org/what-we-do/periodic-table-of-elements/) gives them, the same as the standard atomic weights' own table (Prohaska
et al. 2022, *Pure Appl. Chem.* 94, 573, Table 1): H 1, He 2, Li 3, C 6, N 7, O 8, Na 11, Mg 12, Al 13, Si 14, P 15, S 16,
Cl 17, K 19, Ca 20, Cr 24, Mn 25, Fe 26, Co 27, Ni 28, Cu 29, Zn 30, Br 35, Sr 38, Ag 47, I 53, Cs 55, Ba 56, Hg 80,
Pb 82; the names in IUPAC's spelling (aluminium, caesium, sulfur). Check: `sources: atomic numbers are IUPAC's periodic
table's (Stage 1254)`, each element's number written out in the test against the file.

**Every number in `data/` has an entry in `data/sources.json`** saying whether it is measured
(with the tests that hold it to its source and the phrases of its row here), calibrated (why, and
its row here) or a choice of the game's design; `tools/check_sources.py` (the ctest entries
`data_sources` and `data_sources_self_test`) fails on a value with no entry, a named test or row
that does not exist, and an entry that matches nothing.

## Verified species data (298.15 K, 1 bar)

These rows are in `data/species.json` and used by the game. Sources:

- **NIST**: NIST Chemistry WebBook, SRD 69 (webbook.nist.gov), retrieved 2026-11-15.
  - **CODATA**: Cox, Wagman and Medvedev, *CODATA Key Values for Thermodynamics*, 1984, as listed
    there ("CODATA Review value").
  - **Chase**: Chase, *NIST-JANAF Thermochemical Tables*, 4th ed., J. Phys. Chem. Ref. Data
    Monograph 9, 1998, as listed there.
- **Cp** is the Shomate fit of Chase 1998, as listed in the WebBook, evaluated at 298.15 K:
  `Cp = A + B t + C t² + D t³ + E/t²`, `t = T/1000`. The game holds it constant (GAME_SPEC §20).
- **ISO 3585**: borosilicate glass 3.3, mean specific heat 0.8 kJ/kg·K over 20–100 °C and density
  2.23 g/cm³; the same figures are in SCHOTT's DURAN data sheet. (Stage 1452) Its density, Young's modulus and Poisson's
  ratio have one home, `data/walls.json` `shock.materials.glass`, read by the balance (a wall's air), the sound of a
  wall and the thermal shock alike; `optics/media.json` keeps its own for the optics' table set (a model's set may differ).

| Species | ΔHf° (kJ/mol) | S° (J/mol·K) | Cp (J/mol·K) | Source |
|---|---|---|---|---|
| H2O(l) | −285.830 ± 0.040 | 69.95 ± 0.03 | 75.375 | NIST: CODATA; Cp from the liquid fit (298–500 K) |
| H2O(g) | −241.826 ± 0.040 | 188.835 ± 0.010 | 33.590 | NIST: CODATA; Cp from the gas fit (500–1700 K) evaluated at 298.15 K, which equals the JANAF table's 33.590 |
| CO2(g) | −393.51 ± 0.13 | 213.785 ± 0.010 | 37.130 | NIST: CODATA; Cp from the fit (298–1200 K) |
| N2(g) | 0 | 191.609 ± 0.004 | 29.124 | NIST: CODATA; Cp from the fit (100–500 K) |
| O2(g) | 0 | 205.152 ± 0.005 | 29.383 | NIST: CODATA; Cp from the fit (100–700 K) |
| CuO(s) | −156.06 | 42.59 | 42.246 | NIST: Chase; Cp from the fit (298–2000 K) |
| CuSO4(s) | −771.4 ± 1.2 | 109.2 ± 0.4 | 98.531 | NIST: CODATA (Chase lists −769.98 and 109.05); Cp from Chase's fit (298–2000 K) |
| Cu2CO3(OH)2(s), malachite | −1053.95 ± 2.1 | 166.3 ± 2.5 | 154.3 ± 0.93 | ΔHf°: Richardson and Brown, *Enthalpy of Formation of Malachite*, U.S. Bureau of Mines RI 7851, 1974 (−251.9 ± 0.5 kcal/mol, HCl solution calorimetry). S° and Cp: Kiseleva, Ogorodova, Melchakova, Bisengalieva and Becturganov, Phys. Chem. Minerals 19, 322–333, 1992 (adiabatic calorimetry, 3.8–300 K) |
| Glass, as SiO2 | −910.86 | 41.46 | 48.066 | ΔHf° and S° are quartz's (NIST: Chase; S° from its fit), a stand-in: the wall never reacts, so they cancel. Cp is ISO 3585's 0.8 kJ/kg·K × 60.083 g/mol |

Check: every row read back from the table the build embeds, and the liquid water fit's Cp:
`sources: every species' thermodynamic row is the one cited`.

Differences from the planning draft: CuO's ΔHf° is −156.06 (the draft had −157.3, another
compilation's value); glass Cp is 48.07 (the draft guessed about 50).

## Verified data for the solution and the crystals (Stage 6)

**Atkins**: Atkins and Jones, *Chemical Principles*, Appendix 2A, "Thermodynamic data at 25 °C"
(demo.webassign.net/question_assets/atjon6/supplemental_data.pdf), retrieved 2026-11-16. The
appendix reproduces the NBS tables (Wagman et al. 1982).

| Species | ΔHf° (kJ/mol) | S° (J/mol·K) | Cp (J/mol·K) | Source |
|---|---|---|---|---|
| CuSO4·5H2O(s) | −2279.7 | 300.4 | 280 | Atkins. Its ΔGf° there, −1879.7, is not used. Density 2.286 g/cm³: CRC Handbook, 92nd ed., p. 4.62, as cited by Wikipedia |
| H2SO4(aq) | −909.27 | 20.1 | 138.9 (stand-in) | ΔHf° and S° are Atkins's SO4²⁻(aq) (with H⁺(aq) at zero: the acid fully ionised). **Cp is a stand-in**: Atkins's value for the pure liquid acid, since the game treats the acid as one neutral dissolved species |
| CuSO4(aq) | −843.165 (fitted) | −75.626 (fitted) | 15.09 (fitted) | **Fitted, not tabulated**, in Stage 19 with the activities of GAME_SPEC §10 (below), and again in Stage 341 with their temperature terms (Stage 19's: −835.990, −51.520, 211.81). Stage 6 fitted −839.382, −10.095 and chose −96.875 for an ideal-dilute neutral solute. For reference, Atkins's ions give Cu²⁺(aq) + SO4²⁻(aq) = −844.50 kJ/mol and −79.5 J/mol·K |

**The fit of CuSO4(aq) in Stage 6**, replaced in Stage 19. The game treated the dissolved salt as one neutral species in an
ideal-dilute solution. With the tabulated ionic values that model puts saturation near
0.002 mol/kg; the real figure is 1.3. So the dissolved salt's enthalpy and entropy are the two
numbers that make `CuSO4·5H2O(s) ⇌ CuSO4(aq) + 5 H2O(l)` reproduce the handbook's solubility: a
least-squares line through `ln(m) − 5 M_w m` against `1/T` at the five temperatures below, giving
a heat of solution of 11.168 kJ/mol and an entropy of solution of 39.255 J/mol·K. Its heat
capacity is chosen so that dissolving changes no heat capacity (`280 − 5 × 75.375`).

**Solubility of CuSO4** (g anhydrous per 100 g of water): CRC Handbook of Chemistry and Physics,
as reproduced by the Sciencemadness wiki (66th ed.) and Wikipedia (99th ed., pp. 5–179, in g/L).
**Medium confidence in the unit basis**: the two reproductions label the same numbers per 100 mL
and per litre; per 100 g of water is the handbook's usual basis and is what is used.

| °C | 0 | 10 | 20 | 60 | 100 |
|---|---|---|---|---|---|
| handbook, g | 14.3 | 17.2 | 20.5 | 39.5 | 75.4 |
| the game, g | 14.21 | 17.20 | 20.61 | 39.82 | 74.69 |

## Verified data for concentrated solutions and the hydrates (Stage 19)

**NBS**: Wagman et al., *The NBS tables of chemical thermodynamic properties*, J. Phys. Chem. Ref.
Data 11, Suppl. 2 (1982), srd.nist.gov/JPCRD/jpcrdS2Vol11.pdf. It is a scan with no text layer;
each row was read off the page image (retrieved 2026-11-18).

| Species | ΔHf° (kJ/mol) | ΔGf° | S° (J/mol·K) | Cp (J/mol·K) | Page |
|---|---|---|---|---|---|
| CuSO4·5H2O(cr) | −2279.65 | −1879.745 | 300.4 | 280. | 2-156 (the game keeps Atkins's −2279.7, the same table rounded) |
| CuSO4·3H2O(cr) | −1684.31 | −1399.96 | 221.3 | 205. | 2-156 |
| CuSO4·H2O(cr) | −1085.83 | −918.11 | 146.0 | 134. | 2-156 |
| CuSO4(cr) | −771.36 | −661.8 | 109. | 100.0 | 2-155 (the game keeps CODATA's −771.4 and 109.2, and Chase's Cp) |
| Cu2+(ao) | 64.77 | 65.49 | −99.6 | — | 2-154 |
| SO4 2−(ao) | −909.27 | −744.53 | 20.1 | −293. | 2-57 |
| H2SO4(ai) | −909.27 | −744.53 | 20.1 | −293. | 2-58: the acid exists in the table only fully ionised, as 2 H⁺ + SO₄²⁻ |

The free energies give the hydrates' dissociation pressures at 25 °C: 7.80 torr (5 → 3), 5.14 torr
(3 → 1) and 0.0104 torr (1 → 0). Cotti et al., *Cryst. Growth Des.* 2024 (doi
10.1021/acs.cgd.4c00589), give 10 and 6 mbar for the first two (7.5 and 4.5 torr). The game's
table gives 7.67, 5.17 and 0.0125 torr (10.2, 6.9 and 0.017 mbar): it keeps Atkins's pentahydrate
and CODATA's anhydrous salt, which moves the last by a fifth. Check: within 2 %, 2 % and 25 % of
NBS's, and 5 % and 20 % of Cotti's: `sources: the hydrates' dissociation pressures`.

**Densities.** CuSO4·3H2O: 2.663 g/cm³ measured on synthetic bonattite (*Handbook of Mineralogy*,
handbookofmineralogy.org/pdfs/bonattite.pdf; the structure gives 2.679 at 100 K, COD 7061267).
CuSO4·H2O: 3.382 g/cm³ from its crystal structure at 100 K (COD 7061268, Ibrahim and Boeré,
*New J. Chem.* 46, 5479, 2022). No measured density was found. **Medium confidence.**

**Pitzer's equations** (GAME_SPEC §10).
- A^φ = 0.392 at 25 °C and b = 1.2: Pitzer and Mayorga, "Thermodynamics of electrolytes. II",
  LBL preprint (escholarship.org/uc/item/1rc6r4vm), p. 8.
- CuSO4:

  | β(0) | β(1) | β(2) | C^φ | α1 | α2 | Range |
  |---|---|---|---|---|---|---|
  | 0.2358 | 2.485 | −47.35 | 0 (published −0.0012) | 1.4 | 12 | to 1.4 mol/kg |

  Pitzer and Mayorga, "Thermodynamics of electrolytes. III. 2-2 electrolytes", J. Solution Chem.
  3, 539 (1974), LBL-2282 preprint Table I (escholarship.org/uc/item/0q16265x). The same values
  are in Simoes et al. 2016, Table 1.
  - **Their C^φ is left out (Stage 19).** Fitted below 1.4 mol/kg, where it is within the
    fit's noise, it makes a cubic term. Extrapolated, that term turns the water's activity back
    up beyond 65 mol/kg: in a liquor boiled nearly dry, evaporating would then drive itself.
    Without it the water's activity falls at every strength (a test holds it to 400 mol/kg).
    The fit's rms rises from 1.35 % to 1.49 %.
  - Other sets disagree: Downes and Pitzer 1975 (0.2340, 2.527, −48.33, 0.0044); Höffler 2017
    at 298.15 K (0.2086, 2.6587, −58.29, 0.01924).
  - Each was tried in the fit below. Pitzer and Mayorga's fits the solubility best (rms 1.35%,
    against 1.9% and 2.9%), and is used, without its C^φ.
- H2SO4 as fully dissociated:

  | β(0) | β(1) | β(2) | C^φ | α1 | α2 |
  |---|---|---|---|---|---|
  | 0.12593 | −8.17145 | −24.32491 | 0 | 4.5 | 12 |

  **Fitted, not tabulated.** Fitted to the osmotic and mean activity coefficients of Staples,
  J. Phys. Chem. Ref. Data 10, 779 (1981), Table 42 (srd.nist.gov/jpcrdreprint/1.555648.pdf), at
  16 molalities from 0.1 to 5 mol/kg, with rms 0.0046.
  - The published models treat the acid with bisulfate, and their parameters do not carry over.
    The negative β(1) and β(2) stand for the association the model leaves out.
  - At 1 mol/kg the model gives φ 0.7203 and a_w 0.9618, where Staples gives 0.7255 and 0.96155.
- No mixing parameters (θ, ψ) are used. The one published θ(Cu²⁺, H⁺), −0.023 (Wang et al.
  2012, as listed by Justel et al. 2020), belongs to a model with bisulfate.

**Oracles for the activity model** (never inputs).
- CuSO4's mean activity coefficient at saturation, 25 °C: 0.0369 (Wetmore and Gordon) and 0.0360
  (Müller and Reuther) at 1.413 mol/kg, as listed by Sibarani et al. 2022, Table 12. The model
  gives 0.0357 at 1.4 mol/kg.
- The CRC's mean activity coefficients (0.150, 0.104, 0.062 and 0.042 at 0.1, 0.2, 0.5 and 1.0),
  as reproduced by a university handout, are of low confidence in their unit; the model gives
  0.147, 0.102, 0.061 and 0.042.

**Solubility of CuSO4**, mass % of the anhydrous salt: CRC Handbook, "Aqueous solubility of
inorganic compounds at various temperatures" (after Söhnel and Novotny), as reproduced at
olympiads-xyz-bg.vercel.app (edition not shown). The row is "CuSO4 12.4 14.4 16.7 18.0 19.3 22.2
25.4 28.8 32.4 36.3 40.3 43.5" for 0, 10, 20, 25, 30 … 100 °C.
- Linke–Seidell gives about 2% more at 20–25 °C (1.2833 and 1.413 mol/kg, as listed by Justel et
  al. 2019).
- Miles and Menzies (1937) list the pentahydrate up to 369.05 K and the trihydrate from there
  (as listed by Höffler 2017, Table 12): the transition under the saturated solution is
  **95.9 °C**. Höffler's model puts it at 93.75 °C.

**The fit of CuSO4(aq)**, refitted in Stage 19 and again in Stage 341:
- Its `Hf`, `S°` and `Cp` are fitted, by least squares in ln m (Stage 341: each point's ln K over R T times its own d ln Q / d ln m, 0.90 at 0 °C to 2.22 at 90 °C), to make
  `CuSO4·5H2O(s) ⇌ CuSO4(aq) + 5 H2O(l)` with the activities above reproduce the eleven points
  from 0 to 90 °C.
- Stage 341, the activities with their temperature terms (Höffler's β′ for the pair, A_φ by Archer and Wang):
  **−843.165 kJ/mol, −75.626 J/mol·K and 15.09 J/mol·K**. The ions' sum in NBS is −844.50 kJ/mol and −79.5 J/mol·K:
  with the activity coefficients' own change with temperature, the fit comes to the measured ions within 1 kJ/mol
  and 3 J/mol·K.
- Stage 19's, with 25 °C activities at every temperature: −835.990 kJ/mol, −51.520 J/mol·K and 211.81 J/mol·K (rms
  1.49 % in molality). Its positive Cp was an effective value that carried the activity coefficients' temperature
  dependence.
- **Its heats of solution** (Stage 41, `chem_tool study solution_heat`; derived, not fitted, and no new data):
  - CuSO₄(s) → CuSO₄(aq) gives **−64.59 kJ/mol**, so the water warms.
  - CuSO₄·5H₂O(s) → CuSO₄(aq) + 5 H₂O(l) gives **+14.56 kJ/mol**, so the water cools.
  - NBS's ions (−844.50) would give −73.1 and +6.0 kJ/mol at infinite dilution. The game has no heat of
    dilution (GAME_SPEC §20), and the fit to solubility carries the solution's enthalpy where the demo uses it.
  - The signs, and which salt warms, are the measured ones.

| °C | 0 | 10 | 20 | 25 | 30 | 40 | 50 | 60 | 70 | 80 | 90 | 100 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| handbook, g/100 g water | 14.16 | 16.82 | 20.05 | 21.95 | 23.92 | 28.53 | 34.05 | 40.45 | 47.93 | 56.99 | 67.50 | 76.99 |
| the game, pentahydrate | 14.41 | 16.63 | 19.75 | 21.67 | 23.81 | 28.79 | 34.61 | 41.22 | 48.59 | 56.75 | 65.78 | 75.83 |
| the game, trihydrate | 83.5 | 78.0 | 73.8 | 72.1 | 70.7 | 68.6 | 67.2 | 66.6 | 66.7 | 67.3 | 68.4 | 69.9 |

Derived, not fitted:
- The two curves cross at **93.2 °C**, the transition, against 95.9 measured.
- The saturated solution boils at 104.8 °C, at 4.45 mol/kg.

**The common-ion effect.** Holler and Peffer, NBS Bulletin 13 (1916), at 15 °C: "395 grams of
crystallized copper sulphate … in 1 liter of the saturated solution … addition of 100 grams per
liter of sulphuric acid reduces the solubility … to 215 grams per liter". That is a ratio of 0.54
on a basis the text leaves unclear. The model gave 0.70 with 1.0 mol/kg of acid at 15 °C (Stage 19). With the acid's
bisulfate (Stage 63) the acid alone would raise the salt's solubility, 1.9 times at 1 mol/kg: the bisulfate takes up
the sulfate it adds while the ionic strength lowers the 2:2 activity coefficients. Copper's own interaction with the
bisulfate is needed (Baes, Reardon and Moyer 1993, J. Phys. Chem. 97, 12343, fitted β0 and β1 of Cu²⁺–HSO₄⁻ with
θ(Cu²⁺, H⁺) and ψ(Cu²⁺, H⁺, HSO₄⁻); their values were not reachable: the paper's full text only). One parameter,
Cu²⁺–HSO₄⁻ β0 0.815 (β1 and Cφ nought), is calibrated to Holler and Peffer's ratio: the model gives 0.537, and
0.82, 0.69, 0.54 and 0.33 of water's at 0.25, 0.5, 1 and 2 mol/kg (low confidence: one point, its basis unclear).
**Since Stage 321** (the mixing terms, "Mixed electrolytes (Stage 321)" below) Cu²⁺–HSO₄⁻ β0 0.60 is calibrated
instead to Linke's three authors at 25 °C, which put the ratio near 0.75 at 1 mol/kg, not Holler and Peffer's 0.54.

**Apparent molar volumes** (GAME_SPEC §10), from densities at 20 °C: Engineering Toolbox,
"Density of aqueous solutions of inorganic salts and acids" (engineeringtoolbox.com, d_1958).
That page is unsourced, so **low confidence**. Water is 0.99820 g/cm³ at 20 °C.

| Solute | Mass % | Density | Apparent molar volume (cm³/mol) |
|---|---|---|---|
| CuSO4 | 1, 5, 10 | 1.0085, 1.0511, 1.107 | −3.4, −1.1, 2.7 |
| H2SO4 | 1, 5, 10, 20 | 1.0049, 1.0318, 1.0661, 1.1398 | 32.8, 34.3, 35.7, 37.2 |

The game uses 2.7 for CuSO4(aq) and 35.7 for H2SO4(aq): each taken where the demo's solution is
(0.7 and 1.1 mol/kg).

**Colours of the hydrates** (for the calibrated spectra below):
- CuSO4·3H2O is "pale blue" (*Handbook of Mineralogy*, bonattite).
- Single crystals are "clear grayish blue" (CuSO4·3H2O), "clear light blue" (CuSO4·H2O) and "clear
  colourless" (CuSO4), from COD 7061267–7061269.
- No reliable source describes the monohydrate as a powder.

## Acids and bases (Stage 43)

Sodium hydroxide, its salt with the acid, and water's own ionisation, for the pH (GAME_SPEC §9). All of it
was read 2026-11-24.

**Thermodynamic rows.** NBS tables (Wagman et al., *J. Phys. Chem. Ref. Data* 11, Suppl. 2, 1982), read
from the scanned pages, 298.15 K, 0.1 MPa:

| Species | NBS row, page | ΔfH° kJ/mol | S° J/mol·K | Cp° J/mol·K |
|---|---|---|---|---|
| OH⁻(aq) | ao, 2-38 | −229.994 | −10.75 | −148.5 |
| Na⁺(aq) | ao, 2-299 | −240.12 | 59.0 | 46.4 |
| SO₄²⁻(aq) | ao, 2-57 | −909.27 | 20.1 | −293 |
| NaOH(aq), `sodium_hydroxide_aq` | ai, 2-299 | **−470.114** | **48.1** | **−102.1** |
| Na₂SO₄(aq), `sodium_sulfate_aq` | ai, 2-307 | **−1389.51** | **138.1** | **−201** |

- Each salt's row is the sum of its ions, except NaOH's S°: the ions sum to 48.25, and NBS tabulates 48.1.
- The rows are NBS's, as the acid's are (its SO₄²⁻), and not CODATA's (Cox, Wagman and Medvedev 1989:
  OH⁻ −230.015, Na⁺ −240.34). One table, not two.
- Neither salt has an apparent molar volume in the game. Each takes no room (NaOH's is about −5 cm³/mol at
  infinite dilution): a declared simplification.
- **The heat of the neutralisation follows.** H₂SO₄(aq) + 2 NaOH(aq) → Na₂SO₄(aq) + 2 H₂O(l) gives
  **−111.672 kJ**, that is, −55.836 kJ for each water. That is the ionisation of water backwards.
  - NBS's "in n H₂O" rows (pp. 2-58, 2-300, 2-307) give −133.6 kJ for the same reaction at about
    0.55 mol/kg.
  - Most of the difference is the bisulfate the acid holds, which dissociates as it is neutralised:
    HSO₄⁻ → H⁺ + SO₄²⁻ gives −21.93 kJ/mol (NBS).
  - The game's acid is fully dissociated (GAME_SPEC §20), so it gives the infinite-dilution heat.

**Water's ionisation.** `solutions.json`'s `water_ionisation`, H₂O(l) → H⁺(aq) + OH⁻(aq), from NBS's OH⁻ and
H₂O(l) rows (H₂O: −285.830, −237.129, 75.291):

| Quantity | Value |
|---|---|
| ΔH° | **55.836 kJ/mol** |
| ΔG° | **79.885 kJ/mol** (pKw 13.995 at 25 °C) |
| ΔCp | **−223.8 J/mol·K**, held constant |

Against **IAPWS R11-24** (2024, which replaced R11-07; Arcis et al., *J. Phys. Chem. Ref. Data* 53, 023103),
pKw at saturation, Table 3, stated uncertainty 0.05:

| °C | 0 | 25 | 50 | 75 | 100 |
|---|---|---|---|---|---|
| IAPWS R11-24 | 14.95 | 13.99 | 13.26 | 12.70 | 12.25 |
| the model | 14.937 | 13.995 | 13.275 | 12.724 | 12.303 |

Gate: within 0.06 at each, `measured: water's ionisation constant is IAPWS R11-24's`.

**Pitzer's parameters** (`solutions.json`'s pairs), 25 °C, α 2, b 1.2. From Pitzer and Mayorga, *J. Phys. Chem.*
77, 2300 (1973), the LBL preprint's tables, read:

| Pair | β0 | β1 | Cφ | Valid to |
|---|---|---|---|---|
| Na⁺/OH⁻ (Table I) | 0.0864 | 0.253 | 0.0044 | 6 mol/kg |
| Na⁺/SO₄²⁻ (Table VI) | 0.01958 | 1.113 | 0.004974 | 4 mol/kg |

- Table VI prints Na⁺/SO₄²⁻ as (4/3)β0 0.0261, (4/3)β1 1.484 and (2^(5/2)/3)Cφ 0.00938. The β0, β1 and Cφ
  above are those divided back.
- There are no mixing terms (θ, ψ), as for the other pairs.

Mean activity coefficients, the gate at 2.5 % (`measured: sodium hydroxide's and sodium sulfate's mean
activity coefficients`):

| Solution | Source | γ± |
|---|---|---|
| NaOH 0.5 mol/kg | Hamer and Wu, *J. Phys. Chem. Ref. Data* 1, 1047 (1972), Table 19 | 0.685 |
| NaOH 1.0 mol/kg | Hamer and Wu, Table 19 | 0.674 |
| Na₂SO₄ 0.1 mol/kg | Goldberg 1981, *J. Phys. Chem. Ref. Data* 10, 671 | 0.4457 |
| Na₂SO₄ 0.5 mol/kg | Goldberg 1981 | 0.2684 |
| Na₂SO₄ 1.0 mol/kg | Goldberg 1981 | 0.2040 |

**The pH** is derived, not stored (GAME_SPEC §9). It is −log₁₀ of the hydrogen ions' activity:
- Their molality is what is left of the acid's over the base's, and water's own ions solve
  (m_H + x)(m_OH + x)·γ_H·γ_OH = Kw·a(H₂O).
- Each γ is Pitzer's single-ion coefficient: a convention, as every single-ion activity is.
- The acid's fitted activity gives 0.01 mol/kg sulfuric acid a pH of 1.86, against about 1.87 measured. There,
  the bisulfate holds a share of the hydrogen back.

**Not used (not verified):** the CRC's limiting diffusion coefficients of Na⁺ and OH⁻ (1.334e-9, 5.273e-9 m²/s)
could not be read from the CRC page. They are not needed: no surface reaction of these ions is modelled.

## Precipitation and gas (Stage 44)

Copper hydroxide, the precipitate a base brings out of copper sulfate; its turning into copper oxide when
heated; malachite dissolving in an acid, its carbonate leaving as carbon dioxide (GAME_SPEC §9). All of it was
read 2026-11-24.

**Copper hydroxide's thermodynamic row**, `copper_hydroxide`, Cu(OH)₂(s). From Puigdomenech and Taxén,
*Thermodynamic data for copper* (SKB TR-00-13, 2000), Table 2, p. 70, which takes it from Beverskog and
Puigdomenech 1997:

| Quantity | Printed | Used |
|---|---|---|
| ΔfG° | −359.92 kJ/mol | (with S°, gives ΔfH°) |
| S° | 87.0 J/mol·K | **87.0** |
| Cp | 86.99 + 23.26e-3 T − 0.54e6 T⁻² | **87.85** at 25 °C, held constant |
| ΔfH° | — | **−443.99** kJ/mol, from ΔfG° and CODATA's entropies of Cu, O₂ and H₂ |

- **Why not NBS or JANAF.** NBS 1982 (p. 2-154) gives Cu(OH)₂ only ΔfH° −449.8, with no ΔfG°, S° or Cp.
  JANAF (1966, Cu-014) gives −450.366, S° 108.366: with it the hydroxide is 7.2 kJ *more* stable than CuO and
  water, and its log \*Ks would be 6.41, against every measured solubility below.
- **The same source gives the demo's CuO.** Its CuO(cr), ΔfG° −128.29 and S° 42.6, is the game's CuO row
  (NIST: Chase, ΔfH° −156.06, S° 42.59). Robie and Hemingway 1995 (USGS Bull. 2131, p. 188): tenorite −156.1,
  42.60.
- **So the hydroxide is metastable.** Cu(OH)₂ → CuO + H₂O(l) is −5.51 kJ/mol (from minteq's constants −5.88,
  from wateq4f's −5.82). Cudennec and Lecerf 2003 (*Solid State Sciences* 5, 1471; the HAL author version): the
  hydroxide turns into the oxide, slowly in water, fast in a strong base.

**The gate: the solubility constants**, `measured: the tables' solubility constants of copper hydroxide and
copper oxide are the evaluated ones`. log \*Ks of M + 2 H⁺ → Cu²⁺ + water at 25 °C, I = 0, through the game's
own CuSO₄(aq) and H₂SO₄(aq):

| Solid | minteq.v4 (NIST SRD 46) | wateq4f (Ball and Nordstrom 1991) | llnl.dat | the model | Gate |
|---|---|---|---|---|---|
| Cu(OH)₂ | 8.674 (ΔrH −56.42 kJ) | 8.64 (−15.25 kcal) | — | **8.551** (ΔrH −54.39) | 0.15 |
| CuO | 7.644 (ΔrH −64.87) | 7.62 (−15.24 kcal) | 7.656 | **7.585** (ΔrH −56.49) | 0.1 |

- The solubility product follows: log Ksp = 8.551 − 2 × 13.995 = **−19.44**, Ksp 3.6e-20 (from minteq's 8.674,
  −19.32).
- Schindler et al. 1965 (*Helv. Chim. Acta* 48, 1204), the measurement itself, is behind a paywall: not read.
- Measured in pure water (Cudennec and Lecerf 2003): Cu(OH)₂ 1.3e-5 mol/L, CuO 2e-7 mol/L.

**Density**, 3.93 g/cm³: the Handbook of Mineralogy's spertiniite, D(meas) 3.93(2), D(calc) 3.94. The cell
Fukuda et al. cite (Oswald et al. 1990) gives 3.949.

**A precipitate's grain**, `grain_um` 0.3 (calibrated). Fukuda, Favergeon and Koga's copper hydroxide (below) had
a BET area of 5.28 m²/g, needles 3 to 5 µm long. The sphere of that area at 3.93 g/cm³ is 6/(ρ·A) = 0.29 µm.
A precipitate made in a beaker is not that sample, so this is the size it is given, not a measurement of it.

**Copper hydroxide into copper oxide**, `hydroxide_dehydration`, Cu(OH)₂(s) → CuO(s) + H₂O(g), first order.
Fukuda, Favergeon and Koga, *J. Phys. Chem. C* 123, 20903 (2019; the HAL version), quoting their 2018 fit in dry
N₂, three steps in sequence:

| Step | Ea kJ/mol | ln(A / s⁻¹) |
|---|---|---|
| induction | 196.8 ± 16.7 | 54.3 ± 5.1 |
| **surface reaction** | **127.0 ± 6.0** | **32.9 ± 1.8** |
| phase boundary | 124.6 ± 6.0 | 31.4 ± 1.8 |

- The game takes the surface reaction as the whole: prefactor e^32.9 = 1.9448e14 /s, Ea 127.0 kJ/mol.
- Water vapour slows it, by [P₀/p(H₂O)]^0.41 in their data. In the game, steam over it lowers its affinity,
  through the same steam's activity.
- What follows: a half-life of **2 years at 25 °C**, under water as dry (Cudennec: "can stay several months
  in pure water at room temperature"); **36 min at 100 °C**; **17 s at 150 °C**; their mass loss begins at
  about 420 K.
- Gate: `measured: copper hydroxide turns to oxide at Fukuda's first-order rate`, at 400 K in dry nitrogen.
- **Not modelled:** in a strong base the hydroxide dissolves as Cu(OH)₄²⁻ and comes back as CuO, "very
  fast" (Cudennec). No rate was found, so a boiled suspension in excess base blackens as slowly as in water.

**Malachite in sulfuric acid**, `malachite_dissolution`, Cu₂CO₃(OH)₂(s) + 2 H₂SO₄(aq) → 2 CuSO₄(aq) + CO₂(g) +
3 H₂O(l), the surface law. **Nicol 2018**, *Hydrometallurgy* 177, 214 (the Murdoch accepted manuscript): pure
gem malachite, sieved, 1 g in 600 mL, 580 rpm, 0.033 to 0.15 M acid, 25 to 45 °C.
- A shrinking particle controlled at its surface: 1 − (1 − X)^⅓ = t/τ, τ ∝ R.
- Order 0.65 in [H₂SO₄], first order in the proton's activity; Ea **53.6 kJ/mol** (eq. 4: exp(−6447/T)).
- Eq. 4: dR/dt = A exp(−6447/T) C^0.65, **A 1.44e7 cm/s** with C in mol/cm³. His k = 1.05e-4 cm/s is A·exp·ρ.
  "4.1 × 10⁻⁷ mol cm⁻² s⁻¹" in 0.2 mol/L acid at 25 °C is malachite's flux by his density; Kopylov and
  Orlov 1964 measured 3.6e-7.
- The game's prefactor is that shrinking rate over its own molar volume (3.8 g/cm³), with C in mol/kg:
  1.44e5 m/s × (1e-3)^0.65 × 17186 mol/m³ = **2.7767e7 mol/m²/s**, Ea 6447 R = **53.603 kJ/mol**, order 0.65 in
  the acid's molality.
- At 0.2 M and 25 °C: 3.97e-3 mol/m²/s (his 4.1e-3; Kopylov and Orlov's 3.6e-3).
- Gate: `measured: malachite dissolves in sulfuric acid at Nicol's surface rate`, at 0.1 and 0.2 M, 25 and 45 °C.
- Bingöl and Canbazoğlu 2004 (*Hydrometallurgy* 72, 159) is behind a paywall: not read.
- Transport in series with it (GAME_SPEC §7) takes over for coarse grains in still acid. Nicol's grains were
  kept in suspension at 580 rpm.

**Colour** (calibrated): no measured spectrum of copper hydroxide was found. The Handbook of Mineralogy says
"blue to blue-green", strongly pleochroic. The game gives it a diffuse reflectance of 0.18 with a band at
480 nm, 75 nm wide, peaking at 0.6 above it: a pale blue, lighter and a little greener than the pentahydrate.

**Not used (not verified):** an absorption peak at 600–650 nm on an AI-generated page, rejected.

## Boiling's bubbles (Stage 45)

What a vessel's heated floor does (GAME_SPEC §11): its natural convection, the onset of its bubbles, how
large they leave, how fast they rise, how fast they condense in a cooler bulk, and what they do to light.
`data/boiling.json`, all of it read 2026-11-24.

**Water's properties** (Stage 675, `tools/water_air.py`; ctest `water_air_rows`): saturated liquid water, 0.01 to 147 °C (ρ, cp, k,
α, ν, Pr, β), computed from the releases of the International Association for the Properties of Water and Steam: **IAPWS-IF97**
(R7-97(2012)), region 1's eq. (7), at region 4's saturation pressure, eq. (30); the viscosity's, 2008 (R12-08), eqs. (10) to
(12); the thermal conductivity's, 2011 (R15-11), eqs. (15) to (25), its industrial form. Each says: "Publication in whole or in
part is allowed in all countries provided that attribution is given to the International Association for the Properties of Water
and Steam". The tool is held to each release's own check values, to a part in a million. High confidence. The rows are the core's
(`chem::solvent_at`), for a column's buoyancy and conduction as well as the bubbles. Read between rows.
Until Stage 675 they were Lienhard, *A Heat Transfer Textbook* 6.00, Table A.3, whose terms do not let the game pass it on. The
conductivity is up to 1 % lower (the 2011 formulation), the viscosity up to 0.5 %, the rest within 0.1 %; the expansion within
2 % from 12 °C up, and by 0.03 × 10⁻⁴ a kelvin about 4 °C, where it passes through nought.

**Surface tension**, `surface_tension` (Stage 1452: the core's, `data/flow.json` `tension`, the IAPWS release itself: its one home; it stood here in `data/boiling.json` too, the same numbers in mN/m): Lienhard's **eq. 9.2a** (IAPWS), σ = 235.8 (1 − T/Tc)^1.256 [1 − 0.625
(1 − T/Tc)] mN/m, Tc 647.096 K: 58.9 mN/m at 100 °C (his Example 9.2's 0.0589), 72.0 at 25 °C.

**Natural convection off the floor** (code, `lab::bubbles::convection`): a plate heated from below, facing up,
the length A/P (Lloyd and Moran 1974).
- Below Ra = 1e7: Lienhard **eqs. 8.37a–b** (Raithby and Hollands): Nu = 0.560 Ra^¼ / [1 + (0.492/Pr)^9/16]^4/9,
  and where Nu < 10, Nu = 1.4 / ln(1 + 1.4/Nu). The text extracted from the PDF loses the fraction bars; read
  as these, each tends to the other's limit (1.4/ln(1 + 1.4/Nu) → Nu at large Nu), and the Prandtl factor
  divides, as in every Churchill–Usagi form.
- (Stage 73, read again 2026-11-27: p. 436, "If Nu_L* ≲ 10, the b.l.s will be thick, and the result should be
  corrected as follows", 8.37b; "These equations are recommended for 1 < Ra_L* < 10⁷.") The corrected form tends to
  8.37a's as Nu + 0.7, not to Nu: 7 % more at 10, 2.5 % at Ra = 10⁷ (Nu about 30). Taken only under 10, it left
  a step down of 7 % there, and a floor under half its glass two surfaces within it (Stage 72's test: 8 floors of
  1,728). The game takes the correction at every Nusselt number (`walls::unstable_plate`, design: Lienhard's
  "≲ 10" read as where it matters, not where it stops). The hand-over to 8.35 at Ra = 10⁷ steps up 2 to 6 %
  (Lienhard gives no blend); a step up leaves the surface one.
- Above: **eq. 8.35**, Nu = 0.14 Ra^⅓ (1 + 0.0107 Pr)/(1 + 0.01 Pr).
- Against Lloyd and Moran's 0.54 Ra^¼ (measured by mass transfer, Sc 2200): within 10 % at water's Prandtl
  numbers. A 66 mm beaker floor at 4 K: Ra 1.3e6, h 650 W/m²K.

**The onset** (the floor's surface, calibrated): a bubble starts where the floor's largest cavity holds a
nucleus, 2σ/r = a_w p_sat(T) − p (Lienhard **eq. 9.1**). No measured onset superheat on glass was found. Lienhard's
**Example 9.1** pairs 8 K of superheat with a cavity of 0.0035 mm, and the game gives glass that cavity:
`cavity_um` 3.5. Chang's boiling-point experiments (Cambridge HPS, "The Myth of the Boiling Point") show water
in Pyrex beakers boiling above 100 °C, up to about 101 °C in the bulk; boiling stones bring it back. A bulk that
superheats is not modelled yet (GAME_SPEC §20).

**Nucleate boiling**: Rohsenow, Lienhard **eq. 9.4**: c_p ΔT/(h_fg Pr^s) = C_sf [q/(μ h_fg) √(σ/g Δρ)]^0.33.
- Table 9.2 gives C_sf for water on copper and platinum 0.013, nickel and brass 0.006, s = 1.0; none for glass
  (Pioro 1999's fuller table was not read). Glass takes **0.013** (calibrated), s 1.0.
- Gate: Lienhard's **Example 9.2**: C_sf 0.016 at 22 K gives 800 kW/m² (his Fig. 9.2's heater).
- Its typical error is 100 % in q and 25 % in ΔT (Lienhard).

**A bubble's size as it leaves**: **Fritz** (1935), d = 0.0208 θ √(σ/(g Δρ)), θ in degrees (as quoted in
"Life beyond Fritz", arXiv:2406.01989, eq. 9). No contact angle of water on lab glass was found; **45°**, Fritz's
own for water (calibrated): 2.34 mm at 100 °C.

**Its rise**: **Baz-Rodríguez et al. 2012** (*Rev. Mex. Ing. Quím.* 11, 269), eq. 1, V = (V₁⁻² + V₂⁻²)^−½: V₁
the potential flow's with its viscous correction (eqs. 2, 6), V₂ Lehrer's wave analogy, √(3σ/ρd + g d/2)
(eq. 8). Against measured pure water: their speed's extrema lie at about 0.15 and 0.65 cm across (Mendelson
1967, Loth 2010), theirs at 0.17 and 0.67; the game's at 0.161 and 0.665 cm, a peak of 34 cm/s
(`measured: a bubble's rise peaks near 0.15 cm`).

**Its condensing**: **Chen and Mayinger 1992** (*Int. J. Multiphase Flow* 18, 877), Nu = 0.185 Re^0.7 Pr^0.5,
400 < Re < 1e4, read in Herry et al. (MHMT 2024), not in the paper itself. A bubble shrinks as
dd/dt = −2 h ΔT_sub/(ρ_v h_fg), and is gone at 5 % of its first diameter. Below Re 400 (its last moments) the
correlation is used past its range. Isenberg and Sideman 1970, Warrier et al. 2002, Kim and Park 2011 and
Kalman 2003 are behind paywalls: not read.

**What they do to light**: bubbles far larger than the wavelength have an extinction efficiency of **2** (Flatau
et al. 2000, citing Bohren and Huffman), and scatter with little spectral dependence (Piskozub et al. 2004). Their
scattering goes mostly forward: the asymmetry parameter g is about **0.85** for bubbles in water (Flatau et al.
2000, m = 0.75 averaged over size parameters 100 to 300; a 2 mm bubble's is about 1.5e4, so medium confidence).
The game's bubbles are a haze of what their scattering turns away from its path, the reduced extinction
2 · (1 − g) · n · πd²/4 (the similarity relation): the light they bend a little goes on with the rest. They are a
**scatter medium** in `data/optics/media.json`'s scatterers, `bubbles`: a single-scattering albedo of 1 at every
wavelength (they absorb nothing), an efficiency of 2 and an asymmetry of 0.85; the pass reads the albedo as a
row of a vessel's spectra, as it reads every other medium's.

**Water's own boiling** is the table's (GAME_SPEC §8): the floor's boiling point is the table's saturation at the
pressure there, the room's plus ρ g h, lowered by the solution's water activity.

## Boiling over (Stage 768)

How far a boiling liquid swells with its own vapour (GAME_SPEC §11 Boiling over), `data/boiling.json`'s
`drift_flux`, read 2026-12-22 (standard results of two-phase flow, quoted in every text on it: Wallis, *One-dimensional
Two-phase Flow*, 1969, ch. 4 and 9; Collier and Thome, *Convective Boiling and Condensation*, 3rd ed., 1994, §2.3).

- **The drift flux**: Zuber and Findlay, "Average volumetric concentration in two-phase flow systems", *J. Heat
  Transfer* 87 (1965) 453–468: the vapour's share of the volume is a = j_g / (C0 j + v_gj), j the mixture's volumetric
  flux; where the liquid is still (a pool boiling, its liquid not flowing through), j = j_g. **c0 = 1.2**, their
  distribution parameter for a round tube.
- **A bubbly flow's drift**, **bubbly = 1.53**: v_gj = 1.53 (g σ Δρ / ρ_l²)^¼, Harmathy, "Velocity of large drops and
  bubbles in media of infinite or restricted extent", *AIChE J.* 6 (1960) 281–288, the coefficient Zuber and Findlay
  take for churn-turbulent bubbly flow: water at 100 °C, 0.240 m/s.
- **A slug's**, **slug = 0.35**: a long bubble filling a vertical tube rises at 0.35 sqrt(g D) through still liquid,
  Dumitrescu (*ZAMM* 23, 1943, 139–149: 0.351) and Davies and Taylor (*Proc. R. Soc. A* 200, 1950, 375–390: 0.328,
  read as 0.35 in Wallis's eq. 9.2): 0.17 m/s in a 25 mm tube. The game's drift is the faster of the two, a bubbly
  flow's in all but the widest of its vessels (a slug's passes it in a bore over 48 mm).

## Bumping (Stage 802)

Water held from boiling in its bulk, and its burst (GAME_SPEC §11 Bumping), `data/boiling.json`'s `bumping`, read
2026-12-22.

- **How far over its boil it stands**, **held_k = 7**: H. Chang, *The Myth of the Boiling Point*, its degassed-water
  experiments (sites.hps.cam.ac.uk/boiling/degassed_desc.htm): water boiled and cooled in clean glass "easily" reaches
  107-108 °C, stands at 105-106 °C without bubbling, and bumps violently; after De Luc's, whose water degassed by weeks of
  shaking reached 112.2 °C (DeLuc_boiling.htm). A demonstration, not a paper: the one measurement of water in glass found.
  With a fresh boiling chip or a stirrer it holds 1-5 K (Ferrari et al., *Molecules* 20 (2015) 21672, organics: quartz
  chips 1-2 K, a stir bar 2-5 K): the game's floor then nucleates as before (its own Hsu onset), not held.
- **Its air's share for a nucleus**, **air_sites = 0.74**: Steinke and Kandlikar, *Int. J. Heat Mass Transfer* 47
  (2004), water in copper channels at one atmosphere: at 8.0 ppm of dissolved oxygen it nucleated early (a wall at
  90.5 °C), at 5.4 and 1.8 ppm not until 100 °C; of 9.09 mg/L at saturation at 20 °C (Benson and Krause, *Limnol.
  Oceanogr.* 29 (1984) 620): between 0.59 and 0.88, the middle taken. Boiling strips it: at 100 °C water holds about
  1e-5 of the air its steam carries (Battino, Rettich and Tominaga, *J. Phys. Chem. Ref. Data* 13 (1984) 563, Table 58),
  so a liquid boiled is degassed (no time is taken for it: none was found). Boiling chips are spent once boiled and cooled
  (Nichols, *Organic Chemistry Lab Techniques*, §1.4B: "Boiling stones cannot be reused").
- **How long its superheat takes to boil off**, **diffusivity_m2_s = 1.68e-7**: a bubble in a superheated liquid grows
  as R = 2 sqrt(3/π) Ja sqrt(α t), its heat drawn from the liquid about it (Plesset and Zwick, "The growth of vapor
  bubbles in superheated liquids", *J. Appl. Phys.* 25 (1954) 493-500), Ja = ρ_l c ΔT / (ρ_v L); the burst lasts as long
  as one takes to grow to half the liquid's depth. α = k / (ρ c) of water at 100 °C and one atmosphere: k = 0.6791 W/m·K
  (Huber et al., IAPWS 2011, *J. Phys. Chem. Ref. Data* 41 (2012) 033102), ρ = 958.4 kg/m³ and c = 4216 J/kg·K (IAPWS-95,
  NIST Chemistry WebBook): 1.68e-7 m²/s.

## Foam (Stage 881)

How much foam a soap holds up on a boiling liquid (GAME_SPEC §11 Foam), `data/boiling.json`'s `foam`, read 2026-12-23.
Gated at its source's conditions in `native/tests/game/test_foam.cpp`; every step past them is a row of
`data/simplifications.json` (`foam_from_a_lifetime`).

- **The foam's half-life**, **half_life_s = 360**: Thakore, Ren, Voytek, Wang, Wang and Polsky, "High Temperature
  Stability of Aqueous Foams for Potential Application in Enhanced Geothermal System (EGS)", *Proc. 46th Workshop on
  Geothermal Reservoir Engineering*, Stanford, 15–17 February 2021, SGP-TR-218
  (pangea.stanford.edu/ERE/db/GeoConf/papers/SGW/2021/Thakore.pdf). A nitrogen foam of 1 wt% sodium dodecyl sulfate (35
  mM, past its CMC) injected into a sapphire-windowed cell in an oil bath and filmed: the time its height takes to fall
  to half, the mean of three runs. Their Fig. 4A (100 °C, 100 psi, their lowest pressure), the bar read off the plot
  against its axis: **6.0 min**, ± 0.25 min (their error bars some 5 %). At 200, 300 and 400 psi it reads 9.0, 10.5 and
  15 min (the higher the pressure, the longer it stands). The game's lifetime is the half-life over ln 2, 519 s: a first
  order collapse.
- **Its gas share**, **gas_share = 0.95**: the same foams' quality (the gas's share of the volume injected).
- **Bikerman's foaminess** (Bikerman, *Trans. Faraday Soc.* 34, 1938, 634; *Foams*, Springer, 1973): the most foam a
  steady flow of gas holds up is Σ = V/Q. With a first order collapse, V/Q at its steady state is the lifetime itself, so
  Σ is not a number of its own. A foam column's (Çavdar, Karakashev, Donchev, Yotova and Ozdemir, "Ion-specific effects on
  the bubble coalescence in aqueous medium", *Physicochem. Probl. Miner. Process.* 61(3), 2025, 204586, a KRÜSS DFA100,
  40 mm, air at 0.2 L/min for 60 s) was read: its SDS is 0.05 mM and less (a frother's range, under its CMC by a hundred
  and more), so it gates nothing here.
- **The soap's CMC** is Stage 605's (Sodium dodecyl sulfate, below): Flockhart's 15 to 40 °C, its parabola carried to
  100 °C (20 mM; a 2026 fit to measurements to 80 °C, Lee and Kim, arXiv 2610.00532, a preprint, gives 15 mM there).

## Every landing drawn (Stage 1087)

`data/drops.json` `fall_absorbance_times` (design, not measured) was a falling drop's mask drawn at 3 times its
liquid's own absorbance over its width. (Stage 1190: removed. The drop is the pass's own body, at its liquid's own
absorbance through its own thickness, as it hung; the user found the darker mask "flat and cartoonish".)

## Nickel sulfate (Stage 47)

Green nickel sulfate in solution, `nickel_sulfate_aq`: the second coloured liquid, for a column that holds two apart
(GAME_SPEC §6). In solution only: no solid nickel salt is made. All of it read 2026-11-24.

| Datum | Value | Source | Gate |
|---|---|---|---|
| Ni's atomic weight | 58.693 (abridged; 58.6934(4)) | CIAAW | molar masses |
| NiSO4 "ai" ΔfH°, S° | −963.2 kJ/mol, −108.8 J/mol·K (ΔfG° −790.3) | NBS 1982, p. 2-167; the sum of Ni²⁺ "ao" (−54.0, −128.9, p. 2-166) and SO₄²⁻ | the cited rows |
| Its heat capacity | 15.09 J/mol·K, a stand-in (211.81 until Stage 341) | NBS gives none: copper sulfate's (calibrated) | |
| Pitzer's pair Ni²⁺/SO₄²⁻ | β0 0.1702, β1 2.907, β2 −40.06, Cφ 0.0366, α1 1.4, α2 12 | Pitzer and Mayorga 1974 (LBL-2282, Table I), to 2.5 mol/kg | γ± against the CRC's 0.150, 0.105, 0.063, 0.043 at 0.1, 0.2, 0.5, 1.0 mol/kg, within 5 % |
| Ni²⁺'s diffusion at infinite dilution | 6.61e-10 m²/s | the CRC (Vanýsek): ½Ni²⁺ λ 49.6, D 0.661e-5 cm²/s, read second-hand (a search snippet); RTλ/zF² gives 6.60e-10 | |
| Its apparent molar volume | 0.81 cm³/mol | Krumgalz, Pogorelsky and Pitzer 1996 (JPCRD 25, 663), Table 5: V° −15.22 and its Pitzer volume terms, at 1 mol/kg (the game holds one volume; at 0.5 mol/kg the source's is −2.66) | density at 1 mol/kg 1.1504 g/cm³, within 0.3 % |
| Its colour | three Gaussian bands in wavenumber, 25 381, 15 385, 13 928 cm⁻¹ (FWHM 2200, 1800, 1800; peaks 4.72, 1.504, 1.815) | Shigematsu et al. 1960, Table 1: 394 nm 4.72, 650 nm 1.80, 718 nm 2.06 L/mol/cm (Ni²⁺ in water and in sulfuric acid alike); the widths read from his Fig. 1 (calibrated); Burke et al. 1972 (J. Res. NBS 76A, 469): 5.15 at 394 nm in sulfate | each maximum within 3 to 5 %, and within 10 % of Burke's |

**A fault found on the way.** Pitzer's third-virial term in the game read 2 m_c m_a (B + Z C), with Z over every
ion, where it is m_c m_a (2B + Z C) (Pitzer 1991). C counted twice. No pair with a Cφ had been gated where it
shows: copper sulfate's and the acid's Cφ are 0, and sodium hydroxide's and sulfate's are small. Nickel sulfate's
γ± at 1 mol/kg read 9 % over the CRC's, 5.6 % over Pitzer and Mayorga's own. Fixed in Stage 47; the sodium salts'
gates (Stage 43) hold as before.

## Measured kinetics (Stage 23)

Each rate from a measurement, read 2026-11-21, with an oracle test at the source's own conditions
(`native/tests/test_measured.cpp`). The fits were made through the model itself: its own
solubility, activities and affinity (GAME_SPEC §7).

| Process | Law | Parameters | Source and fit | Confidence |
|---|---|---|---|---|
| Malachite decomposing | first order in malachite | 6.05e11 /s, Ea 147.6 kJ/mol | Aoki, Yamamoto and Koga, *PCCP* 23, 15107 (2021), ESI Table S2: the second, main step (about 75% of the mass loss; Šesták–Berggren exponents m −0.13, n 1.04, p 0.75, close to first order), 5 mg in dry N₂. The first step (1.15e12 /s, 25% of the loss) is left out. Oracle: their isothermal run at 498 K, α = 0.99 after 589 min (ESI Fig. S8): 0.9991 | high |
| CuO dissolving in sulfuric acid | at the surface, half order in the acid's molality; transport in series | 1.1417e8 mol/m²/s, Ea 69 kJ/mol | 2.5e-7 mol/cm²/min (4.17e-5 mol/m²/s) in 0.2 M acid at 25 °C, a rotating disk (Nicol and Akilan, *Hydrometallurgy* 178, 7, 2018, Table 4, citing Majima et al., *Metall. Trans. B* 11, 209, 1980); half order in H⁺ for H₂SO₄, surface controlled, independent of agitation (Majima's abstract). k(25 °C) = 4.17e-5 / 0.2^½ = 9.317e-5; Ea the middle of the abstract's 52–86 kJ/mol across four acids (which is sulfuric acid's is not said). Oracle: 4.17e-5 at Majima's conditions, twice it at four times the acid, stirring under 1% faster for 10 µm grains | **low**: second-hand, the table's time unit doubtful (its malachite entry is five times another of Nicol's), and the order is in H⁺'s activity there, the acid's concentration here |
| Pentahydrate growing and dissolving | at the surface, transport in series | 3.105e8 mol/m²/s, Ea 58.79 kJ/mol | Tanimoto, Kobayashi and Fujita, *Kagaku Kogaku* 27, 424 (1963): the surface step N = kr (C − C_s), kr = 0.030, 0.063, 0.120 m/h at 20, 30, 40 °C (Table 1), in series with mass transfer (Eqs. 3, 4, 13). Fit: k_s = kr ΔC / f(A) at 1% over the model's saturation at each temperature (0.01027, 0.02349, 0.04789 mol/m²/s), then Arrhenius through the three (within 2.2%). Oracle: kr ΔC at each, within 3% | high for 20–40 °C; used at every temperature |
| Pentahydrate nucleating | with the above | 0.3269 per kg of water per second × (S − 1)^3.109, S = e^(A/RT) | Sheng, PhD thesis, Leeds (2012), Table 5.2: induction times 6,120–7,200 s at S = 1.080 (26 °C), 10,600–20,000 s at 1.058 (27 °C), 68,000–84,000 s at 1.036 (28 °C), a litre saturated at 30 °C. Fit: each as one nucleus in 0.98 kg of water over the geometric mean time; S converted to the model's activity ratio at Sheng's concentration (the model's own S there is 1.0787, 1.0585, 1.0387). Least squares through the three (within 12%) | **medium, a lower bound**: a nucleus must grow before it is seen, so the true rate is higher; extrapolated far past S = 1.09. Lyall et al. (2004) give a metastable zone of 3–4 °C at 0.2–0.55 °C/min and an order near 1.7; Tanimoto et al. (1962) first nucleation near 3.5 wt% over saturation |
| Seeds (Stage 66): the crystals bred by stirring (secondary nucleation) | with the above, where the crystals grow and the cell is stirred | 1.2e11 per second per (W/kg of the stirring) per kg of the crystals × (S − 1)^1.7 (2e10 until Stage 509, with every crystal at their mean size, which gave them more surface than they have: made again to the same target, half the excess out at 15.6 min against 15.7, the mean crystal 54 µm against 90); each fragment a count (Stage 125; until then a quantum of the solid: `chem_tool study seed` alike, 1.57 g of 1.94 at 20 min) | Searched and not found measured in an open source: Ishii and Fujita, *Chem. Eng. J.* 21, 255 (1981), primary and secondary rate constants against the impeller's Reynolds number, and Garside and Davey, *Chem. Eng. Commun.* 4, 393 (1980), are paywalled; Tanimoto et al. (1962), seeded cooling at 140–780 rpm, is a scan whose abstract gives only a correlation of the sudden crystallization's point. The form is the textbook one, B = k ε M_T σ^b (Garside and Davey: the rate linear in the stirrer's dissipation; the crystals' mass to the first power, the usual exponent); b = 1.7, the nucleation order Lyall et al. (*Ind. Eng. Chem. Res.* 43, 4947, 2004, abstract) measured for the pentahydrate cooled while stirred. k set so the lab's stirrer (0.01 W in 100 g of water, 0.08 W/kg) has a 10 mg seed set out a solution 5 % over saturation at 25 °C half in about a quarter of an hour and all of it within half an hour (`chem_tool study seed`: 1.57 g of 1.94 at 20 min, 2.2 million crystals of 90 µm at 40), against a single seed's growth alone, 35 mg in two hours. Check: Justel, Camacho, Taboada and Roberts (*J. Cryst. Growth*, 2019, Table 1): 95–98 % of a stirred, cooled crop of the pentahydrate under 100 µm | **calibrated**: a design target; the time a seeded solution takes is the stage's lesson, its order the measured one. Unstirred, none are bred (a seed hung in a still solution grows alone, as a grown crystal does) |
| The trihydrate, monohydrate and anhydrous salt growing, dissolving and nucleating | surface, with nucleation | the pentahydrate's | no source gives them apart | **calibrated**: assumed equal |
| The hydrates losing water, 5 → 3, 3 → 1, 1 → 0 | first order | Ea 71.26, 112.12, 165.23 kJ/mol; prefactors 1.926e8, 1.1198e13, 2.4291e14 /s | Ea: Cheng et al., *J. Therm. Anal. Calorim.* 135, 2697 (2019), abstract (n-th order, Ozawa and nonlinear regression; n 0.09, 0.18, 0.90). Each prefactor puts the step's first-order peak, k = β Ea / (R Tp²), at its DTG peak at 10 °C/min: 363.14, 393.39, 529.08 K (Yu Yuye, *Asian J. Chem.* 19, 2023, 2007, Table 2, 5–10 mg in flowing nitrogen). Cheng's own log₁₀ A (8.40, 13.23, 15.09) are within a factor of 1.3, 1.5 and 5.1 of these | medium |

| Transport | Value | Source | Check |
|---|---|---|---|
| Ions' diffusion coefficients in water at infinite dilution, 25 °C (`data/solutions.json`, `diffusion`) | H⁺ 9.31e-9, Cu²⁺ 7.33e-10, SO₄²⁻ 1.07e-9 m²/s | Li and Gregory, *Geochim. Cosmochim. Acta* 38, 703 (1974), Table 1 | Nernst–Hartley gives CuSO₄ 8.70e-10 and H₂SO₄ 2.61e-9 m²/s: `measured: water's viscosity, and the ions' diffusion` |
| Water's viscosity, 0.01–150 °C (`data/solutions.json`, `viscosity`) | 17 points, 1.7902 mPa·s at 0.01 °C to 0.18262 at 150 °C; 0.88997 at 25 °C | NIST Chemistry WebBook, fluid properties at 0.5 MPa (Huber et al., IAPWS 2008, *J. Phys. Chem. Ref. Data* 38, 101, 2009), read 2026-11-21 | 45 °C read between points, 0.5973, against the WebBook's 0.59584 (0.25%) |
| The Sherwood number (Stage 57; until then 2, times 3 stirred, calibrated) | Sh = 2 + 0.4 (ε d⁴ / ν³)^(1/4) Sc^(1/3), ε the stirring's dissipation per kg of the liquid (the lab's, Stage 49), ν and Sc from the viscosity above and each species' diffusion; 2 at rest | Sano, Yamaguchi and Adachi, *J. Chem. Eng. Japan* 7(4), 255–261 (1974): suspended particles of 60–1100 µm (ion-exchange beads; dissolving granules of benzoic acid, KMnO₄, β-naphthol) in stirred vessels 9.5 to 40 cm across, within 30.8 % in Sh. Harriott, *AIChE J.* 8, 93 (1962): in agitated tanks 1.5 to 8 times a fixed sphere's at its terminal velocity | `measured: a stirred crystal dissolves by transport at Sano's Sherwood number, many times a still one's`: 25, 43 and 76 for a 0.53 mm crystal at 0.01, 0.1 and 1 W/kg |
| A crystal dissolving (Stage 57) | at transport's pace: its surface step 1000 times its growth's, in series (the copper sulfates' `dissolution: "transport"`; **calibrated**: large enough that transport sets the pace at any stirring, and the surface's factor still stops it at equilibrium) | Mullin, *Crystallization*, 4th ed. (2001): dissolution is generally diffusion controlled, growth by integration at the surface besides; for the pentahydrate even growth is 58 to 99 % transport's (Leeds, *Crystallisation of copper sulphate pentahydrate from aqueous solution in absence and presence of sodium chloride*, 2019) | `measured: a crystal in water dissolves by transport` |

The kinetics calibrated for play before Stage 23, for the record: the oxide 1.15e6 mol/m²/s with
Ea 50 kJ/mol, times the stirring; every hydrate's growth 3e-2 mol/m²/s with no activation energy,
and nucleation 2e6 per kg per second × (S − 1)³ (about 140,000 crystals of 0.3 mm from the demo's
flask, against about 1,150 of 1.9 mm now); the dehydrations Ea 80 kJ/mol each; malachite's
prefactor 4.7e10 /s with Ea 150 kJ/mol.

Dehydration temperatures in air, for comparison: two waters lost at 63 °C, two more at 109 °C,
the last at 200 °C (Galwey and Green 1999; Wiberg 2001; as cited by Wikipedia).

## Verified densities and walls

Densities give the molar volumes of solids and liquids (GAME_SPEC §6). Retrieved 2026-11-15.

| Species | Density (g/cm³) | Source |
|---|---|---|
| H2O(l) | 0.997048 at 25 °C, 1 atm | NIST Chemistry WebBook, fluid properties (Wagner and Pruss, IAPWS-95, J. Phys. Chem. Ref. Data 31, 387, 2002) |
| CuSO4(s) | 3.603 at 25 °C | Merck, copper(II) sulfate anhydrous, product 102791 |
| CuO(s) | 6.315 | Wikipedia's infobox for copper(II) oxide (no citation there); mineral references give tenorite 5.8–6.5. **Medium confidence.** The whole of the demo's CuO is 0.57 mL |
| Cu2CO3(OH)2(s) | 3.8 | The middle of the 3.6–4.0 range for malachite (Handbook of Mineralogy, Mindat, Webmineral, as cited by Wikipedia's infobox). **Medium confidence.** 5 g is 1.3 mL of a 250 mL flask |
| Glass (wall) | 2.23 | ISO 3585. Not used: a wall takes no room inside its vessel |

Check: each molar volume the build derives is the molar mass over these, the hydrates' included:
`sources: molar masses are IUPAC's atomic weights, and molar volumes the cited densities`. The
10 % solutions of copper sulfate and sulfuric acid are as dense as measured, by their ions' volumes and Pitzer's
(Stage 427; Stage 1443: the citation mended): `sources: the 10 % solutions of copper sulfate and sulfuric acid are as
dense at 20 C as measured`.

| Wall | Cp (J/mol·K) | Source |
|---|---|---|
| Latex, as C5H8 (natural rubber, the isoprene unit, 68.119 g/mol) | 130.1 | 1.91 J/g·K, the low end of NETZSCH's 1.91–2.08 J/g·K for natural rubber (analyzing-testing.netzsch.com); another compilation gives 1.55. A 2 g balloon is 3.8 J/K. ΔHf° and S° are set to 0: a wall never reacts, so they cancel |

Malachite's sources disagree on the enthalpy of formation from the oxides: −63.2 kJ/mol
(Richardson and Brown, used here) against −52.5 ± 5.9 (Kiseleva et al., oxide-melt calorimetry).
The difference moves the temperature above which decomposition is spontaneous by about 30 K and
does not change the demo.

## Verified kinetics

| Reaction | Law | Parameters | Source |
|---|---|---|---|
| Malachite decomposition | first order in malachite | Ea = 147.6 kJ/mol; prefactor 6.05e11 /s (Stage 23, above) | Koga's, inside the 131–159 kJ/mol (31.4–38.1 kcal/mol) of Seguin, *Canadian Mineralogist* 13, 127 (1975), whose rate constants are only drawn |

**Oracle checked in Stage 5:** water's saturation properties, NIST Chemistry WebBook (IAPWS-95,
Wagner and Pruss 2002), retrieved 2026-11-16, against what the table implies:

| T (K) | NIST p_sat (kPa) | Table p_sat (kPa) | NIST ΔH_vap (kJ/mol) | Table ΔH_vap (kJ/mol) |
|---|---|---|---|---|
| 298.15 | 3.16993 | 3.167 | 43.99 | 44.00 |
| 323.15 | 12.3519 | 12.31 | 42.91 | 42.96 |
| 348.15 | 38.5954 | 38.27 | 41.81 | 41.91 |
| 373.15 | 101.418 | 99.78 | 40.65 | 40.87 |

Normal boiling point: NIST 373.1243 K; the table gives 373.586 K (100.44 °C). The difference is
steam treated as an ideal gas with a constant heat capacity.

**Oracle checked in Stage 28: boiling at a pressure.** NIST Chemistry WebBook, saturation properties
of water by pressure (IAPWS-95), retrieved 2026-11-22, printed rows (6 digits). A sealed 250 mL flask
holding 249 mL of water and nothing else stands at its saturation pressure; the model's against
NIST's, at NIST's temperature (`native/tests/test_pressure.cpp`, tolerance 2.5%; confidence high):

| T (K) | NIST p_sat (kPa) | Model, sealed (kPa) |
|---|---|---|
| 318.656 | 9.84724 | 9.817 (−0.3%) |
| 332.990 | 19.7990 | 19.70 (−0.5%) |
| 354.179 | 49.4258 | 48.93 (−1.0%) |
| 372.876 | 100.431 | 98.82 (−1.6%) |
| 392.820 | 196.604 | 191.7 (−2.5%) |

The model falls further below the steam tables as the temperature rises: steam an ideal gas with a
constant heat capacity. A sealed flask of boiling water cooled to 60 °C stands at 19.84 kPa (NIST
19.946 at 333.15 K, −0.5%).

**Oracle checked in Stage 3:** from the table the decomposition absorbs 106.5 kJ/mol and makes
321.5 J/mol·K, so it is spontaneous above about 58 °C with both gases at 1 bar: stable on the
shelf, unstable well below red heat, as observed.

**Oracle checked in Stage 2:** water's heat of vaporisation at 25 °C from the table,
44.004 kJ/mol, against CODATA's 43.99 ± 0.07.

## Unverified draft

Every value from here to the end of the file was written from memory during planning and has
**not** been checked against a reference. None is used by code. The stage that needs a row
verifies it against the CRC Handbook, the NIST Chemistry WebBook or NBS tables, records the
citation above, and only then uses it.

Confidence: **high** (well-known tabulated value), **medium** (tabulated, but sources differ or
recall is uncertain), **low** (estimate or game calibration).

### Species still to verify

| Species | M (g/mol) | ΔHf° (kJ/mol) | Cp (J/mol·K) | S° (J/mol·K) | ρ (g/cm³) | Confidence | Needed by |
|---|---|---|---|---|---|---|---|

### Oracles (test references, never inputs)

**Hydrate dissociation:** verified in Stage 19 (above). In air, onsets near 63 °C (5→3), 109 °C
(3→1) and 200 °C (1→0) (Wikipedia, after Galwey and Green 1999; one secondary source).

### Kinetics (game-calibrated)

| Process | Form | Parameters | Confidence |
|---|---|---|---|

## Optics (Stage 10)

**Verified tables** (`data/optics/`, embedded at build):

| Table | Source | Check |
|---|---|---|
| CIE 1931 2° colour-matching functions, 380–780 nm at 1 nm (`cie_1931_2deg.csv`) | CIE, as distributed by the Colour & Vision Research Laboratory (cvrl.org) | Σȳ and the white point below |
| CIE standard illuminant D65, 380–780 nm at 1 nm (`d65.csv`) | CIE, as distributed by cvrl.org | Its chromaticity under the observer above comes out (0.3127, 0.3290): `colour: the illuminant is white` |
| sRGB primaries and transfer function | IEC 61966-2-1 | White maps to (1, 1, 1) within 0.2% |
| CIEDE2000 | Sharma, Wu and Dalal (2005) | Four of the paper's test pairs to four decimals: `colour: CIEDE2000 agrees with the published test pairs` |
| Planck's law: c₁ = 2hc² = 1.191042972e-16 W·m²/sr, c₂ = 0.014387769 m·K; 683.002 lm/W | CODATA 2018; the candela's definition | A black body at 2042 K comes out at 600,000 cd/m² within 3% (the old platinum standard of light): `optics: a hot solid glows` |
| Pure water's absorption a and scattering b, 1/m (`water.csv`), 380–750 nm | NASA Ocean Optics Protocols, Rev. 4, Vol. IV, Table 1.1, Erratum 1 (Mueller 2003; oceandata.sci.gsfc.nasa.gov, read 2026-11-16): a from Sogandares and Fry (1997) at 380–390 nm, Pope and Fry (1997) 400–715 nm, Kou, Labrie and Chylek (1993) 720–750 nm; b of pure fresh water from Buiteveld et al. (1994) | 550 nm: a + b = 0.0579 /m and 700 nm: 0.6245 /m come back from the embedded spectrum; three metres look blue-green: `optics: pure water, as measured` |
| Pure water's absorption, 755–780 nm | Kou, Labrie and Chylek (1993), Appl. Opt. 32, 3531, as tabulated by omlc.org (`kou93b`, 1/cm × 100); it meets the table above at 750 nm (2.848 against 2.857 /m) | b there extended by Morel's (1974) λ^−4.32 from 0.0004 /m at 750 nm; both far outside what the eye weighs |
| Water's refractive index n(λ), 20 °C (`media.json`, `indices`) | Daimon and Masumura (2007), Appl. Opt. 46, 3811: a four-term Sellmeier formula, 182–1129 nm, as given by refractiveindex.info (read 2026-11-17) | n at 589.3 nm comes out 1.333349, the formula's own (the handbook's 1.3330 at 20 °C is 3.5e-4 below it; Stage 128: the test had held 1.3330 by its absolute margin): `refraction: the indices` |
| Borosilicate glass 3.3 (lab glassware: DURAN, Pyrex, BOROFLOAT 33): refractive index at six wavelengths, 435.8–656.3 nm; density 2.23 g/cm³ (`media.json`, `indices`) | SCHOTT BOROFLOAT 33 technical details (schott.com, read 2026-11-17): n = 1.48015, 1.47676, 1.47311, 1.47133, 1.46953, 1.46916; nd 1.47140; νe 65.41 ("reference values, not guaranteed") | A Cauchy fit (n = A + B/λ² + C/λ⁴) at build, within 2e-4 of every tabulated value; nd and νe come back: `refraction: the indices` |
| Dense flint glass N-SF11 (the prism demo; `media.json`, `materials`): a three-term Sellmeier formula, 390–2500 nm (380–390 nm extrapolated) | SCHOTT Zemax catalogue 2017-01-20b, as given by refractiveindex.info (read 2026-11-17): B 1.73848403, 0.311168974, 1.17490871; C 0.0136068604, 0.0615960463, 121.922711 µm²; nd 1.78472, Vd 25.76 | n at 589.3 nm within 5e-4 of nd; a 60° prism's least deviation comes out 2 asin(n sin 30°) − 60°: `refraction: a 60-degree prism` |
| Malachite, diffuse reflectance, 380–780 nm every 10 nm (`malachite.csv`; Stage 23) | USGS Spectral Library Version 7 (Kokaly et al. 2017, USGS Data Series 1035, doi:10.3133/ds1035; data doi:10.5066/F7RR1WDJ; public domain), splib07a Record 18922, "Malachite GDS801 synthetic" (Kremer Pigments dry powdered pigment), ASD FR spectrometer, absolute reflectance, 1 nm; spectral purity code 1a. Read 2026-11-21 from a mirror of the ASCII release (the USGS servers refused the connection), and read again independently by a second reader: the two agree at every 20 nm | Peaks at 0.40 near 520 nm as other samples do (a natural Bisbee sample 0.23, a synthetic Aldrich sample under 45 µm 0.47, ECOSTRESS C-7A 0.71: levels differ with grain size and sample). **High confidence for this sample**; a powder's level depends on its grain; every published row the model reads back: `measured: malachite reflects as the USGS library's GDS801` |
| Sand (`quartz`), diffuse reflectance, 380–780 nm every 10 nm (`quartz_sand.csv`; Stage 1811, was Stage 1753's Grand Isle dune sand) | USGS Spectral Library Version 7 (Kokaly et al. 2017, USGS Data Series 1035, doi:10.3133/ds1035; data doi:10.5066/F7RR1WDJ; public domain), splib07a Record 9302, "Quartz GDS74 Sand Ottawa": "Pure commercial quartz sand" (COLLECTION_LOCALITY "Ottawa, Canada"; donor Dennis Capron), Beckman spectrometer (BECKc), absolute reflectance, 0.2–3.0 µm; each row the library's channels straight between at its wavelength (`tools/quartz_sand_table.py`, from splib07a_Wavelengths_BECK_Beckman_0.2-3.0_microns). Read 2027-01-01 from the ScienceBase ASCII release (the sources cache `splib07a_2027-01-01/`, its README); the sample's page read from a third-party copy of the release's HTML metadata (github.com/Skylar-TyZhang/EX-spec), not checked against USGS's. The library states no grain size or XRD for it. Chosen (Stage 1811) among five measured sands drawn side by side (Grand Isle's dune sand, the DWO delta's beach sand, this, the library's crushed crystal quartz HS32, a shell sand of aragonite and calcite): the user (2026-12-31: "The new dry sand color should be brighter, try to match beach sand colors") liked this and the crushed crystal (2027-01-01) and left the pick to us; this is the sand everyone knows from a sandbox, pure quartz as the game's substance is. Grand Isle's (Stage 1753: 0.131 at 380 nm, 0.244 at 550, 0.295 at 780) drew a heap too dark | 0.315 at 380 nm rising to 0.442 at 550 and 0.542 at 780: a pale, faintly warm sand. **Measured for this sample; a sand's level depends on its source and its grain**; the grains' scattering (`data/grains.json`'s n, Mie) is unchanged, and under its liquid a bed turns back less by Kubelka and Munk's K/S over its own wet and dry scattering (GAME_SPEC §12, Wet powders as measured) | `measured: sand reflects as the USGS library's Ottawa quartz sand`, `colour: nothing named sand is grey`, `wet powders: sand under water is darker than dry, as Kubelka and Munk have it from its grains' own scattering` |
| Pink rock salt (`pink_rock_salt`), diffuse reflectance, 380–780 nm every 10 nm (`pink_rock_salt.csv`, made by `tools/pink_salt_table.py`; Stage 1805) | USGS Spectral Library Version 7 (Kokaly et al. 2017, doi:10.3133/ds1035; data doi:10.5066/F7RR1WDJ; public domain), splib07a Record 12536, "Hematite.02+Quartz.98 GDS76": "Hematite GDS27 2 wt% + 98 wt% Pure crystal quartz (less than 250 µm grain sizes)", an intimate laboratory mixture, Beckman spectrometer, absolute reflectance; each wavelength straight between the library's two channels about it. Read 2027-01-01 from the ScienceBase ASCII release (ASCIIdata_splib07a.zip); the sample's page from the copy of the release's HTML metadata (github.com/Skylar-TyZhang/EX-spec) | the mixture 0.24 from 400 to 550 nm, 0.51 at 600, 0.67 at 700. By Kubelka and Munk, F = (1 − R)²/2R = K/S: a dilute absorber in a white matrix adds to K by its mass share, so hematite's own F at 2 % is the mixture's less the matrix's (taken as the salt's 0.85; 0 or the mixture's least F instead moves no row by more than 0.003). In the salt at its share (2.28e-4, one Fe2O3 to 12,000 NaCl) and by its grains' weaker scattering, S as 1/D (`lab::mie::grain_transport`, 1.5 φ t/D): the pink salt puzzles' grains, 6.5 g in 5720 (1000 µm), over the quartz's stated bound of 250 µm, 4. The salt 0.70 from 380 to 550 nm, 0.81 at 600, 0.83 at 700: drawn pink (235, 220, 217), "pink, lightness 89"; it was 0.85 with a dip of 0.4 at 430 nm (Stage 1177's design), drawn yellow. **Its amount is the salt's and the library's; the quartz's size is a bound, not a measured size, and the factor of 4 the least it gives; the row is kept for the puzzles' grain, not made again for another size** | `measured: pink rock salt reflects as table salt's grains holding hematite`, `wet powders: pink rock salt's heap is drawn pink` |
| Copper sulfate solution, molar absorption coefficient (decadic), 350–750 nm (`copper_sulfate_aq.csv`; Stage 23) | NBS Circular 484 (K. S. Gibson, *Spectrophotometry (200 to 1,000 millimicrons)*, 1949), Table 4: the copper sulfate standard, 20.000 g CuSO₄·5H₂O and 10.0 ml H₂SO₄ (sp. gr. 1.835) a litre, 10.00 mm, 25 °C, absorbancy against the solvent, every 10 nm (after Davis and Gibson, NBS Misc. Publ. M114, 1931, Table 5: Beer's law holds from 5 to 40 g/l). Divided by 0.07986 mol/L (the salt assayed at 99.7 % of its copper) and 1 cm. Read 2026-11-21 by transcription from three scanned copies (Circular 484, NBS LC-1017 and its 1967 revision), each row checked against T = 10^−A; not read by eye here (the scans could not be rendered) | 750 nm gives 10.2, leading into 12.05 at 790 nm measured apart (Davenet et al., arXiv:2512.01458, 2025); peak near 805–815 nm (Qiu et al., PCCP 2015; Fonseca et al., J. Biomed. Opt. 22, 125007, 2017). **High confidence 550–750 nm; low below 500 nm**, where the absorbancy (0.001 to 0.009) is near its stated uncertainty (0.001). The Gaussian it replaces absorbed a third too much on the band's short side (3.9 against 2.8 at 650 nm); NBS's absorbancies from the model's own spectrum, 380–750 nm, and the interpolation to 790 nm: `measured: the copper sulfate standard's absorbancy is NBS Circular 484's` |
| Copper sulfate solution, 760–780 nm | Straight between NBS's 750 nm (10.23) and Davenet et al.'s 12.05 at 790 nm (Table 2: nine solutions, a regression). **Interpolated, not measured**; the eye weighs these wavelengths at under a hundredth of 555 nm's | |
| Water as an absorber | The coefficients above, summed (scattering counted as loss from the beam), over water's own 55.345 mol/L (997.05 g/L at 25 °C over 18.015 g/mol), as a decadic molar absorptivity: so a solution's water absorbs as much as there is of it | Not modelled: in-scattered light, the temperature dependence of a (at most 0.012 /m/°C, near 740 nm) |

**Calibrated media** (`data/optics/media.json`). None of these spectra is measured: each is a
simple shape placed so that the substance has the colour it is known to have. The numbers quoted
as literature are from memory and were not checked against a source.

Searched and **not found measured** (Stage 23: USGS splib07a, RELAB, ECOSTRESS, SSHADE, the
Winnipeg C-TAPE workbooks, CSIRO, RRUFF, the literature): visible reflectance of CuO (tenorite), of
the pentahydrate, the trihydrate, the monohydrate and the anhydrous salt, and of a red latex
balloon. These stay calibrated:

| Medium | Model | Basis | Confidence |
|---|---|---|---|
| CuO | Diffuse reflectance 0.035, flat | A black powder | low |
| CuSO₄·5H₂O | Diffuse reflectance 0.05 plus a Gaussian of 0.5 at 465 nm (width 55 nm) | Blue crystals | low |
| CuSO₄·3H₂O | Diffuse reflectance 0.3 plus a Gaussian of 0.4 at 470 nm (width 70 nm) | "Pale blue" (*Handbook of Mineralogy*, bonattite) | low |
| CuSO₄·H₂O | Diffuse reflectance 0.62 plus a Gaussian of 0.18 at 475 nm (width 80 nm) | A bluish white powder: its crystals are "clear light blue" (COD 7061268), a powder paler | low |
| CuSO₄ | Diffuse reflectance 0.82, flat | A white powder | low |
| Latex | Transmittance of the reference thickness: 0.04, rising by 0.9 across 600 nm (width 18 nm) | A red balloon | low |
| H₂SO₄(aq), glass, gases | None: clear | Their absorption in the visible is far below what a few centimetres show | high for these path lengths |

**Verified wall thicknesses (Stage 20)** (`data/benches/`, each glass vessel's `wall_mm`; from Stage 24
each vessel's glassware gives its wall and floor, Glassware above. The condenser keeps the bench's
own 0.8 mm and 1.9 mm, a 50 mL beaker's, until a condenser is made to its standard):

| Vessel | Wall (mm) | Source |
|---|---|---|
| 50 mL (the jar, the condenser) | 0.8 | ISO 3819 (Laboratory glassware: Beakers), Table 1, low form, the least wall thickness: read in the draft ISO/DIS 3819:2013 (iteh.ai's preview of ISO 3819:2015, read 2026-11-20); the same numbers in Wikipedia's "Beaker (glassware)", citing DIN EN ISO 3819:2015-12 |
| 250 mL (the flask, the beaker, the waste) | 1.1 | The same table |
| 500 mL (the acid's bottle) | 1.3 | The same table |

The standard gives the least wall a beaker may have; makers keep near it for resistance to
thermal shock, and thicken the floor and the rim, which are not modelled. **Confidence: high for
a beaker's side.** Every vessel of the demo is drawn as a beaker, whatever it is called. Before
Stage 20 the thickness was the wall's heat-holding mass spread over the side and the floor
(2.4 mm for the flask, 2.8 mm for the jar): too thick, and it bent the view through an empty
vessel far more than glassware does. The wall's mass (`wall_g`) is still its heat's.

**Calibrated things of the lab (Stage 22)** (`data/optics/media.json`: `surfaces`, `emitters`). None is
measured: each is a simple shape placed so that the thing has the colour the screen drew it in
before Stage 22, when it was drawn over the optical pass. **Confidence: low** (colours to be judged
by eye; measured spectra are a later stage).

| Thing | Reflectance, or light | Basis |
|---|---|---|
| A signal part's face, by kind | a timer 0.035 and 0.10 at 470 nm (width 60); a monitor 0.035 and 0.10 at 525 nm (width 50); an alarm 0.035 and 0.14 at 640 nm (width 60); a notice 0.035 and 0.13 at 585 nm (width 55); a writer 0.04, and 0.08 at 430 nm (width 40) and at 660 nm (width 50) | dark faces of distinct hues, so that a kind is known by its colour (the user: no text on a part) |
| A signal part's face, other | 0.045, flat | the screen's panel grey (#383838) |
| A circuit's face | 0.025, and 0.06 at 460 nm (width 60) | its dark blue (#283c50) |
| A wire | 0.08, flat | the wall's ink (#505050) |
| A rig | 0.15, and 0.22 at 460 nm (width 70) | its blue (#6e82a0) |
| A burner's metal | 0.12, flat | its grey (#606060) |
| A condenser's outlet (glass, not traced) | 0.07, and 0.06 at 470 nm (width 80) | the glass's ink (#4a5662) |
| A lamp's glass, dark | 0.03, flat | a dark glass |
| A lamp, green; amber | 1.2 times the room's light at 530 nm (width 30); 1.5 at 600 nm (width 30) | the screen's green (#78c88c) and amber (#e0a040), brighter than the wall as a lamp is |
| A flame, sooty | for each pixel of path: 0.08 at 650 nm (width 120) and 0.03 at 570 nm (width 60) | soot glowing, rising to the red |
| A flame, blue | for each pixel of path: 0.05 at 431 nm (width 14), 0.008 at 470 nm (width 25), 0.01 at 515 nm (width 30), 0.001 throughout | the band systems of CH (around 431 nm) and C2 (the Swan bands, 470 to 560 nm), from which a premixed flame's blue is (A. G. Gaydon, *The Spectroscopy of Flames*, 1974); their strengths placed by eye. Smooth at the pass's band scale: 6 nm wide bands were sampled by chance, and the GPU's settled flame was visibly not the truth's (O4) |
| The spectral viewer's case; its screen's black; its probe's head; its cable (Stage 42, design) | 0.09; 0.012; 0.35; 0.05, all flat | a dark instrument case, a display's black glass (its diffuse share: the rest of what it reflects is a gloss the pass does not show), a steel probe, a black cable |

**The viewer's primaries (Stage 42)** (`data/optics/media.json`: `emitters`: `led_red`, `led_green`,
`led_blue`). Design, calibrated: Gaussians (as the file's `width_nm`, a 1/e half-width) of 30 nm at 620,
530 and 450 nm, each a multiple of the room's light; the screen scales them so its full white is the
room's white (D65 at Y = 1). Smooth at the pass's bands (an emitter narrower than tens of nanometres is
not sampled reliably, `emitters_note`). Placed so that the screen shows each wavelength's colour on its
rainbow as the game shows a spike of that wavelength (the display's colour of the light of that
wavelength alone, at the brightness at which it is most saturated): measured over 400 to 700 nm on
the eye metric, the screen's colour of each against the game's, worst 1.6 and mean 0.31 (visible: 8).
Searched: widths 12 to 35 nm (worst 0 at 20 nm or less, 3.5 at 30 nm with centres 615, 535 and 460,
5.9 at 35 nm); centres 610 to 630, 525 to 540 and 445 to 460 at 30 nm. **Confidence: design** (a
real panel's primaries are narrower and its colour management its maker's; these are its colours, not
its spectra).

**Glassware (Stage 24)** (`data/glassware.json`): each vessel is made to its standard. Read
2026-11-21 from the standards' own preview pages (standards.iteh.ai: the scanned pages rendered and
read by eye, ISO 4796-1's from its text), every number as printed; each kind is held to its
standard's capacity rule by `capacity: the standards' own volumes`, and each row is read back by
`glassware: every kind's rows are its standard's`.

| Kind | Standard | Row used | Rules used |
|---|---|---|---|
| Low-form beaker | ISO 3819:1985, *Laboratory glassware — Beakers*, Table "Basic dimensions" (the same figures, heights within 2 mm, in ISO 3819:2015's table as reproduced by Wikipedia's "Beaker (glassware)", citing DIN EN ISO 3819:2015-12) | 50 mL: outside diameter 42, overall height 60, least wall 0.8 mm; 250 mL: 70, 95, 1.1 mm (tolerances ±5 %, §8.2); (Stage 108) 1000 mL: 105 across, at most 148 high, least wall 1.3 mm (ISO 3819:2015's table as Wikipedia's "Beaker (glassware)" reproduces it), taken 145 high as DURAN's 1000 mL low-form beaker to ISO 3819 is sold (105 x 145 mm); (Stage 382) 2000 mL: 130 across, at most 188 high, least wall 1.4 mm (the same table, read again 2026-12-10 as Wikipedia's "Beaker (laboratory equipment)", citing ISO 3819:2015-12), taken 185 high, 3 mm under its most as the 1000 mL's is | §5: the overflow capacity exceeds the nominal by 10 %, or the nominal level is at least 10 mm under the overflow, whichever is the greater; §7.2: the side "slightly flared near the brim in a smooth and regular curve", the brim's diameter "of the order of 5 to 15 % greater than the diameter of the body", its edge "finished in a plane parallel with that of the base"; §8.3: an external radius at the junction of base and side of 15 to 20 % of the external diameter from 250 mL, at least 5 % below |
| Conical flask | ISO 1773:1997, *Laboratory glassware — Narrow-necked boiling flasks*, Table 1 | 250 mL: the body's outside diameter at its widest 85 ± 2, the neck's outside diameter 34 ± 1.5, overall height 145 ± 3, least wall 0.9 mm | §3.2: the nominal capacity is the series value nearest to but not above the real volume to the base of the neck (the series 25, 50, 100, 250, 500 …); §3.4.2: the neck's top "suitably reinforced"; §3.5.2: the neck 1 to 1.25 times its outside diameter long; §3.5.3: the radius where base meets side 15 to 20 % of the greatest outside diameter |
| Round-bottomed flask (Stage 215) | DWK's DURAN round bottom flask, narrow neck, with beaded rim, "According to DIN ISO 1773": the catalogue's table (Pfaudler NORMAG, *Kapitel 5 Hohlglas*, p. 221, gmmpfaudler.com/file/DURAN-Rundkolben--enghalsig-mit-Boerdelrand.pdf, read 2026-12-05 by eye from the page's picture) | 250 mL, article 21721360: d 85 mm (the body's outside diameter), d1 34 mm (the neck's), h 144 mm; the wall not in the table: ISO 1773 Table 1's least at 250 mL, 0.9 mm (the conical flask's row above: the same body and neck, 145 high) | A sphere to the neck, the neck straight to a beaded rim; standing on its lowest point (a cork ring not modelled). ISO 1773 §3.2's capacity rule (to the neck's base: 250 to 500 mL) holds: `glassware: a round-bottomed flask is DURAN's 250 mL ...` |
| Screw-neck bottle | ISO 4796-1:2016, *Laboratory glassware — Bottles — Part 1: Screw-neck bottles*, Table 1 | 500 mL: total height 176, height to shoulder 110, outside diameter 86 (all "approx."), least wall 1.5 mm, inside neck diameter at least 27 mm | §3.2: the nominal capacity is what a bottle of average wall holds filled to the turn of the shoulder; §3.3: to the base of the neck about 15 % more; §5.2.2: a radius at the base, the side cylindrical (25 mL to 2 L); §5.2.3: a radius at the shoulder; §5.2.4: the upper portion conical, met by the neck in as small a radius as manufacture allows; §5.2.6: the neck finished with a strengthening lip. A 500 mL bottle's thread is GL 45 (DURAN's catalogue, dwk.com, 500 mL GL 45, 86 mm across) |

Calibrated, within the standards' words (**low confidence**: chosen for a plausible vessel, to be judged by eye):

| Value | Chosen | Basis |
|---|---|---|
| A beaker's brim | 10 % wider than its body (the middle of 5 to 15 %), flared over a rise of 2.3 times the widening, in one arc tangent to the side | ISO 3819 §7.2 gives the widening, not the curve; the rise makes the brim leave at about 47° |
| A beaker's base corner | 17.5 % of the diameter at 250 mL (the middle of 15 to 20 %); 10 % at 50 mL (at least 5 %) | ISO 3819 §8.3 |
| A flask's base corner | 17.5 % of the greatest diameter | ISO 1773 §3.5.3: 15 to 20 % |
| A flask's neck | 1.125 times its outside diameter long (the middle of 1 to 1.25); met by the cone in an arc of a third of the neck's diameter; a bead on its top, a half-round as thick as twice the wall | ISO 1773 §3.4.2, §3.5.2 |
| A bottle's neck | outside 45 mm (GL 45), inside 33 mm (at least 27), 50 mm high (the thread and the plain neck under it), with a bead like the flask's | ISO 4796-1 Table 1, §5.2.6; the height set so that the bottle holds about 15 % more to the neck's base than to the turn of its shoulder (§3.3: the model gives 18 %; with a 25 mm neck it gave 38 %); the thread's own dimensions (DIN 168-1) not read |
| A bottle's radii | at the base 10 % of its diameter; at the shoulder 20 %; where the cone meets the neck 2 mm | ISO 4796-1 §5.2.2 to §5.2.4 ("suitable", "as small as possible") |
| A vessel's floor | 2.36 times its wall: 1.9 mm (50 mL beaker), 2.6 (250 mL beaker), 2.1 (conical flask), 3.5 (bottle) | The one supplier's 250 mL beaker below (a floor of 2.6 to a side of 1.1), as a ratio for every vessel; replaces Stage 21's floors (1.9, 2.6, 3.1 by capacity) |

**Calibrated equipment** (`data/benches/`): none is measured or checked against a source; each was
chosen when the bench was built, so that the demo runs at a pace a person can follow.

| Value | Where | Basis |
|---|---|---|
| A vessel's loss to the room, W/K (`loss`) | 0.1 (the condenser) to 0.9 (the flask) | chosen; free convection and radiation from a vessel of this size are of this order (not checked) |
| A wall's mass, g (`wall_g`) | 40 (the jar) to 250 (the acid's bottle); 2 for the balloon | chosen; it holds the wall's heat. The flask's 100 g agrees with one supplier's 250 mL beaker (100 ± 10 g, below) |
| The burner (`celsius`, `conductance`) | a reservoir at 1927 °C (2200 K), 0.25 W/K with its valve fully open | chosen: the flame as a hot body, not measured |
| The condenser's coolant (`coolant`) | 15 °C, 10 W/K | chosen: tap water, a conductance that takes the steam the demo makes |
| The balloon's capacity (`capacity_ml`) | 3000 mL | chosen: an ordinary party balloon of about 18 cm |

**Calibrated floors (Stage 21)** (`data/benches/`, each glass vessel's `floor_mm`). No standard
found gives a beaker's floor: ISO 3819 gives its wall alone.

| Vessel | Floor (mm) | Basis | Confidence |
|---|---|---|---|
| 250 mL | 2.6 | A supplier's table for a 250 mL borosilicate low-form beaker (indigoinstruments.com, item 55107, read 2026-11-20): height 98 ± 4 mm, diameter 68 ± 2 mm, "thickness 1.5-2.6 mm", weight 100 ± 10 g. Taken as its thinnest glass (the side) and its thickest (the floor). The weight is consistent: a 1.5 mm side and a 2.6 mm floor of those dimensions are 89 g of glass at 2.23 g/cm³; two other suppliers list 98 g and 102 g for a 70 × 95 mm beaker | low: one supplier, and the range's meaning is read into it |
| 50 mL | 1.9 | The 250 mL floor, in the ratio of ISO 3819's walls (0.8 to 1.1) | low |
| 500 mL | 3.1 | Likewise (1.3 to 1.1) | low |

To verify: a maker's drawing, or ASTM E960's table (not read: behind a paywall).

**Calibrated room for refraction (Stage 11, 21):** the wall stands 284 px behind the plane of the
bench's vessels, for every vessel (20 cm at a 250 mL vessel's scale, as it has been since Stage 11
for that vessel; until Stage 21 it was 20 cm at each vessel's own scale: 375 px for a 50 mL one,
259 px for a 500 mL one); what is held stands on a plane 120 px nearer the eye (8.5 cm at that
scale: a hand's reach in front of the bench); the room in front of the bench, which the glass
reflects, has a radiance of 0.3 of the room's white (darker than the lit wall: what a lab looks
like from the bench). All three are chosen for a plausible bench, not measured: the screen is one
world in pixels, since each item is drawn at its own scale. A solution's index is water's: the solutes' share is not modelled.

**Calibrated geometry of solids:** a heap's angle of repose 35° and packing fraction 0.5 (typical
of dry powders); a suspended particle's extinction efficiency 2 (the large-particle limit).
**The room:** its white is 100 cd/m² (a white page in ordinary indoor light).

## The long-wave infrared (Stage 46)

What a thermal camera's microbolometer sees, 8–14 µm (GAME_SPEC §12.1): the renderer's second range of the
spectrum, at 20 nm (301 points). Fetched 2026-11-24. Glass and water are opaque in it: what the camera sees of
a vessel is its outer glass.

**Measured** (`data/optics/water_lwir.csv`, `silica_lwir.csv`; `data/optics/media.json` `lwir.indices`):

| Value | Source | Read | Gate |
|---|---|---|---|
| Liquid water's n + ik, 7.9–14.5 µm | G. M. Hale and M. R. Querry, *Optical constants of water in the 200-nm to 200-µm wavelength region*, Appl. Opt. 12, 555–563 (1973), doi 10.1364/AO.12.000555, at 25 °C; read from the refractiveindex.info database (main/H2O/nk/Hale.yml) | every row over the band and one each side, as printed (0.2 µm steps to 10 µm, 0.5 µm after): at 10.0 µm n 1.218, k 0.0508; at 12.0 µm n 1.111, k 0.199 | `measured: water's long-wave index is Hale and Querry's at 10 um` (n and k at 10 µm, k at 12 µm, 638 /cm) |
| Glass's n + ik, 7.96–14.04 µm, as fused silica's | R. Kitamura, L. Pilon and M. Jonasz (Kitamura, Pilon and Jonasz), *Optical constants of silica glass from extreme ultraviolet to far infrared at near room temperature*, Appl. Opt. 46, 8118–8133 (2007), doi 10.1364/AO.46.008118: their model fitted to S. Popova, T. Tolstykh and V. Vorobev, Opt. Spectrosc. 33, 444–445 (1972) (amorphous quartz, 1400–200 cm⁻¹); read from the refractiveindex.info database (main/SiO2/nk/Popova.yml) | every row over the band and one each side (89 rows): the Reststrahlen peak, n 0.45931, k 1.9693 at 8929.5 nm (normal reflectance 0.694) | `measured: glass's long-wave reflectance peaks as Kitamura's fused silica does` (the peak within 1 % and a 20 nm step; opaque; the band emissivity within 0.1 of plate glass's 0.85) |

Fused silica stands in for the lab's borosilicate (BOROFLOAT 33's own constants are not tabulated over
8–14 µm): **medium confidence** for the glass. A soda-lime or borosilicate glass has a weaker Reststrahlen
band; the model's band emissivity at normal incidence is 0.79, Fluke's table gives 0.85 for plate glass.
Between rows the tables are read linearly, at 20 nm.

**Grey emissivities over 8–14 µm** (`media.json` `lwir.emissivity`): Fluke Process Instruments, *Emissivity
values for common materials* (non-metals) and *Emissivity of metals*, the 8–14 µm column (pages dated
23 March 2017, "to be used as a guide only"). **Medium confidence**: a supplier's table of typical values.

| Thing | Value | Row read |
|---|---|---|
| The parts' faces, the wire, the sensing and rig marks, the cap, the viewer's case, its probe's head and cable | 0.95 | Plastic, opaque: 0.95 |
| Rubber (a stopper, a tube) | 0.95 | Rubber: 0.95 |
| The outlet's glass, a lamp's glass, the viewer's screen | 0.85 | Glass, plate: 0.85 |
| The burner's metal | 0.8 | Steel, oxidised: 0.7–0.9 (the middle) |
| The bench's floor, a painted steel plate (Stage 265) | 0.93 | Paint: 0.93 (the Fluke 64 Max user manual's nominal surface emissivities; the thermometer reads 8–14 µm) |
| Water (the gate's bound) | 0.93 | Water: 0.93 (the model's own, from Hale and Querry: 0.985 at normal incidence) |

Also read (unused): stainless steel 0.1–0.8, iron oxidised 0.5–0.9, aluminium oxidised 0.2–0.4, copper
oxidised 0.4–0.8; the table's 8–14 µm cell for non-aluminium paint is ambiguous.

**Calibrated** (**low confidence**):

| Value | Chosen | Basis |
|---|---|---|
| A solid powder's emissivity (malachite, the copper oxide, the copper sulfates, the hydroxide) | 0.9 | not found measured over the band for these powders; Fluke's non-metals are 0.9–0.95 almost throughout, and a powder's rough face emits as a near black body |
| The balloon's latex: its transmittance at its reference thickness | 0.3, grey | not found measured for a balloon's membrane; natural rubber absorbs strongly in its bands (11.9 µm) and a membrane a tenth of a millimetre thick passes part of the band between them |
| A flame's gas: its absorption over the band | 0.01 per cm, grey | not found as band parameters to hand (Edwards' wide-band model's parameters are in textbooks, not read): set so that the burner's premixed flame, a centimetre or two of combustion products at 2200 K, reads tens of degrees above the room on an 8–14 µm camera at an emissivity of 0.95, as thermal images of a Bunsen flame show: faint, not hot |
| A sooty flame's soot | 0.005 per cm at 10 µm, as 1/wavelength | Rayleigh soot (Dalzell and Sarofim's n, k: κ = 4.9 f_v / λ) at a soot volume fraction of 10⁻⁶, a luminous laboratory flame's order |

**Design**: the sensor's response is flat over 8000–14000 nm (a microbolometer's band behind its window; a real
one falls off at the band's edges).

## Controller tuning: SIMC (Stage 26)

A controller's PI gains (`native/game/src/control.cpp`, GAME_SPEC §13.3) are Skogestad's SIMC rules:
S. Skogestad, "Simple analytic rules for model reduction and PID controller tuning", *Journal of
Process Control* 13 (2003) 291–309; read through the author's NTNU lecture slides ("SIMC Controller
tuning", skoge.folk.ntnu.no, read 2026-11-21).

| What | Value | Source | Held by |
|---|---|---|---|
| First-order process with a delay: `Kc`, `Ti` | `Kc = tau / (K (tau_c + theta))`, `Ti = min(tau, 4 (tau_c + theta))` | Skogestad 2003, eq. for "SIMC" PI | `control: SIMC's tight tuning ...` |
| Integrating process: `Kc`, `Ti` | `Kc = 1 / (k' (tau_c + theta))`, `Ti = 4 (tau_c + theta)` | Skogestad 2003 | the same |
| Tight control | `tau_c = theta` | Skogestad 2003 | the same |
| Margins at `tau_c = theta`, a lag no longer than `8 theta` | gain margin 3.14 (π), phase margin 61.4° | Skogestad 2003 (the loop is `e^-theta s / (2 theta s)`, so it follows in closed form) | the test computes both from the tuning: π to 1e-6, 61.35° to 0.2% |
| Margins at `tau_c = theta`, an integrator | gain margin 2.96, phase margin 46.9° | the lecture slides' table (Ms 1.70); from secondary sources, not the paper itself | the test: both to 0.5% |

Chosen for the game, not from the source: the speeds' closed-loop times (gentle `T`, normal `T / 4`,
fast `T / 20`, never under `theta`), the least delay (two steps), the PWM period (a tenth of `T`, 10 s
to 10 min) and the trial's end (half again the distance to the target, levelled off, or an hour).
The closed loop is held by `controller: water in the flask held at 60 C ...`.

## Pouring: an orifice (Stage 27)

A vessel set upside down pours through its cap as a sharp-edged orifice under the head of its liquid
(`native/game/src/lab.cpp`, GAME_SPEC §13): `Q = open × Cd × a × sqrt(2 g h)`, Torricelli's law with a
discharge coefficient.

| What | Value | Source | Held by |
|---|---|---|---|
| Discharge coefficient of a sharp-edged circular orifice | `Cd` = 0.61 | The standard textbook value, 0.60 to 0.62 for a sharp-edged orifice at high Reynolds number (e.g. F. M. White, *Fluid Mechanics*, the orifice's vena contracta, contraction ≈ 0.61, velocity ≈ 0.98–0.99) | `pour: upside down, its cap is an orifice ...`: one second's flow at the bottle's head against the law |
| Gravity | 9.80665 m/s² | standard gravity (CGPM 1901) | the same |

Chosen for the game (`data/glassware.json`, design in `data/sources.json`): each mouth's held-pour
rate at full tilt (a beaker 25 mL/s, a flask 12, a bottle 15), the cap's bore (4 mm), the widest
mouth a balloon's or a condenser's fitting seals (40 mm).

## Pouring by hand: a round mouth (Stage 31)

What runs out of a tilted vessel's mouth is Torricelli's speed over the wet part of the opening,
contracted (`native/game/src/contents.cpp`, `over_brim`; GAME_SPEC §13): a sharp-crested weir under
a small head, an orifice once the mouth is under liquid.

| What | Value | Source | Held by |
|---|---|---|---|
| The contraction of a jet leaving a sharp-edged opening | `Cd` = π / (π + 2) = 0.6110 | Kirchhoff's free-streamline solution for a jet from a slot in a plane wall (G. Kirchhoff, 1869; given in Lamb, *Hydrodynamics*, and in Batchelor, *An Introduction to Fluid Dynamics*, under free streamlines). A theory's value, not a measurement; sharp-crested weirs and sharp-edged orifices are measured to discharge 0.60 to 0.62 of the ideal (Rehbock's weir formula tends to 0.611 for a high weir; the orifice's row above, 0.61). Written from these standard results, not fetched again for this stage. Confidence: good for a thin sharp lip at a head of some millimetres or more; a thick rounded lip and a head of a millimetre (surface tension) pass less | `pour: a round mouth is a weir under a small head and an orifice under a deep one ...`: the value, and the law against its closed forms at small heads, deep, on its side and upside down |
| Gravity | 980.665 cm/s² | standard gravity (CGPM 1901) | the same |

Chosen for the game (GAME_SPEC §13.1): how fast a held vessel tilts (to its full tilt in 2.5 s) and
comes back upright (0.6 s).

## Stirring: a liquid's turning and what it holds up (Stage 32)

| What | Value | Source | Held by |
|---|---|---|---|
| Water's dynamic viscosity at 20 °C, 0.1 MPa | `μ` = 1.0016 mPa·s | IAPWS, *Release on the IAPWS Formulation 2008 for the Viscosity of Ordinary Water Substance* (the value at 20 °C and 0.1 MPa, 1.0016 mPa·s, is the ISO/TR 3666:1998 reference value). Written from the standard value, not fetched again for this stage. Confidence: the value itself is known to 0.17%; used for every liquid at every temperature (GAME_SPEC §20) | `vortex: its turning holds a liquid's solids up ...`: a fine oxide's settling time in the lab against Stokes' speed with this viscosity, within 5% |
| Stokes' settling speed | `v = (ρ_s − ρ) g d² / (18 μ)` | G. G. Stokes, 1851: a sphere falling slowly through a viscous liquid (its Reynolds number under about 1) | the same |

Chosen for the game (`native/game/src/lab.cpp`; GAME_SPEC §11): the stirrer's work, 0.01 W (of the
order of a 3 cm stir bar at 600 turns a minute, `Np ρ N³ d⁵` with a power number near 1: 0.02 W);
how long a liquid left alone keeps turning, 1.5 s.

## Stirring a layered column: the mixing efficiency (Stage 49)

| What | Value | Source | Held by |
|---|---|---|---|
| The mixing efficiency of a stirred stable stratification: the share of the stirring's dissipated work that raises the fluid's potential energy | `Γ` = 0.2 (`MIXING_EFFICIENCY`, `native/core/src/strata.cpp`) | P. F. Linden, 1979, "Mixing in stratified fluids", *Geophys. Astrophys. Fluid Dyn.* 13, 3–23 (doi:10.1080/03091927908243758): over the laboratory experiments it reviews, the mixing efficiency rises from zero with the Richardson number to a maximum of 0.2 ± 0.05 (the abstract, read 2026-11-25). T. R. Osborn, 1980, *J. Phys. Oceanogr.* 10, 83–89: 0.2 (a flux Richardson number of 0.17), the value used for the ocean since (as later authors report it; the paper not read). Confidence: the maximum, used as a constant: a weakly stratified column (a small Richardson number) mixes faster here than it would; ± 25% at the maximum | `measured: stirred, a layered column's potential energy rises at Linden's 0.2 of what the turning dissipates`: two layers of the experiment `layers` stirred at 1 mW for six steps, the potential energy gained against a still copy's, within 5% of 0.2 × the work |

The work the turning dissipates is the game's (above: 0.01 W while it turns, its energy decaying over 1.5 s
after); the mixing reads that dissipation, so a column mixes as the turning builds and dies away.

## Boiling and heating mix a layered column (Stage 1192)

| What | Value | Source | Held by |
|---|---|---|---|
| Gas rising through a liquid layer: its work on the layer | `rho g V h` a layer it rises through, V its volume there (`R T / P` a mole), h the layer's height; 0.2 of it raises the column's potential energy (Linden 1979, as a stirrer's: above, Stage 49) | W.-D. Deckwer, 1992, *Bubble Column Reactors* (Wiley): the power input of a bubble column, `P / V_L = rho_L g u_G` (u_G the gas's superficial velocity), the gas's buoyant work on the liquid it rises through (a statement of energy, as later reviews give it; the book not read). Confidence: the work exact (an energy balance); the share that mixes Linden's, ± 25 % | `column: gas rising through a layered column stirs it as a stirrer's work, Linden's 0.2 of rho g V h in each layer it rises through`: 1 mL of nitrogen through 60 mL of water over 80 mL of copper sulfate, within 10 % |
| A layer heated from below entraining the layer over it across their density step | `w_e / w* = A / Ri*`, A = 0.25 (`PENETRATIVE_ENTRAINMENT`, `native/core/src/strata.cpp`); `w* = (B h)^(1/3)`, `B = g alpha F / (rho c_p)`, `Ri* = g' h / w*^2`: the column's potential energy rises by `A / 2 g alpha Q h / c_p` a second (`penetrative_power`) | J. W. Deardorff, G. E. Willis and B. H. Stockton, 1980, "Laboratory studies of the entrainment zone of a convectively mixed layer", *J. Fluid Mech.* 100, 41–64: "For typical Ri* values occurring in the atmosphere, the dimensionless entrainment rate is found to be given satisfactorily by 0·25 (Ri*)^-1, although an (Ri*)^(-3/2) dependence cannot be ruled out by the present data" (the abstract, read 2026-12-24; the full text not read, so the range of Ri* it spans is not known here); a two-layer set-up, a mixed layer under a buoyancy step (as later authors describe it). The ratio of the interface's buoyancy flux to the floor's, the same A, is about 0.2 in the atmosphere (Ball 1960; Tennekes 1973; as reviews report them). Confidence: low for a beaker: H. Jonker's review (2008) reports saline two-layer tanks giving A near 0.02, a tenth of this, and the law's range in Ri* is not known; a heated layer's entrainment here may be some ten times too fast. Boiling's bubbles, a hundred thousand times stronger in the user's beaker, mix it first | `measured: a layer heated from below entrains the layer over it at Deardorff, Willis and Stockton's w_e / w* = 0.25 / Ri*`: `penetrative_power` against the law's own form for three heights, three fluxes and two steps, to 1e-12 |

Neither acts on a column that is neither heated nor bubbling: a cold column's layers stay as diffusion leaves them. The
entrainment acts in a uniform field only (the law's tank; a spun tube's gradient stands unstirred), and raises no more than
the heat through the layer can pay for, `q (1 - T / T_other)` a link (Carnot).

## A pour's stream: a jet's entrainment and how far it plunges (Stage 51)

| What | Value | Source | Held by |
|---|---|---|---|
| A round turbulent jet's entrainment: its volume flux at x down from a nozzle of diameter d0 | `Q(x) = 0.32 Q0 x / d0` (`JET_ENTRAINMENT`, `native/core/src/strata.cpp`; so 0.32 sqrt(π/4) sqrt(M) a metre, M = Q0 u0) | F. P. Ricou and D. B. Spalding, 1961, "Measurements of entrainment by axisymmetrical turbulent jets", *J. Fluid Mech.* 11, 21–32: m/m0 = 0.32 (x/d0)(ρ_s/ρ_0)^½ (the abstract, and the form as reproduced by later reports: a University of Utah report's OCR of the equation; a 1966 College of Aeronautics memo, m/m0 = 0.32 h/d, its own impinging jets about 0.3; searched 2026-11-25). Densities alike here (a liquid into a liquid), so the ratio is 1. Confidence: measured for gas jets into still air far from the nozzle; a stream poured a few centimetres into a beaker is short and confined, so ± 30% | `measured: a round jet entrains at Ricou and Spalding's 0.32 Q0 x / d0; ...`: `jet_entrains` against the source's form for nine jets |
| A forced fountain's height: a jet driven into a denser fluid | `z = 2.46 M^(3/4) B^(-1/2)` (`FOUNTAIN_HEIGHT`) | J. S. Turner, 1966, "Jets and plumes with negative or reversing buoyancy", *J. Fluid Mech.* 26, 779–792: salt water injected into fresh water, the final (steady) height (as later authors report it: Williamson et al. 2011, Burridge and Hunt; a range of 2.1 to 3.06 across later experiments; the initial height is about 1.43 times the final). Confidence: ± 20% | the same test: `fountain_reach` against the form |
| The share of the stream's kinetic energy that mixes | 0.2 (Linden 1979, as the stirrer's: above, Stage 49) | a stream's turbulence, as a stirrer's, raises the column's potential energy at most at this efficiency | `measured: a stream landing on a layered column raises its potential energy by Linden's 0.2 of its kinetic energy`: a step's gain against a still copy, within 5% (it is 47.85 µJ of 47.86) |

Chosen for the game: a pouring lip, an outlet or a cap stands 1 cm over the mouth it runs into (`LIP_GAP`,
`native/game/src/lab.cpp`; the screen's 10 pixels at its scale); a stream lands at the speed of its fall from there to
the liquid's surface, `sqrt(2 g h)`; a gentle pour runs down the wall and lands at none.

## The glass in rings (Stage 53)

| What | Value | Source | Held by |
|---|---|---|---|
| Borosilicate glass's thermal conductivity | 1.2 W/(m K) (`species.json`, `glass`) | SCHOTT, DURAN borosilicate glass 3.3, technical data: λ at 90 °C, 1.2 W/(m K); density at 25 °C 2.23 g/cm³ (read 2026-11-25). Confidence: a datasheet value, ± 5 % | `measured: a vessel's glass conducts at SCHOTT DURAN's 1.2 W/m K` |
| Natural convection on a vertical wall | Nu = 0.68 + 0.670 Ra^¼ [1 + (0.492/Pr)^{9/16}]^{−4/9} to Ra = 10⁹ (8.13a); {0.825 + 0.387 Ra^{1/6} / [1 + (0.492/Pr)^{9/16}]^{8/27}}² above (8.13b), properties at the film temperature (`lab/walls.hpp`) | Churchill and Chu (1975, Int. J. Heat Mass Transfer 18, 1323–1329), as Lienhard and Lienhard, *A Heat Transfer Textbook*, 6th ed. (v6.00, 2024), §8.3, eqs. 8.13a–b, pp. 419–420 give them: within a few per cent of the data up to Ra ≈ 10⁸ | `measured: a vertical wall's natural convection is Churchill and Chu's (Lienhard eqs. 8.13a-b) and air is Lemmon and Jacobsen's`: the forms at their own Ra and Pr |
| Air at 1 atm | ρ, cₚ, k, α, ν, Pr from 250 to 1000 K (`data/walls.json`) | (Stage 675, `tools/water_air.py`) dry air as an ideal gas: the viscosity and the conductivity by Lemmon and Jacobsen 2004 (Int. J. Thermophys. 25, 21, a NIST author's fit, stated within 2 to 5 %), eqs. (1) to (6); cₚ by NASA Glenn's coefficients of N₂ and O₂ (NASA TP-2002-211556, as Cantera's `airNASA9.yaml` gives them), argon's 5/2 R. The tool is held to their Table V's dilute values. Within 0.3 % of the textbook's rows held before (Lienhard, Table A.6): cₚ, an ideal gas's, is 0.3 % lower at 250 K and 0.1 % at 300 K than air's at 1 atm | the same test: 300 and 350 K, 325 K between |
| A powder bed's effective conductivity | Zehner and Schlünder's stagnant bed: k_e / k_f = 1 − √(1−ε) + 2√(1−ε)/(1−λB) [(1−λ)B/(1−λB)² ln(1/(λB)) − (B+1)/2 − (B−1)/(1−λB)], λ = k_f/k_s, B = C ((1−ε)/ε)^{10/9}, C = 1.40 for broken grains (`walls::bed_conductivity`) | Zehner and Schlünder (1970), as M. Kandula (NASA, "On the effective thermal conductivity of porous packed beds with uniform spherical particles") gives it, eqs. 9a–c and 10, pp. 6–7: C = 1.25 spheres, 1.40 broken particles, 2.5 cylinders; validated for conductivity ratios 8 to 1200 and solid fractions to about 0.8, below about 2000. The bed's porosity is the sediment's (1 − PACKING, 0.5, calibrated: above) | `measured: a powder bed conducts as Zehner and Schlünder's stagnant bed`: the form for twelve beds |
| The grains' conductivities | malachite 3.59, the copper sulfate hydrates 1.32, anhydrous copper sulfate 5.91 W/(m K); copper oxide and hydroxide none | **Calibrated: searched and not found measured** (2026-11-25: malachite, tenorite, chalcanthite). Each is the nearest measured mineral as Robertson (USGS Open-File Report 88-441, 1988) tabulates it: calcite, a carbonate (8.58 CU, Horai 1971, p. 40); gypsum, a hydrated sulfate (3.15 CU, p. 30); anhydrite (14.12 CU, p. 30); 1 CU = 0.4184 W/(m K). A bed's grains are those of its solids that have one, weighted by volume; a bed with none conducts as its fluid. The bed's conductivity grows only as the logarithm of its grains' (about 1.6 times from a ratio of 100 to 1000) | the same test; and `walls: a powder on a flask's floor over a flame takes its heat through its bed` |

| A floor's base, a disc facing down into the room's air | warmer than the air (stable): Nu_D = 0.82 Ra_D^{1/5} Pr^{0.034} (8.39); colder (unstable), over L* = A/P = D/4: Nu = 0.560 Ra^¼ / [1 + (0.492/Pr)^{9/16}]^{4/9} (8.37a), 1.4 / ln(1 + 1.4/Nu) (8.37b; at every Nu from Stage 73), to Ra = 10⁷; 0.14 Ra^⅓ (1 + 0.0107 Pr)/(1 + 0.01 Pr) above (8.35) (`walls::under_disc`) | Kadambi and Drake (1959) and Raithby and Hollands, as Lienhard and Lienhard, §8.4, eqs. 8.35, 8.37a–b, 8.39, pp. 435–437 give them | `measured: a ring's loss to the room is its outside's convection and its radiation`: the forms at their own Ra and Pr |
| Glass's total emittance | 0.94 to 260 °C, falling linearly to 0.74 at 540 °C, held beyond (`data/walls.json`, `emittance`) | Lienhard and Lienhard, Table 10.1, p. 546: glass, smooth, 0.94 at 40 °C; Pyrex 0.94–0.74 over 260–540 °C (its ends read as a line). Confidence: a handbook's typical values, ± 0.05 | the same test |
| Radiation to the room | e σ (T_w² + T_r²)(T_w + T_r) per unit area: eq. 1.34 factored exactly as eq. 2.28, a small body in a large room's transfer factor its emittance (eqs. 1.35, 2.31; σ CODATA 2018) (`walls::radiation`) | Lienhard and Lienhard, §2.3, pp. 71–72 | the same test |

Chosen for the game: a ring about 1 cm tall, at least 4 and at most 24 a vessel (`data/walls.json`). Each ring
loses to the room by its own outside: its side by Churchill and Chu into air over the vessel's height (the boundary
layer grows up the whole wall), the floor's base as a disc facing down, and radiation at its own temperature and
emittance; heat crosses half its glass's thickness to either side, in series with what it touches. A vessel whose
wall species has no conductivity or no emittance (the foam cup's polystyrene, until its own are sourced) keeps the
bench's `loss`, shared by its rings' outsides.

## Glass that cracks (Stage 714)

A wall's thermal stress is its material's stiffness `E α / (1 − ν)` times a surface's departure from what the glass
about it holds it at (`lab/shock.hpp`, GAME_SPEC §6 "Glass that cracks"); it cracks at its strength. The strength is
the maker's rated step read at the maker's own conditions: a quench into water, the glass's surface taken at once to
the contact temperature of the two, the step's share `e_w / (e_m + e_w)` of their effusivities `e = √(k ρ c)` (water's
at 20 °C, the solvent's table). Held at those conditions by `measured: DURAN's glass cracks at the 100 K step its
maker rates it to, quenched in water at 20 C (Stage 714)`.

| What | Value | Source | Held by |
|---|---|---|---|
| Borosilicate 3.3's stiffness | E 63 GPa, ν 0.20, α 3.3 × 10⁻⁶/K (`data/walls.json`, `shock`) | SCHOTT, DURAN technical details (read 2026-12-22): E 63 × 10³ N/mm², Poisson number 0.20, α(20 °C; 300 °C) per DIN ISO 7991. Confidence: a datasheet's | the DURAN test |
| Borosilicate 3.3's rated step | 100 K, in water at 20 °C: a strength of 13.5 MPa | DWK Life Sciences, DURAN technical information (2015, version 5.2.2): "a feature of DURAN® is its high thermal shock resistance up to ΔT = 100 K ... influenced by wall thickness and product geometry"; read as ISO 718's quench into water (its bath 0 to 27 °C). Confidence: a maker's rating, its conditions unstated | the DURAN test |
| Porcelain's stiffness | E 104 GPa, α 4.9 × 10⁻⁶/K (25 to 1000 °C) | CoorsTek, Ceramic material properties (2008), the porcelain column; its modulus of rupture, 130 MPa, over the strength its step gives (62 MPa) | the materials test |
| Porcelain's ν and rated step | 0.22; 300 K in water | **Estimated (stand-in)**: the sheet gives porcelain neither; its neighbours', the aluminas' 0.22 and mullite's water-quench step (NOTE 3) | the materials test |
| Soda-lime glass | E 72 GPa, α 9.1 × 10⁻⁶/K, 2.5 g/cm³, 1.0 W/(m K); ν, its heat capacity and its strength borosilicate's (**stand-in**): cracks at about 31 K in water | DWK's table of technical glasses (α, density); Wikipedia, Soda–lime glass (E after Seward and Vascott 2005; k 0.7 to 1.3, Janssen and Warmoeskerken 2006) | the materials test |
| Fused silica | E 71.7 GPa, ν 0.17, α 5.5 × 10⁻⁷/K, 2.203 g/cm³, 1.3 W/(m K), 754 J/(kg K) | Wikipedia, Fused quartz, list of physical properties (uncited there). Confidence: typical handbook values | the silica test |
| Fused silica's strength (Stage 1813) | 48 MPa in tension | Momentive, *Mechanical properties of fused quartz* (read 2027-01-01): design tensile strength 4.8 × 10⁷ Pa. Tosoh, *Optical silica glass*, ES and ED-H (2011.11), at 25 °C: 49 MPa; the lower is taken. Both of a sound surface: flaws lower it, and Momentive recommends working at 6.8 MPa, a margin and not where it breaks. By the same law a step of about 1945 K into water would take it there | the materials test |
| The hottest wall water wets (Stage 1856) | T* + (T* − T_w) e_w / e_m, T* 586.4 K (313 °C): about 450 °C for porcelain, 640 °C for borosilicate, with water at 20 °C | The form: where two half-spaces meet, their contact temperature at the liquid's limit, over which "no wetting is physically possible" (Castanet's premise, as Cai and Mudawar 2023 review it, eq. 8; Nigmatulin's eq. 11 has this form with a lower T* of his own). T*: Skripov's data as Lienhard 1986 fits them. It is the most a wall can be: measured Leidenfrost points of gentle drops lie well under it, so a wall is shocked here at least as hot as in a lab. Confidence: a bound | the wetting test |
| Heat through the steam that holds water off (Stage 1856) | h = 0.62 [ρ_g (ρ_f − ρ_g) g h′ k_g³ / (μ_g ΔT L)]^¼, L = λ_d1/√3 = 2π √(σ/g(ρ_f − ρ_g)), and ¾ of the wall's radiation: some 200 W/(m² K) at 450 °C, 180 at 680, before the radiation (`data/boiling.json`, `film`) | Lienhard and Lienhard, *A Heat Transfer Textbook*: Bromley's law, eq. 9.28, with a plate's length after Leonard, Sun and Dix (tall vertical plates), eqs. 9.29 and 9.31; steam, Table A.6. On a level plate Berenson's law has the same form (the film's thickness in arXiv 2410.00587); his constant was not read. Confidence: ± 20 % by its form | the film test |
| A crack's slit | 0.1 mm by 2 cm, discharge coefficient 0.61, drawn over 0.3 s; warned at half the strength | Chosen for the game (`design`); the coefficient a sharp-edged orifice's (Stage 27) | `shock: a crack's slit lets out by its head` |

Every shelf item is borosilicate still (a crucible porcelain); soda-lime is a kind a later stage may give a vessel, and
fused silica is a puzzle's dish (below).

## Fused silica (Stage 1795)

A wall species of its own, `fused_silica`: the clear dish of puzzles 27 and 41, boiled dry over the bare flame.

| What | Value | Source | Held by |
|---|---|---|---|
| Conductivity, heat capacity, density | 1.3 W/(m K), 45.3 J/(mol K), 2.203 g/cm³ | the row above (Wikipedia, Fused quartz) | the materials test |
| Its refractive index | n² − 1 = Σ B λ²/(λ² − C), λ in µm: B 0.6961663, 0.4079426, 0.8974794; √C 0.0684043, 0.1162414, 9.896161 | Malitson 1965, *J. Opt. Soc. Am.* 55, 1205, at 20 °C, 0.21 to 3.71 µm, as refractiveindex.info gives it (read 2026-12-31) | `measured: fused silica bends light as Malitson measured it` |
| In the long-wave infrared | the table the lab's glass already has | Kitamura et al. 2007: fused silica's own | — |
| Its emittance | the glass's | **Estimated (stand-in)**: none read for a vessel of it | — |

## Porcelain evaporating dish (Stage 1856)

| What | Value | Source | Held by |
|---|---|---|---|
| Its size | 86 mm across, 33 mm high, 93 mL, flat-bottomed, a spout | Marienfeld, *Evaporating dishes (porcelain)*, 6830408 (read 2027-01-02); glazed inside, to 1100 °C | the dish test |
| Its wall and base | 2.5 mm; 45 mm | **Design**: the crucible's wall, and what Fisher lists for its 80 mm porcelain dish (FB968C, 2.5 mm: a search's quotation, its page not opened); the base that makes the inside 93 mL | the dish test |
| Its porcelain | the crucible's (CoorsTek) | "Magnesium burned (Stage 111)" and "Glass that cracks" | — |
| Its white | 0.90, flat | **Estimated (stand-in)**: a white glossy ceramic tile at 0:45, NIST SP 250-71 (2008), Table 13 | — |

## Glass and stoppers under pressure (Stage 28)

Calibrated, not measured: no source found gives the pressure at which ordinary laboratory glass
bursts, nor the force that holds a rubber stopper in a neck. Searched 2026-11-22.

| Value | Used | Why |
|---|---|---|
| A bottle's glass, sealed by its screw cap | bursts past +300 kPa (`data/glassware.json`, `burst_kpa`) | DWK (DURAN): standard laboratory bottles are not designed to withstand pressure differentials; the *pressure plus+* bottle, a modified ISO 4796-1 geometry, is guaranteed from −1 to +1.5 bar (DIN EN 1595). A standard bottle is taken to fail at twice that guarantee |
| A conical flask | +200 kPa | its flat sides and base: weaker than a bottle's round shoulders |
| A round-bottomed flask (Stage 215) | +100 kPa | DWK rates its DURAN round bottom flasks (narrow neck, beaded rim) for −1 to +0.5 barg (the catalogue page of the row above); taken to fail at twice that, the bottle's rule |
| A beaker; a vessel made as no glassware (the condenser) | +150 kPa; +200 kPa | a beaker cannot be sealed (its mouth is too wide for a stopper); the condenser as a flask |
| A rubber stopper | holds 30 N (`benches/lab.json`, `hold_n`): pops at that force over its neck's bore, +37 kPa in the flask's 32 mm neck | dry rubber on a syringe's glass barrel holds about 10 N (friction measured, ONdrugDelivery, vial stopper testing); one pushed into a neck by hand, three times that. A vacuum holds a stopper in: it never pops inward |

Confidence: low; in the game's terms, the order of magnitude: a stopper pops well before the glass would
burst; a capped bottle heated with water in it bursts near 144 °C (its water's saturation at +300 kPa).

## Constants

CODATA 2018: R = 8.314462618 J/mol·K (used: `chem/thermo.hpp`). T0 = 298.15 K. Standard atmosphere 101325 Pa (from Stage 4).

## The balance (Stage 50)

| What | Value | Source | Held by |
|---|---|---|---|
| A load's conventional mass | `m_c = (m − ρ_air V) / (1 − ρ_air / ρ_ref)`, `ρ_ref` = 8000 kg/m³ | OIML D 28 (2004), *Conventional value of the result of weighing in air*: the mass of reference weights of 8000 kg/m³ that balance the load in air of 1.2 kg/m³ at 20 °C. A balance is adjusted with such weights, so what it shows is a conventional mass. Its own case: a kilogram of water at 20 °C (998.21 kg/m³, 1001.8 cm³) in air of 1.2 kg/m³ reads 998.95 g | `measured: a balance reads OIML's conventional mass` |
| The room's air | `ρ_air = P M / (R T)` of the room's own gas | the ideal gas: the room's composition (79 % N₂, 21 % O₂, dry: 28.85 g/mol, where real air's argon makes 28.96), 1 atm and its temperature; 1.199 kg/m³ at 20 °C, 0.4 % under real dry air's 1.204 (a buoyancy 5 µg lighter a mL). (Stage 256) With the room's water, 45 % at 20 °C (1.04 % steam, 28.75 g/mol): 1.1950 kg/m³, 0.4 % under real moist air's 1.199 at those conditions, argon again the difference | `lab: a balance reads its load's conventional mass` |

Chosen for the game (`data/instruments.json`, design): a top-loading balance reads 0.01 g to 620 g within
0.02 g, an analytical one 0.1 mg to 220 g within 0.2 mg; a thermometer 0.1 °C within 0.2 °C; a pH meter 0.01
within 0.02; a pressure gauge 0.1 kPa within 0.5 kPa (Stage 54); a spectrophotometer (Stage 55) of a student's kind: 380 to 780 nm (the simulation's light), a 4 nm band, 0.1 % stray light, its wavelength within 2 nm, its absorbance to 0.001 up to 3, a tungsten lamp at 2900 K, its beam 15 mm over a cell's floor (the common centre height); a round cuvette 12 mm across, its wall 1 mm, so its path 10 mm; its heated cell holder (Stage 56) 20 to 80 C, 5 W/K up to 10 W; a hand misses an amount aimed at by up to 10 %. The marks on a beaker or a flask (every 10, 25
or 50 mL) within 5 %, a bottle's within 10 % (`data/glassware.json`). Confidence: these are of the order
makers state; they are not claims about any one instrument.

## Gases' diffusion in air (Stage 50)

An open vessel's gas exchanges with the room's air by diffusion through its mouth (GAME_SPEC §6). Each gas's
coefficient in air at 298.15 K and 1 atm, and its power of the temperature, `D = D298 (T / 298.15)^n`
(`data/species.json`, `air_diffusion`). Retrieved 2026-11-25.

| Gas | D298 (cm²/s) | n | Source | Held by |
|---|---|---|---|---|
| H₂O | 0.254 | 1.620, B 84.181 K (Stage 129; 1.87 before) | NIST TN 2279 (D. R. Burgess Jr., *Self-Diffusion and Binary-Diffusion Coefficients in Gases*, 2024), Table 1a: H₂O in N₂, 0.254 at 298 K (2–3 %), ln D = −10.324 − 84.181/T + 1.620 ln T over 150–2000 K; n its local power at 298 K. Incropera's Table A.8 gives H₂O–air 0.26 | `measured: gases diffuse in air at NIST's and Incropera's coefficients` (Stage 129: NIST's own form, D = D298 (T/298.15)^n exp(-B (1/T - 1/298.15)), its n and B; the table's 0.254 at 298 K kept, 0.58 % over the fit's own 0.2525 at every temperature); `exchange: an open flask of water evaporates into dry air at Stefan's rate` |
| CO₂ | 0.160 | 1.75 | Incropera, *Fundamentals of Heat and Mass Transfer*, Table A.8, CO₂–air (via Wikipedia's *Mass diffusivity*, after Cussler); n Fuller, Schettler and Giddings' 1.75. **Medium confidence**: NIST TN 2279 lists CO₂–N₂ at 0.224 (1–3 %, its ref. 31) where the handbooks give 0.16–0.17 | the same |
| O₂ | 0.21 | 1.80 | Incropera Table A.8, O₂–air; n NIST TN 2279's O₂ self-diffusion fit at 298 K | the same |
| N₂ | 0.21 | 1.76 | calibrated: nitrogen's exchange in air is with its oxygen, O₂–air's coefficient; NIST TN 2279's self-diffusion of N₂ (0.209) and O₂ (0.215) bracket it; n its N₂ fit | — |

The exchange is Stefan's tube: a gas crosses the mouth at `D c G (x_vessel − x_room)` mol/s, `c` the gas's molar
density at 1 atm and the two cells' mean temperature, `G` the mouth's area over its length (the integral of
`dz / A(z)` from what the vessel holds up to its brim, inverted). Water's vapour pressure in the model at 20 °C is
2.338 kPa (2.339 measured), so an open beaker evaporates at Stefan's rate. Not modelled: convection, which a warm
vessel's gas really leaves by much faster than by diffusion (§20).

## Volumetric glassware (Stage 52)

Read from the standards' own pages (the iTeh previews of ISO 385:2005, ISO 385/2 and /3-1984, ISO 648-1977,
ISO 1042-1981 and ISO 4788:2005), 2026-11-25. Class A throughout.

| Piece | Tolerance | What else | Source |
|---|---|---|---|
| Burette, 50 mL | ±0.05 mL | divisions 0.1 mL; scale 500–600 mm (used: 550); at most 820 mm (750); zero line 50 mm from the top; lowest line 50 mm over the stopcock; jet 50 mm under it; delivery 60–100 s (80); outside 13 mm | ISO 385:2005 Tables 1–2; ISO 385/2-1984; a class A catalogue (ASTM) for the diameter |
| Bulb pipette, 25 mL | ±0.03 mL | at most 530 mm (510, a maker's); bulb at most 24 mm (22); delivery tube 7 ± 1 mm, at least 220 mm (230); inside at the mark at most 5.5 mm (4.5); wall at least 1.0 mm; delivery 25–50 s (35) | ISO 648-1977 Tables 1–4 |
| Bulb pipettes, 5 / 10 mL (Stage 85) | ±0.015 / ±0.020 mL | at most 410 / 450 mm (395 / 435); bulb at most 12 / 16 mm (12 / 15); delivery tube 6.5 ± 1 mm, at least 145 / 160 mm (150 / 165); inside at the mark at most 4 / 4.5 mm (3.5 / 4.0); wall at least 1.0 mm; the mark at least 100 mm under the top; delivery 15–30 / 15–40 s (22 / 27) | ISO 648-1977 Tables 1–4 (the same iTeh preview, read again 2026-11-28: printed pages 2–4). The 1 and 2 mL rows (±0.008 / ±0.010 mL) are not made: in one wall throughout, a delivery tube 5 mm across holds more than 1 mL |
| Volumetric flask, 100 / 250 mL | ±0.10 / ±0.15 mL | neck inside at the mark 12–14 / 14–17 mm (13 / 15.5); height 170 / 220 mm; bulb about 60 / 80 mm; base 40 / 55 mm; the mark in the neck's lower two thirds | ISO 1042-1981 Tables 1–3 |
| Measuring cylinder, 10 / 25 / 100 mL | ±0.1 / ±0.25 / ±0.5 mL | subdivisions 0.2 / 0.5 / 1 mL; at most 140 / 170 / 260 mm; the top at least 20 / 25 / 35 mm over the highest line (22 / 27 / 37); 100 mL outside 29 mm (DURAN) | ISO 4788:2005 Table 1 |
| Separating funnel, 250 mL (Stage 569) | none (not graduated) | body 76 mm across (approx.); 311 mm tall with its stopper (approx.; 285 without, a design); a No. 4 straight-bore PTFE stopcock (4 mm, its number's); a No. 22 stopper. The stem (60 mm, 9.5 mm across), the wall (1.8 mm) and the neck's inside (22 mm) are designs. Confidence: the body's width and the height are the maker's; the shape is a cone tangent to a sphere | Corning PYREX 6402-250, its catalogue's page, read 2026-12-17 |

Derived, not given: a burette's and a cylinder's bore (the nominal volume over the scale's length, in the
standard's outside diameter); a flask's bulb radius (the one that puts the nominal volume a third up the neck:
59.8 and 81.2 mm against the standard's approximate 60 and 80); a pipette's bulb length (the nominal volume 50 mm up
the suction tube); a tip's bore (Torricelli's through a sharp-edged orifice, Cd 0.61, giving the delivery time
from the zero line or the mark: 0.69 mm for the burette). Confidence: the tolerances and the delivery times are the
standards' (the delivery times from the superseded 1984 and 1977 editions: the current ones' tables were past the
previews); the shapes within the standards' words.

**A foam cup** (the calorimeter's): an 8 oz expanded-polystyrene cup, 81 mm across its top, 51 mm its base, 89 mm
high (a cup maker's listing), its wall about 2.5 mm (J. Chem. Educ. 2025, 102, 1281: 5.09 mm for two nested cups).

## A filter funnel (Stage 59)

| What | Value | Source | Held by |
|---|---|---|---|
| A filter paper's permeance | Whatman grade 1: a Herzberg time of 150 s, so 100 mL / (150 s × 10 cm² × 10 cm) = 6.7e-3 cm/s per cm of head at 20 °C, as water's viscosity goes at other temperatures (Darcy) | Whatman grade 1 qualitative filter paper (Cytiva; Sigma-Aldrich's, Avantor's and Fisher Scientific's listings, 2026-11-25): Herzberg 150 s; particle retention 11 µm at 98 %. The Herzberg test: 100 mL of prefiltered water at 20 °C through 10 cm² of paper under a constant 10 cm head (Cytiva, *Principles of laboratory filtration*) | `measured: a filter paper passes water at its Herzberg time, at the test's own conditions` |
| A filter paper's pores (Stage 773) | Whatman grade 1: 180 µm thick, 87 g/m²; its fibres' cellulose taken at 1.5 g/cm³ (design), so its pores are 1 − 87 g/m² / (180 µm × 1.5 g/cm³) = 0.678 of it (derived) and a drained 110 mm circle holds π (55 mm)² × 180 µm × 0.678 = 1.16 mL of water; a residue on it its own pores' at a heap's packing (as much water as grain) | Whatman grade 1 qualitative filter paper (Cytiva's datasheet; Sigma-Aldrich's and Fisher Scientific's listings, 2026-12-22): nominal thickness 180 µm, basis weight 87 g/m² (Avantor's listing 88 g/m²) | `measured: a filter paper's pores hold its water` |
| A cake sucked on a frit (Stage 773) | Wakeman's capillary pressure curve of a filter cake (`glassware.json` cake_dewatering): no air enters its pores under the breakthrough pressure P_b = α (1 − ε) σ cos θ / (ε d), d its grains' (Kozeny) diameter, α = 4.6 (sand's; a wetted crystal's cos θ taken as 1); over it the equilibrium saturation S = S∞ + (1 − S∞)(P_b/ΔP)^λ, λ = 5 (the pore size distribution index, sand's), down to the irreducible S∞ = 0.155 (1 + 0.031 N_cap^−0.49), N_cap = ε³ d² (ρ g L + ΔP) / ((1 − ε)² L σ), fitted over 1e-5 < N_cap < 0.14. ΔP: a suction flask's pump (the crucible's 0.85 bar) and the bed's own liquid's weight. A drained funnel's bed (its weight alone, some 100 Pa against a breakthrough of hundreds to tens of thousands) keeps its pores full. The curve is a filter's cake's alone (a paper's or a frit's, `cake_keeps_m3`): a bed in any other vessel keeps what Stage 1167's `bed_keeps_m3` gives it (Brownell and Katz, "A wet solid (Stage 1167)") | Read: a Virginia Tech dissertation's chapter 5, Surface Chemistry in Filtration (vtechworks.lib.vt.edu, handle 10919/26604), pp. 198-199, eqs. 21-24: α 4.6 for sand (0.83 for fine coal), λ 5 for sand (0.7 for coal), the curve, S∞ and N_cap with its range, and its table of five coal cakes (porosity 0.41, α 0.83) with their breakthrough pressures; Urwin et al. 2023, Digital process design to define and deliver pharmaceutical particle attributes, Chem. Eng. Res. Des. 196, 726-749 (open access), p. 738, eqs. 16, 18-20: P_b with 4.6, S∞ and N_cap, the reduced saturation; M. le Roux 2003, An investigation into an improved method of dewatering fine coal (MEng dissertation, Potchefstroom; repository.nwu.ac.za), pp. 18-19, eq. 2.12, and p. 23: "Wakeman gave values of 4.6 and 5". All three give them as Wakeman's (Int. J. Miner. Process. 3, 193-206, 1976; 5, 379-393 and 395-405, 1979; not read). No readable source tabulates a measured saturation at a stated cake: the curve is held at its stated limits. Its N_cap range is a declared simplification (`cake_capillary_range`): a crop of millimetre crystals under a pump is at N_cap of some 100 | `lab_tests`: `measured: a cake's breakthrough pressure is the chapter's five coal cakes'` (the five within what their printed figures allow), `measured: a cake keeps its pores full under its breakthrough pressure` (S = 1 under P_b, falling over it, S∞ no less than 0.155, the slope 5 of −ln S_R against ln(ΔP/P_b)) |
| The air drawn through a frit (Stage 773) | A porosity-4 frit (P16, 10–16 µm) passes some 19 L of dry air a minute through a 30 mm disc (7.07 cm²) at 850 mbar across it, read off its maker's chart: 3.2 L/min per cm² per bar (`glassware.json` filter_crucible frit_air), so the crucible's 10.6 cm² frit some 29 L/min under the pump's 0.85 bar; its water pump draws some 400 L of air an hour against the atmosphere, 6.67 L/min (`pump`), and sets the flow | ROBU Glasfilter-Geräte, VitraPOR Sinterfilter, Flowrate / Pressure Calculation (Durchflussraten 12/2010 Rev. A), page 2, "Dry air - Filterdisc 30 mm (20 deg. C)", the porosity 4 curve ("Diagrams only of approximate value"); BRAND, water jet pumps PP (shop.brand.de, 2026-12-23): "Flow rate of approx. 400 litres/h of air" against atmospheric pressure at 3.5 bar water supply and 12 °C water, ultimate pressure 16 mbar | `measured: a porosity-4 frit passes its chart's dry air, and a suction flask's pump draws 400 L an hour (Stage 773)` |

The funnel (design, after ISO 4798's form): a 60° cone 75 mm across on a stem 75 mm long and 8 mm across; a 110 mm
circle of the paper folded in quarters, its cone's slant its radius, 47.6 mm high. Through it the liquid drains by
Darcy's law, each patch of the wetted paper passing water in proportion to the head over it, the stem's column hanging
under it (Q = k 2π tan 30° / cos 30° (h³/6 + L h²/2)); the stem, once the cone is drained, runs out freely. The paper
keeps every grain (§20: a real paper lets grains under its retention through, and a fresh precipitate's fine grains
clump into flocs it keeps).

## A thermometer's lag (Stage 52)

| What | Value | Source | Held by |
|---|---|---|---|
| A thermometer probe's response | t90 = 10 s in stirred water (90 s in moving air, 400 s in still air); a first order's time constant t90 / ln 10 = 4.3 s | Vernier TMP-BTA's manual (a 20 kΩ NTC thermistor in a 4.0 mm 316 stainless sheath) | `measured: a thermometer reaches 90 % of a step in its probe's 10 s` |
| A laboratory thermometer, for comparison | time constant 2–6 s in vigorously stirred water by its bulb; one calorimetric thermometer 4.3 s stirred, 14.5 s unstirred | Harper, NBS Bulletin 8(4), 1912, Table II | — |

By instruments each vessel's thermometer follows its vessel as a first-order instrument with that time constant,
stirred or not (§20).

## A foam cup (Stage 52)

The calorimeter's cup: an 8 oz expanded-polystyrene cup (`data/glassware.json`, `foam_cup`; its shape above) of a
new wall species, `polystyrene_foam` (C8H8, the styrene unit).

| What | Value | Source |
|---|---|---|
| Its heat capacity | 1.17 J/(g·K) near 293 K: 121.86 J/(mol·K) of the styrene unit | NIST's cryogenic material correlations for polystyrene foam (near 293 K: 1161 to 1307 J/(kg·K) by the foam's density) |
| Its conductivity | 0.035 W/(m·K) near 293 K | the same (32 kg/m³) |
| Its mass | about 2.6 g | a cup's wall of about 52 cm³ at about 0.05 g/cm³ (calibrated) |
| Its heat lost (a bench's `loss`) | 0.12 W/K | calibrated: the foam's 0.035 W/(m·K) through its 2.5 mm over about 0.021 m² (0.29 W/K) in series with an outside film of about 7 W/(m²·K) over 0.025 m² (0.18 W/K) and a lid; a double cup with a lid lost 23.8 °C in 40 min (J. Chem. Educ. 2025, 102, 1281; its start unknown) |

Its light: searched and not found measured. Real foam scatters white; the pass has no wall that scatters light back,
so the cup's wall lets a flat 0.8 of the visible through (pale, where a third made it a smoked grey) and a fifth of
the long-wave (`data/optics/media.json`), calibrated.

## Liquids that expand (Stage 67)

What a liquid's and a dissolved species' volume grow by with temperature (GAME_SPEC §6): water's density at one
atmosphere, `data/solutions.json`'s `density`, read 2026-11-26.

**Kell 1975**: G. S. Kell, "Density, thermal expansivity, and compressibility of liquid water from 0° to 150 °C:
correlations and tables for atmospheric pressure and saturation reviewed and expressed on 1968 temperature scale",
*J. Chem. Eng. Data* **20** (1975) 97–105, doi:10.1021/je60064a005, **eq. 16**: air-free water at 101.325 kPa,
ρ = (999.83952 + 16.945176 t − 7.9870401e-3 t² − 46.170461e-6 t³ + 105.56302e-9 t⁴ − 280.54253e-12 t⁵) /
(1 + 16.879850e-3 t) kg/m³, t in °C (IPTS-68), 0 to 150 °C. Its coefficients as the correlation is widely
reproduced; no readable copy of the paper itself was reached (NIST's reprints fetched as images), so they are held
to independent measurements rather than to the printed page:
- IAPWS-IF97's rows (above), every one: within 0.1 kg/m³ from 0.01 to 100 °C (the rows are held
  to 0.1), within 0.3 above (they are saturated liquid, at its vapour pressure, not at 1 atm);
- the density's maximum: 999.972 kg/m³ at 3.98 °C, its slope there zero;
- the table's own 25 °C water, 0.997048 g/cm³ (`data/species.json`): 997.045, within 3e-6.
Beyond 0–150 °C the game extends it by its value and slope at the end, so it and its slope are continuous (a
sealed cell's temperature is the root of its energy, which holds the slope).

**Confidence: high** (to 1e-4 over 0–100 °C, what a level or a sealed flask's pressure can show). The test:
`measured: water's density is Kell's, within IAPWS-IF97's rows (Stage 67)`.

**How it is used** (code, `chem::expansion`): a liquid's and a solute's molar volume at T is the table's (25 °C)
times ρ(25 °C)/ρ(T); a solute's apparent molar volume is scaled as the solvent's, as Stage 47's buoyancy already
did (its own expansion differs; not modelled). Solids keep the table's (about 1e-5/K, not modelled).

## Liquids that give (Stage 88)

What a sealed cell's liquids give to its pressure (GAME_SPEC §6): water's isothermal compressibility at one
atmosphere, `data/solutions.json`'s `compressibility`, read 2026-11-28.

**Kell 1975, the compressibility**: the density's own paper (above). Its equation for the isothermal
compressibility of air-free water, as reprinted by F. E. Jones and G. L. Harris, "ITS-90 Density of Water
Formulation for Volumetric Standards Calibration", *J. Res. Natl. Inst. Stand. Technol.* **97** (1992) 335–340,
**eq. 2**, read from the page (https://nvlpubs.nist.gov/nistpubs/jres/097/jresv97n3p335_a1b.pdf, a scan, its page
rendered and read by eye): κ_T = (50.88496e-8 + 6.163813e-9 t + 1.459187e-11 t² + 20.08438e-14 t³ − 58.47727e-17 t⁴
+ 410.4110e-20 t⁵) / (1 + 19.67348e-3 t) kPa⁻¹, t in °C (IPTS-68), stated there for 0 to 100 °C. The data keeps the
printed coefficients and unit; the build makes them 1/Pa.

The same page misprints the density's `b` (16.897850e-3 for Kell's 16.879850e-3, which the measured densities
hold: Stage 67), so the compressibility's coefficients are not taken on the print alone. Held to:
- the paper's own statement, "approximately 46.5 parts per million (ppm)/atmosphere at 20 °C": the equation gives
  46.500;
- its authors' independent fit of Kell's compressibilities on ITS-90 (eq. 7, 5 to 40 °C, a quartic,
  50.83101e-8 − 3.68293e-9 t + 7.263725e-11 t² − 6.597702e-13 t³ + 2.87767e-15 t⁴ kPa⁻¹, its stated residual
  4.6e-5 of the value): the two agree within 1.3e-4 at 5, 10, 20, 25, 30 and 40 °C;
- its least value, 4.415e-10 /Pa near 46.5 °C, as water's compressibility is known to have.
Kell's abstract puts the error of his compressibilities at 0.3e-6 /bar at 4 °C, more at 100 °C (as a search's
summary quotes it; the abstract itself was not reached). Beyond 0–100 °C the game extends it by its value and slope
at the end, as the density's.

**Confidence: high** over 5–40 °C (to 2e-4); good to 100 °C (the print and the least value alone hold it there).
The test: `measured: water's compressibility is Kell's, at Jones and Harris's value and within their fit (Stage 88)`.

**How it is used** (code, `chem::compressibility`): a sealed cell's liquids' and solutes' volume at its pressure
is theirs at the room's times `1 − κ(T) (P − P_atm)`; a solute's apparent volume gives as the solvent does (its own
differs; not modelled), a solid not at all (about 1e-11 /Pa, a fiftieth of water's; not modelled). With it a sealed
cell full of liquid has a pressure: warmed, it rises by α/κ (4.5 bar a kelvin at 20 °C).


## Flow between vessels (Stage 89)

What a conduit's flow law is made of (GAME_SPEC §6): `data/flow.json`, read 2026-11-28. Every number is a published
correlation's own; none is fitted here. What the game adds is how they are put together (GAME_SPEC §6;
`docs/TDD_89_FLOW.md`), and that is held to measurements below.

**Churchill 1977, the friction factor**: S. W. Churchill, "Friction-factor equation spans all fluid-flow regimes",
*Chem. Eng.* **84** (24) (1977) 91–92. Darcy's factor of a round pipe, `f = 8 ((8/Re)^12 + (A + B)^(-3/2))^(1/12)`,
`A = (2.457 ln(1 / ((7/Re)^0.9 + 0.27 ε/D)))^16`, `B = (37530/Re)^16`. The paper itself was not reached; `A` and `B`
as a search's summary of Engineers Edge's page of the equation gives them
(https://engineersedge.com/calculators/churchill_friction_factor_15812.htm), which prints the outer exponent garbled
("3.2" for 3/2) and without the leading 8 (Churchill's own `f` is a wall stress over `ρ u²`, an eighth of Darcy's).
So the form is not taken on the print alone. Held to:
- its laminar limit: `8 (8/Re)` is `64/Re`, Poiseuille's, which fixes the 8 and the 12th root;
- its turbulent limit at a smooth wall, `f = 8 / (2.457 ln((Re/7)^0.9))²`: 0.01787 at Re 1e5, where Blasius gives
  0.0178 and Prandtl's law 0.0180, which fixes the −3/2 (any other power is not a friction factor there);
- the Princeton Superpipe's measurements, next.
The game takes the wall as smooth (glass, silicone tubing): `ε = 0`, so 0.27 is not in the data.

**The Princeton Superpipe's friction**: B. J. McKeon, M. V. Zagarola and A. J. Smits, "A new friction factor
relationship for fully developed pipe flow", *J. Fluid Mech.* **538** (2005) 429–443: `1/√f = 1.920 log10(Re √f) −
0.475 − 7.04 / (Re √f)^0.55`, which "predicts the friction factor to within 1.4 % of the Princeton data (0.6 % at
high Reynolds number, 310e3 < Re < 30e6) and within 2.0 % of the Blasius relation at low Reynolds numbers
(10e3 < Re < 90e3)". Read as quoted by D. D. Joseph and B. H. Yang, "Friction factor correlations for laminar,
transition and turbulent flow in smooth pipes" (2008; their eq. 3.2, p. 4;
https://dept.aem.umn.edu/~./faculty/joseph/PL-correlations/docs-ln/f_Re_smooth.pdf, the page rendered and read by
eye). The measured table itself (McKeon, Swanson, Zagarola, Donnelly and Smits, *J. Fluid Mech.* **511** (2004) 41,
table 1) was not reached. Churchill's formula is 1.2 % under the fit at Re 1e4 and 2.1 % under at 1e7.

**Shah 1978, a tube's entrance**: R. K. Shah, "A correlation for laminar hydrodynamic entry length solutions for
circular and noncircular ducts", *J. Fluids Eng.* **100** (1978) 177–179: the apparent (Fanning) friction of laminar
flow developing from a uniform profile, `f_app Re = 3.44/√x + (K/(4x) + f Re − 3.44/√x) / (1 + C/x²)`,
`x = L/(D Re)`, a round tube's `K = 1.25`, `f Re = 16`, `C = 0.000212`. The paper was not reached; the form and its
numbers as a search's summary of a review's table of friction correlations gives them
(https://nanoscalereslett.springeropen.com/articles/10.1186/s11671-017-1984-1/tables/6: 3.44/√ξ, 16, 0.3125/ξ which
is 1.25/4, 2.12e-4/ξ²), and a second result gives the same 0.000212. Held to its limits: long, `4 f_app Re x` is
`64 x + 1.25`, Poiseuille's drop and the 1.25 heads a flow takes developing; short, `13.76 √x`, a flat plate's
boundary layer. And, through the law it is part of, to the measured discharge, below.

**A sharp-edged contraction's loss**: half a velocity head of the narrower section from a wide vessel,
`0.5 (1 − A_narrow/A_wide)` between two sections (Weisbach's; as Crane's Technical Paper 410 has it). A textbook
value, taken as known; held to the measured discharge, whose high-Reynolds limit it sets (`Cd = 1/√(1.5 + f l/d)`:
0.80 at l/d 2, where the measurements give 0.81). **An expansion's loss** is Borda and Carnot's,
`(1 − A_narrow/A_wide)²` heads of the narrower section, from the momentum balance: theory, no data. **The choked
rate** of a gas through the narrowest section, `A P √(γ M/(R T)) (2/(γ+1))^((γ+1)/(2(γ−1)))`, is the isentropic
flow's: theory, `γ` from the species' own heat capacities.

**The measured discharge of a short tube**: A. Lichtarowicz, R. K. Duggins and E. Markland, "Discharge coefficients
for incompressible non-cavitating flow through long orifices", *J. Mech. Eng. Sci.* **7** (1965) 210–219: their own
and earlier measurements of sharp-edged parallel bores, l/d up to 10 and Reynolds numbers to about 1e5, and a
correlation of them: `Cdu = 0.827 − 0.0085 l/d` at high Reynolds number (2 ≤ l/d ≤ 10, "to 1.5 %") and
`1/Cd = 1/Cdu + (20/Re)(1 + 2.25 l/d) − 0.005 (l/d) / (1 + 7.5 (log10(0.00015 Re))²)`, which "fits all but a few
points to better than 0.02 in the range of l/d from 2 to 10 and of Re from 10 to 2 × 10^4". The paper was not
reached (its abstract: https://scilit.com/publications/b586e198e3ae929aad4454fb2dadfd8d). The equations as a
transcription of the paper's page gives them
(https://raw.githubusercontent.com/thiemom/combaero/main/validation/cooling/extractions/lichtarowicz_1965_long_orifice.md,
read by a fetch; its `Cd = Q / (A √(2 g h))` for a bore fed from a wide vessel); `Cdu`'s form also in a search's
summary of a later paper on small orifices. **Its Reynolds number is read here as the hydraulic one,
`d √(2 ΔP/ρ) / ν`** (on the ideal velocity, not the mean): the transcription says only "based on the orifice
diameter", but `1/Cd` linear in `1/Re` is a viscous tube's law only on that reading (Poiseuille's is
`1/Cd = 64 (l/d) / Re_h` exactly; on the mean velocity it would be `Cd ∝ √Re`). With it the game's law, no number
of it fitted to this, is within 0.030 of the correlation at every one of 85 points (l/d 2, 3, 5, 7, 10; Re_h 10 to
2e4), the worst where the flow turns turbulent (Re_h ≈ 3000, l/d 10: 0.706 for 0.677), within 0.012 above Re_h
5000.

**Confidence: good** for the turbulent friction (two limits and a measured fit within 2.1 %); **good** for a short
tube's discharge between Re_h 100 and 2e4 (within 0.03 in `Cd` of a correlation of measurements stated to 0.02);
**medium** below Re_h 100 (the correlation's own form is not creeping flow's there, and its Reynolds number is
read, not quoted) and for pieces in series (each piece's law is held, their sum is not measured: the tube between
two nozzles is taken as entered by a flow that develops again). Not held to anything: a gas near its choked rate
between the mean-density law and the limit (the law is isothermal and has no acceleration term; it is cut at the
choked rate, not blended into it).
The tests: `measured: a smooth pipe's turbulent friction is the Princeton Superpipe's, within 2.5 % of McKeon,
Zagarola and Smits's fit of it (Stage 89)`; `measured: a short sharp-edged tube's discharge is Lichtarowicz, Duggins
and Markland's, within 0.03 of their correlation of the measurements (Stage 89)`.


## A turn in a tube (Stage 95)

What a turn of a tube adds to a straight tube's friction (GAME_SPEC §6, Tubes): `data/flow.json`, `white` and `ito`,
read 2026-11-28. The Dean number everywhere here is `De = Re sqrt(a/R)`, `a` the bore's radius and `R` the
centre-line's radius of the turn (Dean's own parameter is `2 De²`; some pages use `Re sqrt(d/R)`, √2 larger).

**White 1929, laminar flow in a curved pipe**: C. M. White, "Streamline flow through curved pipes", *Proc. R. Soc.
A* **123** (792) (1929) 645–663, doi:10.1098/rspa.1929.0089; the paper itself, read in full from the Internet
Archive's copy. A curved pipe's resistance over a straight one's at the same flow,
`1/C = 1 − (1 − (11.6/De)^0.45)^(1/0.45)`, "for values of κ greater than 11.6 and up to at least 2000. Below
κ = 11.6, C = 1". His coils: `d/D` = 1/15.15 (1.032 cm, oil and water), 1/50 (0.630 cm, water), 1/2050 (0.298 cm,
water), and Grindley and Gibson's 1/112 (air). His table of "typical values of C, taken from the curve" of the
measurements (p. 663):

| De | 11.6 | 13 | 17 | 20 | 25 | 40 | 60 | 100 | 200 | 400 | 600 | 1000 | 2000 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| C | 1 | 1.014 | 1.028 | 1.045 | 1.079 | 1.189 | 1.309 | 1.503 | 1.897 | 2.48 | 2.85 | 3.61 | 4.93 |

(the third decimals are printed small; the one at 100 is the least legible). His formula lies within −1.3 % and
+3.8 % of his table (the most at De 600); Keulegan and Beij 1937 report their own fully developed laminar data 1 to
2 % under White's. Gate: `measured: laminar flow in a curved pipe takes White's measured friction, within 4 % of his
table`. Confidence: high for `a/R` up to 1/15, his widest; a laboratory tube's turn is tighter (`a/R` 0.05 to 0.25),
where Manlapaz and Churchill's 1980 finite-curvature factor (read second hand) suggests 4 to 8 % more: not taken.

**Ito 1959, turbulent flow in a curved pipe**: H. Ito, "Friction factors for turbulent flow in curved pipes", *J.
Basic Eng.* **81** (2) (1959) 123–132, doi:10.1115/1.4008390. **The paper was not reached** (behind a wall). Read
as two others quote it: Crawford, Cunningham and Spence, *Proc. IMechE E* **221** (2) (2007) 77–88,
doi:10.1243/0954408JPME84 ("within ±1 % of his experimental data"; its Eq. 2 prints the exponent as +0.25, a
misprint), and Robbie's 1987 Glasgow MSc thesis, which gives Fanning's form `0.076 x^−0.25 + 0.00725` with the
range: Darcy's `f_c sqrt(R/a) = 0.029 + 0.304 x^−0.25`, `x = Re (a/R)²`, for `0.034 < x < 300`, a straight pipe's
below; his straight pipe is Blasius's `0.316 Re^−0.25`, which the form meets at `x = 0.034`. The game takes the
ratio to his own straight pipe, `(0.029 + 0.304 x^−0.25) / (0.316 x^−0.25)`, never under 1, times its own straight
friction (Churchill's), and uses it past `x = 300` too (his other form, `x^0.05` for `x > 6`, is within 1 % of it
from 6 to 300 and 5 % under it at 1250). Because the paper was not read, the form is held to measurements that are
not his:

**Keulegan and Beij 1937, the measurements**: G. H. Keulegan and K. H. Beij, "Pressure losses for fluid flow in
curved pipes", *J. Res. NBS* **18** (1937) 89–114 (RP965), doi:10.6028/jres.018.049; the paper itself, read in
full. Table 5: water in a smooth brass tube of 0.95 cm bent to ten radii, the mean of `(f_c − f_s)/f_s` over Re
40 000 to 60 000:

| a/R × 10⁴ | 2.04 | 4.45 | 8.07 | 12.8 | 18.2 | 24.2 | 36.3 | 45.3 | 57.2 | 69.7 |
|---|---|---|---|---|---|---|---|---|---|---|
| rise | 0.010 | 0.006 | 0.011 | 0.010 | 0.017 | 0.028 | 0.042 | 0.058 | 0.057 | 0.073 |

Ito's ratio at Re 50 000 gives 0.077 at 69.7 and 0.045 at 36.3. Gate: `measured: turbulent flow in a curved pipe
takes Keulegan and Beij's measured rise over a straight pipe's, within 0.012 of each`. Confidence: medium (the
formula second hand, the check at `a/R` under 0.007; a laboratory turn is far tighter, and rarely turbulent).

**How they are put together** (the game's, GAME_SPEC §6): a curved pipe's friction is the most of the straight
pipe's, the laminar `64/Re` by White's ratio, and the straight pipe's turbulent friction by Ito's ratio (Churchill's
without its laminar term: nothing below the transition, so a slow flow is never read as turbulent). The most of
three has no step; the laminar and the turbulent cross near Re 7500, 10 500 and 15 200 for `a/R` 0.05, 0.1 and
0.25 (with Ito's own straight pipe; near his critical `2e4 (a/R)^0.32`). A turn adds that friction's excess over
the straight pipe's along its arc. **Not measured for a
short turn**: both sources are long coils, fully developed. Keulegan and Beij's own laminar development length,
extrapolated to `R/D = 5`, is 6.4 bores against a quarter turn's 7.85: the flow in a laboratory turn is not fully
developed (the estimate too high inside it) and what it loses in the straight after it is left out (too low
overall); the two partly cancel. A laminar quarter turn's excess is taken as known to a factor of 1.5. Handbook
fittings' constants (Hooper's 2-K, Darby's 3-K: `K₁` about 800) are commercial elbows', several times a smooth
bend's, and are not used. A sharp corner (a mitre) has no primary laminar data found: a tube's turns have a radius.

## Structures (Stage 470)

`data/species.json`'s `smiles` (GAME_SPEC §4.1) is a species' structure, not a number: it has no entry in
`data/sources.json`. Each is written from the compound's systematic name (ethanol CCO, propan-2-one CC(C)=O,
cyclohexane C1CCCCC1, n-dodecane, ethanoic acid CC(=O)O and its anion) and held by the build to its formula's atoms
and charge. Nothing reads a structure in play yet: the first value estimated from one (T-GEN-1) brings its method's
source and its gate.

## Ions as species (Stage 63)

Dissolved matter as its ions (GAME_SPEC §9, §10): hydrogen, hydroxide, copper, sulfate, bisulfate, sodium, nickel
and CuOH⁺, each a species of its own. Read 2026-11-26 from PHREEQC v3's databases (USGS,
`github.com/usgs-coupled/phreeqc3`, `database/pitzer.dat` and `database/minteq.v4.dat`, as text).

**The ions' rows, split exactly.** The retired formula units' rows (sulfuric acid, copper sulfate, sodium
hydroxide, sodium sulfate, nickel sulfate, each cited in its own section) are split into their ions, H⁺(aq) at
nought by the tables' convention: SO₄²⁻ is the acid's row, Cu²⁺ copper sulfate's less it, Na⁺ half of sodium
sulfate's less it, OH⁻ sodium hydroxide's less Na⁺, Ni²⁺ nickel sulfate's less SO₄²⁻. Every solution keeps its
energy, entropy, volume and solubility; the single ions' values are not NBS's own (Cu²⁺'s is copper sulfate's fit, Stage 19's, made again in Stage 341 with the activities' temperature terms; every dissolved copper(II) species whose heat is measured from it, CuOH⁺, the ammines, copper EDTA and copper nitrate, moved with it by ΔfH° −7.175 kJ, S° −24.106 and Cp° −196.72 J/mol·K, so each reaction keeps its measured heat, constant and heat capacity; Cu(OH)₃⁻ and Cu(OH)₄²⁻, whose heat is the hydroxide's (their dissolving in base nought, below), keep their ΔfH° and Cp°, their S° −0.041 J/mol·K, so their constants from Cu²⁺ are MINTEQ's), and an
ion's apparent volume may be negative.

| Ion | ΔfH° kJ/mol | S° J/mol·K | Cp° J/mol·K | V cm³/mol |
|---|---|---|---|---|
| H⁺ | 0 | 0 | 0 | 0 |
| SO₄²⁻ | −909.27 | 20.1 | 138.9 | 35.7 |
| Cu²⁺ | 66.105 | −95.726 | −123.81 | −33.0 |
| Na⁺ | −240.12 | 59.0 | −169.95 | −17.85 |
| OH⁻ | −229.994 | −10.9 | 67.85 | 17.85 |
| Ni²⁺ | −53.93 | −128.9 | −123.81 | −34.89 |

Water's ionisation follows from them: H⁺ + OH⁻ → H₂O gives out 55.836 kJ (NBS's), log Kw 14.005 at 25 °C; its heat
capacity is the formula units' (the old fit's: −7.5 J/K·mol), not the measured −224, so pKw is 12.05 at 100 °C
against IAPWS's 12.25 (§20); the pH itself reads water's own measured ionisation (Stage 43).

**The bisulfate, from pitzer.dat.** SO4-2 + H+ = HSO4-: log K 1.988, ΔH 3.85 kcal (16.108 kJ), and its analytic
log K = −56.889 + 0.006473 T + 2307.9/T + 19.8858 log₁₀ T, whose slope at 25 °C gives ΔCp = 239.2 J/K·mol. Over the
model's own SO₄²⁻: ΔfH° −893.162, S° 112.19, Cp° 378.1. Its diffusion coefficient 0.731e−9 m²/s is the file's
`-dw`. The model's K2 is within 0.02 in log K of the analytic form from 0 to 100 °C (the gate:
`measured: the bisulfate's dissociation constant is PHREEQC's`). Its apparent volume is sulfate's, a stand-in.

The acid's activity model, from pitzer.dat (Pitzer, Roy and Silvester 1977 with the bisulfate): H⁺–SO₄²⁻
β0 0.0298, β1 0, Cφ 0.0438; H⁺–HSO₄⁻ β0 0.2065, β1 0.5556; Na⁺–HSO₄⁻ β0 0.0454, β1 0.398. With the bisulfate at its
equilibrium the acid's stoichiometric osmotic coefficient keeps to Staples's within 2% to 5 mol/kg (1.6% to 3), its
mean activity coefficient within 1.1% to 3 mol/kg and 3.2% under at 5 (Stage 129: measured at 25 °C; the test had
settled the acid insulated, cooled by its bisulfate's heat, and Stage 128 had read the gap there as the model's) (`solution: the data oracle: copper sulfate and the acid as electrolytes`). **Since Stage 321** the bisulfate and the sulfate
mix unsymmetrically (E-θ, "Mixed electrolytes (Stage 321)"): the mean activity coefficient reads 2.5 to 3.2% under
to 3 mol/kg and 4.1% under at 5, the osmotic coefficient still within 2% (0.4% at 1 mol/kg). A θ(HSO₄⁻, SO₄²⁻) of
0.105 with a ψ(H⁺, HSO₄⁻, SO₄²⁻) of −0.0125 takes γ back within 1.4% to 3 mol/kg, but the set's own ψ for potassium
and copper with the two were fitted to its acid as it is, and K₂SO₄ and CuSO₄·5H₂O in the acid moved 0.1 to 0.2 off
their solubilities: pitzer.dat's acid is kept whole. 0.1 mol/kg of the acid holds
0.073 mol/kg of bisulfate and reads pH 1.02.

**Copper's hydrolysis, from minteq.v4.dat.** Cu+2 + H2O = CuOH+ + H+: log K −7.497, ΔH 35.81 kJ. Over the model's own
Cu²⁺ and water: ΔfH° −176.74, S° −25.09; its heat capacity and volume Cu²⁺'s and water's together (the reaction's own
held at nought, the file giving neither). Its dimer, Cu₂(OH)₂²⁺ (log K −10.359), is left out: with no interaction
parameters for it, a solution boiled down held most of its copper in it (§20). 0.5 mol/kg copper sulfate reads
pH 4.8 (measured about 4).

**The surface rates in hydrogen ions.** The oxide's and malachite's rates were measured against the acid's
concentration; their driver is now the free hydrogen ion, so each is fitted again at its source's own conditions
through the model's settled acid, held at the temperature (Stage 129: settled insulated before, the bisulfate's own
heat had cooled it, 16 K at 5 mol/kg; 0.1 mol/kg: 0.12651 mol/kg H⁺ at 25 °C, 0.11830 at 45 °C; 0.2: 0.24486,
0.22995; 0.8: 0.96641): Majima's half order between 0.2 and 0.8 M becomes 0.5049 in H⁺ (0.5027 at Stage 63), his
69 kJ/mol 70.251 with the bisulfate's shift with temperature, the prefactor 1.7211e8; Nicol's 0.65 between 0.1 and
0.2 M becomes 0.6822 (0.6812), his 6447 K (53.603 kJ/mol) 55.408, the prefactor 5.2755e7. **Since Stage 321** (the mixing terms) the acid's free hydrogen ions are 0.12698 and 0.11888
mol/kg at 0.1 (25 and 45 °C), 0.24650 and 0.23170 at 0.2, 0.98123 at 0.8: Majima's 0.5018, 70.225 kJ/mol, 1.6902e8;
Nicol's 0.6792, 55.369 kJ/mol, 5.149e7. Each gate holds the model
to the source's law in the acid (within 1e-4 at the sources' conditions).

## Weak acids and bases (Stage 64)

Chloride, potassium, ammonium and ammonia, acetate and acetic acid, carbonate, hydrogen carbonate and dissolved CO2,
the phosphates and phosphoric acid; ammonia gas (GAME_SPEC §9, §10). Read 2026-11-26.

**Formation enthalpies and entropies: the NBS tables** (Wagman et al. 1982, J. Phys. Chem. Ref. Data 11 Suppl. 2,
srd.nist.gov/JPCRD/jpcrdS2Vol11.pdf, a scan read page by page), the ao rows, the convention H+ = 0: one table with
Stage 63's Na+, OH- and SO4 2-.

| Species | NBS page | ΔfH° kJ/mol | S° J/mol·K | Cp° (OBIGT) J/mol·K | V° (OBIGT) cm³/mol |
|---|---|---|---|---|---|
| Cl⁻ | 2-47 | −167.159 | 56.5 | −123.18 | 17.79 |
| K⁺ | 2-328 | −252.38 | 102.5 | 8.28 | 9.06 |
| NH₄⁺ | 2-65 | −132.51 | 113.4 | 65.86 | 18.13 |
| NH₃(aq) | 2-64 | −80.29 | 111.3 | 65.40 | 24.43 |
| NH₃(g) | 2-64 | −46.11 | 192.45 | 35.06 (NBS) | — |
| CH₃COO⁻ | 2-93 | −486.01 | 86.6 | 25.94 | 40.5 |
| CH₃COOH(aq) | 2-93 | −485.76 | 178.7 | 169.70 | 52.01 |
| CO₃²⁻ | 2-83 | −677.14 | −56.9 | −290.8 | −5.02 |
| HCO₃⁻ | 2-83 | −691.99 | 91.2 | −35.40 | 24.6 |
| CO₂(aq) | 2-83 | −413.80 | 117.6 | 216.98 | 33.5 |
| PO₄³⁻ | 2-73 | −1277.4 | **−220.35** (see below) | −521.33 | −30.6 |
| HPO₄²⁻ | 2-73 | −1292.14 | −33.5 | −243.93 | 5.4 |
| H₂PO₄⁻ | 2-73 | −1296.29 | 90.4 | −29.29 | 31.3 |
| H₃PO₄(aq) | 2-74 | −1288.34 | 158.2 | 98.74 | 48.1 |

- **PO₄³⁻'s entropy** is the one NBS's own ΔfG and ΔfH of PO₄³⁻ and HPO₄²⁻ imply, −220.35: its printed −222.
  (a row whose G-H-S constraint NBS relaxed) put pKa3 at 12.43 against the databases' 12.32 to 12.38.
- **Heat capacities and volumes: OBIGT** (the CHNOSZ package's database, github.com/cran/CHNOSZ,
  `inst/extdata/OBIGT/inorganic_aq.csv` and `organic_aq.csv`): Cp and V at 25 C and 1 bar as tabulated, from Shock
  and Helgeson 1988 (the ions), Shock, Helgeson and Sverjensky 1989 (NH₃, H₃PO₄), Shock et al. 1997 (PO₄³⁻), Shock
  1995 (acetate and acetic acid) and Plyasunov and Shock 2001 (CO₂); NBS prints none for most. Each value was
  checked against its row's HKF parameters (volumes to 0.01 cm³; Cp but for NH₃, CO₂ and NH₄⁺, whose tabulated
  values are kept). An ion's is shifted to the model's footing by its charge z: **Cp − 216.35 z, V − 16.74 z**.
- **The footing, 216.35 J/K a unit of charge.** Stage 63's ions are NBS's heat capacities less 216.35 z (Na⁺ −169.95
  against NBS's 46.4, OH⁻ 67.85 against −148.5), the sulfuric acid's stand-in carried through the split; H⁺ was left
  at nought, so every neutral salt had NBS's heat capacity but every reaction making H⁺ 216.35 J/K too much (water's
  ionisation −7.5 against −223.8). Stage 64 puts H⁺ on the same footing, **−216.35**, and moves the bisulfate's (to
  161.75, keeping pitzer.dat's 239.2 for its reaction) and CuOH⁺'s (to 364.635, keeping its reaction's nought; 167.915 since Stage 341, with Cu²⁺'s own) with
  it: water's ionisation then has NBS's −223.8, sulfuric acid's unit −293.8 against NBS's −293. The volumes keep H⁺
  at nought (the acid's apparent volume, 35.7 cm³/mol at its working strength, is right as it is), so an acid's
  volume is off by 16.74 cm³ a hydrogen ion at infinite dilution: a declared simplification.

**The constants that follow, against their sources at 25 C** (`measured: ammonia's, carbonic acid's and the gases'
constants are PHREEQC's from 0 to 60 C`, `measured: acetic acid's and phosphoric acid's constants are MINTEQ's`):

| Reaction | The tables | Source |
|---|---|---|
| CH₃COOH ⇌ CH₃COO⁻ + H⁺ | pKa 4.767 | minteq.v4.dat 4.757 (NIST 46.4) |
| NH₄⁺ ⇌ NH₃ + H⁺ | pKa 9.258 | phreeqc.dat 9.252, its analytic within 0.02 from 0 to 60 C |
| CO₂ + H₂O ⇌ HCO₃⁻ + H⁺ | pKa1 6.371 | phreeqc.dat 6.352 (within 0.05 to 60 C) |
| HCO₃⁻ ⇌ CO₃²⁻ + H⁺ | pKa2 10.337 | phreeqc.dat 10.329 (within 0.02 to 60 C) |
| H₃PO₄ ⇌ H₂PO₄⁻ + H⁺ | pKa1 2.149 | minteq.v4.dat 2.148 |
| H₂PO₄⁻ ⇌ HPO₄²⁻ + H⁺ | pKa2 7.199 | minteq.v4.dat 7.198 |
| HPO₄²⁻ ⇌ PO₄³⁻ + H⁺ | pKa3 12.342 | minteq.v4.dat 12.375, phreeqc.dat 12.346 |
| CO₂(g) ⇌ CO₂(aq) | log K −1.469 | phreeqc.dat −1.468 (within 0.02 to 60 C) |
| NH₃(g) ⇌ NH₃(aq) | log K 1.749 | phreeqc.dat 1.7966, wateq4f.dat 1.77, NBS's own 1.761 |

**Ammonia's diffusion in air**: Tang, Cox and Kalberer 2014 (Atmos. Chem. Phys. 14, 9233), Table 2, NH₃ in air
176 ± 10 Torr cm²/s at 296 K, that is 0.2316 cm²/s at 1 atm; carried to 298.15 K by the power 1.78 fitted to
Weissman 1964's NH₃–N₂ rows at 293 to 523 K (their Table 3): **0.2346 cm²/s, exponent 1.78**.

**The ions' diffusion**: the CRC Handbook's "Ionic conductivity and diffusion at infinite dilution" (Vanýsek, pp.
5-77 to 5-79): Cl⁻ 2.032, K⁺ 1.957, NH₄⁺ 1.957, acetate 1.089, HCO₃⁻ 1.185, CO₃²⁻ 0.923, H₂PO₄⁻ 0.959, HPO₄²⁻ 0.759,
PO₄³⁻ 0.824 (10⁻⁹ m²/s; its Na⁺, H⁺, OH⁻ and SO₄²⁻ agree with Li and Gregory's to the printed digit). Dissolved CO₂
1.92 and NH₃ 2.28, PHREEQC v3's phreeqc.dat `-dw`.

**The activity model**: Pitzer and Mayorga 1973 (read from the LBL preprint of J. Phys. Chem. 77, 2300, through the
Wayback Machine; pytzer's transcription of the published paper agrees): Table I HCl (0.1775, 0.2945, Cφ 0.0008),
NaCl (0.0765, 0.2664, 0.00127), KCl (0.04835, 0.2122, −0.00084), NH₄Cl (0.0522, 0.1918, −0.00301), KOH, NaH₂PO₄,
KH₂PO₄; Table II the acetates; Table VI K₂SO4, (NH₄)₂SO₄, Na₂HPO₄, K₂HPO₄, CuCl₂, NiCl₂ (their (4/3)β and
(2^(5/2)/3)Cφ unscaled); Table VIII Na₃PO₄ and K₃PO₄ ((3/2)β, (3^(3/2)/2)Cφ unscaled). The carbonates are Harvie,
Møller and Weare 1984's (Na⁺–CO₃²⁻ 0.0399, 1.389, 0.0044 and K⁺–CO₃²⁻ as pitzer.dat has them; Na⁺–HCO₃⁻ 0.0277,
0.0411 and K⁺–HCO₃⁻ 0.0296, −0.013, −0.008 as pytzer transcribes them: pitzer.dat's newer refits, Appelo 2015, were
not taken), K⁺–HSO₄⁻ pitzer.dat's. Gates: Hamer and Wu 1972 (J. Phys. Chem. Ref. Data 1, 1047, Tables 4, 16 and 28)
for HCl, NaCl and KCl within 2 % to 3, 6 and 4 mol/kg (`measured: hydrochloric acid's, sodium chloride's and
potassium chloride's mean activity coefficients are Hamer and Wu's`), and IUPAC's primary pH standards (Buck et al.
2002, Pure Appl. Chem. 74, 2169, Table 2): 0.025 mol/kg KH₂PO₄ + 0.025 Na₂HPO₄ reads 6.863 (6.865), 0.025 NaHCO₃ +
0.025 Na₂CO₃ 9.987 (10.012), within 0.04 at 10 and 40 C (`measured: the IUPAC primary pH standards`).

## Salts (Stage 64)

The crystals experiments 14 to 20 weigh: sodium chloride, potassium chloride, ammonium chloride, sodium hydrogen
carbonate, sodium carbonate and its decahydrate (the solid in contact with its saturated solution at 25 C), anhydrous
sodium acetate, and potassium hydrogen phthalate (KHP). Read 2026-11-26.

| Crystal | NBS page | ΔfH° kJ/mol | S° (the model's) | Cp° | density g/cm³ |
|---|---|---|---|---|---|
| NaCl | 2-301 | −411.153 | 72.31 (NBS 72.13) | 50.50 | 2.17 |
| KCl | 2-330 | −436.747 | 83.31 (82.59) | 51.30 | 1.988 |
| NH₄Cl | 2-68 | −314.43 | 94.70 (94.6) | 84.1 | 1.519 |
| NaHCO₃ | 2-314 | −950.81 | **95.33** (101.7) | 87.61 | 2.20 |
| Na₂CO₃ | 2-313 | −1130.68 | **126.50** (134.98) | 112.30 | 2.54 |
| Na₂CO₃·10H₂O | 2-314 | −4081.32 | 556.31 (562.7) | 550.32 | 1.46 (Merck) |
| CH₃COONa | 2-315 | −708.81 | 123.13 (123.0) | 79.9 | 1.528 |
| KHC₈H₄O₄ (KHP) | Kong et al. 2010 | −1028.05 | 229 (derived) | 211.14 | 1.644 (COD 1511782) |

- **Each crystal's entropy is the one NBS's own Gibbs energies imply** through its dissolution, S° = S°(its ions in
  water) − (ΔsolH − ΔsolG)/T, ΔsolG and ΔsolH from NBS's printed ΔfG and ΔfH of the crystal and of its "ai" row: NBS
  relaxed the G-H-S constraint of the carbonates, and NaHCO₃'s printed S° made its solubility half the measured.
  For the chlorides and the acetate the two agree within 0.7 J/K mol.
- **KHP**: Kong, Di, Xu, Yang and Tan 2010 (J. Chem. Eng. Data 55, 2185; NIST ThermoML): ΔfH −1028.05 ± 0.61
  kJ/mol, and Cp 211.14 J/K mol at 298.15 K between their points. Its S°, 229 ± 10 J/K mol, is their heat capacities
  integrated (182.90 from 78.7 to 298.15 K, trapezoids) and a Debye curve fitted to their 78.7 to 100 K points below
  (46): a derived value; only its difference from phthalate's anchor enters, and that is fitted to the solubility.
- **Solubilities, the gates** (`measured: each salt saturates its solution at its measured solubility`), the
  saturation index at the measured molality: NaCl 6.157 mol/kg at 25 C and 6.490 at 80 (IUPAC-NIST Solubility Data
  Series 47, the evaluators' values), +0.007 and +0.076 (Pitzer's 25 C parameters held); KCl 4.769 and 6.139 at 60
  (SDS 47), −0.045 and −0.052; NH₄Cl 7.393 (SDS 47), −0.10, past Pitzer and Mayorga's 6 mol/kg; NaHCO₃ 1.2207 (Zhou
  et al. 2017, ThermoML) and 1.720 at 50 C (Seidell 1919: Dibbits, Fedotieff), +0.004 and +0.003; the decahydrate
  2.79 at 25 C and 1.179 at 10 (Wells and McAdam 1907, Seidell 1919), +0.011 and +0.077; KHP 0.558 at 25 C and 0.710
  at 35 (Hendrixson 1920, Seidell 1940), nought by the calibration below. Anhydrous Na₂CO₃ dissolves past the
  decahydrate's saturation, as it does.
- **Their growth** is copper sulfate's pentahydrate's (Stage 23), a stand-in: no rate read. Each dissolves at
  transport's pace (Stage 57), which is what an experiment weighs it for.
- Not modelled: sodium acetate's trihydrate (no heat capacity read), the phosphates' hydrates, KHP's own Pitzer pair
  with K⁺ (none exists in the sources read).

## Indicators (Stage 64)

Phenolphthalein, bromothymol blue and methyl red, and phthalic acid (KHP's). Read 2026-11-26.

- **Phenolphthalein** (C₂₀H₁₄O₄): Tamura, Abe, Ito and Maeda 1996 (Anal. Sci. 12, 927, J-STAGE): the colourless
  lactone H₂PP and HPP⁻, pK1 9.05, the red dianion PP²⁻, pK2 9.50 (25 ± 2 C, 0.2 M phosphate buffers). Its fading to
  the colourless carbinol in strong base (Tam and Chau 1992: k1 0.43 per M per s; Tamura's own is fifty times slower)
  is not modelled. Its dianion's spectrum is **read from published plots**: Tamura's Fig. 1, the pH 11.5 curve, traced
  (552.8 nm, 3.71 × 10⁴ L/mol/cm, its second band near 376 nm), the wavelengths moved +2.8 nm to the paper's stated peak.
- **Bromothymol blue** (C₂₇H₂₈Br₂O₅S): the yellow monoanion and the blue dianion (Shimada and Hasegawa 2017,
  Spectrochim. Acta A 185, 104), the thermodynamic pKa 7.5; Schill's 7.12 at an ionic strength of 0.1 (quoted by
  Avdeef 2023) is the gate on the activity model, which gives 7.10 there. Spectra: Hoang et al. 2026 (J. Sci. Tech.,
  Le Quy Don Tech. Univ., Fig. 2(d)), traced every 5 nm and scaled to the 49th IChO's (2017) 16,600 at 430 nm and
  38,000 at 620 nm. The red form below pH 1 is left out (its spectrum unread).
- **Methyl red** (C₁₅H₁₅N₃O₂): the red zwitterion HMR and the yellow MR⁻, pKa 4.82 at 25 C (Ramette, Dratz and Kelly
  1962, from IUPAC's digitised pKa dataset; Tobey 1958 measured 5.02 at 27.2 C). Spectra: Tobey's Fig. 2, his plotted
  points over 2.97 × 10⁻⁵ M (his recipe): HMR 520 nm, 4.42 × 10⁴; MR⁻ 425 nm, 1.84 × 10⁴ (Merck's specification agrees;
  the IChO's 21,500 for the red form, half, is not taken). H₂MR⁺ below pH 2.5 is left out.
- **Their thermodynamics**: each fully deprotonated form anchored at nought (no reaction makes or breaks the dye), the
  others by the acid's constant with no heat of ionisation: none was read, so their colours do not move with
  temperature. Their diffusion, 3.8 to 4.5 × 10⁻¹⁰ m²/s, is the mean of the Wilke–Chang and Hayduk–Minhas correlations
  (no measurement read); acetic acid's 1.35 × 10⁻⁹ and phosphoric acid's 1.25 × 10⁻⁹ likewise.
- **Phthalic acid**: Hamer, Pinching and Acree 1945 (J. Res. NBS 35, 539): pK1 2.9496 at 25 C, ΔH −2.665 kJ/mol, ΔS
  −65.4, ΔCp −90.0; Hamer and Acree 1945 (J. Res. NBS 35, 381): pK2 5.4083, ΔH −2.074, ΔS −110.5, ΔCp −293.3 (minteq.v4.dat
  agrees to 0.001). Its anchor, phthalate's ΔfH −751.99 kJ/mol and S° 81.06 J/K mol, is **calibrated** so that KHP
  saturates at Hendrixson's 0.558 and 0.710 mol/kg (25 and 35 C): KHP's heat of solution then 25.7 kJ/mol (Stage 341,
  with the activities' change with temperature, every phthalate species moved with it; −749.62, 89.23 and 28.1 until
  then). 0.05 mol/kg
  KHP reads pH 3.987 against IUPAC's primary standard 4.005 (`measured: phthalic acid's constants`), K⁺ with hydrogen
  phthalate given no Pitzer pair.

## Methyl orange (Stage 1307)

- **Its constant**: Goto 2026, Mendeley Data 10.17632/jp2j9hz6v9, version 2 (CC BY 4.0), spectra in water at twelve pH from 2 to 7, 25.0 ± 0.1 °C, 0.10 mol/L of NaCl, 10 mm cells.
  Two forms and one constant through every nanometre from 350 to 650 give pK' 3.298 (3.289 to 3.320 by halves of the range); how it is read was written before it was computed
  (`docs/TDD_1307_METHYL_ORANGE.md`). At zero ionic strength 3.431, by the game's own activities; the gate holds the game to 3.289 to 3.320 at the dataset's salt.
- **Its colours**: the shapes are the same dataset's (red's peak 508 nm, yellow's 464, crossing at 471). The scale is **an estimate**: the yellow form 19,652 L/mol/cm at 464 nm, the
  median of three measured calibrations in water, 15,877 (Monteil et al. 2016, pH 14), 19,652 (Ibrahim et al. 2023) and 25,320 (Sabatini et al. 2021, pH 5.5); the red form is then
  34,300 at 508. Some −20 to +30 %. Refused by terms written before: 5,680 and about 7,700 (too weak for the band), and Inagawa et al. 2020's stated 1.0 × 10⁻⁵ mol/L and a
  126,161 at 505 nm (too strong); the median of all seven is the same.
- **No heat of ionisation is read**: its colour does not move with temperature, as the other indicators' does not.
- **Diffusion** 4.3 × 10⁻¹⁰ m²/s, both forms, estimated: the mean of the Wilke–Chang and Hayduk–Minhas correlations (5.23 and 3.30), Le Bas's volume 330 cm³/mol.

## Ice (Stage 71)

`docs/TDD_71_ICE.md`; GAME_SPEC §8, §9. Fetched 2026-11-27.

| Value | Used | Source and fit | Gate | Confidence |
|---|---|---|---|---|
| Ice Ih at its melting point (`species.json`, `ice`) | density 0.916721 g/cm³; cp 37.773 J/(mol K); hf −292.7768 kJ/mol and s0 44.6665 J/(mol K) at 298.15 K | IAPWS R10-06(2009), *Revised Release on the Equation of State 2006 for H2O Ice Ih* (Feistel and Wagner, *J. Phys. Chem. Ref. Data* 35, 1021, 2006), Tables 5 and 6: melting at 101 325 Pa at 273.152519 K; there ice's h −333 354.87 J/kg, s −1220.7693 J/(kg K) (the liquid's at the triple point 0), cp 2096.71 J/(kg K), ρ 916.721 kg/m³. With the liquid's (NIST WebBook, IAPWS-95, at 273.16 K and 0.101325 MPa) the heat of fusion is 333.427 kJ/kg, 6006.8 J/mol (M 18.0153). hf and s0 are fitted so that with water's own constant cp (75.375) the model melts at IAPWS's point with its heat: its ice then has IAPWS's absolute entropy at the melting point, 41.36 J/(mol K) (Pauling's residual entropy in), a check, not a fit | `measured: water freezes at IAPWS's point with its heat of fusion, ice its entropy there (Stage 71)`: 273.15227 K, 6006.84 J/mol | high |
| Ice's thermal conductivity | 2.24 W/(m K) | Carnahan, Wolfenbarger, Jordan and Hesse, *Earth Planet. Sci. Lett.* 563, 116886 (2021; arXiv 2011.12502): "the model k = 612/T fits the data well over temperatures ranging from 30 to 273 K", experimental accuracy about 10 % (Slack 1980's best estimate) | (a powder bed's, Stage 53) | medium |
| Solutions' freezing points | none: through the water's activity (Pitzer's, §10) | International Critical Tables IV (1928), Hall and Sherrill, "Freezing-point lowerings of aqueous solutions": CuSO₄ p. 256 (Δt/N 2.703 at 0.01 mol/kg to 1.690 at 0.8; the eutectic with the pentahydrate 0.846 mol/kg, −1.43 °C), NaCl p. 258 (3.604 at 0.01 to 3.785 at 4.0; the eutectic with the dihydrate 5.20 mol/kg, −21.12 °C). The model's: CuSO₄ within 1.2 % to 0.8 mol/kg; NaCl within 0.4 % to 0.1, 3 % at 1, 6 % at 2, 9 % at 4 with Pitzer's 25 °C parameters at 0 °C; since Stage 341, at their temperature, 0.7 % at 1, 1.0 % at 2, 1.4 % at 4 (held to 2 %); with no dihydrate, ice meets the anhydrous salt near 6 mol/kg, −26 °C | `measured: solutions freeze at the International Critical Tables' points (Stage 71)` | high (the tables) |
| Water's supercooling: ice's first crystal (`water_freezing`'s nucleation and its barrier) | 1.0588e13 per kg of water per second × e^(−0.23724 / ln² S), S = e^(A/RT) | Wilson and Haymet, *Condens. Matter Phys.* 19, 23602 (2016; arXiv 1603.07126), Table 1: 300 µL of water in borosilicate tubes cooled at 4.5 K/min, at least 300 freezing cycles each, median freezing temperature −9.9, −10.8, −9.4, −9.6, −12.0, −11.0 °C over six tubes (mean −10.45), stirring at 600 or 2000 rpm no matter. The width: one sample's 10–90 % spread of 0.7 K (Wilson, *Supercooling of water*, InTech) is 4.41 per K in a rate e^(b ΔT); Vali (*Atmos. Chem. Phys.* 8, 5017, 2008): 0.4 K colder at six times the rate, alike. Fit: the barrier from the slope 4.41 per K at −10.45 °C on the model's own ln S, the rate from one nucleus in 0.3 g by −10.45 °C at 4.5 K/min. A student's tube in air reaches about −5 °C (Tan et al., *Am. J. Phys.* 84, 293, 2016): a less clean one | `measured: water supercools in a glass tube to Wilson and Haymet's median, colder as it cools faster (Stage 71)`: −10.44 °C at 4.3 K/min | medium: set by the container and the water, scattered (−5 to −16 °C across studies) |
| Ice's growth and melting (`water_freezing`'s prefactor) | at its surface 1e5 mol/m²/s, Ea 0, in series with the heat its change carries: Nu k / d (T − T_eq) / ΔH, Nu Sano's form with the Prandtl number (2 at rest; Stage 490: at rest 2 / (1 − a/b), each grain conducting to its share of the liquid, (b/a)³ = 1 + V_liquid / V_solid: steady conduction between concentric spheres, the outer one Happel's cell holding the grain's share of the fluid, *AIChE J.* 4, 197, 1958) | **calibrated**: ice's own attachment is fast (cm/s per kelvin) and set large enough that heat sets the pace. Checks: an 18 mm ice ball in turbulent water melts at h = 5380 W/(m² K) (Machicoane, Bonaventure and Volk, *Phys. Fluids* 25, 125101, 2013); dendrites grow into supercooled water at 0.33–1.2 mm/s at 2 K (Shibkov's data as Grivet et al., *PRL* 128, 254501, 2022, fit them: 4.83e-5 ΔT^2.78 m/s; Lindenmeyer and Chalmers 1966: 0.228 ΔT^2.39 mm/s) | `ice: melting in water is limited by the heat the water carries to it, Nu 2 at rest and more stirred (Stage 71)`, `ice: crushed ice in a little of its meltwater takes heat across the film between its pieces, not a piece's size (Stage 490)` | medium |
| Ice grown into a supercooled liquid (`ice`'s `grain_um`) | a mush of crystals no larger than 100 µm | **calibrated**: dendrites fill a supercooled liquid with ice of a large area, so its freezing plateau stands near its freezing point (a 0.3 g tube within 3 mK while a −40 °C bath draws its heat); no open measured arm spacing found (solutions' spacing grows as the square root of the freezing time, Journal of Glaciology) | `ice: a supercooled tube jumps back to its freezing point and holds there while it freezes, every invariant held (Stage 71)` | low |
| A test tube (`data/glassware.json`, `test_tube`) | 16 × 150 mm, 18 mL, 1.8 mm wall, a round floor | ISO 4142, a heavy-wall tube: PYREX 1624/12M (DWK's listing: "conforms to ISO 4142", 16 x 150 mm, 18 mL, 1.8 mm wall) | `glassware: a test tube is ISO 4142's, its round floor its own radius (Stage 71)` | medium (a maker's listing) |
| Ice seen (`data/optics/media.json`, `ice`) | the visible: a diffuse reflectance of 0.9, flat; the long wave: a grey emissivity of 0.97 | Warren and Brandt, *J. Geophys. Res.* 113, D14220 (2008), "Optical constants of ice from the ultraviolet to the microwave: a revised compilation", its table (atmos.uw.edu/ice_optical_constants/IOP_2008_ASCIItable.dat; n 1.3110, k 2.29e-9 at 550 nm): over 8–14 µm the normal emissivity 1 − R from its 32 rows, 0.970 on average (0.94 to 0.99). The visible: Grenfell, Warren and Mullen, *J. Geophys. Res.* 99(D9), 18669 (1994): fine snow's albedo 0.96–0.98 across the UV and visible, nearly independent of grain size; crushed ice's set a little under it (**calibrated**). A clear piece in water is nearly invisible (n 1.31 against 1.33); the pass draws ice as a powder, white | (the optical tests' scenes) | medium (the long wave); calibrated (the visible) |


## Holders (Stage 423)

| Value | Used | Source | Test | Confidence |
|---|---|---|---|---|
| Centrifuge tubes (`data/glassware.json`, `centrifuge_tube`) | 15 mL: 17 × 134 mm; 50 mL: 29 × 147 mm; conical, glass, a screw cap | The makers' listings, read 2026-12-12: Corning's PYREX 8082-15 ("PYREX 8082-15": 15 mL conical centrifuge tube with white graduations and a screw cap, O.D. 17, length 134 mm approx., a phenolic 15-415 cap, graduated from the tip in 0.1 mL); Kimble's KIMAX 0553832C (Fisher Scientific's listing: 50 mL conical, graduated, a 24-410 screw cap, 29 mm × 147 mm, max RCF 2980). Their wall, cone and tip are not listed: design | `glassware: a centrifuge tube is its maker's, a cone from a round tip to its bore, its brim over its nominal volume (Stage 423)` | medium (a maker's listing); design (wall, cone, tip) |
| A test-tube rack (`data/instruments.json`, `rack`) | six places, holes to 30 mm, 68 mm tall, 3 mm wire | design (a stainless wire rack that takes a 50 mL centrifuge tube) | `rack: a tube loaded stands at its place, goes with the rack and lets go off it (Stage 423)` | design |

## The gas syringe (Stage 79)

`docs/TDD_79_SYRINGE.md`; GAME_SPEC §6 (Pistons), §13. Fetched 2026-11-27.

| Value | Used | Source and fit | Gate | Confidence |
|---|---|---|---|---|
| A hand's most on a plunger (`instruments.json`, `hand_force_n`) | 79.8 N, pushing or pulling | Astin, *Finger Force Capability* (MS thesis, Virginia Tech, 1999), as Vo et al. give it (*J. Med. Eng.* 2016, "The Biomechanics and Optimization of the Needle-Syringe System for Injecting Triamcinolone Acetonide into Keloids"), quoted in US 11007299 B2: "An injection is conventionally performed with the thumb pushing on the plunger while the ipsilateral index and middle fingers are used to stabilize the syringe flanks. In this position, the average maximum force that can be generated is 79.8 N (males: 95.4 N, females: 64.1 N)". Sheikhzadeh et al. (*Appl. Ergon.* 43, 368, 2012), as the same patent gives them: 45–77 N across two syringes. A pull is taken as the push (none found) | `syringe lab: a hand pushes with at most its force: held toward nothing, the capped syringe stops where its air holds the hand (Stage 79)`: its force 79.8 N at rest | medium (a secondary quotation; the person varies) |
| Air's viscosity (`solutions.json`, `gas_viscosity`) | 15.88 to 20.88 µPa s from −25 to 80 °C, read between rows | Engineering ToolBox, *Air – Dynamic and Kinematic Viscosity*, at 1 atm (−25, −15, 0, 25, 30, 60, 80 °C: 15.88, 16.40, 17.15, 18.37, 18.60, 19.99, 20.88 µPa s); within 1 % of Lemmon and Jacobsen, *Int. J. Thermophys.* 25, 21 (2004): 18.54 µPa s at 300 K and 0.1 MPa | `measured: air's viscosity is the table's at its rows, within 1 % of Lemmon and Jacobsen's (Stage 79)` | medium (a secondary table, held to the primary at one point) |
| A tube between syringes (`glassware.json`, `tubing`); a syringe's nozzle (`nozzle_bore_mm`) | 4 mm bore, 30 cm; a nozzle of 2 mm bore, 10 mm long | **design**: ordinary silicone tubing (the user's choice); a gas syringe's nozzle. What crosses: Hagen–Poiseuille's `G = π r⁴ / 8L`, the pieces in series | `syringe: a tube holds back what crosses it ... (Stage 79)` | design |
| A gas syringe (`glassware.json`, `gas_syringe`) | 100 mL over a 120 mm scale (a bore of 32.6 mm), 37 mm across, a 10 mm nozzle at its foot | **design**: glass gas syringes of 100 mL are sold 40 mm across (outside) and about 220 mm long (scienceequip.com.au's listing); no bore published | (the geometry's own test) | design |
| Its plunger's friction, drag and lock; a hand's pace | 0.3 N; 20 N s/m; a clamp of 300 N; 0.3 m/s | **design**: a ground-glass plunger moves under a light touch (gas syringes are ground so that friction does not bias a reading: 0.3 N on its bore holds a band of 0.36 kPa about the room's, which puts Charles's absolute zero 4 K low); a free one on 100 mL of air settles in a few hundredths of a second; its lock holds more than a hand pushes and less than its glass bears; a hand moves it at a person's pace, pushing only as hard as that takes (a hand at its most against nothing heated a few millilitres of air past 100 C, the user's stress) | (the four setups' tests; the experiments') | design |

## Conductivity (Stage 65)

A solution's conductivity (GAME_SPEC §10), and each ion's mobility with temperature. Read 2026-11-27.

- **Sources read**:
  - MacInnes, *The Principles of Electrochemistry* (Reinhold 1939; archive.org's text of dli.ernet.474912). Its
    Table 3-I is Jones and Bradshaw's KCl standards (1933, J. Am. Chem. Soc. 55, 1780): 71.1352, 7.41913 and
    0.745263 g of KCl per 1000 g of solution in vacuum (1, 0.1 and 0.01 demal), 0.065176, 0.0071379 and 0.00077364
    S/cm at 0 C; 0.09783, 0.0111667 and 0.0012205 at 18 C; 0.111342, 0.012856 and 0.00140877 at 25 C.
  - Its Table 3-II is MacInnes and Shedlovsky's acetic acid at 25 C (1932, J. Am. Chem. Soc. 54, 1429): c × 10³
    equivalents per litre, and Λ in S cm²/mol: 0.028014 and 210.38, 0.15321 and 112.05, 1.02831 and 48.146, 2.41400
    and 32.217, 5.91153 and 20.962, 12.829 and 14.375, 50.000 and 7.358, 52.303 and 7.202.
  - Its Table 18-II is Shedlovsky's KCl and NaCl at 25 C (1932, J. Am. Chem. Soc. 54, 1405), observed: at 0.0001,
    0.0005, 0.001, 0.005, 0.01, 0.02, 0.05, 0.1 and 0.12 mol/L, KCl 148.94, 147.81, 146.95, 143.55, 141.27, 138.34,
    133.37, 128.96 and 127.69; NaCl 125.59, 124.50, 123.74, 120.65, 118.51, 115.76, 111.06, 106.74 and 105.48.
  - Hamer and DeWane, *Electrolytic conductance and the conductances of the halogen acids in water*, NSRDS-NBS 33
    (1970), from nvlpubs.nist.gov:
    - Table 2, water's dielectric constant from 0 to 100 C (Malmberg and Maryott 1956).
    - Table 3, B1 and B2 for 1–1 electrolytes: 0.2211 and 29.817 at 0 C, 0.2300 and 60.639 at 25, 0.2416 and 100.31
      at 50, 0.2737 and 202.71 at 100.
    - Table 11, HCl's Λ at 25 C: 424.5, 422.6, 421.2, 415.7, 411.9, 398.9, 391.1, 360.7 and 332.2 at 0.0001, 0.0005,
      0.001, 0.005, 0.01, 0.05, 0.1, 0.5 and 1.0 mol/L; at 0.01 mol/L, 288.6, 350.3, 472.2 and 530.3 at 5, 15, 35 and
      45 C.
    - Table 12, HCl's Λ° at 0 to 45 C by 5: 265.03, 297.42, 329.78, 362.05, 394.16, 426.06, 457.65, 488.91, 519.75 and
      550.12.
- **The model**:
  - Each ion's limiting molar conductivity is Nernst and Einstein's, `z² F² D / (R T)`, from its diffusion coefficient
    (the same table's: Li and Gregory; Vanýsek). Its D alone gives 149.80 for KCl against Shedlovsky's 149.86, and
    425.94 for HCl against 426.06.
  - Each is lowered by Robinson and Stokes' extended Onsager form, per ion, `(B1 z² λ° + ½ B2 z²) √I / (1 + B a √I)`.
    B1, B2 and B are their numerical forms in ε, η and T, and match NSRDS 33's Table 3 within 0.3 %.
  - The ion size a, 4.2 Å, is **calibrated** to KCl, NaCl and HCl at 0.1 mol/L. All three then lie within 0.5 % to
    0.1 mol/L.
  - Past 0.1 mol/L the model reads HCl high: 2.5 % at 0.5 mol/L and 8 % at 1. The demal 1 KCl reads low: 1.5 % at
    25 C, 2.7 % at 18 C and 5.9 % at 0 C. The solution's own viscosity and ion association are not modelled (declared).
- **Walden's exponents** (`walden`): D ∝ T η^−p, both **calibrated** on the table's own viscosity (IAPWS 2008).
  - The ions' p = 0.87, fitted to the 0.01 demal KCl standard at 0 and 18 C. All three standards up to 0.1 demal then
    read within 0.5 % at 0, 18 and 25 C. Stokes and Einstein's p = 1 read them 9 % low at 0 C.
  - H⁺'s p = 0.61, fitted to HCl's Λ° from 5 to 45 C with Cl⁻ at 0.87. That fit holds within 0.7 % from 5 to 45 C,
    and is 1.8 % high at 0 C.
  - K⁺ and Cl⁻ are taken alike, and every other ion as they are, OH⁻ included (its own temperature data not read). A
    neutral solute keeps 1 (Wilke and Chang's form).
- **A room's carbon dioxide** (`ROOM_CO2_PPM`, `lab.cpp`; a bench's `co2_ppm`): 420 ppm, of the order of today's
  atmosphere (NOAA's global mean for 2023, 419.3 ppm), a design value, not a model's constant. Water open to it reads
  0.80 µS/cm at 25 C (`lab: a vessel's liquid reads its conductivity`), as water at equilibrium with air does
  (pH 5.6).
- **Checks**: acetic acid's Λ is within 1.2 % of MacInnes and Shedlovsky's, its ionisation (Stage 64's pKa 4.76) and
  its ions' conductivity together. Pure water reads 0.0549 µS/cm, ASTM D1193's Type I 0.0550 (18.2 MΩ cm).

## Metals and precipitates (Stage 76)

Calcium, magnesium, barium, silver, iron, zinc, aluminium and cobalt, nitrate, their salts and their precipitates
(GAME_SPEC §9). Read 2026-11-27.

- **Atomic weights**: CIAAW's abridged table (ciaaw.org): Ca 40.078, Mg 24.305, Ba 137.33, Ag 107.87, Fe 55.845, Zn
  65.38, Al 26.982, Co 58.933.
- **The ions' ΔfH° and S°: the NBS tables** (Wagman et al. 1982; the scan Stage 64 read, printed page 2-N its PDF
  page N + 8), the ao rows: Ca²⁺ −542.83 / −53.1 (2-267), Mg²⁺ −466.85 / −138.1 (2-260), Ba²⁺ −537.64 / 9.6 (2-282),
  Ag⁺ 105.579 / 72.68 (2-160), Fe²⁺ −89.1 / −137.7, Fe³⁺ −48.5 / −315.9, FeOH²⁺ −290.8 / −142. (2-177), Zn²⁺
  −153.89 / −112.1 (2-138), Al³⁺ −531. / −321.7 (2-127), Co²⁺ −58.2 / −113. (2-170), NO₃⁻ −205.0 / 146.4 (2-64).
  **AlOH²⁺**: NBS prints its ΔfG° alone (−694.1); its ΔfH° −769.02 and S° −187.06 are **calibrated** to MINTEQ v4's
  hydrolysis, Al³⁺ + H₂O = AlOH²⁺ + H⁺, log K −4.997 and 47.81 kJ (NIST 46.3), on the model's Al³⁺ and water (NBS's
  ΔfG° −694.1 against the −693.6 that implies).
- **The ions' Cp° and V°: OBIGT** (inorganic_aq.csv; Shock and Helgeson 1988; Shock, Sassani et al. 1997; Akinfiev and
  Zotov 2001 for Ag⁺; Akinfiev and Tagirov 2014 for Zn²⁺; Tagirov and Schott 2001 for Al³⁺ and AlOH²⁺), in cal × 4.184,
  shifted by the charge as Stage 64's: Cp − 216.35 z, V − 16.74 z.
- **The precipitates**: ΔfH° NBS's (AgCl −127.068, Ag₂O −31.05, BaSO₄ −1473.2, BaCO₃ −1216.3, calcite −1206.92, gypsum
  −2022.63, Ca(OH)₂ −986.09, Mg(OH)₂ −924.54; Fe(OH)₂ −569.0 and Fe(OH)₃ −823.0 as NBS's "precipitated"; Zn(OH)₂ ε
  −643.25, the one form NBS gives whole; Al(OH)₃ amorphous −1276.; Co(OH)₂ pink precipitated −539.7). Each **S° is
  calibrated** so that the solubility product is MINTEQ v4's, as minteq.v4.dat's PHASES write it (AgCl −9.75, Ag₂O
  12.574 with 2 H⁺, BaSO₄ −9.98, BaCO₃ −8.57, calcite −8.48, gypsum −4.61, Ca(OH)₂ 22.804, Mg(OH)₂ (brucite) 16.844,
  Fe(OH)₂ 13.564, Fe(OH)₃ (ferrihydrite) 3.191, Zn(OH)₂ (ε) 11.534, Al(OH)₃ (am) 10.8, Co(OH)₂ 13.094): within
  3.3 J/K of NBS's own entropies but iron(II) hydroxide's (50.29 against 88.: MINTEQ's fresh precipitate is more
  soluble than NBS's), and every reaction's heat within 6 kJ of MINTEQ's but iron(III) hydroxide's (−83.0 against
  −73.4: NBS's precipitate against the ferrihydrite MINTEQ's K is of).
- **The precipitates' Cp°**: NBS's where it prints one (AgCl 50.79, Ag₂O 65.86, BaSO₄ 101.75, BaCO₃ 85.35, calcite
  81.88, gypsum 186.02, Ca(OH)₂ 87.49, Mg(OH)₂ 77.03, Zn(OH)₂ ε 72.4); OBIGT's for Fe(OH)₂ (21.3 cal), the amorphous
  Al(OH)₃ (gibbsite's 91.7 J, assumed alike) and Co(OH)₂ (its Maier–Kelley coefficients at 298.15 K, 90.0 J);
  Fe(OH)₃'s none read, **Kopp's** rule from Fe(OH)₂'s, 3/2 of it, 133.7. With them calcite's, gypsum's, barite's
  and witherite's log K follow wateq4f.dat's analytic expressions within 0.07 to 50 C, 0.16 at 80 C.
- **Densities**: the CRC Handbook's (PubChem: AgCl 5.56, BaSO₄ 4.49, BaCO₃ 4.43, gypsum 2.32, Ca(OH)₂ 2.24, Mg(OH)₂
  2.36, Fe(OH)₂ 3.4, Fe(OH)₃ 3.65, Al(OH)₃ 2.42; Wikipedia's infoboxes for Ag₂O 7.14, Zn(OH)₂ 3.053, Co(OH)₂ 3.597);
  calcite's specific gravity 2.71.
- **The activity model**: Pitzer and Mayorga 1973 as pytzer transcribes it (Table I: AgNO₃, NaNO₃, KNO₃; Table VI,
  (4/3)β and (2^(5/2)/3)Cφ unscaled: the chlorides and nitrates of Mg, Ca, Ba, Fe(II), Co, Zn; Table VIII, (3/2)β
  and (3^(3/2)/2)Cφ unscaled: AlCl₃); Harvie, Møller and Weare 1984 for Ca²⁺ and Mg²⁺ with SO₄²⁻ and HCO₃⁻ and Ca²⁺
  with OH⁻.
- **Diffusion**: PHREEQC v3 phreeqc.dat's -dw for Ca²⁺ 0.792, Mg²⁺ 0.705, Ba²⁺ 0.848, Fe²⁺ 0.719, Al³⁺ 0.559, NO₃⁻
  1.9, Zn²⁺ 0.715 (×10⁻⁹ m²/s); the CRC Handbook's (Vanýsek) for Ag⁺ 1.648, Fe³⁺ 0.604, Co²⁺ 0.732, as aqion.de's
  table gives them; FeOH²⁺ and AlOH²⁺ their aquo ions' (none read).
- **Gates**: a saturated calcium hydroxide against NIST SRM 2193b's certificate (23 December 2024), pH(S) 13.218,
  12.815, 12.453, 12.129 and 11.709 at 5, 15, 25, 35 and 50 C: within 0.05 to 35 C, 0.07 low at 50 C (the activity
  model's parameters 25 C's); its calcium 0.0198 mol/kg at 25 C. Silver chloride in water 1.34e-5 mol/kg, in
  0.01 mol/kg NaCl 2.2e-8.
- **The precipitates' colours** (`data/optics/media.json`): the white ones a white powder's reflectance, 0.85 (as
  Stage 64's salts); iron(II) hydroxide's greenish white, iron(III) hydroxide's rust brown (sRGB about 139, 79, 45
  under D65), cobalt hydroxide's rose pink (221, 170, 166) and silver oxide's dark brown (75, 65, 57) searched and not
  found measured, each a reflectance shape **calibrated** to the colour it is described as.
- **The ions' colours** (`data/optics/media.json`, Gaussians in wavenumber):
  - *Cobalt(II)*: Ballhausen and Jørgensen 1955 (Acta Chem. Scand. 9, 397, Fig. 2; the scan through the Wayback
    Machine): [Co(H₂O)₆]²⁺ in 2 M NH₄NO₃ at 25 C, its maximum at 512 nm (the text) with ε 4.8, a shoulder at 470 to
    480 nm (3.3 to 3.7), read from the figure every 10 nm from 400 to 600 nm (±0.15). Two bands, 19,450 cm⁻¹ (2,700
    wide, 4.0) and 21,600 (3,500, 2.0), give it within 0.25.
  - *FeOH²⁺*: Byrne and Kester 1978 as Elrod 1979 (M.S. thesis, University of Rhode Island, Table 10) quotes it, 1986
    at 290 nm and 2024 at 300; King 1988 (Ph.D. dissertation, URI, Table 1, as ratios to the 272 nm isosbestic
    point's 1457: 2008 at 300, 1898 at 310, 1378 at 330), his Fig. 1 separated into its two species to 385 nm (755 at
    350, 300 at 380), all in 0.68 m NaClO₄ at 25 C. One band at 33,700 cm⁻¹ (8,900 wide, 2,000) gives it within 5 %;
    its tail past 390 nm (141 at 400, 20 at 450) is the band's, **not measured** (Byrne and Kester 1981, J. Solution
    Chem. 10, 51, reports to 400 nm, behind a paywall). Iron(III)'s yellow is this tail.
  - Fe³⁺'s own absorption, under about 100 past 330 nm, and iron(II)'s, at 960 nm, are left out: neither colours a
    solution in the visible.

## Mercury (a look at metals)

A liquid metal for the renderer's sake (the user's request, 2026-11-27: "an experiment which involves a vessel with
liquid mercury ... to see the coloration and reflection of the metallic look"). Read 2026-11-27.

- **Its weight**: CIAAW's abridged 200.59. **Its thermodynamics**: NIST-JANAF's Hg-001 at 298.15 K, Cp 27.978 and S°
  76.028 J/mol·K, ΔfH° nought. **Its density**: the CRC Handbook's 13.534 g/cm³ at 25 C (PubChem) until Stage 99, which
  gave it Holman and ten Seldam's 13.53359 and its own expansion ("Mercury, a liquid of its own (Stage 99)").
- **Its look**: until Stage 78 there was no metal in the renderer, and mercury was given an absorption that made it
  opaque (10,000 L/mol/cm, calibrated). From Stage 78 it is its measured complex index (below): a mirror.

### Liquid mercury's complex index (Stage 78)

Read 2026-11-27, for traced reflection (`docs/TDD_78_REFLECTION.md`).

- **Source**: T. Inagaki, E. T. Arakawa and M. W. Williams, "Optical properties of liquid mercury", Phys. Rev. B 23,
  5246 (1981), DOI 10.1103/PhysRevB.23.5246 (OSTI 6208778). Spectroscopic ellipsometry of liquid mercury at room
  temperature, the surface renewed by overflow, under vacuum, cyclohexane and quartz alike (no surface layer: the bulk
  liquid's), combined with the earlier ellipsometry it lists; tabulated as the dielectric function at round photon
  energies 0.2 eV apart.
- **What was read**: the table's n and k from 1.4 to 3.6 eV (885.6 to 344.4 nm, twelve rows: the visible and one row
  past each end), as transcribed by the refractiveindex.info database (`database/data/main/Hg/nk/Inagaki.yml`, git
  blob 39e1461d, fetched 2026-11-27); the paper itself was not open to us. Their ε = n² − k², 2nk come out round
  (−17.50 + 12.19i at 2.4 eV), as a table of ε converted would.
- **How it is used** (`data/optics/media.json` `indices.mercury.nk_table`): read between the rows linearly in ε against
  the photon's energy, n + ik its root, at each nanometre from 380 to 780. Normal reflectance from air 0.773 at 387 nm
  rising to 0.783 at 775 nm.
- **The check**: L. E. Smith and R. R. Stromberg, J. Opt. Soc. Am. 56, 1539 (1966), a separate ellipsometry at the
  green line, 546.1 nm: ε = −18.46 + 13.50i (n 1.485, k 4.546; quoted by Arakawa, Inagaki and Williams, ORNL
  CONF-790857-1, 1979, read through OSTI 6018359), a normal reflectance of 0.7787; Inagaki's at 546.1 nm gives 0.7792.
  n and k differ by 4 % and 2 %: a reflectance hardly tells them apart. Tuminello, Arakawa, Inagaki and Parks (J.
  Chem. Phys. 95, 4790, 1991) measured the normal reflectance directly at 24 °C and state it agrees with these
  constants; their numbers were not open to us.
- **Gate**: `measured: liquid mercury's index is Inagaki's and turns back Smith and Stromberg's share`.
- **Confidence**: high for the reflectance (0.78 ± 0.01); medium for n and k apart (a few percent); the transcription
  not yet compared with the printed table.

## Complexes (Stage 81)

Complex ions, their constants and their colours (GAME_SPEC §9; `docs/TDD_81_COMPLEXES.md`; `docs/CURRICULUM.md`, step E's
second part). Read 2026-11-27. A complex is written from its measured constant at zero ionic strength and 25 C: its
heat its measured reaction enthalpy on the model's own parts (or its NBS row where the model's parts are NBS's), its S°
the one that gives the measured log K, its Cp° and V° its parts' (the reaction's ΔCp and ΔV nought where none is
measured; water's part its molar volume, 18.069 cm³). Gate: `measured: each complex's constant is its source's at 25 C`.

| Complex | log K (from the free ion) | ΔrH kJ | Source |
|---|---|---|---|
| CuNH₃²⁺ | 4.098 | −23.38 | NBS 1982 p. 2-156 (ΔfG° 15.60, ΔfH° −38.9) with Cu²⁺ (p. 2-154: 65.49, 64.77) and NH₃(ao) (p. 2-64: −26.50, −80.29); MINTEQ v4 4.010 (line 3472, NIST 46.4) |
| Cu(NH₃)₂²⁺ | 7.507 | −46.49 | NBS (−30.36, −142.3); LLNL 7.451 (llnl.dat 2978) |
| Cu(NH₃)₃²⁺ | 10.329 | −69.50 | NBS (−72.97, −245.6); LLNL 10.272 (llnl.dat 2986) |
| Cu(NH₃)₄²⁺ | 12.362 | −92.11 | NBS (−111.07, −348.5) |
| AgNH₃⁺ | 3.310 | −28.14 (calibrated: half the diammine's) | MINTEQ v4 line 3424 (−5.934 from NH₄⁺; NH₄⁺ ⇌ NH₃ + H⁺ 9.244, line 3416). MINTEQ's heats for the silver and copper ammines (−72, −160 kJ written from NH₄⁺) are not those reactions' (from NH₃ they would be −124 and −264 kJ, where NBS's diammine is −56.3): not used |
| Ag(NH₃)₂⁺ | 7.245 (MINTEQ 7.220) | −56.29 | NBS's row, p. 2-162 (ΔfH° −111.29, S° 245.2), on the model's Ag⁺ and NH₃ (both NBS's) |
| Zn(OH)₃⁻ | −28.091 (with 3 H₂O, 3 H⁺) | 0 (MINTEQ's: none measured) | MINTEQ v4 line 766 (NIST 46.3) |
| Zn(OH)₄²⁻ | −40.488 (4 H₂O, 4 H⁺) | 0 | MINTEQ v4 line 774; NBS's ΔfG° −858.52 would give −41.53 |
| Al(OH)₄⁻ | −22.688 (4 H₂O, 4 H⁺) | 173.24 | MINTEQ v4 line 710 (NIST 46.3); NBS's row (−1502.5, 102.9) beside the model's −1501.1, 104.8 |
| FeSCN²⁺ | **3.1128, calibrated** (Stage 321, with the mixing terms; Stage 85's 2.8909; 2.981 by Davies; Stage 81's 3.5085) | −6.694 | Below, Connick and Coppel 1958 (JACS 80, 2961, pp. 2963, 2965): Q₁ = 146 ± 5 at μ = 0.40 and 123 at 1.00 (perchlorate), 25 C, ΔH₁ −1600 cal. To μ = 0 by Davies (A 0.5091, Δz² −6) it is 2.981. Stage 81 calibrated the constant alone at 0.40, iron(III) with no pair of its own (Debye–Hückel alone): 45 at 1.00. **Stage 85**: iron(III)'s pairs (with nitrate chromium(III) nitrate's, Pitzer and Mayorga 1973 Table VIII, its own not measured; with chloride Millero and Pierrot 2007's), and FeSCN²⁺'s with nitrate (Ca(NO₃)₂'s β1 and Cφ, β0 **calibrated** to 0.587, with Stage 321's mixing terms 0.118, the one that gives Below et al.'s 0.84 between the two strengths); the constant then the one that gives 146 at 0.40: 123.0 at 1.00 (Below et al.'s at both, nitrate in place of perchlorate). Past 1.0 (a standard of 0.1–0.2 M iron(III) nitrate, μ 1.2–1.7) there is no measurement: the model takes up 84 % of the thiocyanate there (a real standard about 95 %), so experiment 43 is Benesi and Hildebrand's (iron at 2–20 mM, μ about 0.5) |
| Fe(SCN)₂⁺ | **5.0844, calibrated** (Stage 321, with the mixing terms; Stage 85's 4.5923; Stage 81: 5.6655) | −11.0 | Calibrated (Stage 85: again, with iron(III)'s and FeSCN²⁺'s pairs) to Lister and Rivington's Q₂ = 15.5 at μ = 0.5, 25 C (spectrophotometric; Below et al.'s Table I; Laurence's e.m.f. 20.5 at 0.5, Betts and Dainton's 20 at 1.28 beside it). Its heat Ozutsumi et al. 1992's ΔH₂ −11.0 kJ (p. 524) |
| CoCl₄²⁻ | **−11.663, calibrated** (ThermoChimie −2.09; −13.256 before Stage 427) | 22.57 | ThermoChimie, PHREEQC's sit.dat line 2971 (Blanc et al. 2006): −2.09 and 22.57 kJ, with which the model put all of the cobalt blue from 7 M HCl (its chloride's activity that far past Pitzer's range rises steeply). **Calibrated** to Bjerrum, Halonin and Skibsted 1975 (Acta Chem. Scand. A 29, 326), Table 1 p. 328, α₄ = 0.496 in 8.23 M HCl at 25.0 C (their HCl rows 5.13 to 12.13 M: 0.166 at 7.12 M, 0.765 at 9.17 M); the model gives 0.023 and 0.962 there, its rise about three times steeper (Open). Molarity to molality by the model's own volume: (Stage 427) calibrated again (S° −65.082 to −34.59 J/K mol, its heat kept) when hydrochloric acid's volume became Krumgalz's (V° 17.824 and Pitzer's volume terms) from Stage 63's footing's 34.5 cm³/mol: 8.23 M is 9.93 mol/kg of it now (its density 1.13 gives 9.92), not about 11.5, and at the old constant α₄ fell to 0.025. CoCl⁺, CoCl₂ and CoCl₃⁻ (lines 2953 to 2965) are left out: with the model's Debye–Hückel alone for complexes and Pitzer and Mayorga's CoCl₂ pair (fitted as wholly dissociated) the four together did not settle in strong hydrochloric acid |
| HCrO₄⁻ | 6.477 (MINTEQ 6.51) | 2.95 | NBS's rows, p. 2-197 (CrO₄²⁻ −881.15, 50.21; HCrO₄⁻ −878.2, 184.1); MINTEQ v4 line 4984 |
| Cr₂O₇²⁻ (2 CrO₄²⁻ + 2 H⁺) | 14.51 (MINTEQ 14.56) | −13.83 | NBS's row (−1490.3, 261.9); MINTEQ v4 line 5000 |

- **Thiocyanate, SCN⁻**: NBS p. 2-92 (Table 23:C), ΔfH° 76.44, ΔfG° 92.71, S° 144.3, Cp° −40.2. **Chromium**: CIAAW's
  abridged 51.996.
- **Heat capacities and volumes of the chromates and thiocyanate**: OBIGT (CHNOSZ `inorganic_aq.csv`, fetched
  2026-11-27, Shock, Sassani, Willis and Sverjensky 1997): CrO₄²⁻ Cp −62.6 cal, V 19.8 cm³; HCrO₄⁻ 1.5, 44.9;
  Cr₂O₇²⁻ −29.1, 72.7; SCN⁻ −9.6, 35.7; on the model's footing, Cp − 216.35 z J/K, V − 16.74 z cm³.
- **Why each solid dissolves straight into its complex** (no new number): amounts are counted in quanta of 10⁻¹² mol,
  and where a precipitate or a complex holds a metal its free ion is far under one: a complex formed from the free ion
  alone never takes the solid. So each series is written step by step (Cu(NH₃)₃²⁺ + NH₃ → Cu(NH₃)₄²⁺), and each solid
  dissolves into its complex (Cu(OH)₂ + 4 NH₃, AgCl + 2 NH₃, Ag₂O + 4 NH₃ + H₂O, Zn(OH)₂ + OH⁻, Al(OH)₃ + OH⁻; 2 HCrO₄⁻ →
  Cr₂O₇²⁻ + H₂O): their constants are the species' rows'.

**Colours** (gate: `measured: the complexes' absorption is their sources'`):
- **CrO₄²⁻**: Haupt 1952 (J. Res. NBS 48(6), 414, RP2331), Table 1 p. 418, column 11 (a_M): 0.0400 g/L K₂CrO₄ in 0.05 N
  KOH, 25 C, 1 cm; 380 nm 4526, 400 nm 1922, 450 nm 160, 490 nm 6; .000 at 500 nm (`data/optics/chromate.csv`).
- **Cu(NH₃)₄²⁺**: Bjerrum 1932 (Kgl. Danske Vid. Selsk. Math.-fys. Medd. XI, Nr. 10), Table 14 p. 26: 465 nm 4.3 to 600 nm
  51.6 (its maximum) to 690 nm 31.3, 15 C; added: nought at 380 nm, 690 nm's value held past it.
- **The lower ammines**: not measured here; **calibrated** between the aqua ion's and the tetrammine's by n/4.
- **CoCl₄²⁻**: Bjerrum, Halonin and Skibsted 1975 (Acta Chem. Scand. A 29, 326), Table 1 p. 328, ε₄ in 13.36 M LiCl,
  25.0 C: 610 nm 279, 624 380, 641 372, 662 550, 690 600; Fig. 1: about 85 at 590 nm, 100 at 705 nm (figure); added:
  nought below 560 nm and from 740 nm.
- **FeSCN²⁺**: Ozutsumi et al. 1992, Fig. 2a curve 1 (1 M NaClO₄, 0.1 M HClO₄, 25 C, read from the figure ±10–15 %): 400 nm
  2700, 460 nm 4500, 500 nm 3800, 550 nm 1900, 600 nm 700; scaled to Betts and Dainton's 5000 ± 50 at 460 nm (JACS 75,
  5721 (1953), quoted by Below et al. 1958; not seen). **Fe(SCN)₂⁺**: calibrated, FeSCN²⁺'s shape 25 nm to the red at
  Ozutsumi's maximum, about 8800 near 485 nm (figure).
- **HCrO₄⁻**: calibrated, chromate's shape times 1576/2715 (their values at 350 nm: NBS SP 260-54 Table 6, Haupt).
- **Cr₂O₇²⁻**: its near-ultraviolet band at 350 nm, 3576 a dichromate ion (NBS SP 260-54, Burke and Mavrodineanu 1977,
  Table 6: printed 1788 per chromium; pH 3.0, 25 C, ±5 %), as a band 6000 cm⁻¹ wide; and a band at 440 nm, 250
  L/mol/cm, 3600 cm⁻¹ wide, **calibrated** to a dichromate's orange. No open source gives dichromate (or HCrO₄⁻) in
  the visible: Tong and King 1953, Davies and Prue 1955 and Fournier-Salaün 2007 were not reached (the user's choice,
  2026-11-27: "Calibrate to its look").

**EDTA and Eriochrome Black T** (gate: `measured: EDTA's constants are MINTEQ v4's, Eriochrome Black T's Lindstrom's at
0.1 ionic strength`):
- **EDTA** (Y⁴⁻, C₁₀H₁₂N₂O₈⁴⁻): MINTEQ v4 (NIST 46.2), cumulative from Y⁴⁻: HY³⁻ 10.948 (ΔH −23.43 kJ, line 7224),
  H₂Y²⁻ 17.221 (−41.00, 7232), H₃Y⁻ 20.34 (−35.56, 7240), H₄Y 22.5 (−34.31, 7248); CaY²⁻ 12.42 (−25.52, 7664), MgY²⁻
  10.57 (13.81, 7648), CuY²⁻ 20.5 (−34.73, 7408), ZnY²⁻ 18.0 (−19.25, 7352), FeY⁻ 27.7 (−11.30, 7552). Y⁴⁻'s own
  enthalpy, entropy and heat capacity are **design** (nought): no table gives them, and every reaction it is in is
  among its own forms and complexes, where they cancel. CuY²⁻'s pale blue is not modelled (no spectrum found).
- **Eriochrome Black T** (In³⁻, C₂₀H₁₀N₃O₇S³⁻): J. Lindstrom, Iowa State PhD thesis 1959 (under H. Diehl; Diehl and
  Lindstrom, Anal. Chem. 31, 414), Table 6 (thesis p. 81), at 0.100 ionic strength (KCl): pKa₃ 11.50 (Schwarzenbach
  and Biedermann's 11.55 beside it), pKa₂ 6.91 (theirs 6.3 at 0.008, 6.9 at 0.08: salt and aggregation dependent);
  the conditional constants at pH 8 and 10 give log K MgIn⁻ 7.13 to 7.26 and CaIn⁻ 5.23 (Schwarzenbach's 7.0 and
  5.40). **Calibrated** in the model's own activities to Lindstrom's at 0.100: 11.50, 6.91 (mixed: the pH meter's
  hydrogen ion activity), 7.26 (from pH 10, the titration's), 5.23; heats unknown, nought. Made again in Stage 321 with the mixing terms (the S° of HIn²⁻, H₂In⁻, MgIn⁻ and
  CaIn⁻ up by 3.655, 4.393, 4.745 and 4.743 J/(mol K): the constants had read 11.31, 6.87, 7.01, 4.98). In³⁻'s own values design,
  as Y⁴⁻'s.
- **Its colours**: Lindstrom's Figs. 6 and 7 read every 10 nm, 400 to 700 nm (±0.02 absorbance, ±1 nm), ε from the
  dye concentrations of his methods (4.969e-5 and 4.908e-5 M, 1 cm: assumed, ±3 %): HIn²⁻ blue, its maximum 33,100 at
  610 nm (his table's 32,300 at 615); In³⁻ orange, 20,900 at 500 nm; MgIn⁻ wine red, 33,200 at 560 nm (its red tail
  an upper bound: 5–10 % free dye); CaIn⁻ red, 29,300 at 540 nm. H₂In⁻'s, red, not found (his pH 3.91 curve shows no
  band, the dye aggregated): **calibrated**, MgIn⁻'s.

## Lithium and strontium (Stage 82)

For flame tests (`docs/TDD_82_FLAMES.md`). Read 2026-11-27. Gate: `measured: lithium's and strontium's ions are NBS's and
OBIGT's, their salts' pairs Pitzer and Mayorga's`.
- **Elements**: CIAAW's abridged weights, Li 6.94, Sr 87.62.
- **Ions**: NBS 1982, the ao rows: Li⁺ p. 2-290, ΔfH° −278.49, ΔfG° −293.31, S° 13.4 (Cp° 68.6); Sr²⁺ p. 2-276, −545.80,
  −559.48, −32.6 (no Cp°). Cp° and V° from OBIGT (`inorganic_aq.csv` lines 2 and 9, Shock and Helgeson 1988): Li⁺ 14.2
  cal, −0.87 cm³; Sr²⁺ −10.05 cal, −17.41 cm³; on the model's footing (Cp − 216.35 z, V − 16.74 z). NBS's and OBIGT's
  Li⁺ Cp° differ (68.6 against 59.41 J), and Sr²⁺'s ΔfG° by 4.4 kJ: NBS's enthalpy and entropy, OBIGT's Cp° and V°,
  as for Stage 76's ions.
- **Diffusion at 25 C**: the CRC Handbook (Vanýsek): Li⁺ 1.029e-9, Sr²⁺ 0.791e-9 m²/s (their conductances' Nernst–
  Einstein values; PHREEQC's −dw 1.03e-9 and 0.794e-9).
- **Pitzer pairs**: Pitzer and Mayorga 1973 (as pytzer and pitzer.dat transcribe it): LiCl Table I β⁽⁰⁾ 0.1494, β⁽¹⁾
  0.3074, C^φ 0.00359 (to 6 m); LiNO₃ 0.1420, 0.2780, −0.00551 (to 6 m); SrCl₂ Table VI unscaled 0.28575, 1.66725,
  −0.0013046 (to 4 m); Sr(NO₃)₂ 0.134625, 1.380, −0.019925 (to 2 m).

## Flame emission (Stage 82)

`data/flame.json` (`docs/TDD_82_FLAMES.md`). Gate: `measured: a flame's lines are its sources' at the
burner's temperature, its molecules' bands Meyerriecks and Kosanke's`.
- **Atomic lines** (read again at Stage 520, 2026-12-15, `docs/TDD_520_OPEN_SPECTRA.md`: before it they were an extract of
  NIST's Atomic Spectra Database, whose terms keep all rights). The National Bureau of Standards' printed tables, each
  number read on the page's image: each line's λ in air, A_ki, g_k and E_k, for Na, K, Li, Ca, Sr, Ba and Cu (five to nine
  lines each, the strongest at flame temperatures).

  | Elements | Source | Theirs |
  |---|---|---|
  | Na, K, Ca | Wiese, Smith and Miles 1969, NSRDS-NBS 22, pp. 2–4, 228, 248–249 | as printed |
  | Li | Wiese, Smith and Glennon 1966, NSRDS-NBS 4, p. 17 | whole multiplets, a multiplet a row |
  | Ba | Miles and Wiese 1969, NBS Technical Note 474, pp. 7–9 | 553.5 nm's level is printed 18080.3 cm⁻¹, which its own wavelength denies: 18060.2, as Monograph 53 has it. Four lines of its class D (within 50 %) |
  | Cu | Corliss 1970, J. Res. NBS 74A, 781, Table 3 | A_ki from gf |
  | Sr | Corliss and Bozman 1962, NBS Monograph 53, pp. 388–389 | A_ki from gA; 460.7 nm's is one over its level's lifetime, 5.216 ns (Puljic et al. 2025, Phys. Rev. A 111, 032809), since the Monograph's is a seventh of it |

  At the burner's 2200 K each element's light is within 0.96 to 1.02 of what it was, its colour within 0.001 in x and y.
  A line's light in a flame at T is in proportion to g_k A_ki exp(−hc E_k / kT) / λ over the ground level's g (the
  levels: 2S1/2 for the alkalis and copper, 1S0 for the alkaline earths), the partition function taken as its ground
  level's g: at 2200 K the excited levels hold under 1 % of an atom's population but barium's (its 5d ³D levels at
  9034 cm⁻¹, 4 %), and the partition function is common to an element's lines, so it moves no line's share within an
  element, only an element's brightness against another's, by at most 4 %. At the lab
  burner's 2200 K the strongest lines are sodium's D lines (588.995, 589.592), potassium's 766.49 and 769.90, lithium's
  670.78, calcium's 422.67, strontium's 460.73, barium's 553.55, copper's 510.55 nm: the lines of the flame tests.
- **Molecular bands**: Meyerriecks and Kosanke, "Color values and spectra of the principal emitters in colored flames",
  J. Pyrotechnics 18 (2003), Table 2: CaOH, SrOH, BaOH and CuOH, each band's peak and relative intensity (salt
  solutions in a propane flame); the peaks CaOH 625, SrOH 682, BaOH 513, CuOH 546 nm. Each band drawn as a Gaussian of
  4 nm FWHM (their spectra's widths).
- **Calibrated** (not measured, to how a flame test looks): the light of a mole in the flame (`per_mol`, gone in Stage
  1222: Planck's law times each line's width, "A salt flame's brightness (Stage 1222)"), each molecule's bands' light against
  sodium's atoms at the burner's 2200 K (Ca 0.56, Ba 4.3: 0.9 and 0.8 of their elements' light there; Sr 6.2, 0.97 of it, its atoms mostly
  bound as SrOH, its 460.7 nm line a trace and its flame crimson;
  Cu 0.5, its atoms barely excited at 2200 K, its green its CuOH's: their flames are their monohydroxides' colours,
  Gaydon's and Meyerriecks and Kosanke's), at another temperature by Boltzmann's factor for each band's photon, a loop's drop (0.02 mL; Stage 1222: 0.01 mL, measured) and its metal's life in the flame (a 1/e time of 3 s; Stage 1222: an estimate).

## Filter crucible and drying oven (Stage 85)

For experiment 10, chloride by weight (`docs/TDD_85_ANALYSIS.md`). **Design and calibrated**, not measured:
- **The crucible**: a 30 mL sintered glass filter crucible, 40 mm across, 50 mm high, of the order makers list. Its frit
  (porosity P16, pores 10–16 µm by ISO 4793's classes) passes 3 mL of water a minute through a cm² under a bar, the
  order a maker's porosity-4 frit is given; on a suction flask, a water pump's 0.85 bar under it (suction is not
  modelled as a pressure in the flask: the frit's flow is its law, Darcy's, under the pump's difference and the liquid's
  own head). Drained, it holds 0.6 mL in its frit (3 mm of frit, a third of it pores) and its cake the water of its
  pores, the cake half pores (a packed bed of fine grains, 0.4 to 0.6): a wet cake, which only drying takes.
- **The oven**: a reservoir at 110 °C and 0.3 W/K to what stands in it (a crucible's convection in an oven's air): a wet
  cake dries in about twenty minutes, the crucible near 86 °C while its water evaporates.

## Discharge lamps (Stage 85)

`data/lamps.json` (`docs/TDD_85_ANALYSIS.md`; read again at Stage 520, 2026-12-15, `docs/TDD_520_OPEN_SPECTRA.md`: before
it an extract of NIST's Atomic Spectra Database, whose terms keep all rights). Gate: `measured: a discharge lamp's lines
are its sources', and each lamp as bright as hydrogen's in its own colour`. Each number was read on the page's image.

| Lamp | Source | Its intensities | Confidence |
|---|---|---|---|
| Helium, 22 lines | W. C. Martin 1960, J. Res. NBS 64A, 19, Table 1 | on one scale, after Crosswhite and Dieke, at a few mm Hg | high |
| Neon, 36 lines | H. M. Crosswhite 1975, J. Res. NBS 79A, 17, Table III: those of 1 % of the strongest or more | flux against a tungsten lamp, from a hollow cathode at 3.5 torr; "only semiquantitative"; five lines share the highest step | medium |
| Mercury, 6 lines | Meggers, Corliss and Scribner 1975, NBS Monograph 145, Part I | relative energy, from a copper arc with 0.1 % of mercury: an arc, not a lamp | low to medium; wavelengths high |
| Hydrogen, 7 lines | wavelengths and A: Wiese, Smith and Glennon 1966, NSRDS-NBS 4, p. 2 | **calculated**: g A exp(−E/kT) / λ at 30,000 K, the temperature chosen so Hα is 2.8 times Hβ | wavelengths high; intensities low |

- **Compared within a lamp only.** The Rydberg formula through the Balmer lines (air's index 1.000277) gives hydrogen's R
  within 2e-4 of 1.09678e7 m⁻¹.
- **Not found:** an open measurement of a hydrogen tube's or a mercury lamp's lines. Reader, Sansonetti and Bridges 1996
  (Appl. Opt. 35, 78) have mercury lamps' irradiances; it was not read.
- **Lost:** nine of mercury's weak lines (an eighth of its light before) and neon's under 1 % of its strongest.
- **Calibrated**: a lamp's light, all its lines together: hydrogen's 240 times the room's white at 560 nm times a
  nanometre, a pixel of path through its tube (as bright as a fresh drop's sodium flame, Stage 82); helium's 81,
  mercury's 102 and neon's 63, so each one's brightest linear sRGB channel is hydrogen's.
- **Neon is orange-red** (x 0.65, y 0.35), as a neon tube is; until Stage 520 its gathered intensities drew it pink.

## Solution kinetics (Stage 87)

Two reactions with the solution law (GAME_SPEC §7: a rate in molalities to their orders, Brønsted and Bjerrum's activity
factor; `docs/TDD_87_SOLUTION_KINETICS.md`; `docs/CURRICULUM.md`, step F's first part), their species, iodine and a
colour. Read 2026-11-27 and 2026-11-28. Gates: `measured: crystal violet fades at Begum et al.'s rate at 25 C...`,
`measured: iodide catalyses hydrogen peroxide's decomposition at Liebhafsky's rate...`, `measured: crystal violet's
absorption is the measured spectrum's shape...`, `measured: iodide's and hydrogen peroxide's rows are NBS's...`
(`native/tests/test_solution_kinetics.cpp`).

**Crystal violet fading**, CV⁺ + OH⁻ → CVOH (the carbinol, colourless):

| Quantity | Value | Source | Confidence |
|---|---|---|---|
| k₂ at 25 C | **0.234 /M/s** (7.4 mM NaOH, ionic strength about 0.007) | Begum, Mollah, Rahman and Susan 2011, J. Bangladesh Chem. Soc. 24(2), 173–184 (doi 10.3329/jbcs.v24i2.9706), p. 177: k′ against [OH⁻], 25.0 ± 0.1 C, read at 592 nm; open full text. They state it agrees with Duynstee and Grunwald 1959 and Ritchie et al. 1975 (not read) | medium |
| Orders | first in the dye, first in the hydroxide | Begum et al. 2011; Corsaro 1964 (J. Chem. Educ. 41, 48, not read; as Bae et al. 2022 tabulate it) | high |
| Its temperature | 0.034, 0.118, 0.721 /M/s at 7.5, 21, 45 C (0.01–0.05 M NaOH, 1.985e-5 M dye): Ea **60.3 kJ/mol**, fitted here | Thompson and Ting 2004, J. Chem. Educ. 81, 1341 (not read), as Bae et al. 2022 (R. Soc. Open Sci. 9, 220494, open) tabulate them in Table 1 | medium (secondary) |
| pK_R+ (CV⁺ + H₂O ⇌ CVOH + H⁺) | **9.39** | Ritchie 1986, Can. J. Chem. 64, 2239 (not read), as Horn's thesis (LMU Munich 2011, open; Horn and Mayr, Chem. Eur. J. 16, 7478) tabulates it in Table 2.1 | medium–high |

- **Calibrated in the model's activities**: k₀ (the rate constant with no salt effect) is 0.2816 /M/s at 25 C, so that
  at Begum's 7.4 mM hydroxide the model's rate over [CV⁺][OH⁻] is their 0.234. The model's ratios at 0.03 M hydroxide
  against Thompson and Ting's: 45 C over 7.5 C 21.0 (theirs 21.2), 21 C over 7.5 C 3.27 (3.47).
- **Disagreement**: near 25 C sources spread from 0.12 to 0.25 /M/s. Teaching labs at about 21 C cluster at 0.12–0.17
  (Corsaro 0.160, Kazmierczak and Vander Griend 2017 0.170, Thompson and Ting 0.118), careful ones at 25 C at 0.20–0.23
  (Ritchie's 0.201 and 0.205 seen only quoted). Part is temperature (8 % a kelvin at 60 kJ/mol), part the salt effect
  (most do not state their ionic strength); the model at Thompson and Ting's 21 C and 0.03 M gives 0.144 against their
  0.118 (+22 %). Turgeon and LaMer 1952 (JACS 74, 5988), the salt effect's measurement, and Ritchie et al. 1975 (JACS 97,
  1163) were not read (paywalled); Langvad, Hagdahl and Sillén 1950 (Acta Chem. Scand. 4, 300, open) did not load.
- **The carbinol's row** (design and measured): CV⁺'s own enthalpy, entropy and heat capacity nought (every reaction it
  is in is among its own forms, as Stage 81's EDTA); the carbinol's enthalpy and heat capacity its parts' (the fading's
  heat and its change of heat capacity nought: none read); its S°, 77.456 J/K mol, the one that gives pK_R+ 9.39 on the
  model's water (−285.83 kJ, 69.95) and hydrogen ion (0, 0): log K 4.615 for CV⁺ + OH⁻ at the model's pKw 14.005.
  Molar mass: C₂₅H₃₀N₃⁺ 372.53, the chloride 407.99 g/mol (PubChem CID 11057: 408.0).
- **Not modelled**: the dye's own slow hydration in neutral water (Ritchie 1975: 1.94e-5 /s at 25 C, as Horn 2011
  gives it; its equilibrium at pH 7 leaves nearly all of it violet).

**Its colour**: PhotochemCAD 2.1a's crystal violet in water (R.-C. A. Fuh 1995, Cary 3, 1.0 nm bandwidth, 0.25 nm
interval; OMLC's `omlc.org/spectra/PhotochemCAD/data/048-abs.txt`, fetched 2026-11-28), its shape: the file is scaled so
that 509.5 nm reads Zollinger's 112,000 (OMLC's glycerol file gives that value at 590.2 nm: likely a transposition),
which makes its maximum an
impossible 363,310 near 590.5 nm; here scaled by 0.258934 so that 592 nm reads **93,587 L/mol/cm**, Begum et al. 2011
(p. 175, in water). Its maximum 590–591 nm, its shoulder near 545 nm two thirds of it. Other values: 87,000 at 590 nm
(Adams and Rosenstein 1914, JACS 36, 1452: not read, as Wikipedia attributes it); Sigma-Aldrich's specification
81,600–100,000. Interpolated to whole nm; nought past 720 nm (added). The carbinol: colourless (no measured spectrum read;
the sources describe the violet fading to a colourless solution). Confidence medium (±10 % on the scale).

**Hydrogen peroxide's decomposition, catalysed by iodide**, 2 H₂O₂ → 2 H₂O + O₂(g):

| Quantity | Value | Source | Confidence |
|---|---|---|---|
| k₁ at 25 C | **1.15 × 10⁻² /M/s**, the rate of oxygen k₁ [H₂O₂][I⁻] (H₂O₂ + I⁻ → H₂O + IO⁻ the slow step; IO⁻ + H₂O₂ → I⁻ + H₂O + O₂ fast, 3.33e9) | Liebhafsky 1932 (JACS 54, 1792, not read) as Levanov, Isaikina, Bogdanov and Ignatieva's teaching manual (Moscow State University 2018, `chem.msu.ru/rus/teaching/levanov-etal-kinetics-h2o2-i.pdf`, open) tabulates it, Table 1 step 1 | medium (secondary) |
| Ea | **54 kJ/mol** | The same manual, Table 2 (Liebhafsky and Mohammad 1933, JACS 55, 3977, not read) | medium |
| A check at 20 C | 2k₁ = 0.0283 /h ÷ 0.5 mM = 1.57e-2 /M/s, k₁ **7.86e-3** | Wong and Zhang 2008, Marine Chem. 111, 22 (abstract read): k[I⁻] = 0.00012 S + 0.0283 /h at 0.5 mM iodide, 20 C, its fresh-water intercept; the model gives 7.93e-3 (+1 %) | medium |
| Its acid term | 0.175 /M²/s (I⁻ + H⁺ + H₂O₂): about 15 % of k₁ at pH 2, nothing at pH 7 | the manual's Table 1 | not modelled |
| Uncatalysed | under 1 % a year, stabilised and acidified (k < 3.2e-10 /s) | Evonik's page on its stability | the model: none without iodide |

- Copper and Koubek 1999 (Inorg. Chim. Acta 288, 229: 9.5e-3 at 23 C, 57 kJ/mol; the manual's Table 2) and Nyasulu and
  Barlag 2008 (Chem. Educator 13, 227: 0.01104) agree within their temperatures. The model's activity factor here is
  γ(I⁻) over the complex's (charge −1), near 1 in dilute solution: k₁ is taken as k₀.

**The species**:
- **I⁻(aq)**: NBS 1982 p. 2-52, ΔfH° −55.19 kJ, S° 111.3, Cp° −142.3 (on the model's footing, Cp − 216.35 z: 74.05).
  Volume: Krumgalz, Pogorelsky and Pitzer 1996 (J. Phys. Chem. Ref. Data 25, 663, open), Table 4, 36.202 cm³/mol
  (conventional; on the model's footing, V − 16.74 z: 52.942). Diffusion: 2.045e-9 m²/s (CRC Handbook, Vanýsek, *Ionic
  conductivity and diffusion at infinite dilution*: λ° 76.8). CODATA 1989 gives −56.78 and 106.45: NBS's are used, as for
  every ion here. **Iodine**: CIAAW's abridged 126.90.
- **KI**: a retired formula unit, its ions' sum (−307.57, 213.8: NBS's KI(ai), p. 2-333). Pitzer's parameters: Pitzer and
  Mayorga 1973 (LBL preprint of J. Phys. Chem. 77, 2300), Table I: KI 0.0746, 0.2517, −0.00414 (to 4.5 mol/kg); NaI
  0.1195, 0.3439, 0.0018 (to 3.5).
- **H₂O₂(aq)**: NBS 1982 p. 2-38 (the ao row), ΔfH° −191.17 kJ, S° 143.9; its decomposition −94.66 kJ a peroxide (the
  often quoted −98 is the liquid's). Its heat capacity and volume (design): the liquid's, Cp 89.1 (NBS) and about 23.6 cm³
  (34.01 g/mol over about 1.44 g/cm³). Diffusion: 1.43e-9 m²/s, van Stroe-Biezen, Everaerts, Janssen and Tacken 1993
  (Anal. Chim. Acta 273, 553), Table 2, in 0.1 M phosphate buffer at 25 C.

## Redox in solution (Stage 91)

Persulfate oxidising iodide by the solution law (the iodine clock's rate step), triiodide, iodine with thiosulfate and
permanganate with iron(II) as fast equilibria, their species and three colours (`docs/TDD_91_REDOX.md`;
`docs/CURRICULUM.md`, step F's second part). Read 2026-11-28. Gates (`native/tests/test_redox.cpp`): `measured: persulfate
oxidises iodide at Jette and King's rate...`, `measured: triiodide's balance is Palmer, Ramette and Mesmer's...`,
`measured: the new rows are NBS's...`, `measured: permanganate's absorption is McBeath, Wilkinson and Graham's...`.

**Persulfate oxidising iodide**, S₂O₈²⁻ + 2 I⁻ → 2 SO₄²⁻ + I₂:

| Quantity | Value | Source | Confidence |
|---|---|---|---|
| k at 25 C | **0.125 L/mol/min** (2.08e-3 /M/s) at 5 mM K₂S₂O₈ and 10 mM KI (ionic strength 0.025), extrapolated to the start | Jette and King 1929, JACS 51, 1034 (doi 10.1021/ja01379a008), p. 1042 and Table II (p. 1040); read in a scan of the primary | high |
| Orders | first in persulfate, first in iodide | the same | high |
| k at no salt | log k₀ −1.075 (units not printed in the quote; read as Jette and King's, L/mol/min: 1.40e-3 /M/s); the limiting law held to √I 0.16 | King and Jacobs 1931, JACS 53, 1704 (not read), as Burns's thesis (Oregon State 1966, pp. 8–9, open) quotes it | medium (secondary) |
| Ea | **51.39 kJ/mol** at ionic strength 0.215 (25–40 C), falling to 20.25 at 1.05 | Ahmed, Uddin and Jafri 1979, Pakistan J. Sci. Ind. Res. 22, 128, Table 3; read in the primary (a scan) | medium-low |
| Triiodide's own | k(I₃⁻) 0.0645 L/mol/min, about half iodide's | Jette and King 1929, pp. 1046–1047, eq. 14 | not modelled |

- **Calibrated in the model's own activities**: k₀ 1.09e-3 /M/s at 25 C (the prefactor 381614 times e^(−Ea/RT), Ea 48.785 kJ/mol: since Stage 341
  the activities change with temperature, and Ahmed, Uddin and Jafri's 51.39 is the model's apparent one at their 0.215,
  2.6 kJ of it the activities'; 1.09159e6 and 51.39 until then; 1.07086e6 until Stage 321's mixing terms, the
  iodide's E-θ with the persulfate), so
  that at Jette and King's solution the model's rate over [S₂O₈²⁻][I⁻] is their 2.08e-3. Its salt effect (two ions of
  like charge, z‡ −3) is Brønsted and Bjerrum's through Pitzer's model; King and Jacobs' zero-salt k is 28 % above the
  model's (24 % until Stage 321): part of the measured salt effect is persulfate's pairing with potassium (KS₂O₈⁻, K about 13 L/mol, Krishnam
  Raju et al., Indian J. Chem. 16A, 211: a snippet only), which the model leaves out.
- **Disagreement**: Ahmed et al.'s rates, fitted as first order in 0.2 M iodide, are some 25 times under Jette and King's
  read as second order: only their activation energy is used. Howells (J. Chem. Soc. 1939, 463; 1941, 641; 1946, 203;
  not read) measured the counter-ions' specific catalysis (K⁺ above Na⁺, as Burns quotes it): the model has none.
- **A check**: the model's clock at 20 mM persulfate, 50 mM iodide and 0.5 mM thiosulfate, 25 C: iodine at 65.35 s
  against t = [S₂O₃²⁻]₀ / (2k[S₂O₈²⁻][I⁻]), 64.67 s, the formula the Szeged practical handout states (its eq. 19). No
  measured clock with stated concentrations, temperature and ionic strength was found open.

**The fast equilibria** (no rate; each faster than a step):
- **I₂ + I⁻ ⇌ I₃⁻**: K = **698** at 25 C (molal), ΔH about −17 kJ; Palmer, Ramette and Mesmer 1984 (J. Solution Chem. 13,
  673, doi 10.1007/BF00650374), the abstract (OSTI 7032033); Bray and MacKay's 714, as Jette and King quote it. NBS's
  rows give 680 from their enthalpies and entropies, 697 from their Gibbs energies: I₃⁻'s S° calibrated from 239.3 to
  239.52 (within NBS's rounding) to give 698; ΔH −18.9 from NBS's rows.
- **I₂ + 2 S₂O₃²⁻ → 2 I⁻ + S₄O₆²⁻**: 7.8e9 /M/s for I₂ + S₂O₃²⁻ at 25 C (Scheper and Margerum, Purdue thesis AAI9301377,
  the abstract): a fast equilibrium. Its log K from NBS's rows 21.4 (their Gibbs energies 20.1; from the potentials
  0.621 and 0.080 V, 18.3): thiosulfate's row is NBS's least certain (its S° to a unit; its enthalpy and Gibbs energy 3.7
  kJ apart from its entropy). It runs to its end whichever is used.
- **MnO₄⁻ + 5 Fe²⁺ + 8 H⁺ → Mn²⁺ + 5 Fe³⁺ + 4 H₂O**: log K 62.8 from the rows, 62.46 from E° 1.51 and 0.771 V (Bard,
  Parsons and Jordan 1985, as LibreTexts' table gives them). No rate read; a titration's practice (Harvey, *Analytical
  Chemistry 2.1*, §9.4: the first excess drop stays purple) treats it as instant. Permanganate's slow decomposition and its
  reaction with Mn²⁺ (the end point fading) are not modelled.

**The species** (NBS 1982, read off the scan of J. Phys. Chem. Ref. Data 11, Suppl. 2, srd.nist.gov; OBIGT's CHNOSZ
`inorganic_aq.csv`, fetched 2026-11-28):

| Species | ΔfH° kJ | S° J/K | Cp, V (conventional) | Sources |
|---|---|---|---|---|
| I₂(aq) | 22.6 | 137.2 | design: the solid's Cp 54.438 (NBS p. 2-52), about 51.45 cm³ | NBS p. 2-52 |
| I₃⁻ | −51.5 | 239.3 → 239.52 | design: I⁻ + I₂ (OBIGT's row is a placeholder) | NBS p. 2-52 |
| S₂O₃²⁻ | −648.5 | 67. | −57.3 cal, 28.5 cm³ | NBS p. 2-57; OBIGT (Shock and Helgeson 1988) |
| S₄O₆²⁻ | −1224.2 | 257.3 | −26.4 cal, 56.5 cm³ (NBS's Cp −67.8 J beside it) | NBS p. 2-57; OBIGT (Shock et al. 1997) |
| S₂O₈²⁻ | −1344.7 | 244.3 | −25 cal, 79 cm³ | NBS p. 2-57; OBIGT (Shock and Helgeson 1988) |
| MnO₄⁻ | −541.4 | 191.2 | −1.8 cal, 42.0 cm³ (NBS's −82.0 J beside it) | NBS p. 2-191; OBIGT (Shock et al. 1997) |
| Mn²⁺ | −220.75 | −73.6 | −4.1 cal, −17.1 cm³ (NBS's +50 J beside it) | NBS p. 2-191; OBIGT (Shock et al. 1997) |

- On the model's footing, Cp − 216.35 z and V − 16.74 z (Stage 64's). OBIGT's heat capacities are used, not NBS's where
  it prints one, as for Stage 76's and 81's ions (NBS's Mn²⁺ +50 J and OBIGT's −17.2 disagree; the iron ions beside them
  are OBIGT's). OBIGT's are the revised HKF model's, partly correlations: confidence medium.
- **The salts** Na₂S₂O₃, K₂S₂O₈, KMnO₄, MnSO₄: retired formula units, their ions' sums; NBS's (ai) rows agree within 0.2
  kJ but Na₂S₂O₃'s (−1132.40, p. 2-307; its ions' sum −1128.74). **Manganese**: CIAAW's abridged 54.938.
- **Pitzer's parameters** (Pitzer and Mayorga 1973, the LBL-1434 preprint, Table VI, as (4/3)β⁰, (4/3)β¹ and
  (2^(5/2)/3)C^φ, converted): Na₂S₂O₃ 0.06615, 1.2758, 0.003739 (to 3.5 mol/kg); MnCl₂ 0.3272, 1.5503, −0.0205 (to 2.5). Not
  found open: KMnO₄, K₂S₂O₈, MnSO₄ (Pitzer and Mayorga 1974 not read): their ions meet by Debye and Hückel's part alone.
- **Diffusion** (the CRC Handbook, Vanýsek, *Ionic conductivity and diffusion at infinite dilution*): MnO₄⁻ 1.632e-9,
  Mn²⁺ 0.712e-9, S₂O₃²⁻ 1.132e-9, S₂O₈²⁻ 1.145e-9 m²/s. None read for I₂, I₃⁻ (estimated since Stage 563) and S₄O₆²⁻ (left at nought, as Stage 81's
  complexes).

**Their colours**:
- **Permanganate**: McBeath, Wilkinson and Graham 2020 (Chemosphere 251, 126626, doi 10.1016/j.chemosphere.2020.126626),
  the accepted manuscript (spiral.imperial.ac.uk): its figure of the direct method's spectra carries its data, nine
  standards from 0.63 to 63.3 µM KMnO₄ in pH 7.2 phosphate buffer, 1 cm quartz, a Shimadzu UV-4201PC, 450–600 nm at 0.5
  nm. Each half-nanometre's absorbance fitted against concentration (the slope ε, the intercept the cell's offset, about
  0.003), three about each whole nanometre averaged: **3269 at 525 nm** (the paper's calibration line: 3340), 3152 at 545,
  2462 at 507, 1794 at 565. Design: held at 450 nm's (339) below it; from 600 nm's (367) to nought at 640 nm. Often quoted
  values near 2,400 at 525 nm were not traced to a measurement. Mn²⁺'s faint pink (ε under 0.1) left out.
- **Triiodide and iodine**: Pursell and Pursell 2016 (J. Phys. Chem. A 120, 2144, doi 10.1021/acs.jpca.6b00982),
  Supporting Information Figure 1, read off its vector drawing (the lines' own coordinates, calibrated against the axis'
  ticks): I₃⁻ 20 µM nominal (20 µM I₂ in 20 mM KI), I₂ 800 µM (with 50 mM HIO₃), 1 cm, room temperature. Checks: I₃⁻
  5907 at 400 nm against Chia 1958's 5990 at no iodide (UCRL-8311, Table IV, 25 C), 2314 at 430 against Pai, Li and
  Stephens 2024's 2376 in 0.038 M iodide (ACS Omega, doi 10.1021/acsomega.4c09084, Table 4); I₂ 729 at 459 and 493 at 500
  against the SI's Table S1, 725 and 491, and Pai et al.'s 540 at 430 (Table 3). Design: I₃⁻ past 480 nm (the drawn line
  thinner there than its width) an exponential to the SI's 225 at 500 nm, nought past 650; I₂ past 650 nm falling as from
  600 to 650. Their temperature coefficients (Pai et al.: −0.19 % a kelvin for I₂, +0.3 to +0.6 % for I₃⁻) left out.
- **Starch with iodine**: not modelled. Its blue (about 615 nm for amylose, Pesek et al. 2022, Molecules 27, 8974) has no
  measured formation constant or absorptivity: "reliable extinction coefficients for the amylose-iodine-iodide complex are
  not known" (the same). The clock and the titration are read by triiodide's own colour.

## Metals and displacement (Stage 92)

The five metals as solids, hydrogen, displacement and metals in acid, copper's hydroxo complexes and the base route to
copper oxide, and the metals' colours (`docs/TDD_92_METALS.md`; `docs/CURRICULUM.md`, step F's third part). Read
2026-11-28. Gates (`native/tests/test_displacement.cpp`): `measured: the metals' and hydrogen's rows are NBS's...`,
`measured: each metal reflects its measured n + k by Fresnel...`, `measured: copper is put out on zinc and iron as fast
as transport brings it...`, `measured: magnesium dissolves in hydrochloric acid as fast as transport brings the
acid...`, `measured: iron and zinc dissolve in 1 M hydrochloric acid...`, `measured: magnesium's own hydrogen stirs its
acid as Roald measured...`, `measured: copper's hydroxo complexes are MINTEQ's...`.

**The metals and hydrogen** (NBS 1982, read off the scan; the formation of each element nought):

| Species | S° J/K | Cp° J/K | Density g/cm³ | Page |
|---|---|---|---|---|
| Cu(cr) | 33.150 | 24.435 | 8.960 | 2-154 |
| Zn(cr) | 41.63 | 25.40 | 7.133 | 2-138 |
| Mg(cr) | 32.68 | 24.89 | 1.740 | 2-260 |
| Fe(cr) | 27.28 | 25.10 | 7.874 | 2-177 |
| Ag(cr) | 42.55 | 25.351 | 10.50 | 2-160 |
| H₂(g) | 130.684 | 28.824 | — | 2-38 |

- JANAF (Chase 1998) agrees within 0.1 J/K. Densities: NIST's X-ray mass attenuation tables (Hubbell and Seltzer, Table
  1), which call some of theirs nominal: medium.
- A metal put out of its solution comes as grains of 20 µm (design: a displacement's spongy deposit; none measured).
- **Hydrogen in air**: 0.779 cm²/s at 298.15 K, as T^1.75: Marrero and Mason 1972 (J. Phys. Chem. Ref. Data 1, 3),
  Figure 39, pD = 3.64e-5 T^1.750 atm cm²/s, ±2 % (their Group II: by Blanc's law from H₂–N₂ and H₂–O₂, checked against
  Ivakin and Suetin's closed tube); its H₂–N₂ 0.776 beside it. The oft-quoted 0.756 is the same at 20 C; Incropera's 0.41
  (as Wikipedia's table gives it) matches nothing measured.
- **Copper nitrate**: a retired formula unit, its ions' sum.

**Displacement and magnesium in acid: transport-controlled** (the surface law, its surface far faster than transport,
1000 mol/m²/s per mol/kg with no activation: transport decides, Sano's Sherwood and the ion's diffusion):

| Quantity | Value | Source | Confidence |
|---|---|---|---|
| Cu²⁺ on iron | first order; k at the Levich rate within 10 % (300 to 750 rpm, 50 ppm, 25 C, Table 6); Ea 14.2 kJ/mol (3.4 kcal) | Sareyed-Dim 1971, Colorado School of Mines M.Sc. thesis T-1397 (open), read in the primary | high |
| Cementation in general | first order, with √ω, Ea 3 to 5 kcal/mol (12.6 to 21 kJ/mol): Cu on Zn and Fe, Ag on Cu and Zn | Strickland and Lawson 1970–73 (Proc. Aust. IMM), as Sareyed-Dim's Appendix III and Agrawal and Kapoor 1982 (J. S. Afr. IMM 82, 106, open) give them | medium-high |
| Mg in HCl | first order in HCl to about 0.1–0.5 N; k with rpm^0.71; Ea 4100 cal/mol (17.2 kJ/mol, Table VII, 25–45 C); k = 0.20 cm/min not rotated (Table V) | Roald 1950, Lehigh Ph.D. dissertation (open), read in the primary | high |

- The model's: Ea 17.2 kJ/mol for copper on zinc and iron (the ions' diffusion and water's viscosity), 14.2 for
  magnesium in acid (Roald's 17.2): each within the measured span.
- **Not modelled**: a copper deposit speeding cementation 4–7 times once it covers the metal (Strickland and Lawson); a
  ribbon's flat area (a piece is n equal spheres); natural convection at a grain (a still solution's transport is
  diffusion's, Sherwood 2: the experiments shake their tubes).

**The bubbles stir** (GAME_SPEC §7): the gas a cell's rated reactions make rises through its liquid, and its buoyancy's
power per kg of the liquid is g u (a bubble column's), u the gas's volume flux at the room's pressure over the vessel's
cross-section (its column's, else its liquid's volume to the 2/3); it adds to a stirrer's dissipation in Sano's
Sherwood the next step. Checked against Roald's unrotated bar (an 11 mm bar, 10–15 cm² exposed, 4 L of acid): the model
gives 0.264 cm/min at 0.1 mol/kg against his 0.20 (+32 %), still liquid alone 0.0076.

**Iron and zinc in acid** (the user chose rates calibrated to class observation; measured corrosion rates were found):

| Metal | Rate in 1 M HCl | Ea | Source |
|---|---|---|---|
| Iron (mild steel) | 451.06 µA/cm² at 298 K (Tafel, Table 4): 2.337e-5 mol/m²/s | 92.23 kJ/mol (weight loss 298–318 K, Table 3) | Diki, Coulibaly, Kassi and Trokourey 2021, J. Electrochem. Sci. Eng. 11, 97 (doi 10.5599/jese.952, open), aerated and unstirred |
| Zinc (99.99 %) | 12.72 mm/year at 294 K (weight loss, Table 3): 4.40e-5 mol/m²/s | 16.484 kJ/mol (294–314 K, Table 4) | Abdallah, Al-Gorair et al. 2026, BMC Chemistry (doi 10.1186/s13065-026-01948-1, PMC13786569, open) |

- First order in H⁺ (design: none measured). Each the blank of a corrosion-inhibitor study, one study each: medium-low.
  Hauser 1984 (LBL-17461, a zinc disc at 1600 rpm, de-aerated) found 12 mA/cm², 15–20 times more: flow and impurity.
  Kamel et al. 2025 (RSC Adv. 15, 8506; 99.2 % zinc) found 1.53 mg/cm²/h, near Abdallah's.
- Bottle zinc (searched 2026-12-23, for a hydrogen generator; no rate of granules in 1 to 5 M acid was found, and none is taken): Ali et al. 2014
  (J. Mater. Environ. Sci. 5, 923, Table 1; 99.3 % sheet, 0.5 M HCl, 30 °C, 24 h) 6.99 mg/cm²/h, 3.0e-4 mol/m²/s, 11 times the row's; Stanojević et al.
  2005 (J. Min. Metall. 41B, 47; 99.995 %, 20 % H₂SO₄) 0.22 g/h alone, 1.34 g/h wired to copper. Simplification `zinc_in_acid_purity`.
- So in 1 M HCl magnesium (transport-limited) is far the fastest, zinc about twice iron, copper none: the series.

**Copper's hydroxo complexes and the base route to copper oxide**:
- Cu(OH)₃⁻ and Cu(OH)₄²⁻: MINTEQ v4 (minteq.v4.dat, PHREEQC's distribution, lines 854 and 862): log K −26.879 and
  −39.98 from Cu²⁺ and water. MINTEQ gives no heat (its delta_h 0): the hydroxide's dissolving in base taken as nought
  (design), so the complexes' solubility hardly moves with temperature (nought for the complex from the free ion would
  carry water's ionisation heat and leave a thousand times less of it at 90 C than at 20 C; Stage 81's zinc hydroxo
  complexes are written that way: Open). Cu(OH)₂ (s) 8.674 and tenorite (CuO) 7.644 beside them (lines 10959, 10963).
- **The base route** (Cudennec and Lecerf 2003, Solid State Sci. 5, 1471, the abstract: the hydroxide dissolves as
  Cu(OH)₄²⁻ and the oxide precipitates from it, "very fast" in base; no rate found): black copper oxide grows from
  Cu(OH)₄²⁻ by the surface law, nucleating at 1e12 /kg/s per (S − 1), 9.45e8 mol/m²/s per mol/kg (Stage 509, its grains' sizes kept apart: the copper cycle and the precipitate experiment blacken when they did; half black at 77 s in 0.1 M base held at 90 C, 73 before; 9e8 in Stage 341, with the activities' temperature terms: the hot base holds more of the complex; 1.2e9 in Stage 321, with the mixing terms; 1.35e9 until then) (Stage 125: a nucleus
  a count, calibrated again where the blackening has converged, at 1/240 s: 0.73 black at two minutes; it was 3e9,
  calibrated at 1/60 s, each nucleus a quantum), Ea 60 kJ/mol, all
  **calibrated** to a class's copper cycle (the user's choice): half black within two minutes at 90 C in 0.1 M excess
  base, all of it in five; in water at 90 C (Fukuda's dry route alone, Stage 44) 4 % in five minutes; in base at 20 C
  none.

**Their colours** (the user's choice: diffuse, no gloss):
- Each metal's reflectance at normal incidence by Fresnel, R = ((n − 1)² + k²)/((n + 1)² + k²), from its measured n + k
  (refractiveindex.info, CC0, fetched 2026-11-28): copper and silver McPeak et al. 2015 (ACS Photonics 2, 326: template-
  stripped films, 41 points in the visible), iron Johnson and Christy 1974 (Phys. Rev. B 9, 5056), magnesium Palm et al.
  2018 (ACS Photonics 5, 4677: a 25 nm film), zinc Werner et al. 2009 (J. Phys. Chem. Ref. Data 38, 1013: from electron
  energy-loss spectra; Querry 1987's visible values, n far above k, rejected). R: copper 0.51 at 400 nm to 0.98 at 780
  (its red edge near 580), silver 0.97–0.99, iron 0.48–0.56, magnesium about 0.89, zinc about 0.86.
- **A deposit darker** (design): grains under 100 µm reflect its Fresnel colour times copper 0.35, silver 0.2, zinc 0.3,
  iron and magnesium 0.4, calibrated to how cemented copper and displaced silver look; no powder's reflectance measured
  but iron powder's (USGS splib07, about 0.11 flat).
- **Long wave**: emissivity 1 − R at 10 µm from each metal's long-wave n + k: copper 0.0082 (Ordal et al. 1985), silver
  0.0082 (Yang et al. 2015), iron 0.0335 (Ordal et al. 1988), magnesium 0.0376 (Hagemann et al. 1975), zinc 0.0242
  (Motulevich and Shubin 1969): polished metal.

## Side by side (Stage 112)

A vessel's liquid as a left and a right column, and what crosses between them (`docs/TDD_112_SIDES.md`; GAME_SPEC §6,
Side by side). Read 2026-11-28. Gates (`native/tests/test_sides.cpp`): `measured: copper sulfate beside water runs under
it as a lock exchange's current...`, `measured: a porous divider holds two solutions side by side...`.

| Quantity | Value | Source | Use | Confidence |
|---|---|---|---|---|
| A Boussinesq lock exchange's flow at the lock | each layer half the depth, the lower at u_c ≈ 0.4746 √(g′H) (velocities scaled by √(g′H), §2: "h = h̃/H and u = ũ/√g′H"); §3: "There is a unique crossing point at h_c = 0.5, where u+(h_c) = u−(h_c) = u_c ≈ 0.4746. These are values for a 'zone of constant state'" | Rotunno, Klemp, Bryan and Muraki 2011, *J. Fluid Mech.* 675, 1–26 (doi 10.1017/jfm.2010.648), read from the authors' PDF | the exchange by height's coefficient c = 0.4746 · 3 / √2 (`LOCK_FRONT`, `src/strata.cpp`): two even halves carry 0.4746 √(g′H) · H/2 a metre of the partition, as at the source's lock | high for the theory (the two-layer shallow-water solution with Benjamin's dissipative front conditions, KRS's numerical solution in the Boussinesq limit); their Navier–Stokes runs at r = 1, Re = 10⁴ bear out the dissipative solution (the left front's middle density contour near the predicted h_L = 0.6527) rather than the dissipation-free front Shin, Dalziel and Linden 2004 argue for (front at half the depth, 0.5 √(g′H)): the two differ by 5 % |

| A porous divider's formation factor (a solution's conductivity over its own saturated with it; D_eff = D / F by Nernst and Einstein for ions in a matrix that does not conduct) | F = 3.4 ± 0.2 at porosity 0.40 (§4.4: "the value measured by [Bolève et al. 2007] (3.4±0.2) for glass beads"; §4.2: "The measured porosity of the packs was reported to be ϕ = 0.40 irrespective of the size of the glass beads", beads of 56 to 3000 µm) | Bolève, Crespy, Revil, Janod and Mattiuzzo 2007, *J. Geophys. Res.* 112, B08204, as Thanh, Jougnot, Do and Nghia 2019, *Geophys. J. Int.* 219, 866–876 (arXiv 1908.10601) give it | `data/walls.json`'s `divider`: what is dissolved crosses the slab at D / F, in series with the liquid on either side; its conductivity Zehner and Schlünder's bed (Stage 53) of glass spheres (C = 1.25) at that porosity in water | medium: a secondary source's reading of the measurement, and a bead pack's (loose, F independent of bead size) taken for a sintered frit's (sintering narrows the necks: a frit's F would be higher) |

Not measured, the model's (design): a divider's slab is 3 mm thick (a sintered glass disc's). A split at a share of a round cross-section is a chord whose offset is the disc
segment's (closed form, `split_offset`, gated against acos(−u) + u √(1 − u²) = π share); the distance between the two
sides' middles is half the cross-section over the partition's length (a half-disc's centroids are 8r/3π = 0.85 r
apart, this 0.79 r); the surfaces stand at one level within 1 µm (`LEVEL_WITHIN`); the top's surface film is at most
2.5e-4 m thick and a tenth of the liquid (`FILM`, `FILM_SHARE`: the column's thinnest layer, Stage 47); no move across
takes more than half a layer (`ACROSS_AT_MOST`); a stirred vessel's turbulence crosses at u = (ε w)^⅓ (Kolmogorov's
scaling, its coefficient taken as 1).

## Membranes (Stage 785)

`data/walls.json` (`membranes`); GAME_SPEC §6 "A membrane". A membrane between a split vessel's sides passes water by its
chemical potential at its permeability L_p (Kedem and Katchalsky 1961's J_v = L_p (ΔP − σΔΠ), written as an affinity) and
what is dissolved through its slab (thickness times formation factor) at each solute's own D, the slab so setting the
solution-diffusion model's salt permeability B = D / slab.

**BW30.** DuPont FilmTec BW30-400, Product Data Sheet Form No. 45-D01505-en Rev. 4 (October 2020), read 2026-12-22 from
https://cdn.shopify.com/s/files/1/0529/9529/3345/files/RO-FilmTec-BW30-400-PDS-45-D01505-en.pdf: a spiral-wound polyamide
thin-film composite element, 400 ft² (37 m²) of active area, 10,500 gpd (40 m³/d) of permeate, salt rejection 99.5 %
stabilised (99.0 % least), at 2,000 ppm NaCl, 225 psi (15.5 bar), 77 °F (25 °C), pH 8 and 15 % recovery.

| Number | Value | How |
|---|---|---|
| water_permeability_lmh_bar | 3.34 L m⁻² h⁻¹ bar⁻¹ (9.28e-12 m s⁻¹ Pa⁻¹) | calibrated: 45.05 L m⁻² h⁻¹ over 15.5 bar less 1.25 × the feed's osmotic pressure (the table's own, 1.58 bar) |
| formation_factor | 128,000 | calibrated: B = J (1 − R)/R = 6.29e-8 m/s; the slab D/B at the table's NaCl D (1.608e-9 m²/s) = 0.0256 m, over 0.2 µm |
| thickness_um | 0.2 | estimated: a polyamide active layer's 0.1–0.2 µm (Okamoto and Lienhard 2019) |
| holds_above_g, reflection | 0, 1 | design: solution-diffusion, every solute through the slab, its whole ΔΠ driving water |

The factor 1.25 is the element's mean osmotic pressure over its feed's: its brine is concentrated by its 15 % recovery
(2,353 ppm at its end) and polarised at the membrane's surface; Okamoto and Lienhard 2019 (J. Membr. Sci., "How RO membrane
permeability and other performance factors affect process cost and energy use: a review") put the mean near 2 bar for
this sheet's conditions. The gate (`test_membrane_lab.cpp`) holds the table's own osmotic pressure of the feed to 1.58 bar
within 2 %, the flux to 45.05 L m⁻² h⁻¹ within 2 % and the rejection to 99.5 % within 0.05 %.

**Not read.** Ginzburg and Katchalsky 1963 (J. Gen. Physiol. 47, 403: Visking and wet gel cellophane's L_p, σ and ω for
urea, glucose and sucrose) is behind its publisher's paywall and PMC's browser check; Visking tubing waits for it.

## Membranes (Stage 882)

GAME_SPEC §6 "A membrane", its own solutes. `data/walls.json` `membranes.visking`, regenerated cellulose dialysis tubing.

- **Ginzburg and Katchalsky** (measured): Ginzburg and Katchalsky 1963 (J. Gen. Physiol. 47, 403), as Katchalsky's review
  "Thermodynamic treatment of membrane transport" gives them (Table 1, "Properties of membranes", p. 237, its footnote d;
  read 2026-12-23 at https://d-nb.info/1377291448/34; the paper itself is behind PMC's browser check and its publisher's
  subscription from here). Visking dialysis tubing: L_p 3.2 × 10⁻¹¹ cm³ dyne⁻¹ s⁻¹ (3.2 × 10⁻¹² m s⁻¹ Pa⁻¹, 1.15 L m⁻² h⁻¹
  bar⁻¹); sucrose's ω 3.9 × 10⁻¹⁵ mol dyne⁻¹ s⁻¹ (3.9 × 10⁻¹⁰ mol m⁻² s⁻¹ Pa⁻¹, P_s = ωRT 9.67 × 10⁻⁷ m/s at 25 °C)
  and σ 0.163. The same table's urea (20.8, 0.013) and glucose (7.2, 0.123) are not in the table's species. Its
  temperature is not in the review's table: P_s is held at 25 °C's (§20). Held by the test "measured: Visking: its
  water's flow and sucrose's are Ginzburg and Katchalsky's terms".
- **Its slab** (calibrated): sucrose's D in the table (5.2 × 10⁻¹⁰ m²/s, Stage 558) over its P_s, 5.38 × 10⁻⁴ m, a
  50 µm wall (estimated: a dialysis tubing's wet wall 20 to 50 µm, Cuprophan's 20.7 µm in Sakai et al. 1987, J. Chem.
  Eng. Japan 20, 351; Visking's own not read) at a formation factor of 10.8. A solute it does not list (a salt) crosses
  at its D over it, and drives the water at urea's σ, 0.013 (estimated: the smallest measured; a salt's own on cellulose
  not read).
- **What it holds** (design): a cut-off of 12,000 g/mol, the order dialysis tubing's makers state (not read); starch's
  chains held whole (σ 1), the table's starch a segment of one.

## The thistle funnel (Stage 900)

GAME_SPEC §6 "A membrane between two vessels". `data/glassware.json` `thistle_funnel`: a bell 40 mm across and 35 mm
tall, open at its foot, under a stem 6 mm across, 300 mm long in all (25 mL). **Design**: a school osmometer's typical
sizes, not read from a maker's catalogue (`data/sources.json` says so); nothing measured is gated on them. The bench
`data/benches/osmosis.json` (design): about 20 mL of about 1 mol/kg sucrose behind Visking (Stage 882's terms), stood
10 mm over a 250 mL beaker's floor in 200 g of water.

## A long bubble's rise in a tube (Stage 98)

How fast the lighter passes the heavier within a bore (GAME_SPEC §6, Tubes): `data/flow.json`, `viana`,
`bretherton`, `marcotte`, `bubble_fade`, `zukoski` and `tension`, read 2026-11-30. `Fr = U / sqrt(g D)`,
`Eo = g ρ D² / σ` (the diameter's; Bretherton's `ρ g r² / σ` is a quarter of it), `R = sqrt(D³ g (ρ − ρ_gas) ρ) / μ`.
What was read, in full, is in `docs/TDD_98_PATHS.md`.

**Viana et al. 2003, the rise speed upright**: F. Viana, R. Pardo, R. Yánez, J. L. Trallero and D. D. Joseph,
"Universal correlation for the rise velocity of long gas bubbles in round pipes", *J. Fluid Mech.* **494** (2003)
379–398, doi:10.1017/S0022112003006165; the paper and its data appendix read in full (the explicit form checked
against Funada et al. 2005's eq. 1.3). `Fr = L[R; A, B, C, G]`, `L[x; A, B, C, G] = A / (1 + (x/B)^C)^G`,
`A = L[Eo; 0.34, 14.793, −3.06, 0.58]`, `B = L[Eo; 31.08, 29.868, −1.96, −0.49]`,
`C = L[Eo; −1.45, 24.867, −9.93, −0.094]`, `G = −1.0295 / C`. Fitted to 262 experiments (R from 0.014 to 36 500,
Eo to 2107): "almost all" within 20 %, most within 10 %; stated for Eo over 6. Gate: `measured: a long bubble's rise up a tube is Viana's correlation, White and Beardmore's and Zukoski's measured speeds within their scatter, and none under Bretherton's bore`:
eleven values of the equation to 2e-4; White and Beardmore 1962's water (their figure 1, through Viana's table A2:
ten tubes from 6.1 to 42 mm) within 10 %; Zukoski's table 1 (water and ethanol in 6.95 and 10.55 mm); Dumitrescu's
and Davies and Taylor's water through Viana's table A1. Confidence: high over Eo 9; between 5 and 8 mm of water
the sets differ by up to half again at one bore.

**Bretherton 1961 and Marcotte et al. 2024, where a bubble does not rise**: F. P. Bretherton, "The motion of long
bubbles in tubes", *J. Fluid Mech.* **10** (1961) 166–188, doi:10.1017/S0022112061000160 (its abstract): a bubble
in a vertical tube sealed at one end "will not rise at all if ρ g r² / σ < 0.842" (Eo 3.37: air in water at 20 °C,
a bore of 5.00 mm; Hattori's 3.36 and White and Beardmore's "under 4" beside it). A. Marcotte, P. G. Ledda,
V. Buriasco, P. Dené, F. Gallaire and L. Keiser (2024), arXiv:2404.17934, eq. 3.11 (read): aslant, the least is
`0.54 [1 + 0.5 (π/180)² (α − 48)² + (π/180)⁴ (α − 48)⁴]`, `α` degrees from level. Seen in Zukoski's 5.08 mm tube
of water (it stood upright and level, and moved between about 20° and 80°). Confidence: high upright; aslant, one
group's experiments in silicone oil and its fit.

**Between the least bore and Viana's range**: calibrated. Viana's equation does not come to nought at the least
bore (0.050 at Eo 5.09 where White and Beardmore measured 0.0157); it is multiplied by
`1 − exp(−((Eo − Eo_least) / 2.7)²)`, the 2.7 fitted to their four water points under Eo 8 (within 7 % of each).
Zukoski's 6.95 mm tube of water rose half again as fast as theirs at that bore: within 40 % of it.

**Zukoski 1966, a tube aslant**: E. E. Zukoski, "Influence of viscosity, surface tension, and inclination angle on
motion of long bubbles in closed tubes", *J. Fluid Mech.* **25** (1966) 821–837 (read in full). His eq. 6: the
speed at an angle is the upright one and a part by the angle alone, stated for `σ / (ρ g a²)` from 0.1 to 0.8
and over 15° from level; the part is his figure 9's curve, read by eye to 0.01 in `w = U / sqrt(g a)`: 7° −0.02,
12° 0.02, 20° 0.053, 30° 0.094, 45° 0.107, 60° 0.087, 70° 0.048, 75° 0.026, 80° 0.007, 90° 0. Under 15° the game
brings the whole to nought at level in proportion (a closed tube: nothing drives it; his level speeds are of a
tube draining at an open end). Gate: his figure 5's 10.6 and 13.6 mm tubes of water at 45° within 12 %.
Confidence: medium (a curve read by eye; beyond his range, a 21.6 mm tube at 45° is 11 % faster than this gives,
a 54.9 mm one 27 %).

**Water's surface tension**: IAPWS, *Revised Release on Surface Tension of Ordinary Water Substance* (Moscow, June
2014; the 1994 formulation), https://iapws.org/relguide/Surf-H2O-2014.pdf, read: `σ = B τ^μ (1 + b τ)`,
`τ = 1 − T/Tc`, `B = 235.8 mN/m`, `b = −0.625`, `μ = 1.256`, `Tc = 647.096 K`, from the triple point to the
critical point. Gate: `measured: water's surface tension is the IAPWS release's, within 0.01 mN/m of its table` (its table 1 at ten temperatures).
It is every liquid's until each has its own (Stage 99). Confidence: high.

## Other liquids (Stage 108)

Ethanol, acetone and cyclohexane, each a liquid and its vapour (GAME_SPEC §8, §10). Read 2026-11-28; the measured
tables and every derivation are in `tools/liquids_data.py` (the liquids' rows) and `tools/nrtl_fit.py` (the vapours'
calibration and the pairs).

**The liquids' thermochemistry (measured).** NIST WebBook's condensed-phase rows at 298.15 K and the TRC compilations
behind them: ethanol ΔfH° −277.0 ± 0.3 kJ/mol (Chao and Rossini 1965, J. Chem. Eng. Data 10, 374), S° 160.1 and Cp
112.25 J/mol K (Wilhoit, Chao and Hall 1985, J. Phys. Chem. Ref. Data 14, 1, Table 16); acetone −249.4 ± 0.63 (Wiberg,
Crocker and Morgan 1991, J. Am. Chem. Soc. 113, 3447), S° 199.8 and Cp 126.6 (Wilhoit et al. 1985, Table 82);
cyclohexane −156.2 ± 0.79 (Prosen, Johnson and Rossini 1946, J. Res. NBS 37, 51), S° 204.35 (Ruehrwein and Huffman
1943) and Cp 156.2 (NIST's 35 values, 155.9 to 156.4). Densities at 25 C from each one's reference equation of state
(below): 0.78513, 0.78470 and 0.77397 g/cm3.

**The vapours (calibrated to measured vapour pressures).** The game holds each heat capacity constant (GAME_SPEC §4.1),
so a vapour pressure derived from the measured gas rows (NIST, Chao et al. 1986 J. Phys. Chem. Ref. Data 15, 1369,
Dorofeeva et al. 1986) misses the measured one: ethanol boils 1.7 K high, acetone 3.7 K low (+18 % at 25 C with the
calorimetric gas entropy, +45 % with the statistical 297.62, which Chao et al.'s own third-law value 294.96 contradicts),
cyclohexane +4.5 % at 25 C. Each vapour's hf, s0 and cp are fitted by least squares in ln p, the liquid's held, to NIST
WebBook's Antoine rows over their own ranges to the boiling point: ethanol Kretschmer and Wiebe 1949 (J. Am. Chem. Soc.
71, 1793; A 5.37229, B 1670.409, C −40.191, 273 to 351.7 K), acetone Ambrose, Sprake and Townsend 1974 (J. Chem.
Thermodyn. 6, 693; 4.42448, 1312.253, −32.445, 259.16 to 330 K), cyclohexane Willingham, Taylor, Pignocco and Rossini 1945
(J. Res. NBS 35, 219; 3.96988, 1203.526, −50.287, 293.06 to 354.73 K). Fitted: ethanol vapour −234.249 kJ/mol, 282.36,
71.46 J/mol K (measured −234.7, 280.64, 65.20); acetone −217.743, 296.13, 99.37 (−218.5, 294.96, 75.02); cyclohexane
−122.925, 299.00, 119.01 (−123.1, 298.78, 105.34). Each pressure within 0.17 % of its row, each boiling point within
0.04 K (351.49, 329.44, 353.91 K against 351.45, 329.42, 353.89). The heat of vaporisation they imply at the boiling
point is 4 to 6 % above the calorimetric one (ethanol 40.6 against 38.7 kJ/mol, Counsell, Fenwick and Lees 1970): the
game's vapour is an ideal gas, and a real one near its boiling point is a few per cent from it (its Clapeyron slope);
the pressures, what boiling, a mixture's vapour and Dumas's method read, are the ones held. The liquid's heat of
combustion (the spirit burner's) is the liquid's own and does not depend on the vapour's rows.

**Densities (calibrated to measured equations of state).** A cubic in t fitted by least squares to each reference
equation of state's density at 1 atm, its range the table's: ethanol Schroeder, Penoncello and Schroeder 2014 (J. Phys.
Chem. Ref. Data 43, 043102; its densities by CoolProp 8.1.0, which reproduces those Sotiriadou et al. 2023 print from
REFPROP, 800.61, 783.54, 766.01 and 747.63 kg/m3 at 280 to 340 K), 0 to 78 C, within 0.0014 %; acetone Lemmon and Span
2006 (J. Chem. Eng. Data 51, 785), 0 to 56 C, within 0.0004 %; cyclohexane Zhou, Liu, Penoncello and Lemmon 2014 (J.
Phys. Chem. Ref. Data 43, 043105; NIST WebBook's isobar), 6.71 to 80.71 C, within 0.0008 %. Every liquid of its own
grows by its own density from 25 C (GAME_SPEC §10, Each liquid's own); its compressibility is water's until Stage 99.

**Viscosities (measured).** Ethanol: Sotiriadou, Ntonti, Velliadou, Antoniadis, Assael and Huber 2023 (Int. J.
Thermophys. 44, 31; its erratum 44, 46), the 0.1 MPa correlation, Eq. 13, valid 159 to 351.57 K within 2.3 %; acetone:
Sotiriadou et al. 2025's reference correlation at Lemmon and Span's densities; cyclohexane: Tariq, Jusoh, Riesco and
Vesovic 2014 (J. Phys. Chem. Ref. Data 43, 033101) by NIST WebBook's isobar. A mixture's: Grunberg and Nissan's ideal
mean, ln mu = sum x_i ln mu_i (no interaction term: Open).

**Thermal conductivities (measured).** Ethanol: Assael, Sykioti, Huber and Perkins 2013 (J. Phys. Chem. Ref. Data 42,
023102), the 0.101 MPa line, Eq. 13, 242.73 − 0.2545 T mW/m K, 275 to 340 K within 2.5 %; acetone: Sotiriadou et al.
2025's correlation (lambda0 + delta at Lemmon and Span's densities); cyclohexane: Koutian, Assael, Huber and Perkins
2017 (J. Phys. Chem. Ref. Data 46, 013102) by NIST WebBook's isobar. Each liquid's rows for convection and conduction
(water's columns): rho the fit, cp each one's measured Cp(l) table (Wilhoit et al. 1985; Zhou et al.'s EOS for
cyclohexane) over its molar mass, nu = mu / rho, alpha = k / (rho cp), Pr = nu / alpha, beta from the fit's slope.

**The vapours in air (measured).** Tang, Shiraiwa, Pöschl, Cox and Kalberer 2015 (Atmos. Chem. Phys. 15, 5585), their
evaluated means at 298 K and 1 atm: ethanol 0.129 ± 0.009 cm2/s (Lugg 1968's 0.118 among them), acetone 0.107 ± 0.007,
cyclohexane 0.083 ± 0.005 (in N2 or O2: no measurement in air read). The exponent 1.75: Nagata and Hasegawa 1970 (J.
Chem. Eng. Japan 3, 143), acetone's and cyclohexane's in N2 at 343 to 403 K (0.140 cm2/s at 343.1 K and 0.124 at 363.2
K); ethanol's taken the same.

### Liquids that mix (Stage 108)

NRTL (Renon and Prausnitz 1968): ln gamma of each liquid among the cell's liquids from each pair's tau_ab, tau_ba and
alpha, held at every temperature (G^E / RT a function of composition alone: the excess entropic, so the energy is the
species table's and the entropy −R sum n ln(x gamma); a heat of mixing is Open, as Pitzer's heat of dilution). Each pair
fitted by `tools/nrtl_fit.py` to measured isobaric T-x-y with the game's own vapour pressures (its bubble temperature
and vapour at each measured x, least squares in T / 1 K and y / 0.01), the measured points read from NIST/TRC's ThermoML
Archive (data.nist.gov, doi 10.18434/mds2-2422), the papers' own numbers, or the Dortmund Data Bank's free pages:

- ethanol + water: Kamihama, Matsuda, Kurihara, Tochigi and Oba 2012 (J. Chem. Eng. Data 57, 339), 21 points at
  101.3 kPa: tau_ab 0.1133, tau_ba 1.6817, alpha 0.4027; T rms 0.09 K, y rms 0.0015; the azeotrope at x 0.887 and
  351.30 K, where Lai, Lin and Tu 2014 (J. Chem. Thermodyn. 68, 13) measured 351.32 K and x 0.891.
- acetone + water: Reinders and de Minjer 1947 (Recl. Trav. Chim. Pays-Bas 66, 573), 13 points at 101.33 kPa (to x
  0.736: the weakest set): 0.5392, 1.5128, 0.2302; T rms 1.0 K, y rms 0.020.
- acetone + ethanol: Ku and Tu 2005 (Fluid Phase Equilib. 231, 99), 19 points at 101.32 kPa: 0.0738, 0.5250, 0.3 (the
  free fit's alpha, 0.05, no better); T rms 0.42 K, y rms 0.007.
- ethanol + cyclohexane: Li et al. 2018 (Fluid Phase Equilib. 476, 103) from x 0.03 and Zhao et al. 2006 (J. Chem.
  Eng. Data 51, 1755) at 101.3 kPa, held stable (one liquid at every share: the free fit split by 2e-5 near x 0.25):
  1.4040, 2.3067, 0.4583; Zhao's T rms 0.81 K; the azeotrope at x 0.445 and 337.64 K (Li's minimum 337.65 K at x
  0.4345). The two sets differ by 2.7 K at x 0.02; an alcohol in an alkane, its gamma held at every temperature, is
  NRTL's hardest case (Open).
- acetone + cyclohexane: Mejia, Segura, Cartes and Calvo 2008 (Fluid Phase Equilib. 270, 75), 20 points at 94 kPa:
  0.9632, 1.0293, 0.4125; T rms 0.16 K, y rms 0.0024; the azeotrope at x 0.757 and 324.47 K (theirs near 0.74, 324.28 K).
- water + cyclohexane, which do not mix: the mutual solubilities at 298 K, IUPAC Solubility Data Series vol. 37
  (Hefter, the critical evaluation: x 1.2e-5 of cyclohexane in water, 3.7e-4 of water in cyclohexane, "very
  tentative"), at alpha 0.2: 9.5609, 6.5071. Their heteroazeotrope at 101.3 kPa, 342.55 K and y 0.701 (Verhoeye 1968, J.
  Chem. Eng. Data 13, 462; Li 2017), is the vapour pressures' own: 342.55 K and 0.702. One liquid holding both would
  stand at activities to 254, so until layers of liquids (Stage 99) a cell holding both mixes them ideally.

### Burning (Stage 108)

**Ethanol's combustion, one step (measured, read second-hand).** Westbrook and Dryer 1981, "Simplified reaction
mechanisms for the oxidation of hydrocarbon fuels in flames" (Combust. Sci. Technol. 27, 31; doi
10.1080/00102208108946970), their global rate for ethanol: A 1.5e12, Ea 30.0 kcal/mol (125.52 kJ/mol), orders 0.15 in
the fuel and 1.6 in O2, in cm, mol and s (A in (mol/cm3)^-0.75 /s), fitted to laminar flame speeds and the rich and
lean flammability limits. The paper itself was not read: the row is as a later paper prints it, citing them
(arXiv:2307.16145, Table 1). Held by the law written out by hand at 1800 K; at 293 K it gives some 6e-16 mol/s in a
mixture of a few mmol of vapour in half a mole of air, a quantum or two an hour.

**Refractive indices (measured).** Each liquid's visible dispersion, a liquid's index the volume mean of its liquids'
(Stage 78): ethanol Kedenburg, Vieweg, Gissibl and Giessen 2012 (Opt. Mater. Express 2, 1588; Abbe refractometer, 20 C,
0.50 to 1.60 µm; their Sellmeier A1 0.83189, B1 0.00930 µm², A2 −0.15582, B2 −49.452 µm², below 500 nm extrapolated);
acetone Chang et al. 2024 (UCF CREOL; 21.6 C, 543 to 1970 nm; n² − 1 = 0.8144 λ² / (λ² − 108²), λ in nm; nothing below
543 nm verified); cyclohexane Kozma, Krok and Riedle 2005 (J. Opt. Soc. Am. B 22, 1479; 22 C, 230 to 641 nm, as
refractiveindex.info transcribes it, checked against the values Chang et al. quote). Held at 589 nm to the CRC
Handbook's n_D at 20 C, 1.3611, 1.3588 and 1.42662, within 0.0015. In the long-wave each is water's (Open).

## Mercury, a liquid of its own (Stage 99)

Mercury as a liquid with its own properties and a vapour (GAME_SPEC §10, Each liquid's own, the rest). Read 2026-11-30;
the tables and every derivation are in `tools/liquids_data.py` (the liquid's rows) and `tools/nrtl_fit.py` (the vapour).

**Density (measured).** Holman and ten Seldam 1994 (J. Phys. Chem. Ref. Data 23, 807: "A Critical Evaluation of the
Thermophysical Properties of Mercury"). Their Eq. 6, ρ = ρ(273.15 K) / (1 + ᾱ (T − 273.15)); Eq. 8, Beattie and others'
secant expansion as Ambrose (1990) refitted it, on ITS-90, 253 to 573 K: ᾱ = 182.3887·10⁻⁶ − 1.01689·10⁻⁸ T + 2.2231·10⁻¹¹
T² + 1.5558·10⁻¹⁴ T³ per kelvin, T in K; Eq. 7, Cook's (1961) 13545.854 kg/m³ at 293.150 K (standard deviation 0.003); so
their Eq. 9, 13595.08 kg/m³ at 0 C. Their own Table 7: 13533.59 at 25 C, 13472.52 at 50 C. Errors within 0.02 kg/m³ from
0 to 50 C, growing beyond. Used: a polynomial of the fifth degree in t fitted to Eqs. 6 to 9 from −20 to 300 C (within
a part in 10⁷ of them); the species' density at 25 C their Table 7's 13.53359 g/cm³ (it was the CRC Handbook's 13.534).
Confidence: high.

**Compressibility (measured).** The same paper's Eq. 59, 293 to 323 K: κ_T = 2.7018·10⁻⁵ + 41.909·10⁻⁹ T + 7.52·10⁻¹² T² per
MPa (0.5 %); its Tables 11 and 12: 3.995, 4.018 and 4.135 ·10⁻⁵ per MPa at 20, 25 and 50 C. Beyond its range it is held
to its value and slope at the end, as water's: at 100 C within 1 % of Coppens, Beyer and Ballou's fit as the paper
recalculates it (its Eq. 57, 303 to 472 K: 3.0077·10⁻⁵ + 23.599·10⁻⁹ T + 37.090·10⁻¹² T²). Confidence: high in its range.

**The vapour (calibrated to a measured vapour pressure).** Huber, Laesecke and Friend 2006, "The Vapor Pressure of
Mercury" (NISTIR 6643; Ind. Eng. Chem. Res. 45, 7351), Eq. 4 and Table 3: ln(p / p_c) = (T_c / T) Σ a_i τ^e_i, τ = 1 − T
/ T_c, T_c 1764 K, p_c 167 MPa, a = −4.57618368, −1.40726277, 2.36263541, −31.0889985, 58.0183959, −27.6304546 with e
= 1, 1.89, 2, 8, 8.5, 9; uncertainty 1 % from 273 to 400 K. The report gives 629.7705 K as the equation's normal boiling
point; evaluated here it gives 101325 Pa there, and 0.0270, 0.1713, 0.2613, 1.771, 37.21, 2307 and 32965 Pa at 0, 20, 25,
50, 100, 200 and 300 C. The vapour's hf, s0 and cp are fitted by least squares in ln p from 0 C to the boiling point,
the liquid's rows (NIST-JANAF's) held: 61.372 kJ/mol, 174.989 and 21.597 J/mol K (measured, NIST-JANAF's Hg(g): 61.380,
174.970, 20.786; CODATA 61.38 ± 0.04, 174.971). Within 0.15 % of the equation everywhere; boiling at 629.84 K.
Confidence: high.

**Viscosity (measured).** Assael, Armyra, Brillo, Stankus, Wu and Wakeham 2012 (J. Phys. Chem. Ref. Data 41, 033101), Eq.
2 with Table 5's constants: log₁₀(η / mPa s) = −0.2561 + 132.29 / T, 234 to 600 K, 2.1 % (2σ); its Table 3: 1.531, 1.324,
1.187, 1.091, 1.020 and 0.965 mPa s at 300 to 550 K. Rows from the equation at −20 to 300 C. Confidence: high.

**Conduction and heat capacity (measured).** Thermal conductivity: Ho, Powell and Liley 1972 (J. Phys. Chem. Ref. Data
1, 279, p. 364), the liquid's recommended values, ±5 %: 7.82, 8.30, 9.47, 10.7 and 11.7 W/m K at 273.2, 298.2, 373.2,
473.2 and 573.2 K. Cp(l): NIST-JANAF's Hg(cr,l), 28.351, 27.978, 27.639, 27.414, 27.175 and 27.139 J/mol K at 250,
298.15, 350, 400, 500 and 600 K. The rows for convection and conduction are derived from these as Stage 108's.

**Surface tension (measured).** Jasper 1972 (J. Phys. Chem. Ref. Data 1, 841, Table 60, p. 921): γ = 490.6 − 0.2049 t
mN/m, t in C, ±2.0 (486.5 at 20 C, 485.5 at 25 C, 470.1 at 100 C, 449.6 at 200 C; from Roberts 1964, Kemball 1946 and
Bosworth 1938). Entered as one term a (1 − T / T_c) with a 0.5465684 N/m and T_c 2667.489 K, which is that line (its
"T_c" where the line reaches nought, not mercury's critical temperature). Confidence: high.

**Its vapour in air (measured).** Lugg 1968's 0.1423 ± 0.0003 cm²/s at 25 C and 1 atm, read as Koster van Groos's
dissertation (University of California, Berkeley, 2011, Table 5.3) prints it; Clément and others 2022 (Phys. Rev. A 106,
062815) measured 125(5) cm²/s at 1 mbar and 293 K, 0.123 at 1 atm: the measurements span 0.12 to 0.14. The exponent
1.81 is a secondary reading (Massman 1999's, which was not read). Confidence: medium.

## Dodecane (Stage 99)

n-Dodecane, the plan's hydrocarbon oil, a liquid and its vapour. Read 2026-11-30.

**Thermochemistry (measured).** NIST WebBook (C112403): the liquid's ΔfH° −352.1 ± 1.4 kJ/mol (Prosen and Rossini 1945),
S° 490.66 and Cp 375.93 J/mol K (Finke, Gross, Waddington and Huffman 1954, J. Am. Chem. Soc. 76, 333; seventeen later
Cp values 370.7 to 376.9). Its density at 25 C, 0.74573 g/cm³, its equation of state's (below).

**The vapour (calibrated to a measured vapour pressure).** Its hf, s0 and cp fitted by least squares in ln p to Lemmon
and Huber 2004's saturation pressures (Energy Fuels 18, 960; by CoolProp 8.1.0) at sixteen temperatures from 0 to 216 C,
the liquid's held: −290.815 kJ/mol, 624.422 and 294.146 J/mol K (measured: ΔfH° gas −290.9 ± 1.4, S° 622.50). Over 216
K a constant heat capacity holds the pressure within 1.6 % (17.9 Pa at 25 C) and the boiling point 0.7 K high, 490.15 K
against the measured 489.41 (Mair and Streiff 1940); within 3 % of NIST WebBook's Antoine row over its own range
(Willingham, Taylor, Pignocco and Rossini 1945: A 4.10549, B 1625.928, C −92.839, 399.53 to 490.49 K). Confidence:
medium-high.

**Density, compressibility, viscosity, conduction (measured correlations).** Lemmon and Huber 2004's equation of state at
0.101325 MPa (density 749.437 and 745.731 kg/m³ at 20 and 25 C; κ_T 9.95·10⁻¹⁰ per Pa at 25 C; Cp(l) 376.83 J/mol K at
25 C) and Huber, Laesecke and Perkins 2004's viscosity and thermal conductivity (Energy Fuels 18, 968: 1.359 mPa s and
0.1353 W/m K at 25 C), each by CoolProp 8.1.0 at sixteen temperatures from 0 to 216 C. Density and compressibility are
polynomials of the fifth degree in t fitted to them (within 0.0005 % and 0.15 %).

**Its index (measured; the dispersion calibrated).** n_D 1.42174 at 20 C and 1.41955 at 25 C (Mears, Stanley, Compere
and Howard 1963, J. Res. NBS 67A, 475, Table 2; the CRC Handbook's 1.4216). Yahya and Saghir 2015 (J. Chem. Eng. Data 60,
2329; NIST's ThermoML transcription; a 98 % sample, U 0.0007) at 293.15 K: 1.43105, 1.42506, 1.42171, 1.42031 and 1.41993
at 436.1, 513.9, 589.3, 633.2 and 657.2 nm. One Sellmeier term fitted to those five (1 / (n² − 1) linear in 1 / λ²): n²
− 1 = 0.991722 λ² / (λ² − 0.0101386 µm²), within 0.00023 of each.

**Its vapour in air (measured).** Tang, Shiraiwa, Pöschl, Cox and Kalberer 2015 (Atmos. Chem. Phys. 15, 5585), Table 1:
(37 ± 4) Torr cm²/s at 298 K, 0.049 cm²/s at 1 atm; from Cummings and Ubbelohde's 1953 measurement at 399 K by Fuller's
exponent, 1.75. Confidence: medium.

**For the bench's notes**: its flash point 74 C, its autoignition 203 C (NFPA 2010, as PubChem's HSDB prints it).

## Each liquid's compressibility and surface tension (Stage 99)

**Compressibility (measured equations of state).** Each liquid's isothermal compressibility at 0.101325 MPa from its
reference equation of state by CoolProp 8.1.0, a cubic in t fitted to it over the density's range: ethanol (Schroeder,
Penoncello and Schroeder 2014) 9.865·10⁻¹⁰, 1.1644·10⁻⁹ and 1.7435·10⁻⁹ per Pa at 0, 25 and 78 C, within 0.07 %; acetone
(Lemmon and Span 2006) 1.0373·10⁻⁹, 1.3002·10⁻⁹ and 1.7727·10⁻⁹ at 0, 25 and 56 C, within 0.03 %; cyclohexane (Zhou and
others 2014) 9.719·10⁻¹⁰, 1.1279·10⁻⁹ and 1.8579·10⁻⁹ at 6.71, 25 and 80 C, within 0.03 %. Water's is Kell's (Stage 88);
mercury's and dodecane's are above. Confidence: high (each an equation of state fitted to measured densities and
sound speeds; no independent table was read against them).

**Surface tension (measured correlations).** Mulero, Cachadiña and Parra 2012 (J. Phys. Chem. Ref. Data 41, 043105:
"Recommended Correlations for the Surface Tension of Common Fluids"), σ = Σ a_i (1 − T / T_c)^n_i, read as CoolProp 8.1.0
holds them: ethanol T_c 513.9 K, a 0.05 N/m, n 0.952 (22.37 mN/m at 20 C); acetone 508.1, 0.0633, 1.16 (23.34); cyclohexane
553.64, 0.06485, 1.263 (25.02); dodecane 658.1, 0.0154 and 0.048, 4.18 and 1.17 (25.39). Water's stays the IAPWS's (Stage
98). A cell's liquid's is the mean of its liquids' by volume: a limit, stated (a little ethanol lowers water's far more
than its share).

## Liquids that do not mix (Stage 99)

Each pair that splits has NRTL parameters that give its two measured solubilities at 25 C: the two liquids'
compositions at which each species has one activity in both (`tools/nrtl_fit.py`, `SPLITS`; Newton's steps on the two
equalities). They are held at every temperature (as every pair's), so the solubilities do not change with it. α is
0.2 (water and cyclohexane's, Stage 108), and 0.1 for the pairs with mercury: at 0.2, solubilities of a part in 10⁹
need τ of 20, at which NRTL's Gibbs energy has a third liquid, half and half, lying under the two that are there
(found by the invariant L1 on the first fit); the tool checks each pair for none (`hull_over`).

- **Water and dodecane**: Shaw, Maczynski and others 2006 (IUPAC-NIST Solubility Data Series 81, part 10; J. Phys. Chem.
  Ref. Data 35, 153, p. 197): dodecane in water x 4.0·10⁻¹⁰ (tentative; Sutton and Calder 1974), water in dodecane x
  6.1·10⁻⁴ (tentative; Schatzberg 1963), at 298.2 K. τ 19.9194 and 7.0666.
- **Mercury and water**: mercury in water (3.01 ± 0.12)·10⁻⁷ mol/kg, x (5.42 ± 0.22)·10⁻⁹ at 298.15 K (Clever 1987, IUPAC
  Solubility Data Series 29; Clever, Johnson and Derrick 1985, J. Phys. Chem. Ref. Data 14, 631: 3.03·10⁻⁷). Water in
  mercury has not been measured ("it is assumed that the solubility of water in mercury is negligible", SDS-29, p. 9):
  a part in 10⁹ here, a design value, as every liquid's in mercury below. τ 17.4918 and 15.9911.
- **Mercury and cyclohexane**: mercury in cyclohexane x 12.8·10⁻⁷ at 298.15 K (SDS-29, Table 1, tentative; its printed
  mole-fraction equation has a sign wrong, the table and the concentration equation agree). τ 17.0484 and 10.4693.
- **Mercury and dodecane**: not measured at 25 C. SDS-29's one equation for mercury in the normal alkanes from pentane
  to decane, 9.48·10⁻⁶ mol/kg at 298.15 K, which its evaluator says "can be used with caution to predict the solubility
  in other normal hydrocarbons": x 1.6·10⁻⁶ at dodecane's molar mass (decane's own: 13.2·10⁻⁷). Calibrated. τ 17.0456 and
  10.2458.
- **Mercury and ethanol**: not measured (SDS-29: only methanol, x 11.4·10⁻⁸, and 2-propanol, 20.4·10⁻⁸, among the
  alcohols): x 1.5·10⁻⁷, between the two. Calibrated. τ 17.1512 and 12.6264.
- **Mercury and acetone**: Gallup 2018 (Fluid Phase Equilib. 477, 58; NIST's ThermoML transcription): a mass ratio of
  5.2·10⁻⁷ at 293.15 K, x 1.5·10⁻⁷ (±27 %). τ 17.1512 and 12.6264.
- **Dodecane with ethanol, with acetone, with cyclohexane**: not listed, so ideal. With ethanol and with acetone it
  mixes fully at 25 C but far from ideally (upper critical points at 285.64 K, Dürr, Mirzaev and Kaatze 2000, and at
  286.2 K, Messow and others 1977 as Hevia and others 2017 quote it); the vapour-liquid data read for a fit were of low
  confidence. Open (TDD 99).

## The spirit burner (Stage 124)

`data/flame.json`'s `spirit`; the burner in `native/game/src/lab_spirit.cpp`, its laws in `native/game/src/flame.cpp`;
gates in `native/tests/game/test_spirit.cpp`. No measured burning rate of a school spirit burner and no measured heat
flux from a lamp's flame onto a flask were found: the rate is the droplet's law over the wick's radius, the heat to the
flask the laminar stagnation point's law, and the experiment's share of the table's heat of combustion the physics' own.

**Spalding's transfer number of ethanol (measured).** B = 3.25 (3.79 with the liquid's sensible heat left out): A. M.
Kanury, *Introduction to Combustion Phenomena* (Gordon and Breach, 1977), as V. S. Arpaci and A. Selamet print his table
(Combust. Flame 86 (1991) 203, doi 10.1016/0010-2180(91)90100-P; read from the page images): at 20 C, Y_O2 0.232, c_p
0.31 cal/g C. Recomputed from standard properties it comes out some 9 % lower; Kanury's is used. The burning rate of a
wick of radius r, Spalding's (1953), m = 4 pi r (k/c_p) ln(1 + B); the wick's radius, 3 mm, a design value.

**The film's k/c_p (calibrated).** 5.52e-5 kg/m s: what makes Spalding's burning constant, K = 8 (k/c_p) ln(1 + B) /
rho_l, ethanol's measured 0.81 mm²/s (rho_l 789 kg/m³ at 20 C). K as NPTEL course 101104014, lecture 32, tabulates it
(0.81 measured, 0.93 calculated; its source not named, most likely Godsave 1953, Fourth Symposium (International) on
Combustion, 818, doi 10.1016/S0082-0784(53)80107-4, not read). Confidence: the constant second-hand. Held by `measured: a
spirit burner's film is ethanol's: its burning constant ... is the measured 0.81 mm^2/s`.

**Ethanol's autoignition temperature (measured).** 363 C: the laboratory chemical safety summary of ethanol (Prudent
Practices in the Laboratory, as Stanford EHS serves it), the value the Engineering ToolBox's and ABB's tables give too.
A burner's flame is lit while its zone stands above it. Held by `measured: a spirit burner is lit while its zone stands
above ethanol's autoignition, 363 C, and radiates 0.22 of what it burns`.

**Its radiant fraction (calibrated).** 0.22: methanol's pool flame's, 0.22 +- 0.02 (NIST Technical Note 2083), none
read for ethanol's; an alcohol's flame burns blue and nearly sootless, and ethanol's small laminar flame is taken to
radiate as methanol's. What radiates each step is that share of the heat its burning released over the step before.
Held by the same test, to 2 %.

**Sibulkin's laminar stagnation point (measured, read second-hand).** h = 0.763 (beta rho mu)^0.5 Pr^-0.6 c_p, beta =
U / d: M. Sibulkin, "Heat transfer near the forward stagnation point of a body of revolution", J. Aeronaut. Sci. 19
(1952) 570 (citation not confirmed), as M. J. Remie's thesis gives it (Heat transfer of oxy-fuel flames to glass, TU
Eindhoven 2007, doi 10.6100/IR617047, section 1.3.1), with air's properties at the film's temperature (the game's own,
`walls::air_at`). (Stage 1096) U and d are the burnt gas's speed and breadth, the gap the bench's (`field` `spirit`
`bench_gap_mm`), the law a gas burner's whole ("The Bunsen burner": its factor, its fall along the wall, its share
1 - exp(-UA / C) of the heat the gas carries), its adiabatic temperature the fuel's (`field` `fuels`) and the air it burns
in that fuel's (`oxygen_per_fuel`, air 21 % oxygen). Held by `measured: Sibulkin's laminar stagnation point ... is a spirit burner's
heat to what stands over it`. The factor 1.5 and the fall were measured and fitted of methane's flames, premixed; no
spirit flame's was read, and none is made for it (the user's one general law). The gate is the lamp's measured share
("A spirit lamp's heating, measured").

**Ethanol's adiabatic flame temperature (computed).** 2196 K: liquid ethanol at 298 K in air, stoichiometric, at
equilibrium (Cantera 3.2.0 with NASA Glenn's thermodynamic data, McBride, Zehe and Gordon, NASA/TP-2002-211556; the
vapour 2237 K, as the Engineering ToolBox's 2238 K; 2355 K without dissociation). Measured flame fronts of small
ethanol flames stand at 1270 to 1340 K (Gan et al. 2016, Adv. Mech. Eng. 8, doi 10.1177/1687814015624846; not read).

**The air its plume entrains (calibrated).** 0.000918 mol/s (Stage 483; 0.000898 until its burning's heat was released over the step: given it all as the step began, the zone stood some 26 K under its own state at 1/240 s, and the flow had been set so; Stage 129; 0.000916 before steam's diffusion took NIST's form, which at 2170 K is 0.78 of the old power's), at air's heat capacity the table's: what holds a burner's
zone alone, radiating nothing, at 2196 K. The table's heat capacities are held constant (GAME_SPEC §4.1): a stoichiometric
mixture of its own would burn at some 2840 K, so the zone is held to the measured flame's heat by the air it draws.
Held by `spirit burner: calibrated, its flame alone and radiating nothing stands at ethanol's adiabatic flame
temperature, 2196 K` (2196.09 K; 2222.3 at 0.000898 with the heat over the step).

**Design.** Its zone, 100 mL (the flame and the hot gas about it: its time some half a second, which a step of 1/60 s
resolves); its wick's top, 0.1 mL, 0.01 W/K from the zone (it boils whatever the wick takes); the air its zone draws by
diffusion, an area over a length of 1 m (enough that air never limits it: the flame moves 1.5 % from 0.5 to 2 m); its
bottle 60 mL and its glass 80 g; a match 50 W for a second (a match's kilojoule in some twenty seconds, at its wick's
share).

## A Bunsen that burns its gas (Stage 514)

`data/flame.json`'s `bunsen`, the species `methane` and the reaction `methane_combustion`; the burner in
`native/game/src/lab_burner.cpp`, its laws in `native/game/src/flame.cpp`, its gas burned by the kernel
(`Simulation::feed_flames`); gates in `native/tests/test_gas_burner.cpp` and `native/tests/game/test_bunsen.cpp`;
`docs/TDD_514_BUNSEN_BURNS.md`. Its gas and its bore are "A Bunsen's gas (Stage 336)"'s, its radiant share "A Bunsen's
heat (Stage 319)"'s. Read 2026-12-15.

**Methane's thermochemistry (measured).** NIST Chemistry WebBook: hf -74.87 kJ/mol and S 186.25 J/(mol K) (Chase 1998,
NIST-JANAF's tables), cp 35.69 J/(mol K) at 298 K. With the table's carbon dioxide and steam it burns for 802.3 kJ/mol,
its lower heating value. Confidence: high.

**Its diffusion in air (measured).** NIST TN 2279 (D. R. Burgess Jr., 2024), Table 1a, methane in nitrogen: 0.221 cm²/s
at 298 K, the power of T 1.637 and B 48.119 K in its form (as steam's, "Gases' diffusion in air (Stage 50)"); nitrogen
stands for air. Confidence: high.

**Its burning's rate (measured, its abstract read).** Dryer and Glassman 1973, "High-temperature oxidation of CO and
CH4" (14th Symposium (International) on Combustion, 987): in a turbulent flow reactor, -d[CH4]/dt = 10^(13.2 +- 0.20)
exp(-(48,400 +- 1200) / RT) [CH4]^0.7 [O2]^0.8 mol/cm³ s, R in cal. The paper was not read: the abstract is as the US
EPA's HERO database prints it (record 6289932). It is the rate of methane that stands in a vessel with air; a burner's
feed burns as it comes, at no rate. Held by `measured: methane burns at Dryer and Glassman's overall rate ...`.
*Not used*: Westbrook and Dryer's 1981 row for methane, whose orders (-0.3 in the fuel) and factor are printed
differently by each paper that cites it, and whose negative order has no limit as the gas runs out.

**A flame's heat at its stagnation point (measured, read second-hand).** 1.5 times Sibulkin's laminar law ("The spirit
burner (Stage 124)"): Horsley, Purvis and Tariq 1982 measured natural gas flames at 1.2 to 1.8 times it, the mixture's
speed and make deciding where, as M. J. Remie's thesis cites them (TU Eindhoven 2007, doi 10.6100/IR617047). The
middle is used. A Bunsen wide open gives a cold wall some 118 kW/m² at its middle. Held by `measured: a flame's
stagnation point is Sibulkin's law times ...`. Confidence: medium (a fifth either way).

**How it falls along a wall (calibrated).** (1 + s / D)^-1.5, s the way along the wall from its middle, D the burnt
gas's breadth: one number, fitted to the share of its gross heat (890.6 kJ/mol) that a methane flame gives a steel pot
101 mm across and 150 mm tall, 50 mm over a 5 mm bore that draws in half its air: 71, 72 and 69 % at 250, 375 and 600 W
(Laguillo, Ochoa and others, J. Nat. Gas Sci. Eng. 2021, read from the University of Cantabria's repository, Fig. 12,
a simulation its authors hold to measurements). Here 76, 72 and 66 %: the exponent turns the level, not the trend. Held
within 12 % by `measured: a flame's heat into a pot is Laguillo et al.'s ...`. Confidence: medium; a low flame is
over-read by some 7 %.
*Not used*: a thesis on premixed impinging flames whose flux, integrated over its plate, is more than its flame's
power; a wall flux is checked against its flame's own power before it is taken.

**Design.** The gap from a Bunsen's top to a tripod's gauze, 55 mm; the zone, a millimole of the room's air; the main, a
thousand moles. What each is for: `docs/TDD_514_BUNSEN_BURNS.md`.

## A Bunsen's air collar (Stage 523)

**A jet draws in the same air a volume of gas however its gas is throttled (measured).** W. M. Berry, I. V. Brumbaugh,
G. F. Moulton and G. B. Shawn, "Design of Atmospheric Gas Burners", Technologic Papers of the Bureau of Standards No.
193 (1921), pages 25 to 28, read 2026-12-15 from NIST's scan (nvlpubs.nist.gov; a public work of the United States).
Over 2 to 6 inches of water's pressure the gas stream's momentum over the mixture's is one number for a burner and an air
shutter's setting, whatever the gas's pressure, rate or specific gravity: R = 1658.5 X (H d)^1/2 / (Q (r + d)(r + 1)),
X the area of the burner's ports (sq in), H the pressure (in of water), d the gas's specific gravity, Q the gas (cu
ft/h), r the air a volume of gas. One orifice passes gas as H^1/2, so r stands as it is throttled: 67.0 cu ft/h at 4
inches and 47.5 at 2 both draw in 3.00. **Used**: the primary air's share (`primary_air` 0.85 wide open, Stage 313's)
times the collar's opening, whatever the valve. Held by `measured: a burner's jet draws in the same air a volume of gas
...`, at their three examples (R 4.08, 4.09, 4.08). Confidence: high for a tap before the orifice, as a Bunsen on its
hose is turned down; a needle valve that narrows the orifice itself at full pressure draws in more air a volume as it is
closed (their 47.5 at 4 inches: 3.72), which is not modelled.

*Read and not used*: their Table 12, the air drawn in by an air shutter's open area (138 to 318 cu ft/h over 0.2 to 4.0 sq
in): it is of one burner, and levels off past 1.4 sq in. So the collar's percent is of the air it lets in, not of its
holes.

**Design.** The flame's fields off the line where one opening sets both (`field/bunsen/sides`): one side with its gas at
the ladder's first rung, one with it wide open, at the line's own airs.

## A flame's limits (Stage 531)

**Measured:** D. Vozone's thesis (Instituto Superior Técnico, Lisbon; the repository's open copy, read 2026-12-16) on
natural gas with hydrogen in Bunsen burners of 7, 10 and 14 mm, equivalence ratios 0.8 to 1.3. With the gradient of the
stream's speed at the wall, `g = 4 V / (π R³)`, the three tubes' points fall on one line each, which he fits (his eqs 3.6
and 3.10, here with no hydrogen), 1/s:

| | Fit | φ 0.8 | 1.0 | 1.2 |
|---|---|---|---|---|
| strikes back under g_F | −3807 φ² + 7729 φ − 3461 | 286 | 461 | 332 |
| blows off over g_B | 6036 φ − 4050 | 779 | 1,986 | 3,193 |

**Checked against:** a 2017 review of flashback in boundary layers (University of California, Irvine), which gives
methane's most as some 400 1/s: this fit's is 462, 15 % over. That the gradient alone decides it, whatever the tube, is
Lewis and von Elbe's, as NACA Report 1300 (1957, pages 200 to 210) sets out. **Confidence:** medium. A fit's value between
its points, one laboratory's, cold tubes: a hot mouth strikes back at a faster stream.

**Read past its range:** the Bunsen's mixtures are φ 1.18 (its air wide open) and richer. g_F past 1.3 is the parabola's
own, nought at 1.36; g_B past 1.3 is the line's, and no Bunsen stream comes near it.

**Design:** a barrel of 100 mm from jet to mouth; 3.66, a laminar stream's Nusselt number in a tube of one temperature.

**Gated:** `measured: a natural gas flame strikes back and blows off at Vozone's gradients`.

## A drop's plume (Stage 716)

`data/drop_plume.json`; the solver in `native/game/src/drop_plume_solve.cpp` (run at build time by `chem_plumegen`,
`native/datagen/plumegen.cpp`); gates in `native/tests/game/test_drop_plume.cpp`; `docs/TDD_716_STREAK.md` §5. What
lands in a liquid is solved, not drawn: about its axis, a drop sinking as the vortex ring its landing makes, its
liquid a share weighing by its density's excess, or (Stage 1146) by its shortfall: the same buoyant Reynolds
numbers under nought, a lighter drop. Its runs are design (`drop_plume.json`'s `solve` and its three
lists); two numbers are measured.

**Water's viscosity (measured).** 1.0e-6 m^2/s near 20 C: the IAPWS formulation's 1.002 mPa s over 998 kg/m^3. The
gate holds it to the kernel's own water at 293.15 K.

**A drop's ring starts at a sixth of its landing speed (measured).** Peck and Sigurdson 1995 (Exp. Fluids 18:351,
doi:10.1007/BF00211391): a 2.6 mm water drop landing at Weber numbers 23.2 and 16.6 (0.80 and 0.68 m/s) makes a vortex
ring of Re_D 320 to 390, some 0.12 to 0.15 m/s: 0.15 to 0.22 of its landing speed; 0.17 is taken. Saylor and
Grizzard 2004 (Exp. Fluids 36:783, doi:10.1007/s00348-003-0760-4) see rings past 100 mm/s from 3.6 mm drops falling 4.8
to 46 mm, their speed oscillating with the drop's shape as it lands (declared: one share). A ring forms below a
Weber number U (rho D / sigma)^1/2 of about 8 (Hsiao, Lichter and Quintero 1988, Phys. Fluids 31:3560): every
burette's and pipette's drop. The gate holds the share to Peck and Sigurdson's range.

## A flame's fields (Stage 313)

`data/flame.json`'s `field`; the solver in `native/game/src/flame_field.cpp` (run at build time by `chem_flamegen`,
`native/datagen/flamegen.cpp`); gates in `native/tests/game/test_flame_field.cpp`; `docs/TDD_313_FLAME_FIELDS.md`.
A flame's shape is solved, not drawn: an axisymmetric buoyant jet at low Mach number whose gas burns as Burke and
Schumann's sheet would burn it. What it is held to is what was measured of whole flames: their height, their puffing,
and the inner cone's flame speed.

**Methane's laminar flame speed (measured).** 15.6, 36.0 and 24.7 cm/s at equivalence ratios 0.7, 1.0 and 1.3, in air
at 298 K and 1 atm: the targets FFCM-1 was fitted to (G. P. Smith, Y. Tao and H. Wang, Foundational Fuel Chemistry
Model Version 1.0, Stanford 2016, its methane flame-speed targets). Between them, ln S_L is the parabola through the
three. It is nothing past the rich limit, phi 1.68: methane's upper flammability limit in air, 15 % by volume (H. F.
Coward and G. W. Jones, US Bureau of Mines Bulletin 503, 1952), so (0.15 / 0.85) / (1 / 9.52) = 1.68. The inner cone
stands where Poiseuille's profile's speed normal to it is that speed; its light is ramped to nothing over `cone_fade`
(0.15 of phi, design) short of the limit. Held by `measured: methane's laminar flame speed through its measured points,
none past the rich limit; the spirit's stream is its wick's rate`.

**Roper's flame height (measured, the gate).** L = 1330 Q (T_room / T_fuel) / ln(1 + 1/S) for a round port, Q in m^3/s
and S the moles of air a mole of the stream needs: F. G. Roper, Combust. Flame 29 (1977) 219, and Roper, Smith and
Cunningham, Combust. Flame 29 (1977) 227 (the correlation, which holds for buoyant flames). It is a luminous height (below):
since Stage 488 the solver's stoichiometric height on its axis is held within a quarter of 0.73 of it (the measured
stoichiometric share, Sunderland et al.) for a Bunsen with its air below the rich limit, and within 40 % of Roper's
for the spirit burner, whose wick is not a round jet. A finer grid (8, 10 cells a radius) moves the heights by a few
per cent (TDD 488). Held by `measured: a flame's field is as high as Roper's laminar flame, and puffs at Cetegen and
Ahmed's frequency for its bore`.

**A jet's stoichiometric height (measured, the gate; Stage 488).** P. B. Sunderland, B. J. Mendelson, Z.-G. Yuan and
D. L. Urban, "Shapes of buoyant and nonbuoyant laminar jet diffusion flames", Combust. Flame 116 (1999) 376, Table 2:
buoyant, attached, unflickering jets of methane in still air (bores 0.19 to 5.5 mm, 0.04 to 4.6 mg/s, Table 1), the
height where the stoichiometric sheet (the peak of its blue light; a CH filter at 430 nm where soot hid it) crosses
the axis, L = 0.129 d Re (95 %: 0.006), Re = 4 m / (pi mu d), mu the fuel's viscosity at 298 K; lengths within 5 %
(95 %). Methane's viscosity at 298 K and 0.101325 MPa, 11.071 uPa s (NIST Chemistry WebBook, fluid properties).
Roper's correlation, with his 1500 K and 20 mm^2/s, gives 0.178 (Table 2): Roper's heights are luminous ones, which
exceed the stoichiometric by 10 to 60 % (their refs 15, 21). The solver's jets (`checks` in `data/flame.json`: 3.3 mm,
1 and 3 mg/s) are held within 15 %: the coefficient's 4.7 % and the lengths' 5 %, and the unity slope fitted where
their buoyant lengths' own was 1.09 (5 % either side over a threefold flow); the solver's are 11 % short and 9 % long
(its slope 1.18). Held by `measured: a jet of methane's flame is as high as Sunderland et al.
measured its stoichiometric height`.

**The puffing frequency (measured, the gate).** f = 1.5 / D^0.5 (Hz, D the port's diameter in m): B. M. Cetegen and
T. A. Ahmed, "Experiments on the periodic instability of buoyant plumes and pool fires", Combust. Flame 93 (1993) 157.
A review gives 1.68 / D^0.5 for jet flames (the Loughborough review read for this stage). For the Bunsen's 10 mm bore
that is 15 Hz; the solver's flames puff at 11.3 to 12.9 Hz, held within 30 % of it. The spirit burner's small flames
puff faster than the correlation (15 to 44 Hz; TDD 313, Open). Held by the same test.

**Properties (measured, standard tables; not fetched for this stage).** Methane: 16.04 g/mol, 3.99 g of oxygen a gram
(2 O2 a CH4), 9.52 mol of air a mol, adiabatic flame temperature 2226 K stoichiometric in air (equilibrium, as tables
give it); its diffusivity in air at 300 K, 2.2e-5 m^2/s. Ethanol: 46.07 g/mol, 2.084 g of oxygen a gram (3 O2 a
C2H5OH), adiabatic 2196 K (Stage 124's), boiling point 351.4 K (NIST WebBook); its diffusivity in air, 1.2e-5 m^2/s.
Air at 300 K: 28.97 g/mol, oxygen 0.233 by mass, kinematic viscosity 1.6e-5 m^2/s, viscosity and diffusivities as
T^1.7 (rho D as T^0.7). Confidence: medium. The diffusivities are the tables' to some 10 %, and they set the heights
the gate reads.
(Stage 1293, QA's Q-19) Derived since, not typed: `chem_datagen` works each fuel's molar mass out from its species'
formula by `data/elements.json` (methane 16.043, ethanol 46.069, butane 58.124 g/mol), its diffusivity in air as its
species' `air_diffusion` (ethanol 1.29e-5, methane 2.21e-5 m^2/s, at 298.15 K, taken at the solve's 300 K as before), a
liquid fuel's boiling point where its liquid's and vapour's Gibbs energies meet (ethanol 351.16, methanol 337.38,
propan-2-ol 355.07 K, against the WebBook's 351.4, 337.8, 355.5) and the air's viscosity at 300 K and its power of T
from `data/walls.json`'s air (1.576e-5 m^2/s, T^1.702).

**The flame's sheet (calibrated).** The mantle's light where its mixture is stoichiometric,
exp(-(ln phi / 0.25)^2), times its scalar dissipation. Its soot is measured rates' since Stage 535 ("A flame's soot").

**Its light (calibrated).** Each channel's light a unit of its column is calibrated to the cone it replaced (Stage 82:
12 px wide by 12 + 30 valve px tall at 11.75 px/cm, a spirit burner's 7 by 34; `match`), by luminance against that
cone's emitters and by what is bright of each: the 95th percentile of its columns on the grid against the cone's
chords on the same grid. At the reference (wide open; a spirit burner's full burning), its mantle is as bright as the
cone's blue, and a Bunsen's inner cone 1.5 times that (`inner_light`). Its soot is twice as bright
(`soot_light`, Stage 535) as the cone's soot at its sootiest (a Bunsen's at 5 % open, a spirit burner's 15 % of its light). Its hot gas's long-wave is as bright as the cone's.
The 95th percentile, not the most: the mantle's brightest cell, at the bore's rim, would leave the rest of it unseen.
The mantle's and the inner cone's emitters are measured since Stage 498 ("A flame's light"), the soot's since Stage 535
("A flame's soot").
Held by `flame: each channel's light is the cone's it replaced: ...`.

**Design.** The solver: 6 cells a bore's radius, 5 radii wide, 16 to 48 radii high (twice Roper's height), the corner
of Burke and Schumann's temperature 0.01 of its rise, a coflow of 0.02 m/s, the expansion off in its top fifth, a
step 1.5 cells of its fastest flow, settled 0.8 s, averaged 1.0 s (Stage 488: the lazy flames' puffs most regular there; TDD 488). The Bunsen: (Stage 336: its bore and its gas a
laboratory burner's, below; Stage 313's a 10 mm bore, 600 mL/min of methane) a fifth of its gas at its least, primary air 0.85 of the stoichiometric wide open, its inner cone's shell
0.3 mm, drawn at its true size. Each ladder's rungs.


## A flame's soot (Stage 535)

What forms soot in a flame and what burns it (`data/flame.json` `field.soot`, `fuels.*.soot_kg_m3_s`, `soot_checks`;
`docs/TDD_535_SOOT.md`). Read 2026-12-16.

**The rates (measured, a fit's constants).** Lautenberger, de Ris, Dembsey, Barnett and Baum, "A simplified model for
soot formation and oxidation in CFD simulation of non-premixed hydrocarbon flames", Fire Safety J. 40, 141-176 (2005),
NIST's copy (publication 101148), Tables 1 and 2. Soot forms at f(Z) g(T) and burns at f(Z) g(T), kg/(m^3 s), each f and
the first g the cubic that is nought at its first and last point and one and level at its middle one. Forming: the
mixture at 1.05, 1.77 and 2.15 of the stoichiometric, the temperature at 1375, 1625 and 1825 K. Burning: 0.56, 0.84 and
1.05 of the stoichiometric at most 0.85 kg/(m^3 s), times 0.006 a kelvin past 1375 K. Soot is 1800 kg/m^3 (the paper's).
The paper fitted them to Santoro's 212 W ethylene flame; its ethylene's most soot formed is 1.1 kg/(m^3 s), and another
fuel's goes as its share of the stream (used here) and against its smoke point and its molar mass (not used: next).

**Methane's most soot formed and the strain (calibrated on NIST's flames).** The paper's rule for another fuel would give
methane 0.7 kg/(m^3 s), some fifteen times what its flames show; the paper says itself that it fails the lightly sooting
fuels. So 0.048 kg/(m^3 s) is fitted to the two larger of NIST's steady methane flames, below, and forming is divided by
1 + (x / 0.8 per second)^2, x the mixture's scalar dissipation: without it soot starts at the burner's rim, where the
flame is in fact blue. Ethanol's is methane's, for want of its own: a spirit burner's soot is drawn twice as bright as it was, as a Bunsen's is.

**The flames they are held to (measured).** NIST (BFRL, "Diffusion Flame Measurements", K. C. Smyth and others; the
Internet Archive's copy of 2005-02-05 of fire.nist.gov's NotesB.html and its files Ch4-s-40, Ch4-s-78 and Ch4-s-101):
steady methane flames on a copy of Santoro's burner, an 11.1 mm bore in a coflow of air, their soot by laser-induced
incandescence at each 5 mm of height and 0.25 mm of radius. What was read of each file: the most soot anywhere, and its
integral over the area at the height where that is most.

| Methane, mL/s (cm/s) | Air, cm/s | Ends at | Most, ppm | Most over its area, ppm cm^2 | A tenth of that from |
|---|---|---|---|---|---|
| 3.87 (4.00) | 7.9 | 38 mm | 0.105 | 0.0116 | 15 mm |
| 7.53 (7.78) | 7.9 | 79 mm | 0.342 | 0.1027 | 20 mm |
| 9.78 (10.11) | 14.6 | 107 mm | 0.586 | 0.1948 | 25 mm |

**The soot's temperature by its mixture (measured, read off a figure).** Norton, Smyth, Miller and Smooke, "Comparison of
Experimental and Computed Species Concentration and Temperature Profiles in Laminar, Two-Dimensional Methane/Air
Diffusion Flames", Combust. Sci. Technol. 90, 1-34 (1993), NIST's copy, Fig. 4: the thermocouple's temperature (its radiation corrected, 5 %)
by the mixture fraction, 9 mm up a slot burner's methane and air flame, 26 points read to some 10 K: 2076 K at the most,
1683 K at 1.75 of the stoichiometric, where Burke and Schumann's sheet has some 2140 K. Confidence: medium.

**Soot's glow (measured).** Planck's law at 1874 K over the wavelength (soot's grains are far smaller than light's
waves, so they take in as its inverse), thin: x 0.524, y 0.414. 1874 K is Santoro's thermocouple (T. F. Richardson and
R. J. Santoro, 1993, the same page's CH4_num1-T file; its radiation corrected) at 50 mm up and 3.5 mm out in the 7.78 cm/s
flame, 1874.7 and 1874.1 K on its two sides: where NIST's soot is most at that height (0.296 ppm). Its scale keeps the
luminance of the emitter it replaced (Gaussians placed by eye: 0.468, 0.466).

Held by `measured: a methane flame's soot is NIST's...` and `measured: soot glows a candle's orange...`.

## Soot on glass (Stage 538)

**How it gets there (measured).** A. Mensch and T. Cleary, "A Soot Deposition Gauge for Fire Measurements",
NIST Technical Note 1985-upd1 (2018, nvlpubs.nist.gov), read whole 2026-12-16: soot of a propene flame drawn through a channel between a hot
wall and a cold one, what it laid on the cold one weighed. Its drift is thermophoresis's, v = K nu grad T / T, K 0.55
(soot's grains, tens of nanometres, are smaller than the gas's free path). Table 4: 197.4 C/cm in gas of 69 C and
103.9 C/cm at 46 C; Fig. 27: the weighed velocities "clustered around 0.6 mm/s" and "around 0.3 mm/s", the weighings
within 13 %, the law's own within 14 %. `flame.json` `bunsen` `soot_drift` 0.55.

**How dark it is (measured).** 8.7 +- 1.1 m^2/g of light stopped, nearly one number for every fuel burned with air to spare:
G. W. Mulholland and E. L. Johnsson, "New Smoke Concentration Meter", ICFRE3 (1999), NIST's abstract
(firedoc.nist.gov, read 2026-12-16); G. W. Mulholland and C. Croarkin, Fire and Materials 24, 227 (2000). The film on the
screen is drawn by it (`lab/coat.hpp` `SOOT_M2_G`), one number for the whole of the visible; what it turns back, 0.04
(`media.json` `soot_deposit`), is set by eye as lampblack's.

**Where it burns off (measured).** H. Guo, P. M. Anderson and P. B. Sunderland, Fuel 172, 248 (2016), eq. 12, read whole
2026-12-16: 160 oxidation rates of twelve studies, 800 to 2000 K, within 34 %:
15.8 K^0.5 s/m p_O2 T^-0.5 exp(-195 kJ/mol / RT), kg/(m^2 s) of the grains' surface (p in Pa). `flame.json` `bunsen`
`soot_burns`. Under 800 K the law is carried on past what was measured. Its surface is estimated: 108 m^2/g, spheres of
30 nm at 1850 kg/m^3 (6 / (rho d)), within a third for grains of 20 to 40 nm.

## Fuels (Stage 565)

Propane and butane, liquid in a cartridge under their own vapour and gas over it; methanol and propan-2-ol, liquid in a
spirit burner and their vapours. Each burns with the air's oxygen to carbon dioxide and steam. Read 2026-12-17 and
2026-12-18. Tests: `native/tests/test_fuels.cpp`.

**The liquids' rows (measured).** NIST Chemistry WebBook (SRD 69), at 298.15 K:

| | hf, kJ/mol | S, J/(mol K) | Cp, J/(mol K) | density, g/cm3 |
|---|---|---|---|---|
| propane (liquid) | -119.50: the gas's -104.7 ± 0.5 (Pittam and Pilcher 1972) less 14.80, the heat of vaporisation at 298.15 K by the fluid tables' saturated enthalpies | 198.42: Kemp and Egan 1938's 171.0 at its boiling point (231.1 K), carried up by the liquid's Cp (theirs 98.28 at 230 K, the fluid tables' 108.92 to 119.89 at 270 to 298.15 K, joined straight) | 119.89, the fluid tables' | 0.49236, saturated (9.52 bar) |
| butane (liquid) | -146.61: the gas's -125.6 ± 0.67 (Pittam and Pilcher 1972) less 21.01, as propane's | 231.0, Aston and Messerly 1940 (extrapolated to 298 K) | 141.86, the fluid tables' | 0.57283, saturated (2.43 bar) |
| methanol | -239.5 ± 0.2, Chao and Rossini 1965 | 127.19, Carlson and Westrum 1971 | 81.13, Carlson and Westrum 1971 | 0.78624, the fluid tables' |
| propan-2-ol | -317.0 ± 0.3, Chao and Rossini 1965 | 180.58, Andon, Counsell et al. 1963 | 154.43, Andon, Counsell et al. 1963 | 0.7808: Alaoui, Montero and Bazile 2012 (J. Chem. Thermodyn. 54, 358), 785.0 and 776.6 kg/m3 at 293.15 and 303.15 K and 0.1 MPa, by NIST's ThermoML transcription, halfway |

"The fluid tables" are the WebBook's Thermophysical Properties of Fluid Systems, saturation, by temperature. Confidence:
high.

**The vapours' rows (calibrated).** As ethanol's (Stage 108, `tools/nrtl_fit.py`): each vapour's hf, S and Cp fitted by
least squares in ln p to the WebBook's Antoine rows, the liquid's held. Propane: Rips 1963 (230.6 to 277.6 K) and
Helgeson and Sage 1967 (277.6 to 360.8 K), fitted from -20 to 60 C, within 1.6 %; butane: Aston and Messerly 1940 (to
272.7 K) and Das, Reed et al. 1973 (272.66 to 425 K), -20 to 60 C, within 1.1 %; methanol: Ambrose and Sprake 1970
(288.1 to 356.83 K) to its boiling point, within 0.03 %; propan-2-ol: Biddiscombe, Collerson et al. 1963 (329.92 to
362.41 K), the one row near a room's temperature, to its boiling point, within 0.01 %. At 25 C the game's propane
stands at 9.55 bar (the fluid tables' 9.52), butane 2.43 (2.43), methanol 0.169 (0.170). Propan-2-ol's, extrapolated
from 57 C, is 5.8 kPa at 25 C. Its gases' heats then differ from the measured gases' by the fit: propane's
hf -100.88 against -104.7, butane's -123.66 against -125.6, methanol's -201.08 against -201.49, propan-2-ol's -270.97
against -272.3. Each burns for its measured heat of combustion (Pittam and Pilcher 1972; Chao and Rossini 1965, less
44.0 kJ for each mole of water left as steam) within 0.2 %. **The cost of an ideal vapour**: the heat a mole takes to
boil is the slope of its vapour pressure, 18.6 kJ for propane where the fluid tables give 14.80 at 25 C (its vapour at
9.5 bar is far from ideal), 22.95 for butane against 21.01: a propane cartridge cools a quarter faster than a real one,
a butane one a tenth.

**The vapours in air (measured).** Tang, Shiraiwa, Pöschl, Cox and Kalberer 2015 (Atmos. Chem. Phys. 15, 5585, CC BY
3.0), their preferred values at 298 K, as NIST TN 2279 (Burgess 2024) lists them in air: propane 0.114 cm2/s, n-butane
0.099, methanol 0.166, 2-propanol 0.104. Propane's and butane's rise with temperature by TN 2279's fits in nitrogen
(McGivern and Manion, 300 to 723 K; ln D = A + B/T + C ln T): propane B -131.167, C 1.442; n-butane B -96.357, C 1.526.
The alcohols' by Fuller's 1.75, as ethanol's; propan-2-ol's measured 92 Torr cm2/s at 332 K (Gilliland 1934, Tang et
al.'s appendix) within 6 %. Confidence: medium (TN 2279 gives propane's D298 in nitrogen 16 % uncertain).

**Their burning's rate (measured).** Westbrook and Dryer 1981 (Combust. Sci. Technol. 27, 31), one-step global rates
in cm, mol, s, Ea 30.0 kcal/mol: propane A 8.6e11, orders 0.1 and 1.65; methanol A 3.2e12, orders 0.25 and 1.5. Read as
a CFD reference (cfdyna.com, "OF_Combustion") reprints their table in kmol and m: 4.836e9 and 1.800e10, times
1000^0.75. The same reprint's ethanol, 8.440e9, is the game's 1.5e12 (Stage 108), which another reprint gave: the two
agree. The paper itself was not read: the copy a university course keeps did not answer, 2026-12-18. Methanol's
equation is written for two moles (whole coefficients), so its prefactor is half theirs. Confidence: medium.

**Butane's and propan-2-ol's rates (estimated).** The reprint has no butane row and the paper no propanol's. Butane
burns by propane's (Westbrook and Dryer's alkanes from ethane to propane share Ea and orders, their A within a
quarter), propan-2-ol by ethanol's; each equation written for two moles, its prefactor halved. A flame burns either as
fast as it comes, so the rate shows only in how a cold mixture stands.

**Their flames (measured, scaled).** NACA Report 1300 (Barnett and Hibbard 1957, a work of the United States
government), Table XXXII, its pages 257 and 258: greatest flame speeds relative to propane's 100, methane 87, n-butane 97;
flame temperatures there 4025, 4050 and 4060 R (2236, 2250 and 2256 K); rich limits 164, 283 and 330 % of
stoichiometric. The game's propane and butane flame speeds (`flame.json` field fuels, at phi 0.7, 1.0 and 1.3) are its
measured methane's (FFCM-1's targets) times 100/87 and 97/87, their adiabatic temperatures methane's 2226 K times 2250/2236
and 2256/2236: the shape by phi is methane's (an estimate, `scaled`, some 5 %). Their rich limits are the report's,
measured. A flame strikes back as its speed squared over its mixture's diffusivity (the report's page 191, after Lewis
and von Elbe): Stage 531's measured line times (its fastest speed over methane's)^2, (100/87)^2 = 1.32 for propane,
1.24 for butane; it blows off on methane's line (its page 197: "nearly the same" for propane, butane and natural gas).
Molar masses, stoichiometry and diffusivities in air are species.json's.

**Their soot: methane's soot stands in** (Stage 535's calibrated rate) until the report's chapter IX (smoke points) is read.
A premixed burner under its rich limit makes none, so a cartridge burner's soot shows only with its sleeve shut.

**The cartridge burner.** Phywe's Labogaz 206 cartridge burner (the maker's sheet, read 2026-12-18 at phywe.com): butane
45 g/h on average at 20 C, 60 g/h with its valve fully open, 2,700 kJ/h; a 190 g C206 cartridge; air by a rotating
sleeve; flame 1,100 C. Remma's (remma.fr) 55 g/h, 0.76 kW. The game's: 60 g/h wide open at 20 C, 423.6 mL/min of butane
vapour at the solver's metering temperature; its 190 g in a rigid can of 450 mL (design), the vapour over it at the
liquid's vapour pressure (the species' fit to NIST's Antoine row, 207.6 kPa at 20 C). Its gas flows as a jet's, as the
square root of its can's pressure over the room's: 106.2 kPa over at 20 C, its rated point. What boils the liquid is
the can's own heat; the room's air gives it back through 0.3 W/K (estimated: Churchill and Chu's natural convection
about a 7.5 by 10 cm cylinder and its radiation, a factor of two). At 60 g/h the liquid takes 6.6 W, so the can falls
toward some 0 C, where butane's vapour stands at one atmosphere and the flame dies down: a butane cartridge burner fades
in a cold room, as a person who has used one knows.

## The spirit burner's wick (Stage 587)

`data/flame.json`'s `spirit` `wick_mm`, `wick_least_mm`, `wick_most_mm`; `flame::wick_share` in
`native/game/src/flame.cpp`; gates in `native/tests/game/test_spirit_wick.cpp`. No measured burning rate of a lamp's
wick by its height was found.

**Its heights (design).** As it is made, 4.5 mm out of its collar: there its burning surface, the wick's top and its
sides, pi r^2 + 2 pi r h, is a sphere's of the wick's radius (4 pi r^2, r 3 mm), so Spalding's rate over the wick's
radius (Stage 124) is the rate of a wick at that height, to the bit. Turned from 1 to 9 mm; at 9 mm it burns 1.32 times
as fast, within the flame's ladder (its last rung 1.35). Its rate at a height h goes as the radius of the sphere of the
same surface, sqrt(r^2 / 4 + r h / 2): Spalding's law is a sphere's, and the wick's top and sides burn as one surface
(the flame's own shape over a cylinder left out). Held by `spirit burner: its wick as it is made burns at Spalding's
rate to the bit; turned up it burns faster, down slower, as its surface's sphere`.

## The spirit burner's fuels (Stage 587)

`data/flame.json`'s `spirit` `fuels` (each fuel's burning) and `field` `fuels` `methanol`, `isopropanol` (their flames,
solved as `field` `spirit_methanol`, `spirit_isopropanol`); `flame::spirit_of` in `native/game/src/flame.cpp`; gates in
`native/tests/game/test_spirit_wick.cpp`. Their liquids and vapours are Stage 565's (Fuels, above). Read 2026-12-19.

**Their transfer numbers (estimated, scaled).** No transfer number or burning constant was found for methanol or
propan-2-ol in a source that could be read (Kanury's book is not open; NPTEL's table of burning constants has ethanol
alone). Each is Spalding's, B = (Y_O2 Q / nu - c_p (T_b - T_room)) / (L + c_p,l (T_b - T_room)), by the game's own
table at Kanury's conditions (20 C, Y_O2 0.232, the film's c_p 0.31 cal/g C): Q the vapour's lower heat of burning,
nu the oxygen a kilogram takes, L the heat to boil it at its boiling point (the vapour's and the liquid's enthalpies
carried there by their c_p), the liquid warmed from the room. For ethanol it gives 2.95, Kanury's 3.25 some tenth more;
each is scaled by that ratio, 1.10: methanol 2.775, propan-2-ol 3.782. Their boiling points are the NIST WebBook's
averages, 337.8 +- 0.3 and 355.5 +- 0.4 K. A wick of methanol burns 0.92 of ethanol's mass, of propan-2-ol 1.08.
Error: some 10 %, the method's own for ethanol.

**Their film (stand-in).** Ethanol's k/c_p (calibrated to its burning constant, Stage 124): the film round a burning
alcohol is mostly the air's and the burnt gas's. Not scored.

**Their autoignition (measured).** NOAA's CAMEO Chemicals (the US Coast Guard's CHRIS data, 1999): methanol 867 F (464
C), propan-2-ol 750 F (399 C); its ethanol, 689 F (365 C), within 2 C of the game's 363. NACA Report 1300's Table XXXII
gives 7 to 57 C more (470, 456, 392 C), older. CAMEO's are taken, one set for the three.

**Their radiant share.** Methanol's measured: 0.22 +- 0.02, the literature's mean for its pool flame (NIST TN 2162,
Sung, Falkenstein-Smith and Hamins 2021); 0.22 +- 16 % in TN 2083r1's 1 m pool. Propan-2-ol's stands in as ethanol's
(0.22): none read; Kim, Lee and Hamins 2019 (Fire Safety J. 107) measured 30 cm pools of ethanol at 0.21 and methanol
at 0.18.

**Their plume (calibrated).** As ethanol's: the air its plume takes, what holds its flame alone, radiating nothing, at
its fuel's adiabatic flame temperature.

**Their flames.** Each solved as the spirit burner's is (its stream its wick's vapour at its boiling point): molar
masses and stoichiometry, CH3OH + 1.5 O2 and C3H7OH + 4.5 O2; diffusivities in air species.json's (Tang et al. 2015,
Stage 565); adiabatic flame temperatures of the liquid, stoichiometric in air at 298 K, at equilibrium (Cantera with
NASA Glenn's data, as ethanol's 2196 K): methanol 2151 K (its vapour 2222, as the Engineering ToolBox's), propan-2-ol
2210 K (its vapour 2240). Error some 5 K, the liquid's heat of vaporisation.

**Their soot.** Methanol's none: one carbon, no carbon-carbon bond, a flame that is not luminous. Propan-2-ol's stands in
as ethanol's (methane's, Stage 535). Not scored.

## A burner stood in a vessel (Stage 783)

**Designed, not measured.** A spirit burner's outside as it stands in a vessel (`data/flame.json` spirit.outside_mm): a
cylinder 34 mm across and 29 mm tall, its bottle and collar as the screen draws them (Stage 124's 40 by 34 pixels at
11.75 pixels a centimetre, glassware's scale). Its flame stands over it by its wick. A real lamp's 60 mL bottle is
larger (some 50 to 60 mm across): the lab keeps the drawn size, so what it displaces and where its flame reads the gas
it stands in are where the screen shows them (GAME_SPEC §20).

## A flame put out (Stage 770)

**Takahashi, Linteris and Katta (2005).** Physical and chemical aspects of cup-burner flame extinguishment (NIST, the
Halon Options Technical Working Conference 2005; read in NIST's open copy, nist.gov R0501586): carbon dioxide's
minimum extinguishing concentration for a methane cup-burner flame, 15.7 % +- 0.6 % by volume (k = 2), the fuel at
0.92 cm/s, the air in the plateau region.

**Heptane's limit.** Carbon dioxide's cup-burner concentration for n-heptane in three open primary reports: Senecal
(Kidde-Fenwal), Flame extinguishing concentration by the cup burner method, Table 3, 20.7 and 20.9 % (ISO 14520 / NFPA
2001 burner, 40 L/min of air); Preece, Mackay and Chattaway (Kidde Research), The cup burner method - a parametric
analysis, Table 2, 22.2 % +- 0.5 %; Takahashi, Linteris and Katta (2006), Further studies of cup-burner flame
extinguishment, 19.2 % +- 0.8 % (25 L/min of air, which they say reads low). The game's: their mean, 20.7 % (the three
reports' own values: 20.8, 22.2, 19.2).

**Heptane's enthalpy of formation.** The NIST Chemistry WebBook, n-heptane, gas phase: -187.8 +- 0.79 kJ/mol (Prosen
and Rossini, 1945, combustion calorimetry; listed first).

**Ethanol's limit, the gate.** Carbon dioxide's cup-burner concentration for ethanol, 20.8 % (unheated fuel; 23.0 %
heated), VdS's data as Lee (Worcester Polytechnic Institute MSc thesis, 2004, Table 2) quotes DiNenno's SFPE Handbook
(3rd ed., 2002): secondary, its conditions and uncertainty not given. Not taken into the law: the gate it is held to,
within 0.04 either way, a band stated before the law was computed (one critical temperature scatters some 100 K over
fuels; at the table's constant heat capacities that is some 0.04 of carbon dioxide's share).

The game's: the critical flame temperature is the mean of methane's and heptane's adiabatic temperatures, each burnt
with as much of air holding its limit's carbon dioxide as brings its oxygen, from 25 C, at the table's heat capacities
(2333 K); ethanol's limit by the same law is 0.190 (methane's own 0.167).

## The Meker burner (Stage 595)

**Meker's catalogue.** G. Meker's own catalogue of his burners (Paris, 1933; read 2026-12-19 in the Conservatoire
national des arts et metiers' digital library, cnum.cnam.fr, free for non-commercial use with its credit): its grid
of square holes 2 mm across between nickel strips 0.6 mm thick (a pitch of 2.6 mm); its gas premixed with "all the air
needed for complete combustion"; a grid as fine as this one stops a flame striking back "practically", a finer one
makes it impossible; the hottest of its flame a few millimetres over the grid, and what is heated held 8 to 10 mm
over it; a thermocouple over the grid read 1,640 to 1,775 C, a Bunsen's 1,450 to 1,570 C. Its No. 3, a 30 mm flame,
burned 475 L/h of the town gas of its day (4,200 kcal/m^3, some 2.3 kW).

**Labomoderne.** Labomoderne's price list (2024, labomoderne.com): its Meker burners BC1350 and BC1360, a head 32 mm
across, natural gas 120 L/h, 200 mm tall, "1,500 C" (its Bunsens on natural gas "1,520 C": a maker's figure, not a
measurement the game is held to). Bochem's Meker-Fisher burner (its sheet): a 30 mm head, 0.5 to 3 kW.

**NACA Report 1300.** Basic considerations in the combustion of hydrocarbon fuels with air (1959), Table XXXII:
methane's stoichiometric mixture in air's quenching distance, the narrowest slit a flame passes, 0.100 in (2.54 mm);
its p. 84: a tube's critical diameter 1.25 times a slit's for methane. A square hole 2 mm across quenches more than a
slit 2 mm wide, so no flame of methane passes down a Meker's holes.

The game's: a head 32 mm across of holes 2 mm square at 2.6 mm, a hole at its middle: the 97 whose squares lie wholly
within the head. 2000 mL/min of methane wide open (Labomoderne's 120 L/h), each hole 20.6186 mL/min of it, its primary
air all the air it needs. Its flame field is one hole's flame (a 2 mm bore, solved as a cartridge burner's is) repeated
over every hole (GAME_SPEC §12.5, "A grid of small flames"); its heat is a Bunsen's burnt gas leaving its whole head.
The catalogue's hotter flame is not taken: the two makers' figures disagree, and the lab's flame temperature is its
fuel's adiabatic flame less what it radiates, as a Bunsen's.

## The safety burner (Stage 608)

**CPSC's tank-top heaters.** US Consumer Product Safety Commission staff, Technical Feasibility of a CO Shutdown
System for Tank-Top Heaters (its incidents to June 2003; cpsc.gov, a work of the United States government's staff).
Its §1.2: a tank-top heater's flame-failure device is a thermocouple whose heat energises an electromagnet in its gas
valve; the magnet's force is less than the spring's, so the valve is pushed open by hand at start-up, by its manual
override button, and held open by the magnet once the thermocouple is hot; its flame out, the thermocouple cools and
the spring shuts the valve. Its §2.2.2.2.1: a rod-and-tube thermocouple (a Constantan rod soldered into a cap of
nickel-chrome, Inconel 600 or ferro-chrome), its cold junction some 0.8 to 1.2 in from its hot one. Its §5.3, the
heater's own thermocouple heated in a dry-well calibrator: its voltage peaked some 20 s after heat was applied; the
valve engaged with the tip at about 300 to 525 F, and disengaged at about 250 F; from the maker's ratings, the magnet
engages at 80 to 240 mA (2.8 to 8.4 mV) and drops out at 10 to 110 mA (0.35 to 3.8 mV).

**Inconel 600.** Special Metals' sheet INCONEL alloy 600 (SMC-027): its density 8.47 g/cm^3, its specific heat 444
J/kg C and its thermal conductivity 14.9 W/m C at room temperature.

**The gas code.** CSA B149.1 (as an open plumbing textbook of BCcampus gives it): a flame safeguard de-energises a main
burner's gas valve within 90 s of a flame's failure for a gas lighter than air, within 20 s for one heavier. The game
is held to the 90 s of methane, the lighter.

The game's: its tip a cap 6 mm across, 10 mm of it in the flame, its wall 0.5 mm (a design: no maker's sheet read gave
a tip's size), 25 mm from its tip to where its tube is at the room's temperature (CPSC's 0.8 to 1.2 in). It engages at
the mean of CPSC's range, 412.5 F, and drops at 250 F. Its heat from the gas it stands in by Churchill and Bernstein's
forced and Churchill and Chu's free convection about a cylinder, combined as their cubes; to the room by its radiation
(an oxidised Inconel's emissivity, 0.8, a design) and down its tube by conduction through its wall. Over a Bunsen's
flame wide open (2028 K, 3.2 m/s) it holds its valve 4 s after it is lit and stands at some 770 C; its flame out, its
valve shuts 63 s later in still air, 49 s in its gas's cold stream (ctest `lab_tests.safety`).

## A flame's light (Stage 498)

Read 2026-12-15 (`docs/TDD_498_FLAME_LIGHT.md`). `tools/flame_light.py` makes the three tables from the constants
written in it; ctest `flame_light_source` holds the files to it. Gates: `measured: a premixed methane flame's light is
Nori's spectrum at an equivalence ratio of 1.22, and its C2* over its CH* Kojima et al.'s`; `measured: potassium's violet
line beside its red gives Meyerriecks and Kosanke's lilac, and copper chloride's bands their blue`.

- **CO2*'s continuum (measured)**: Raposo et al., "Flame Bands: CO + O chemiluminescence as a measure of gas temperature"
  (2021), Table S.1: at 38 wavelengths, 377 to 696 nm, the photons a second a nanometre as k0 exp(-Ea / T). Read at
  2000 K, times the photon's energy; past 696 nm its last two points go on. Confidence: high to 696 nm.
- **C2*'s Swan bands (measured constants)**: Brooke, Bernath, Schmidt and Bacskay, JQSRT 124, 11 (2013), Tables 2, 3 and
  7: the term values, rotational constants and Einstein coefficients of v' 0 to 7 and v'' 0 to 8. Rotation at 2000 K and
  vibration at 3000 K (Chandra Sekharan, TU Delft: 1920 to 2055 K, and 3050 to 2770 K, from 1.15 to 1.35). Confidence: high.
- **CH*'s A-X bands (measured constants)**: Huber and Herzberg (NIST WebBook), CH's A2Delta and X2Pi. Vibration at 4600 K
  (Carinhana et al., J. Braz. Chem. Soc. 19, 1326, 2008). Its bands' strengths against each other are read off Nori's
  spectrum. Confidence: medium.
- **C2* against CH* (measured)**: Kojima, Ikeda and Nakajima, Combust. Flame 140, 34 (2005), methane and air, photons, at
  phi 0.9 to 1.5 (`data/flame.json` "c2_ch"), as Chandra Sekharan's thesis reprints it: the original not read.
  Confidence: medium.
- **CO2* against CH* (measured, at one mixture)**: what fits Nori's spectrum (PhD thesis, Georgia Tech, 2008, Fig. 3.5,
  over its detector's response, Fig. B.1) at 1.22: 2.1 by their sums over 418 to 442 nm; a diffusion flame's 0.4, and
  its C2* 0.4, from Giassi et al.'s (NASA NTRS 20160010264) local ratios, its camera's filter cutting past 518 nm.
  Confidence: medium; low for the diffusion flame.
- **Potassium's pairs (measured)**: Meyerriecks and Kosanke (Stage 82's source), Fig. 10 and Table 3: potassium nitrate,
  0.1 M, in a propane flame at about 1900 C. NIST's coefficients alone give its 404 nm pair 1/24,000 of its 766.5 nm
  line; the flame showed far more, for it takes its red line's light back. Their colour for both pairs, (0.676, 0.238),
  sets the share: 1/5,400. (Their text's 1/1700 is of the peaks' heights, not of their light.) Confidence: medium.
- **Copper monochloride's bands (measured)**: the same paper's Table 2, 29 bands from 412 to 552 nm, the strongest 436.
  Their colour as drawn is (0.156, 0.046) against its (0.156, 0.073): a faint continuum under them is left out.
  Confidence: high.
- **Its light beside the hydroxide's (measured, read off a figure)**: their Fig. 17, copper(II) chloride in water: its 436
  nm band a quarter (0.2 to 0.3) of the hydroxide's at 546, so 0.46 of its light in all. Its strength is not printed; taken
  as their copper nitrate's, 0.2 M, so 8 umol of chloride in a loop's drop (Stage 1222: 4 umol in a loop's 10 uL). In proportion to the chloride, the metal's light
  in all held. Confidence: low.
- **Calibrated**: each emitter's `scale`, so that its luminance is that of the emitter before it.

## A flame moves (Stage 314)

**Its frequency (measured, the gate).** A flame is drawn puffing at its bore's frequency, f = 1.5 / D^0.5 (Hz, D the
port's diameter in m; `flame.json` `field/puff_hz_sqrt_m`): B. M. Cetegen and T. A. Ahmed, Combust. Flame 93 (1993) 157,
the source Stage 313 already holds the solver's puffs to (its row above). The value is taken to a 64th of a hertz, so a
whole number of cycles fits the pass's 64 s phase. That gives 15 Hz for the Bunsen's 10 mm bore and 19.36 Hz for the
spirit burner's wick. One frequency for each burner, whatever its flow: the correlation's frequency depends on the bore
alone, so a turn of the valve never shifts the phase. The solver's own cycle (11.3 to 12.9 Hz, within 30 % of it) gives
the shape of a puff, resampled to one cycle. Confidence: medium (the correlation's scatter is some 20 %). Held by
`flame moves: a flame puffs where its first harmonics hold…` (its bore's frequency to a 64th of a hertz).

**What counts as a cycle (design).** (Stage 336) A rung is drawn puffing where its solved fluctuation's frequency is
within `field/cycle_near` (0.3) of its bore's, the correlation's: half again its scatter of some 20 %. Its cycle's
first three harmonics are what of the fluctuation repeats, however much of it that is; the rest, which does not, is not
drawn. A fluctuation far from the bore's frequency (the spirit burner's at a third of its rate, 44 Hz against 19) is
the solver's noise, drawn still. (Stage 314's rule, the first three harmonics holding 0.8 of the fluctuation, held
every Bunsen rung at 600 mL/min; at a laboratory burner's gas the lazy flame's puffs are less regular, its harmonics
holding 0.1 to 0.85, and that rule would have stilled it at most settings: the user chose the repeating part drawn.)
Held by `flame moves: a flame puffs where its first harmonics hold…`.

**What counts as a cycle, since Stage 488 (design).** The spirit burner's "noise" was the solver's step past its
viscosity's stable limit (TDD 488); stable, its tall flames cycle at 11 to 13 Hz, their first three harmonics holding
0.88 to 0.99 of their fluctuation, below the correlation's 19 Hz for a 6 mm wick (below the diameters it was measured
at). A rise is counted only after the light has dipped half its deviation under its mean (a strong second harmonic
read the nearly closed Bunsen at 21 Hz, twice its rate). The solver keeps a cycle wherever it finds one; a rung is drawn
puffing where its first three harmonics hold `field/cycle_held` (0.4) of its fluctuation or more, and each burner at
the mean of its puffing rungs' frequencies, to a 64th of a hertz (its bore's, the correlation's, where none puffs): the
Bunsen's within 30 % of the correlation. Held by `flame moves: a flame puffs where its first harmonics hold
`cycle_held` of its fluctuation, stands still where they do not, and each burner is drawn at the mean of its puffing
rungs' frequencies to a 64th of a hertz`.

## A Bunsen's gas (Stage 336)

**Its gas and its bore (measured: datasheets).** A laboratory Bunsen burner wide open, of natural gas: Karl Hecht's
lab burners 110 L/h at 1.20 and 1.25 kW (the second 155 mm high); Fisher's 13 mm opening burners 107.5 L/h; Marienfeld's
95 L/h (160 mm high); a DIN 30665 burner (analytics-shop) 1.53 kW. Read 2026-12-08 from the suppliers' pages (medicalexpo's
listings of Hecht's, fishersci, marienfeld-superior, analytics-shop). **Used**: 105 L/h (`flame.json`
`field/bunsen/gas_ml_min` 1750), the middle of 95 to 110, of methane through a 13 mm bore (`bore_mm`, Fisher's opening).
Methane stands in for natural gas (some nine tenths methane, its heat by volume about a tenth less): 105 L/h of
methane is 1.05 kW by its higher heating value, 890.6 kJ/mol. Gate: `measured: a Bunsen wide open burns a laboratory
burner's gas: ...` (105 L/h within 95 to 110; its heat 1.2 kW within 15 %). Confidence: good for a burner's rating; a
burner at the bench runs anywhere below it (SERC's efficiency activity estimates a classroom's at 10 mL/s, Stage 313's
600 mL/min).

**The lab's heat is a real burner's already (no change).** The kernel's Bunsen is a reservoir at 1927 C through
0.25 W/K: some 475 W into a cold vessel wide open, 0.45 of 1.05 kW. Old workshop tests put a Bunsen's heat into water
through a gauze at some 25 to 40 % (Engineering Association of NSW's proceedings, Sydney, an early twentieth century
paper; its scan garbled, so indicative only). The heat is left as it was; only the flame drawn is the stronger burner's.

**Where its gauze stands.** Tripods 150 to 220 mm high (Rapid's 150 mm, Fisherbrand's 210 mm, Eisco's 140 to 305 mm),
a Bunsen 155 to 160 mm (Hecht's, Marienfeld's): a gauze some 0 to 7 cm over the burner's top; the bench's at 5.5 cm.
Laboratory manuals set it at or near the inner cone's tip (UW-Madison's general chemistry, LibreTexts). Wide open, this
Bunsen's inner cone is some 5 cm high.

## Heat shimmer (Stage 319)

**Air's refractivity (measured: Edlén's formula).** Edlén, B. (1966), "The refractive index of air", Metrologia 2,
71-80: standard air (dry, 15 C, 101.325 kPa, 0.03 % CO2), (n - 1) 10^8 = 8342.13 + 2406030 / (130 - sigma^2) + 15997 /
(38.9 - sigma^2), sigma the vacuum wavenumber in inverse micrometres. Its form read 2026-12-09 from secondary sources
(SDSU's "Refractivity of air", the arXiv "Terrascope" paper); NIST's metrology toolbox lists it with Ciddor's (1996),
which supersedes it at the parts in 10^8 nothing here reads. **Used**: at 589.3 nm, n - 1 = 2.77134e-4 at 288.15 K
(`shimmer.json` `air`), as the density at the room's temperature (Gladstone and Dale's: n - 1 goes as the density; the
ideal gas's, at one atmosphere). PDG's dry air at 0 C, 1 atm, the Na D line, gives (n - 1) 10^6 = 289; Edlén's at 0 C
is 292.4, and the common 1.000293. Gate: `measured: dry air's refractivity is Edlen's standard air's ...` (the formula at
its own conditions within 1e-8; the density's share exact). Confidence: high; humidity and CO2 move it by parts in
10^6 of n, under a thousandth of the shimmer.

**The bend (derived).** A line of sight through gas of density rho has optical path more than vacuum's by
integral (n0 - 1) rho / rho_room ds, which is (n0 - 1) (L - C). Here C is the column of 1 - rho / rho_room: the flame's
field's hot channel (Stage 313's solver: rho from its Burke and Schumann temperature). The ray turns by its gradient
across the line, theta = -(n0 - 1) grad C. The wall seen moves by theta times its depth behind the flame. **Measured
here** (`test_shimmer.cpp`): a Bunsen wide open bends by some 0.2 px at 1x, about 1e-3 rad, in its flame's box (its
field's); over it its plume's bend falls with its contrast as it spreads (0.23 px at 4x just over its box, 0.09 at
27 cm). That is the order a schlieren picture of a small flame shows (1e-4 to some 1e-3 rad; not a fitted source).

**Buoyant plume (Stage 319)** (`data/plume.json`, `lab/plume.hpp`): what carries a flame's heat into the room, its
energy kept. For an ideal gas at the room's pressure, rho c_p (T - T_room) = rho_room c_p T_room delta (delta = 1 -
rho / rho_room), so a plume's heat flux through any height is rho_room c_p T_room times the integral of delta w over
it; the room's entrained air carries none, so it is the same at every height (held: `plume: its heat flux through
every height is its source's heat ...`, the check firing on a plume that is not). **Measured** (Heskestad's
correlations, as NIST TN 1889v1, CFAST's technical reference, gives them, eqs. 3.16 and 3.20 to 3.23; read 2026-12-09):
the centreline's speed u0 = 3.4 (g / (c_p rho T))^(1/3) Q_c^(1/3) (z - z0)^(-1/3) (`speed`); its temperature's 1/e
radius 0.14 sqrt(T0 / T) (z - z0) (`width`), its speed's some 1.1 times that (`ratio`); its virtual origin z0 = D (1.4
Q*^(2/5) - 1.02) (`origin_q`, `origin_bore`; Q* = Q / (rho c_p T sqrt(g D) D^2), Q all the source releases), some
7 cm over a 1 kW Bunsen's 13 mm bore; its centreline excess 9.1 (T / (g c_p^2 rho^2))^(1/3) Q_c^(2/3) (z - z0)^(-5/3)
(`excess`), at most 900 K (`most_k`, Heskestad's, CFAST's cap: nearer its source a fire's flame is its own). **Used**:
the speed and the widths as given, the centreline's deficit solved from the heat at each height, so the heat is
exact and the excess what the three give: within 5 % of Heskestad's 9.1 law at every height (`plume: Heskestad's
centreline excess ...`; 876 W at 30 cm, 162 K). Tamanini (2018, on extracting a fire's convective heat release from a
plume) finds Heskestad's profiles carry some 0.75 of the convective heat in their mean flux, the rest turbulent; here
the mean carries it all. The width with sqrt(T0 / T) (the non-Boussinesq form) keeps delta under 1 at every height.
Confidence: high for a fire's far field; the law's start near a small flame is an extrapolation, so it begins where
the flame's light ends or where its excess falls to 900 K, whichever is higher, and over the flame's box the solved
field's hot gas is blended into it.

**Its turbulence (measured, calibrated).** A round plume's centreline temperature fluctuation, its rms 0.38 of its
mean excess (`turbulence.intensity`; George, Alpert and Tamanini 1977, as Shabbir and George 1994, NASA TM 105955,
report it). Its eddies' integral scale some 0.16 of its temperature's 1/e radius (`turbulence.eddy`; Papantoniou and
List 1989, J. Fluid Mech. 209, 151, table 4: some 10 % of the large scale, 0.10 to 0.21 of a Gaussian half width; the
middle taken). A line of sight across it averages over its eddies: its column's fluctuation is the intensity times
sqrt(2 Lambda sqrt(pi / 2) / (pi b)), 0.136 of its mean's; its eddies some 1.25 cycles a radius, passing at its
centreline's speed. Held: `plume: a line of sight's share of its turbulence ...`. Its waves are whole hertz, 2 to 90,
each its share of von Kármán's spectrum (its variance in a band of log frequency x / (1 + x^2)^(5/6), its most where the
eddies pass; a slower wave a wider eddy, by Taylor's hypothesis): the spectrum's form standard, its waves design. It
begins where the flame's light ends, as over its box within it. It does not sway: the room's air is taken still (the user, 2026-12-09: a room's
airflow is another matter).

**Where it is drawn (design).** While it bends a line of sight by more than `least_rad` = 1e-5 rad, its turbulence's
peaks (2.5 of its rms) included: at the screen's most zoom (16x) a twentieth of a pixel past the wall's depth, so no
zoom shows where it ends. The angle is the same at every zoom; a Bunsen wide open is drawn some 2.3 m up, a spirit
burner some 0.8 m, its bend there a hundredth of a pixel at 1x.

**A Bunsen's heat (Stage 319)** (`shimmer.json` `bunsen`). **Measured**: methane's enthalpy of formation, -74.87
kJ/mol (NIST Chemistry WebBook, Chase 1998); with the table's carbon dioxide and steam its lower heating value is 802.3
kJ/mol (held: `measured: a Bunsen's heat is its gas burnt ...`). The burner's gas at its valve (Stage 313's stream)
burnt so gives some 950 W wide open, a laboratory Bunsen's kilowatt. **Calibrated**: its light's share, the radiant
fraction: 0.12 with no primary air (a methane diffusion flame's 0.10 to 0.14, NIST TN 1926), 0.045 wide open (premixed
methane-air 2.7 to 6 %, Ranganathan 2018, WPI's thesis on premixed flames), between them as its air's share. Low to
medium confidence: neither was measured on a Bunsen. What a vessel over it takes (the kernel's flows from its flame's
cell into the vessel) is not in its plume; a spirit burner's heat, its light (0.22, NIST TN 2082's ethanol 0.19 to
0.21) and its plume are the kernel's own.

**The bench's depth (design, within a standard).** EN 13150:2020 (workbenches for laboratories in educational
institutions) gives a clear work surface depth of 600 to 900 mm. **Used**: 750 mm (the user's, 2026-12-09), the placed
layer in its middle: the wall 37.5 cm behind the bench's plane (`Ui::Impl::BENCH_DEPTH_CM`).

## A vessel's outside (Stage 380)

**Its sides' boundary layer (measured: Squire's integral solution, as Eckert and Holman give it).** A vertical wall in
still air at a temperature other than the room's grows a laminar boundary layer, its excess (1 - y / delta)^2 across it,
delta / x = 3.93 Pr^(-1/2) (0.952 + Pr)^(1/4) Gr_x^(-1/4) (`shimmer.json` `layer`: `thickness`, `pr_offset`; Gr_x = g
beta dT x^3 / nu^2, beta 1 / T_room for an ideal gas, air's properties at the film's temperature from the walls'
own table, Lienhard's A.6). Its form (the half power of Pr, the quarter powers of 0.952 + Pr and of Gr) read 2026-12-09
from a University of Glasgow thesis's integral analysis (core.ac.uk) and IIETA's review of Squire's method; its
coefficient 3.93 is Holman's (Heat Transfer, the integral analysis of free convection on a vertical plate), not read here
from Squire (1938) himself. **Used**: the layer's thickness at each height (`shimmer::layer_m`), its density deficit at
the wall 1 - T_room / T_wall, its column across a line of sight past a vessel's side (16/15) sqrt(2 r delta) delta_w
(1 - s / delta)^(5/2) (the thin layer on a radius r; derived). **Gate**: `measured: a vessel's sides' boundary layer
...` holds the heat its wall gradient (2 k dT / delta) passes, averaged over a wall 4 to 20 cm tall at -15 to +80 K, to
Churchill and Chu's laminar correlation (Lienhard eq. 8.13a, the walls' own `walls::into_air`) within 9 %: the
integral solution's known error against the exact similarity solution and the measurements. Confidence: medium (its
coefficient's source a textbook's; the gate holds it to measured heat).

**What its plume carries (derived from the kernel).** Each ring's loss to the room is the kernel's (Stage 53:
convection by Churchill and Chu on its sides, Kadambi and Drake or Raithby and Hollands under its floor, and
radiation, in parallel through half its glass); the convective share at its own temperature (each film's coefficient
over its and radiation's) is the heat its outside gives the room's air. Its plume is `lab/plume.hpp`'s on that heat,
rising from its top as wide as its top (sinking from its floor as wide as its foot, a cold vessel's). Held: `shimmer: a
warm vessel's plume carries the heat its outside gives the air ...` (read back from what it bends within 3 %), and in
the game a beaker over a Bunsen's sides to the walls' law at their mean temperature within a tenth.

## A mouth's gas (Stage 706)

A gas leaving an open vessel's mouth bends the light that passes through it by its own index, as a flame's hot gas does
by its heat's (GAME_SPEC §12.5). Each gas's molar refractivity, (n - 1) times its molar volume, is the same at any
temperature and pressure (Gladstone and Dale's), so one number a gas serves every room.

| Gas | n - 1 at 0 C, 1 atm, 589.3 nm | Source |
|---|---|---|
| nitrogen, oxygen, hydrogen, methane | 298, 271, 132, 444 (x 1e-6) | Particle Data Group 2023, from Kaye and Laby 2.5.7 |
| carbon dioxide | 449e-6 | Bideau-Mehu et al. 1973, Opt. Commun. 9, 432 (its dispersion formula at 589.3 nm) |
| ammonia | 376.6e-6 | C. and M. Cuthbertson 1914, Phil. Trans. R. Soc. A 213, 1 |
| steam, ethanol, acetone, cyclohexane, propane, butane, methanol, 2-propanol | from the static polarizability | NIST CCCBDB's experimental polarizabilities (Olney et al. 1997; Gussoni et al. 1998; Gray and Gubbins 1984; the CRC Handbook) |

- A polarizability gives n - 1 = 2 pi N alpha (Lorentz and Lorenz's, a dilute gas): a static polarizability is a few per
  cent under the index at 589 nm (carbon dioxide's 6 % under its measured index).
- Mercury's, dodecane's and iodine's vapours have neither here: they bend light as the room's air does, mole for mole
  (GAME_SPEC §20). Iodine's is drawn by its colour already.
- The room's air from its gases' indices (nitrogen's, oxygen's, argon taken as air) is Edlen's standard air's within 1 %
  (the gate's test).
- A heavy gas over a vessel's rim runs down its sides as a laminar layer of its weight: Squire's thickness (Stage 380) and
  Eckert's air speed across it, u_x = 5.17 nu (0.952 + Pr)^(-1/2) Gr_x^(1/2) / x (Holman), which with that thickness
  carries up exactly the heat its wall gives (the gate's test, within 1 %).
- A still room's draughts, 5 cm/s (design): a gas whose weight would move it slower is drawn the less, none at none.
- (Stage 721) A heavy gas that lands on the bench spreads over it as a gravity current: Britter (1979), Atmos. Environ. 13,
  1241: a steady source's front at r = (0.84 +- 0.06) (g' Q)^(1/4) t^(3/4), Q its volume flux. **Abstract only**: read
  from the abstract as a search's snippet gives it (scilit's listing); the full text is not read (its publisher's pages
  refuse automated readers). To confirm from the paper or a second source: roadmap T-PLUME-4. The layer's front moves at Fr (g' h)^(1/2), h its depth, Fr = (3/4) 0.84^2 pi^(1/2) = 0.94 so that a steady
  source gives Britter's radius (the gate's test, within 3 %). Once its front is slower than the room's draughts, they
  mix it into the room's air at their speed over its radius (design, with the draughts' 5 cm/s).

## A flame under a floor (Stage 320)

**A cold floor's quench layer (calibrated).** No flame lives within a little of a cold wall: the wall takes its heat
and its radicals. The floor's dark layer is half of methane in air's quenching distance, the gap between two parallel
walls a flame cannot pass: 1.9 mm at phi 1, 1 atm, 20 C (`flame.json` `field/quench_mm`; NPTEL course 101104014's
table of quench distances, read 2026-12-08: a secondary figure, the table's own source not named). Half of it, about
0.95 mm, is one wall's share of the gap two walls quench. A flame meeting a wall head-on comes nearer, about 0.2 mm (KIT's
measurements of head-on wall quenching), and a flame running along the wall stays farther off, so the value
lies between the two. Its use: the mantle's, the soot's and the inner cone's light fade to nothing across it
(the hot gas does not). Confidence: low (a secondary figure, halved by reasoning, not measured at a floor). Held by
`flame: no flame lives at a cold floor: its light fades to nothing within half of methane in air's quenching distance of it`.

**The floor ladder (design; retired, Stage 648).** A floored domain 16 bore radii wide (`field/floor_across`: what
spreads along the floor leaves at its side), each Bunsen rung solved again at shares of its free box's height (0.85,
0.65, 0.45, 0.25). Retired by Stage 648: nothing on the bench stood at another gap than the tripod's ("What a flame
meets on the bench (Stage 648)").

## What a flame meets on the bench (Stage 648)

GAME_SPEC §12.5, "What a flame meets". Read 2026-12-21.

**The bench's gap (design).** A vessel over a burner stands on a tripod's gauze, the burner drawn 64 px under its
bottom (its mouth there) and a spirit burner's wick 4 px under its top, at 11.75 px a centimetre: 54.45 mm over a gas
burner's mouth, 51.05 mm over a spirit burner's wick, to the screen's 20th of a millimetre
(`field/{bunsen,cartridge,meker,spirit,spirit_methanol,spirit_isopropanol}/bench_gap_mm`). A laboratory sets a gauze
some 5 to 8 cm over a Bunsen's top. Held by `flame: a vessel set over each burner on the bench stands at its kind's bench
gap, and the flame under it is the one solved there`.

**What stands there (design).** On the gauze, whatever the vessel, a 250 mL beaker's bottom, 70 mm across (ISO 3819,
`glassware.json`); in the pipeclay triangle the crucible's base, 30 mm across (`glassware.json`'s CoorsTek 66136)
(`field/bench/gauze/bottom_mm`, `field/bench/crucible/bottom_mm`). The solver's domain under it is open at its top 60 mm
over the bottom (`field/bench/above_mm`; at least `over`, 6 bore radii; at most its free box's top), and a crucible's 8
bore radii past its side (`field/bench/side`). Held by `flame: what stands over a burner on the bench is a 250 mL beaker on its gauze and the crucible, each solved as the glassware draws it` and `flame: under what stands over it on the bench a
flame spreads under its bottom, curls up a crucible's sides and is held under a gauze beside a beaker`. How far a free
flame's tip passes the gap before it takes all of what is solved there (`field/bench/tip_mm`, 10 mm, design) is by
measure: `docs/TDD_648_WHAT_A_FLAME_MEETS.md`, "The ease".

**A laboratory wire gauze (measured).** Plain iron wire gauze for laboratory heating, "24 SWG/10 Mesh", 4, 5 and 6 inch
squares (United Scientific's, as Fisher Scientific lists it, product S12870, read through a search's summary
2026-12-21: its page refuses automated readers): a pitch of 2.54 mm and a wire of 0.022 in, 0.559 mm (the standard wire
gauge's table) (`field/bench/wire_gauze/{mesh_mm,wire_mm}`).

**A woven screen's pressure loss (measured).** F. Azizi, "On the pressure drop of fluids through woven screen meshes",
Chemical Engineering Science 207 (2019) 464-478 (the author's university repository,
https://scholarworks.aub.edu.lb/items/b508e6d1-1a9e-45f7-9699-6f86ba12b855, read 2026-12-21), eq. 1-5 and 12: a single
screen takes K = Δp / (½ ρ U0²) = G2(a) F2(Re), G2 = (1 − a²) / a², a = ((M − b) / M)² its open area seen straight on (M
its pitch, b its wire), F2 = 10.76 Re^−0.8213 + 0.4537, Re = ρ U0 b / μ at the speed coming to it (U0, not the speed
through its openings), fitted to 957 points of 60 screens (open areas 0.21 to 0.84, Re 2 to 14,000; most within 30 %),
among them Schubauer et al.'s (NACA TN 2001, 1950) and Pinker and Herbert's (1967) (`field/bench/wire_gauze/law`: A, P,
B). The other forms it lists at slow flow lie near it: Groth and Johansson's 0.4 + 8.4 Re^−0.8 within 30 % of it from Re 2
to 50, Wakeland and Keolian's 0.4 + 11.5 / Re within 30 % at a flame's own (Re 2 to 6) and some 40 % under it at Re 20
to 50; Kurian and Fransson's, twice it at Re 3. A flame's gas
through a laboratory gauze at 1 m/s (ν 2 × 10⁻⁴ m²/s, Re 2.8): K 8.65. Under Re 2 (gas slower than some 0.7 m/s) it
is the fit carried past its data, its 1/Re term keeping it a viscous loss. Confidence: medium (the fit's 30 %; a gauze's
wire kinked by its weave as the paper's were). Held by `measured: a wire gauze takes the pressure Azizi's fit gives, at
its data's ends and a laboratory gauze's flow`.

## A liquid's end in glass (Stage 100)

GAME_SPEC §6, Tubes ("A liquid's end pulls"). Read 2026-11-30.

**Mercury's angle of contact with glass (measured).** A. M. Schwartz and A. H. Ellison, "The effect of surface
contamination on contact angles and surface potentials", NASA CR-54708 (Harris Research Laboratories, contract NAS
3-7104, 13 January 1966; https://ntrs.nasa.gov/api/citations/19660012439/downloads/19660012439.pdf, a scan: its Table
XI read from the page's picture). Task 3: "The contact angle of mercury on six different materials was measured as a
function of temperature over the range 25-150 C ... chemical glass (Corning No. 7740), fused quartz ..."; triple
distilled mercury, a sessile drop seen through a goniometer, in dry nitrogen, on polished surfaces. Table XI, glass,
degrees at 25, 50, 75, 100, 125 and 150 C:

| | 25 | 50 | 75 | 100 | 125 | 150 |
|---|---|---|---|---|---|---|
| maximum advancing | 147 | 147 | 152 | 156 | 154 | 159 |
| equilibrium advancing | 133 | 132 | 132 | 136 | 139 | 140 |
| equilibrium receding | 134 | 130 | 131 | 137 | 137 | 140 |
| minimum receding | 122 | 112 | 120 | 125 | 126 | 125 |

"the equilibrium advancing and equilibrium receding angles are the same and also just about at the arithmetic mean
of the maximum advancing and minimum receding angles"; the angle after a drop is added to or taken from falls or
rises to its equilibrium "usually within 10-30 seconds". **Used**: the equilibrium angle at 25 C, **133.5°** (the
mean of 133 and 134), `data/liquids.json`'s `contact_glass_deg`, at every temperature. Not modelled: its hysteresis
(147° advancing, 122° receding) and its rise with temperature (6.5° to 150 C). Corning 7740 is a borosilicate glass
3.3, the bench's. (Young's 1805 "about 140°" and Batchelor's textbook's 127° lie about it.) Gate: `capillary: a
liquid's pull along glass ...` (the cosine, -0.6884) and `capillary: mercury stands lower in a glass tube ...`.
Confidence: good for clean mercury on clean borosilicate glass.

**Water's capillary constant (measured).** T. W. Richards and E. K. Carver, "A critical study of the capillary rise
method of determining surface tension, with data for water, benzene, toluene, chloroform, carbon tetrachloride,
ether and dimethyl aniline", J. Am. Chem. Soc. 43 (1921) 827 (https://zenodo.org/record/1509651/files/article.pdf, a
scan's text): water at 20 C, capillary constant `a²` = **14.877 mm²** ("Our value given above may be accurate to
within 0.05%"; the earlier Harvard result, corrected by Rayleigh's formula, 14.878), surface tension 72.73 dynes/cm in
air and 72.75 in vacuo (Harkins and Brown's 72.80, Domke's 72.72, Volkmann's 72.80), density 0.99823. `a² = r (h +
r / 3)`: the rise of a flat surface holding the meniscus's own liquid is `a² / r`. The method's premise is that the
liquid wets the clean glass, its angle of contact nought: **water's angle is nought here** (and that of every liquid
with none given: the alcohols and the oils wet glass; Schwartz and Ellison found absolute ethanol's receding angle
nought even on contaminated metals). Glass not clean has 25 to 29° (Batchelor); not modelled. Gate: `capillary:
water climbs a clean glass tube to Jurin's height ...`: at 20 C the model's rise times the tube's radius, 14.86
mm² (its own `2 σ / (ρ g)` with IAPWS's 72.74 mN/m and g = 9.80665), is the measured 14.877 within 0.2 % (the
measurement is with the air's weight, 0.12 %, and Cambridge's g, 980.4). Confidence: high for water in a clean
tube under a capillary length across.

**Borosilicate glass's expansion (a maker's sheet of a standard's value).** SCHOTT, "DURAN Technical Data" (Business
Segment Tubing, 01/2006; https://psec.uchicago.edu/glass/schott_DURAN_datasheet.pdf, its one page read as a picture):
"Borosilicate glass 3.3 acc. to ISO 3585"; "Coefficient of mean linear thermal expansion α (20 °C; 300 °C) acc. to
ISO 7991 ... 3.3 × 10⁻⁶ K⁻¹"; density at 25 °C 2.23 g/cm³; thermal conductivity at 90 °C 1.2 W/(m K). ISO 3585:1991,
"Borosilicate glass 3.3: Properties" (its foreword and introduction read at standards.iteh.ai: "Where nominal
properties are given, they relate, unless otherwise specified, to the range of temperatures between 20 °C and 300
°C"); the value itself is read from SCHOTT's sheet, which names the standard. Read 2026-11-30. **Used**: a
thermometer's glass (GAME_SPEC §13; a thermometer's alone, the user's decision of 2026-11-28): a length grows 3.3 ×
10⁻⁶ of itself a kelvin, a volume three times that, 9.9 × 10⁻⁶, reckoned from 20 °C, the same at every temperature
(the sheet's is a mean over 20 to 300 °C: the glass's own bend is not in it, and a thermometer's scale between its
two fixed points has the mercury's bend alone); its conductivity, 1.2 W/(m K), for the heat through a thermometer's
stem. Gate: `thermometer: its glass grows with it ...` (`native/tests/test_thermometer.cpp`): the bulb's volume at
0, 50 and 100 °C is `V₂₀ (1 + 9.9 × 10⁻⁶ (t − 20))`, and the thread shows the mercury's expansion less that.
Confidence: high for the mean (a standard's nominal value); the bend between is not modelled.

## Magnesium burned (Stage 111)

Magnesium ribbon burned in a porcelain crucible (experiment 9) and a metal lump's specific heat (experiment 21). Read
2026-11-30; the fits in `tools/mg_fit.py`'s arithmetic, written out here. Gates in `native/tests/test_magnesium.cpp`
and `native/tests/game/test_crucible_lab.cpp`.

**Magnesium oxide and nitride (measured).** MgO: CODATA's formation, −601.60 ± 0.30 kJ/mol, and entropy, 26.95 J/mol K
(Cox, Wagman and Medvedev, *CODATA Key Values for Thermodynamics*, 1989, as the NIST WebBook quotes them); its Cp at
298.15 K, 37.02 J/mol K, from NIST-JANAF's Shomate fit (Chase 1998, 4th ed.). Mg3N2: NIST-JANAF's, −461.08 kJ/mol, 87.86,
104.53 (its table last reviewed in 1960). Densities: periclase's X-ray density, 3.585 g/cm³, from Hazen 1976's lattice
parameter (a = 4.211 Å, Z 4; Am. Mineral. 61, 266, via the AMCSD); the nitride's 2.71 (the CRC Handbook's, as
Sigma-Aldrich lists it). Held by `measured: magnesium oxide and nitride are NIST-JANAF's and CODATA's, ...`.

**Aluminium and lead (measured).** The CRC Handbook (84th ed., 2003) heat capacities at 25 C, Al 24.20 and Pb 26.65 J/mol K
(0.8969 and 0.1286 J/g K; lead's sources spread 0.8 %), its densities 2.70 and 11.34 g/cm³; CODATA's entropies, 28.30
and 64.80 J/mol K. The heat capacities are held constant (GAME_SPEC §4.1): over 25 to 100 C, the range the experiment's
lump cools through, the Shomate fits' means are 1 to 3 % higher (aluminium 0.9220 J/g K). Held by the same test. Their
optical constants (measured): aluminium McPeak et al. 2015 (ACS Photonics 2, 326; a point every 5 nm, a template-stripped
film), lead Mathewson and Myers 1971 (Phys. Scr. 4, 291; an optical measurement at 298 K), as refractiveindex.info gives
them; Werner et al. 2009's lead (from electron energy loss) would make it as bright as silver, 0.92 at 550 nm, against
Mathewson and Myers' 0.66. Held by `measured: aluminium and lead reflect their measured n + k by Fresnel`.

**Porcelain.** CoorsTek's *Ceramic Material Properties* chart (2017), its porcelain: 2.40 g/cm³ (ASTM C20), 5.0 W/m K
(ASTM C408) (measured, the maker's). Its heat capacity (calibrated): none read for porcelain (unsourced tables give 0.6 to
1.07 J/g K); CoorsTek's mullite's, 950 J/kg K at 100 C (ASTM E1269), taken per mole of mullite, Al6Si2O13. Its emittance
(calibrated): glazed porcelain's 0.92 at 20 C, as the infrared thermometry tables give it (Mikron, Calex, Fluke, Omega;
none names a measurement; McAdams, *Heat Transmission*, Table A-23, has the same 0.92 at 22 C), falling over 260 to 540 C to
0.74 as Lienhard's Pyrex does, and held above (Stage 1839; a stand-in: porcelain's skin is a glaze, and no measurement of it hot
was found; a total emittance of glazed porcelain at 300 to 900 C would replace it. A silicate glaze is black in the far infrared
and less so in the near, where a hot wall radiates). For scale, McAdams' alumina-silica refractories, unglazed, 1010 to 1566 C: 0.61 to 0.43, with iron 0.78 to 0.68 (read
in a scan's text, its table's page not seen). The crucible (measured, a maker's listing): CoorsTek's 66136,
30 mL, 50 mm across its top, 31 mm high; its base, wall and corner design (none read). Held by `measured: a porcelain
crucible is CoorsTek's 66136, ...`.

**Magnesium's oxidation (measured, calibrated).** Ea 148 kJ/mol: Nie, Schoenitz and Dreizin 2016 (J. Phys. Chem. C 120,
974; powder in O2, 350 to 650 C, isoconversional; the abstract and Moser et al.'s summary read). Reported values run
130 to 234 kJ/mol by sample and method (Moser et al. 2018, MHMT'18 paper CSP 101: synthetic air, 130 and 166; Yuan et al.
2013: 234 in O2 and N2). The prefactor, 1.018e6 mol/m² s at 1 bar of oxygen, calibrated to Wu et al. 2022 (Corros. Sci.
195, Table 3; full text read): pure bulk magnesium at 500 C in air gains Δm = 9.43e-3 t^2.06 mg/cm² (t in h), not
protective, accelerating; the law is linear in time, so its rate is their mean over 22 h, 5.49 mg/cm² of oxygen (held:
5.47). Held by `measured: magnesium oxidises in air at 500 C as Wu et al.'s bulk magnesium gained, ...`. First order in
oxygen's partial pressure (design). Its burning is the law's own: heated in a crucible it runs away where its heat
outruns the crucible's losses, and burns as fast as air reaches it (Coffin, NACA TN 3332, 1954: a ribbon of 0.15 x 3.1
mm, 7.4 mg/cm, burns in still air at some 0.9 cm/s, a reading of his figure; in open air 82 % of it leaves as smoke).

**Its nitride (calibrated, the user's choice).** No measured rate for a ribbon in air: nitridation's Ea is reported from
72 to 290 kJ/mol (Yuan et al. 2013), its rate linear below 500 C (Dupré and Streiff 1970); powder oxidised in synthetic
air gave pure MgO by XRD (Moser et al.); teachers who tested the crucible's product found none (Allman 2012, Chem 13
News; Jansen 2021, ChemEd X). The user chose (2026-11-30) that it form where the oxygen runs out: oxidation's Ea and a
thousandth of its prefactor, so in air the oxide wins (0.2 % nitride in an open crucible at 700 C) and only a crucible
starved of oxygen makes it. Hot nitride burns in air to the oxide (design: oxidation's law; none read), so the nitride
a flare makes is gone once air returns to the hot crucible. Water turns it to the hydroxide (design: Ea 50 kJ/mol, 10 um
grains gone in some two minutes at 70 C; Heyns et al. 1998 found it diffusion-controlled, no rate read). Held by
`crucible: over a burner its lid on, ...`.

**The hydroxide's dehydroxylation (calibrated).** First order, fitted by Kissinger's method to Trittschack, Grobéty and
Brodard 2014's DTG peaks (Phys. Chem. Minerals 41, 197, Table 2; brucite under N2 at 1, 2, 4, 8, 12, 16, 32 K/min,
peaks 340.2 to 418.8 C): Ea 145.5 kJ/mol (Butt et al. 1996 measured 146 isothermally; their Friedman analysis 160 to 110),
A 2.014e9 /s; every peak within 2 K. Held by `measured: magnesium hydroxide's dehydroxylation peaks where Trittschack et
al.'s DTG did ...`.

**Design.** The ribbon as 3900 grains: spheres three times its 0.15 mm thickness have its area per volume (0.25 g of it,
some 34 cm, 21 cm²); an oxide's or a nitride's powder of 10 um grains; the crucible's lid a stopper resting on its rim
with a gap (a 10 mm bore, 3 mm long: its exchange in series), its weight its hold.

## Buoyant exchange (Stage 111)

A vessel whose gas is lighter than the room's air (hotter, or richer in steam) exchanges it through its mouth by
buoyancy as well as by diffusion (Stage 50: "not modelled: convection"): Epstein 1988 (J. Heat Transfer 110, 885; not
read, paywalled), as Cooper (NIST, NISTIR 5384, Eqs. 16 and 51) and Heiselberg 2009 (3rd Int. Workshop on Natural
Ventilation; full text read) quote it: Q = Fr D² (g D Δρ / ρ̄)^½ each way, ρ̄ the two densities' mean (Cooper:
Δρ/ρ̄ = ΔT/T̄ for one gas), Fr Epstein's whole-range fit over the opening's depth over its width, 0.055 for a thin rim,
0.095 at its peak near L/D 0.6 (Li 2007, as read). Measured: Heiselberg's full-scale air, Fr about 0.050 at 0.035 ≤ L/D ≤
0.115; Conover et al. 1995 0.035 to 0.047. Confidence: secondary for the constant; weak at a crucible's density ratio
(4: every measurement had Δρ/ρ̄ ≤ 0.2) and its Grashof number (some 1e6, under Cooper's 2e7 for the turbulent regime).
A stopper's bore or a lid's gap: the smaller of the two openings' flows. While a net flow leaves through it (a boiling
vessel's steam), Cooper's combined model (NISTIR 5384, read in full; CFAST's ceiling vent, NIST TN 1889v1 Eq. 4.10):
the exchange falls linearly with the pressure the net flow takes, to nothing at flooding, dP_flood = C_s² g Δρ D⁵ /
(2 A²), C_s 0.754 for a round vent; the net flow an orifice's (the game's C_D 0.61) at that pressure, so what is left is
1 − (V / V_flood)², V_flood = C_D C_s (g Δρ D⁵ / ρ_below)^½: a flask boiled hard purges its air. Held by `measured: a hot
vessel's mouth exchanges its gas by buoyancy at Epstein's Froude number, ...`.

## Salts in water-ethanol (Stage 130)

A salt in a solvent of water and other liquids: its molality per kg of the liquids that dissolve (each liquid's moles
weighted by its molar mass over water's), each ion's Born term at the mixture's dielectric constant, z² e² N_A / (8π ε0
R T r) (1/ε − 1/ε_w) in ln γ (T held at 25 C, as A_phi; Debye-Hückel's A held at water's: scaling it by ε^-3/2
over-corrected every salt measured), and each liquid's share of it by Gibbs-Duhem (the exact derivative of ε by its
amount). Pitzer's β are water's, held in the mixture (none read).

- **The mixture's dielectric constant**, 20 C: Mohsen-Nia and Amiri 2013 (J. Chem. Thermodyn. 57, 67; the ThermoML
  record read, "ethanol + water, Relative permittivity at zero frequency", 293.15 K, 91.3 kPa): x(ethanol) 0, 0.05, 0.1,
  0.2 ... 0.9, 0.95, 0.98, 1: 79.99, 74.7, 69.4, 59.98, 52.2, 46.1, 41.1, 37.01, 33.5, 30.36, 27.55, 26.28, 25.53,
  25.02, read straight between its rows; water's 79.99 and ethanol's 25.02 its ends (Malmberg and Maryott 1956 give
  water 80.10 at 20 C; NBS Circular 514 ethanol 25.07 at 20 C). (Stage 1452) Water has two by design: the mixture's 79.99 (`data/liquids.json`) is this series' own end, so a mixture's runs to pure water with no step; the solvent's by temperature (`data/solutions.json`, Malmberg and Maryott, 80.10 at 20 C) is the ions' atmosphere's. They are held together, the first to the series' row exactly and within half a percent of the second (`liquids: water's dielectric constant in a mixture is the ethanol series' own end, and within half a percent of its table by temperature at 20 C`). At other temperatures the same (Åkerlöf 1932, which
  has them, not read: paywalled). Primary.
- **Acetone's**: 20.7 at 25 C, Engineering ToolBox's table (a secondary compilation; the CRC Handbook's not read).
  Weak. A mixture without a measured pair table takes its liquids' mole-fraction mean (a model choice; no salt in
  water-acetone is gated).
- **Three liquids** (Stage 1135): Kohler's rule [@kohler1960ternary], read second-hand (Djordjević et al. 2013, J. Serb.
  Chem. Soc. 78, 1079, eq. 15 [@djordjevic2013ternary]): a mixture's excess is each pair's at the pair's own fractions
  times the square of the pair's share, summed. A model choice for a dielectric constant, no number of its own: the same
  review reports it tried on permittivities (Sastry et al., organic liquids, none with water) and off by far more than the
  measurements' own uncertainty. No measured mixture of water, ethanol and a third liquid was found that could be read
  (Sorby et al. 1963 has glycerin's and propylene glycol's): **ungated** but for its ends, two liquids alone.
- **Born radii**: Marcus 1991 (J. Chem. Soc. Faraday Trans. 87, 2995, Table 1, read in full: his radius of each ion in
  water, Shannon's six-coordinate radii for most cations, thermochemical radii for anions; H3O+ Marcus 2012's;
  CoCl4 2- Roobottom et al. 1999's as Simoes et al. 2017 quote it). No measured single-ion transfer energies were read
  (Kalidas, Hefter and Marcus 2000: paywalled). Born with Marcus's radii leaves the chlorides 1.7 to 2.0 under
  saturation at 90 % ethanol, so the radii of the ions of each salt measured in water-ethanol are fitted to it (each
  salt's residual; calibrated): Na+ 0.78 Å and K+ 0.70 to Galleguillos et al.'s chlorides, Cu2+ 1.30 and SO4 2- 2.30 to
  Urrejola et al.'s copper sulfate. An ion of a salt not measured (alum's Al3+, the ammine) has Marcus's radius: Born
  alone, the model's prediction.
- **Solubilities, the gates**: Galleguillos, Taboada and Graber 2003 (J. Chem. Eng. Data 48, 405; ThermoML record read:
  the saturated solutions' ethanol and salt mass fractions on the whole solution) for NaCl and KCl at 25 C to 90 %
  ethanol, Pinho and Macedo 2005 agreeing for KCl; Urrejola, Sanchez and Hervello 2011 (J. Chem. Eng. Data 56, 2687;
  ThermoML: mol per kg of the mixed solvent against its salt-free ethanol mass fraction) for copper sulfate's
  pentahydrate at 25 C to 20 %. Primary. Every point within 0.25 in its saturation index (copper sulfate within 0.1)
  but NaCl's last, at 88 % ethanol (+0.38): from 80 % it falls 1.5-fold where KCl's falls 4.6-fold, and the same
  paper's 40 C series reads 0.0020 at 90 % against this 0.0053 at 25 C (a salt more soluble when warm): a doubtful
  point, held within 0.45. Held by `measured: sodium and potassium chloride saturate water-ethanol at Galleguillos et
  al.'s solubilities ...`, `measured: copper sulfate's pentahydrate saturates water-ethanol at Urrejola et al.'s
  solubilities ...` and `measured: the mixture's dielectric constant, read back from a trace ion's Born term, is
  Mohsen-Nia and Amiri's at their rows`.
- **Copper sulfate in strong ethanol** (Stage 773, the wash of a crop): R. A. Kiper's handbook (chemister.ru, copper(II)
  sulfate pentahydrate, read), from A. M. Comey and D. A. Hahn, *A Dictionary of Chemical Solubilities: Inorganic*, 2nd
  ed., Macmillan 1921, 962-967 (not read): 0.25 g of CuSO4.5H2O in 100 g of 40 % ethanol at 20 C, 1.1 g in 100 g of
  absolute ethanol at 3 C; the anhydrous salt insoluble in absolute ethanol (the same handbook's copper(II) sulfate).
  Secondary and old, and the absolute ethanol's point above the 40 %'s: doubtful. Past Urrejola et al.'s 20 % the model
  is its own (no radius fitted to these): held within 0.25 in its saturation index at 40 % (0.13), and at absolute ethanol
  one way only, no more soluble than the point (the model's saturation index there 1.85: some 70 times less soluble, as
  the anhydrous salt's "insoluble" says). Held by `measured: copper sulfate's pentahydrate dissolves hardly at all in
  strong ethanol ...`.

## Alum and the copper-ammonia salt (Stage 130)

- **Potassium alum**, KAl(SO₄)₂·12H₂O(cr): NBS 1982 (Wagman et al., J. Phys. Chem. Ref. Data 11, Suppl. 2, Table 100,
  p. 2-344, read from the page image): ΔfH° −6061.8 kJ/mol, S° 687.4, Cp 651.03 J/(mol K). Density 1.751 g/cm³ from
  its cubic cell (COD 2102035, Nyburg et al. 2000: a = 12.164 Å, Z = 4, 296 K; Temmel et al. use 1750). Primary.
- **Its solubility**: Seidell 1919, p. 30 (Mulder, Locke, Berkeley and Marino's curve; Linke 1958 p. 222 the same):
  3.0, 4.0, 5.9, 7.23, 8.39, 11.70, 17.00, 24.75, 40.0, 71.0, 109.0 g of KAl(SO₄)₂ in 100 g of water at 0, 10, 20,
  25, 30, 40, 50, 60, 70, 80, 90 C. No Al³⁺–SO₄²⁻ Pitzer pair was read (Pitzer and Mayorga 1973 list no 3:2 salt;
  Reardon 1988 not reached), so the pair is **calibrated** on this curve with NBS's thermodynamics: β0 0.2949, β1
  9.631, Cφ −0.0452 (2:2's α 1.4 and 12, β2 nought), every point within 0.09 in the saturation index from 0 to 90 C.
  **Since Stage 321** (the mixing terms: the alum's K⁺ and Al³⁺ mix unsymmetrically, E-θ(1,3), which read −0.10 at 0 C
  to −0.58 at 90 C) fitted again on the same curve (Gauss–Newton on the eleven points): β0 0.3445, β1 10.57, Cφ −0.0465,
  every point within 0.07 (+0.038 at 0 C, +0.070 at 80, −0.037 at 90).
  **Since Stage 341** (the activities' change with temperature: K⁺–SO₄²⁻'s, A_φ's) the 25 °C values alone leave 0.19 at
  80 C; the pair is given a constant heat of its own, A1 for β0 and β1 (no measured one read), and fitted on the same
  curve: β0 0.3014, β1 10.74, Cφ −0.03073, A1 −482.5 and −3545, every point within 0.071 (−0.071 at 70 C, +0.056 at 80).
- **Its growth**: Temmel, Eicke, Lorenz and Seidel-Morgenstern (MPI Magdeburg preprint of their Cryst. Growth Des.
  paper, Table 4, online microscopy): G = 1.7e-6 m/s (S − 1)^1.04, S = c/c*, runs to 5 % over saturation, the
  temperature's effect negligible. A face moves at G/2: the surface step's prefactor **calibrated** to 2.477e-3
  mol/(m² s) (Stage 341, with the pair made again; 2.359e-3 until then), Ea nought, so the model at 1, 2 and 5 % over
  its own saturation is Temmel's within 7 %. Secondary (a
  preprint). Its nucleation the pentahydrate's (design: none read).
- **Tetraamminecopper(II) sulfate monohydrate**, [Cu(NH₃)₄]SO₄·H₂O: not in NBS 1982, which has the anhydrous salt
  (−1263.6 kJ/mol) and a 1.5-hydrate (−1698.3), ΔfH° alone (Table 36, p. 2-157). ΔfH° −1553.4 **derived**, the
  monohydrate between them; Cp 274.24 a Neumann-Kopp sum (design: CuSO₄·H₂O's 134 and four of ammonia gas's 35.06);
  S° 398.28 **calibrated** to its one measured solubility, 18.5 g in 100 g of water at 21.5 C (Brauer 1965, Handbook of
  Preparative Inorganic Chemistry, 2nd ed., vol. 2, p. 1021). (Stage 256) S° 385.50, calibrated again to the same
  point under the ammines' pair with sulfate (below, "The ammine salt's liquor"); Horn and Taylor 1904 measured 18.05 g
  at 21 to 22 C in a sealed tube, 2.4 % under Brauer's, likely its source. Density 1.787 g/cm³ from its cell (COD 2310816, Mazzi
  1955). Weak: one point; its fall in ethanol is Born's prediction (the complex at the default radius, 3 Å), not
  measured. Its growth and nucleation the pentahydrate's (design).
- **Aluminium in base**, 2 Al + 2 OH⁻ + 6 H₂O → 2 Al(OH)₄⁻ + 3 H₂: Porciúncula, Marcilio, Tessaro and Gerchmann 2012
  (Braz. J. Chem. Eng. 29, 337, read in full): first order in the hydroxide; foil (0.02 mm, 35 mg, 13 cm²) in 2 M KOH
  about 5 mL of hydrogen a minute at 295 K (Fig. 7, read off the figure): 1.77e-3 mol of aluminium a m² a second, so
  the prefactor 1716.9 (moles of the reaction a m² a second per mol/kg of hydroxide; weak, a figure's peak, unstirred);
  Ea 37.272 kJ/mol (Table 9, foil, 2 M KOH; plates 0.5 to 1 mm 57 to 68).
- **Drying on the suction** takes no new number: the frit's Stage 85 permeability to water (3 mL/min/cm²/bar, the
  order a maker gives) and pump (0.85 bar), scaled by water's viscosity over air's (Stage 79's table): some 1.8 L of air
  a minute through a 30 mL crucible's frit (an order of magnitude; a real cake's resistance and its residual liquid are
  not modelled).
- Held by `measured: potassium alum saturates water at Seidell's solubilities from 0 to 90 C`, `measured: potassium
  alum grows at Temmel et al.'s rate at their supersaturations, 25 C`, `measured: tetraamminecopper(II) sulfate
  saturates water at Brauer's 18.5 g in 100 g at 21.5 C` and `measured: aluminium foil dissolves in 2 M potassium
  hydroxide at Porciúncula et al.'s rate and activation energy`.

## Cells and circuits (Stage 110)

- **Exchange currents** (`data/electrodes.json`): Tanaka and Tamamushi 1964, "Kinetic parameters of electrode
  reactions" (Electrochim. Acta 9, 963), a compilation read from its scanned pages. Cu in 1 M CuSO₄ (p. 974) and Zn in
  1 M ZnSO₄ (p. 983), room temperature: log i₀ = −4.7 A/cm² (0.2 A/m²), the transfer coefficient 0.5 (β for zinc),
  both Parsons' (Handbook of Electrochemical Constants, 1959; their ref. 73). The order in the metal ion, 0.5, is their
  eq. (12), i₀ = nF·k_s·C_O^β·C_R^α with α + β = 1: for a metal, i₀ ∝ c(Mᶻ⁺)^(1−α_c). **Low confidence**, and in
  conflict: Mattsson and Bockris 1959 (Trans. Faraday Soc. 55, 1586, quoted by Paunovic, Schlesinger and Snyder,
  Modern Electroplating, 5th ed., p. 5) give 3.7 mA/cm² for copper in 0.15 N CuSO₄ with 1 N H₂SO₄, some 700 times
  Parsons' at that strength; Hurlen (Acta Chem. Scand. 1961, 1962, the same compilation) faster still for both metals
  in acid. Parsons' are the only values read at the Daniell cell's own solutions (neutral 1 M sulfates) and are used;
  what they decide is the cell's polarisation under load (at 28 A/m² some 0.25 V an electrode), not its open-circuit
  voltage. Stage 139 joins the two as paths ("Electrolysis (Stage 139)").
- **Free convection at a vertical electrode**: Wilke, Eisenberg and Tobias 1953 (J. Electrochem. Soc. 100, 513), as
  Fenech and Tobias 1959 quote it (UCRL-3586 Rev., p. 3, read): Nu = 0.66 (Sc·Gr)^¼ for the limiting current over a
  vertical electrode in laminar free convection, "obtained by correlating results of hundreds of measurements" (some
  400: copper deposited on plane vertical cathodes from 0.01 to 0.7 molal CuSO₄ with 1.4 to 1.6 molal H₂SO₄, 0.25 to 3
  in. high, 0.4 to 108 mA/cm²); Ostrach's boundary-layer integration gives 0.67 for Sc > 100. The local current goes
  as the fourth root of the distance from the leading edge and about the 5/4 power of the bulk concentration. The
  model takes Gr from the solution's density over the water's (the surface at the limit nearly bare of the salt: an
  unsupported binary electrolyte, both its ions leaving the film), and the reacting ion's own D, with no migration
  factor (Hsueh and Newman 1970, UCRL-19102: in unsupported copper sulfate migration raises the limit up to about
  twice; §20). Medium confidence.
- **Zinc sulfate's Pitzer pair**: Pitzer and Mayorga 1974, "Thermodynamics of electrolytes. III. 2-2 electrolytes"
  (J. Solution Chem. 3, 539), LBL-2282 preprint Table I, read: β⁽⁰⁾ 0.1949, β⁽¹⁾ 2.883, β⁽²⁾ −32.81, C^φ 0.0290 (α₁
  1.4, α₂ 12), fitted from 0.005 to 3.5 mol/kg, σ 0.004. Held to the CRC's mean activity coefficients as the Tsinghua
  table reproduces them (as nickel sulfate's, Stage 47): 0.150, 0.104, 0.063, 0.044 at 0.1, 0.2, 0.5, 1.0 mol/kg.
  Their own parameters (computed apart from the game: 0.160, 0.112, 0.068, 0.047) run 6 to 8 % above these; the gate
  holds the model within 8 %. Copper sulfate's pair runs within 3 % of its own (0.147 and 0.042 at 0.1 and 1).
  Without it the Daniell cell read 14 mV over its two salts' activities.
- **A Daniell cell's voltage**: Buckbee, Surdzial and Metz 1969, "Temperature dependence of E° for the Daniell cell"
  (Proc. Indiana Acad. Sci. 79, 123), primary, read: Zn | ZnSO₄ (1 m) || CuSO₄ (1 M) | Cu, a saturated KCl paper
  bridge, strips 10 × 1 × 0.1 cm, a 10 MΩ potentiometric voltmeter: E = 1.1028 − 0.641e−3 t + 0.72e−5 t² V (t in °C,
  s.d. 1.36 mV), 1.0913 V at 25 °C. The authors put their ~9 mV below the thermodynamic 1.100 V on the liquid junction.
- **The multimeter** (`data/instruments.json`'s `multimeter`): the Fluke 115's specifications (Fluke's product page;
  the 114–117 data sheet), read: DC volts, its 6.000 V range at 0.001 V, accuracy ±(0.5 % of the reading + 2 counts),
  within a year of calibration at 18 to 28 °C; input impedance above 10 MΩ (nominal, < 100 pF; the family's sheet,
  none read for the 115 alone). Its lead: copper at 1.68e-8 Ω m (the CRC Handbook's, 20 °C), a metre of 0.5 mm² wire
  (design), some 0.03 Ω.
- **The rods and leads as drawn** (`data/optics/media.json`'s surfaces, calibrated): each rod's metal's reflectance at
  normal incidence from its n and k (zinc 0.86, flat; copper 0.58 at 450 nm rising to 0.97 at 650), two thirds of it,
  a round rod in the room's diffuse light: zinc a grey of 0.56, copper 0.36 with a band at 640 nm. A rod is drawn as a
  surface, not yet traced as a metal inside the liquid it stands in (TDD 110, Open).
- Held by `measured: zinc and copper in their 1 M sulfates exchange Parsons' current, log i0 = -4.7 A/cm2, by Butler
  and Volmer's law with a transfer coefficient of one half`, `measured: the limiting current at a vertical rod is
  Wilke, Eisenberg and Tobias's free convection, about the 5/4 power of the concentration`, `measured: zinc sulfate's
  mean activity coefficient is the CRC's, through Pitzer and Mayorga's parameters` and `measured: a Daniell cell of 1
  mol/kg sulfates reads Buckbee, Surdzial and Metz's 1.0913 V at 25 C, within its junction's 10 mV` and `measured: the
  multimeter reads a Daniell cell within Fluke's stated accuracy, to its last digit`.


## Electrolysis (Stage 139)

- **Copper's exchange current, two paths** (`data/electrodes.json`, `copper` on copper; the user's choice of
  2026-12-03, "An order in H⁺"). A couple's exchange current is the sum of its paths, each measured in its own
  solution:
  - **Parsons' path**: 1 M CuSO₄, neutral (Tanaka and Tamamushi 1964, as Stage 110 reads it), 0.2 A/m², order 0.5 in
    Cu²⁺.
  - **Mattsson and Bockris's path**: 1959 (Trans. Faraday Soc. 55, 1586). Its i₀ of 3.7 mA/cm² is in 0.15 N CuSO₄
    (0.075 M) + 1 N H₂SO₄ at 25 °C, read in Paunovic, Schlesinger and Snyder, Modern Electroplating, 5th ed., Ch. 1,
    Example 1.3. The primary was not read: the RSC's page is closed.
    - Its mechanism: Cu²⁺ + e⁻ → Cu⁺ slow, then Cu⁺ + e⁻ → Cu fast. Slopes about 40 mV anodic and 120 mV cathodic: α_c
      0.5 and α_a 1.5.
    - Its order in Cu²⁺: 0.75 (1 − β/2), as Newman and Thomas-Alyea's review takes it. Werner, Zeng and Free 2018 (Univ.
      Kentucky, read) use α_c 0.545, α_a 1.455.
    - Its order in H⁺: one (the user's choice), referred to the model's own hydrogen ion in Mattsson and Bockris's bath,
      0.568 mol/kg.
  - **Calibrated so their sum meets each source at its own solution.** In neutral 1 M CuSO₄ the model's hydrogen ion
    (some 4×10⁻⁵ mol/kg, the copper ion's hydrolysis) gives the acid path 0.033 A/m², so Parsons' path is set to 0.167.
    The sum is 0.1998 A/m² there and 37.03 A/m² in the acid bath.
  - Medium confidence. Deng et al. 2013 (arXiv:1310.5719) measured 3.9 A/m² in neutral 0.5 M CuSO₄, some 20 times
    Parsons'. Neutral exchange currents vary as the surface does.
- **Hydrogen on copper** (`hydrogen` and `water_hydrogen` on copper): Nomura and Kita 1967, "Hydrogen evolution
  reaction on copper" (J. Res. Inst. Catalysis Hokkaido Univ. 15, 35, read from Hokkaido's repository).
  - Measured on electrodeposited and electropolished copper at room temperature, by galvanostatic pulses. Electrolytes:
    0.11 to 4.9 N H₂SO₄, 1 N Na₂SO₄ and 7.5 to 15 N NaClO₄.
  - Values: log i₀ = −5.9 ± 0.5 (A/cm²), that is 0.0126 A/m²; Tafel slope 131 ± 11 mV a decade (α_c 0.45), straight
    from 10⁻⁴ to about 1 A/cm².
  - They found no correlation with the acid's concentration or the electrolyte: order nought in H⁺. The same path
    stands for water's reduction (their neutral sulfate).
  - High confidence. Pentland, Bockris and Sheldon 1957 give 1.45×10⁻⁷ A/cm² in 0.1 N HCl, some ten times lower.
- **Hydrogen on graphite** (`hydrogen` on graphite): Despić, Dražić, Savić-Maglić and Atanasoski 1972 (Croat. Chem.
  Acta 44, 79, read).
  - Measured on pyrolytic graphite in Na₂SO₄ + H₂SO₄ at ionic strength 2, pH 1.1 to 2. Tafel slope 2RT/F (α_c 0.5);
    order one in H⁺.
  - i₀ from 0.2×10⁻⁸ A/cm² (basal plane) to 2.5×10⁻⁸ (edge). A rod's mixed faces are taken as 1×10⁻⁸ A/cm² (10⁻⁴ A/m²)
    at pH 1.5 (0.0316 mol/kg).
  - Medium confidence. Schweiss, Pritzl and Meiser 2016 (J. Electrochem. Soc. 163, A2089) put carbons in acid at
    10⁻⁸ to 10⁻⁹ A/cm², 140 to 180 mV a decade.
- **Water's reduction on graphite** (`water_hydrogen` on graphite): **design**.
  - Despić saw a pH-independent wave at higher pH but gave no exchange current. Their acid's 10⁻⁴ A/m² at order nought
    is taken, low confidence.
  - What it decides is the overpotential at the iodide experiment's cathode, where the supply's voltage covers it.
- **Iodide and triiodide on graphite** (`iodine` on graphite): **design**, low confidence.
  - No measurement could be read; the primaries are closed: Dané, Janssen and Hoogland 1968, Electrochim. Acta 13, 507
    (platinum); Newson and Riddiford 1961, J. Electrochem. Soc. 108, 699.
  - Glassy carbon's peak separation of 80 mV in pH 4.8 acetate suggests k⁰ of about 10⁻² cm/s. Hence i₀ = 2F·k⁰·c at
    0.5 mol/kg of each, about 9650 A/m², order one half in each.
  - The experiment is limited by the iodide reaching the rod, not by this.
- **Oxygen on graphite**: not modelled. The anode oxidises iodide (0.54 V) long before water (1.23 V less 0.06 a pH
  unit, with some 0.45 V over it on graphite: Wu et al. 2017, Appl. Surf. Sci. 396, 1146, low confidence).
- **Graphite's optics** (Stage 151; `optics/media.json`'s `graphite_rod`): Djurišić and Li 1999 (J. Appl. Phys. 85,
  7404), the ordinary ray, as refractiveindex.info tabulates it (Djurisic-o, CC0, read):
  - n and k: 2.654 and 1.222 at 398 nm, 2.653 and 1.400 at 501 nm, 2.785 and 1.552 at 597 nm, 2.931 and 1.670 at 706 nm.
  - Its normal reflectance in air, ((n − 1)² + k²)/((n + 1)² + k²): 0.285, 0.307, 0.334, 0.357; 0.370 at 776 nm.
  - Drawn as a surface of base 0.283 with a band centred at 800 nm, 280 nm to its 1/e, of 0.087 (calibrated to these, within 3 %). A rod's polycrystalline
    graphite mixes in the extraordinary ray and is rougher: not read.
- **Graphite** (`species.json`): NIST-JANAF table C-002, C(ref), read: Cp 8.517 and S° 5.740 J/(mol K) at 298.15 K,
  ΔfH° 0. Density 2.26 g/cm³, the crystal's (a 2.46 Å, c 6.71 Å). A rod's polycrystalline graphite is 1.7 to 1.9, not
  read.
- **The multimeter, a Fluke 177** (Stage 151): the Fluke 175/177/179 User's Manual, its specifications (read from the
  PDF's text):
  - DC volts: 6.000 V (0.001 V) and 60.00 V (0.01 V), ±(0.09 % + 2) for the 177; input impedance over 10 MΩ.
  - DC amps through its mA input: 60.00 mA (0.01 mA) and 400.0 mA (0.1 mA), ±(1.0 % + 3).
  - Its note [5]: the burden voltage (typical) 2 mV/mA on the 400 mA input, taken as a 2 Ω resistance.
  - Stage 110's Fluke 115 has no mA input: the lab's multimeter is the 177 from Stage 151.
- **The bench supply, a Korad KA3003** (Stage 151): the Korad KA3000 series datasheet (read):
  - Range: 0 to 30 V and 0 to 3 A, set and read back to 10 mV and 1 mA.
  - Setup accuracy: ±(0.5 % + 20 mV) and ±(0.5 % + 5 mA), at 25 °C after 20 minutes' warming.
  - Load regulation at most 0.01 % + 2 mV: its output's resistance about 1 mΩ (calibrated from it).
- **A red LED, the Kingbright WP7113ID** (Stage 140): its datasheet (DSAF0012 Rev V.14A, 2026, kingbrightusa.com,
  read; Rev V.13A of 2020 alike within 5 mV):
  - At 10 mA and 25 °C: Vf 1.9 V typical (2.3 V most); peak 627 nm, dominant 617 nm, 45 nm wide at half height;
    luminous intensity 40 mcd typical (CIE127-2007), 30° viewing angle. Its intensity is a straight line in its current,
    2.0 at 20 mA.
  - Its forward curve (p. 3), digitised (±5 mV, ±0.05 mA): 1.60 V at 0.5 mA, 1.64 at 1, 1.70 at 2, 1.803 at 5, 1.903 at
    10, 1.952 at 15, 2.00 at 20.
  - No Shockley parameters given. Fitted by least squares from 1 to 20 mA with an ideality of 3: 5.6×10⁻¹³ A and 7.0 Ω,
    9 mV rms, 16 mV at most (calibrated). A free fit drifts to an ideality of 4 or 5, trading against the resistance;
    an ideality of 2 misses by 30 mV. Under 1 mA every fit is an extrapolation (0.1 mA: 1.47 to 1.55 V).
  - Its light: the spectrum a peak at 627 nm of 45 nm drawn by its current over its test current's, as a lamp's glow
    (its brightness against the room's: design, judged by eye).
- **A Daniell cell's resistance inside**: the 1911 Encyclopaedia Britannica, "Telegraph" (Wikisource, read): the Post
  Office's porous-pot Daniell cell, 1.07 V and 3 Ω. A beaker's cell with a porous divider, as the model's, is some
  hundreds of ohms: its divider's slab and its liquid's paths (§9), not read against a measurement.
- **The copper coulometer**: Richards, Collins and Heimrod 1899, "The electrochemical equivalents of copper and silver"
  (Proc. Am. Acad. Arts Sci. 35, 123, read at archive.org).
  - The bath: 100 g/L CuSO₄·5H₂O, acidified, about 200 mL a cell. Copper plates of 25 to 50 cm² at about 0.12 A, under
    0.01 A/cm².
  - The deposit against theory, by its apparent atomic weight against 63.604: −0.21 % (large plates, cupric, 20 °C) to
    +0.02 % (cuprous-saturated, 60 °C).
  - The gate holds the model's deposit within that band at their current density. The model plates Faraday's to a
    millionth: its hydrogen takes nothing there, and its cuprous chemistry is not modelled.

## Alum's water (Stage 138)

Heating a student's alum drives its water of crystallisation off (curriculum experiment 51's analysis): twelve waters a
formula, 45.57 % of the 12-hydrate's mass (474.39 g/mol; burnt alum 258.21).
- **Burnt alum and the 3-hydrate**: NBS 1982 (Wagman et al.), Table 100, p. 2-344, read on the scanned page:
  KAl(SO₄)₂(cr) ΔfH° −2470.2 kJ/mol, ΔfG° −2240.0, S° 204.6, Cp 192.97 J/(mol K); KAl(SO₄)₂·3H₂O(cr) −3381.1, −2974.5,
  314 (no Cp). The 3-hydrate's Cp **design**: burnt alum's and three twelfths of the 12-hydrate's excess (307.49).
  Burnt alum's density 2.67 g/cm³ measured by **Vegard and Maurstad 1928** (Skr. Nor. Vidensk.-Akad. Oslo; COD 1011235;
  its cell gives 2.77, steklite's X-ray cell, Murashko et al. 2012); the 3-hydrate's 2.226 **design**, its molar volume
  burnt alum's and three twelfths of the waters' (none read).
- **The dehydration's steps**: **Sun et al. 2019** (Molecules 24, 363, read in full; 8–12 mg in alumina, 30 to 400 C
  at 10 C/min, nitrogen 100 mL/min): "loses nine crystal waters at 93.5~200 °C … exceeds 250 °C, the remaining three
  crystal waters are lost and the final weight loss is 44.01 %" (theory 45.53 %). The NBS species make it 12 → 3 → 0,
  as the calorimetric melting does (the 12-hydrate to the 3-hydrate and its solution at 85.84 C, Grønvold and Meisingset
  1982, as DeKock 1986, USBM IC 9081, quotes them).
- **Their kinetics**: **Dai, Ling and Wang 2012** (Adv. Mater. Res. 418–420, 282; its abstract alone was reached):
  Kissinger on TG and DSC, three steps, 95.9 kJ/mol and 1.95e10 min⁻¹, 128.8 and 3.67e12, 159.6 and 1.92e13; their
  temperatures and conditions not given. Each step first order. The 3-hydrate's three waters take the last step as
  published, 159.6 kJ/mol and 3.2e11 s⁻¹: at 10 C/min nine waters are lost at 250 C and all twelve at 400 C, Sun's
  picture. The first step's Ea is Dai's; its prefactor **calibrated** to Sun's curve: per minute, as the abstract
  writes it, the model loses 5.4 waters by 200 C (Sun nine); read per second, 1.95e10 s⁻¹, it loses 0.25 by 93.5 C,
  8.2 by 150 C and 9.0 by 200 C. Weak: an abstract's numbers and one curve; Galwey, Spinicci and Guarini 1981 (Proc. R.
  Soc. A 378, 477; abstract) measured an interface advancing at 108 kJ/mol in vacuum, between Dai's first two.
- **Not modelled**: the 12-hydrate's melting in its own water (85.84 C; DSC 90.85 C, Sun) and the froth it makes;
  burnt alum's sulfur trioxide, which thermogravimetry sees from 600 C (Nofal et al. 2019, Chem. Eng. Trans. 74, 559,
  read in full; by NBS's data the equilibrium pressure is 1e-4 bar near 505 C, derived); burnt alum and the 3-hydrate
  taken up again by water (no rate read).
- Held by `measured: potassium alum heated at 10 C a minute loses nine waters by 200 C and the last three past 250 C, as
  Sun et al. measured` and `measured: burnt alum and alum's trihydrate have NBS's Gibbs energies of formation at 25 C`.

## Aluminium sulfate and burnt alum out of a drying liquor (Stage 944)

GAME_SPEC §9, A solution dried out. Read 2026-12-23. Alum's liquor heated past 300 C kept its water: past the activity
model's range water leaves only as the solution's ions crystallize, and the tables had no solid of aluminium and sulfate
without potassium, nor a way for burnt alum to come out of a solution (inbox q608, q613).
- **Anhydrous aluminium sulfate**: NBS 1982 (Wagman et al.), Table 29:Al, p. 2-129, read on the scanned page:
  Al₂(SO₄)₃(cr) ΔfH° −3440.84 kJ/mol, ΔfG° −3099.94, S° 239.3, Cp 259.41 J/(mol K); its ai row −3791., −3205., −583.2.
  Its density 2.857 g/cm³ from its rhombohedral cell, **COD 1545122** (Kato and Daimon 1979, Yogyo-Kyokai-Shi 87, 590,
  from X-ray powder diffraction): R-3, Z 6, a 8.032, c 21.360 Å, 1193.38 Å³ (handbooks' 2.672 is not used: no
  measurement is named for it).
- **Their crystallizations** from 2 Al³⁺ + 3 SO₄²⁻ and from K⁺ + Al³⁺ + 2 SO₄²⁻: rated, so a solution at the range's
  edge brings them out (GAME_SPEC §9, A solution dried out). Their rates are **estimated**, potassium hydrogen sulfate's
  as a stand-in ("Estimated values (Stage 510)"); each dissolves again at transport's pace (no rate read; a real
  burnt alum is taken up by water slowly).
- Held by `measured: anhydrous aluminium sulfate has NBS's Gibbs energy of formation at 25 C and its crystal cell's
  density (Stage 944)`.
- Its solution by the tables' own ions (NBS's Al³⁺ and SO₄²⁻): an entropy of solution NBS's ai row's to 0.1 J/(mol K)
  (`measured: anhydrous aluminium sulfate dissolves with NBS's entropy of solution at 25 C (Stage 944)`); its heat of
  solution, −348.97 kJ/mol against the ai row's −350.16, failed the 1e-3 set before the first run and is declared
  (`data/simplifications.json`, aluminium_sulfate_heat_of_solution).

## A liquid's surface as a shape (Stage 165)

GAME_SPEC §11, A liquid's surface as a shape. Read 2026-12-03.

**The edge's height (derived).** Laplace's equation for a long edge: the surface's curvature holds the weight of the
liquid over (or under) its level, `γ dψ/ds = ρ g z`, with `dz/ds = sin ψ` (ψ its inclination, s along it). Multiplied
by `sin ψ` and integrated from far out, where it is level at `z = 0`: `z² / 2l² = 1 − cos ψ`, `l = sqrt(γ / ρ g)`, with
no approximation. Glass sloping β from the level, met at the angle θ, is left at `ψ = β − θ`. Its two classic cases:
an upright wall, `z = l sqrt(2 (1 − sin θ))` (water on clean glass: `l sqrt 2`, the root of the capillary constant
`a² = 2 l²`); a level floor, `z = −2 l sin(θ/2)`, a puddle's thickness. Held by `surface: derived, an edge stands where
Laplace's equation, integrated from the level, brings it` (the equation stepped by Runge and Kutta's fourth order, to
2e-6) and, against the measured capillary constant of "A liquid's end in glass (Stage 100)" (Richards and Carver, 14.877
mm²), by `surface: measured, water climbs clean upright glass by the root of its capillary constant, 3.857 mm`. Drawn
as an arc of a circle of that height and that inclination at the glass: the true profile is longer (a tenth of its
height is left at two lengths from a wall, the arc's ends at 1.4), and an edge that overhangs (mercury's on a floor) is
drawn upright at its foot. Confidence: exact for an edge long against `l`; a vessel narrower than the edge is wide
takes a sphere's cap, exact for a tube well under `l` across, a fair join between.

**Water's angle on dry glass (measured).** W. Aouad, J. R. Landel, S. B. Dalziel, J. F. Davidson and D. I. Wilson,
"Particle image velocimetry and modelling of horizontal coherent liquid jets impinging on and draining down a vertical
wall", Exp. Therm. Fluid Sci. 74 (2016) 429–443 (arXiv:2407.14555, its text read from the PDF's streams). §3.1: "5 mm
thick sheets of borosilicate glass ... Between tests the target was cleaned with soap and distilled water, followed
by an isopropanol wash"; roughness Ra about 0.008 µm. §3.3: "Sessile drop measurements for determining advancing and
receding contact angles were performed ... using a DataPhysics OCA system ... up to 10 repeat measurements". Table 1,
glass: advancing **36.1 ± 3.1°**, receding 11.6 ± 6.4°, hysteresis about 25°; "The θ_advancing value for glass is
similar to that reported by Wang et al. (2013a), of 39 ± 5°" (Perspex 70.7 and 25.2; polypropylene 90.2 and 32.3).
**Used**: the advancing angle, `data/surface.json`'s `dry_glass_deg` for water: the angle a pool's edge stands at on a
floor it spreads over, at every temperature. The angle at glass it has wetted stays nought (Stage 100: the capillary
rise's premise, clean glass), under the receding 11.6° of a washed sheet. Every other liquid advances at its angle with
wetted glass: mercury at 133.5° (Stage 100's row; its maximum advancing 147° not modelled), the alcohols and the oils at
nought (they spread: no pool). Gate: `surface: measured, a cell's liquid: water's length Richards and Carver's, its
angle on dry glass Aouad's 36.1 degrees ...` (a puddle of water 1.69 mm thick, of mercury 3.5 mm). Not modelled: an
angle's hysteresis (one angle advancing, one at wetted glass), its change with what is dissolved (a surfactant) and
with the glass's cleanliness (Batchelor's 25 to 29° for glass not clean lies under it). Confidence: fair, for washed
borosilicate glass at room temperature; a sheet's, not a beaker's floor.

## Puddles evaporate (Stage 350)

GAME_SPEC §11, A puddle evaporates. Read 2026-12-09. `data/surface.json`'s `sessile_evaporation`; `lab/surface.hpp`
(`sessile_rate`, `cap_angle`).

**A sessile drop's rate (measured, through a fit).** H. Hu and R. G. Larson, "Evaporation of a Sessile Droplet on a
Substrate", J. Phys. Chem. B 106 (2002) 1334–1344. Read from NASA NTRS 20020063555, the grant's final report, which
reprints it; its text read from the scan's OCR.
- The premise: evaporation limited by the vapour's diffusion in still air, quasi-steady, since `R²/D t_f = c_v (1 − H)/ρ = 1.4×10⁻⁵`.
- Eq. 19: `−ṁ = π R D (1 − H) c_v (0.27 θ² + 1.30)`, "for any initial contact angle θ between 0 and π/2", θ in
  radians, R the contact line's radius. It is their finite elements fitted. §5.1: "the averaged relative error between
  the two predictions [eq. 19 and Picknett and Bexon's] is less than 1%".
- Eqs. 20 and 21 are its ends: `2π R D Δc` for a hemisphere and `4 R D Δc` for a flat disc.
- Figure 9 is a water drop: R = 0.95 mm, h₀ = 0.364 mm, D = 26.1 mm²/s, H = 0.38, c_v = 2.32×10⁻⁸ g/mm³ at 25 °C.
  §5.1: "The relative error between eq 21 and the experiments is 3.6%", and FEM and Picknett and Bexon's drying times
  agree "less than 1.3%".

**Used**: 0.27 and 1.30, `angle_squared` and `flat`. Against the exact solution in closed form (Popov 2005, Phys. Rev.
E 71, 036313), computed in the test, eq. 19 is within 2.3 % at every angle from 0 to 90° (1.5 % on average, 2.1 % at
the flat disc's end, where 1.30 stands for 4/π). Gates:
- `surface: derived, a sessile drop's evaporation is Hu and Larson's eq. 19 ...`: within 2.5 % of the exact solution
  at every angle.
- `surface: measured, Hu and Larson's water drop ...`: Figure 9's drop dried with its contact line pinned takes 358 s
  by eq. 19, within 6 % of eq. 21's 379 s. The 6 % is their 3.6 % to the experiment plus the law's own 2.3 %.

A puddle's θ is its cap's angle `2 atan(h/R)`: a drop's own while it is a cap, near nothing for a pancake. There the law
is the flat disc's, which is exact for a disc of any size.

Not modelled: the air's convection (a puddle centimetres wide in a room evaporates faster: §20), the liquid's cooling
at its own edge (the puddle has one temperature), and a contact line that recedes or stays pinned (the puddle keeps its
pool's shape as it dries). Confidence: good for a drop to a few millimetres in still air. For a puddle of centimetres
it is a lower bound, by a factor of up to a few in a room's air.

## The medicine dropper (Stage 1625)

GAME_SPEC §13 "A pour's least". `native/tests/game/test_pour_tip.cpp`, the case "the law at the pharmacopoeia's medicine dropper".
Read 2026-12-27 in a third party's reference copy of the chapter, not USP's own (no legitimately free statement of these figures was
found; the copy is not linked, by the project's rule of no copy that goes around a publisher): **USP32-NF27 <1101> Medicine Droppers**, p. 604 (Pharmacopeial Forum 30(6) p. 2137): "constricted at the delivery
end to a round opening having an external diameter of about 3 mm" and "The dropper, when held vertically, delivers water in drops
each of which weighs between 45 mg and 55 mg". The page states no temperature and no drops per mL (about 20 per mL follows from
the weight, 1 g/mL). It is the law's gate: Tate's law with Harkins and Brown's factor (Stage 174) at the outside radius of that tip
(1.5 mm), for water at 20 C (72.8 mN/m, 998.2 kg/m3), must give a drop of 45 to 55 mg. The law is held to the standard's
conditions where the standard gives them, and its absent temperature is taken as a room's. The same law gives the lab's pipettes
their drops (0.55 to 0.68 mm tips, 0.042 to 0.043 mL of water, Stage 1625).

## Drops (Stage 174)

GAME_SPEC §11, Drops. Read 2026-12-04. `data/drops.json`; `lab/drops.hpp`.

**A tip's drop (measured, through a fit).** Tate's law has a drop fall when it weighs what the tension round its
tip's rim holds, `m g = 2 π r γ`; Harkins and Brown (J. Am. Chem. Soc. 41 (1919) 499, not read) measured what in
fact falls, less, as a function of `r / V^(1/3)` (the tip's radius over the cube root of the fallen drop's volume),
and Lando and Oakley (J. Colloid Interface Sci. 25 (1967) 526, not read) fitted their table. The fit as it is used,
**read in full** in D. E. Bunnell, D. L. Bourell and H. L. Marcus, "Fundamentals of Liquid Phase Sintering Related to
Selective Laser Sintering", Solid Freeform Fabrication Symposium 1994 (University of Texas at Austin), eqs. 2 and 3,
which cites Lando and Oakley for it: `γ = m g F / r`, `F = 0.14782 + 0.27896 x − 0.166 x²`, `x = r / V^(1/3)`, V the
drop's volume after it has left (`weight_fit`). Its range is not given there; Harkins and Brown's table is said
(second hand) to run from 0.31 to 1.225: used within 0.3 to 1.2 (`weight_range`: design), x taken at the nearer
end beyond, and F no less than Tate's `1 / 2π`.
**Held to a measurement read in full**: Z. Šklubalová and Z. Zatloukal, "Classification of plastic eye dropper tips
using Harkins and Brown's factor", Pharmazie 62 (2007) 750–755, Table 2 and §3.3: Traube's stalagmometer, a flat
glass end 5.14 mm across, distilled water at 20.0 ± 0.5 °C taken at 72.75 mN/m: a drop weighs 74.36 mg, where
Tate's law gives 119.79 mg (their factor 0.62). The fit gives 74.39 mg (`drops: measured, water from a
stalagmometer's flat end ...`, to half a percent). Confidence: high for water from clean glass tips of a few
millimetres, slowly dripped (the table's own conditions); a drop formed fast is larger (not modelled), a viscous
liquid's differs by some percent (Lee, Chan and Pogaku 2009, abstract only).

**A pouring lip's rim (chosen; no source).** A lip has no rim of glass for a drop to hang from: its rim is taken
as its liquid's capillary length, `sqrt(γ / ρ g)` (water 2.7 mm), and its drop is that rim's by the fit above (0.07
mL of water). No measurement of a drop leaving a beaker's lip was read; the first choice, the fit's widest tip
(0.20 mL), was found too large by the user's eye beside a broken stream's drops (2026-12-04). A number in the
code (`Lab::Impl::dripped`), not in `data/`. Confidence: low; held only by `drops: a vessel held barely past
...` (the rim is the capillary length, the drop under a tenth of a millilitre).

**Dripping, or a stream (a formula from an abstract; no measured point of its own).** C. Clanet and J. C.
Lasheras, "Transition from dripping to jetting", J. Fluid Mech. 383 (1999) 307–326: the abstract alone was read (the
paper is behind a wall; Cambridge's page gives the definitions, the Institut Polytechnique de Paris's the formula):
a tip of inside diameter D and outside D_o goes from drops to a stream at `We_c = ρ V0² D / σ = 4 (Bo_o / Bo) [1 + K
Bo_o Bo − sqrt((1 + K Bo_o Bo)² − 1)]²`, `Bo = sqrt(ρ g D² / 2σ)` and Bo_o the same of D_o, `K = 0.37` for water
into air (`jets_k`). One copy of the abstract gave the bracket's term as a ratio; the product is the form whose
limit for a fine tip is `4 D_o / D` (Taylor's speed of a free end drawn back, the model they say they extend), and
is what is used. Held by `drops: dripping becomes a stream ...`: the formula as written, its fine-tip limit, its
fall with the tip's width. Confidence: medium. No measurement of theirs was read to hold it to (their figures are
in the paper); water into air only: a viscous liquid goes over at a lower Weber number (Ambravaneswaran and others,
second hand: about the same while the Ohnesorge number is small). They also report that a stream goes back to
drops at a lower rate than drops went to a stream: not modelled.

**A stream's length before it breaks (measured).** J. H. Lienhard and J. B. Day, "The Breakup of Superheated
Liquid Jets", J. Basic Eng. 92 (1970) 515–521, **read in full**: eq. 1, Weber's (1931) length of a viscous stream,
`L_b / (D sqrt(We)) = ln(D / 2δ) (1 + 3 sqrt(We) / Re)`, δ the disturbance the stream starts with; "for most cases of
jet efflux this term proves to be about 12 ± 1"; their own cold water from sharp orifices of 1/32 to 1/8 inch, below
Re = 35,000: 11.5 ± 0.5 (Fig. 5). `breaks_log` 12. Held by `drops: measured, a stream of cold water runs 12 of
its diameters times the root of its Weber number ...` at their orifices. Confidence: high for water from an orifice
at speeds of metres a second; a slow stream from a lip, stretched thin by its fall, starts with other disturbances
and is not what they measured (used there as the best there is).

**A thread's own breaking (derived).** Rayleigh's relation for a disturbance of wavenumber k on a thread of radius
a, with no viscosity: `ω² = (σ / ρ a³) ka (I1(ka) / I0(ka)) (1 − k²a²)` (as given, with the fastest mode `ka ≃ 0.697`
and its wavelength 9.02 a, in Wikipedia's "Plateau–Rayleigh instability", read 2026-12-04, which cites J. W. M.
Bush's MIT lecture notes on surface tension, lecture 5, for the number). `fastest_ka` 0.697. Held by `drops:
derived, of the disturbances on a thread ...`: the relation's greatest, searched, is at 0.697 (growth rate 0.343
sqrt(σ / ρ a³)); one wavelength of the thread a drop gives its radius, `(3π / 2ka)^(1/3) a = 1.89 a`. Confidence: high
for a thin liquid; a viscous thread's fastest wavelength is longer (not modelled).


## Over the brim (Stage 264)

GAME_SPEC §11, Over the brim. Read 2026-12-06. `lab/surface.hpp` (`brim`), `lab/rivulet.hpp`. No number of this
stage is in `data/`: the laws are theory, and the two choices below are numbers in the code.

**The brim's hold (theory).** A liquid's edge stays pinned at a sharp edge while its surface leaves it at no more than
`θ + 90°` past the wetted face, θ its angle with the glass (Gibbs' inequality; J. F. Oliver, C. Huh and S. G. Mason,
"Resistance to spreading of liquids by sharp edges", J. Colloid Interface Sci. 59 (1977) 568–581, the abstract read:
their measured edges hold to the inequality within some degrees). With Laplace's first integral (Stage 165) the middle
of a wide mouth then stands `l sqrt(2 (1 + sin θ))` over the brim, `l` the capillary length: water on clean glass
3.86 mm. No measured height of a liquid over a brim was read (Towell and Rothfeld's and Ataki and Bart's tables were
not readable). Held by `brim: the middle stands l sqrt(2 (1 + sin theta)) ...` and `brim: a wide mouth holds its level
less its edge's ...` (`test_rivulet.cpp`). Confidence: medium; a real brim is not a perfect edge, and a dusty or
chipped one lets go sooner (not modelled).

**A rivulet's width and speed (theory).** A thin rivulet on a wall at α from the level, meeting the dry glass at β,
is a section of a parabola in the small-flux limit: `Q = 4 ρ g sin α β³ a⁴ / (105 μ)` (D. R. Duffy and H. K.
Moffatt, Chem. Eng. J. 60 (1995) 141–146, not read; S. K. Wilson and B. R. Duffy, J. Eng. Math. 42 (2002) 359–372,
eqs. 55–60, read, whose full form `F(ma)` is the law at any width on a wall under π/2). Held by `rivulet: its flux
is Duffy and Moffatt's small-flux limit ...`: the limit against the full form at `ma` 0.02 to 0.1 (within half a
percent). One as wide as its wall is round is that wall's falling film (Nusselt; R. B. Bird, W. E. Stewart and E. N.
Lightfoot, Transport Phenomena §2.2): its mean speed `g sin α h² / 3ν`. Confidence: medium for water on glass at a
few millilitres a second; nothing measured of a rivulet down a beaker was read.

**Two choices (design; no source).**
- `LEAST_BETA`, 5°: a liquid that wets glass wholly keeps no angle with it; its rivulet's angle with the dry glass
  (the lab's own, Stage 165) is taken at 5° at least. A smaller angle makes a wider, thinner, slower rivulet.
- `COMES_OVER`, 0.14 m/s: the law above has no inertia, so a great flow would run down faster than a fall. A
  rivulet's speed is held to what a fall from the brim would give, coming over at the speed of a millimetre's fall
  (about what a bulge some millimetres over its edge gives). At a few millilitres a second it binds; at a trickle it
  does not.
- `COAT_RATE_S`, 0.25 s (the user's second look, 2026-12-07): whether what comes over a brim beads or runs is judged
  by its rate over the last quarter second, a drop dripped into a full vessel coming over within one step. The brim's
  drop and the rate its drops become a stream at are the lip's laws (Tate's with Harkins and Brown's factor, Clanet and
  Lasheras: "Drops" above), at a rim of the liquid's capillary length; no number of their own.

## The room's water (Stage 256)

A room's air holds water vapour at a relative humidity: `x_steam = RH p_sat(T) / P`, where p_sat is the table's own
saturation pressure of water at the room's temperature (`bubbles::saturation_pressure`, from steam's and water's ΔfH°,
S° and Cp). The dry gases are scaled down by `1 − x_steam` in their own proportions. Every vessel opened into the room
takes the same air.
- **A teaching laboratory's humidity** (`ROOM_HUMIDITY_PCT`, `lab_impl.hpp`; a bench's `room.humidity_pct`): 45 %, a
  **design** value. It sits in the middle of the band that ordinary laboratories are kept in, and well above
  copper sulfate pentahydrate's threshold (below).
  - **Consulting-Specifying Engineer** (2014-01-22, "Designing laboratory ventilation systems", section "Lab
    considerations", read in full): "While a specific relative humidity is not identified in the various codes, it is
    usually maintained in the 30% to 60% range."
  - **University of Houston, Laboratory Design Guide** (Campus Design Guidelines and Standards, Section 12.0 A.01,
    revised 2016-07-27; its text read from the PDF): "ASHRAE also recommends that indoor relative humidity be
    maintained at or below 65% [ANSI/ASHRAE 2013b]. The EPA recommends maintaining indoor relative humidity between 30
    and 60% to reduce mold growth [EPA 2012]."
  - Not used: room data sheets that hold a laboratory to a tight band (ASHRAE's Laboratory Design Guide, NIH's Design
    Requirements Manual). Their figures could not be read here (compressed PDFs, or over the fetch's size limit), and
    an average university laboratory has no humidity control of its own.
- **Copper sulfate's hydrates against the room's water** (measured): Cotti et al. 2024, "Mechanism and Kinetics of
  Hydration of CuSO₄·H₂O in the Presence of an Intermediate Step", *Cryst. Growth Des.* 24 (24), 10082–10093
  (doi:10.1021/acs.cgd.4c00589; open access as PMC11660158, read in its text). Equilibrium water vapour pressures read:
  - at 25 °C, 10 mbar for 3–5 and 6 mbar for 1–3 ("the equilibrium water vapor pressures at 25 °C for the 1–3 (6 mbar)
    and 3–5 (10 mbar) transitions");
  - at 30 °C, 14 mbar and 9 mbar ("C1H is the stable phase when p_w < 9 mbar, C3H when 9 < p_w < 14 mbar and C5H when
    p_w > 14 mbar").

  The table's species give 10.23 and 6.89 mbar at 25 °C, and 14.83 and 10.10 mbar at 30 °C. The 3–5 equilibrium, the
  one that decides whether a crystal keeps its water, is within 6 %. The 1–3 equilibrium is within 15 %. At 20 °C the
  3–5 pressure is 7.0 mbar, 30 % of water's 23.4 mbar: the pentahydrate keeps its water in any air over about 30 %
  RH, and loses it in drier air. At 45 % RH, two grams in an open dish keep their 2.000 g a day; at 20 % RH they turn
  mostly to the trihydrate; in dry air (the rooms before this stage) to the trihydrate within hours.
- **Not modelled**: a lower hydrate taking its water back from humid air. The dehydration's rate is proportional to
  the higher hydrate held, so it stops at equilibrium but runs no further backwards. Also, a room's humidity does not
  change as the room is used: what a session's vessels give it is diluted into the room, as its carbon dioxide is.
- Held by `measured: copper sulfate's hydrates hold their water above the measured equilibrium vapour pressures, 10 and
  6 mbar at 25 C, 14 and 9 at 30 C (Stage 256)` (`native/tests/test_measured.cpp`), and by `room: blue crystals in an
  open dish keep their water a day ...` (`native/tests/game/test_room_humidity.cpp`).

## Ammonium sulfate (Stage 256)

(NH₄)₂SO₄(s), the white salt that a copper-ammonia liquor's ammonium and sulfate leave as it dries (the ammine
experiment's cake, `docs/TDD_256_ROOM_HUMIDITY.md` §2b).

- **ΔfH° and Cp** (measured): NBS 1982 (Wagman et al., *J. Phys. Chem. Ref. Data* 11, Suppl. 2), Table 18:N, p. 2-71.
  The page image was read; the PDF's text has no figures.
  - The cr row: ΔfH° −1180.85 kJ/mol, ΔfG° −901.67, S° 220.1 J/(mol K), Cp 187.49.
  - The ai row (the ions at infinite dilution): ΔfH° −1174.28, ΔfG° −903.14, S° 246.9, Cp −133.1.
- **S°** (calibrated): 224.91 J/(mol K).
  - NBS's own rows imply 219.93 through the dissolution (its printed 220.1 rounds that).
  - With 219.93 the model's saturation index at the CRC Handbook's solubility is −0.26. The CRC Handbook (p. 8-115,
    after Söhnel and Novotny 1985) gives 41.3, 42.1, 42.9, 43.3 and 43.8 % by mass at 0, 10, 20, 25 and 30 °C.
  - 4.98 J/(mol K) more brings it to saturation at 43.3 % at 25 °C (5.78 mol/kg). That is the convention of the ammine
    salt's (Stage 130): the solid's S° as the measured solubility needs. 5.78 mol/kg lies a little past Pitzer and
    Mayorga's 5.5 for the pair (1973; the table's NH₄⁺–SO₄²⁻ parameters).
  - The model then gives saturation index +0.004 at 42.9 % and 20 °C, and −0.0007 at 43.3 % and 25 °C.
- **Density** (measured): COD 1530066 (Hasebe 1981, *J. Phys. Soc. Jpn.* 50, 1266), orthorhombic Pnam, a 7.762, b
  10.612, c 5.979 Å, Z 4, V 492.492 Å³: 1.782 g/cm³ (the CRC Handbook's 1.77).
- **Its crystallizing** (design): ammonium chloride's rate and nucleation, themselves stand-ins (Stage 64). It
  dissolves at transport's pace.
- Held by `measured: ammonium sulfate saturates water at the CRC Handbook's 42.9 and 43.3 % by mass at 20 and 25 C
  (Stage 256)` (`native/tests/test_alum.cpp`).

## Basic copper sulfate (Stage 256)

Brochantite, Cu₄SO₄(OH)₆(s), the pale green basic sulfate a copper sulfate solution gives as its base or its ammonia
goes (`brochantite_crystallization`: 4 Cu²⁺ + SO₄²⁻ + 6 OH⁻). Rated, with no nucleation (design: ammonium sulfate's
growth a stand-in): in a solution it forms as it ages, over days, so it grows only on crystals of its own, which a
solution dried out at the activity model's range gives it (GAME_SPEC §8).

- **S°** (measured): Zittlau, Majzlan, Woodfield, Shi and Boerio-Goates, EMC 2012 abstract EMC2012-239 (from their
  heat capacities, 0.5–300 K): 343.1 ± 6.9 J/(mol K).
  - The same abstract gives ΔfH° −2158.1 ± 7.0 and ΔfG° −1819.2 ± 7.3 kJ/mol. These two are 30 kJ apart through its
    own S°, so they are not used together. A Goldschmidt 2012 abstract gives ΔfH° −2157.8.
- **ΔfH°** (measured, derived): NBS 1982, Table 36, p. 2-156, CuSO₄·3Cu(OH)₂ (brochantite) cr: ΔfG° −1817.7 kJ/mol.
  NBS prints no ΔfH° or S° for it; the same page has antlerite, CuSO₄·2Cu(OH)₂, at −1446.6. With Zittlau et al.'s S°
  and the elements' (NBS), ΔfH° = ΔfG° + T ΔfS° = -2187.1 kJ/mol. LLNL's thermo.dat has −2198.72.
- **Cp** (design): a Neumann–Kopp sum, CuSO₄'s 98.531 and three of Cu(OH)₂'s 87.85 J/(mol K): 362.08.
  Bissengaliyeva et al. 2013 measured it below 55 K only.
- **Density** (measured): COD 2006544 (Helliwell and Smith 1997, *Acta Cryst.* C 53, 1369; 296.2 K), monoclinic
  P2₁/a, a 13.0870, b 9.8350, c 6.015 Å, β 103.33°, Z 4, V 753.3 Å³: 3.988 g/cm³.
- **The check**: Cu₄SO₄(OH)₆ + 6 H⁺ → 4 Cu²⁺ + SO₄²⁻ + 6 H₂O, log K at 25 °C from the table's species: 15.32. The
  compilations, as PHREEQC's databases give them, are minteq.v4 15.222, wateq4f 15.34 and llnl 15.4363.
- Held by `measured: brochantite dissolves in acid at the compilations' log K, 15.22 to 15.44 at 25 C (Stage 256)`
  (`native/tests/test_alum.cpp`).

## Potassium sulfate and potassium hydrogen sulfate (Stage 297)

K₂SO₄(s) (arcanite) and KHSO₄(s) (mercallite): what alum's liquor leaves as it dries
(`docs/TDD_297_POTASSIUM_SULFATE.md`). The liquor's film on its beaker holds potassium, sulfate and hydrogen sulfate
ions. Without a solid to crystallize, it stood at the activity model's range in the room's humid air (Stage 256).

- **K₂SO₄: ΔfH° and Cp** (measured): NBS 1982 (Wagman et al., *J. Phys. Chem. Ref. Data* 11, Suppl. 2), Table 100:K,
  p. 2-335. The page image was read; the PDF's text has no figures.
  - The cr row: ΔfH° −1437.79 kJ/mol, ΔfG° −1321.37, S° 175.56 J/(mol K), Cp 131.46.
  - The ai row (the ions at infinite dilution): ΔfH° −1414.02, ΔfG° −1311.07, S° 225.1. The table's K⁺ and SO₄²⁻ rows
    sum to −1414.03 and 225.1: the heat of solution, 23.76 kJ/mol, is NBS's.
  - NIST-JANAF (Chase 1998), table K-017, the α phase at 298.15 K: ΔfH° −1437.706, S° 175.544, Cp 131.319. The two
    evaluations agree to 0.1 kJ/mol and 0.2 J/(mol K).
- **K₂SO₄: S°** (calibrated): 179.46 J/(mol K), 3.90 over NBS's.
  - Linke (*Solubilities*, 4th ed., vol. II, 1965, p. 296), g in 100 g of saturated solution, the solid K₂SO₄: 6.9
    (metastable) at 0 °C, 8.5 at 10, 10.0 at 20, 10.75 at 25, 11.5 at 30, 12.9 at 40, 14.2 at 50. Below 9.7 °C the
    monohydrate is stable (7.20 % at 0 °C); the tables do not hold it.
  - p. 297: Akerlof and Turck (1935), 0.6905 mol per kg of water at 25 °C (10.74 %).
  - The CRC Handbook (p. 8-113, after Söhnel and Novotny 1985): 7.11, 8.46, 9.95, 10.7, 11.4, 12.9, 14.2 % at 0, 10,
    20, 25, 30, 40, 50 °C. Read from an unofficial copy of a 2005 edition; Linke is the source used.
  - With NBS's S° the model's saturation index is −0.20 to −0.21 from 20 to 50 °C, −0.17 at 10 °C. The pair's Pitzer
    parameters (Pitzer and Mayorga 1973, K⁺–SO₄²⁻) are measured to 0.7 mol/kg, and the saturated solution is 0.69.
  - The calibration brings it to saturation at Akerlof and Turck's 0.6905 at 25 °C, as ammonium sulfate's and the
    ammine salt's (Stages 256, 130). Then: +0.066 at 0 °C (metastable; Linke's and the CRC's figures are 0.04 apart in
    the index), +0.038 at 10, +0.009 at 20, +0.001 at 25, −0.003 at 30, −0.005 at 40, +0.005 at 50.
- **K₂SO₄: density** (measured): COD 2101318 (Ojima et al. 1995, *Acta Cryst.* B 51, 287; 296 K), orthorhombic Pmcn,
  a 5.7704, b 10.0712, c 7.4776 Å, Z 4, V 434.56 Å³: 2.664 g/cm³ (Handbook of Mineralogy, arcanite: 2.66).
- **KHSO₄: ΔfH°** (measured): NBS 1982, Table 100:K, p. 2-337, the cr row: ΔfH° −1160.6 kJ/mol, ΔfG° −1031.3,
  S° 138.1, no Cp. The ai row: ΔfH° −1139.72, S° 234.3.
- **KHSO₄: what it is in water.** It dissolves incongruently (Linke pp. 297–298, after D'Ans 1909 and 1913,
  Stortenbecker 1902). At 25 °C the system K₂SO₄–H₂SO₄–H₂O has, as acid rises, the fields of K₂SO₄, K₃H(SO₄)₂, an
  acid salt Ky of undetermined composition, and KHSO₄. D'Ans's invariant points, in mol of K₂SO₄ and of H₂SO₄ in 1000 g
  of saturated solution: K₂SO₄ + K₃H(SO₄)₂ at 1.27 and 1.31; K₃H(SO₄)₂ + Ky at 1.33 and 1.99; Ky + KHSO₄ at 1.04 and
  2.35. KHSO₄ itself stands only where the acid is some 2.3 times the potassium sulfate or more; its tabulated
  solubility in water (Linke p. 299, 34.0 % at 25 °C) is not its own equilibrium. Neither K₃H(SO₄)₂ nor Ky has a
  standard ΔfH° or S° that was found; KHSO₄ stands for the acid salts.
- **KHSO₄: S°** (calibrated): 153.10 J/(mol K), 15.00 over NBS's, so that it saturates at D'Ans's Ky + KHSO₄ point
  (ionic strength 6.3), where NBS's S° gives −0.78. (Stage 321, with the mixing terms; until then 148.07, 9.97 over
  NBS's, which gave −0.52.)
- **KHSO₄: Cp** (measured, low confidence): Tahoon et al. 1994 (*Acta Phys. Pol.* A 86, 349, Fig. 2), a flash
  method: some 1000 J/(kg K), nearly constant from 30 to 90 °C, read from the figure: 136 J/(mol K), ±15 %. A
  Neumann–Kopp sum (K₂SO₄'s 131.46 and H₂SO₄(l)'s 138.91, halved) gives 135.2. NBS, JANAF and the WebBook give none.
- **KHSO₄: density** (measured): COD 4306604 (Swain and Guru Row 2008, *Inorg. Chem.* 47, 8613; 294 K), orthorhombic
  Pbca, a 8.4150, b 9.7960, c 18.9668 Å, Z 16, V 1563.5 Å³: 2.314 g/cm³ (Handbook of Mineralogy, mercallite: 2.31).
- **In the acid** (a limit, Open): at D'Ans's K₂SO₄ + K₃H(SO₄)₂ point (ionic strength 5) potassium sulfate's index
  is +0.30 where it is saturated. The activity model holds no mixing terms (Pitzer's θ and ψ), and its K⁺–SO₄²⁻ pair
  is measured to 0.7 mol/kg. Each point still lies in its own salt's field: potassium hydrogen sulfate is at −0.44
  at the first, potassium sulfate at −0.35 at the second.
- **Their crystallizing** (design): ammonium sulfate's growth and nucleation (themselves stand-ins). They dissolve at
  transport's pace.
- Held by `measured: potassium sulfate saturates water at Linke's 6.9 to 14.2 % by mass from 0 to 50 C, Akerlof and
  Turck's 0.6905 mol/kg at 25 C (Stage 297)`, `measured: in sulfuric acid at 25 C potassium sulfate saturates at
  D'Ans's K2SO4 + K3H(SO4)2 point, potassium hydrogen sulfate at his KHSO4 + Ky point (Stage 297)`, `measured:
  potassium sulfate's and potassium hydrogen sulfate's densities are their crystal cells', COD 2101318 and 4306604,
  and potassium sulfate's heat of solution NBS's (Stage 297)` and `a solution dried out: the film alum's liquor leaves
  on its beaker ... (Stage 297)` (`native/tests/test_alum.cpp`).

## The ammine salt's wash (Stage 256)

A design of the bench (`benches/ammine.json`, the "wash" bottle). The cake is washed with 1:1 concentrated ammonia
and ethanol, then with ethanol. Its ammonia keeps the copper as its tetrammine while the liquor is washed out.
- A lab procedure (Scribd, "Tetraamminecopper(II) Sulfate Synthesis", Experiment 1): "prepare 20 mL of a solution by
  combining 10 mL each of concentrated (15.0 M) ammonia and 95% ethanol", chilled, used in small portions to wash the
  crystals on the funnel.
- Patent RU2251528C1: the crystals washed with 1:1 ethanol and 25 % ammonia, then with 1:1 ethanol and diethyl ether.
- The bottle: 25 mL of 15 M ammonia (0.90 g/mL: 22.5 g, of it 0.375 mol NH₃, 28 % by mass, and 16.1 g of water) and
  25 mL of ethanol (19.7 g). Pure ethanol stands for 95 %, and room temperature for chilled.

## The ammine salt's liquor and its drying (Stage 256)

What the preparation needs, read from the sources (a survey for the stage, by reading in full: Brauer 1965 vol. 2
p. 1021; Biltz and Hall 1909, Laboratory Methods of Inorganic Chemistry, §126 p. 170; Horn and Taylor 1904, Amer.
Chem. J. 32, 253–285; Mellor, Comprehensive Treatise vol. 3, pp. 251–254; the teaching manuals of Gustavus Adolphus
(2004), Kingsborough, HBCSE, IGNOU, Edexcel CP12, WikiEducator and CUHK; Sciencemadness thread 157620, woelen; Gluon's
lab blog):
- **No dry room.** Every source makes it in an ordinary teaching lab. Brauer and Biltz wash on the suction funnel
  with 1:1 concentrated ammonia and alcohol, then alcohol, then ether, and dry it "by suction" (Brauer), "at the
  laboratory temperature" (Biltz). Gluon washes with 25 % ammonia, ethanol, then 15 mL of acetone; woelen with the
  ammonia-ethanol, then ether, after which the crystals dry "in just a few minutes". The last wash's purpose is the
  drying: a volatile liquid that carries the ethanol off.
- **Cold things become wet** (woelen): a cake chilled by its washes and by the air drawn through it takes up the
  room's water as dew. The model's cake, its acetone drawn off, falls to about −1.5 °C and takes up some 86 mg of
  dew, which it gives up again as it warms, about half an hour.
- **Never water**: the salt dissolves at about 18 g in 100 g and hydrolyses in dilution to a basic salt (Horn and
  Taylor; Mellor). In moist air it turns green, to ammonium sulfate and basic copper sulfate (Kühn, via Mellor):
  brochantite's composition (Stage 256's two solids).
- **Yields**: Biltz "almost quantitative", IGNOU 96 %, Gluon 76 %, CP12's worked example 81 % (and over 100 % from a
  damp cake). The model's: 79 %.
  (Stage 1135) The model's: 96 %, once a trace of acetone's vapour no longer moves its liquor off the measured
  dielectric constant. None of these is the lab's recipe (`docs/TDD_1135_THIRD_LIQUID.md` §5): Gluon's 76 % is one
  measured preparation, CP12's 81 % a worked example, IGNOU's 96 % of a kind not known.
- **The acetone bottle** (`benches/ammine.json`, "acetone"): 150 g in a 500 mL bottle, design; 10 g poured for the
  wash, as Gluon's 15 mL (11.8 g). Acetone's vapour pressure, 24.6 kPa at 20 C, is the liquids' table's (Stage 207).

**The ammines' pair with sulfate** (`solutions.json` pairs, Cu(NH₃)ₙ²⁺ with SO₄²⁻, n = 1 to 4): copper sulfate's
Pitzer and Mayorga 1974 parameters (β0 0.2358, β1 2.485, β2 −47.35, no C-phi), design. None is measured for an
ammine; the 2:2 sulfates' are alike (magnesium's, zinc's, nickel's in the same table). Without it the ammines had
Debye and Hückel's term alone, which past an ionic strength of 5 sets a 2:2 salt's activities far too low: the cake's
dew dissolved 112 mg of the salt into 90 mg of water (the measured solubility gives 16 mg), and the lower-ammine
liquor left at I ≈ 19 held its water at an activity of 0.45, never to dry. With the pair, the salt's S° is
calibrated again (385.50, above) to the same solubility. Held by `measured: tetraamminecopper(II) sulfate saturates
water at Brauer's 18.5 g in 100 g at 21.5 C (Stage 130)` (`native/tests/test_alum.cpp`) and by the experiment's
strict play (`native/tests/game/test_alum_lab.cpp`: yield over 75 %, the cake dry to 5 mg). Weak: an analogue.

## ISCC-NBS colour names (Stage 273)

GAME_SPEC §13.18 (its second part), D29. Read 2026-12-07. `data/colour/`, `data/colour_names.json`;
`lab/colour_names.hpp`; `tools/colour_names.py`. The user chose (2026-12-07) public-domain US-government sources and
the game's own conversion over Centore's published sRGB centroids (share-alike terms on a repository with no licence).

**The names (measured: a standard).** K. L. Kelly and D. B. Judd, *Color: Universal Language and Dictionary of Names*,
NBS Special Publication 440 (1976), **read**: p. A-7 Table 1 (13 / 29 / 267 divisions), p. A-13 §5-§7 (each Level 3
block carries its Level 2 block's hue name; gray holds light, medium and dark gray alone), p. A-14 Table 2 and p. A-15
Table 3 (the 13 generic and 16 intermediate hue names: Level 2's 29), p. A-12 Figure 10 (the "-ish" neutrals with
their hue). A Level 3 block's Level 2 name by that rule: "pinkish white" pink, "olive gray" olive, "bluish black"
blue; block 33, brownish pink, has no Level 2 group stated and is put under yellowish pink, as Agoston (1987) and
Centore's designators do (a judgement).

**The centroids (measured).** K. L. Kelly, "Central Notations for the Revised ISCC-NBS Color-Name Blocks", J. Res.
NBS 61(5), 427-431 (1958), RP2911, Table 1 on pp. 428-430, **read** from the page images of the NIST scan (its text
layer is damaged), all 267 rows (`data/colour/kelly_1958.csv`: hue, value, chroma; 120 peripheral, Kelly's asterisk,
estimated graphically). Compared with both of P. Centore's transcriptions (2016): 262 rows agree; kept as Kelly
printed them where they differ: block 11 vivid red 5R 4/15 (a transcription has 5R 4/1.5), 124 deep olive green
5.0GY 2.4/7.1, 198 very light purplish blue 7.0PB 7.8/6.1 (the hue's tenths digit unprinted: 7.0 as its neighbours
202-203), 222 light purple 6.0P 6.5/7.2 (printed "7/2"), 238 not peripheral (a stray mark). Kelly's white and light
and medium gray are printed 3.0Y at chroma 0.06 and kept so.

**The conversion's table (measured).** S. M. Newhall, D. Nickerson and D. B. Judd, "Final Report of the O.S.A.
Subcommittee on the Spacing of the Munsell Colors", J. Opt. Soc. Am. 33(7), 385-418 (1943): the Munsell renotation,
CIE 1931 x, y under Illuminant C and Y (relative to smoked magnesium oxide), from RIT's Munsell Color Science
Laboratory (rit-mcsl.org/MunsellRenotation, downloaded 2026-12-07): `real.dat` (the real colours, 2734 rows; sha256
493f6880...3117) as `data/colour/munsell_real.csv`, and `all.dat` (with RIT's extrapolation to values 0.2-0.8 and 10,
4995 rows; sha256 0eb560b5...01b6) as `data/colour/munsell_all.csv` (whitespace to commas, nothing else). The
conversion reads `all`: five of Kelly's centroids lie below value 1 (blocks 24, 65, 114, 157) or above 9 (white).

**The conversion (not fitted).** A value's luminance factor by ASTM D1535's polynomial (the renotation's Y times 0.975,
relative to the perfect diffuser; held: at every whole value of the table to 0.06 %); chromaticity linear in chroma
(chroma 0 Illuminant C's own), in hue between 2.5-step neighbours, and in value between the grid's values about it,
past a hue's last chroma extrapolated from the last two; to XYZ, Bradford-adapted from C to D65. Held by
`colour_names_source` (the renotation's every point comes back to itself; D1535 against the table; the file is what
the tables make; its self-test) and `measured: every ISCC-NBS block's centroid ...` (each centroid named by its own
Level 2 name). Confidence: high for the names and the centroids as Kelly gave them (the peripheral ones are his
estimates); the linear interpolation between the renotation's points is coarser than ASTM D1535's own (radial in
chroma), about one CIELAB unit, small beside the blocks' sizes. A colour is named by its nearest centroid, not by the
blocks' boundaries (which SP 440 draws in Munsell space): near a border a colour may take the neighbour's name.

## Boiling points of solutions (Stage 282)

`docs/TDD_282_CANON.md`; GAME_SPEC §8, §10. Fetched 2026-12-07.

| Value | Used | Source and fit | Gate | Confidence |
|---|---|---|---|---|
| Solutions' boiling points | none: through the water's activity (Pitzer's, §10), as their freezing points (Stage 71) | Clarke and Glew, "Evaluation of the thermodynamic functions for aqueous sodium chloride from equilibrium and calorimetric measurements below 154 °C", *J. Phys. Chem. Ref. Data* 14, 489 (1985), Table 18A at 101.325 kPa: pure water 100.000 °C; NaCl 0.5 mol/kg 100.469, 1.0 mol/kg 100.960, 2.0 mol/kg 102.037 °C. The model's elevation, where water's vaporisation to steam at its standard stops being spontaneous: 0.472, 0.961, 2.027 K (within 0.7 %); the experiment `boiling_point` reads 0.97 K where its solution's line first goes flat beside its water's (a little of the water boiled off by then) | `measured: sodium chloride solutions boil at Clarke and Glew's points, their elevation within 3 % at 0.5, 1 and 2 mol/kg (Stage 282)` | high |

## Mixed electrolytes (Stage 321)

Pitzer's mixing terms (GAME_SPEC §10, Mixed electrolytes), added to the activity model's pairs. There are three:
- **θ**, for two ions of one sign;
- **ψ**, for those two with an ion of the other sign;
- **E-θ**, the unsymmetrical mixing of unlike charges of one sign. It follows from A_phi alone.

**Source, θ and ψ.** PHREEQC v3's `pitzer.dat` (github.com/usgs-coupled/phreeqc3, database/pitzer.dat), sections
-THETA and -PSI. These are Harvie, Moller and Weare 1984's set (Geochim. Cosmochim. Acta 48, 723) with the later
entries its "ref. 3" marks. The game takes every entry whose ions it has: 21 θ and 49 ψ. Each is its A0, its value at
25 °C. The temperature terms of seven entries (A1 to A4) are left out, as every pair's are.

Why one set whole: θ and ψ are fitted together with their set's binary pairs and its bisulfate constant, and the sets
disagree. For example:
- ψ(H⁺, K⁺, SO₄²⁻) is 0.197 in HMW84 and −0.0058 in THEREDA.
- θ(Cl⁻, SO₄²⁻) is 0.02 in HMW84 and 0.03 in Pitzer 1991 and `pitzer.dat`.

The game's acid pairs and its bisulfate constant are already `pitzer.dat`'s (Stage 63), so its mixing terms come
from `pitzer.dat` too. HMW84 itself is not open. Its values were checked through PHRQPITZ (Plummer et al. 1988, USGS
WRI 88-4153, Attachment C) and THEREDA's HAR/MOL1984 entries, which agree.

**E-θ.** Pitzer 1991 (Activity Coefficients in Electrolyte Solutions, 2nd ed., CRC), Appendix B:
- x_ij = 6 z_i z_j A_phi √I
- Eθ = z_i z_j / (4I) [J(x_ij) − J(x_ii)/2 − J(x_jj)/2]
- Eθ′ = dEθ/dI

J is Harvie's Chebyshev fit, Table B-1: the same 42 coefficients as PHREEQC's `AKX`. The fit's check values,
J(1) = 0.116437 and J′(1) = 0.160527, are matched within 2e-6. Pitzer 1975's closed form (J. Solution Chem. 4, 249,
eq. 47, its constants 4.581, 0.7237, 0.0120 and 0.528) is matched within its stated 2 % for x of 0.05 and above. As
in PHREEQC, E-θ acts between every two ions of one sign and unlike charges, whether or not a θ is listed for them.

**What it is held to (25 °C).**

| System | Source | Points | Model |
|---|---|---|---|
| HCl and NaCl, 50:50 mixtures, I 0.2 to 3 | Lietzke and Stoughton 1963 (ORNL-3471), Table IV, from Harned's cells | ln γ from each salt alone to the mixture | within 0.008 |
| NaCl in HCl, to 6.0 mol/kg of acid | Ingham 1928 (Linke 1965, vol. II, p. 962), mol/L with each density | saturation index | within 0.02; without mixing, to −0.09 |
| KCl in HCl, to 7.2 mol/kg | Linke vol. II, p. 116, smoothed | saturation index | within 0.07 |
| NaCl with Na₂SO₄ | Chrétien 1929 (Linke vol. II, p. 982): the NaCl + Na₂SO₄ point and NaCl's field | saturation index | within 0.003 |
| K₂SO₄ in H₂SO₄ | D'Ans's K₂SO₄ + K₃H(SO₄)₂ point, 25 °C; Babajewa's field, 30 °C (Linke vol. II, pp. 296–298) | saturation index | −0.03; within 0.08 |
| CuSO₄·5H₂O in H₂SO₄, to 6.25 mol/kg | Bell and Taber 1908, Foote 1915 and 1919 (Linke 1958, vol. I, p. 970) | saturation index | within 0.11 (Cu²⁺–HSO₄⁻ β0 calibrated on them) |

Druzhinin and Shepelev 1956's NaCl–HCl points (Linke vol. II, p. 963) are not used. They put 0.5 to 1.5 mol/kg more
salt in the acid than Ingham's, Herz's and Masson's on the same pages.

**Cu²⁺–HSO₄⁻ β0 0.60 (calibrated).** No θ(Cu²⁺, H⁺) or ψ for copper was found in any open source. Baes, Reardon and
Moyer 1993 fitted them, but their values are in the paper's full text only. β0 alone is fitted to the pentahydrate's
three points in acid, as the minimax:

| β0 | 1.49 mol/kg | 3.80 mol/kg | 6.25 mol/kg |
|---|---|---|---|
| 0.59 | +0.096 | −0.110 | −0.107 |
| 0.60 | +0.109 | −0.077 | −0.054 |
| 0.61 | +0.122 | −0.045 | −0.001 |

Water's own point, 1.419 mol/kg, reads +0.020 throughout.


## A neutral solute (Stage 850)

GAME_SPEC §10 "A neutral solute". Sucrose's own Pitzer terms, `data/solutions.json` `mixing.neutral`: lambda 0.1182
kg/mol and mu −0.00286 kg²/mol² (phi − 1 = lambda m + 2 mu m², ln gamma = 2 lambda m + 3 mu m²).

- **Fitted to** water's activity over sucrose solutions at 298.15 K, 0.43 to 5.4 mol/kg, 26 points (doi
  10.1016/j.fluid.2016.12.024), read as Chemeo's compilation gives them (https://www.chemeo.com/mid/11-166-f/Sucrose_Water),
  by least squares in a_w. Within 0.0011 in a_w of its own points; phi at 1 mol/kg 1.112 (the four sets' points near 1
  mol/kg average 1.12). Robinson and Stokes' table (the inbox's q348 choice) is not openly readable: the open sets fit, and
  three more check.
- **Checked against three sets it was not fitted to** (ctest `chem_tests`, "measured: sucrose: water's activity at 25 C
  against three sets it was not fitted to"): doi 10.1016/j.jct.2017.08.023 (8 points, 0.56 to 1.07 mol/kg) within 0.0005,
  10.1021/acs.jced.9b00694 (8 points, 0.83 to 2.35 mol/kg) within 0.0021, 10.1021/acs.jced.7b00682 (7 points, 0.52 to 1.03
  mol/kg) within 0.0007. The gate holds each within 0.0025, the fitted set within 0.0015.
- **Not modelled** (§20): its terms with ions (lambda_nc, lambda_na), so sucrose in a salt solution is its own and the
  salt's apart; its change with temperature (25 C's at every temperature); past 5.4 mol/kg (sucrose saturates near 6.2)
  extrapolated.

## Steam over a mouth (Stage 369)

GAME_SPEC §11, Steam over a mouth. Read 2026-12-09. `lab/cloud.hpp`. What a mouth sends out, and the mixture's
saturation, are the lab's own (the exchange's law, Stage 50 and 111; the table's evaporation, as Stage 45's water);
the numbers below are the plume's and the fog's. One number is in `data/`: the fog's scatterer.

**The plume (Stage 319's `lab::plume`; and a measured buoyancy).** What rises over a mouth is one plume with all the
heat that rises: Heskestad's Gaussian plume of Stage 319 (Heat shimmer, above; `data/plume.json`), its heat the same
through every height. What the mouth sends is a tracer on it, its share on the axis the moles it sends a second over
the plume's flux by its own profiles (`Rise::share_at`). Its heat: a heater's gas past the vessel (a Bunsen's methane
burnt with the air it takes, CH₄ + 2 O₂ + 7.52 N₂, 10.52 mol of gas a mol and 2 of water; a spirit burner's ethanol,
16.28 and 3: stoichiometry), and the mouth's gases' heat and lightness, or water's measured buoyancy where it is more.
**β = 5.3**: N. Fourcade, F. Poydenot, P. Langlois, F. Barbe, N. Sinnathamby, P. Claudin and B. Andreotti, "Size and
shape of condensing steam jets and plumes", arXiv:2609.14787 (2026; read in full, its main text, 2026-12-10): a
condensing steam plume's buoyancy flux B = βgṁ, measured two ways (a horizontal jet's trajectory, the speed profiles'
collapse), "slightly more than half" its most of 8.5 with all the steam condensed: its heat, its lightness and the
latent heat its partial condensation releases. As heat for `lab::plume`: βṁc_pT_room. **Their cloud's length** (their
Eq. 8, a plume's), ℓ = (2ρ∞ṁ² / (3π²βρ_s³λ⁴gΦ³))^(1/5), λ = 0.07 their spread, Φ where the mixture leaves
saturation: held by `steam: what rises is one plume ...` (`test_steam_cloud.cpp`) at their conditions (pure steam at
106 °C, 0.15, 0.22 and 0.55 g/s, a room at 20 °C and 45 % RH): the cloud's length goes as their ṁ^(2/5) (the three's
ratios to theirs within 1 % of each other) and is 0.63 of theirs (held within 40 %). The difference is the plume's
spread: `lab::plume`'s widths are Heskestad's (a fire plume's, 0.14ζ its temperature's 1/e radius), wider than their
steam plume's λ, so it takes in the room's air faster and its fog ends lower (GAME_SPEC §20). Confidence: medium.

**The puffs (measured, not read this stage; and design).** The concentration on a round plume's axis fluctuates by
about **0.4** of its mean (root mean square; P. N. Papanicolaou and E. J. List, J. Fluid Mech. 195 (1988) 341–391, as
commonly cited; not read this stage). Reached over a mouth's diameter, in three harmonics of amplitudes 1.2, 0.6 and
0.35 (normalised), and a sway of a quarter of the plume's width: design, for the look. The frequency is Cetegen and
Ahmed's 1.5/√D at the mouth's diameter (A flame moves, Stage 314, above).

**The fog (theory, and a measured scaling).** Droplets far larger than the wavelength extinguish twice their
cross-section (the extinction paradox: H. C. van de Hulst, Light Scattering by Small Particles, 1957), and water
absorbs nothing in the visible (Hale and Querry's k, the lab's own): a single-scattering albedo of 1, g 0.85 as
bubbles' (above) and as cloud droplets' near 0.85. Their size: each droplet grows on one of the room's air's
condensation nuclei, so their diameter is the water condensed over their number, d ∼ (ρ_ℓ / (Ψρ_water))^(1/3)
(Fourcade et al. 2026, above: their Eq. 1, the scaling of their phase Doppler measurements, 0.5 to 22 µm). **Ψ =
6.4e9 m⁻³**: their filtered chamber's count, the cleaner end of theirs (incense-laden air 1.3e12); the room's air
brings them (a share 1 − s of the mixture), the steam none. Their measured diameters and the scaling's prefactor are
in their supplement, not read (its fetch was refused, 2026-12-10): the prefactor taken as 1 (a droplet the condensed
water's volume over the nuclei's number). Their length (above) does not depend on Ψ; the fog's depth does, as Ψ^(1/3).
Before (Stage 369's first look): one radius of 5 µm, design, the fog as at a Ψ of some 2e9 at a gram of water a cubic
metre. **SEEN**, 1e-3 of optical depth: design, what the eye cannot tell from none, where the cloud's box ends.

## Activities with temperature (Stage 341)

The activity model's change with temperature (GAME_SPEC §10, The excess with temperature): the Debye–Hückel slope's,
each pair's and each mixing term's. Every change is fitted, when a table is made, to the excess's two functions of T,
u(T) and v(T), over 0 to 100 °C. That keeps the excess's enthalpy straight in T, and with it a cell's temperature a
closed form of its energy (`docs/TDD_341_ACTIVITIES_WITH_TEMPERATURE.md`).

**A_φ.** Archer and Wang 1990 (J. Phys. Chem. Ref. Data 19, 371), Table 5, at 0.1 MPa: A_φ at 0, 10, 20, 25, 30, 40,
50, 60, 70, 80, 90 and 100 °C (`data/solutions.json`, `a_phi_by_temperature`). Its change from the 25 °C row is taken
as a share of the data's a_phi (0.392, Pitzer and Mayorga's: every pair was fitted with it). As the excess takes it,
A_φ is within 1.5 % of the table's at every row. Water's own A_φ from Malmberg and Maryott's dielectric constant and
Kell's density was tried first: its slope at 25 °C was 3.6 % under the table's, so it was not used.

**The pairs' and the mixing terms' changes.** Each is its source's own change from 25 °C,
A1 (1/T − 1/Tr) + A2 ln(T/Tr) + A3 (T − Tr) + A4 (T² − Tr²) + A5 (1/T² − 1/Tr²), Tr 298.15 K (`"t"`: a pair's
beta0, beta1, beta2 and c_phi; a θ's or ψ's own). The game's 25 °C values are kept as they are.
- **PHREEQC v3's `pitzer.dat`** (github.com/usgs-coupled/phreeqc3, database/pitzer.dat), -B0, -B1, -B2, -C0,
  -THETA and -PSI, A1 to A5 as written: 16 pairs (NaCl, KCl, HCl, NaOH, Na₂SO₄, K₂SO₄, the carbonates and
  bicarbonates, MgCl₂, CaCl₂, LiCl, SrCl₂, BaCl₂, CaSO₄, MgSO₄) and 11 mixing terms.
- **Silvester and Pitzer 1978** (J. Solution Chem. 7, 327), Tables I and II, through pytzer's transcription: the
  first derivative at 25 °C, P′, carried as A1 = −P′ Tr² (a slope alone known: its heat held constant, no heat
  capacity of its own; as A3, linear in T, it implied one no source gave, and took a hot KNO₃ brine's heat capacity
  below nought), for NH₄Cl, NaNO₃, KNO₃, KI, NaI, KH₂PO₄, the nitrates of Mg, Ca, Sr and Ba, and
  CuCl₂. Table II's 2:1 salts are unscaled (3/4 for β, 3/2^{5/2} for Cφ); pytzer's Cφ conversion for them is a factor
  of 2 off and is corrected.
- **Höffler 2017** (copper sulfate solutions' Pitzer parameters, Table 11): CuSO₄'s β0′, β1′ and β2′ (3.43e-4,
  1.269e-2 and −0.437 per K), carried as A1 the same way; its Cφ′ is left out.

**The fit.** Least squares to u and v at every 5 °C from 0 to 100 °C (A_φ at the table's rows). Against
`pitzer.dat`'s own model for NaCl (A_φ from Archer and Wang), ln γ± is within 0.012 from 0.1 to 6 mol/kg and 0 to
100 °C, about 1 % in γ±. Taking the slope and curve at 25 °C instead puts it 0.06 off at 6 mol/kg and 100 °C. Every
parameter's fitted change is within 15 % of its own change over the range, or within 1e-4.

**The range.** The temperature fits hold to about I = 6 (pitzer.dat's to about 6 mol/kg of NaCl, Silvester and
Pitzer's mostly under it). Past them the slope and curve are taken with the solvent made up smoothly to an edge at
I = 10 (`WARM_MOST_IONIC_STRENGTH`): the water counted is n_eff = (n⁸ + n_edge⁸)^⅛, one function of the amounts, so the
excess stays a true function of state (Gibbs–Duhem, the second law) as a brine boils down. NaCl at 6 mol/kg is then
within 0.012 of pitzer.dat's as above, and every neutral salt's brine at I 1, 6, 20 and 60 keeps at least 98 % of its
own heat capacity, wherever that is positive.

**Pairs with no temperature source** keep their 25 °C values at every temperature
(`docs/TDD_341_ACTIVITIES_WITH_TEMPERATURE.md`, §7).

## Flocs (Stage 316)

A precipitate's fine grains clump into flocs, which fall in minutes where the grains alone would take a day
(GAME_SPEC §11, A precipitate's flocs; `lab/flocs.hpp`, `data/flocs.json`).

| What | Value | Source | Held by |
|---|---|---|---|
| A metal hydroxide's flocs' fall | iron(III) hydroxide's 0.90 to 1.89 mm/s (1.42 ± 0.30, n 12); aluminium's 0.29 to 1.61 mm/s; 50 and 100 mg/L of the metal brought to pH 4.5 to 6.5 by 2 M NaOH, 30 s at 300 rpm, 30 min at 50 rpm in a 2 L jar, settled about 20 °C in a 65 × 65 mm column, the interface's fastest fall | Guerra, Valenzuela, Rámila and Cattaneo (2022), *Water* 14, 2231, §2.2–2.3, §3.1 and figure 2 | `measured: a metal hydroxide's flocs fall at what Guerra and others measured them to, 20 C` |
| The floc's cap | 0.995 mm: where flocs of the lab's iron(III) hydroxide grains (0.3 µm, 3.65 g/cm³), of fractal dimension 2.2, settle together at 100 mg/L of iron (hindered, the row below) at iron's mean, 1.42 mm/s (calibrated); aluminium's flocs that size settle at 0.66 mm/s, within its range | from the row above | the same |
| The slow stir's shear | 30 s⁻¹: a 2 L jar's paddle at 50 rpm, the order jar testers' G-against-rpm charts give (design) | — | the same |
| A floc's fractal dimension | 2.2 (design: reaction-limited cluster aggregation's 2.1 to 2.2, within Kranenburg's 1 to 3 for natural flocs; 2.1 left a cloud's flocs to run away to their cap in seconds, the user's second look) | Lin, Lindsay, Weitz, Ball, Klein, Klein and Meakin (1989), *Nature* 339, 360; Kranenburg (1994), *Estuarine, Coastal and Shelf Science* 39, 451 | `flocs: a grain's fall is Stokes' ...` |
| The cap against stirring | as G^−0.5 past the slow stir's (design) | Parker, Kaufman and Jenkins (1972), *J. Sanit. Eng. Div. ASCE* 98, 79 | `flocs: Smoluchowski's Brownian rate alone ...` |
| Cohesive grains | finer than some 20 µm stick when they meet; 1 / (1 + (d / 20 µm)⁴) of meetings (design) | Winterwerp and van Kesteren (2004), *Introduction to the physics of cohesive sediment in the marine environment* | the same |
| Differential settling | a floc falls past its like neighbours at half its speed (design) | Smoluchowski's kernel, π (d/2 + d/2)² Δv | the same |
| A grain's or floc's fall | w = R g D² / (C1 ν + (0.75 C2 R g D³)^½), C1 18, C2 1.0 (natural grains) | Ferguson and Church (2004), *J. Sedimentary Research* 74, 933 | `flocs: a grain's fall is Stokes' ...` |
| Hindered settling | flocs filling φ of the liquid settle together at (1 − φ)^4.65 of their free fall (Re < 0.2), φ = φ_s (d/d₀)^(3−D) their own share | Richardson and Zaki (1954), *Trans. Inst. Chem. Eng.* 32, 35 | `flocs: zone settling: crowded flocs are hindered ...` |
| Hindered settling, several sizes (Stage 513) | each size falls at (1 − φ)^4.65 of its own free fall, φ every size's share together; a size none of which is left over its front | Richardson and Zaki's exponent at the total share: Lockett and Al-Habbooby (1973), *Trans. Inst. Chem. Eng.* 51, 281 | `fronts: *` (`native/tests/game/test_fronts.cpp`): the law against its exact answers; no new number |
| A network's drainage | near filling the liquid, its flocs settle as Darcy's flow drains up through their network: w = κ Δρ₀ φ_s g / μ, κ = ε³ m² / (180 (1 − ε)²) a randomly packed bed's (ε 0.37), its mesh m the flocs' size where they fill the liquid, d₀ φ_s^(−1/(3−D)); weighted φ^4.65 against the hindered fall's (1 − φ)^4.65, the faster taken | Kozeny (1927), Carman (1937), *Trans. Inst. Chem. Eng.* 15, 150; ε of random close packing of spheres | the same |
| A sludge's bulk and packing | flocs come to lie at their own share (d/d₀)^(D−3), and their sludge packs as its network drains (its top h = S/φ falls at w(φ)), to a heap's packing 0.5 at most (design: lab/contents.hpp's heap) | from the row above | the same; `flocs: zone settling: a cloud settles by height ...` |
| A clumped cloud's haze | a floc of fractal dimension D over 2 shades its own cross-section, (d/d₀)^(2−D) of its grains' apart (design: a fractal's projected area, D > 2) | — (a fractal's projection: its grains' cross-sections add where D < 2, its own disc's where D > 2) | `flocs: zone settling: a cloud settles by height ...` |

Smoluchowski's rates for like flocs: Brownian 8kT/3μ, the shear's (4/3) G d³, the falling's π d² × 0.5 v; a floc of k
grains gains ½ × sticks × rate × n grains a second (n the liquid's grains a m³); its size d₀ k^(1/D), its excess
density Δρ₀ (d/d₀)^(D−3) (Kranenburg). It grows to the smaller of the shear's cap and where its flocs fill the liquid,
φ (d/d₀)^(3−D) = 1 (a gel). Crowded, they settle together (zone settling, the user's choice at the second look): hindered,
or as their network drains, onto a sludge as bulky as they are, which packs ever slower. Tambo and Watanabe's (1979) floc density function for aluminium flocs and the Jarvis (2004)
thesis's ferric flocs' fractal dimensions were sought and could not be read (scans; a 403): the fractal dimension is
design, and the cap is calibrated to the measured fall with it.

## A wet solid (Stage 1167)

`data/flocs.json` `drained`: what a bed's pores keep when the liquid over it has run off (GAME_SPEC §11 A wet solid;
`docs/TDD_1167_WET_SOLIDS.md`). Read 2026-12-24.

| Quantity | Value | Source | Class |
|---|---|---|---|
| The height the pores stay full to | 0.275 σ cos θ / (ρ g √K) | Brownell and Katz, as Gala and Chiang's review gives them, DOE/ET/14291-1 (osti.gov 6995919), eq 25, p. 24 | measured |
| The film past it, a share of the pores | (K ρ g / σ cos θ)^−0.264 / 86.3 | the same, eqs 24 and 26 | measured |
| The two joined | by the bed's height, full under and film over | the same, eqs 22 and 23 | measured |
| The bed's permeability K | ε³ d² / (180 (1 − ε)²) | Kozeny and Carman ("Flocs (Stage 316)") | measured |

Held to: six quartz sands' water left after gas has run through, 0.32, 0.14, 0.12, 0.12, 0.12, 0.10 of their pores at 0.16
to 2.56 mm (Haugen and others, arXiv 2301.07347, tables 2 and 3): the law gives 0.29, 0.14, 0.11, 0.09, 0.08, 0.06, low in
the coarse ones; and two sands' pull at half drained, some 4.0 and 1.25 kPa at 0.21 and 0.65 mm (Hernandez-Perez and
others 2025, C. R. Geoscience 357, 475, figure 5, read off the graph). Haugen's own pressure at which gas first enters is
half the law's or less (15 mbar against 30 at 0.16 mm; 3.3 against 9 at 0.67 mm): a bed begins to empty before the height
the law calls full. A bed's own porosity is the lab's heap's, 0.5 (their sands: 0.37
packed to 0.44 poured into water).

## Beads that stay apart (Stage 522)

`data/flocs.json` `floc.cohesive_um_of`: the size under which a solid's own grains clump, where it is not `cohesive_um`; 0: at
none. Class: design.

| Value | Why | Confidence |
|---|---|---|
| polypropylene, polyethylene, polystyrene, nylon 6,6, PMMA, PET: 0 | Plastic beads are sold as suspensions that stay so: their surfaces are charged (a latex's sulfate or carboxylate groups) or carry a surfactant, so two that meet part again. No number is taken: a bead of these sticks at no size, where any other solid's grain does by `cohesive_um` | Good for beads in water; salt enough would make a charged latex clump, which is not modelled |

## Copper burning black (Stage 1168)

`data/reactions.json` `copper_oxidation`, 2 Cu + O2 -> 2 CuO by the scale's law (GAME_SPEC §7). Read 2026-12-24.

| Quantity | Value | Source | Class |
|---|---|---|---|
| Activation energy | 95 kJ/mol | Zhu, Mimura, Lim, Isshiki and Jiang (2006), Metall. Mater. Trans. A 37A, 1231, figure 3, 99.99 % copper, 600 to 900 °C, 0.1 MPa of oxygen | measured |
| Parabolic constant's prefactor | 3.9e-4 g²/(cm⁴ s); as a depth of metal, 7.66e-9 m²/s | through that figure's points at 600, 700, 800 and 900 °C, each within 40 % | calibrated |
| The skin before heating | 3 nm of metal | — | design |

**Their printed prefactor is not used.** The figure prints 1.93e-3 for this line, five times its own points; the points agree with their
figure 2 and with Wang and Cho (2009, ISIJ Int. 49, 1926, figure 5: 1.25e-10, 6.1e-10 and 2.33e-9 g²/(cm⁴ s) at 500, 600 and 700 °C in 0.2 atm of
oxygen, read off the graph), and the line drawn through them meets its neighbours, which the printed one does not. The oxygen's pressure does not
matter from 0.1 to 1 atm (Wang and Cho). Not used: a fifth work's cubic law and full CuO (Salas and others), against the thin CuO layers the rest find.

## Clay (Stage 1166)
Kaolinite, Al2Si2O5(OH)4, a white clay whose grains stay up in clean water and clump in salt (GAME_SPEC §11;
`docs/TDD_1166_CLAY_STAYS_UP.md`). Read 2026-12-24.
| Enthalpy of formation, S, Cp at 298.15 K | −4119.0 ± 1.5 kJ/mol; 200.4 ± 0.5, 243.37 J/(mol K) | Robie and Hemingway (1995), USGS Bulletin 2131 (the University of North Texas library's copy, some p. 382) | measured |
| Density | 2.63 g/cm³ | the Handbook of Mineralogy: D(calc.) 2.63, D(meas.) 2.61 to 2.68 | measured |
| Grains' index | 1.563 | the same: n_α 1.553 to 1.565, n_β 1.559 to 1.569, n_γ 1.560 to 1.570, the mean of their middles | measured |
| Grain | 1.5 µm | Rommelfanger et al. (2022), arXiv 2203.15545: 62.4 % under 2 µm, 93.7 % under 6.3 µm; a log-normal's middle through both | measured |
| Critical concentration, one charge | 0.6 mM (sodium chloride) near pH 5.8 | the same | measured |
| Its fall with the ion's charge | z^−3.8 | the same: calcium chloride 0.034 to 0.052 mM; three charges carried on from the two (design) | measured |
| The sticking's fall under it | (C / critical)^4.4 | Marques, Ribeiro, Othman and McKenna: polystyrene latex in sodium chloride, 4.3 and 4.4 (5 and 10 % solids), 6.7 (2 %); 1.8 to 18.5 over its other latexes | design (another colloid's) |
| Colour | reflectance 0.85 | white, as the white powders (Stage 76) | design |
The sources disagree on the critical concentration: Goldberg, Forster and others (1991; USDA-ARS P1143, table 1) found a
sodium kaolinite clumped with no salt at pH 5.8 and at 69 mM only at pH 8.8. The acidity's part is not modelled
(GAME_SPEC §20, `clay_by_salt`). No measured critical concentration in an aluminium or iron(III) salt was found.

## Pink rock salt (Stage 1177)
`data/species.json` `hematite` and `pink_rock_salt`, `data/reactions.json` `pink_rock_salt_dissolution`. Read 2026-12-24.
| Hematite's enthalpy of formation, entropy, heat capacity | −826.2 ± 1.3 kJ/mol, 87.40 and 104.05 J/(mol K) | Robie and Hemingway (1995), USGS Bulletin 2131 | measured |
| Hematite's density | 5.275 g/cm³ | the same, from 30.27 cm³/mol | measured |
| Iron in pink salts sold | 0 to 168 mg/kg, mean 64, 31 samples | Fayet-Moore and others (2020), Foods 9(10), 1490 | measured |
| The lab's pink salt | 12,000 NaCl to one Fe2O3: 159 mg of iron a kg | within that range, towards its red end | design |
| Hematite's colour | absorbs under 550 nm, little past 600 | Querry (1985), CRDC-CR-85034 | shape measured, amounts design |
| The pink salt's colour (Stage 1805) | 0.70 to 550 nm, 0.83 at 700 | USGS splib07a GDS76 (2 % hematite in quartz) scaled by Kubelka and Munk to the salt's share and grains (no pink salt measured; at a grain factor of 8, not 4, the blue is 0.62): the optics table's "Pink rock salt" row | estimated (scaled) |
**In the crystal.** Stewart (1963, USGS Professional Paper 440-Y) describes hematite as minute plates and rods enclosed in salts, colouring them pink to blood
red; common in potash salts, rare in the halite of Texas and New Mexico. No work was found that gives the size of the specks or ties a pink salt's iron to
hematite by measurement: the specks' 1 µm is the game's. Hematite in cold dilute acid goes at some 4e-10 mol/(m² s) at pH 0 (Palandri and Kharaka 2004):
nothing in a lab's hour, so no reaction with acid is given.

## Iodine (Stage 382)

Iodine as crystals and as a violet vapour, and its sublimation (GAME_SPEC §8 Iodine;
`docs/TDD_382_IODINE.md`). Read 2026-12-10.

**Thermochemistry (measured).** NIST-JANAF tables I-024 (I2(cr), the reference state) and I-027 (I2(g)), Chase 1998
(janaf.nist.gov/tables/I-024.txt, I-027.txt), the rows at 298.15 K: the crystal's Cp 54.436, S° 116.142 J/(mol K); the
gas's Cp 36.887, S° 260.685 J/(mol K), ΔfH° 62.421 kJ/mol and ΔfG° 19.325 kJ/mol. The tables melt the crystal at
386.750 K and give the liquid's fugacity 1 bar at 457.666 K (I-025, I-026). Held constant, the heat capacities give a
vapour pressure over the crystals of 41.15 Pa at 298.15 K (JANAF's ΔfG: 41.15), 1672 Pa at 350 K (JANAF's ΔfG
11.910 kJ/mol: 1669) and 12.33 kPa at the melting point (the triple point's measured 12.07 kPa). Against the CRC
Handbook's vapour pressure table (iodine, solid): 1 mmHg at 38.7 °C (the model 0.94 mmHg at 38.85 °C) and 10 mmHg at
73.2 °C (the model 10.03). Confidence: high.

**Density (measured).** The crystal's, 4.933 g/cm³ at 20 °C (CRC Handbook, Physical constants of inorganic compounds).
Confidence: high.

**Diffusion in air (measured).** Takahashi 1966 (J. Nucl. Sci. Technol. 3, 401, "Experiments on adsorption of
radioactive iodine vapor on small metallic fume particles"), by a diffusion tube in purified, dried air at room
temperature: "about 0.08 cm²/sec". Langmuir 1918 read Morse's evaporating iodine sphere as 0.053 cm²/s, taking it to be
hindered by the balance's pan; its re-reading with that hindrance (Langmuir, the journal, 2009, "Evaporation of an
iodine sphere: hindered diffusion and Langmuir's conjecture") gives 0.072. Marrero and Mason 1972 list air-I2 among the
pairs measured (Langmuir 1918, Mack 1925, Topley and Whytlaw-Gray 1927) without a correlation. Used: 0.08 cm²/s at
25 °C, the temperature's exponent 1.75 (Fuller, Schettler and Giddings 1966). Confidence: medium (±15 %).

**Its rate of sublimation (design, on the measured).** The crystals' surface step by Hertz and Knudsen, the flux off a
surface into vacuum `α P_sat / √(2π M R T)` with a sticking coefficient α of one (none measured for iodine read):
`P_sat` from the JANAF rows above (ΔH 62.421 kJ/mol, ΔS 144.543 J/(mol K)), the root at 298.15 K, as the surface law's
prefactor 5.6432e10 mol/(m² s) and activation 62.421 kJ/mol (`reactions.json`, `iodine_sublimation`). It is 4000 to
18000 times the air's step, the vapour's diffusion from a sphere through still air (Maxwell's law, `2π d D (c_sat −
c)`, with the diffusion coefficient above), so the rate is Maxwell's, α any value from some 10⁻³ up alike. Morse 1910
(Proc. Am. Acad. Arts Sci. 45, 363, "On the evaporation from the surface of a solid sphere", read at archive.org) found
an iodine sphere's loss in still air in proportion to its radius, not its surface, as Maxwell's law has it; his
numbers give no temperature or times to gate on. The gate: a sealed cell's first step at Maxwell's rate (2 %) and its
pressure the table's ten minutes on (`test_iodine.cpp`). Confidence: the law high; a real crystal's rate as its shape
and the air's stillness allow (±50 %).

**Its absorption (calibrated; Stage 520).** Three bands in `media.json`, nine numbers: 584.9 L/mol/cm at 18,889 cm⁻¹
(2,738 wide at half its height), 219.4 at 20,003 (3,436) and 40.5 at 14,778 (2,902). They are a fit made here, within
1 L/mol/cm from 400 to 780 nm, to Tellinghuisen 2011's cross-sections at 273 and 308 K (J. Chem. Phys. 135, 054301, as the
MPI-Mainz UV/VIS Spectral Atlas serves them; the paper was not read), taken at 295 K.
- **Its fine bands are smoothed away:** iodine's absorption between 500 and 620 nm is a comb of bands a nanometre apart,
  which a spectrometer would show and this does not.
- **Against measurements:** Spietz et al. 2006's 2.186e-18 cm² at 500 nm is 571 L/mol/cm, 590 here. Saiz-Lopez et al. 2004
  (Atmos. Chem. Phys. 4, 1443; ±12 %), by a nanometre's mean: 601 at 500 nm, 615 at 550, and 911 and 925 at the bands'
  heads at 533 and 544 nm, where the smooth curve has 734 and 655. Over the visible it takes 6 % less in all.
- **Why not theirs:** until this stage their spectrum was held, under CC BY-NC-SA 2.5. No measured spectrum with clear
  open terms was found. The vapour's colour moves by 1.6 to 2.7 CIELAB units where it is violet, 6 where it is darkest.
Confidence: medium (±12 %, and no bands).

**The crystals' look (calibrated).** Grey-black with a violet metallic sheen: a diffuse reflectance of 0.05 with bands
of 0.04 at 420 nm and 0.02 at 720 nm (`media.json`), the user's eye to judge.

## A crystal's face is a mirror (Stage 584)

Iodine's crystals glint (GAME_SPEC §12.3 "A crystal's face is a mirror"; `docs/TDD_584_SHEEN.md`). Read 2026-12-19.

- **The faces' index (calibrated).** `data/optics/media.json`, `iodine_deposit`'s `faces`: n + ik, flat over the
  visible, n 2.0 and k 1.0 to begin with (Fresnel's reflectance at normal incidence, `((n - 1)^2 + k^2) / ((n + 1)^2 +
  k^2)`: 0.2). n: "Some optical properties of iodine single crystals" (J. Phys. Chem. Solids, 1963,
  `sciencedirect.com/science/article/abs/pii/0022369763900489`), as a search quotes its abstract: "the refractive index
  is about 2 as calculated from the reflectivity in the infrared"; the paper itself was not read (its publisher refuses
  an automated fetch), and its visible reflectivity ("a structure similar to the photoconductivity response" where it
  absorbs strongly) not seen. No visible-range n and k of solid iodine was found (refractiveindex.info has none read).
  k: the user's eye (their choice, 2026-12-19), as the crystals' diffuse 0.05 was (Stage 425). Confidence: low; a
  measured visible reflectivity of iodine's crystals replaces it.
- **A face's tilt (design).** `lab/optics_print.hpp` `SHEEN_TILT`, 30° (0.5236 rad): a face's normal uniform over a cone
  that wide about the glass's own normal where it grew; judged by eye with the index.

## A vapour deposits on a cold wall (Stage 425)

What crosses a wall's face to a gas, by the heat that face passes (GAME_SPEC §11 "Deposits";
`docs/TDD_425_COLD_DEPOSITS.md`). Read 2026-12-12.

**The analogy (measured, a textbook's law).** Lienhard and Lienhard, *A Heat Transfer Textbook* 6.00 (2024,
ahtt.mit.edu), §11.6 and §11.7: at low rates of mass transfer a heat convection's solution is the mass convection's,
Nu to Sh and Pr to Sc (eqs. 11.67–11.69, Table 11.2), and the two coefficients of one face are tied by the gas alone,
`h / (g_m c_p) = Le^(2/3)` (eq. 11.73, p. 667; Chilton and Colburn 1934, as a Reynolds–Colburn analogy), `Le = α / D`.
So `h_m = g_m / ρ = h / (ρ c_p Le^(2/3))`, with `ρ c_p = k / α` from air's rows (Stage 53's) and `D` the
vapour's (iodine's, Stage 382's: 0.08 cm²/s at 25 °C, Le about 2.7 there). `h` is the face's own coefficient as the
walls have it (Churchill and Chu on a ring's dry span, a dry floor's). The gate: Example 11.13 (p. 668), a wet bulb at
15 °C in dry air, `c_p` 1006 J/(kg K), `h_fg` 2.466 MJ/kg, Le 0.847, `m_s` 0.01054: `T_e − T_wb = h_fg m_s / (c_p
Le^(2/3))` = 28.86 K, the dry bulb 43.9 °C (`test_walls.cpp`, "measured: a face's mass-transfer coefficient").
Lienhard's note on natural convection (p. 661): the analogy with a density-based Rayleigh number holds for Lewis
numbers near one; iodine in air's 2.7 is not, and the face's flow is the one its heat drives (the vapour's own weight,
at a few hundred pascals, a few per cent of the air's density, is left out: design). Confidence: the law high; for
iodine in air, at natural convection, ±30 %.

**Bare glass (design).** It takes the first molecule: no barrier to nucleating on glass (iodine deposits on glass at a
small supersaturation; no measured barrier read). A deposit's resistance to the wall's heat is left out (iodine's
0.45 W/(m K) through a tenth of a millimetre is some 0.2 % of a glass wall's). `data/simplifications.json`.

## Volumes that mix (Stage 427)

The volume of mixing (GAME_SPEC §10, "Volumes that mix"; `docs/TDD_427_VOLUMES_THAT_MIX.md`): what a mixture takes beyond
its liquids' own volumes and its solutes' at infinite dilution. Read 2026-12-12. Gated in
`native/tests/test_volumes_mixing.cpp`.

**Ethanol and water.** Osborne, McKelvy and Bearce, "Density and thermal expansion of ethyl alcohol and of its mixtures
with water", *Bull. Bur. Standards* 9 (1913) 327, Table XLIX, pp. 424–425 (nvlpubs.nist.gov, read from the scanned
pages): D₄²⁵ by mass % ethanol, 5 to 95 % in steps of 5 (0.98817, 0.98043, 0.97334, 0.96639, 0.95895, 0.95067, 0.94146,
0.93148, 0.92085, 0.90985, 0.89850, 0.88699, 0.87527, 0.86340, 0.85134, 0.83911, 0.82660, 0.81362, 0.79991; ρ = D₄ ×
0.999972 g/mL). **Fitted** (measured): Redlich and Kister's V^E = n x_e x_w Σ A_k (x_e − x_w)^k, seven terms, least squares
in V^E, against the game's own pure volumes (water 0.997048, ethanol 0.78513 g/mL at 25 °C; the table's ethanol 0.78504):

| A₀ | A₁ | A₂ | A₃ | A₄ | A₅ | A₆ |
|---|---|---|---|---|---|---|
| −4.26943 | 0.934905 | −0.784343 | 1.42611 | −4.20952 | −1.9217 | 6.28146 |

cm³/mol. Every row within 1.5e-4 g/mL (σ 0.007 cm³/mol); six terms left 5.4e-4, and fewer oscillate further. Ethanol's
partial molar volume is 55.3 cm³/mol at infinite dilution in water and least, 53.1, near x 0.06 (its pure 58.7): the
known minimum. 50 mL of each make 96.54 mL (the table's 96.56). Danahy, Minnick and Shiflett 2018 (*Fermentation* 4, 72,
Table 1, fitted to the International Critical Tables 283–313 K) give A₀ −4.367 at 298.15 K, a three-term fit, as a check.

**Acetone and water.** Estrada-Baltazar et al., *J. Chem. Eng. Data* 48 (2003) 1425, 298.15 K, 101.325 kPa (TRC ThermoML
`je030102f`): ρ kg/m³ at x acetone 0.0988 957.313, 0.2193 919.968, 0.2973 899.375, 0.3998 874.098, 0.4986 853.436, 0.5903
837.135, 0.6984 820.292, 0.7934 807.383, 0.8916 796.13. **Fitted**, four terms, as ethanol's: A₀..A₃ −5.83673, 2.31916,
−0.248111, −1.0566 cm³/mol; every row within 4.7e-4 g/mL. **Medium confidence**: Acosta-Esquijarosa et al. 2006
(*Thermochim. Acta* 443, 93) lie 1.5 to 2 kg/m³ higher below x 0.25.

**Salts: Pitzer's volume terms.** Krumgalz, Pogorelsky and Pitzer, "Volumetric properties of single aqueous electrolytes
from zero to saturation concentration at 298.15 K represented by Pitzer's ion-interaction equations", *J. Phys. Chem.
Ref. Data* 25 (1996) 663 (srd.nist.gov reprint; its erratum, JPCRD 25, 1389, changes no table value). Eq. 15:
φ_V = V̄⁰ + ν|z_M z_X|(A_V/2b) ln(1 + b√I) + 2RT ν_M ν_X (m B^V + m² ν_M z_M C^V), B^V = β⁽⁰⁾ⱽ + β⁽¹⁾ⱽ g(α₁√I) +
β⁽²⁾ⱽ g(α₂√I); A_V 1.875 cm³ kg^½ mol^−3/2, b 1.2; α₁ 2 (1:1, 1:2, 2:1), 1.4 and α₂ 12 (2:2). β in kg mol⁻¹ bar⁻¹ (the
tables print β⁽⁰⁾ⱽ and β⁽¹⁾ⱽ × 10⁵, β⁽²⁾ⱽ × 10², C^V × 10⁶ kg² mol⁻² bar⁻¹). The recommended sets ("e" in Table 2;
Table 5's restricted fits for KNO₃, Ca(NO₃)₂, Ba(NO₃)₂, MgSO₄, CuSO₄, NiSO₄):

| Salt | V⁰ | β⁽⁰⁾ⱽ ×10⁵ | β⁽¹⁾ⱽ ×10⁵ | β⁽²⁾ⱽ ×10² | C^V ×10⁶ | to mol/kg |
|---|---|---|---|---|---|---|
| HCl | 17.824 | 0.0550 | −0.7401 | | 0.02398 | 17.5 |
| NaCl | 16.620 | 1.2335 | 0.43543 | | −0.6578 | 6.1 |
| KCl | 26.848 | 1.2793 | 0.8948 | | −0.7131 | 4.7 |
| NH₄Cl | 36.069 | 0.7905 | −1.7655 | | −0.4833 | 7.4 |
| MgCl₂ | 14.083 | 1.6933 | −5.2068 | | −0.5698 | 5.8 |
| CaCl₂ | 17.612 | 1.3107 | −2.4575 | | −0.1265 | 7.7 |
| BaCl₂ | 22.975 | 0.1921 | 6.7563 | | 4.982 | 1.5 |
| NaNO₃ | 28.007 | 2.0388 | −0.0426 | | −1.6140 | 5.8 |
| AgNO₃ | 27.558 | 0.5458 | 11.051 | | −0.0728 | 12.7 |
| KNO₃ | 38.24 | 0.70025 | 3.7168 | | 0.4637 | 3.4 |
| Ca(NO₃)₂ | 40.39 | 2.4026 | −5.9216 | | −0.5749 | 13.0 |
| Ba(NO₃)₂ | 45.75 | −3.2269 | 57.867 | | (none) | 0.4 |
| Na₂SO₄ | 11.776 | 5.3250 | 12.932 | | −2.914 | 1.5 |
| Na₂CO₃ | −6.48 | 5.98 | 8.16 | | −3.25 | 1.7 |
| MgSO₄ | −7.38 | 4.9809 | 14.491 | 1.4346 | 0.3969 | 2.5 |
| CuSO₄ | −12.89 | 22.037 | −48.993 | 4.2329 | −31.22 | 1.4 |
| NiSO₄ | −15.22 | 5.9619 | 23.967 | 1.8039 | −0.1446 | 2.0 |

In a mixture of ions the same terms are Pitzer's excess with A_φ and every parameter its pressure derivative (A_V =
−4RT ∂A_φ/∂P; the mixture form's C is C^V), so each salt alone is Eq. 15 to the bit's order (`measured: each salt's
apparent molar volume is Krumgalz, Pogorelsky and Pitzer's Eq. 15`). The mixing terms' volumes (θ, ψ, Eθ's) are none.

**Checks against measured densities.** Pitzer, Peiper and Busey, *J. Phys. Chem. Ref. Data* 13 (1984) 1, Table A-15
(25 °C, 1 bar): NaCl 1.00117, 1.01710, 1.03623, 1.07228, 1.10577, 1.13705, 1.16644, 1.19423 g/cm³ at 0.1, 0.5, 1, 2, 3,
4, 5, 6 mol/kg; Krumgalz's set runs within 1.5e-4 of them. Al Ghafri, Maitland and Trusler 2012 (*J. Chem. Eng. Data* 57,
1288, at about 1 MPa) put KCl, MgCl₂ and NaCl within 0.45 kg/m³ of the set and CaCl₂ 1 to 2 kg/m³ under it at 3 and 6
mol/kg (beyond its stated deviation, 0.6 kg/m³).

**The ions' volumes at infinite dilution.** Each ion's `volume_cm3` is its conventional partial molar volume at infinite
dilution (V̄⁰(H⁺) nought), from the salts above: Cl⁻ HCl's 17.824; Na⁺ NaCl's less it, −1.204; K⁺ 9.024; NH₄⁺ 18.245;
Mg²⁺ −21.565; Ca²⁺ −18.036; Ba²⁺ −12.673; NO₃⁻ NaNO₃'s less Na⁺, 29.211; Ag⁺ −1.653; SO₄²⁻ Na₂SO₄'s less two Na⁺, 14.184;
Cu²⁺ −27.074; Ni²⁺ −29.404; CO₃²⁻ −4.072 cm³/mol. The other salts of the list follow within 0.01 (KNO₃ 38.235,
Ca(NO₃)₂ 40.386, Ba(NO₃)₂ 45.749, MgSO₄ −7.381 and MgCl₂ 14.083 from one Mg²⁺). Until Stage 427 the ions held a mixture of
footings (each salt's apparent volume at a working strength, or at infinite dilution split with H⁺ at −16.7): HCl took
34.53, twice its own.

## Every vapour condenses on a cold wall (Stage 441)

Dew and frost on glass, held there up to a hold and then run (GAME_SPEC §11 "Deposits";
`docs/TDD_441_CONDENSATION.md`). Read 2026-12-12. The face's coefficient is Stage 425's analogy, unchanged; a ring
takes each vapour as the condensed species stable at its temperature, the one whose saturation is the lower.

**Ice's vapour pressure (measured, as the tables give it).** No new number: ice's and steam's formation enthalpies,
entropies and heat capacities, already in `species.json`, give ice's saturation over steam. Murphy and Koop, *Q. J. R.
Meteorol. Soc.* 131 (2005) 1539, eq. 7 (`ln p = 9.550426 − 5723.265/T + 3.53068 ln T − 0.00728332 T`, Pa, from 110 K):
611.657 Pa at 273.16 K, 259.892 at 263.15, 103.252 at 253.15, 38.0122 at 243.15; the tables give 612.033, 260.167,
103.380 and 38.045, within 0.12 % (`test_measured.cpp`, "measured: ice's vapour pressure"). Under 0 °C it lies under
supercooled water's: frost, not dew, on a wall there. `ice_sublimation` is Stage 532's,
made with the table. Confidence: high.

**What a face holds before its drops run (measured, two papers; design between them).** `walls.json` `dew`:

- *Coverage.* Beysens, *C. R. Physique* 7 (2006) 1082, eq. 24: breath figures cover `ε ≈ 1 − θ/180°` of a surface
  for a contact angle `θ`, 55 % for hemispheres (θ 90°), so `coverage_per_degree` 0.005 (his 55 % at 90° gives
  0.0050; the linear form is his). Water at 27° covers 86.5 %.
- *Each drop a cap of its angle*, `depth = r_base (2 − 3 cos θ + cos³ θ) / (3 sin³ θ)` (a spherical cap's volume over
  its base), and *drops slide at a base radius* of 0.3745 of the liquid's capillary length `sqrt(γ / ρ g)`:
  Leonard and Vandewalle, arXiv 2602.17390, §III: dew on a vertical glass slide slides at 1 mm, their water's
  capillary length 2.67 mm. The hold: `ε r_slide depth(θ)`, 108 g/m² for water at 27° at 20 °C (its mean drop 1.02
  mm across, `test_condensation_lab.cpp`, "measured: the hold of a liquid's dew on glass"). A liquid that wets
  glass wholly (θ 0) holds none: it runs as a film.
- *Water's angle with glass as it comes*: 27 ± 6° (borosilicate slides as received, not cleaned: SPIE 8351, 83512N,
  2012). `contact_deg`; a liquid not listed meets glass at its own (`liquids.json`).

Confidence: the hold ±40 % (the coverage's linear form and the sliding radius are each a fit to one surface's
drops). Design: one hold a ring, its drops all of a mean size (no size distribution); the drops past it run down
the side the condensate is on (the face whose gas holds the most of its vapour), into the vessel or what it stands
in, or to the bench's puddle.

## A wet wall dries (Stage 670)

Dew leaves glass at the coefficient that laid it (Stage 425's analogy on Churchill and Chu's vertical wall), held here to
a wall whose evaporation was weighed. Read 2026-12-21, the figures by eye from the scanned page.

**A wetted wall in still air (measured).** T. Tsuchikawa, T. Ohsawa, A. Mizutani and A. Miyano, "Measurement of local
vapor transfer from the vertical wetted surface" (AIVC airbase 4338, aivc.org): a wall 1.8 m high and 1 m wide of sixteen
strips of wet filter paper on aluminium, each fed and its loss read apart, in a guard box at 20 °C and 35 % RH, air under
0.1 m/s. The coefficient is the evaporation over the area and the vapour pressures' difference.

- *Fig. 6*, a strip each: with the wall cooler (its case "Ts = Ta − 5") the air falls, and the top strip, which it meets
  first, gives 13.2 g/(m² h mmHg); with it warmer ("+10") the bottom strip gives 15.2. Such a strip has nothing up its
  flow: it is a wall 11 cm high, a beaker's height.
- *Fig. 8*, the whole wall's mean at the difference reached: 5.3 at −4.75 K, 3.3 at −0.5, 6.1 at +4, 9.3 at +9. So the
  two strips above are taken at −4.75 and +9 K.

Gated by `test_condensation_lab.cpp`, "measured: a wet wall dries into still air": the lab's law on a wall of a strip's
height, each within a quarter. Confidence: ±25 % (neighbouring strips scatter by as much and more: the cool wall's second
strip reads 5.0, and the bottom strip at "+5" 7.6, some two thirds of the law's). Not modelled: the vapour's own lightness,
which drives some of the flow where the glass is within a kelvin or two of the air (their finding: at −1.5 K it cancels
the cold's).

## Frost's layer (Stage 441)

How frost on a cold glass is drawn, from what frost is measured to be (the user's: "based on actual data";
`lab/coat.hpp`, `docs/TDD_441_CONDENSATION.md`). Read 2026-12-14. Gated by `test_condensation_lab.cpp`, "measured:
frost's layer".

- *Thickness from mass.* Okoroafor and Newborough's fits on a cold plate in natural convection, as Sommers et al.,
  *Exp. Therm. Fluid Sci.* 75 (2016) 25, Table 5 and eq. 7 give them: δ = 0.20 t^0.50 (mm, min) at 80 % RH (0.22
  t^0.54 at -10 C and 70 %). Hermes et al., *Int. J. Refrig.* 46 (2014) 100: ρ = 2.2 Ja^-1.5 √t (kg/m³, s), Ja about
  1.15 at -15 C against air at 20-22 C and 50-80 % RH (1.0 to 1.3). Their product m = ρ δ = 2.76 g/m² a minute; t
  eliminated, δ = 0.120 mm √(m in g/m²) (`FROST_LAYER_CM`). Checked against Song et al., *Appl. Therm. Eng.* 211
  (2022) 118416 (a horizontal plate at -15 C, 23 C and 60 % RH: 0.764 mm at 600 s, 1.113 at 1200 s, as Yang et al.,
  *Fluids* 11 (2026) 74, Table 3 gives them): the lab's freezing mixture in a room at 20 C and 80 % frosts 0.63 mm in
  five minutes and 0.92 in ten (held within half and twice the plates'). Confidence: medium (the units of Sommers's
  eq. 7 inferred; Ja estimated, not computed per state; the density's √t not the lab's own frost's age).
- *Its crystals.* Condensation frosting at -15 C (horizontal copper, air 20 C at 50 % RH): frozen drops of 63.0 um mean
  contact diameter, 2.11e8 a m², the freezing front 19.4 um/s (*Micromachines* 13 (2022) 1906). The octaves' first
  cells are their spacing, 1/√(2.11e8 m⁻²) = 68.8 um (`FROST_BASE_CM`); a crystal as wide as the layer is tall
  (`FROST_ARM_SHARE` 0.5: design), as frost's are in the micrographs; its habit at -15 C plates branching into
  dendrites (Libbrecht, snowcrystals.com). Confidence: medium (one surface's measurement).
- *What it stops.* Porous ice of grains of radius r, each stopping twice its section: τ = 1.5 m / (ρ_ice r), r the
  frozen drops' 31.5 um (`FROST_GRAIN_CM`): τ = 1 at 19.3 g/m². What is seen through it, 1 − exp(−τ) stopped and turned
  back white. Confidence: low (grains as the first frozen drops; no measurement of frost's transmittance read).

## Grains' indices (Stage 457)

A precipitate's grains' refractive index, for their scattering in their liquid and in air by Mie's series (GAME_SPEC
§12, Stage 457; `lab/mie.hpp`, `data/grains.json`): how much darker a powder lies under a liquid than dry. The real
part at the sodium D line, a randomly turned crystal's mean ((2 n_ω + n_ε) / 3 uniaxial, (n_α + n_β + n_γ) / 3
biaxial), a range's middle. Read from each mineral's sheet of the Handbook of Mineralogy (Anthony, Bideaux, Bladh and
Nichols, Mineralogical Society of America, handbookofmineralogy.org), but periclase's and ice's.

| Solid | Mineral, indices | Used | Confidence |
|---|---|---|---|
| copper_hydroxide | spertiniite: n_α 1.720, n_γ > 1.800, n_β not determined | 1.76 (a lower bound; webmineral's Gladstone–Dale estimate 1.79) | estimated |
| silver_chloride | chlorargyrite: isotropic 2.071 | 2.071 | measured |
| barium_sulfate | baryte: 1.636, 1.637, 1.648 | 1.640 | measured |
| quartz | quartz: uniaxial (+), n_ω 1.544, n_ε 1.553 (Stage 727) | 1.547 | measured |
| barium_carbonate | witherite: 1.529, 1.676, 1.677 | 1.627 | measured |
| calcium_carbonate | calcite: n_ω 1.658, n_ε 1.486 | 1.601 | measured |
| gypsum | gypsum: 1.521, 1.523, 1.530 | 1.525 | measured |
| calcium_hydroxide | portlandite: n_ω 1.575, n_ε 1.547 | 1.566 | measured |
| magnesium_hydroxide | brucite: n_ω 1.56–1.59, n_ε 1.58–1.60 | 1.580 | measured (a range) |
| iron_ii_hydroxide | amakinite, (Fe₀.₇₃Mg₀.₂₂Mn₀.₀₅)(OH)₂, the nearest: n_ω 1.707, n_ε 1.722 | 1.712 | measured on the nearest |
| zinc_hydroxide | wülfingite: 1.5722, 1.5781, 1.5801 | 1.577 | measured |
| aluminium_hydroxide | gibbsite: 1.56–1.58, 1.56–1.58, 1.58–1.60 | 1.577 | measured (a range) |
| brochantite | brochantite: 1.728, 1.771, 1.800 | 1.766 | measured |
| magnesium_oxide | periclase: 1.7375 at 589 nm, Stephens and Malitson's Sellmeier fit (1952), *J. Res. NBS* 49, 249 | 1.7375 | measured |
| ice | 1.3097 at 590 nm, Warren and Brandt (2008), *J. Geophys. Res.* 113, D14220 | 1.310 | measured |

Not given one (each keeps its dry powder's reflectance under a liquid): silver oxide (no visible index found; dark),
cobalt hydroxide (none found), iron(III) hydroxide (ferrihydrite's not determined; goethite, the nearest, 2.26–2.52 and
strongly absorbing), magnesium nitride (films only, 2.3–2.75 with absorption), the metals (opaque).

**Mie's series** (`lab::mie::sphere`, Bohren and Huffman's BHMIE, *Absorption and Scattering of Light by Small
Particles*, 1983, appendix A) is held to their sample (x 5.213, m 1.55: Q_ext = Q_sca = 3.10543; its asymmetry 0.63314,
miepython's) and to Zhang and Voss's table 1 (2006, *Applied Optics* 45, 8753: spheres of a mean radius of 100 µm at
633 nm, n 1.2 and 1.6, k 10⁻⁸ to 10⁻⁴: their albedo within 0.01 % to 0.4 %, apart as their radii are a distribution and
the grains absorb, their asymmetry within 0.5 %): `mie: Bohren and Huffman's sample sphere ...`, `mie: Zhang and Voss's
spheres ...`.

**Under a liquid.** Zhang and Voss measured sands dry, wet and submerged: opaque smooth grains are some 16 % brighter
submerged than dry, translucent ones darker (crushed glass the most), the two crossing at some 80 % translucent grains;
most of a wetted powder's darkening in air is light held in by the liquid's surface (Lekner and Dorf 1988, *Applied
Optics* 27, 1278). A precipitate's grains are fine and clear: their darkening under a liquid is the index's (each
grain's transport scattering by Mie in air and in the liquid, its absorption the same), `mie: a powder under a liquid
is darker ...`; what a vessel's wall holds in, and opaque grains' brightening, are not drawn (TDD 457, Open).

**What a colour row was placed in** (`grains.json`'s `placed_in`, design). Copper hydroxide's, iron(II) hydroxide's
and brochantite's colour rows were placed by eye so the precipitate is its described colour (`optics/media.json`'s
sources, Stages 44 and 256), that is as it is seen in water: placed in water's index at the sodium D line, 1.333
(water's row, 1.3330). The white precipitates' 0.85 is a white crystalline powder's, magnesium oxide's a reflectance
standard's, ice's fine snow's: placed in air. Gate: `mie: a precipitate's row placed in water is as placed under water
and paler dry; a dry powder's darker under water (Stage 457)`.


## Wet powders (Stage 490)

What a grain turns aside within it, whatever lies around it, and how a bed of grains is seen under a liquid and damp
(`lab/mie.hpp` `inner_per_um`, `data/grains.json` `inner`; docs/TDD_490_WET_POWDERS.md).

**Bubbly ice** (Mullen and Warren 1988, *J. Geophys. Res.* 93, 8403, as Smedley et al. 2019, *The Cryosphere
Discuss.* tc-2019-114, eq. 3 give it): bubbles of radius r filling V_f of the ice scatter k_sca = 2πr²N = 1.5 V_f / r
(Q_sca 2, the geometric limit); their asymmetry about 0.86 (Light et al. 2004, as Frontiers in Marine Science 2022,
861994 cites it). Mie's series of an air sphere 43 µm in radius in ice (1.310) at 589 nm gives Q_sca 2.002 and g 0.857:
`mie: a freezer's ice's air bubbles scatter as Mullen and Warren's ...`. A bubble keeps its index against the ice
(1/1.31) whether the ice lies in air or in water, so this scattering survives immersion; ice's own surface under water
reflects 8.4e-5 at normal incidence against 0.018 in air (Fresnel, 1.3097 against 1.3330).

| Value | Source | Used | Confidence |
|---|---|---|---|
| bubbles in ice frozen from air-saturated water: 6 a mm³ at 0.5 mm/min, 300 at 5 mm/min | Carte 1961, *Proc. Phys. Soc.* 77, 757 (the abstract) | 6 a mm³ (a freezer's cube freezes slower still, its bubbles gathered in its last-frozen core) | estimated |
| a freezer cube's bubble, 154 × 64 µm | a PNAS paper (2025) on bubbles in freezer ice (search summaries; the page refused access) | the sphere of its volume, r = (77 × 32 × 32)^(1/3) = 43 µm | estimated |
| V_f | 6 a mm³ × (4/3)π(0.043 mm)³ = 0.0020; at most 0.029 (the air water dissolves at 0 °C, Battino, as Smedley cites it) | 0.002 | estimated |

No measured bubble fraction or size of household ice was found; the scattering formula is measured (high), its
application to a freezer's ice medium. A grain of ice D across turns aside within it, over its shadow, V_f D Q_sca
(1 − g) / (2r): k_sca (1 − g) over its mean chord 2D/3.

**Ice's absorption** (`data/grains.json` `absorption`): Warren and Brandt 2008, *J. Geophys. Res.* 113, D14220, their
table (atmos.uw.edu/ice_optical_constants/IOP_2008_ASCIItable.dat, read 2026-12-14), k every 20 nm from 400 to 780 nm:
2.365e-11, 3.135e-11, 6.268e-11, 1.325e-10, 2.861e-10, 5.889e-10, 1.076e-9, 1.813e-9, 2.839e-9, 4.159e-9, 5.730e-9,
8.580e-9, 1.220e-8, 1.660e-8, 2.090e-8, 2.900e-8, 4.030e-8, 4.920e-8, 7.080e-8, 1.020e-7 (measured, high). A grain
takes in, over its shadow, α (2D/3) m²(1 − (1 − 1/m²)^(3/2)), α = 4πk/λ, m its index over what lies around it (1 at
or under): the large weakly absorbing sphere of geometric optics (Bohren and Huffman 1983, §7.2), held to Mie's series
within 6 % at x 600 for m 1.05, 1.31 and 1.6 (`mie: a large weakly absorbing sphere takes in ...`). Crushed ice 4.9 mm
across with its bubbles: 0.99, 0.94 and 0.83 at 450, 550 and 700 nm in air (fine snow's measured 0.96–0.98, Grenfell,
Warren and Mullen 1994: its grains finer), 0.97, 0.87 and 0.65 under water. Its row in `optics/media.json` (0.9,
calibrated) is now the long wave's and a source's of no grains alone.

**Measured dry against wet** (the model's checks; docs/TDD_490_WET_POWDERS.md): sand in the field 0.182 dry, 0.091
wet, black mould 0.141 and 0.084 (Ångström 1925, as Lekner and Dorf 1988, *Appl. Opt.* 27, 1278 give them); opaque
ooid sand some 10 % darker wetted, 16 % brighter submerged, translucent sands darker, crushed glass the most (Zhang and
Voss 2006, *Appl. Opt.* 45, 8753); Spectralon 0.97 dry, 0.99 submerged (Voss and Zhang 2006).

## Ionic molar refractions (Stage 460)

A solution's index (GAME_SPEC §12.3, "A solution's index"; `docs/TDD_460_GRADED_RAYS.md`): by Lorentz and Lorenz,
(n² − 1)/(n² + 2) of a solution is its liquids' by their share of its volume plus Σ Nᵢ Rᵢ / V, each solute's molar
refraction Rᵢ a mole over the solution's volume V (its liquids', its solutes' at infinite dilution and their volume of
mixing, Stage 427). `data/optics/media.json` `refractions`, cm³/mol at the sodium D line. Read 2026-12-14. Gated in
`native/tests/game/test_column_lab.cpp`.

**Fajans and Luehdemann.** K. Fajans und R. Lühdemann, "Zur Frage der Nichtadditivität der Äquivalentrefraktion starker
Elektrolyte bei grösseren Konzentrationen", *Z. physik. Chem. (B)* 29 (1935) 150–158, Tabelle 2, p. 152 (the Internet
Archive's scan, `sim_zeitschrift-fuer-physikalische-chemie-abt-b_1935-06_29_2`, leaf n75): ions in water at infinite
dilution, the D line, 25 °C, on Fajans' split, R(Na⁺) = 0.200 (H⁺ −0.52: no ion is nought). A multivalent ion is printed
per equivalent; its molar value is z times it (½ Ca²⁺ 0.35₅ → 0.71).

| Ion | cm³/mol | Ion | cm³/mol | Ion | cm³/mol |
|---|---|---|---|---|---|
| H⁺ | −0.52 | Ca²⁺ | 0.71 | Cl⁻ | 9.06 |
| Li⁺ | −0.32 | Sr²⁺ | 1.89 | I⁻ | 19.22 |
| Na⁺ | 0.200 | Ba²⁺ | 4.37 | OH⁻ | 5.15 |
| K⁺ | 2.255 | Zn²⁺ | 0.61 | NO₃⁻ | 11.015 |
| NH₄⁺ | 4.315 | Al³⁺ | −2.49 | CO₃²⁻ | 12.14 |
| | | | | SO₄²⁻ | 14.72 |

Their Tabelle 3 (p. 153) holds the split to the salts they measured: each salt's refraction extrapolated to C = 0 against
its ions' sum, 0.04 cm³ an equivalent at most. **Gated** (`measured: each salt's molar refraction at infinite dilution is
the sum of its ions'`): 23 of those salts (HCl, LiCl, NaCl 9.26₅, KCl 11.32, NH₄Cl, ½ CaCl₂ 9.42, ½ SrCl₂, ½ BaCl₂,
⅓ AlCl₃, HI, NaI, KI, LiOH, NaOH, HNO₃, NaNO₃, KNO₃ 13.25, NH₄NO₃, ½ Na₂CO₃ 6.27, ½ Li₂SO₄, ½ Na₂SO₄ 7.56, ½ (NH₄)₂SO₄,
½ ZnSO₄ 7.66₅), each within 0.05 an equivalent. **High confidence.**

**Silver.** P. Pacák, "Molar refractivity and interactions in solutions. I.", *Chem. Papers* 43 (1989) 489, Table 1,
p. 491: Ag⁺ 4.79 on the same split (its source unnamed there; Heydweiller's AgNO₃ gives 4.64). **Medium confidence.**

**Heydweiller.** A. Heydweiller, "Optische Untersuchungen an wässerigen Elektrolytlösungen", *Physik. Z.* 26 (1925)
526–556, Tabelle VII 1–6, pp. 537–540: each salt's molar refraction, Na light, 18 °C, at m = 0. An ion is its salts' less
their Fajans counter-ions (Cl⁻ 9.06, NO₃⁻ 11.015, Na⁺ 0.200, K⁺ 2.255, Li⁺ −0.32, NH₄⁺ 4.315), the mean of its routes:
Mg²⁺ −1.62 (MgCl₂ 16.52, Mg(NO₃)₂ 20.38), Mn²⁺ 1.20 (19.33, 23.22), Fe²⁺ 1.22 (FeCl₂ 19.34), Fe³⁺ 2.81 (FeCl₃ 29.92,
Fe(NO₃)₃ 35.93), Co²⁺ 1.09 (19.22, 23.10), Ni²⁺ 0.69 (18.62, 22.91), SCN⁻ 17.8 (NaSCN 17.97, KSCN 20.07, LiSCN 17.57,
NH₄SCN 21.95), acetate 14.32 (Na 14.57, K 16.53, Li 13.97), CrO₄²⁻ 26.62 (Na₂ 27.18, K₂ 30.97, Li₂ 26.19), Cr₂O₇²⁻ 44.13
(K₂ 48.70, Li₂ 43.43). **Gated** by the same test: each of those salts within 0.25 cm³/mol (18 °C against Fajans' 25 °C;
nickel's routes 0.38 apart). **Medium confidence**: a coloured ion's D-line value carries its band's anomalous dispersion.

**Copper(II).** **Fitted** (calibrated) to copper sulfate's measured index, S. Urrejola, A. Sánchez, M. F. Hervello,
*J. Chem. Eng. Data* 55 (2010) 482, and density, M. F. Hervello, A. Sánchez, *J. Chem. Eng. Data* 52 (2007) 906, at
25 °C (TRC ThermoML `je900266h`, `je060495t`; the series' water n 1.33248, ρ 0.997047, so R(water) 3.7114 cm³/mol): the
salt's mean apparent refraction from 0.3 to 1.5 mol/kg, 16.249, less SO₄²⁻'s 14.72: **Cu²⁺ 1.53**. Heydweiller's CuCl₂
and Cu(NO₃)₂ give 0.24 and 0.53 at infinite dilution; a sulfate of a few tenths molar (the game's columns) is paired, and
its own measured solution is taken. **Medium confidence.**

**Not found.** HSO₄⁻, HCO₃⁻, the phosphates, MnO₄⁻, S₂O₃²⁻ and the table's other complexes: a solute without a refraction is
left out of its solution's index, its volume too (§20).

**The model against measured solutions** (`measured: a salt solution's index is its water's and its ions' molar
refractions`), each at its source's measured density, a kilogram of the source's own water (R from its n and ρ):

- NaCl, 20 °C: CRC *Handbook* 86th ed. (2005) pp. 8-71, 8-116 through Wikipedia's "Sodium chloride (data page)", 2 to 22
  mass % (ρ 1.0125 … 1.1640, n 1.3365 … 1.3721). Within 6.0e-4 (the CRC's four places; NaCl past 14 % a little below
  additive, as Fajans and Luehdemann find).
- KNO₃, 25 °C: Y.-C. Kao, C.-H. Tu, *J. Chem. Eng. Data* 54 (2009) 1927 (ThermoML `je800637t`), 0.38 to 3.82 mol/kg.
  Within 3.5e-4.
- CuSO₄, 25 °C: Urrejola 2010 and Hervello 2007 as above, 0.30 to 1.46 mol/kg. Within 2.6e-4.

The lab's own beakers of the same solutions (to 1.5 mol/kg; its volumes its own, Pitzer's, Stage 427) rise over their
water's within 5e-4 of the measured rise: NaCl and CuSO₄ within about 1 %, KNO₃ 3 to 7 % over (F&L's own KNO₃ sum is
0.02 over their measured salt; the rest the model's).

**Dispersion.** A solute's refraction is the D line's; across the visible it runs as water's (n² − 1)/(n² + 2) does,
and in the long wave a solution's index is water's (§20): no solute's dispersion is read.

## A bench centrifuge (Stage 468)

The bench centrifuge (GAME_SPEC §13 centrifuge; `docs/TDD_468_BENCH_CENTRIFUGE.md`): `data/centrifuges.json`. Read
2026-12-14.

**The machine.** Andreas Hettich GmbH & Co. KG, *ROTOFIX 32 A Operating Instructions*, AB1206DEENFRIT, Rev. 00 /
12.09 (a copy of Hettich's own document hosted by its UK distributor DJB Labcare), and Hettich's data sheet *ROTOFIX 32
A*, DS.0625-EN. Type 1206, not cooled; its swing-out rotor 1619 (6 places, 90°: operating instructions p. 76, read from
the rendered page; data sheet p. 8):
- the 15 mL conical tube (17 × 120 mm, adapter 1462-A) and the 50 mL (29 × 115 mm): 6 a rotor, 4000 rpm, **RCF 2701 at
  a radius of 151 mm** (to the tube's bottom; 1.118e-5 × 15.1 × 4000² = 2701, the manual's own law, p. 28);
- **run-up 22 s to 97 %** of its speed, **run-down 25 s** at brake step 1 (the rotor table's symbols; the data sheet's
  "run-up | run-down, braked in sec 22 | 25");
- speed **500 rpm** up to the rotor's most, **in steps of 100**; a running time of **1 to 99 minutes** or continuous
  (§12.2, p. 26);
- the lid opens only with the rotor at rest; after a speed sensor's fault "only after approx. **120 seconds**" (p. 33);
- an imbalance past what it permits switches the drive off **during the run-up**, error -3- (§15, p. 27); the weight
  difference it permits is **not stated**;
- the **sample's warming 10 K** at its most speed after an hour, without cooling (the rotor table's row and its
  footnote, pp. 65, 76);
- 366 × 430 × 257 mm, 23 kg, 300 VA; housing and lid metal (the data sheet).

**Gated:** `measured: the centrifuge's rotor` (its force at its tip and its ramps, as the manual gives them).
**Calibrated:** the windage's power to a tube at 4000 rpm (`windage_w`), so that a 15 mL tube of water held in it warms
10 K in an hour of the game's own heat losses (`measured: a 15 mL tube of water spun at 4000 rpm`): **0.52 W**, read
off the trend of thirteen runs from 0.1 to 1 W (TDD 468 §5: 9.90 K at 0.52 W; neighbours jitter ±0.15 K with the
guide's steps), held within 5 %.
**Design:** an imbalance shakes the machine over 2 g and trips its drive over 10 g (no maker's figure); unbraked it
coasts down in 120 s from 4000 rpm (the lid's wait after a fault: the manual does not give brake step 0's time).

## An ultracentrifuge (Stage 508)

The ultracentrifuge and its tube (GAME_SPEC §13 ultracentrifuge; `docs/TDD_508_ULTRACENTRIFUGE.md`):
`data/centrifuges.json`, `data/glassware.json`. Read 2026-12-15.

**The rotor.** Beckman Coulter, *MLS-50 Rotor*, TL-TB-023D, February 2008 (a published copy; the 2018 issue,
TL-TB-023CC, gives the same), for the Optima MAX tabletop ultracentrifuges: a swinging-bucket rotor of **4 buckets**,
**50 000 rpm**, **268 000, 201 000 and 133 000 × g at 95.8, 71.7 and 47.5 mm** of the axis; up in **8¼ min** and down in
**4**, fully loaded; rated for **1.2 g/mL**, a denser solution at no more than 50 000 √(1.2/ρ) rpm (its eq. 6). Its
buckets' caps close on O-rings and hold the room's pressure in the chamber's vacuum. Its tubes: **13 × 51 mm, 5 mL**, filled
to about **3.17 mm** of their top.
**Its gradients.** Figure 2 (p. 15): caesium chloride at equilibrium against the distance from the axis, each curve a full
tube of the densest homogeneous solution Figure 1 (p. 14) allows at its speed. At 40 000 rpm and 20 °C, from 1.573 g/mL,
read off the figure's grid (0.01 g/mL and 1 mm a line) to 0.003 g/mL: 1.402 at 54 mm, 1.442 at 59, 1.487 at 64, 1.537 at
69, 1.591 at 74, 1.649 at 79, 1.711 at 84, 1.777 at 89. The maker says neither how it computed them nor whether the
pressure is in them.
**The machine.** Beckman Coulter, *Optima MAX-XP*, data sheet DS-16528A, 2012: its chamber set **0 to 40 °C**, cooled
thermoelectrically, ± 2 °C; 73.9 × 61.7 × 34.5 cm; 105 kg.

**Gated:** `measured: the ultracentrifuge's rotor` (its forces at its three radii, its ramps, its rating, its tube's fill);
`measured: a tube of caesium chloride spun to rest in the ultracentrifuge lies in the maker's gradient`: ten days at
40 000 rpm, every density within **0.008 g/mL** of the maker's (held to 0.01); its rise from 54 to 89 mm 0.362 g/mL
against 0.375. The kernel flattens a gradient by its pressure (§6), which is the way the difference goes.
**Design:** set from 5 000 rpm in steps of 1 000; a timer to 99 h 59 min; it shakes over 0.1 g of imbalance and trips over
0.5 (the maker asks for tubes alike opposite each other and gives no figure); unbraked it coasts to rest in 20 min; a tube's
heat link to its chamber 0.05 W/K (5 g of water at its temperature within the hour); the tube's wall 0.55 mm (what its
5 mL leave), taken as glass where the maker's are clear plastics.

**A micropipette.** BRAND, *BLAUBRAND intraMARK* disposable micropipettes, cat. 708757, to DIN EN ISO 7550: **200 µL** to a
ring mark, **125 mm** long, accuracy **± 0.25 %**. Its outside diameter (2.4 mm), its ring's height (90 mm) and the 2 s it
drains in are designs; its bore, 1.68 mm, is what holds its volume. **Gated:** `micropipette: 0.2 mL to its ring`.
**Density by index.** J. B. Ifft, *A Quantitative Examination of the Buoyant Behavior of Macromolecules of Known Molecular
Weight in a Density Gradient at Equilibrium in the Ultracentrifuge*, thesis, California Institute of Technology, 1962,
Table VII: caesium chloride solutions from 1.25 to 1.90 g/mL at 25 °C lie on **ρ = 10.8601 n − 13.4974**
(g/mL; n at the sodium line, a Zeiss refractometer; the densities weighed in a micropipette) within 0.002 g/mL.
**Gated:** `measured: caesium chloride's density by its index`: the lab's own index and density, 2.2 to 10 mol/kg, within
**0.004 g/mL** of the line (held to 0.006). At 20 °C, where the bench's prism stands, the same line is within 0.004 too.

## Read by height (Stage 474)

The refractometer and the density meter (GAME_SPEC §13 `sample`; `docs/TDD_474_COLUMN_READ_BY_HEIGHT.md`):
`data/instruments.json`. Read 2026-12-14.

**The refractometer.** ATAGO Co., Ltd., the Abbe refractometer NAR-1T LIQUID (Cat. No. 1211), its catalogue page:
**nD 1.3000 to 1.7000**, its scale read to **0.0001**, **accuracy ±0.0002**; its prisms held by a water bath
(calibrated at 20 °C); its lamp at the sodium D line. The NAR-1T's own manual is not published; ATAGO's NAR-2T manual
(ManualsLib's copy) asks for **two or three drops** of a liquid on the prism. A drop is taken as 0.05 mL (design).
**Air.** P. E. Ciddor, *Refractive index of air: new equations for the visible and near infrared*, Appl. Opt. 35,
1566–1573 (1996), eq. (1): standard dry air (15 °C, 101 325 Pa, 450 ppm CO₂), (n − 1)·10⁸ = k₁/(k₀ − σ²) + k₃/(k₂ − σ²),
**k₀ 238.0185, k₁ 5 792 105, k₂ 57.362, k₃ 167 917 µm⁻²**; scaled to the room's air by its density, p/T (the ideal gas;
Ciddor's moist-air terms are left out, §20). An Abbe reads a sample against air: nD(air) = n(vacuum)/n(air).
**Water's index.** M. Daimon and A. Masumura, *Measurement of the refractive index of distilled water from the
near-infrared region to the ultraviolet region*, Appl. Opt. 46, 3811–3820 (2007): **1.333 349** (vacuum) at 589.3 nm,
20 °C; over Ciddor's air, **1.332 99**, read 1.3330 (the gate's water).
**Sodium chloride.** The CRC Handbook's "Concentrative properties of aqueous solutions" at 20 °C (Stage 460's rows):
the gate holds 2, 5, 10 and 14 % to the index's model, within 5e-4 (Stage 460: the model is within 7e-4 of the CRC,
wider than an Abbe's ±2e-4: TDD 474 §2).

**The density meter.** Anton Paar GmbH, *DMA 35 Instruction Manual*, E28IB002EN-N, appendix A.1: **0 to 3 g/cm³,
resolution 0.0001, accuracy 0.001 g/cm³**; its sample's temperature **0 to 40 °C, resolution 0.1, accuracy 0.2 °C**;
some **2 mL** drawn by its pump. **Water's density.** M. Tanaka, G. Girard, R. Davis, A. Peuto and N. Bignell,
*Recommended table for the density of water between 0 °C and 40 °C based on recent experimental reports*,
Metrologia 38, 301–309 (2001): **0.998 207 g/cm³** at 20 °C (the gate's water); NaCl solutions the CRC's at 20 °C.
**Design:** its U-tube's heat to the room, 0.42 W/K (2 mL of water settles to the room in some 20 s); a refractometer's
prism to the room, 0.05 W/K.

**Gated:** `measured: an Abbe refractometer reads water 1.3330` and `measured: a density meter reads water 0.9982`.

## Floating and banding (Stage 485)

Plastic beads for a density column (GAME_SPEC §6 A settling suspension, Floating and banding;
`docs/TDD_485_FLOATING_AND_BANDING.md`): `data/species.json`. Read 2026-12-14.

**The plastics' densities** (g/cm³, room temperature), each chosen within its sources' ranges:

| Plastic | RSC | AmesWeb | LibreTexts | Chosen |
|---|---|---|---|---|
| polypropylene (PP) | 0.89–0.91 | 0.905 | 0.90–0.92 | 0.905 |
| high-density polyethylene (HDPE) | 0.94–0.96 | 0.959 | 0.94–0.96 | 0.95 |
| polystyrene (PS, solid) | 1.04–1.11 | — | 1.03–1.06 | 1.05 |
| nylon 6,6 | — | 1.135 (extruded) | — | 1.14 |
| PMMA (acrylic) | — | 1.190 | — | 1.19 |
| PET | 1.38–1.40 | — | 1.35–1.38 | 1.39 |

- RSC Education, *Identifying polymers by density* (the Nuffield Foundation and the RSC's Practical Chemistry): the
  ranges as "the expected normal range of variation" (fillers and plasticisers move a sample outside them); its liquids
  at 20 °C: ethanol 0.79, ethanol–water 0.91 and 0.94, water 1.00, potassium carbonate solutions 1.15 and 1.38; its
  worked example: **PS floats in 1.15 and sinks in 1.00** (the gate: each plastic in water and in a 20 % NaCl solution,
  1.148 at 20 °C, the CRC's, against the RSC's pattern).
- AmesWeb, *Density of plastics and polymers* (its references: Machinery's Handbook, 30th ed.; Callister, *Materials
  Science and Engineering*, 7th ed.).
- Chemistry LibreTexts, *Sorting recyclable plastics by density* (ChemPRIME), Table 1.

**Their heat capacities: the ATHAS data bank.** U. Gaur, B. Wunderlich and co-authors, *Heat capacity and other
thermodynamic properties of linear macromolecules*, J. Phys. Chem. Ref. Data, recommended data at 298.15 K, J/(K mol of
repeat unit):

| Plastic | Paper | Table | State | Cp | Taken |
|---|---|---|---|---|---|
| polyethylene | II, 10, 119 (1981) | 9, 10 | amorphous 30.81, crystalline 21.70 a CH₂ | | HDPE 70 % crystalline: 48.87 a C₂H₄ |
| polypropylene | IV, 10, 1051 (1981) | 4, 5 | crystalline 67.76, amorphous 88.07 | | isotactic, half crystalline: 77.92 |
| polystyrene | V, 11, 313 (1982) | 3 | amorphous | 126.5 | 126.5 |
| PMMA | VI, 11, 1065 (1982) | 4 | amorphous | 137.0 | 137.0 |
| PET | VIII, 12, 65 (1983) | 10 | amorphous | 223.8 | 223.8 |
| nylon 6,6 | VIII, 12, 65 (1983) | 31 | below its glass transition | 329.2 | 329.2 |

The crystallinities are design (a bead's own varies with its making). **Design:** no reaction names a plastic, so its
formation terms are 0, as a wall's.

## An analytical ultracentrifuge (Stage 546)

`data/centrifuges.json` (`analytical_ultracentrifuge`), `data/glassware.json` (`sector_cell`); GAME_SPEC §13
analytical_ultracentrifuge; `docs/TDD_546_SCANNED_WHILE_IT_SPINS.md`. Read 2026-12-16.

**The rotor and its cells.** Beckman Coulter, *An-50 Ti and An-60 Ti Analytical Rotor, Cells, and Counterbalance*,
LXL/A-TB-003HA, October 2011, for the Optima XL-A: the An-60 Ti has **4 holes**, three for cells and one for the
counterbalance; **60 000 rpm**; **262 000 × g at 65 mm** and **290 000 at 72**; up in **3 min** and down in **3½**; 0 to
40 °C; opposing cells matched within **0.5 g**. A double-sector centrepiece: two sectors of **2.5°**, **12 mm** for the light
to cross, **14 mm** long, **0.45 mL** a sector; for equilibrium, a column of some 3 mm.

**The scan.** B. Demeler, *Analytical Ultracentrifuge User Guide, Volume 1: Hardware*: absorbance from 190 to 800 nm, one
sector's solvent taken from the other's sample, best kept at about 1 or less.

**Gated:** `analytical ultracentrifuge: its rotor is an An-60 Ti's, its cell a sector's 0.45 mL and 14 mm` (its two forces, its
cell's cross-section and its height full).
**Design:** set from 3000 rpm (where the maker calibrates it) in steps of 1000; it shakes over 0.5 g and cuts out over 2;
380 to 780 nm (the game's light); read each 0.1 mm, to 0.001 of absorbance and 0.01 mm, with no noise; the cell a round one
of the sector's cross-section, its wall 0.3 mm; the machine drawn at the benchtop ultracentrifuge's size.

## Haemoglobin (Stage 546)

Species `haemoglobin`: horse oxyhaemoglobin, whole. Read 2026-12-16.

**Its mass.** UniProt P01958 and P02062 (the horse's α and β chains): two of each with four haems and four O₂,
C2950H4504Fe4N788O822S8, **64 641 g/mol**.
**Its volume, speed and diffusion.** P. G. Squire and M. E. Himmel, *Hydrodynamics and protein hydration*, Arch. Biochem.
Biophys. 196 (1979) 165, Table I, protein 18, horse oxyhaemoglobin (read from its scan; BioNumbers 100245): v̄ **0.750 cm³/g**,
s°₂₀,w **4.22 S**, D°₂₀,w **6.02 × 10⁻⁷ cm²/s**, M 64 610. The species holds v̄ (48 481 cm³/mol) and D (6.89 × 10⁻⁷ cm²/s at
25 °C, as T over the water's viscosity); **s is not given to the game**: it follows, M D (1 − v̄ρ)/RT = 4.01 S, 5 % under the
table's. The table's own s and D give M 67 980, 5 % over its M: that is the table's spread.
**Its colour.** S. Prahl, *Tabulated molar extinction coefficient for hemoglobin in water*
(omlc.org/spectra/hemoglobin/summary.html), from W. B. Gratzer and N. Kollias: oxyhaemoglobin, every 2 nm, a tetramer
(`data/optics/haemoglobin_oxy.csv`): 53 292 L/mol/cm at 542 nm, 32 613 at 560, 3200 at 600.

**Gated:** `measured: haemoglobin falls in a spun column at Squire and Himmel's` (a cell spun at 60 000 rpm: s 4.02 S, held
within 6 % of 4.22; D 6.10 × 10⁻⁷, within 5 % of 6.02; spun to rest, M 64 850, within 2 % of 64 610; the same at steps of 10
and 300 s); `measured: haemoglobin absorbs as Prahl's table has it`; and through the machine, `analytical ultracentrifuge:
haemoglobin's mass from its boundary's speed and spread, read off the scan` (M 65 360) and `... from its rest at a lower speed`
(64 830).

## Estimated values (Stage 510)

A value for which no measurement of its own was read and which is taken from something else is **estimated**
(`data/sources.json`, GAME_SPEC §4.1 "Where a value comes from"): its entry says from what, by which method and what
error is expected. Twenty-eight entries were at Stage 510, all of them in the data before it as calibrated or design; no
value moved. Stage 519 found two more among the measured diffusion coefficients, and scored the methods an estimator now
covers ("Estimators (Stage 519)" below); the rest read "not scored".

| Method | What it is | Where |
|---|---|---|
| `sum_of_parts` | Neumann and Kopp's rule for a solid; a complex's or an ion's parts in water, the reaction's own change nought | the heat capacities of the complexes, EDTA's and the dye's forms, the copper hydroxo ions, brochantite, the ammine salt, iron(III) hydroxide; the carbinol's enthalpy |
| `stand_in` | the nearest substance that has a value | the salts' growth and nucleation as copper sulfate pentahydrate's; the hydrates' conductivities as the nearest minerals'; dissolved iodine's and hydrogen peroxide's heat capacity and volume as the pure substance's; bisulfate's volume as sulfate's; nitrogen in air as oxygen's; ethanol's radiant fraction as methanol's; porcelain's heat capacity as mullite's; the nitride's rate from the oxide's |
| `interpolated` | between two neighbours, by composition | alum's 3-hydrate; the lower copper ammines' spectra |
| `correlation` | a published correlation by the molecule's size | the diffusion coefficients of acetic, phosphoric and phthalic acids and of the indicators' forms |
| `scaled` | a like substance's curve, scaled or moved to a value measured of its own | hydrogen chromate's and iron dithiocyanate's spectra |

A single entry can still hold both: `solutions.json/pairs` is one entry, measured, and its text names the pairs that
borrow another salt's (the copper ammines with sulfate, iron(III) with nitrate, FeSCN²⁺ with nitrate).

## Estimators (Stage 519)

The numbers of `data/estimators.json`, read on 2026-12-15. (Stage 532: a liquid's other phases are made by them where its row gives nothing.) Each law is held to an example
its own source works, and each method is scored on the game's measured and calibrated rows (`docs/TDD_519_ESTIMATORS.md`).
**Gated:** `estimate: each law gives its source's own example (Stage 519)`; ctest `estimates_holdout`.

| Numbers | Source | What was read | Held to | Confidence |
|---|---|---|---|---|
| `hydrate` | Glasser and Jenkins 2016, Phys. Chem. Chem. Phys. 18, 21226, Table 3 (the authors' copy, wrap.warwick.ac.uk/81104) | a hydrate's difference from its dry salt for each water: 0.0245 nm³, −298.6 kJ/mol, entropy 40.9 and heat capacity 42.8 J/(mol K) | five waters on copper sulfate | High for the mean; ±20 kJ/mol over the game's six hydrates |
| `volume_entropy`, `volume_heat_capacity` | the same, Table 2 | S° = 1360 V + 15 (hydrates 1579 V + 6); Cp = 1322 V − 0.8, V in nm³ a formula unit | its worked K₂SnCl₆: 0.2514 nm³, 356.9 and 331.6 J/(mol K) | Medium: 8 % and 15 % in the middle here |
| `kopp` | Felder and Rousseau, *Elementary Principles of Chemical Processes*, Table B.10 (from Himmelblau 1974) | an atom's share, J/(mol K): C 7.5, H 9.6, Si 16, O 17, F 21, P 23, S 26, any other 26 | slaked lime, 79.2 | Medium: 8 % in the middle |
| `ion_volumes/atom_nm3` | the 18 Å³ rule (Kempster and Lipson 1972), as M. Spillman's HofCalc page works it | 0.018 nm³ for each atom but hydrogen | chlorothiazide, 17 atoms, 306 Å³ | A first guess only: the ions' shares are fitted on it. Glasser and Jenkins's Table 1 prints it as for every atom, which would be far too much |
| `ion_volumes/ridge`, `ion_enthalpies/ridge` | the game's own fit | how firmly an ion's fitted share is held towards nought: 0.3 and 3 | the hold-out, least among round values from 0.01 to 10 and flat about it | — |
| `fuller` | Fuller, Schettler and Giddings's equation as Langenberg et al. 2020 print it (Atmos. Chem. Phys. 20, 3669, eqs. 9, 10); Fuller, Ensley and Giddings 1969's diffusion volumes as Gu, Cheng and Tang 2018's Table 1 prints them (CC BY 4.0; Stage 674: read first in COMSOL's manual, every one the same) | 0.00143 T^1.75 / (p √M (Σa^⅓ + Σb^⅓)²), bar and cm²/s; atoms, rings, molecules; air 19.7 | methane in air at 0 °C, 0.180 (Langenberg's Table 3); carbon dioxide in nitrogen at 305 K and 27.6 bar, 0.0062 (Dutta 2009) | High: 5 % in the middle |
| `joback` | Joback and Reid 1987, Chem. Eng. Commun. 57, 233, as the `thermo` library tabulates it (MIT; Stage 674: read first in Wikipedia's "Joback method", every value the same) | 24 of its 41 groups: enthalpy and Gibbs energy of formation, heat capacity | acetone: −217.83 and −154.54 kJ/mol, 75.33 J/(mol K) at 300 K | Medium: the original was not read; a ring's six CH₂ give cyclohexane 30 kJ/mol too much |

The Royal Society of Chemistry's site refuses automated reading, so the published version of Glasser and Jenkins 2016 was
not compared with the authors' copy. That copy is under CC BY-NC 3.0: its regression constants are cited, and its table of
ions is not copied.

## The terms of the sources (Stage 510)

Each entry but a design says the terms its source is used under (`licence`, of the file's `licences`; ctest
`data_sources`; `tools/check_sources.py --terms` lists those to review). **This records what was read. It is no legal
advice, and a review by someone qualified comes before a public release** (`docs/roadmap/UPPER_YEARS_ORGANIC_BIO_POLYMER.md`
§5). Pages read on 2026-12-15:

| Terms | Status | Read | What is under them |
|---|---|---|---|
| `own` | open | — | the game's own choices and fits by eye |
| `facts` | open | not read source by source | single values and a fit's constants, cited |
| `us_gov` | open | nist.gov/open/license: "Works authored by NIST employees are not subject to Copyright protection within the United States"; foreign rights reserved; no date given for NBS's. USGS's page could not be read; the malachite file's header records the library as public domain (read 2026-11-21). The Journal of Research, Section A: "The papers are in the public domain and are not subject to copyright in the United States" (PubMed Central's record of Martin 1960). Not settled: neon's author was at Johns Hopkins, not the Bureau, so that statement alone covers the paper; NSRDS-NBS 22 (1969) came after the Standard Reference Data Act (1968), and prints no claim | Kelly's colour centroids, chromate, copper sulfate, the lamps' and the flames' lines (NBS, Stage 520); malachite (USGS) |
| `cc0` | open | refractiveindex.info/about: "made freely available under the CC0 1.0 Universal Public Domain Dedication" | the metals' n and k, water's and silica's long-wave indices |
| `mit` | open | the `thermo` library's LICENSE.txt (Stage 674) | Joback and Reid's groups: every value the same as in its table |
| `cc_by` | open | Gu, Cheng and Tang 2018 (R. Soc. Open Sci. 5, 171936): "published by the Royal Society under the terms of the Creative Commons Attribution License" 4.0 (Stage 674) | Fuller's diffusion volumes: its Table 1 has the same 19 constants, and air's; they had been read in COMSOL's manual, which may not be copied |
| `cc_by_sa` | open | the CIE's own metadata for both files: "Creative Commons Attribution-ShareAlike 4.0 International" (Stage 674; cvrl.org, where they were read, did not answer; its archived pages state none) | the CIE 1931 observer and D65: every value the same as in the CIE's files. They stay under it |
| `phreeqc` | open | PHREEQC's NOTICE.TXT: "You may, without any fee or cost, use, copy, modify, or distribute this software, and any derivative works thereof"; its notice goes with copies, changes are said (Stage 674; `THIRD_PARTY.md`) | the mixing terms; the parameters' change with temperature (some of them Silvester and Pitzer's, a Department of Energy report's whose record states no terms, and Höffler's, whose thesis refused reading) |
| `iapws` | open | each release: "Publication in whole or in part is allowed in all countries provided that attribution is given to the International Association for the Properties of Water and Steam" (Stage 675) | water's property rows, computed from its formulations |
| `no_terms` | unsaid | nothing on reuse, at most a copyright line (Stage 674): RIT's Munsell page; OMLC's crystal violet and haemoglobin pages; Iowa State's record of Lindstrom 1959; the Danish academy's scan of Bjerrum 1932; *Acta Chemica Scandinavica*'s archived front page; J-STAGE's page of Ozutsumi et al. 1992 | the Munsell renotation and the names made from it, crystal violet, oxyhaemoglobin, eriochrome black T's forms, the copper ammines, tetrachlorocobaltate, iron's thiocyanates |
| `asks` | unsaid | the publisher in general, nothing of these numbers (Stage 674): AIP asks permission to "republish content (e.g., excerpts, figures, tables)"; the *Journal of Pyrotechnics*: "you may not distribute articles outside your immediate organisation"; IOP and Gordon and Breach reserve all rights; the ACS asks permission for "charts and graphs" | the ions' volumes (Krumgalz, Pogorelsky and Pitzer), the flames' molecular bands (Meyerriecks and Kosanke), CO₂*'s continuum (Raposo et al.), a diffusion flame's temperature (Norton et al.), three indicators' forms (Tamura, Hoang, Tobey) |
| `forbids` | restricted | McBeath et al.'s manuscript: CC BY-NC-ND 4.0. Pursell and Pursell's supporting information: CC BY-NC 4.0. The thesis that reprints Kojima et al.: "it is not permitted to download, forward or distribute the text or part of it". (Lienhard's textbook, "for your personal use or for non-profit instructional use", was the fourth: Stage 675 computes water's and air's rows instead) | permanganate, triiodide and iodine in water, C₂* against CH*. **Kept only until an open source replaces each** (`docs/TDD_674_LICENCES.md` §3) |

The long-wave and the visible index of ice are cited from
refractiveindex.info's CC0 copy: all 56 rows are the same as in the authors' file, whose page states no terms.

**Not read** (Stage 674): cvrl.org and actachemscand.org did not answer; the ACS's, APS's, RSC's and DTIC's pages, eScholarship and
Höffler's thesis refused; J-STAGE's page of terms was down.

The NIST Chemistry WebBook is Standard Reference Data too ("All rights reserved"); the game cites single values from it
(`facts`) and holds no extract of it. Three entries were under restricted terms until Stage 520 (the lamps' and the flames'
lines an extract of NIST's Atomic Spectra Database, iodine vapour's spectrum under CC BY-NC-SA 2.5): they are replaced
(`docs/TDD_520_OPEN_SPECTRA.md`). The checker refuses a restricted one that does not say why it is kept.

## Caesium chloride (Stage 508)

The salt a rotor's density gradient is made of (`docs/TDD_508_ULTRACENTRIFUGE.md`). Read 2026-12-15 from the sources'
pages. Gated in `native/tests/test_caesium.cpp`, the refraction in `native/tests/game/test_column_lab.cpp`.

- **Cs⁺ and CsCl(s): ΔfH°, S°, the crystal's Cp** (measured): the NBS tables (Wagman et al. 1982), pp. 2-367, 2-368:
  Cs⁺ (ao) −258.28 kJ/mol, 133.05 J/(mol K); CsCl (cr) −443.04, 101.17, Cp 52.47. High confidence.
- **Cs⁺: Cp** (measured): OBIGT (CHNOSZ, `inorganic_aq.csv`): −6.29 cal/(mol K); on the model's footing, less 216.35 J
  a unit of charge, −242.667.
- **CsCl(s): density** (measured): NBS Circular 539, vol. II (1953), p. 45: cubic, a = 4.123 Å at 25 °C, one formula a
  cell: 3.988 g/cm³. High confidence.
- **Volumes** (measured): Krumgalz, Pogorelsky and Pitzer 1996 (*J. Phys. Chem. Ref. Data* 25, 663), Table 2, p. 670:
  V⁰ 39.155 cm³/mol (Cs⁺ 21.331 with the table's Cl⁻ 17.824), β⁰ 1.0732e-5, β¹ 1.9031e-5, C −0.5218e-6, to 11.4 mol/kg.
  High confidence.
- **Activities at 25 °C** (fitted): Hamer and Wu 1972 (*J. Phys. Chem. Ref. Data* 1, 1047), Table 45, p. 1081:
  evaluated φ and γ to 11 mol/kg. Pitzer's three terms fitted to every row from 0.1 to 11, φ and ln γ alike: β⁰ 0.035988,
  β¹ 0.035684, C^φ −0.000883: φ within 0.0095, γ within 0.9 %.
- **Their change with temperature** (fitted): to the NBS tables' heats of dilution (pp. 2-367, 2-368, to 5 mol/kg) and to
  the solubilities below, 0.3 to 40 °C, one term a parameter: −49.557, −228.32, 3.1113. Medium confidence: nothing was
  read of its activities off 25 °C past 5 mol/kg.
- **Solubility** (measured; the gate): IUPAC Solubility Data Series 47 (Cohen-Adad's evaluation), p. 378: 61.89 % by
  mass at 0.3 °C, 63.48 at 10, 64.96 at 20, 65.64 at 25 (1.918 g/mL), 66.29 at 30, 67.50 at 40. The game's molality is
  0.8 % under at 25 °C, 1.4 at 20, 2.9 at 10, 4.9 at 0.3: the kernel tapers the temperature terms past an ionic strength
  of 10 (Stage 341).
- **Cs⁺: diffusion** (measured, second hand): Boudreau 1997's line as the R package marelac holds it, 10.3 + 0.416 t
  (1e-10 m²/s): 2.07e-9 at 25 °C. Medium confidence.
- **Cs⁺: molar refraction** (measured): Fajans and Lühdemann 1935 (above, "Ionic molar refractions"), Tabelle 2: 6.535
  cm³/mol. Their CsCl (Tabelle 3, p. 153) is 15.60; with Cl⁻ the ions' sum is 15.595.
- **The gradient at rest in a rotor** (the gate; no value of it is in `data/`): Ifft, Voet and Vinograd 1961 (*J. Phys.
  Chem.* 65, 1138; read in Ifft's thesis, Caltech 1962), Table I: β(ρ), dρ/dr = ω² r / β, 25 °C, compression left out. The
  game's β is within 2.5 % from 1.15 to 1.80 g/mL (5 at 1.85). The pressure's part is Hearst, Ifft and Vinograd 1961 (*PNAS* 47, 1015),
  Table 2, its second term.
- **Crystallizing** (estimated): potassium chloride's growth and nucleation, a stand-in. **Its powder** (design): white,
  reflectance 0.85.
- **Not read:** a Born radius (the table's default, 3 Å, stands: its solubility in water and ethanol is not to be
  trusted); its flame's lines.

## A substance's phases (Stage 532)

`docs/TDD_532_PHASE_SIBLINGS.md`; GAME_SPEC §8, "A substance's phases". Fetched 2026-12-16.

| Value | Used | Source | Gate | Confidence |
|---|---|---|---|---|
| Each liquid's melting point and heat of fusion (`species.json`, `melts`) | ethanol −114.15 °C, 4.931 kJ/mol; acetone −96.53 °C, 5.715; cyclohexane 6.67 °C, 2.6769; dodecane −9.56 °C, 36.836 | NIST WebBook's phase-change rows, each by calorimetry: Haida, Suga and Seki 1977 (159.00 K); Kelley 1929 (176.62 K); Ruehrwein and Huffman 1943 (279.82 K); Finke, Gross, Waddington and Huffman 1954 (263.59 K) | `measured: each liquid's solid melts where it was measured to, with the heat it was measured to take (Stage 532)` | high |
| Mercury's | −38.83 °C, 2.2953 kJ/mol | Busey and Giauque 1953 (*J. Am. Chem. Soc.* 75, 806), 2295.3 ± 0.8 J/mol, as a review of calorimetry's reference materials retains it | the same | high |
| Solid mercury's density | 14.182 g/cm³ | Its rhombohedral cell at the triple point, a 347.64 pm and c 673.20 pm in the hexagonal setting, three atoms, as Wikipedia's *Mercury (element)* tabulates it; 14.184 is printed elsewhere | (the same: denser than its melt) | medium (secondary) |
| Solid cyclohexane's density | 0.8456 g/cm³ | Its plastic crystal's cubic cell, a = 8.712 Å at 255 K, four molecules: *IUCrData* 2023, 8, x230114 | (the same: denser than its melt) | high |
| Solid acetone's heat capacity | 96 J/(mol K) | Maass and Walbauer 1925, at 173 K, by NIST WebBook | the same | medium |
| Dodecane's supercooling | 3 K | Bulk dodecane by calorimetry, about 3 °C: *Oil Gas Sci. Technol.* 2018, ogst170116 (the page refuses automated reading: one line of it was read, in a search's results) | `phases: a liquid cooled past its freezing point supercools as it was measured to, …` | low |
| Cyclohexane's supercooling | 0.1 K | Read off a cooling curve: a glass tube in an ice bath, stirred, some 2 K a minute, a dip of less than 0.1 K under 6.52 °C (University of Calgary, general chemistry, Experiment 15, Figure 15-1; www2.chem21labs.com/labfiles/uofc_gl15_lab.pdf). A 2 mm droplet that touches nothing goes to about 0 °C first (arXiv 2505.22001, Figure 3b) | the same | medium: one tube's |
| A solid's density where none is measured | 1.12 of its liquid's | Goodman, Wilding, Oscarson and Rowley 2004 (*J. Chem. Eng. Data* 49, 1512): ρs = (1.28 − 0.16 T/Tt) ρl(Tt), organic compounds, some 6 %; the equation as the `chemicals` library documents it. Solid cyclohexane by it 0.867 against 0.846 measured (2.5 %) | `phase family: what it makes stands after all the data lists, …` | medium |
| A solid's heat capacity where none is measured | the sum of its atoms' | Kopp's rule ("Estimators") | `estimate: each law gives its source's own example (Stage 519)` | medium |
| A liquid's melting and boiling points, heats of fusion and vaporization where its row gives none | the sum of its groups' | Joback and Reid 1987 (*Chem. Eng. Commun.* 57, 233), as Wikipedia's *Joback method* tabulates them; acetone by them boils at 322.11 K, melts at 173.5 K, takes 29.018 and 5.125 kJ/mol | `estimate: each law gives its source's own example (Stage 519)`; `bench/estimates/holdout.json`: on the four liquids with a structure, root mean square, boiling 12 K, vaporization 2.8 kJ/mol, melting 59 K (cyclohexane 111 K low), fusion 5.0 kJ/mol | medium; melting low |
| A first crystal where its liquid's supercooling is not given | 0.0114 of its melting point under it; 1.0588e13 a kilogram a second; a barrier whose exponent is 22.9 there | **calibrated**: dodecane's share (3 K of 263.59), between cyclohexane's (0.0004) and water's (0.0383); the rest water's (Wilson and Haymet 2016; "Ice") | `phases: the family's surface step …` | low |
| A solid's grains and its surface in its melt | 100 µm; 1e5 mol/m²/s | **calibrated**: ice's ("Ice") | `phases: a liquid cooled past its freezing point …` | low |
| A solid's sublimation | its vapour pressure's flux into vacuum, every molecule sticking | Hertz and Knudsen, as iodine's row has it ("Iodine") | `phases: the family's surface step …`; `phases: ice in dry gas …` (259.9 Pa over ice at −10 °C, IAPWS R14-08's equation) | medium |

## Molten metals (Stage 582)

Lead, zinc and aluminium melt, each to a liquid of its own (GAME_SPEC §8, A substance's phases; §10, Each liquid's own).
Read 2026-12-18. The rows are written by `tools/molten_data.py` from each source's own equations; held by the gate tests
"measured: each molten metal's solid melts at its fixed point" (`native/tests/test_phases.cpp`) and "measured: molten
lead is the NEA handbook's" (`native/tests/test_liquids.cpp`), each at its source's temperatures.

**Melting (measured).** Each at its fixed point of ITS-90 (Preston-Thomas 1990: lead 600.612 K, zinc 692.677 K,
aluminium 933.473 K), each heat of fusion and liquid heat capacity NIST-JANAF's (Chase 1998, the tables Pb-004, Zn-004,
Al-004, read at janaf.nist.gov): lead 4.774 kJ/mol (13.273 − 8.499 at its melting point) and 30.627 J/mol K at it
(30.332 at 700 K, 30.016 at 800 K); zinc 7.322 kJ/mol and 31.380 J/mol K, constant; aluminium 10.711 kJ/mol and 31.751
J/mol K, constant (NIST WebBook's Shomate A 31.75104). The NEA handbook gives lead 23.07 ± 0.14 kJ/kg (4.780 kJ/mol);
Leitner et al. 2017 measured aluminium's by pulse heating, 360 kJ/kg (9.7 kJ/mol, a tenth under JANAF's). The liquid's
enthalpy and entropy are levelled on its solid's rows at the melting point (Stage 532's `level`), so it melts exactly
there with that heat. Confidence: high.

**Lead (measured).** OECD/NEA, Handbook on Lead-bismuth Eutectic Alloy and Lead Properties, Materials Compatibility,
Thermal-hydraulics and Technologies, 2015 edition (NEA No. 7268), Table 2.19.1 (p. 129), read in full: density ρ =
11441 − 1.2795 T kg/m³ (601 to 1900 K, 1 %); viscosity η = 4.55·10⁻⁴ exp(1069 / T) Pa s (601 to 1500 K, 5 %); heat
capacity 176.2 − 4.923·10⁻² T + 1.544·10⁻⁵ T² − 1.524·10⁶ T⁻² J/kg K (601 to 1300 K, 5 %); thermal conductivity 9.2 +
0.011 T W/m K (601 to 1400 K, 15 %); sound u = 1953 − 0.246 T m/s (601 to 2000 K, 2 %); surface tension 525.9 − 0.113 T
mN/m (601 to 1300 K, 4 %, from Jauch 1986). Assael et al. 2012 (High Temp.–High Press. 41, 161) give 10656 − 1.239 (T −
600.61) kg/m³ (0.9 %) and Assael et al. 2017 (High Temp.–High Press. 46, 391, the NIST manuscript PMC5772911) 16.093 +
0.0078526 (T − 600.61) W/m K (17 %): within the handbook's own errors. Confidence: high (conduction: medium).

**Zinc (measured).** Assael, Armyra, Brillo, Stankus, Wu and Wakeham 2012 (J. Phys. Chem. Ref. Data 41, 033101), read in
full (DLR's repository): Eq. 1 and Table 2, ρ = 6559 − 0.884 (T − 692.677) kg/m³ (692 to 910 K, 0.7 %); Eq. 2 and Table
5, log₁₀(η / mPa s) = −0.3291 + 631.12 / T (695 to 1100 K, 9.3 %); its Table 3, 3.737 mPa s at 700 K. Read through
yamdb (Weier et al. 2024, arXiv:2402.10922, its data file metals.yml), which copies each coefficient from its paper:
conduction 9.592 + 0.05760 T W/m K, yamdb's line through Iida and Guthrie 2015 (The Thermophysical Properties of
Metallic Liquids, Table 17.11, 692 to 873 K; no reference correlation exists, Assael et al. 2018, Table 8); surface
tension 789 − 0.21 (T − 693) mN/m (Mills and Su 2006, Int. Mater. Rev. 51, 329, as LLNL-TR-750486 also tabulates it;
Keene 1993 gives 817 − 0.227 (T − 693.15)); sound 3082 − 0.337 T m/s (Blairs 2007, Int. Mater. Rev. 52, 321).
Confidence: high (density, viscosity), medium (the rest).

**Aluminium (measured).** Assael, Kakosimos, Banish, Brillo, Egry, Brooks, Quested, Mills, Nagashima, Sato and Wakeham
2006 (J. Phys. Chem. Ref. Data 35, 285), read through yamdb, the LLNL report and Leitner's article, which agree: ρ =
2377.23 − 0.311 (T − 933.47) kg/m³ (933 to 1190 K, 0.7 %, read in its abstract); log₁₀(η / mPa s) = −0.7324 + 803.49 / T
(933 to 1270 K, 13.7 %). Leitner, Leitner, Schmon, Aziz and Pottlacher 2017 (Metall. Mater. Trans. A 48, 3036, open
access), Table I, read: conduction 33.9 + 7.892·10⁻² T − 2.099·10⁻⁵ T² W/m K (melting point to 1491 K); surface tension
by electromagnetic levitation 993 − 0.127 T mN/m (melting point to 1550 K), as aluminium is in air (oxide-free, Mills and
Su: some 1050 mN/m at the melting point); its density 2670 − 0.299 T, within 0.6 % of Assael's. Sound 5122 − 0.474 T
m/s (Blairs 2007, through yamdb). Confidence: high (density), medium (the rest).

**Compressibility (derived from measured).** None of the three has an isothermal compressibility measured; the adiabatic
one is, by its speed of sound, κ_S = 1 / (ρ u²), and the thermodynamic identity gives the isothermal, κ_T = κ_S + T α² / (ρ
c_p), α the density line's own expansion: lead 3.42·10⁻¹¹ per Pa at its melting point (the NEA's bulk modulus, 34.8 GPa,
gives the same κ_S), zinc 2.3·10⁻¹¹ and aluminium 2.5·10⁻¹¹. A cubic in t fitted to it over each range, within a part in
10⁵. Confidence: medium.

**With the other liquids (design).** A molten metal and a molecular liquid (water, ethanol, acetone, cyclohexane,
dodecane) take up none of each other: each pair NRTL's with tau 40 both ways and mercury's alpha, 0.1, so each stands in
the other at exp(−40) of its activity, under a quantum at a bench's amounts. None is measured. With no pair they mixed
ideally, and a 30 g lump of aluminium in water at 80 C went into it as a melt within ten seconds (its melt's activity
there 0.21 of the solid's, and ideal mixing outweighs that); with mercury's measured pairs (mercury in water at 5.4·10⁻⁹)
a solid metal under water would still send a trace of melt into it, which no metal does.

**Not measured here.** Their angle of contact with glass (none: each wets glass as water does, which a liquid metal does
not); the dispersion part of their surface tension (none: all of it, as an oil's); how they mix with each other and with
mercury (no pair: ideally; lead and zinc in truth separate below some 800 C).

## What lies in a vessel (Stage 589)

A vessel's walls meet what lies in it by its bed's conduction, at its floor and now at its sides, and by radiation
(GAME_SPEC §6, What lies in a vessel). Read 2026-12-19 from Lienhard and Lienhard, A Heat Transfer Textbook, 6th ed.
v6.00 (2024, the free edition at ahtt.mit.edu, the source of the walls' own emittance since Stage 53). Held by the gate
tests "measured: a metal's grains, magnesium oxide's and graphite's conduct at Lienhard's Tables A.1 and A.2" and
"measured: water radiates by its long-wave index as Lienhard's Table 10.1 gives it" (`native/tests/game/test_walls.cpp`).

**The grains' conduction (measured).** Table A.1 (Properties of metallic solids), k at 20 °C: aluminium (pure) 237,
copper (pure) 398, iron (pure) 80, lead 35, magnesium 156, silver (99.99+ %) 427, zinc 121 W/(m K). Table A.2
(Properties of nonmetallic solids), at 27 °C: magnesium oxide, polycrystalline (98 % dense), 48 W/(m K); AGOT graphite
138 across its extrusion axis and 220 along it ("k varies with structure"), a grain of random orientation taken as their
mean over its three axes, (2 × 138 + 220) / 3 = 165.3. Each is its value at room temperature, held at any (Table A.1's
aluminium 238 at 200 °C, 228 at 400 °C; lead 34 at 100 °C, 32 at 300 °C): a bed's conduction goes as a slow function of
its grains' (Zehner and Schlünder's), and its gas sets most of it. Confidence: high.

**A grain with none measured (estimated).** Its class's middle (`Lab::Impl::inside`, from the table's own rows): the
measured metals' median, 156 W/(m K), or the rest's (the four copper salts' stand-ins of Stage 53, ice, magnesium oxide
and graphite), 2.92 W/(m K). Each measured row held out against the median of the others is off by a typical factor of
2.5 (metals) and 2.7 (the rest), the test "walls: a solid with no conductivity measured is its class's middle". Before
this stage a bed with none measured conducted as its gas alone. Confidence: low, and little hangs on it: a bed of grains
a hundred times its gas conducts some three times as well as one of grains ten times it.

**Emittance (one source, the thermal camera's).** A solid's or a liquid's is its long-wave emissivity where tabled
(data/optics/media.json "lwir" "emissivity", Stage 46), else its hemispherical emittance from its long-wave n + ik
where measured (water's, Hale and Querry), each point of the band its own (Fresnel's, the two polarizations' mean, over
the hemisphere by its projected solid angle), else its class's: a metal the tabled metals' median, any other 0.9 (the
camera's own). Table 10.1 (Total emittances for a variety of surfaces) checks it: water at least 0.1 mm thick, 40 °C,
0.96; ice, 0 °C, 0.97 to 0.98; aluminium polished 0.04 to 0.06, commercial sheet 0.09, heavily oxidized 0.20 to 0.33;
lead polished 0.05 to 0.08, oxidized 0.63; mercury 0.10 to 0.12; "most metals have quite low emittances, unless they are
oxidized. Most nonmetals have emittances that are quite high". The metals' tabled values are their clean faces' (from
their n + ik): a lab's metal dulled or oxidized radiates more, two to ten times. Confidence: medium (metals: low; it
matters little, a metal's radiation is a small part of what it takes).

## Salts by their solubility (Stage 539)

A salt's row gives its solubility product and its heat of solution; its enthalpy and entropy follow from them and from its ions'
(`chemdata/salts`). Where no heat was measured its entropy is Glasser and Jenkins's, by its volume ("Estimators (Stage 519)"),
and its heat capacity is Kopp's. `docs/TDD_539_SALTS_ON_DEMAND.md` sets the constants against other databases'.

**The constants** are `minteq.v4.dat`'s at 25 °C (PHREEQC v3, `github.com/usgs-coupled/phreeqc3`, read 2026-12-16), in each
salt's own ions. **The densities** are from unit cells in the Crystallography Open Database (crystallography.net, CC0, read
2026-12-16).

| Salt | log K | ΔH, kJ/mol | Density, g/cm³ | COD entry |
|---|---|---|---|---|
| AgI (`silver_iodide`) | -16.08 | 110 | 5.68 | 1011025 (5.683) |
| Ag2CrO4 (`silver_chromate`) | -11.59 | 62 | 5.623 | 1509782 |
| BaCrO4 (`barium_chromate`) | -9.67 | 33 | 4.559 | 5910178 |
| SrSO4 (`strontium_sulfate`) | -6.62 | 2 | 3.976 | 9004091 |
| Ag2SO4 (`silver_sulfate`) | -4.82 | 17 | 5.456 | 8103403 |
| Ag2CO3 (`silver_carbonate`) | -11.09 | 42.15 | 6.073 | 1007035 |
| ZnCO3 (`zinc_carbonate`) | -10.0 | -15.84 | 4.435 | 9000099 |
| NiCO3 (`nickel_carbonate`) | -6.87 | -41.589 | 4.358 | 9007712 |
| CoCO3 (`cobalt_carbonate`) | -9.98 | -12.761 | 4.208 | 9007713 |
| MnCO3 (`manganese_carbonate`) | -10.58 | -1.88 | 3.711 | 2101387 |
| CaHPO4.2H2O (`calcium_hydrogen_phosphate`) | -6.62 | 8.0 | 2.319 | 2310526 |
| MgHPO4.3H2O (`magnesium_hydrogen_phosphate`) | -5.8 | not measured | 2.122 | 9009617 |
| Zn3(PO4)2.4H2O (`zinc_phosphate`) | -35.42 | not measured | 3.097 | 9011154 |
| Ni3(PO4)2 (`nickel_phosphate`) | -31.3 | not measured | 4.39 | 2300038 |
| Ni(OH)2 (`nickel_hydroxide`) | -15.2 | 15.66 | 3.961 | 9011314 |
| Mn(OH)2 (`manganese_hydroxide`) | -12.8 | 14.61 | 3.267 | 9009111 |
| SrCO3 (`strontium_carbonate`) | -9.27 | -1.67 | 3.786 | 9013802 |
| FeCO3 (`iron_ii_carbonate`) | -10.24 | -16 | 3.944 | 9000098 |
| BaHPO4 (`barium_hydrogen_phosphate`) | -7.4 | not measured | 4.128 | 1529102 |
| Co3(PO4)2 (`cobalt_phosphate`) | -34.688 | not measured | 3.812 | 1536087 |
| Fe3(PO4)2.8H2O (`iron_ii_phosphate`) | -35.77 | 5.05 | 2.696 | 1001782 |
| Ag3PO4 (`silver_phosphate`) | -17.59 | not measured | 6.423 | 2106404 |
| MgCO3.3H2O (`magnesium_carbonate`, nesquehonite) | -5.27 | -17.0 | 1.833 | 9007549 |

Vivianite's constant and heat are Al-Borno and Tomson 1994's (Geochim. Cosmochim. Acta 58, 5373; its abstract read), and strontianite's
heat is `phreeqc.dat`'s. Nesquehonite's constant is Harrison, Mavromatis, Oelkers and Bénézeth 2019's (Chem. Geol. 504, 123; the
authors' manuscript read): −5.03, −5.27 ± 0.15 and −5.34 at 5, 25 and 35 °C; its heat is the slope between the first and the last,
−17.0 kJ/mol. The databases scatter about it: −4.67 (`minteq.v4.dat`), −5.17 (`pitzer.dat`), −5.62 (`wateq4f.dat`).

**The cells** the densities are held to (volume and formula units; the file of each entry, read 2026-12-16) are in
`native/tests/test_salts_on_demand.cpp`.

## Sucrose, and ethanol and water's index (Stage 558)

`data/species.json` and `data/solutions.json` (`sucrose_aq`), `data/optics/media.json` (`refractions`); GAME_SPEC §6 What is
dissolved in a field, §12.3 A solution's index; `docs/TDD_558_SPUN_SOLUTIONS.md`. Read 2026-12-17. NIST's ThermoML is the TRC
archive's file of each paper (trc.nist.gov/ThermoML); the papers themselves were not read.

**Sucrose's volume.** *J. Chem. Thermodyn.* 2009, doi 10.1016/j.jct.2008.11.009, at 298.15 K and 101 kPa, by the mol/kg of water:

| mol/kg | 0.05215 | 0.06894 | 0.09607 | 0.10246 | 0.20345 | 0.33635 |
|---|---|---|---|---|---|---|
| kg/m³ | 1003.775 | 1005.908 | 1009.319 | 1010.113 | 1022.405 | 1037.715 |

Each is an apparent volume of 212.1 to 213.0 cm³/mol, rising with strength: **212.0** taken. **High confidence.**

**Its diffusion.** *J. Chem. Eng. Data*, doi 10.1021/je0602061, Taylor dispersion at 298.15 K: **5.25e-10** m²/s at 0.002 mol/L,
5.21e-10 at 0.005, 5.20e-10 at 0.01, 5.04e-10 at 0.1. A second set (je0601816) gives 5.46e-10 at no concentration and 4.87e-10 at
293.2 K. **High confidence** (within 4 %).

**Its index.** The OIV's *Compendium of International Methods of Analysis of Wines and Musts*, OIV-MA-AS2-02, sucrose in water at
20 °C, the D line, by mass: 10 % 1.34782, 11 % 1.34937, 12 % 1.35093, 13 % 1.35250, 14 % 1.35408, 15 % 1.35568, 18 % 1.36054,
20 % 1.36384; its densities 1.0391, 1.0598 and 1.0818 g/mL at 10, 15 and 20 %. By Lorentz and Lorenz, less the water's share:
**70.7 cm³/mol**, the same from 10 to 20 % (calibrated). **High confidence.**

**Ethanol and water's index.** *J. Chem. Eng. Data*, doi 10.1021/je900266h, an Abbe refractometer's, 288.15 and 298.15 K. Nothing
is fitted to it: it checks Lorentz and Lorenz's rule over the volume the two fill together (Stage 427).

| % ethanol by mass | 0 | 5.38 | 10.141 | 15.278 | 20.363 | 24.696 | 29.554 |
|---|---|---|---|---|---|---|---|
| nD, 15 °C | 1.33339 | 1.33686 | 1.34032 | 1.34443 | 1.34829 | 1.35137 | 1.35435 |
| nD, 25 °C | 1.33248 | 1.33587 | 1.33915 | 1.34294 | 1.34651 | 1.34934 | 1.35212 |
| the game, 20 °C | 1.3330 | 1.3367 | 1.3403 | 1.3442 | 1.3481 | 1.3511 | 1.3542 |

The game's are up to 0.001 over the mean of the two to 30 %. The rule is itself high over the mixture's measured density (doi
10.1021/je020173z, 25 °C: by 0.0005 at 10.8 %, 0.0017 at 28.6 %, 0.0037 at 50 %).

**Gated** (`native/tests/game/test_spun_solution.cpp`): the six densities within 0.5 kg/m³, the eight indices within 0.0007, the
diffusion within 1.5 % of its three most dilute, ethanol and water's thirteen indices.

## Iodine and triiodide through water (Stage 563)

- **I₂ 1.27e-9 and I₃⁻ 1.00e-9 m²/s at 25 °C, estimated**: the mean of the Wilke–Chang and Hayduk–Minhas correlations, as the
  indicators' (Stage 64). Le Bas's molar volume at the boiling point for iodine, 71.5 cm³/mol; half as much again for triiodide.
  The correlations give 1.31 and 1.23, and 1.03 and 0.97.
- Why not measured: the two papers that measured them (Cantrel, Chaouche and Chopin-Dumas 1997; Darrall and Oldham 1968) could
  not be opened. Replace these values when one is read.
- Confidence: medium, some 10 %. What reads them: how fast iodine dissolves, and how far triiodide carries a current.

## Salts by how much of them water holds (Stage 563)

**How fast their crystals come and go** (`estimators.json`, `soluble_salt`). Where no reaction lists a soluble salt, it takes the
rates the listed ones share, sodium chloride's to caesium chloride's: copper sulfate pentahydrate's measured growth and nucleation
(its own section above), and dissolving at transport's pace. Confidence: right in kind, an order of magnitude in size.

**What the curves are.** The molality of the salt, as its anhydrous formula, in a kilogram of water at saturation over the named
solid. Read 2026-12-17. 40 are the International Critical Tables' (vol. IV, 1928: evaluated curves, public domain); each was held
beside Seidell's *Solubilities* (2nd ed., 1919) or a later source. **Magnesium sulfate's monohydrate is computed, not measured**:
the old books' curve is of another solid, so it is the saturation `pitzer.dat` itself gives. Potassium dihydrogen phosphate's is
the IUPAC Solubility Data Series' (vol. 31, 1988), evaluated.

**What the heats are.** The NBS tables' (Wagman et al. 1982): the crystal's formation against its ions' and its water's, 25 °C, at no
concentration. The check is another source less it. Parker 1965 (NSRDS-NBS 2) is at the same conditions and agrees. The
International Critical Tables V's are at 18 °C in some 400 mol of water, where a hydrated ion gives out less: 1 to 9 kJ under.

**The densities** are from unit cells in the Crystallography Open Database (CC0), read 2026-12-17; sodium dihydrogen phosphate's
monohydrate's is the CRC Handbook (1926)'s, p. 195.

| Salt | °C | Curve | The game's, % off at worst | Heat of solution, kJ/mol | Its check, kJ | g/cm³ | COD entry |
|---|---|---|---|---|---|---|---|
| KNO3 (`potassium_nitrate`) | 0 to 100 | ICT IV p. 240 | 7.7 | 34.89 | -0.0 (Parker) | 2.104 | 9012754 |
| NaNO3 (`sodium_nitrate`) | 0 to 100 | ICT IV p. 237 | 1.3 | 20.37 | -0.1 (Parker) | 2.262 | 9007554 |
| NH4NO3 (`ammonium_nitrate`) | 0 to 84 | ICT IV p. 217 | 3.7 | 25.69 | +0.0 (Parker) | 1.715 | 1565173 |
| AgNO3 (`silver_nitrate`) | 0 to 100 | ICT IV p. 223 | 5.5 | 22.59 | -0.0 (Parker) | 4.351 | 1509468 |
| KI (`potassium_iodide`) | 0 to 100 | ICT IV p. 239 | 0.2 | 20.33 | -0.0 (Parker) | 3.126 | 9008654 |
| MgSO4.7H2O (`magnesium_sulfate_heptahydrate`) | 1.8 to 48.2 | ICT IV p. 228 | 4.3 | 11.78 | -4.4 (ICT V) | 1.677 | 9007483 |
| MgSO4.6H2O (`magnesium_sulfate_hexahydrate`) | 48.2 to 68 | ICT IV p. 228 | 7.8 | -4.10 | -4.1 (ICT V) | 1.723 | 9007476 |
| MgSO4.H2O (`magnesium_sulfate_monohydrate`) | 68.5 to 100 | pitzer.dat | 6.5 | -59.85 | -3.9 (ICT V) | 2.582 | 9017854 |
| Na2SO4.10H2O (`sodium_sulfate_decahydrate`) | 0 to 32.48 | ICT IV p. 236 | 8.6 | 79.45 | +0.3 (ICT V) | 1.465 | 1008758 |
| Na2SO4 (`sodium_sulfate`) | 32.48 to 100 | ICT IV p. 236 | 7.1 | -2.43 | -0.1 (ICT V) | 2.659 | 9004092 |
| ZnSO4.7H2O (`zinc_sulfate_heptahydrate`) | 0 to 39 | ICT IV p. 221 | 6.7 | 13.79 | -4.1 (ICT V) | 1.96 | 9017541 |
| ZnSO4.6H2O (`zinc_sulfate_hexahydrate`) | 39 to 60 | ICT IV p. 221 | 7.8 | -0.67 | -4.2 (ICT V) | 2.067 | 9014688 |
| ZnSO4.H2O (`zinc_sulfate_monohydrate`) | 80 to 100 | Seidell p. 754 | 2.4 | -44.49 | -2.7 (ICT V) | 3.369 | 9009373 |
| FeSO4.7H2O (`iron_ii_sulfate_heptahydrate`) | 0 to 56.6 | ICT IV p. 224 | 8.1 | 15.46 | -2.6 (ICT V) | 1.897 | 9007482 |
| FeSO4.4H2O (`iron_ii_sulfate_tetrahydrate`) | 56.6 to 64 | ICT IV p. 224 | 1.5 | -12.42 | -5.7 (ICT V) | 2.285 | 9007473 |
| FeSO4.H2O (`iron_ii_sulfate_monohydrate`) | 64 to 90 | ICT IV p. 224 | 8.4 | -40.44 | -8.9 (ICT V) | 3.097 | 2103101 |
| NiSO4.7H2O (`nickel_sulfate_heptahydrate`) | 0 to 30 | Seidell p. 1315 | 2.8 | 12.32 | — | 1.96 | 2101829 |
| NiSO4.6H2O (`nickel_sulfate_hexahydrate`) | 31.5 to 53.6 | ICT IV p. 226 | 4.7 | 4.64 | — | 2.077 | 9011078 |
| CoSO4.7H2O (`cobalt_sulfate_heptahydrate`) | 0 to 40.7 | ICT IV p. 225 | 3.3 | 11.82 | — | 1.941 | 9012366 |
| CoSO4.6H2O (`cobalt_sulfate_hexahydrate`) | 40.7 to 50 | ICT IV p. 225 | 3.7 | 1.32 | — | 2.016 | 9011365 |
| MnSO4.5H2O (`manganese_sulfate_pentahydrate`) | 9 to 27 | ICT IV p. 224 | 0.7 | -6.15 | — | 2.109 | 9012360 |
| MnSO4.H2O (`manganese_sulfate_monohydrate`) | 27 to 80 | ICT IV p. 224 | 3.0 | -39.43 | — | 2.945 | 9009369 |
| MgCl2.6H2O (`magnesium_chloride_hexahydrate`) | 0 to 80 | ICT IV p. 228 | 13.1 | -17.11 | -4.8 (ICT V) | 1.59 | 9011352 |
| CaCl2.6H2O (`calcium_chloride_hexahydrate`) | 0 to 25 | ICT IV p. 229 | 9.4 | 15.79 | -3.3 (ICT V) | 1.712 | 9007715 |
| CaCl2.4H2O (`calcium_chloride_tetrahydrate`) | 30 to 45.5 | ICT IV p. 229 | 14.0 | -10.85 | -3.1 (ICT V) | 1.836 | 9015889 |
| CaCl2.2H2O (`calcium_chloride_dihydrate`) | 45.5 to 100 | ICT IV p. 229 | 16.5 | -45.89 | -3.9 (ICT V) | 1.838 | 1001835 |
| BaCl2.2H2O (`barium_chloride_dihydrate`) | 0 to 100 | ICT IV p. 232 | 0.7 | 16.52 | -4.1 (ICT V) | 3.103 | 1008028 |
| SrCl2.6H2O (`strontium_chloride_hexahydrate`) | 0 to 61.34 | ICT IV p. 231 | 12.8 | 28.72 | — | 1.956 | 9007716 |
| SrCl2.2H2O (`strontium_chloride_dihydrate`) | 61.34 to 90 | ICT IV p. 231 | 10.5 | -13.76 | — | 2.698 | 1537467 |
| CoCl2.6H2O (`cobalt_chloride_hexahydrate`) | 0 to 40 | ICT IV p. 225 | 14.0 | 7.92 | — | 1.921 | 1535460 |
| NiCl2.6H2O (`nickel_chloride_hexahydrate`) | 0 to 70 | Seidell p. 452 | 2.5 | -0.11 | — | 1.968 | 9012472 |
| MnCl2.4H2O (`manganese_chloride_tetrahydrate`) | 0 to 50 | ICT IV p. 224 | 3.4 | -10.97 | — | 2.025 | 8103034 |
| Ba(NO3)2 (`barium_nitrate`) | 0 to 100 | ICT IV p. 232 | 2.8 | 39.71 | +0.1 (ICT V) | 3.244 | 9011343 |
| K2CrO4 (`potassium_chromate`) | 0 to 100 | ICT IV p. 242 | 1.5 | 17.79 | -4.2 (ICT V) | 2.736 | 9007570 |
| K2Cr2O7 (`potassium_dichromate`) | 0 to 100 | ICT IV p. 242 | 5.6 | 66.60 | -6.4 (ICT V) | 2.691 | 2102643 |
| KMnO4 (`potassium_permanganate`) | 0 to 65 | ICT IV p. 241 | 13.5 | 43.50 | -0.1 (Parker) | 2.7 | 1521179 |
| Na2S2O3.5H2O (`sodium_thiosulfate_pentahydrate`) | 0 to 45 | ICT IV p. 236 | 6.0 | 46.38 | -1.2 (ICT V) | 1.758 | 2200375 |
| KH2PO4 (`potassium_dihydrogen_phosphate`) | 0 to 100 | IUPAC 31 p. 208 | 2.5 | 19.66 | -0.3 (ICT V) | 2.349 | 1010458 |
| Na2HPO4.12H2O (`disodium_hydrogen_phosphate_dodecahydrate`) | 0 to 35.1 | ICT IV p. 237 | 9.5 | 95.46 | — | 1.54 | 2106273 |
| Na2HPO4.7H2O (`disodium_hydrogen_phosphate_heptahydrate`) | 35.1 to 48.1 | ICT IV p. 237 | 24.4 | 48.51 | — | 1.682 | 9007516 |
| Na2HPO4.2H2O (`disodium_hydrogen_phosphate_dihydrate`) | 48.1 to 95 | ICT IV p. 237 | 14.7 | 1.96 | — | 2.05 | 9011179 |
| NaH2PO4.2H2O (`sodium_dihydrogen_phosphate_dihydrate`) | 0 to 40.8 | ICT IV p. 237 | 7.7 | 20.33 | — | 1.894 | 2107062 |
| NaH2PO4.H2O (`sodium_dihydrogen_phosphate_monohydrate`) | 40.8 to 57.4 | ICT IV p. 237 | 1.4 | 10.76 | — | 2.04 | none (CRC Handbook (1926)) |
| NaH2PO4 (`sodium_dihydrogen_phosphate`) | 57.4 to 100 | ICT IV p. 237 | 2.0 | 0.39 | — | 2.37 | 8000213 |
| KHCO3 (`potassium_bicarbonate`) | 0 to 60 | ICT IV p. 240 | 0.6 | 18.83 | — | 2.169 | 9014545 |

**The activities past their fits.** Each row makes its crystal's constant with the table's own activities, so a pair that goes wrong
in strong or hot solution shows as a curve missed. What was changed, all in `data/solutions.json`:

- **Seven pairs were missing** and the game fell back to Debye and Hückel's law alone. Fe²⁺–SO₄²⁻ is `pitzer.dat`'s. Mn²⁺–SO₄²⁻ and
  Co²⁺–SO₄²⁻ are Pitzer and Mayorga 1974's (LBL-2282, Table I, read on the page; cobalt's fit ends at 0.1 mol/kg). K⁺–CrO₄²⁻,
  Na⁺–CrO₄²⁻, Cu²⁺–NO₃⁻ and NH₄⁺–NO₃⁻ are Pitzer and Mayorga 1973's, through pytzer.
- **K⁺–Cr₂O₇²⁻ is calibrated**: β⁽⁰⁾ 0.1308 and β⁽¹⁾ 1.8567, the least squares of the salt's own curve. No osmotic coefficient was read.
- **β⁽⁰⁾'s change with temperature is calibrated** on the salt's curve (two numbers, A1 and A3) for Na⁺, NH₄⁺ and Ag⁺–NO₃⁻, K⁺–I⁻,
  Ba²⁺–Cl⁻ and –NO₃⁻, K⁺–CrO₄²⁻, K⁺–HCO₃⁻, Co²⁺ and Mn²⁺–SO₄²⁻, Mn²⁺ and Ni²⁺–Cl⁻, Na⁺–H₂PO₄⁻ and Na⁺–S₂O₃²⁻. K⁺–NO₃⁻'s C
  changes too, and K⁺–H₂PO₄⁻'s C alone. At 25 °C every one is as it was.
- **Pairs `held` past ionic strength 10** (GAME_SPEC §10): K⁺, Na⁺, NH₄⁺ and Ag⁺–NO₃⁻, K⁺–H₂PO₄⁻. Their fits end at 1.8 to 6 mol/kg.
  Silver nitrate's two numbers are not the best fit of its curve (7 % at worst) but one within 10 % that leaves a strong solution its heat capacity.
- **Left as they are**: the pairs `pitzer.dat` gives with measured temperature terms (Ca²⁺, Mg²⁺, Sr²⁺–Cl⁻, Mg²⁺–SO₄²⁻), and
  Co²⁺–Cl⁻, whose change moved cobalt's blue off Bjerrum's. Their salts are the ones 10 to 17 % off.

Confidence: high for the 1:1 nitrates, the sulfates and the chromates; medium for the rest; low for disodium hydrogen phosphate's
heptahydrate, 24 % off at 35 °C.

**Gated** (`native/tests/test_solubility.cpp`): every curve within 15 % (three: 17 to 25 %), the hydrate that stands at 10, 20 and
25 °C, sodium sulfate's change of hydrate within a degree of 32.38 °C, each density against its cell.

## Metals' ions give up a proton (Stage 563)

`data/species.json`, each `..._hydroxo_ion`'s `from_acid`; M²⁺ + H₂O = MOH⁺ + H⁺ at 25 °C, from PHREEQC v3's databases (USGS,
`github.com/usgs-coupled/phreeqc3`, read 2026-12-17). GAME_SPEC §8 An acid by its constant.

| Ion | log K | ΔH, kJ/mol | From | The others' |
|---|---|---|---|---|
| Ni²⁺ | −9.897 | 51.81 | `minteq.v4.dat` | −9.86, 51.97 (`wateq4f.dat`) |
| Zn²⁺ | −8.997 | 55.81 | `minteq.v4.dat` | −8.96, 56.07 (both) |
| Co²⁺ | −9.697 | 53.81, estimated | `minteq.v4.dat` | none |
| Fe²⁺ | −9.397 | 55.81 | `minteq.v4.dat` | −9.50, 55.23 (both) |
| Mn²⁺ | −10.59 | 60.25 | `phreeqc.dat` | −10.597, 55.81 (`minteq.v4.dat`); −10.59, 60.25 (`wateq4f.dat`) |
| Mg²⁺ | −11.397 | 67.81 | `minteq.v4.dat` | −11.44, 66.74 (both) |

- Cobalt's heat is the mean of nickel's and iron(II)'s: `minteq.v4.dat` prints 0 kJ for it, a placeholder beside a constant of
  another source.
- Manganese's heat is the two databases' that agree; `minteq.v4.dat`'s is zinc's and iron's to the digit.
- Each reaction's own heat capacity and volume are held at nought, none being given, as copper's (Stage 63).
- Confidence: high for the constants (0.1 in log K between databases), medium for the heats.
- What is left out: the second hydroxide in solution, polynuclear ions, and Ca²⁺, Sr²⁺ and Ba²⁺ (log K −12.697, −13.177 and −13.357,
  `minteq.v4.dat`). Those make no salt's solution acid, but hold some of the metal in a strong base (limewater's CaOH⁺).
- **Gated** (`native/tests/test_acidity.cpp`): each constant within 0.001, each measured heat within 0.01 kJ.

## Drops of one liquid in another (Stage 560)

GAME_SPEC §6 "Drops"; `docs/TDD_560_DROPS_THAT_PART.md`. Read 2026-12-17.

**The tension between two liquids** is F. M. Fowkes' law (Ind. Eng. Chem. 56, 40, 1964), σ₁₂ = σ₁ + σ₂ − 2 √(σ₁ᵈ σ₂ᵈ). The
paper was not read: the law and water's dispersion part, **21.8 mN/m**, are as US patent 10,233,334 quotes them from it. Held
to a paper it was not made from, alkanes over water (Fluid Phase Equilib. 2014, doi 10.1016/j.fluid.2014.06.018, NIST's ThermoML
file), mN/m:

| | hexane | heptane | octane | nonane |
|---|---|---|---|---|
| measured | 50.0 (25 °C), 47.9 (49 °C) | 50.6 (25 °C), 48.4 (51.5 °C) | 50.5 (39.5 °C), 48.0 (60 °C) | 50.9 (30 °C), 48.4 (60.5 °C) |
| the law | within 1 at 25 °C, within 4 of all sixteen | | | |

Cyclohexane comes to 51 at 20 °C (a compilation, DTIC AD0646869, has 51.0; a pendant drop at 25 °C 47.9 ± 1.3, Energy Fuels 40,
14347) and dodecane to 51. **Medium confidence** (5 %). **Mercury's** part, **244 mN/m**, is calibrated to 415 mN/m against
water at 20 °C (R. Heyrovska, J. Electrochem. Soc. 163, H639, 2016, CC BY, which cites another for it). **Low confidence**;
mercury parts from water at once whatever it is.

**The size of drops.** J. O. Hinze 1955, d = C (σ/ρ_c)^(3/5) ε^(−2/5), **C = 0.725**, as Yi, Toschi and Sun give it (J. Fluid Mech.
912, A13, 2021; arXiv 2011.00963), who take it for the mean drop. With ε as the stirrer's speed cubed, d goes as its −1.2 power:
Leleu's cell (below) has 0.82, 0.77 and 0.81 of the size at 800 a minute as at 650, the law 0.78. **Medium confidence.**

**How drops rise and merge.** N. Evripidou et al., *Chem. Eng. Sci.* 284, 119504 (2024), CC BY, its equations 2, 5 to 8 and A1 to
A11: Pilhofer and Mewes' speed of a swarm, with Ishii and Zuber's single drop, and M. Henschke, L. H. Schlieper and A. Pfennig's
coalescence times (Chem. Eng. J. 85, 369, 2002), Hamaker's coefficient 1e-20 N m, 0.9 of the packing at the boundary drops. Two
parameters are each system's own, measured: C_h and r_V*.

**What they are fitted to.** S. A. K. Jeelani and S. Hartland 1998, 25 % decane in paraffin oil (837.3 kg/m³, 1.26 mPa s) in water
(996 kg/m³, 1 mPa s), 52.4 mN/m, a settler 25 mm wide, as Mousavi et al. give them (*Chem. Eng. Sci.* 300, 120558, 2024, CC BY:
its table 1; the times and speeds read here off the points of its figure 8a, to some 5 %):

| Run | height, m | drops, µm | their share | fronts meet, s | the model, s | lower front, mm/s | the model |
|---|---|---|---|---|---|---|---|
| I | 0.457 | 847 | 0.3 | 100 | 108 | | |
| II | 0.686 | 847 | 0.3 | 140 | 140 | | |
| III | 0.915 | 847 | 0.3 | 185 | 170 | 8.0 | 8.6 |
| IV | 0.915 | 847 | 0.4 | 245 | 210 | 4.7 | 5.8 |
| V | 0.915 | 680 | 0.5 | 275 | 272 | 1.9 | 2.3 |
| VI | 0.915 | 710 | 0.6 | 305 | 348 | 1.55 | 1.2 |

**C_h = 0.65, r_V* = 0.013** (calibrated): the times within 10 % (root mean square), the fronts 20 %. **Medium confidence** for an
alkane and water, the pairs here.

**Another system, not fitted.** D. Leleu's thesis (Université de Liège, 2025, orbi.uliege.be/handle/2268/333687): hexane in water
and ethylene glycol (Δρ 393 to 395 kg/m³, 3.0 to 3.3 mPa s, 22 mN/m), drops of 265 to 391 µm, a cell 18.5 cm deep, clear in 68,
72, 73, 71, 98 and 98 s. The model at r_V* = 0.013 is slow by about three; at 0.03 it is within 35 %: r_V* is a system's own, and a pair
of liquids with a soap or an alcohol would want its own. Its shaken bottles (paraffin oil, 420 a minute) are dispersed from some
5 s on and take the same time to part past 15 s, its stirred cell (0.8 L) the same: an e-fold every **60** turns of an eddy as wide as
the liquid, 12 s in that cell at 1 W/kg and 4 s in 100 mL shaken at 10 W/kg (calibrated). **Low confidence.**

**A shake.** A. Deicke and R. Süverkrüp, *Eur. J. Pharm. Biopharm.* 48, 225 (1999), 79 people shaking a bottle of 5 or 100 mL: peak
accelerations of 20 to 80 m/s² (its abstract as ScienceDirect shows it; the paper was not read). The key's shake is 4 a second,
6.3 cm each way: 40 m/s², 1.6 m/s, 10 W/kg (design, inside it).

## Iodine in an oil (Stage 572)

GAME_SPEC §6 "Across a boundary", §10; `docs/TDD_572_EXTRACTION.md`. Read 2026-12-17.

**Iodine melts** at 386.75 K with 15.52 kJ/mol, its liquid's heat capacity 80.67 J/mol K: JANAF (Chase 1998), the NIST WebBook's
Shomate fits for the solid and the liquid (https://webbook.nist.gov/cgi/cbook.cgi?ID=C7553562&Mask=2), the heat of fusion
integrated from them at the boundary (Frederick and Hildebrand, J. Am. Chem. Soc. 60, 1436, 1938: 15.65 kJ/mol at 114.1 °C, as
Negishi 1940 quotes it). With the table's solid (hf 0, s0 116.142, cp 54.436) the liquid at 25 °C is **hf 13.1957 kJ/mol, s0
149.4457 J/mol K**: its ideal solubility 0.2678.

**Its liquid's density** is the VDI Heat Atlas's saturated liquid (PPDS: Tc 819.15 K, ρc 1637 kg/m³, A 1995.2359, B 589.1905,
C 627.3536, D 65.6236, as the `chemicals` library transcribes them, https://github.com/CalebBell/chemicals): 3976 kg/m³ at its
melting point (KnowledgeDoor's 3.976), 3940 at 400 K; held to it by a cubic in °C from 0 to 200 °C within 0.05 kg/m³. Its viscosity, **2.26 mPa s** at 116 °C
(Merck's 0.57 mm²/s, as search results quote it), is held at every temperature: it barely enters a solution of a hundredth. Below its
melting point a liquid held under it: the fit's extrapolation, **4.2106 g/cm³ at 25 °C** (60.28 cm³/mol). Medium confidence.

**In cyclohexane** iodine dissolves to **2.719 g in 100 g of solution at 25 °C** (CRC Handbook 69th ed., B-96, as PubChem's
HSDB record gives it; chemister.ru's 2.79 g in 100 g of solvent agrees): x = 0.00918, gamma 29.17. The pair's NRTL holds it
exactly, on the shape of Hildebrand's regular solution (its theory gives gamma 32 from the solubility parameters): tau 3.9039 and
2.2496, alpha 0.3; dilute, gamma 31.8. One temperature only: Hildebrand, Benesi and Mower 1950 (J. Am. Chem. Soc. 72, 1017) has
others, not read.

**In water**, 0.034 g in 100 g at 25 °C, **1.34e-3 mol/kg** (chemister.ru; 0.33 mg/mL, HMDB; Ramette and Sandford 1965, J. Am.
Chem. Soc. 87, 5001, about 1.33e-3 M, not read). The table's `iodine_aq` (NBS) makes it 1.382e-3: 3 % over.

**Their share,** mol/L over mol/L, measured: **66** (McDowell, J. Chem. Educ. 77, 1213, 2000, as Yue et al. 2021, Langmuir 37,
8107, quote it); 77 and 80 against 1 M sulfate solutions at 24.9 °C (G. E. Van de Steeg, dissertation, University of New Mexico
1968, OSTI 4770773), which salt iodine out of the water; 68 with cyclohexane untreated. The model's: 56 at 1 mmol/kg, 61 at
saturation (the solubilities' ratio). Held to 66 within a fifth.

**Its colour in the oil** is Benesi and Hildebrand's (J. Am. Chem. Soc. 71, 2703, 1949): Figure 1's curve for CCl₄ read every 5 nm
from 380 to 595 nm (to about 30 L/mol cm), its Table III peak 517 nm, 930; their heptane's, CS₂'s and CCl₄'s bands of one shape,
so moved to Table III's n-heptane, **520 nm, 910 L/mol cm** (Qiu et al. 2025, Molecules 30, 989, calibrate cyclohexane's at 523 to
525 nm to about 940). Past 598 nm falling as from 585 to 595 nm (design).

| What | Value | Source | Confidence |
|---|---|---|---|
| melting point, heat of fusion | 386.75 K, 15.52 kJ/mol | JANAF | high |
| liquid's cp | 80.67 J/mol K | JANAF | high (Δcp ±20 %) |
| liquid's density | 3976 kg/m³ at 386.75 K | VDI PPDS | medium |
| solubility in cyclohexane, 25 °C | x 0.00918 | CRC | high |
| solubility in water, 25 °C | 1.34e-3 mol/kg | chemister.ru, HMDB | high |
| share, cyclohexane over water | 66 | McDowell 2000 (quoted) | medium |
| band in a hydrocarbon | 520 nm, 910 L/mol cm | Benesi and Hildebrand 1949 | medium |

## Starch and iodine (Stage 572)

GAME_SPEC §6 "What is dissolved"; `docs/TDD_572_EXTRACTION.md`. Read 2026-12-18. The indicator of iodine's titrations: amylose
winds as a helix of six to eight glucose units a turn, and iodine threads into it as a deep blue chain.

**What it holds.** Amylose binds **19.5 mg of I₂ per 100 mg** at 20.4 °C (Khan, PhD thesis, Edinburgh 1970, Table 5.10: 22.2 at
1.4 °C); 0.187 g/g in 0.05 N KI (Bates, PhD thesis, Iowa State 1943, p. 23); Baldwin's titration break, 8.0 glucose units to an
I₂ at 0.5 N iodide (PhD thesis, Iowa State 1943, p. 73). The game's species is one such segment, `starch_aq`, C₄₈H₈₀O₄₀ (8 glucose
units, 1297.1 g/mol), and its complex `starch_iodine_aq`. Potato starch is **22 % amylose** (Bates 1943, Table 9); the
amylopectin's weaker, red-violet complex (some twenty times less avid) is left out.

**How firmly.** With Szejtli's scheme, I_f + Am_f ⇌ I_b·Am_b, its constant K the reciprocal of the free iodine at half
saturation: Khan's 0.25, 0.50, 0.92 and 1.50 µM at 1.4, 7.7, 14.2 and 20.4 °C (0.0105 M KI, phosphate pH 5.85; Banks, Greenwood
and Khan 1971, Carbohydr. Res. 17, 25, is its paper, not read), K = 4.0e6 to 6.7e5 per M. Its heat, measured directly: **ΔH =
-16,800 cal per mol of I₂** (±2.4 %, twelve runs) at 25 °C (Takahashi and Ono 1972, J. Biochem. 72, 1041, potato amylose DP 6000,
0.15 to 0.60 M KI; they quote -17,200, -15,500 and -15,700 from the earlier indirect methods, and K "in the order of 10⁶",
ΔS -30 e.u.). The game: Takahashi's ΔH, and ΔS fitted to Khan's four, **-129.07 J/mol K** (-30.8 e.u.): K 3.74e5 at 25 °C (ΔG
-7.6 kcal), each of Khan's within 13 %; 9.6e4 at 40 °C, 4.5e3 at 80 °C, the blue going as it warms. The constant counts the free
iodine as I₂ (with iodide it is partly triiodide, which binds more firmly: Rawlings and Schneider); the game's binds I₂(aq)
whether iodide is there or not (the blue forms without added iodide: Swanson 1948, Fig. 1; Calabrese and Khan 1999). Medium.

**Its colour** per mole of bound I₂: **43,000 L/mol cm at 628 nm** for potato amylose with the amylose in excess (Baldwin 1943,
Table V: tapioca 41,600, corn 40,400 at 618 nm); the band's shape Baldwin's Fig. 5 (0.0001 N iodine in 0.01 % potato starch, its
peak 15,700 at about 625 nm per mole of the iodine, not all bound), read off the figure at 410 to 780 nm (±2 %, ±3 nm) and scaled
to Table V's peak, so its highest reading, 620 nm, is the game's peak: half height at some 524 and 753 nm. Swanson 1948 (J. Biol.
Chem. 172, 825, Fig. 3, amylose in excess iodine, the iodine blank taken off; peak 650 nm) is of one shape on the blue side: 0.357
of its peak at 480 nm, Baldwin's 0.363. Below 410 nm falling as from 440 to 410 (design).

**Its volume** is estimated: sucrose's specific volume, 0.619 cm³/g, times the segment's mass, **804** cm³/mol (amylose's partial
specific volume is some 0.6 to 0.65); the complex's that and iodine's, **855.45**.

| What | Value | Source | Confidence |
|---|---|---|---|
| iodine bound | 19.5 mg I₂ per 100 mg amylose, 8 glucose units an I₂ | Khan 1970; Bates 1943; Baldwin 1943 | high |
| heat of binding | -16,800 cal/mol I₂ at 25 °C | Takahashi and Ono 1972 (calorimetry) | high |
| constant | 1/(0.25, 0.50, 0.92, 1.50 µM) at 1.4 to 20.4 °C; 3.74e5 at 25 °C | Khan 1970; fitted | medium |
| colour | 43,000 L/mol cm at 628 nm; Baldwin's band | Baldwin 1943 | medium (figure read) |
| volume | 804 cm³/mol | sucrose's specific volume | estimated |

## Smell: the research's rows (Stage 593)

What `tools/smell/` reads (`docs/TDD_593_SMELL_FROM_STRUCTURE.md`, `docs/roadmap/SMELL.md` §2.4). **None of it is in
`data/`**: the files are downloaded into a cache, each held to the SHA-256 of `tools/smell/sources.json`, which also
says each source's terms and whether what derives from it may ship. The game reads nothing here, so no entry of
`data/sources.json` and no gate test follows yet; both come with the stage that brings a trained model into `data/`
(T-SMELL-5). Read on 2026-12-19.

| Rows | Source | What was read | Held to | Confidence |
|---|---|---|---|---|
| Descriptors | OpenPOM's `curated_GS_LF_merged_4983.csv` (github.com/BioMachineLearning/openpom): Leffingwell's and GoodScents' labels merged | 4,983 molecules, 138 descriptors, 0 or 1 | its hash | Leffingwell is CC BY-NC, GoodScents a scrape with no terms stated. **Allowed in the rows and in training** (the user, 2026-12-21, through the inbox: "I approve of using the non-commercial fragrance data. It falls under fair use, and we're not selling this game anyway."); until then research only. The decision rests on the game not being sold: selling it reopens it. Credited where a row takes its words |
| Ratings | Keller and Vosshall 2016, BMC Neurosci. 17:55 (pyrfume-data's processed files) | 476 structures: the mean of 55 people's intensity, pleasantness, familiarity, "I smell something" and 19 descriptors at two dilutions a hundredfold apart | its hash; `test_rows.py` | High for the means; a rating of a blank is not nought. Data under the CC0 waiver |
| Profiles | Dravnieks 1985, ASTM DS 61 (pyrfume-data) | 138 molecules, 146 descriptors | its hash | No terms stated. **Allowed in the rows and in training** by the same decision of the user's (2026-12-21); until then research only |
| Thresholds | Abraham et al. 2012, Chem. Senses 37:207 (pyrfume-data) | 266 molecules' log(1/ODT), ODT in ppm by volume; 193 of the paper's 353 are Nagata 2003's | its hash; acetic acid's and methanethiol's against Nagata's table | High: one method (the triangle odour bag) behind most |
| Odour statements | PubChem's annotations under "Odor" (the Hazardous Substances Data Bank) | 2,356 compounds' statements, 2,167 with a structure: the words, "odourless" (682 wholly), irritant words, a hedonic sign | their hashes; `test_pubchem.py` (31 cases) | Medium: free text read by rules; many references behind it |
| Thresholds, hazard data | PubChem's annotations under "Odor Threshold" | 452 molecules' thresholds in air, parsed to ppm (ppb, mg/m³ and ranges converted; a threshold in water left out) | the 155 shared with Abraham's: r 0.71, 0.93 log units higher in the mean, RMSE 1.51 | Low to medium: many methods, some recognition thresholds. A scale of its own in the model |
| Mixtures | Snitz et al. 2013, PLoS Comput. Biol. 9:e1003184 (pyrfume-data) | 360 rated pairs of mixtures of 86 molecules, each part at equal intensity | its hash | High for what it is; no pair has parts of unequal intensity |
| A sentence model | sentence-transformers/all-MiniLM-L6-v2 at revision 1110a243, Apache-2.0 | 10 files | their hashes | — |

**The encoders and the published pairs (Stage 598,** `docs/TDD_598_SMELL_LOOKS.md`**).** Read on 2026-12-19; neither
is in `data/`, and neither model is shipped (a measure and, later, a training signal).

| What | Source | What was read | Held to | Confidence |
|---|---|---|---|---|
| A picture-and-text encoder | google/siglip2-base-patch16-224 at revision 75de2d55 (Tschannen et al. 2025, arXiv 2502.14786), Apache-2.0 | 7 files; the weights as safetensors | their hashes | — |
| A second encoder | laion/CLIP-ViT-B-32-laion2B-s34B-b79K at revision 1a25a446 (Radford et al. 2021; Schuhmann et al. 2022), MIT | 8 files; the weights as safetensors, never the pickle | their hashes | — |
| What people match to a smell's words | `tools/smell/known_answers.json`: eight colour pairs (Gilbert, Martin and Kemp 1996; Demattè, Sanabria and Spence 2006; Spence 2020's review; Yu et al. 2026, arXiv 2602.04159) and five shape pairs (Hanson-Vaux, Crisinel and Spence 2013; Ward, Wuerger and Marshall 2022; Yu et al. 2026) | Each pair's words and the region expected (a part of OKLab, or a harshness) | `tests/test_e0.py`; `bench/smell/e0.json` | Medium: the colour pairs are replicated across studies; the regions' bounds are this stage's reading of a colour's name. "Sweet, creamy: round" is to confirm at Hanson-Vaux's page |

**The literature's table (Stage 602,** `docs/TDD_602_SMELL_MAPPINGS.md`**).** `tools/smell/priors.json`: for each of
the 211 words of the smell vocabulary, the colour of what the word names, how harsh and how fine. **A design table,
written for the stage** from three published rules, not read from a file: a smell is matched to its source's colour
(Gilbert, Martin and Kemp 1996; Demattè, Sanabria and Spence 2006; Spence 2020's review); pungent, sour and sharp are
angular and rough, sweet and creamy round (Hanson-Vaux, Crisinel and Spence 2013); fruits, citrus and flowers are
matched to high pitch and musk, wood, roast and smoke to low (Belkin et al. 1997; Crisinel and Spence 2012), taken
here as fine against coarse, which no study has tested in pictures. Held to the published pairs of
`known_answers.json` by `tests/test_mappings.py` (each named word's colour inside the pair's region, its harshness on
the pair's side). Confidence: medium for the colours of words that name a thing, low for words that name none
("chemical", "sharp") and for fineness. Not in `data/`; if the game takes a mapping that reads it, it enters
`data/` then with its entry in `data/sources.json` as a design.

**Fitted here:** intensity's growth with concentration. Keller's two dilutions are a hundredfold apart and a dilute
solution's vapour follows its liquid, so a Hill exponent needs no threshold: `(logit I_high − logit I_low) / (2 ln 10)`,
its median over the 253 molecules rated between 15 and 85 at both: **0.30** (quartiles 0.19 to 0.40;
`tools/smell/smell/psycho_fit.py`, held by `test_rows.py`). Stevens' exponents for odours lie between 0.2 and 0.7.

**Read at their sources and not used as files:** Nagata 2003's Table 2 (223 thresholds, ppm by volume: hydrogen sulfide
0.00041, ammonia 1.5, sulfur dioxide 0.87, chlorine 0.049, nitrogen dioxide 0.12, ozone 0.0032, methanethiol 0.000070,
trimethylamine 0.000032, acetic acid 0.0060, butyric acid 0.00019, acetone 42, ethanol 0.52; env.go.jp/en/air/odor/measure/02_3_2.pdf);
Lapid, Harel and Sobel 2008 (a binary mixture's pleasantness is its parts' weighted by their perceived intensities;
84 people, five mixtures); the nasal pungency thresholds (Abraham et al. 1998, 44 compounds; one to four orders of
magnitude above the odour threshold, Cometto-Muñiz, Cain and Abraham 1998).

**The lab's smell rows (Stage 637,** `docs/TDD_637_SMELL_ROWS.md`**).** `tools/smell/lab_smells.json`: 53 compounds, a
row a compound, each settled by a person. **Not in `data/` yet:** a draft of what T-SMELL-5d enters there, when every
number gets its entry in `data/sources.json` and a gate test. Each row holds its own sources: every statement its
words rest on with its reference and address (PubChem's "Odor" and "Odor Threshold" statements, which are the
Hazardous Substances Data Bank's and NIOSH's; JECFA's wording for the flavour compounds), and its numbers by kind:

| Number | Rows | Source | Kind |
|---|---|---|---|
| Odour threshold in air, ppm | 22 | Abraham et al. 2012 (the row above) | measured |
| | 9 | Nagata 2003, Table 2, read at its source by hand: chlorine 0.049, ozone 0.0032, nitrogen dioxide 0.12, trimethylamine 0.000032, propane 1,500, butane 1,200, ethyl butyrate 0.00004, limonene 0.038 (both mirror images: the table does not say which) | measured |
| | 1 | benzaldehyde 0.045: OECD SIDS 1996's 0.2 mg/m3, as given in Bundesgesundheitsblatt 2010, 53:636 | measured |
| | 8 | the mean, in the logarithm, of the amounts PubChem's threshold statements give, moved down by 0.80: the median difference to Abraham's over the 155 compounds both hold | calibrated |
| | 4 | Stage 593's student reading the structure (cadaverine, methyl salicylate, both carvones: no threshold in air found) | estimated |
| Irritation threshold, ppm | 12 | "Irritating concentration" in PubChem's threshold statements (Ruth 1986) | measured |
| Pleasantness, −1 to 1 | 8 | Keller and Vosshall 2016, where the raters' intensity is 40 of 100 or more and the compound rated is the row's own; stretched by 1.4 | measured |
| | 30 | the description's own word and a ridge on Keller's ratings from the words' vector (r 0.63 on held-out molecules) | estimated |
| | 5 | the author's, its reason in the row | design |

Checked: the calibration against Nagata on five compounds neither source's fit holds, within a factor of 1.7; on
butane three orders off (Ruth 1986's 1.2 to 6.2 ppm), where Nagata's was taken. Confidence: high for the measured
thresholds' order of magnitude (laboratories differ by a factor of ten on one compound); medium for the calibrated
ones; low for the four estimated. The fragrance labels (GoodScents, Leffingwell) are shown to the author for
reference and are in no row yet: since the user's decision of 2026-12-21 (the row above) they may be, and the stage
that describes a compound from every source together puts them there.

## The table of smells (Stage 684)

`data/smell/table.json` (`docs/TDD_684_SMELL_TABLE.md`), baked by `make smell-bake` from the rows above. **A part of its
own, under CC BY-NC 4.0** (`data/smell/LICENSE.md`, `CREDITS.md`). Its numbers stand by column under the source each is of:

| Column | Source | What was read | Held to | Confidence |
|---|---|---|---|---|
| `thresholds/abraham_2012` | Abraham et al. 2012, Chem. Senses 37:207 | the odour detection threshold in air, from log(1/ODT) with ODT in ppm by volume | `test_smells.cpp`: hydrogen sulfide 0.00041, ammonia 1.5, methanethiol 0.00007, sulfur dioxide 0.87 | High for the order of magnitude: laboratories differ by a factor of ten on one compound |
| `thresholds/nagata_2003` | Nagata 2003, Table 2 | nine compounds, read at the source by hand | `test_smells.cpp`: trimethylamine 0.000032, propane 1,500, ozone 0.0032, nitrogen dioxide 0.12 | as above |
| `thresholds/oecd_1996` | OECD SIDS 1996 | benzaldehyde, 0.2 mg/m3 | `test_smells.cpp`, at 24.45 L/mol | as above |
| `thresholds/hsdb` | the Hazardous Substances Data Bank's statements (PubChem) | the logarithms' mean of the amounts given, moved down by 0.80 of a decade onto Abraham's scale (155 compounds in both) | calibrated | Medium: many methods |
| `thresholds/structure` | Stage 593's student | an estimate from the structure; the game says it is one | estimated, 1.0 to 1.2 decades | Low |
| `pleasantness/keller_2016` | Keller and Vosshall 2016, BMC Neurosci. 17:55 | the raters' mean of 0 to 100, about 50 and times 1.4 | `test_smells.cpp`: butyric acid 21.07, isoamyl acetate 59.28, benzaldehyde 61.51 | High for the means |
| `pleasantness/words` | a ridge on Keller's ratings from the row's words | 336 molecules; r 0.63 on those it did not see | estimated | Low to medium |
| `pleasantness/author`, `look_of` | — | choices | design | — |
| `looks` | sixteen numbers a look, found by gradient so that an encoder reads the row's words in it | Stages 639, 654, 659 | the research's own measures (`bench/smell/tell.json`) | — |

**Left out:** Haz-Map's thresholds. Its terms could not be read (2026-12-21), so no row rests on it.

## Sodium dodecyl sulfate (Stage 605)

GAME_SPEC §6 "Drops", Soap; `docs/TDD_605_SOAP.md`. Read 2026-12-20, from the pages named. Gated in
`native/tests/test_soap.cpp`, the tubes in `native/tests/game/test_soap_emulsion.cpp`.

**The salt and its ion.**
- **Molar mass** 288.38 g/mol (NIST Chemistry WebBook, C151213; the formula's own).
- **ΔfH° of the ion** (estimated, sum of parts): 1-dodecanol's liquid −528.5 ± 0.8 kJ/mol (Mosselman and Dekker 1975, *J. Chem.
  Soc. Faraday Trans. 1*, 417, as the NIST WebBook gives it), plus the table's hydrogen sulfate ion (−893.162), less its water
  (−285.83): −1135.832, the ester's own heat of forming taken as nought. Error some tens of kJ/mol.
- **ΔfH° of the solid** is the ion's and sodium's, its heat of solution taken as nought (Mazer and Olofsson 1982 measured it;
  not read): −1375.952. The estimators give −1365 ± 39 from the ions (`chem_tool estimate`).
- **Density, S° and Cp of the solid** (estimated, `chem_tool estimate`, Stage 519's methods): 1.497 g/cm³ by its ions' volumes
  (±0.35; the US Coast Guard's CHRIS gives "greater than 1.1"; the crystal structures, Coiro et al. 1986, 1987, not read), S° 450
  J/(mol K) by its volume (±26), Cp 450 by Kopp's rule (±20).
- **The ion's Cp** is the solid's less sodium's (the dissolving's ΔCp taken as nought): 619.95 on the model's footing.
- **The ion's S°** (calibrated): set so the solid saturates water at **15 g in 100 mL at 20 °C** (ICSC 0502, ILO and WHO 2008;
  the Merck Index's "1 g dissolves in 10 mL water", as PubChem gives it): 370.88 J/(mol K). The game's 0.519 mol/kg against
  0.520. Its Krafft point (some 13 °C, Vautier-Giongo and Bales 2003, *J. Phys. Chem. B* 107, 5398, Table 1) is not modelled
  (§20).
- **The ion's volume** (measured): its apparent molar volume in micelles, 249.75 cm³/mol at 25 °C, from Vass, Török, Jákli and
  Berecz 1988 (*Prog. Colloid Polym. Sci.* 76, 221; the abstract's 4.1472e-22 cm³ a molecule past 0.04 mol/dm³). The
  monomer's (Musbally, Perron and Desnoyers 1974) was not read. Medium confidence.
- **The ion's diffusion** (measured, second hand): 0.57e-9 m²/s, Warren, Shin and Stone 2019 (*Soft Matter* 15, 278), Table 1,
  the baseline of their refs 32 to 36; Nernst and Einstein from its limiting conductivity, 21.6 S cm²/mol (Mukerjee, Mysels and
  Dulin 1958, as Benrraou, Bales and Zana 2003 give it), 0.575e-9.
- **Its crystallization's rate** (stand-in): every soluble salt's (potassium chloride's, itself copper sulfate's pentahydrate's).

**Its micelles** (measured: Mukerjee and Mysels 1971, *Critical Micelle Concentrations of Aqueous Surfactant Systems*,
NSRDS-NBS 36, a US government work, nvlpubs.nist.gov, SDS's table, p. 61 of the PDF).
- **CMC** 8.2 mM at 25 °C (Elworthy and Mysels 1966, rated AA).
- **With salt** (Williams, Phillips and Mysels 1955, BA; Mysels 1965): 3.132 mM in 0.03 M NaCl, 1.491 in 0.100, 0.90 in 0.2.
  Corrin and Harkins' slope fitted to the four, **0.679**; Quina, Nassar, Bonilha and Bales 1995 (*J. Phys. Chem.* 99, 17028) quote
  0.678 and 0.679. The game's within 1.3, 0.4 and 3.8 %.
- **With temperature** (Flockhart 1961, BA): 8.43, 8.25, 8.16, 8.23, 8.39, 8.60 mM at 15 to 40 °C by fives. A parabola about 25 °C
  fitted, **2.61e-4 a kelvin squared**: within 0.7 %.

**At an oil's boundary.**
- **Its most there** (measured): 3.07 ± 0.02 µmol/m² (54.1 Å² a molecule) at cyclohexane and water in 0.30 M NaCl:
  Verhoeckx, de Bruyn and Overbeek 1987 (*J. Colloid Interface Sci.* 119, 409), Table I; their scan at
  overbeek.sites.uu.nl, read by eye. Rehfeld 1967's 48.3 Å² with no salt (as Verhoeckx gives it) agrees within a tenth;
  salt changes it little (Van Voorst Vader 1960, as they give it). Kegel et al. 1993 (*Langmuir* 9, 252), Table III: 3.45 in 0.2
  M NaCl.
- **The tension** falls as Szyszkowski's law has it, 2 RT Γ∞ ln(1 + K a), a the free soap's and its counter-ions' mean
  concentration (so a salt crowds it to the boundary: the 2 RT of a soap alone becomes RT in a salt's excess), constant past the
  CMC. **K = 1519 L/mol** (calibrated): from Rehfeld's clean 50 mN/m (the game's Fowkes gives 50.3) to Verhoeckx's 2.42 mN/m
  above the CMC in 0.30 M NaCl (their Fig. 9's caption). With no salt the game's tension at the CMC is 10.7 mN/m; Verhoeckx's
  Fig. 2 reads some 5 by eye (second hand). **Low confidence** away from 0.3 M salt.
- **Its charge there** (calibrated): the share of it that keeps its charge, **0.0938**, so an oil drop with 7.5 mM of it at an
  ionic strength of 10 mM stands at **−78.6 mV** (Urbina-Villalba, Di Scipio and García-Valera 2013, arXiv:1401.1088, open:
  hexadecane and tetrachloroethylene drops), Grahame's potential at the surface taken for the zeta potential. Low confidence:
  one point, and the zeta lies some way out from the surface.
- **The film between two drops** is DLVO's: the charge held (Grahame's potential in the water's strength), its double layer's
  64 n kT tanh²(eψ/4kT) e^(−κh), and van der Waals' with an alkane's Hamaker constant across water, **5.4e-21 J** (as
  Urbina-Villalba et al. give it for hexadecane; its source not named there). Nothing fitted: drops of 5 and 50 µm stay apart in
  0.1 M NaCl (2100 and 21000 kT) and merge in 0.3 M, as Krebs, Schroën and Boom 2012 found colliding hexadecane drops in a chip
  (*Soft Matter* 8, 10650, the abstract: stable to unstable "when increasing the NaCl bulk concentration from 0.1 M to 0.3 M",
  "consistent with DLVO").
- **What a cream's films stand** (calibrated): DLVO's most pressure, some hundreds of kPa, is ten times what is measured, which
  breaks by holes that open in a film before it (Bibette, Morse, Witten and Weitz 1992, *PRL* 69, 2439, the abstract). The game
  takes DLVO's most times **0.4986 µm over the drops' radius**, fitted so a cream with 1 % of the soap and no salt stands
  **0.2 Pa m over its radius**: the middle of 0.1 to 0.3 Pa m, Whitby and Wanless 2016 (*Materials* 9, 626, open), 4.4, for
  surfactant- and protein-held emulsions (Tcholakova, Denkov and Lips 2008, *PCCP* 10, 1608, as they give it; not read). Its
  share of salt and of soap is DLVO's. **Low confidence**: the measured tables (Bibette 1992, Tcholakova 2008, Feng 2013's
  Fig. 2.8) were not read; Dekker et al. 2020 (*Langmuir*, CC BY-NC-ND) found a squeezed SDS cream's rupture not set by
  this balance at all, at ionic strengths to 60 mM.


## Magnesium oxide in acid (Stage 786)

MgO(s) + 2 H+ -> Mg2+ + H2O at the oxide's surface, in series with the acid's transport to it (GAME_SPEC §7 Surface
law), as copper oxide's (Majima's, above). Read 2026-12-22, from secondary sources only (low confidence).

| Quantity | Value | Source | Class |
|---|---|---|---|
| Rate per area | 1.2e-4 mol/(m² s) at pH 1, 30 °C | Segall, Smart and Turner 1978, J. Chem. Soc. Faraday Trans. 1 74, 2907, as Fedoročková and Raschman 2006 (Chem. Listy 100, 337) tabulate it, Table I; 5e-4 below pH 1 | measured |
| Order in H⁺ | 0.5 | the same table: 0.47-0.49 for MgO in HCl or HNO₃; Raschman and Fedoročková 2008 (Chem. Eng. Sci. 63, 576): 0.4-0.7 | measured |
| Activation energy | 57 kJ/mol | Bugajski and Gamsjäger 1986 (Monatsh. Chem. 117, 763), in HCl, as Aguilar-Pozo et al. 2024 (Sep. Purif. Technol. 353, 128406) cite it | measured |
| Prefactor | 2.5145e6 mol/(m² s) per (mol/kg)^0.5 | the law at 0.1 mol/kg H⁺ and 303.15 K set to the rate above | calibrated |

Its heat is the tables' (Mg²⁺, water and MgO's enthalpies of formation: some −151 kJ/mol). In plain water the oxide's
own hydroxide holds the hydrogen ions down, and it barely goes (Stage 786's test). Dead-burned MgO's negative order in
strong acid (Raschman and Fedoročková 2004, 2006) is a sintered periclase's, not a lab's powder: left out.

## Sand (Stage 727)

Sand: pure alpha-quartz (SiO2, solid, its form "quartz"; the glass wall stays its own
species, Stage 470's forms telling them apart). Read 2026-12-22. (Stage 1811) Drawn as the USGS library's Ottawa quartz sand, a pure commercial one: the optics table's "Sand (`quartz`)" row, above.

| Quantity | Value | Source | Class |
|---|---|---|---|
| Enthalpy of formation | −910.86 kJ/mol | NIST-JANAF (Chase 1998), as the NIST Chemistry WebBook gives it | measured |
| Cp, S at 298.15 K | 44.58, 41.46 J/(mol K) | the WebBook's Shomate fit of Chase 1998 (298 to 847 K) at 298.15 K | measured |
| Density | 2.65 g/cm³ | the Handbook of Mineralogy, quartz: D(meas.) 2.65 (D(calc.) 2.66) | measured |
| Grains' index | 1.547 | the Handbook of Mineralogy: n_ω 1.544, n_ε 1.553, (2 n_ω + n_ε) / 3 | measured |
| Colour | diffuse reflectance, 0.32 at 380 nm rising to 0.54 at 780 (`quartz_sand.csv`; Stage 1811; Stage 1753's Grand Isle sand 0.13 to 0.29; was 0.85, Stage 76's design) | USGS Spectral Library 7, Ottawa quartz sand GDS74: the optics table's "Sand (`quartz`)" row | measured |

Inert on a bench: no reaction is listed for it. Its true solubility in water (some 6 mg/kg as silicic acid at 25 °C)
and its slow attack by hot strong bases are left out (GAME_SPEC §20). The gate holds its thermochemical row and its
density to these (`test_sources.cpp`), and its fit at 298.15 K to the Cp and S used.

## Sulfur and sulfur dioxide (Stage 800)

Rhombic (alpha) sulfur, sulfur dioxide gas, and the sulfur(IV) species of its solution, SO2(aq), HSO3- and SO3 2-: the
first of three stages for the thiosulfate and acid experiment (sodium thiosulfate in acid gives sulfur's cloud and
sulfur dioxide). Nothing on a bench uses them yet. Read 2026-12-22.

**Thermochemistry: Goldberg and Parker 1985** (R. N. Goldberg and V. B. Parker, Thermodynamics of solution of SO2(g)
in water and of aqueous sulfur dioxide solutions, J. Res. NBS 90, 341-358, nvlpubs.nist.gov, a scan read page by
page), Table 10, 298.15 K and 1 bar, the ions on the convention H+ = 0, one consistent set with CODATA's auxiliary
values (their S(cr) and SO2(g) rows CODATA's own selections):

| Species | ΔfH° kJ/mol | ΔfG° kJ/mol (theirs) | S° J/(mol K) | Cp° J/(mol K) | The table's Cp | V° cm³/mol (OBIGT) |
|---|---|---|---|---|---|---|
| S(cr, rhombic) `sulfur` | 0 | 0 | 32.054 ± 0.050 | 22.686 ± 0.050 | 22.686 | — |
| SO2(g) `sulfur_dioxide` | −296.81 ± 0.20 | −300.09 ± 0.21 | 248.223 ± 0.05 | 39.842 ± 0.020 | 39.842 | — |
| SO2(aq) `sulfur_dioxide_aq` | −323.78 ± 0.32 | −300.60 ± 0.23 | 159.48 ± 0.75 | 195 ± 10 | 195 | 38.5 |
| HSO3⁻ `bisulfite_ion` | −627.41 ± 0.32 | −527.14 ± 0.25 | 134.17 ± 0.65 | −2 ± 10 | 214.35 | 33.3 |
| SO3²⁻ `sulfite_ion` | −631.06 ± 0.40 | −486.20 ± 0.33 | −15.40 ± 0.80 | −264 ± 10 | 168.7 | −3.1 |

- The table stores ΔfH°, S° and Cp°; ΔfG° follows from them and the elements' entropies (the table's S, O2 and H2, an
  ion's electrons half of H2's a unit of charge): each within 0.01 kJ/mol of theirs.
- **The ions' heat capacities on the model's footing** (Stage 64): Cp − 216.35 z, so HSO3⁻ −2 + 216.35 = 214.35 and
  SO3²⁻ −264 + 432.7 = 168.7; every reaction's ΔCp is theirs (water's Cp the table's 75.375 against their 75.300).
- **Volumes: OBIGT** (the CHNOSZ package's inorganic_aq.csv, fetched 2026-12-22), V at 25 °C: SO2 38.5 (Shock, Helgeson
  and Sverjensky 1989), HSO3⁻ 33.3 (Shock and Helgeson 1988), SO3²⁻ −3.1 cm³/mol (Shock, Sassani, Willis and
  Sverjensky 1997), conventional (H⁺ nought, Stage 427). OBIGT's own heat capacities (SO2 148.4, HSO3⁻ −5.9, SO3²⁻
  −282.4 J/(mol K)) are HKF estimates; Goldberg and Parker's, fitted to measured heats and constants from 278 to
  393 K, are taken.

**The equilibria** (`reactions.json`): SO2(g) → SO2(aq) (Henry's law), SO2(aq) + H2O(l) → HSO3⁻ + H⁺, and HSO3⁻ + OH⁻ →
SO3²⁻ + H2O(l) (written with the hydroxide, as a weak acid's step near pH 7 is, Stage 64), each a fast equilibrium at
the constant its species' rows give (GAME_SPEC principle 3: no constant in the reaction). Against Goldberg and
Parker's Table 9 at 298.15 K:

| Process | The table's | Theirs |
|---|---|---|
| SO2(g) = SO2(aq) | K 1.229 mol/(kg bar); ΔH −26.97 kJ; ΔCp 155.2 | 1.23 ± 0.05 (ΔG −0.51 ± 0.10); −26.97 ± 0.30; 155 ± 10 |
| SO2(aq) + H2O = H⁺ + HSO3⁻ | pKa1 1.857; ΔH −17.80; ΔCp −272.4 | ΔG 10.60 ± 0.10 (pKa 1.857 ± 0.018); −17.80 ± 0.40; −272 ± 10 |
| HSO3⁻ = H⁺ + SO3²⁻ | pKa2 7.173; ΔH −3.65; ΔCp −262.0 | ΔG 40.94 ± 0.20 (pKa 7.172 ± 0.035); −3.65 ± 0.10; −262 ± 14 |

Carried to 5, 50 and 90 °C by the rows' constant heat capacities, each constant is within 0.005 in log K of their own
temperature form with ΔCp constant (their model's, section 11); the slope of ΔCp they add to reach 373 K, an estimate
(1.7, −2.7 and −0.035 J/(mol K²)), would move pKa1 and pKa2 by 0.035 and 0.053 at 90 °C, left out (GAME_SPEC §20).

**Sulfur, the solid**: the Handbook of Mineralogy (Anthony, Bideaux, Bladh and Nichols, Mineralogical Society of
America, handbookofmineralogy.org), sulfur: D(meas.) 2.07 g/cm³ (D(calc.) 2.076); biaxial (+), n_α 1.9579, n_β 2.0377,
n_γ 2.2452 (Na), the grains' index their mean, 2.080 (Stage 457's rule); colour sulfur-yellow, streak white.

| Quantity | Value | Source | Class |
|---|---|---|---|
| Density | 2.07 g/cm³ | the Handbook of Mineralogy, D(meas.) | measured |
| Grains' index | 2.080 | the Handbook of Mineralogy, (n_α + n_β + n_γ) / 3 | measured |
| Colour | reflectance 0.85, less a band at 430 nm (60 nm, −0.8): sRGB about 240, 236, 105 | a pale sulfur-yellow placed by eye; no measured reflectance read | design |

**Sulfur dioxide in air**: Tang, Cox and Kalberer 2014 (Atmos. Chem. Phys. 14, 9233), Table 2: 94 ± 13 Torr cm²/s at
296 K, the mean of Andrew 1955's and Fish and Durham 1971's measurements (0.1237 cm²/s at 1 atm), carried to 298.15 K
by Fuller, Schettler and Giddings's power 1.75: 0.12526 cm²/s.

Left out (GAME_SPEC §20 `sulfur_dioxide_species`, `sulfur_unchanged`): the pyrosulfite ion S2O5²⁻ (Goldberg and Parker's
process C, K about 0.03: under one per cent of the sulfur(IV) at 0.1 mol/kg of hydrogen sulfite, some 6 per cent at
1 mol/kg); air's slow oxidation of sulfite to
sulfate; the dissolved species' diffusion coefficients and Born radii (none read: they do not move by diffusion, and
take the default radius); sulfur's change to its monoclinic form at 95.3 °C, its melting at 115 °C, and its burning.

## Dissolved oxygen (Stage 830)

`oxygen_aq`, O2(aq), at Henry's balance with O2(g) (`oxygen_dissolution`, a fast equilibrium with no constant of its own).

- **Its row** (measured): OBIGT (CHNOSZ), O2 aq, after Shock, Helgeson and Sverjensky 1989: ΔfH° −2900 cal/mol, S° 26.04 and Cp° 56
  cal/(mol K), V° 30.38 cm³/mol: −12.134 kJ/mol, 108.951 and 234.304 J/(mol K). The NBS tables' row, tried on paper, gives 6 % more
  than the check below at 25 °C.
- **Diffusion**: 2.35 × 10⁻⁹ m²/s at 25 °C (PHREEQC v3's `phreeqc.dat`, -dw).
- **The check** (nothing set by it): Benson and Krause 1980, 1984, as USGS Office of Water Quality Technical Memorandum 2011.03 gives
  their equations: fresh water under air at 1 atm holds 14.62, 11.29, 9.09, 8.26, 7.56 and 6.41 mg/L at 0, 10, 20, 25, 30 and 40 °C;
  the rows give 14.69, 11.34, 9.12, 8.28, 7.57 and 6.43.
- Salt's lowering of it is left out (a fifth at 35 g/kg and 25 °C).

## Iron rusting (Stage 890)

2 Fe + O2(aq) + 2 H2O -> 2 Fe²⁺ + 4 OH⁻ (`iron_rusts`), a surface law with dissolved oxygen its driver.

- **Its rate** (calibrated): E. Escalante, S. Oka and U. Bertocci, NISTIR 90-4266 (1990, public domain), Fig. 15, p. 29: steel in still aerated
  NaCl solution at 23 °C, 7.6 µA/cm² at 3.5 % and 8 to 10 at 0.0035 to 0.35 %. The middle, 8.8, is 2.28e-07 mol/(m² s) by 4 F; over the oxygen water
  holds under air at 23 °C (Benson and Krause, 8.58 mg/L), 0.000848 mol/(m² s) for each mol/kg.
- **The check** is at the conditions the constant came from: it says the number was carried over, and no more.
- **Iron(II) by oxygen** (`iron_ii_oxidation`, `iron_ii_hydroxo_oxidation`, `iron_ii_alkaline_oxidation`; measured): −d[Fe(II)]/dt = (k0 [Fe²⁺] + k1 [FeOH⁺] +
  k2 [Fe(OH)2]) [O2], King 1998's constants for micromolar iron, log k −6.40, 0.48, 5.58 in 1/(M s), 25 °C, I = 0.1. **Second hand**: his paper
  (*Environ. Sci. Technol.* 32, 2997) is not openly readable; from A. N. Pham and T. D. Waite, *Geochim. Cosmochim. Acta* 72 (2008) 3616, Table 4,
  p. 3621, read as a picture. As printed there, at I = 0.1. Dissolved Fe(OH)2 is no species here: k2 [Fe(OH)2] is
  written in [Fe²⁺][OH⁻]² by their Table 2 (log K −20.6, water's 14.0).
- Its activation energy: 29 ± 2 kJ/mol, Millero, Sotolongo and Izaguirre 1987 (the abstract alone), for all three.
- **The independent checks**, a factor of 3 set before they were looked for: Santana-Casiano, González-Dávila and Millero 2005 (*Environ.
  Sci. Technol.* 39, 2073), Table 1, 20 µM in 0.7 M NaCl and 2 mM NaHCO3, 25 °C, air; Mundra, Tits, Wieland and Angst 2023 (*Chemosphere* 335,
  138955, CC BY), p. 5, 20 µM, 1 mM HEPES, air: a weaker check, their temperature for these runs not being stated (25 °C taken).
- The metal: no temperature dependence and no effect of salt (theirs shows none that speeds it from 0.0035 to 3.5 %).

## Bromine and chlorine water (Stage 898)
- **Every species' enthalpy and entropy**: the NBS tables (Wagman et al. 1982), read off the scan: Cl2(g), Cl2(ao), ClO⁻ p. 2-47, HClO p. 2-48, Br⁻, Br2(g), Br2(ao), Br3⁻, BrO⁻
  p. 2-50, HBrO p. 2-51. One set: each constant (Henry's, the hydrolyses, the acids', tribromide's, the displacements') follows from it.
- Br5⁻, pentabromide: NBS p. 2-50, −142.3 kJ and 316.7 J/mol/K; its heat capacity, volume and colour tribromide's and bromine's added, estimated.
- Heat capacities and volumes: OBIGT, an ion's heat capacity on the model's footing (Cp − 216.35 z). Not in it: Br2(aq)'s, and Cl2(aq)'s volume (0, a
  placeholder): each its liquid's own, estimated.
- Diffusion in air: Fuller, Schettler and Giddings's method, estimated. Bromide's Pitzer terms with H⁺, Na⁺ and K⁺: PHREEQC v3 pitzer.dat.
- **Colours**: bromine by Kerenskaya et al. 2006's plot, scaled to 175 at 390 nm (Kumar and Margerum 1987); chlorine by Fergusson et al. 1936 to 416 nm, then the
  gas's fall; tribromide from three points alone, estimated.
- **Checks**: chlorine's solubility, IUPAC Solubility Data Series 12 (1983), p. 333 (recommended, ±2 %) and pp. 342-343 (Whitney and Vivian 1941);
  bromine in KBr, Seidell 1919, p. 159 (Boericke 1905, Worley 1905). The NBS set may rest partly on such work: not shown independent.

## Lead chloride, silver iodate and cream of tartar (Stage 827)

Three sparingly soluble salts, each by Stage 539's short row, and the dissolved species they need. Read 2026-12-22.
Strontium sulfate and carbonate (Stage 539) and gypsum (Stage 76) were in the table already.

**The solids**

| Salt | log K, 25 °C | ΔH, kJ/mol | Density, g/cm³ | Source |
|---|---|---|---|---|
| PbCl2 (`lead_ii_chloride`, cotunnite) | −4.77 | 23.392 | 5.914 | Hagemann 1999, as Moog 2022 gives it (§3.3.1); the heat the NBS tables' (p. 2-119: −359.41 kJ/mol, Pb²⁺ −1.7); COD 1530320 |
| AgIO3 (`silver_iodate`) | −7.505 | 55.67 | 5.891 | IUPAC Solubility Data Series 44, pp. 166–167: 3.105 × 10⁻⁸ mol²/dm⁶ recommended (30 measurements), by water's 0.99705 kg/dm³; COD 1509389 (Masse and Guitel 1980) |
| KHC4H4O6 (`potassium_hydrogen_tartrate`) | −3.277, calibrated | 44.3, calibrated | 1.984 (HSDB, 18 °C) | Noyes and Clement 1894's 0.654 g in 100 g of solution at 25 °C (Seidell 1919, *Solubilities*, 2nd ed., p. 564) |

- **Others' for AgIO3**: the NBS tables' rows give −7.48 and 55.2 kJ. Its heat capacity is theirs, 102.93 J/(mol K), p. 2-161.
- **Cream of tartar's constant** is the ion product of K⁺ and HC4H4O6⁻ in that solution, with the acid's two steps settled in it
  (35 % of the hydrogen tartrate stands as tartaric acid or tartrate) and Debye and Hückel's law. No pH was used.
- **Its heat** is the one slope of three series from 0 to 100 °C, each with a level of its own: Alluard 1865 (45.8 alone), Blarez
  1891 (44.3), Roelofsen 1894 (38.8), all in Seidell. They scatter by a third in level. No change of heat capacity.
- Cotunnite's grains' index: 2.199, 2.217, 2.260, their mean 2.225 (the Handbook of Mineralogy). The other two have none read.

**Lead(II) in chloride**: one set, fitted together, so taken whole. H. C. Moog, *Thermodynamic Database for Pb and its compounds*,
THEREDA Journal 2022-02-01 (tubaf.qucosa.de, qucosa:105466), Tables 2-1 and 2-2, after Hagemann 1999: solubilities in NaCl, KCl, MgCl2
and CaCl2 with spectra, 25 °C.

| Pb²⁺ + n Cl⁻ | 1 | 2 | 3 | 4 |
|---|---|---|---|---|
| log K | 1.481 | 2.225 | 1.811 | 0.041 |
| ΔH, kJ/mol (`minteq.v4.dat`, NIST SRD 46) | 8.7 | 12 | 4 | 14.7695 |

- **Pitzer's pairs** (β⁽⁰⁾, β⁽¹⁾, C^φ): Pb²⁺–Cl⁻ 0.3159, 1.6141, −0.00024 (calcium's); PbCl⁺–Cl⁻ 0.3008, −0.9916; PbCl3⁻ with Na⁺ −0.0822,
  K⁺ −0.1589, −0.9885, Mg²⁺ 0.3242, −0.2030, Ca²⁺ 0.1908, 0.5348; PbCl4²⁻ with Na⁺ −0.0683, 2.104, K⁺ −0.2844, 1.476, Mg²⁺ 0.3513, 4.702,
  0.03452, Ca²⁺ 0.1465, 5.458, 0.03544. **Hydrogen's are sodium's, a stand-in** (his model leaves strong acid out: Moog 2022, p. 4; searched for
  since and none found that could be read, `docs/TDD_939_LEAD_IN_ACID_PARKED.md`). His terms for
  dissolved PbCl2 with K⁺, Mg²⁺ and Ca²⁺ are left out: the model holds a neutral solute ideal.
- **Tried first and dropped**: `minteq.v4.dat`'s constants (1.55, 2.2, 1.8, 1.46; cotunnite −4.78) with no pairs. In hydrochloric acid
  the complexes' activity by Debye and Hückel's law alone took up lead chloride without limit: 15 mmol/kg at 1 N against 4.4 measured.
- A complex's heat capacity and volume are the sum of its parts', as Stage 81's.
- **PbOH⁺**: log K −7.597 (`minteq.v4.dat`: -7.597), 53.92 kJ/mol (ThermoChimie, PHREEQC's `sit.dat`).
- **Pb²⁺, IO3⁻**: the NBS tables, pp. 2-119 and 2-52: −1.7 kJ/mol, 10.5 J/(mol K); −221.3, 118.4. OBIGT's Cp −12.7 and −16.2 cal/(mol K)
  (on the model's footing, less 216.35 z J/(mol K)) and V −15.6 and 25.9 cm³/mol (Shock and Helgeson 1988).

**Tartaric acid**: Goldberg, Kishore and Lennen 2002 (*J. Phys. Chem. Ref. Data* 31, 231), Table 7.63, L-tartaric acid: pK 3.036 and 4.366,
ΔH 3.19 and 0.93 kJ/mol, ΔCp −147 and −218 J/(mol K). Tartrate's own enthalpy and entropy are nought (design, as EDTA's); the three
forms' level of heat capacity gives cream of tartar's dissolving no change of it.

**Diffusion** (Vanýsek, as aqion.de gives it): Pb²⁺ 0.945, tartrate 0.794 × 10⁻⁹ m²/s; hydrogen tartrate and tartaric acid as
tartrate (stand-ins). Iodate's was not read.

**The gates** (`native/tests/test_salts_on_demand.cpp`), at the sources' own conditions:

| Check | At | The game | Measured |
|---|---|---|---|
| PbCl2 in water, mmol in 100 g | 0, 15, 25, 35, 45 °C | 2.12, 3.14, 3.94, 4.83, 5.76 | 2.421, 3.272, 3.903, 4.767, 5.644 |
| | 55, 65, 80, 95 °C | 6.70, 7.59, 8.74, 9.53 | 6.573, 7.651, 9.439, 11.394 (Lichty 1903); 95 °C known wrong, not held |
| PbCl2 in HCl, 25.2 °C, mmol/kg (theirs a litre) | 0, 0.0151, 0.0452 N | 39.6, 34.4, 26.2 | 38.8, 33.75, 25.46 |
| | 0.185, 0.514 N | 11.5, 6.90 | 10.25, 5.37 (von Ende 1901) |
| | 1.03, 2.05, 3.09, 5 N: **known wrong, not held** | 6.7, 12.9, 33.9, 242 | 4.41, 5.18, 7.78, 19.38 |

Lichty's and von Ende's are as Seidell 1919, pp. 353-354, gives them; neither set anything here. Silver iodate is within 5 % of the
IUPAC series' recommended solubilities from 10 to 45 °C; tartaric acid's pKs within 0.015 of Bates and Canham's from 0 to 50 °C;
cream of tartar within 15 % of the older series' spread, and 22 % under the one point at 80 °C (3.42 against 4.4 %: known wrong, not held).

**Strong acid is wrong, and not mended.** No published pair of H⁺ with PbCl3⁻ or PbCl4²⁻ has been found. A shift of the pair was
tried once against von Ende's points outside the tables, and dropped with its script: nothing is fitted to a check (inbox request
425). The mend is a measured pair at its own conditions (roadmap).

Confidence: high for silver iodate, good for lead chloride to 100 °C and in dilute chloride, **wrong** in strong acid, medium for cream of tartar.

(Stage 880) Each salt's `tested` is where the tests above hold it, and the lab warns past it: lead chloride 0 to 80 °C and up to
0.5 mol/kg of hydrogen ion, silver iodate 10 to 45 °C, cream of tartar 0 to 50 °C.

## Cream of tartar crystallising (Stage 951)
`potassium_hydrogen_tartrate_crystallization`, a surface law in place of Stage 539's fast precipitation. Read 2026-12-23.
| Quantity | Value | Source | Confidence |
|---|---|---|---|
| A first crystal | 0.0202 per kg of water per second × exp(−4.01 / ln²(Q/K)) | V. Gerbaud, thesis, INP Toulouse 1996 (hal.science, tel-04287755), Table 4.4: eight induction times, 68 to 320 min at S 1.92 to 1.64; 11.5 °C, 12 % alcohol, 150 mL, 1200 rpm, no seeds | **low**: a factor of 10 or more |
| Growth at the surface | 3.105e8 mol/m²/s, 58.79 kJ/mol, in series with transport | the pentahydrate's (Stage 23), **assumed**: no rate of its own could be read | **low** |
- **The fit**: Gerbaud's Eq. 1.94 without its factor S': ln t = −ln(K V) + B/ln²S', B 1.002, K 17.8 m⁻³ s⁻¹, each time within
  21 %. S' is his supersaturation with no pair of K⁺ and HC4H4O6⁻, as the lab has none; ln(Q/K) is 2 ln S', so the barrier is 4 B. A litre of
  his solution holds 0.88 kg of water. A rate at which crystals are **seen**, not a count of nuclei: they must grow first.
- **His own constants are not used**: 5.7 mJ/m² and 7.6 m⁻³ s⁻¹ give 4 to 8 times his own times, and he rejects the model they come from.
- **KNOWN WRONG**: Bajul, Gerbaud et al., *J. Cryst. Growth* 472, 54 (2017), Table 6 (100 mL, 12.5 % alcohol, 6.3 to 9 °C, 500 rpm): the law gives 40
  to 160 times their times; a fit with the pair counted gives 11 to 18. The limit, set before it was computed, was 3. Not blended, not fitted to.
- **The growth's one check**: ten crystals of 1.5 mm grew to 2 or 3 mm, by eye, in 24 h at S' 1.23, 21 °C (Gerbaud, p. 155, Table 4.12): within a factor of 3.
- **Not read**: C. Ratsimba's thesis (INP Toulouse, 1990), the growth law itself, not online; Dunsford and Boulton 1981, paywalled. No rate in
  plain water was found.

## Potassium nitrate's heat and entropy of solution (Stage 673)

What the experiment `entropy` is held beside (its report's ideals; no input of the model's).
- **The NBS tables** (measured, evaluated): Wagman, Evans, Parker, Schumm and Nuttall 1981, NBS Technical Note 270-8, Table
  100, pp. 64 and 65 (a US government work, nvlpubs.nist.gov; the scan's pages read by eye, 2026-12-21). High confidence.

| KNO₃ | ΔfH°, kcal/mol | ΔfG°, kcal/mol | S°, cal/(mol K) |
|---|---|---|---|
| crystal | −118.22 | −94.39 | 31.80 |
| in solution (a) | −109.88 | −94.31 | 59.5 |

- So dissolving takes 8.34 kcal/mol, **34.89 kJ/mol** (Parker 1965's, the table's own), and gains 27.7 cal/(mol K), **115.9 J/(mol K)**;
  its ΔG° is +0.08 kcal/mol, +0.3 kJ/mol, by activities.
- **Counted by concentration** the four beakers of ICT's curve (Stage 563) give 41.3 kJ/mol and 158 J/(mol K); the
  model's, full up to 2.8 °C sooner at 8 g in 10 g (9 % more held, inside Stage 563's 15 %), 46.6 and 176.

## Saltpetre's crystals grow and breed (Stage 1294)

Saltpetre, KNO₃, has a crystallisation of its own (`reactions.json` `potassium_nitrate_crystallization`), in place of the
soluble salts' shared stand-in (copper sulfate pentahydrate's, Stage 563), which is unchanged for every other salt.
- **Its growth** (measured): Miller and Rawlings 1994, AIChE J. 40(8), 1312–1327, Table 4 (four seeded batch cooling
  runs, a 3 L jacketed vessel, about 32 to 28 °C, 180–212 µm seeds): G = exp(8.849) S^1.32, S = (C − Csat)/Csat, C in g
  of KNO₃ a g of water. **The paper prints no unit**; G in µm/min, held twice: its own Table 5 (seeds grown from 212 µm
  to 895–1042 µm over its 80-minute runs; G integrated over its supersaturation curves in µm/min gives 930–1125 µm, any
  other unit sizes from centimetres to kilometres), and Nagy and Braatz 2003, AIChE J. 49(7), 1776, Table 1, "Nominal
  Kinetic Parameters of the KNO₃ System (Miller and Rawlings, 1994)", which prints µm/min and particles/(cm³ min). G is
  a size's growth: each face moves at G/2. The surface step's prefactor **calibrated** to 3.573e5 mol/(m² s) with its
  own growth order 1.32 (Stage 1294's `growth_order`), so the model at 0.5, 1, 2 and 4 % over its own saturation at
  30 °C is Miller and Rawlings' within 2.3 %, their S applied literally (the engine's S_a − 1 is 0.81 S there, the
  activity coefficients'). Their G was measured stirred and so holds some transport; the model adds its own in series
  (as alum's, Stage 130), and the join of a 1.32 order with a linear transport is approximate: a 0.2 mm grain at 1 %
  and 30 °C grows at 0.26 of their G at rest (the exact join 0.23, 11 % under it) and 0.77 at 0.3 W/kg (0.73, 6 %). Medium confidence.
- **Its temperature** (estimated, second-hand): 31 kJ/mol, Helt and Larson 1977, AIChE J. 23(6), 826 (KNO₃ in an MSMPR
  crystalliser, 10 to 25 °C), the original not read: as Taboada, Graber and Bastías 1999 (SciELO, open) and Linnikov et
  al. 2013 (Crystal Structure Theory and Applications 2, 16) quote it. The sources span 24.5 to 63.5 kJ/mol; KNO₃'s own
  in the puzzles' range, chosen over copper sulfate's 58.79, which left Rolfs's faces 2 to 3 times faster. Check:
  Rolfs, Lacmann and Kipp 1997 (J. Cryst. Growth 171, 174; as Centurier-Harris's UCT MSc thesis, 2000, Table 5,
  reprints them), single faces at 15 °C about 70 to 120 nm/s at 1 %: the model 75.6 nm/s; at 0 °C 46.4 nm/s.
- **Its breeding** (measured law, two numbers declared): Miller and Rawlings' B = exp(17.142) S^1.78 µ3, particles a
  minute a cm³ (a g) of water, µ3 the crystals' L³ a g of water. Mapped on the game's secondary × (stirring W per kg) ×
  (kg of crystals) × (S_a − 1)^order: secondary 1.069e9, order 1.78, with **two declared numbers that set the rate
  within about ×10**: the shape factor kv = 1 (L³ the crystal's volume; none for KNO₃ read: a prism's is 0.5 to 1) and
  their vessel's stirring 0.3 W/kg (not stated in the paper; a 3 L laboratory crystalliser's, between 0.1 and 1).
  Their law has no stirring term; the game's proportion to the stirring's power is its own (`simplifications.json`
  `kno3_breeding_stirring`). Two more: their B per cm³ joined to µ3 per g of water as per g of water (per cm³ of their
  solution, about 1.2 more); and a new crystal born at one quantum, not at their unstated L0 (the count the same). The
  breeding gate holds the row to their law through these numbers; it is not a measurement of its own. The fallback named: copper sulfate pentahydrate's 1.2e11, order 1.7 (alum's), some 170
  times this at 1 % and 0.3 W/kg.
- **Its first crystals** (design): the shared row's primary nucleation, 0.3269 and 3.109, so a clear cup is as before.

## Copper's cells, diluted (Stage 673)

- **Nernst's slope** for two electrons at 25 °C: R T ln 10 / 2F = 29.58 mV a decade (the constants CODATA's). The model, in
  1 mol/kg potassium nitrate: 29.8, 30.2 and 31.3 mV from 0.1 to 0.0001 mol/kg. Past Nernst's: the voltmeter's 10⁻⁷ A
  through copper's exchange current in a solution without acid (0.167 A/m² at 1 mol/kg, to the half power: Stage 110's
  source), some 1.5 mV at 0.0001; with 0.01 mol/kg nitric acid 29.7, 29.7 and 30.1.
- **Copper sulfate's activity coefficient** at 1 mol/kg: 0.042 (the CRC's row, above, Stage 19's oracle); the model 0.042.

## Blending in a stirred vessel (Stage 697)

| Value | Used | Source | Test | Confidence |
|---|---|---|---|---|
| The time a stirred vessel's liquid takes to blend to 95 % (`data/flow.json`, `grenville`) | n θ95 Po^(1/3) (D/T)² = 5.20 (H/T = 1, turbulent; ± 10 %), so with P = Po ρ n³ D⁵: θ95 = 5.20 T² (ρ / (P D))^(1/3) (`blend_seconds`, `native/core/src/strata.cpp`) | Grenville and Nienow 2003, "Blending of miscible liquids", in Paul, Atiemo-Obeng and Kresta (eds.), *Handbook of Industrial Mixing*, Wiley, ch. 9, pp. 507–542, as Fořt and Jirout 2011, "A study on blending characteristics of axial flow impellers", *Chem. Process Eng.* 32(4), 311–319 (doi 10.2478/v10176-011-0025-3), eq. 1 quote it: "with the standard deviation of the constant on the right hand side of Eq. (1) ±10%" (the handbook not read). Fořt and Jirout's own pilot plant (T = 300 mm, four baffles b/T = 1/10, D/T = 1/3, H/T = 1, a conductivity probe) blends faster: their Table 3 gives a six-blade 45° pitched turbine (Po 1.65) n θ95 = 28.6 ± 2.2 at 133 rpm where the law gives 39.6 | `measured: a stirred vessel's blend time is Grenville and Nienow's (Stage 697)`: the law's constant from `blend_seconds` at the source's tank to 1e-9; the law slower than Fořt and Jirout's turbine by less than 45 % (it is 39.6 against 28.6, 38 %); a 250 mL beaker stirred at the game's 10 mW blends in 2 to 6 s | medium for a baffled impeller tank; **declared** for a stir bar in a beaker (below) |
| How the rest of the blending goes (`grenville`, `homogeneity` 0.95) | a layer's departure from the mean falls as (1 − 0.95)^(t / θ95), so a step of dt blends the share 1 − 0.05^(dt / θ95) (`blend_share`) | Fořt and Jirout 2011, eq. 8 and Table 3: n θ98 / n θ95 = 1.30 ± 0.10 (6PBT45) and 1.30 ± 0.08 (TX335) measured, 1.305 from the logarithmic decay | `measured: the time to blend to 98 % over that to 95 % is Fort and Jirout's (Stage 697)` | high (the ratio, two impellers) |
| A stir bar (`data/glassware.json`, `stir_bar`) | 25 mm, at most 0.6 of the vessel floor's inside width (the stirrer's D in the law) | design: a common PTFE bar (BRAND 137120, 25 × 6 mm; IKAFLON 25), read 2026-12-22 | (the lab's stirring, `set_stirrer`) | design |

Declared (GAME_SPEC §20): Grenville and Nienow's law is for a baffled tank stirred by an impeller at H/T about 1. A
stir bar turning in an unbaffled beaker swirls more than it blends; no measured blend time for one was found, and
the law is taken for it as for an impeller of the bar's length, so a beaker's blending here is likely faster than a
real one's. The game's stirring power is its own (Stage 49), and the blend time reads it through the law. A pour's
jet mixes by its own law (Stage 51), not by this one.

## A boiling front widens (Stage 1380)

| Value | Used | Source | Test | Confidence |
|---|---|---|---|---|
| A bubble column's liquid axial dispersion (`data/flow.json`, `kato`: 13, 6.5, 0.8) | u_G D_T / E_L = 13 Fr / (1 + 6.5 Fr^0.8), Fr = u_G / √(g D_T), the holdup factor (ε_G / ε_G*)^α taken as one (`axial_dispersion`, `native/core/src/strata.cpp`): the eddy diffusivity of a front the gas crosses | Kato and Nishiwaki 1971, "Longitudinal dispersion coefficient of liquid in bubble columns", *Kagaku Kogaku* 35, 912–916 (doi 10.1252/kakoronbunshu1953.35.912; J-STAGE's open scan, eq. 11 read from p. 915): their 6.6, 12.2 and 21.4 cm columns and others' to 90 cm, Fr 0.004 to 0.4, air and water | `measured: a bubble column's liquid axial dispersion is Kato and Nishiwaki's (Stage 1380)`: their Fig. 6 (12.2 cm, u_G 2 to 7 cm/s, E_L some 130 to 215 cm²/s) within 25 % | measured |

Kato and Nishiwaki 1971 (cited above) is in its source's own range only in part: a beaker is some 6 to 10 cm across, within their
columns', but a boil's gas crosses a front at a few cm/s for seconds, not a column's steady flow, and the front is a
density step, which no bubble column has. The work bound (GAME_SPEC §6 A front between two layers) holds it to what
the bubbles pay for at the blend's MIXING_EFFICIENCY (Linden's 0.2). Declared (GAME_SPEC §20
`front_widened_by_bubbles_alone`): no source gives the thickness of a front a heated layer's convection erodes, so
none is modelled.

## The lab's sounds (Stage 715)

What a vessel's bubbles sound like (GAME_SPEC §13.22), made at runtime from §11's bubbles: `data/sound.json`, read
2026-12-22. Read in full: Moss, Yeh, Hong, Lin and Manocha, *Sounding Liquids: Automatic Sound Synthesis from Fluid
Simulation*, ACM Transactions on Graphics 28(4) 2009/2010, section 3 (its equations 1 to 6).

**A bubble's ring**: **Minnaert**'s pitch, f0 = sqrt(3 γ p0 / ρ) / (2π r0) (Moss et al. eq. 1; "for air bubbles in
water, Eqn. 1 reduces to a simple form: f0 r0 ≈ 3 m/s"): 3.26 kHz for a millimetre of air in water at 1 atm, γ 1.4
for air. Its damping, δ = δth + δrad + δvis (Leighton, *The Acoustic Bubble*, 1994, §3.4, as Moss et al. cite it),
the decay π f0 δ: radiation ω r / c (c 1482 m/s, water at 20 °C, Del Grosso and Mader 1972); viscosity 4 ν / (ω r²);
heat by Devin's ratio in the gas's Péclet number X = r sqrt(2ω / D) (D 22.5e-6 m²/s, air at 300 K, Incropera and
DeWitt Table A.4), δth = 3(γ − 1) [X(sinh X + sin X) − 2(cosh X − cos X)] / [X²(cosh X − cos X) + 3(γ − 1) X (sinh X −
sin X)]. Devin's form is the code's (`lab::sound::ring`), not read from a page this stage: it is held to van den
Doel's (2005) fitted decay, 0.13/r + 0.0072 r^−3/2, within a fifth from 0.3 to 3 mm (within 2 % at 0.3 and 1 mm; 16 %
over it at 3 mm, where his fit is the coarser), and its δ to the few hundredths Leighton gives millimetre bubbles.
Its first pressure at the listener l: 4π² ε r0³ f0² / l (Moss et al. eq. 4, after Longuet-Higgins 1992), ε a share of
its radius, 1 % to 10 % (eq. 5), drawn by a power law (eq. 6; its exponent, 2, the game's). Its pitch rises as it
nears the surface, f(t) = f0 (1 + ξ β0 t), ξ = 0.1 (van den Doel's user study, as Moss et al. give it).

**A steam bubble's collapse** (code, `lab::sound::collapse`): one that leaves the floor's hot layer into a bulk under
its boiling point is crushed by the pressure over the liquid less the bulk's own vapour pressure. An empty cavity
collapses in **Rayleigh**'s time, 0.915 R sqrt(ρ / Δp) (Rayleigh 1917); its pulse at the listener a monopole's, of
the order ρ V / (4π l t²). As Δp falls toward the boil, the collapses slow and fade: the kettle quietens before it
boils.

**Set by ear** (calibrated, the user's word on the design's samples, 2026-12-22: the fizz "a bit too clicky", the
crackle "very non realistic"): a ring swells over one of its periods (the neck's pinching takes about one); a steam
bubble leaving a floor swings an eighth of a pinched-off gas bubble's (it grows by evaporating, not by being
pinched); a condensing collapse three times slower than an empty cavity's, its pulse 0.005 of one's (Rayleigh's
collapse is inertia's; a steam bubble's is held back by its condensing); a bubble's radius within a quarter of its
vessel's departure size. Together: the kettle's song some 10 dB over its rolling boil, the rolling boil over a
moderate fizz.

**Stage 733's open surface** (calibrated, the rework after request 263): held to four recordings of open pans
(Freesound 197797 CC0, 211491 CC BY 3.0, 181614 and 237362 CC BY 4.0; analysed only, `docs/TDD_733_BOIL_HEARD.md`):
steam bubbles' radii scattered 1.6 times either way of their departure size; one in 1000 bursting at the surface grown 3
to 15 times (a power law of exponent 2, no wider than a quarter of the depth), its open cavity's ring 0.25 of a gas
bubble's swing dying within 3 periods (the pans' events 20 to 50 ms) and its film's click 1 ms, 2e-4 Pa at 1 mm; a
steam bubble rising whole 0.012 of a gas bubble's swing; the wall's modes at 0.4 of the vessel's sum. Together: the
rolling boil 8 dB under its song, 125 Hz–1 kHz within 4 dB, 4 kHz 13 dB under, a crest of 18 dB, as the pans.

**The game's own** (design): the listener 0.5 m from the bench; 0.1 Pa (74 dB SPL) written as full scale at full
volume (a microphone near the bench: the room's own level, 94 dB SPL full scale, put a fizz under −50 dBFS at the
default volume); a vessel's rates move to each frame's over 0.1 s and the volume over 0.03 s (SM1).

## A mouth's gas at a point (Stage 813)

What the plumes' reader (`lab/gas_share.hpp`, T-SMELL-6) spreads a weak mouth's gas by, in `data/shimmer.json`
`reader`. A source too weak to rise or sink on its own leaves the mouth into the room's eddies: its steady near field is
c = Q / (4 pi K r) (a point source in a turbulent diffusion coefficient K), giving way to the room's well-mixed mean
over L = (K / ACH)^(1/2).

| Value | Data | Source | Conditions |
|---|---|---|---|
| K = 0.0019 m²/s | `reader.eddy_m2_s` | Cheng et al. 2011 (Environ. Sci. Technol. 45, 4016), Table 1: the least of eleven fits | a naturally ventilated house's room, 0.17 air changes an hour, a continuous point source, monitors 0.25 to 5 m away |
| 0.17 /h | `reader.air_changes_h` | the same row | the same |
| 4 L | `reader.reach` | design | its share brought to nought smoothly there: exactly the room's air beyond |

The paper's range: K from 0.001 to 0.013 m²/s, growing with the air changes (K / L² = 0.52 ACH + 0.31 /h, L the
room's cube root). A still teaching laboratory with no forced draught is taken as their stillest room. The gate: the
reader's own test holds Q / (4 pi K r) at the paper's distances (`test_gas_share.cpp`).

## Gases' own viscosities (Stage 780)
Each gas's own dynamic viscosity (`data/species.json`, a gas's `viscosity`: `kelvin` and `upa_s`, every 50 K), in
place of air's for every gas (GAME_SPEC §6, Flow between vessels: a conduit's Reynolds number). Read between points
linearly in ln µ against ln T, and on along the end points' slope beyond them (a power of T). Retrieved 2026-12-22.
| Gas | Rows | µ at 300 K (µPa s) | Isobar | Source |
|---|---|---|---|---|
| H₂ | 200–600 K | 8.9385 | 1 atm | NIST Chemistry WebBook, *Thermophysical Properties of Fluid Systems* (Lemmon, McLinden and Friend), normal hydrogen |
| He | 200–600 K | 19.930 | 1 atm | the same |
| N₂ | 200–600 K | 17.890 | 1 atm | the same |
| O₂ | 200–600 K | 20.652 | 1 atm | the same |
| CO₂ | 250–600 K | 15.003 | 1 atm | the same |
| CH₄ | 200–600 K | 11.136 | 1 atm | the same |
| NH₃ | 200–600 K | 10.181 | 1 kPa | the same |
| H₂O | 300–600 K | 9.7682 | 0.1 kPa | the same (IAPWS's) |
| propane | 200–600 K | 8.1772 | 1 kPa | the same |
| butane | 200–550 K | 7.4533 | 1 kPa | the same |
| methanol | 300–600 K | 9.7142 | 1 kPa | the same |
| cyclohexane | 300–600 K | 7.0574 | 1 kPa | the same |
| dodecane | 300–600 K | 4.4122 | 10 Pa | the same |
A condensable gas's isobar is one on which it is a vapour at its first row: the dilute gas's viscosity, which differs
from 1 atm's by 0.07 % for N₂ and 0.06 % for CO₂ at 300 K (1 kPa against 1 atm) and 0.6 % for steam at 400 K (0.1 kPa
against 1 atm). Held by `measured: each gas's viscosity is the NIST WebBook's (Stage 780)`: every gas at 300 K within
1 %, and between rows at 325 and 475 K (the WebBook's own values there) within 1 %. Confidence: high (the reference
correlations, 0.5–3 % by their authors).
**None read** (`data/simplifications.json`, `gas_viscosity_air`): ethanol's, acetone's, propan-2-ol's, mercury's and
iodine's vapours (the WebBook's fluids hold none of them), and a vapour a pack makes: air's (`solutions.json`,
`gas_viscosity`).
**Helium** (Stage 780): its atomic weight CIAAW's abridged 4.0026; its gas NIST-JANAF's (Chase 1998, He-001: Cp
20.786, S 126.153 J/mol K at 298.15 K, its formation nought). Held by `measured: helium is NIST-JANAF's (Stage 780)`.
**A mixture's** (code, `chem::wilke_viscosity`): Wilke's rule (Wilke 1950, *J. Chem. Phys.* 18, 517), µ = Σ x_i µ_i /
Σ_j x_j Φ_ij, Φ_ij = [1 + (µ_i/µ_j)^½ (M_j/M_i)^¼]² / [8 (1 + M_i/M_j)]^½. Held to measured mixtures as Brokaw 1968
(NASA TN D-4496, *Viscosity of gas mixtures*, Table I) tabulates them, each against the source's own pure gases:
helium–argon at 293.15 K (Iwasaki and Kestin 1963): within 1.6 %; hydrogen–nitrogen at 292.15 K (Trautz and Baumann
1929): 1.5 % over at 20 % hydrogen, 4.0 % at 51 %, 6.6 % at 67 % and 7.9 % at 81 % (Wilke's rule is known to overstate
mixtures rich in hydrogen); air (N₂ 79 %, O₂ 21 %, the table's composition) within 0.4 % of Lemmon and Jacobsen's
18.54 µPa s at 300 K.

## Effusion through a pinhole (Stage 780)
Buckingham and Edwards, *Efflux of gases through small orifices*, Scientific Papers of the Bureau of Standards 15
(1920), No. 359 (NBS Sci. Paper 359): a test of Bunsen's method of a gas's density by its time of effusion. The gas in
a bell over mercury, pushed out through the orifice into the room's air as the mercury rose past contact points; t, the
seconds a cubic centimetre took over the interval between two points, at the geometric mean of the interval's
pressure ratios; t'/t the test gas's over air's.
- **The pinholes** (`data/glassware.json`, `pinholes`; measured): their orifices No. 28 (a hole of 0.069 mm through a
  platinum-iridium plate 0.10 mm thick) and No. 31 (0.087 mm, 0.10 mm), Table 5.
- **Their gases** (section 5, Table 6): the hydrogen a commercial electrolytic gas, specific gravity 0.08587 in 1917
  (pure 0.06951), about 1.6 % oxygen by volume; the carbon dioxide 1.528, as pure. Their own relative viscosities,
  measured by a capillary: hydrogen 0.519, carbon dioxide 0.815 of air's.
- **The gate** (`measured: Buckingham and Edwards' effusion times through orifice No. 28 ... (Stage 780)`,
  `native/tests/test_effusion.cpp`): their plate 3's t'/t for orifice No. 28 at heads of 248, 127, 58 and 12 mmHg over
  the room's (hydrogen 0.310, 0.314, 0.318, 0.337; carbon dioxide 1.214, 1.202, 1.193, 1.154), each against the
  conduit law's time integrated over the interval of apparatus No. II's contact points (Table 4: 266.9, 223.1, 184.2,
  143.6, 103.1, 69.9, 42.2, 19.8, 1.5 mmHg) it lies in, the gases the table's: their hydrogen as hydrogen with 1.6 %
  oxygen, air as 79 % nitrogen and 21 % oxygen, at 20 °C; within 3 %. Confidence: medium (the ratios read off a plate's
  points; the scatter of their hydrogen runs is some 1 %).
- **Not gated** (an open question, docs/TDD_780_EFFUSION.md): Graham's plate E (Graham 1846), into a sustained
  vacuum: the conduit law's choked rate, with each gas's own heat capacities' ratio, puts carbon dioxide 4.4 % and
  methane 5.8 % off his times.
**A vessel's column** (Stage 725, measured): the open air over a vessel's liquid rings as a quarter-wave resonator,
f = c / 4 (L + 0.6133 a), c = 343 m/s (air at 20 °C), 0.6133 a the end correction of an unflanged pipe's open end of
radius a (Levine and Schwinger 1948); its Q by what its mouth radiates, π / (ka)², held within 0.5 and 30. Held by the
test "sound: an open column of air rings at its quarter wave ...". The column's ring is added at eight times the vessel's
sum (calibrated, by ear).

**Pouring** (Stage 725, calibrated): a stream plunging into a liquid takes air down in the form Bin (1993, Chem. Eng.
Sci. 48, 3585) reviews, Qa / Qw = k Fr^a (h / d)^b, Fr = v² / (g d), its constants as commonly quoted for water jets
(k 0.04, a 0.28, b 0.4). This stage did not check them against the review (its copies could not be fetched), so they
are calibrated, not measured. It sets no air under 0.5 m/s: a smooth jet entrains from about 1 m/s, and a poured
stream is rougher, so it starts lower. The air goes into bubbles 0.25 to 2.5 mm in radius, drawn by a power law of
exponent 2.5, and each rings as §"Minnaert" says. A drop landing makes a bubble of half its radius (Stage 1796:
every drop, its swing 0.03 at 1.4 m/s and as its speed). Pumphrey and Elmore's regular entrainment is narrower than this; it is set by ear.

**The boil, held to recordings** (Stage 733): three reference recordings, Freesound's public previews, analysed and
never shipped or committed: "Electric Kettle Boil Full Sequence" (Rudmer_Rotteveel, CC0, freesound.org 699580),
"kettle D, semi-anechoic" (acs272, University of Salford, CC BY 4.0, 535341), "Eau-bouillante2" (rombart, CC0, 197797).
Their level, octave bands and events a second over time (docs/TDD_733_BOIL_HEARD.md) calibrate the boil's values. A
bubbly liquid's speed of sound is Wood's equation (Wood 1930): 1 / (ρm cm²) = α / p + (1 − α) / (ρ c²), held at its
limits by the test "measured: a bubbly liquid's speed of sound by Wood's equation ...". A glass vessel's wall is a
thin shell's (n, 0) modes (French 1983, Am. J. Phys. 51, 688) in borosilicate glass 3.3 (ISO 3585: E 63 GPa,
2230 kg/m³, ν 0.20), lowered by the liquid at French's loading of 1.25 (calibrated).

**Glass on the bench** (Stage 745): French's formula gives way to a solve. Every glassware size's modes are a thin
shell's of its own outline (data/glassware.json) in the same glass, by finite elements (Love's strains) with the
liquid's added mass ρ r / n, written to data/glass_modes.json by `chem_tool glass-modes` (computed; its ctest
`glass_modes_drift`). Held to Rayleigh's inextensional ring (Lord Rayleigh, The Theory of Sound, 1894, §233:
f = (1/2π)(h/R²) √(E/(12ρ(1−ν²))) n(n²−1)/√(n²+1)) for a long tube within 2 % by the test "measured: a long thin tube free
at both ends rings at Rayleigh's inextensional ring's frequencies ...". A struck mode's Q, 300 empty and 30 full, a
set-down's impulse (1.6e-3 Pa s at the listener) and the contacts' times (wood 0.5 ms, metal 0.2 ms, glass 0.05 ms, a
rubber stopper 2 ms) are calibrated by ear for the user (docs/TDD_745_GLASS_ON_THE_BENCH.md). (Stage 1810) A vessel set down by hand
on glass or steel touches it for Hertz's time instead, T = 2.8683 (m² / (R E*² v))^(1/5) (He and Wettlaufer, *Hertz beyond belief*, Soft
Matter 10, 2264, 2014, eq. 1a, read in arXiv 1306.4952), at 0.1 m/s on a foot rounded by 2 mm: both choices, no measured figure found;
the user heard the result and took it (docs/TDD_1810_SET_DOWN_ONCE.md).

**What a sound is paid with** (Stage 1820, AU2): a crack lets go pi sigma^2 a^2 t / E, a the half of its length, t the wall's thickness (Griffith
1921, a through crack in a thin stretched plate), sigma the glass's strength and E its stiffness, both `data/walls.json`'s; from the
textbook's form, the paper not read. A gas tap's 20 mbar, a match's 10 J and a screw cap's 5 g are choices (docs/TDD_1820_SOUND_ENERGY.md).

**A burner's flame** (Stage 769, calibrated): the lab's Bunsen is laminar (Re of order 400), so its sound is its
flame's own roar, a small share of its heat release radiated, its gas's hiss and its flicker. Held by its spectrum's
shape to the one Bunsen recording found, "Bunsen burner" (eduardvlog, CC BY-NC 4.0, freesound.org 766176; analysed
only, never shipped or committed): 250 Hz on top, 500 Hz 5 dB, 1 kHz 11 dB, 2–8 kHz 13 to 15 dB under. Its share 5e-10
(a 1 kW flame 52 dB SPL at 0.5 m), its peak 18 m/s over its flame's height, its pops and its hiss by ear for the user
(docs/TDD_769_BUNSEN_HEARD.md). (Stage 842) Another gas burner, or the Bunsen turned down, is scaled from it by Smith and
Kilham's law (J. Acoust. Soc. Am. 35 (5), May 1963: a premixed flame's power rho U^4 D^2 / c (S_L / U)^2, its peak at a
constant Strouhal number f D / S_L), the reference the lab's Bunsen wide open, 950.6 W (docs/TDD_842_BURNERS_ROAR.md).

## Copper oxide and hydrogen (Stage 914)

CuO(s) + H2(g) -> Cu(s) + H2O(g). Bond and Clark, *Reduction of Cupric Oxide by Hydrogen. I. Fundamental Kinetics*, ORNL-2815 (1960),
osti.gov 4188430, read 2026-12-23: a gram of oxide in 2 L/min of hydrogen on a thermobalance. The law is their eq. 3; eq. 4 prints its integral
without the constant that their appendix (eq. 14) has. Test: `measured: copper oxide is reduced by hydrogen at Bond and Clark's
constants, 112 to 216 C (Stage 914)` (`native/tests/test_copper_oxide_reduction.cpp`).

- Taken: the crushed reagent-grade wire's four constants (Table 4). The oxide from copper nitrate went 1.5 to 3.2 times as fast, that
  from the hydroxide (190 °C alone) 0.6 times.
- Second-hand: "only slightly affected" by hydrogen's pressure from 200 to 700 mm Hg (p. 14, of an earlier study): no order is taken.
- Not used: Materials 2024, 17, 1613 (its Arrhenius plot does not follow from its own isotherms); Metals 2022, 12, 413 (copper
  powder with 2 % oxide). Pease and Taylor (JACS 43, 2179, 1921) and Kim and others (JACS 125, 10684, 2003): the waits before it starts.

## Potassium chlorate and manganese dioxide (Stage 911)

2 KClO3(s) -> 2 KCl(s) + 3 O2(g), manganese dioxide beside it and not used up. N. Z. Goldblatt, thesis, Brunel University, 1998: thermogravimetry
in nitrogen of 7 to 9 mg, the two ground together in a mortar, 80 : 20 by weight; read on the page 2026-12-23. He fits no rate law. Test:
`measured: potassium chlorate with manganese dioxide loses its oxygen at Goldblatt's rates, 260 to 339 C (Stage 911)`
(`native/tests/test_potassium_chlorate.cpp`).

- **The rate**: his Table 4C (p. 4-19), nine stretches at one temperature in five runs, each read here as first order between its two shares.
  A line through eight of them (four runs): 63.7 kJ/mol, 268.3 /s, the worst (329 °C) 2.06 times off it, (339 °C) 0.51. The fifth run
  (316 °C, 77 min from 28 %) was left out: it reached 88 %, the line 96 %. Its number had been seen first, so it is no blind check.
- **Held** to 25 % (Stage 914's limit for copper oxide's rate): six of the nine. **Known wrong, not held**: 329 °C 0.48 of the measured rate, 339 °C
  1.96, 316 °C 1.56.
- **Not met**: the same mixtures heated at 10 °C a minute (his Table 4A, p. 4-17) had half gone at 317 to 336 °C; the line gives 385 °C.
  They went some three times faster, and he calls them explosive from 5.7 % by weight up. Known wrong, not held.
- **How it goes with the amount** (an estimate): from Table 4A's temperatures at half gone, 450, 419, 388 and 352 °C at 0.14, 0.42, 1.55 and 4.05 mol %
  against 333 to 338 °C from 8 % up, by the line's own activation energy: the power 0.56 of the dioxide's share of the moles, level from 9.6 %.
- **The chlorate alone**: its own section, below (Stage 1037). Goldblatt and Ravanbod (2016) differ some 1,000 times on it at 370 °C.
- **The solids**: the NBS tables (Wagman et al. 1982), pp. 2-331 and 2-191; densities from the crystals' cells (COD 3000226, 2105790).

## Potassium chlorate alone (Stage 1037)

2 KClO3(s) -> KCl(s) + KClO4(s) + O2(g), no catalyst. E. S. Freeman and W. K. Rudloff: AD0832051 (1968, archive.org/details/DTIC_AD0832051) and
AD0814879 (1967, archive.org/details/DTIC_AD0814879), read on the page 2026-12-23. Tests: `native/tests/test_potassium_chlorate.cpp`.

- **The rate**: the 1968 report's Fig. 10 (p. 51), the pure salt at 480 °C, a line in 1/Wr against time: its slope over its intercept 7.95e-5 /s,
  second order. Carried by the 1967 report's 51 kcal/mol (p. 110): 5.00e10 /s, 213.4 kJ/mol.
- **Taken on trust**: the plot is read by eye; neither Wr nor that run's sample is stated (taken as the first stage's oxygen still to come, which
  makes the sample 199 mg); the authors call second order "approximately descriptive", their log-log plot giving about 2.3; the 51 kcal/mol
  was worked out as if first order, and they find it falling as it gets hotter.
- **Held** to 25 % (Stage 914's limit, taken before the figure was read; 535 °C had been glimpsed): the 1967 report's Fig. 22, lost in ten minutes
  at 535 °C (8.4 mg) and 560 °C (15.0 mg). **Known wrong, not held**: 550 °C (6.7 mg) and 555 °C (11.4 mg). The figure's 550 °C run loses less
  than its 535 °C run, so no law that rises with temperature meets all four.
- **Known wrong, not held**: the 1967 report's Table 4 (p. 71), nine rates of the pure salt, 535 to 637 °C. The earliest is at a quarter of all the
  oxygen, three quarters through this stage, where most of the gas is the perchlorate's, which does not come apart in the game yet.
- **Potassium perchlorate**: the NBS tables (Wagman et al. 1982), p. 2-331. Its density from its cell, 361.4 Å³, four formulas (Gottfried and
  Schusterius 1932, COD 1010611), 2.546 g/cm³; the temperature is not stated, and handbooks give about 2.52.

## A mark's tape (Stage 1559)
`data/optics/media.json`, `surfaces.tape_yellow`, the yellow vinyl tape a bench's mark is laid in (GAME_SPEC §13.24 "A
marked place on the bench"): a yellow pigment's reflectance, dark in the blue (0.05 to 460 nm), its edge near 515 nm,
0.67 at 560 nm and 0.80 at 730. D. Pascale, BabelColor, "ColorChecker 24 spectral data", the average of 30
ColorChecker Classic charts, patch 16 "yellow", 380 to 730 nm every 10 nm, as colour-science's
`colour/characterisation/datasets/colour_checkers/sds.py` carries it (`DATA_BABELCOLOR_AVERAGE`; "BabelColor
ColorChecker data: Copyright (C) 2004-2012 Danny Pascale (www.babelcolor.com); used by permission"). Only the fitted
curve is kept: a base of 0.047, a logistic rise of 0.6 at 513 nm, 13.1 nm wide (a surface's `rise`, `edge_nm`,
`edge_width_nm`, as a transmitting medium's), and a band centred at 740 nm, 175 nm to its 1/e, peaking at 0.151; it is
within 0.011 of every measured value, held to them within 0.015 (the gate test, `test_marks.cpp`, which quotes the 36
values). Past 730 nm the curve runs on (0.81 at 780). A floor-marking tape's own spectrum was not found; the chart's
yellow is a measured yellow pigment's. Its long-wave emissivity is 0.95, an opaque plastic's (Fluke's table).

## A black card (Stage 945)
`data/optics/media.json`, `surfaces.black_card`, a card painted matte black: **0.047, flat** across 380 to 780 nm.
Marshall, J. L., Williams, P., Rheault, J.-P., Prochaska, T., Allen, R. D. and DePoy, D. L., "Characterization of the
Reflectivity of Various Black Materials" (arXiv 1407.8265; Proc. SPIE 9147, 2014): total (diffuse and specular)
reflectance measured with a Hitachi U-4100 and an integrating sphere against a 5 % standard. Fig. 4's flat black
enamels (Valspar's and Rust-Oleum's) read 4.5 to 5 % from 400 to 700 nm, about 3 % of it specular (Fig. 6), so it is
taken as diffuse. Read from the figure, to about 0.3 of a percent (no table is given). The same figure's black
construction paper is 7 to 11 % and climbs past 600 nm to 60 % at 750 nm: the paint's flat curve is taken, as a
black card that reads black.
Its long-wave emissivity is 0.93, a paint's (Fluke's table, as the bench's plate).
**The listener's two ears** (Stage 948; Stage 1102, a head between them): two ears `head_m` 0.175 m apart, the
diameter of Brown and Duda's sphere (radius 8.75 cm; Stage 948 had 0.15 m, the ears' openings across a head), at the cursor's place across the bench and its height, `ears_m` in front of the
bench's placed layer. Each source is heard by each ear at its own distance (pressure as `listener_m` over it: the
levels were made at 0.5 m), delayed by its distance over the speed of sound; (Stage 1102) its path round the sphere where the head hides the
source from the ear, along the tangent from the source and the arc beyond it, sqrt(D^2 - a^2) + a (phi - arccos(a / D))
for a source D from the head's middle at angle phi from the ear's axis (R. S. Woodworth, *Experimental Psychology*, Holt,
1938, as Brown and Duda give it: far off a / c (theta + sin theta)); with the shelves below, a low roar's lag
between the ears comes near Kuhn's low-frequency limit for a sphere, 3 a / c sin theta (G. F. Kuhn, J. Acoust. Soc. Am.
62 (1), 157–167, 1977): 37 samples at 48 kHz for a roar 2 m to one side, against Woodworth's 31.5 and Kuhn's 36.7.
The far ear is shadowed by the sphere, its angle theta at the head's middle:
C. P. Brown and R. O. Duda, *A structural model for binaural sound synthesis*, IEEE Transactions on Speech and Audio
Processing 6 (5), 476–488, 1998: a one-pole, one-zero shelf (1 + alpha tau s) / (1 + tau s), tau = a / 2c, alpha(theta) =
(1 + alpha_min / 2) + (1 - alpha_min / 2) cos(pi theta / theta_min), alpha_min 0.1 and theta_min 150 degrees (theirs).
`ears_m` 2 m is the inbox's (q616, provisional: the user picks it by ear from samples at 1, 2, 3 and 4.5 m). A room's
middle: Building Bulletin 80 (*Science Accommodation in Secondary Schools*, DfES) gives a laboratory for 30 pupils 83 to
91 m2 (as quoted by the ASE's *Laboratory Design for Health and Safety* and the RSC), some 9.5 m across were it square,
so its middle some 4.5 m from a bench at its wall; no source of a room's depth was found. The room's reverberation:
Schroeder's four parallel combs and two all-passes a channel, each comb falling 60 dB in `reverb_s` 0.6 s, the most
ANSI/ASA S12.60-2010 Part 1 allows a core learning space under 283 m3 (a teaching laboratory's own was not found);
`reverb_wet` 0.12 of the ears' sound sent into it is by ear.

## A spirit lamp's heating, measured (Stage 1096)

No number of `data/` takes these; a gate holds the lab to them. A spirit burner under a conical flask of 100 mL of water
burns 0.56 g of ethanol for +20 K (The Open University, OpenSTEM Africa, *Calorimetry: combustion of alcohols*, 2019,
Appendix 2, means of five trials, CC BY-SA 4.0): 56 % of the lower heat into the water. Held, at the lesson's own water,
rise and vessel, to 0.6 to 1.6 times it, limits set before the change, by `measured: a spirit lamp under 100 g of water in
a conical flask`. Every source and the comparison: `docs/TDD_1096_SPIRIT_HEAT_BY_ITS_PLUME.md`.
**A vessel's knock as it is set down** (Stage 980): M. A. Koss and R. J. Alfredson, "Transient sound radiated by
spheres undergoing an elastic collision", J. Sound Vib. 27 (1), 59-75 (1973), and A. Akay, "A review of impact
noise", J. Acoust. Soc. Am. 64 (4), 977-987 (1978): a rigid sphere of radius a stopped radiates its acceleration noise,
a dipole whose far field is p = rho0 a^3 cos(theta) U''(t) / (2 r c) (measured against spheres' collisions there). A
vessel as a sphere of its nominal volume, set down from 1 cm (0.443 m/s), stopped by a half sine of force over its
contact (0.5 ms on wood, Stage 745): U'' half a cosine's cycle, its peak pi^2 v / (2 tau^2); cos(theta) every
direction's rms (1/sqrt 3); the contact no shorter than 2a/c, past which (ka over 1) a sphere's radiation no longer
grows as the law's. An empty 250 mL beaker (a 3.9 cm sphere) 1.06 Pa at 0.5 m. Its ring after it: four CC0 recordings
of glass set down on a table (Freesound 218333, 71236, 133893, 382647; analysis only, never shipped), their clean
(unclipped) events' ring 10 to 40 ms after the onset -7 to -23 dB under the onset's peak, -13 the median.
**A grain's tick on glass** (Stage 965): L. Cremer, M. Heckl and B. A. T. Petersson, *Structure-Borne Sound* (3rd ed.,
Springer 2005), the sound a point force radiates from an infinite thin plate under its coincidence frequency: power
rho0 F^2 / (2 pi c m''^2), independent of frequency, so the pressure follows the force, p = rho0 F / (2 pi r m'') (one
side). A grain's blow of momentum J, its contact (Hertz) a few microseconds, so in the hearing's band an impulse of
area rho0 J / (2 pi r m''); m'' the glass's density (2230 kg/m3, already here) times its floor's thickness (the view's
`floor_mm`). Coincidence for 2 mm borosilicate glass some 5.8 kHz: above it a plate radiates more, left out (the tick a
little quiet in its top octaves). No new number. (Stage 978) `ears_m` is at the experiment's opening view; zoomed from it, the ears stand at `ears_m` times the opening
zoom over the zoom, as a camera of a fixed angle stands to show what is shown, between `near_m` 0.5 m (a face over the
bench) and `far_m` 4 m: design numbers, the inbox's q670 A and request 672.

## Nickel sulfate's water (Stage 1196)

NiSO₄·6H₂O loses its water in three steps, 6 → 4 → 1 → 0, as copper sulfate's. **The rates are an estimate, not a measured rate** (inbox q1120, q1121): no source
that could be read gives a whole rate for one sample. Tests: `native/tests/test_nickel_dries.cpp`; `docs/TDD_1196_HYDRATES_LOSE_WATER.md`.

- **Heats**: NBS 1982 (Wagman et al.), p. 2-167, read on the scanned page: NiSO₄·4H₂O(cr) −2104.1 kJ/mol, NiSO₄(cr) −872.91. The anhydrous salt's Cp 99.08 (Weller 1965)
  and S° 101.3 J/(mol K) (Stuve, Ferrante and Ko 1978) as Archer 1999 (JPCRD 28, 1485), section 12, gives them, in place of NBS's 138 (of 1863) and 92 (an estimate).
- **The tetrahydrate's entropy**, 207.6 J/(mol K), **calibrated** to the steam over it and the hexahydrate, log₁₀(p/Torr) = 9.34 − 2478 K/T, 313.15 to 327.15 K
  (Köhler and Zäske 1964, as Archer's section 15 gives it).
- **The monohydrate's heat is an estimate**: −1188.9 kJ/mol, the anhydrous salt's and the mean of what the first water adds in magnesium's (−317.2), zinc's (−321.69), copper's (−314.47),
  manganese's (−311.25) and iron(II)'s (−315.29) sulfate, all NBS 1982 (pp. 2-139 to 2-263, read on the scanned pages): a standard deviation of 4 kJ/mol. Its entropy 134.6 likewise (Mg 34.8,
  Zn 28.0, Cu 37); its Cp by copper's first water, 34; the tetrahydrate's Cp, 250, between its neighbours'.
- **Densities**: the monohydrate 3.357 g/cm³, the synthetic crystal's cell (Handbook of Mineralogy, dwornikite); the anhydrous salt 4.01, Dimaras 1957's cell (COD 2310561); the
  tetrahydrate 2.35 **estimated**, its molar volume between its neighbours'.
- **Where each step peaks** (measured): DTG of powder at 5 °C/min, 134, 178 and 345 °C (Nandi, Deshpande and Kher 1979, as Manomenova, Rudneva and Voloshin 2016,
  Russ. Chem. Rev. 85, 585, give it; they note that its atmosphere is not stated). Each prefactor is the first-order peak condition's.
- **The energies**: the first 15 ± 2 kcal/mol (62.76 kJ/mol), of powder in vacuum at 35 to 50 °C (Thomas and Renshaw 1969, in the same review), measured there for the loss of
  five waters. The others 117.0 and 179.0 kJ/mol, Tomaszewicz and Kotfica 2004, seen only as Hayat's thesis (PUC-Rio 2025, p. 66) quotes them, for "the respective stages": that these are
  the dehydrations in order is **an assumption**. Near its peak a rate hardly depends on its energy; at room temperature it does.
- **No independent check**: Hayat's own run contradicts itself (its curve loses 48 % of the mass by 190 °C, its table 35.7 % by 300; all the water is 41.1 %) and is not used.
- **To replace when read**: Nandi 1979 (Thermochim. Acta 32, 143), Tomaszewicz and Kotfica 2004 (J. Therm. Anal. Calorim. 77, 25).
- **Not modelled**: the solids taking water up from moist air; the dihydrate Koga and Tanaka 1994 (J. Phys. Chem. 98, 10521) found between the tetrahydrate and the monohydrate; the crystal wetting its own
  surface as it dries; the oxide and sulfur trioxide it gives from some 700 °C.

## Names of lights (Stage 1152)
GAME_SPEC §13.18. Read 2026-12-24. `data/light_names.json`; `lab::light_name`.
K. L. Kelly, *Color designations for lights*, J. Res. NBS 31, 271 (1943), RP1565 (a US government work), from
`https://nvlpubs.nist.gov/nistpubs/jres/31/jresv31n5p271_A1b.pdf`, **read** (8 pages). p. 272: 19 hue names and three of
reduced saturation for self-luminous sources, no lightness modifiers, "intended to apply to a fairly wide range of
intensities"; brown and olive "not appropriate for self-luminous sources". p. 273: the areas are of the ICI (CIE 1931)
chromaticity diagram, their constant-hue boundaries through illuminant C, a middle around it unnamed. p. 274, figure 1:
the areas. p. 275, Table 1, "Proposed system": each hue's dominant (or complementary) wavelength at the centre of its
range.
**Read from a figure (measured).** The boundaries, the middle and the pinks' area are read from figure 1 on the scan
rendered at six times its size, to about 0.005 in x and y; the paper gives no coordinates. **The game's choice**: the
middle, which he leaves unnamed, the game calls white.
**Held to the source's own numbers** (`measured: a light of each of Kelly's dominant wavelengths is named its hue (Stage
1152)`): Table 1's nineteen centre wavelengths, each as a light of that wavelength (its complement's mixture for the
purples).

## What a gas does to the person at the bench (Stage 1220)

GAME_SPEC §13.24. Read 2026-12-24. `data/breath.json`; `lab::breath`.

NIOSH, *Pocket Guide to Chemical Hazards* (a US government work; each page reviewed 30 October 2019), **read** at
`https://www.cdc.gov/niosh/npg/` for the four gases the lab makes that NIOSH gives limits for. Each page prints its
"NIOSH REL" and "IDLH" lines, copied here as printed:

| Gas | CAS | NIOSH REL | IDLH | Page |
|---|---|---|---|---|
| Ammonia | 7664-41-7 | `TWA 25 ppm (18 mg/m3) ST 35 ppm (27 mg/m3)` | `300 ppm` | `npgd0028.html` |
| Chlorine | 7782-50-5 | `C 0.5 ppm (1.45 mg/m3) [15-minute]` | `10 ppm` | `npgd0115.html` |
| Sulfur dioxide | 7446-09-5 | `TWA 2 ppm (5 mg/m3) ST 5 ppm (13 mg/m3)` | `100 ppm` | `npgd0575.html` |
| Bromine | 7726-95-6 | `TWA 0.1 ppm (0.7 mg/m3) ST 0.3 ppm (2 mg/m3)` | `3 ppm` | `npgd0064.html` |

The REL's long-term value (TWA) is `rel_ppm` and its short-term value (ST) `stel_ppm`. **The game's choice**: chlorine
is given a fifteen-minute ceiling and no mean of its own, so that ceiling stands as both its limits, which is what a
ceiling says: it is never to be passed. The IDLH is `idlh_ppm`.

**Gases without limits here harm nothing**, and are said so on the bench. The lab's other gases (the burner's exhaust,
carbon dioxide, the room's own air) wait for the room's ventilation (the fume hood's stage): a room that never changes
its air would fail a long burn that a real room clears.

**Held to the source's own numbers** (`measured: NIOSH's limits for the gases the lab makes, as its Pocket Guide prints
them (Stage 1220)`): each gas's three values, and that a ceiling's gas has one value for both limits.

**The lungs' bar** (`dose`) is the game's own law, no source: over a gas's short-term limit the bar falls by how far
over it is as a share of the way to the IDLH, so air at the IDLH empties it in `empty_s` (30 s); under the long-term
limit it fills again over `recover_s` (600 s); between them it stands. Gases add, as a mixture's exposures do (the
additive rule). `warn_share` and `danger_share` are where the bench says so.

## What a hot thing does to the hands (Stage 1551)

GAME_SPEC §13.24. Read 2026-12-27. `data/burn.json`; `lab::burn`.

**CENELEC Guide 29**, *Temperatures of hot surfaces likely to be touched*, Edition 1 / April 2007, **read** at
`https://boss.cenelec.eu/media/Guides/CLC/29_cenelecguide29.pdf`. It says of itself that the data in its Annex A "is
based on measurement methods described in EN ISO 13732-1:2006" -- the standard itself is paywalled, and this guide is
the free document that carries its numbers. Most of its pages are scanned images; the tables below were read from the
text layers that are not.

Its **Table A.1**, "Burn threshold for longer contact times" -- the surface temperature of the thing touched at which
a burn begins, copied as printed:

| Material | 1 min | 10 min | 8 h and longer |
|---|---|---|---|
| Uncoated metal | 51 °C | 48 °C | 43 °C |
| Coated metal | 51 °C | 48 °C | 43 °C |
| Ceramics, glass and stone materials | 56 °C | 48 °C | 43 °C |
| Plastics | 60 °C | 48 °C | 43 °C |
| Wood | 60 °C | 48 °C | 43 °C |

with its own note that "Interpolation shall be made for contact periods between the values given in the table", which
`burn::threshold_celsius` does. Its **Annex C**, "Thermal properties of selected materials", gives conductivity,
specific thermal capacity and density, of which this lab takes four rows: `Skin (avg.)` 0,55 W/(m·K), 4,6 kJ/(kg·K),
0,9 Mg/m³; `glass Pyrex` 1,13, 0,838, 2,25 (lab glassware is borosilicate); `steel` 45,3, 0,461, 7,8; and
`Plastics (avg.)` 0,25, 1,55, 1,2. Its **§3.3** defines thermal inertia as the product of those three, which is the
square of the effusivity a contact temperature weighs by, and its **§4.5** places a material it does not name into one
of its four groups by that inertia -- which is why this lab keeps steel's and plastic's numbers although only glass is
wired to a hand. Its **§3.11** defines the skin temperature as the temperature 80 µm below the skin's surface.

**The hand's own temperature**, 29,1 °C: a prospective study of about 6000 hand readings gives the middle fingers a
mean of 29,1 ± 0,6 °C and the toes 27,8 ± 0,7 °C, with posture moving fingers over about 27 to 31 °C. The trunk's
33,5-36,9 °C is the figure usually quoted for "skin", and is **not** the one taken here: the damage law is steep, and
the trunk's temperature would burn a hand some four times faster than the hand's own does.

**The damage law**: Henriques and Moritz, *Studies of thermal injury*, Am J Pathol 1947 -- the Arrhenius damage
integral `omega = integral exp(ln_a - Ea/RT) dt` over the skin's temperature in kelvin, with `ln_a` 226,78 the natural
log of the 3,1e98 s⁻¹ frequency factor and `Ea/R` 75000 K (so `Ea` ≈ 6,24e5 J/mol). Henriques set omega 1 at complete
necrosis of the basal epidermal layer and 0,53 at reversible epidermal injury.

**Held to the source's own numbers** (`burn: held to CENELEC Guide 29's own burn thresholds (Stage 1551)`): Table A.1's
glass row at each of its three contact periods and the interpolation between them, and that at every group's own
threshold the damage this law computes is real but well short of half a bar -- a burn's onset being far from necrosis.

**What this law does not reproduce.** It gets the guide's material ORDERING right, and for the right reason: at one
surface temperature of 60 °C it puts the skin at 56,7 °C against steel, 44,3 °C against glass and 38,7 °C against
plastic, which is why metal's threshold is the lowest and wood's the highest. It does **not** get their calibration
right: the damage at each group's own 1 min threshold spans a factor of about 1700 (0,115 for metal, 1,05e-3 for
glass, 6,7e-5 for plastic), so if those thresholds all mark one severity, this law disagrees that they do. Two causes
are known and neither is mended: the guide's skin temperature is measured 80 µm down, cooler than the contact
temperature used here, and its thresholds under one minute are **drawings** (Figures A.2 to A.6) rather than numbers,
so nothing holds this law at the ten-second contact a carry actually lasts -- the very range puzzle 2a turns on.

## What a held vessel asks of the person (Stage 1708)

GAME_SPEC §13.24. Read 2026-12-28. `data/burn.json` ("corrosive", "guards"); `lab::burn::corrosive`, `lab::burn::guards`.

**UN GHS**, *Globally Harmonized System of Classification and Labelling of Chemicals*, Tenth revised edition
(ST/SG/AC.10/30/Rev.10), **read** from the UN Digital Library's copy,
`https://digitallibrary.un.org/record/4030607/files/1391662_EN.pdf` (UNECE's own page refuses automated fetches), its text layer.

- **3.2.2.5** (and 3.2.3.1.3 for a mixture): "A substance with pH <= 2 or >= 11.5 is therefore considered to cause skin
  corrosion (Category 1) in this tier if it has a significant acid/alkaline reserve or if no data for acid/alkaline
  reserve are available. However, if consideration of acid/alkaline reserve suggests the substance may not be corrosive
  despite the extreme pH value, the result is considered inconclusive within this tier". The lab takes the **pH alone**
  (the lab models no acid/alkaline reserve), so a weakly buffered liquid of extreme pH, which the GHS may class lower, is
  classed corrosive here: the lab reads as the GHS does where no reserve data are available.
- **Annex 3, P280**: "Wear protective gloves/protective clothing/eye protection/face protection/hearing protection/...".
  It names no respiratory protection: that is **P284**, "In case of inadequate ventilation wear respiratory protection".
  The lab has gloves, a lab coat (protective clothing) and goggles (eye protection), and **no face shield and no ear
  defenders**: a corrosive liquid asks the three it has, not the two it has not.

What the lab does with it: a held vessel is hazardous where its wall burns a bare hand (the burn law above, whatever is
worn) or its liquid is corrosive by that pH; heat asks the gloves, a corrosive asks the gloves, coat and goggles; no hold
hazard asks the mask (the air's harm is the room's, not a held vessel's). Gate test: `worn_throughout: puzzle 2a's own
acid is at pH 2 or below on the opened bench, read from the lab (Stage 1708)`.

## Salt flames held to their spectra (Stage 1195)
GAME_SPEC §12.5. Read 2026-12-24 (`docs/TDD_1195_FLAME_COLOURS.md`). `data/flame.json` "bands", "model"; `lab::flame`.
- **Meyerriecks and Kosanke**, "Color values and spectra of the principal emitters in colored flames", J. Pyrotechnics
  18 (2003) 1–22, `https://www.jpyro.co.uk/wp-content/uploads/j18_1_fglk1.pdf` [@meyerriecks2003color], **read in full**
  (Stage 82's source). A propane and air flame of an atomic-absorption burner, about 1900 C; solutions (Table 1: NaOH,
  KNO₃ 0.10 M; Sr(NO₃)₂, Ca(NO₃)₂ 0.20 M; Ba(OH)₂ 0.10 M; CuCl₂) and the chlorides milled into perchloroethylene;
  an Ocean Optics CHEM2000, 1.5 nm, its intensity calibrated on a tungsten-halogen lamp; each emitter's spectrum
  isolated (the blank taken off, the others fitted away), each normalised to its own strongest peak (p. 6: "can be
  compared within the same spectrum, but not between different spectra"). **Table 2** (measured): the monochlorides'
  bands, CaCl 581–635 nm, SrCl 624–700 nm, BaCl 507–532 nm (`bands`). **Table 3** (measured, the references): each
  emitter's CIE 1931 x, y: Na (0.576, 0.423); K both pairs (0.676, 0.238); CaOH (0.630, 0.369), CaCl (0.661, 0.338);
  SrOH (0.679, 0.321), SrCl (0.720, 0.280); BaOH (0.066, 0.606, "approximated"), BaCl (0.094, 0.811); CuOH (0.290,
  0.666); CuCl (0.156, 0.073). No lithium; no whole flame's colour; atomic Ca, Sr and Ba isolated but never set against
  their molecules' bands. Their appendix's own column, potassium: 766 nm 100, 770 nm 78 (read from text whose columns
  were rebuilt; fairly sure).
- **A molecule's bands read as its spectrum** (calibrated, `band_edge_nm` 4, `band_gap_nm` 60): Table 2's peaks
  straight between neighbours within 60 nm, to nought 4 nm past a lone one. So read, Table 2 gives Table 3's colours
  within 0.02 in u'v' (CaOH 0.023, known wrong); drawn as Stage 82's 4 nm Gaussians at the peaks it gave CaOH 0.075 and
  CuOH 0.044 off. Gate: `measured: each molecule's bands, read as its spectrum at its peaks, have the colour Meyerriecks
  and Kosanke measured of it (Stage 1195)`.
- **Lines taken back** (measured, `taken_back`, Stage 498's `let_out` made general; Stage 1222: its fit is gone, the
  depth is a photometer's feed through the bore, "A salt flame's brightness (Stage 1222)"): a line's light leaving the flame is
  its thin light times W(τ)/τ, a Doppler line's curve of growth; τ at its centre in proportion to the atoms in the flame,
  g_k A_ki λ³ exp(−hc E_i/kT) √(M/T) over the ground level's g; its one scale set so that potassium's two pairs
  together are Table 3's (0.676, 0.238) with a loop's drop of 0.1 M in the flame (τ of 766.5 nm about 11). It then
  gives 766.5 against 769.9 nm 1.14 (thin 2; their appendix 1.28), and at a drop: Na's D lines 0.33 of their thin light,
  Li 670.8 0.41, Ca 422.7 0.16, Sr 460.7 0.10, Ba 553.5 0.08 (against sodium's: Li ×1.06, Ca ×0.40, Sr ×0.33, Ba ×0.47).
  Masses: CIAAW's abridged atomic weights [@prohaska2022weights]. Gate: `measured: potassium's lines, each taken back by
  its own atoms, have the colour of both its pairs and its red doublet near Meyerriecks and Kosanke's 100 : 78 (Stage 1195)`.
- **A chloride's bands beside its hydroxide's** (`chloride`): copper's measured share (Stage 498: its 436 nm band's peak
  a quarter of the hydroxide's 546 nm one at 8 µmol of chloride), now as peaks, so its light 0.105 of the hydroxide's
  there (it was 0.457 with every band one width); calcium's, strontium's and barium's chlorides **taken as copper's**
  (none printed). A chloride salt's reference is the segment between its hydroxide's colour and its chloride's, so this
  share moves no gate.
- **The plain flame** (measured, a figure): Ito, Ihara, Tatsuta and Fujita, JSME Int. J. Ser. II 35, 287 (1992),
  doi:10.1299/jsmeb1988.35.2_287 [@ito1992flame], **read** (a scan): a propane and air premixed flame's inner cone,
  measured with a spectrometer and a Minolta CS-100; Fig. 2 read at about (0.205, 0.32) at an air ratio of 0.7 and
  (0.20, 0.22) at 1.0, within some 0.01.
- **Photographs** (not a gate): Wikimedia Commons' flame tests measured by the inbox
  (`~/Library/Caches/chem-game-v2/evidence/flame-colours-2026-12-24/photo_stats.json`, each with its licence): cameras'
  sRGB, uncalibrated and clipped; they scatter more than any limit here (barium from blue to yellow), so compared only.

## A salt flame's brightness (Stage 1222)
GAME_SPEC §12.5. Read 2026-12-24 (`docs/TDD_1222_FLAME_SHAPE.md`). `data/flame.json` "model"; `lab::flame`.
- **No factor set by eye**: a line's light where the flame's mantle is thickest is Planck's law at the flame's temperature
  times its equivalent width (a Voigt line's curve of growth), against the room's white (D65 at 100 cd/m²). Stage 82's
  `per_mol` (1.2e8, set to how a flame test looks) is gone. Gate: `brightness: a flame's lines are Planck's law at its
  temperature times each line's equivalent width, against the room's white (Stage 1222)`.
- **The depth from the flame as it is fed** (request 1217, the user's (1)): the feed below, all free and neutral at the
  burner's 2200 K, through the bench burner's 13 mm bore: 3.5e14 atoms/cm² for a loop's drop of 0.1 M. Stage 1195's
  depth, fitted to potassium's measured colour (1.3e12, 0.0037 of it), is gone: no salt's colour sets a scale.
- **Voigt wings** (measured, `damping`): van Trigt, Hollander and Alkemade, "Determination of the a'-parameter of
  resonance lines in flames", JQSRT 5 (1965) 813–833 [@vantrigt1965damping], **read** (the scanned full text, Utrecht's
  repository): a' = √ln2 times the Lorentz over the Doppler full widths (the standard a). Table 2, p. 827: sodium 0.41
  ± 0.02 (air-acetylene, 2389 K; 0.38 in CO-air at 2200 K), potassium 0.78 ± 0.04 and lithium 0.29 ± 0.02 (CO-air,
  1964 K); a' as T to the −1.1 to −1.3 (p. 829; −1.2 taken). Every line of an element takes its resonance line's;
  calcium, strontium, barium and copper take sodium's (none measured; `data/simplifications.json`). Hofmann and Kohn's
  and Behmenburg's cross sections (quoted in their Table 3) are about twice theirs: an open factor of 2.
- **A loop's drop** (measured, `drop_ml` 0.01): a calibrated loop delivers 0.01 mL (Albers and Fletcher, J. Clin.
  Microbiol. 18 (1983) 40–42 [@albers1983loop], the abstract). Stage 82's 0.02 mL was set by eye.
- **A photometer's feed** (measured, `feed`): Jenway's PFP7 manual, p. 7 [@jenway2011pfp7] (the full text, its copy of
  2011-10-05): sample uptake 2 to 6 mL/min (4 taken), air 6 L/min; Harvey, Analytical Chemistry 2.1, §10.4
  [@harvey2016analytical]: as much as 95 % of a nebulised solution never reaches the flame (0.05 taken). Gate:
  `measured: a loop carries 10 uL of its solution; a line's depth is a photometer's feed through the bench burner's
  bore, its damping van Trigt's (Stage 1222)`.
- **Estimated**: what the flame holds of a loop's metal fades with `fade_s`, a 1/e time of 3 s, set to how long a flame test is seen; since Stage 1575 it stands for the flame's carrying the vapour and its light away, not for the loop's feed, and the vapour's real stay is some two orders shorter. No measurement found
  (`data/simplifications.json` `flame_loop_feed`). The plain flame's own brightness stays calibrated: no absolute
  luminance of a Bunsen flame was found (leads: DTIC AD0707720; Kathrotia et al., Appl. Phys. B 2012).

## A dipped loop's salt (Stage 1575)
GAME_SPEC §13 (flame_test). Read 2026-12-27 (`docs/TDD_1575_SALT_DIP.md`). `data/flame.json` "model" "loop"; `lab::flame`
(`loop_after`, `salt_vapour_pa`, `salt_leaves_mol_m2_s`).
- **Each salt's vapour pressure**: NIST-JANAF (Chase 1998; janaf.nist.gov, each table read 2026-12-27), its chloride's
  monomer gas over its condensed salt (cr,l): log10 p (bar) = log Kf(g) − log Kf(cr,l), at 1000, 1200 and 1400 K
  (`log_kf`, the tables named in `janaf`). Between and past the rows, Clausius and Clapeyron's law (log p straight in
  1/T). Through the first and last rows alone it misses the middle by 0.02 to 0.14 decades (barium chloride's two
  transitions, 1198 and 1235 K, between them), so every row is kept.

| salt | tables (gas, cr,l) | log10 p at 1000 K | 1200 K | 1400 K | heat of vaporisation, 1000–1400 K (kJ/mol) |
|---|---|---|---|---|---|
| NaCl | Cl-056, Cl-055 | −4.212 | −2.499 | −1.386 | 189 |
| KCl | Cl-039, Cl-038 | −3.880 | −2.268 | −1.203 | 179 |
| LiCl | Cl-044, Cl-043 | −3.683 | −2.152 | −1.089 | 174 |
| CaCl2 | Ca-012, Ca-011 | −7.658 | −5.155 | −3.463 | 281 |
| SrCl2 | Cl-122, Cl-121 | −8.690 | −5.911 | −4.069 | 310 |
| BaCl2 | Ba-016, Ba-015 | −8.810 | −5.855 | −3.985 | 323 |
| CuCl | Cl-012, Cl-011 | −4.927 | −3.199 | −2.001 | 196 |

  Gate: `measured: each salt's vapour pressure over the loop is NIST-JANAF's at the tables' own temperatures, its
  chloride's over its condensed salt, rising with temperature between them (Stage 1575)` (each row to 1e-9; Hertz and
  Knudsen's flux by hand; a metal with no table, sodium chloride's).
- **How fast it leaves**: Hertz and Knudsen's free evaporation at the surface, p / √(2π M R T) mol/m² s (M, the formula's, from CIAAW's
  weights), in series with the film's diffusion below (the film is the slower), from a crust over the loop's wire (π² × wire × loop, 19.7 mm²) until it is spent. Declared:
  `data/simplifications.json` `flame_loop_evaporation` (every metal as its chloride; the dimers left out).
- **The film** (Stage 1575): into a flame's gas the salt does not leave in a vacuum's way: its vapour diffuses across the
  wire's boundary layer. Resistances add: 1/J = 1/J_kinetic + 1/J_film, J_film = Sh D / d times the vapour's concentration
  at the wire (p / R T). Sh: Churchill and Bernstein's cylinder across the stream and Churchill and Chu's free one (the
  loop's heat as the safety burner's, Stage 608) with the Schmidt number nu / D for the Prandtl. D: Fuller, Schettler and
  Giddings's law as estimators.json/fuller has it (Stage 519: its constants 0.00143, 1.75, air 19.7 and 28.96, read from
  the same source, CC BY), at the film's temperature and one atmosphere, the burnt gas taken as air. Declared: every salt's
  vapour at chlorine's diffusion volume, 38.4 (`design`: no volume for a metal halide's vapour; D moves some 15 % over
  20 to 70), `flame_loop_film`. Gate: `measured: a dipped loop's salt crosses its film at Fuller's diffusivity and a
  cylinder's Sherwood number, in series with Hertz and Knudsen's evaporation (Stage 1575)`.
- **Its radiation** (Stage 1575): the hot wire gives heat to the room, emissivity(T) sigma A (T^4 - T_room^4), A the wire's
  surface, T_room the room's reservoir temperature: platinum's total emissivity from Foote, Bull. Bur. Standards 11 (1915) 607-612, Table 1
  [@foote1915emissivity] (0.030 at 0 C to 0.175 at 1700 C, in 100 C steps, +-0.01 by the paper's own account; read
  2026-12-27 from NIST's scan), straight between its rows. It was the term `flame_loop_wire` declared left out. Gate:
  `measured: a hot platinum wire radiates Foote's total emissivity, slowing its heating (Stage 1575)`.
- **The loop**: Albers and Fletcher's calibrated 4 mm loop (the one model/drop_ml's 10 µL is from), of platinum wire 0.5 mm
  thick: the diameter an estimate (`design`): neither Wikipedia's Flame test nor its Inoculation loop gives a wire's
  gauge (the supplier pages that loaded, Wikipedia's and Flinn's, state none; Carolina's refused and Sigma-Aldrich's timed out). Platinum at 20 C: 21.452 g/cm³, 132.561 J/(kg K) (Wikipedia, Platinum, citing
  Arblaster 2018): 7.0 mJ/K for the loop's length of wire. Gate: `measured: a dipped loop is a calibrated 4 mm loop of
  platinum wire, its heat capacity platinum's 21.452 g/cm3 and 132.561 J/(kg K) at 20 C over the loop's length of its
  0.5 mm wire (Stage 1575)`. Declared: `flame_loop_wire` (its radiation is Foote's, below; the gas's properties past 1000 K air's
  at 1000 K).
- **Its heat and its drop's drying**: no number of its own. The burnt gas's temperature and speed are the Bunsen's
  (`flame::burnt`, Stage 514), its coefficient the safety thermocouple's (Churchill and Bernstein's cylinder in a
  stream with Churchill and Chu's free convection, Stage 608): through the wire, and wet, the drop's film across the loop
  too. The drop's water warms and boils at the species table's own boiling point (`bubbles::boiling_point`), its heat
  of boiling the table's water and steam (ΔfH and Cp: 40.9 kJ/mol at 373 K).

## Bezold-Bruecke (Stage 1275)

GAME_SPEC §12.5 "A light past the display's white". Read 2026-12-24 (`docs/TDD_1275_FLAME_EDGES.md`). `data/display.json`;
the per-pixel source's `bezold_bruecke`, `shoulder` (`lab::optics_display_light`).

- **Bezold-Bruecke** (measured, `bezold_bruecke`): Purdy, "Spectral hue as a function of intensity", Am. J. Psychol. 43
  (1931) 541–559 [@purdy1931bezold], not read: his shifts for a tenfold rise, 100 to 1000 trolands, as Iwai, Oikawa and
  Motokawa replot them, "Hue shift with intensity (Bezold-Bruecke phenomenon) as studied by the 'zeta-method'", Tohoku
  J. Exp. Med. 74 (1961) 76–87 [@iwai1961bezold], **read** (J-STAGE's scan): Fig. 6, p. 85, read by eye to about 1 nm
  (590 nm −6.5; 550 nm and 630 to 650 nm scattered); invariant 474, 506 and 571 nm (p. 86). Applied across Purdy's
  own range only, 100 to 1000 trolands (held past it), between the light's retinal illuminance and the display's of it.
  Gate: `display: Bezold-Bruecke: a spectral light is moved by Purdy's shifts across 100 to 1000 trolands, ...`.
  Boynton and Gordon 1965 (JOSA 55, 78) only by its abstract.
- **The pupil**: Watson and Yellott, "A unified formula for light-adapted pupil size", J. Vis. 12(10):12 (2012)
  [@watson2012pupil], not read itself (its page refused): its formula as the CVD package for R implements it (Stanley
  and Davies' 7.75 − 5.75 (F/846)^0.41 / ((F/846)^0.41 + 2) at F = L a, both eyes; the age term (y − 28.58)(0.02132 −
  0.009562 D)). A field of 3600 deg², an eye of 25 (`data/simplifications.json` `display_bezold_bruecke`). Gate:
  `display: the pupil is Watson and Yellott's unified formula's, open to the room's white (Stage 1275)`.
- **The shoulder** (design): the form of Report ITU-R BT.2446-1 (2021) Method C [@itu2021bt2446], **read** (§6.1, eqs
  5–8): linear to a knee, then k2 ln(Y/Y_ip − k3) + k4, continuous in slope; on a pixel's brightest channel (not its
  luminance, as Method C's: so its hue and chroma are kept, Stage 82's way). The room's white at 95 % of the signal, where
  Report ITU-R BT.2408-9 (2026) §7.7 [@itu2026bt2408] (**read**) says down-mappers increasingly put reference white; 1000
  room whites at the display's white (`peak`). Gate: `display: the shoulder: below its knee a light as it is, ...`.
- **The eye's glare** (the reference, not drawn): CIE 135/1999's total glare equation [@cie1999glare] (eq. 8), not read
  itself: quoted in full in van den Berg, Franssen, Kruijt and Coppens, "History of ocular straylight measurement: A
  review", Z. Med. Phys. 23 (2013) 6–20 [@vandenberg2013straylight], **read** (its appendix). Age 25, pigmentation 0.5,
  the person half a metre from the bench (`data/simplifications.json` `display_glare`). Gate: `glare: the eye's veil of a
  small light past the display's white is CIE 135's total glare equation at 0.1 to 2 degrees, within a tenth (Stage
  1275)`.

## Free atoms in a flame (Stage 1296)
GAME_SPEC §12.5. Read 2026-12-25 (`docs/TDD_1296_FLAMES_WALK.md`). `data/flame.json` "model" "free_atoms";
`lab::flame::free_fraction`.
- **Of a metal's atoms in the flame, those free and neutral** (beta) alone emit and take back its lines; the rest are in its
  molecules (MOH, MO, MCl) or ions, whose bands keep their Stage 1195 share. Stage 1222 took every metal's atoms all free.
- **Measured, air-acetylene**: sodium 0.98, potassium 0.85, lithium 0.26: D. J. Halls, Spectrochim. Acta B 32 (1977)
  397–412 [@halls1977atomisation], **the abstract alone** (as a search quotes it); copper completely atomised: de Galan
  and Winefordner, JQSRT 7 (1967) 251–260 [@degalan1967free], **the abstract alone** (copper their flame's reference);
  barium 0.0035: Saturday and Hieftje, Anal. Chem. 52 (1980) 786–792 [@saturday1980free], **its report's abstract**
  (DTIC ADA066153, refused to this machine; as a search quotes it).
- **Measured, helium-oxygen-acetylene (2750 K)**: barium 0.0089 (the same abstract); calcium 0.22 and 0.15 at two
  oxidant-to-fuel ratios, as Verma 2006 (NASA, NTRS 20060046631) [@verma2006free], **read in full**, quotes Saturday and
  Hieftje in his Table 4. Calcium's in air-acetylene: their mean times barium's air-acetylene over its helium-oxygen-
  acetylene (0.393): 0.073. Strontium: none read, taken as calcium's (`data/simplifications.json` `flame_free_atoms`).
- **Not read**: de Galan and Winefordner's table (22 elements), de Galan and Samaey 1970 (27 elements), Alkemade et al.'s
  Metal Vapours in Flames (1982): paywalled. The bench's methane flame at 2200 K is taken as air-acetylene's (some 2500
  K): a cooler flame frees fewer of the alkaline earths' atoms (Verma's Table 6, CEA: calcium's beta ten times less at
  2000 K than at 2400 K in methane-oxygen). Gate: `measured: each metal's free-atom fraction is its measured one in an
  air-acetylene flame, an alkaline earth measured only in a hotter flame scaled by barium's two (Stage 1296)`.

## The screen's font (Stage 1240)
GAME_SPEC §13.25. Read 2026-12-24. `data/fonts/` (the font files and `OFL.txt`), `data/font_metrics.json`;
`lab::typeset::width` (`lab/text_metrics.hpp`).
Open Sans, version 3.003 (The Open Sans Project Authors; Monotype's design), the static TTFs `OpenSans-SemiBold.ttf`
and `OpenSans-Bold.ttf` and the licence `OFL.txt` from `https://github.com/googlefonts/opensans` at commit
bd7e37632246368c60fdcbd374dbf9bad11969b6 ("Fix version number to v3.003", 2023-11-16), copied as they are. Under the
SIL Open Font License 1.1: bundled with the game, the licence beside it, the name unchanged. SemiBold is the face Godot
4.7 itself falls back to (`ThemeDB.fallback_font`: "Open Sans SemiBold", "Version 3.003; ttfautohint (v1.8.4)"); its
string widths, measured in Godot at sizes 11 to 36 on six sample lines, are the bundled file's to the pixel.
**Read from the files (measured).** `tools/font_metrics.py` reads each face's `head` (2048 units per em), `hhea`
(ascender 2189, descender 600) and `hmtx` through `cmap` (format 4 or 12): the advance of every character of the game's
blocks the face holds, and its .notdef's (1229: what a character it lacks, the arrows among them, is measured by).
ctest `font_metrics_source` holds the file to the fonts (their SHA-256 too); `font_metrics_source_self_test` proves the
check fires. **Held to the host** (`engines/godot/tests/test_text_widths.gd`): the native widths of sample lines in each
face and size are Godot's `get_string_size` within a pixel, as the host draws them (kerning off).
## The metal chart (Stage 1173)
GAME_SPEC §13.29. Made 2026-12-25. `data/metal_chart.json`; `lab::builtin_metal_chart` (`lab/metal_chart.hpp`).
**Generated from the engine, not fetched.** `chem_tool metal-chart --write` computes each row by the engine's own
speciation (`lab::make_metal_chart`: `chem::equilibrium_open` with the simulation's equilibria, a kilogram of water
holding 0.01 mol of the metal ion and its nitrate at 25 °C, sodium hydroxide or nitric acid added, each edge bisected on
the base). Its numbers are the tables' own, read through the engine: the solubility products, hydrolysis and complex
constants of `data/species.json` and `data/reactions.json`, each with its own entry and source; the file adds none. The
molality (0.01 mol/kg), the temperature (25 °C), the bar's end (pH 14) and the edge's share (0.1 % of the metal in the
solid) are the design's (the user's, inbox question 1089). ctest `metal_chart_drift` and lab_tests (MC1) hold the file to
a fresh making within 0.01 pH; lab_tests hold copper's and aluminium's edges to the lab's live vessels within 0.05 pH.
**No measured precipitation pH** is in `data/`: a row would show one beside it, with its source, where the file gave it;
the engine is never fitted to one.
## The acid chart (Stage 1368)
GAME_SPEC §13.30. Made 2026-12-25. `data/acid_chart.json` and `data/acid_constants.json`; `lab::builtin_acid_chart`,
`lab::builtin_acid_constants` (`lab/acid_chart.hpp`).
**Generated from the engine, not fetched.** `chem_tool acid-chart --write` makes each row from the tables (`lab::make_acid_chart`):
each equilibrium of `data/reactions.json` that moves one hydrogen ion between two dissolved species is a step, the steps
joined by their forms a row; each pKa is the step's standard free energy at 25 °C from `data/species.json` (ΔfH − T S°,
each with its own entry and source) over RT ln 10. The file adds no number of its own but the temperature (25 °C) and
the plot's end (pH 14), the design's (the inbox's answer to question 1384), and the measured pKa it copies from
`data/acid_constants.json`. ctest `acid_chart_drift` and lab_tests (AB1) hold it to a fresh making within 0.01.
**The measured constants** (`data/acid_constants.json`, chem-acid-constants/1): each a step's pKa at 25 °C and no ionic
strength, as its source gives it, the very numbers the tables' own tests already hold the species' free energies to:
PHREEQC v3's minteq.v4.dat (NIST SRD 46's selection; [@nist2026srd46]) for acetic acid (4.757), phosphoric acid
(21.721 − 19.573, 19.573 − 12.375, 12.375), hydrogen chromate (6.51) and EDTA (its cumulative constants' differences);
PHREEQC's pitzer.dat and phreeqc.dat ([@phreeqc2026pitzer]) for hydrogen sulfate (1.988), ammonium (9.252) and carbonic
acid (16.681 − 10.329 = 6.352; 10.329); Goldberg, Kishore and Lennen 2002, Table 7.63 ([@goldberg2002thermodynamic]),
for tartaric acid (3.036, 4.366); Goldberg and Parker 1985, Table 9 ([@goldberg1985thermodynamics]), for sulfurous
acid (ΔG 10.60 and 40.94 kJ/mol over RT ln 10: 1.857, 7.172). Shown beside the engine's, never fitted to; lab_tests hold
each within 0.04 of the engine's (the largest gaps: HPO4 2-'s 12.342 against 12.375, HCrO4-'s 6.477 against 6.51).
**Not in the file**: phthalic acid's (Hamer, Pinching and Acree 1945), the indicators' (Tamura et al. 1996, Shimada and
Hasegawa 2017, Ramette et al. 1962) and Eriochrome Black T's (Lindstrom 1959, at 0.1 ionic strength: 11.50 and 6.91, the
engine's 12.36 and 7.34 at none) are cited only in `data/sources.json`'s free text, not yet in `data/references.json`;
the engine's own constants for the first two were set from them. Hypochlorous and hypobromous acid's come from NBS's free
energies alone; no measured pKa of theirs is read.

## The reactions' names (Stage 1867)

GAME_SPEC §13.24 "Its name". `data/reaction_names.json`; `lab::reaction_name_of` (`lab/reaction_names.hpp`). No number, nothing
fetched: each name is the game's own words, written by hand under the licence of the game's own data (CC BY 4.0); a substance is
called as `data/names.json` calls it. The textbook's word beside it (precipitation, displacement, combustion) is common usage.

## The compendium's labels (Stage 1277)

GAME_SPEC §13.27. Read 2026-12-24. `data/labels.json`; `lab::compendium::labels_of` (`lab/compendium.hpp`). No number:
each label is a rule over facts `data/species.json` already holds with their sources (a species' phase, charge, atoms,
ions and basis), never a label written against a substance; a label whose rule cannot be stated from them is left off.

- **acid, base**: the Gold Book's *Brønsted acid* (a hydron donor, doi 10.1351/goldbook.B00744) and *Brønsted base* (a
  hydron acceptor, 10.1351/goldbook.B00745), found by their *conjugate acid–base pair* in the table: a dissolved species
  is an acid where another (or water, the solvent the bases are written over) has its basis less one or more hydrogen
  ions, a base where another has it with more. A retired formula unit (Stage 63: its ions together, no one entity) is
  labelled by its partners and is no partner itself. IUPAC, *Compendium of Chemical Terminology*, 5th ed., online
  version 5.0.0, 2025, doi 10.1351/goldbook [@iupac2025goldbook]. *ion, cation, anion* (a charge, its sign) and *element*
  (one element, no charge) are the Gold Book's terms.
- **salt, hydroxide, oxide, hydrate** and the collective names **alkali metal, alkaline earth metal, halogen, noble gas**:
  IUPAC, *Nomenclature of Inorganic Chemistry: IUPAC Recommendations 2005* (the Red Book), N. G. Connelly, T. Damhus,
  R. M. Hartshorn, A. T. Hutton (eds.), RSC Publishing, 2005, ISBN 0-85404-438-8 [@connelly2005red]. A salt: a neutral
  compound of the table's own cation and anion particles (no hydrogen ion, no hydroxide), a dissolved one by its ions, a
  solid by its formula less its water of hydration (one or two kinds of cation, one of anion, their charges cancelling);
  a hydroxide the same with hydroxide ions alone; an oxide a binary compound of oxygen and one element other than
  hydrogen; a hydrate a compound written with its water after a centred dot (the Red Book's addition compounds). The
  collective names' elements as IR-3.5 lists them: alkali metals Li, Na, K, Rb, Cs, Fr; alkaline earth metals Be, Mg,
  Ca, Sr, Ba, Ra; halogens F, Cl, Br, I, At; noble gases He, Ne, Ar, Kr, Xe, Rn.
- **Left off**: *metal* (which elements are metals is no fact of the tables; the collective names cover two groups of
  them, not copper or zinc) and *organic* (a C–H bond is a structure's, and only 21 species have one, SMILES: row e's
  structures will let it be stated).

Check: `compendium: the labels' gate: every substance's labels follow from the rules read again from data/species.json,
...` (the formula's rules read again from the file; every substance of a puzzle's or an experiment's bench labelled, but a
listed few) and LB1's self-test `compendium: LB1 fires on a label no rule gives ...`.

## A balloon's rubber (Stage 1429)

GAME_SPEC §13 "A balloon's shape". Read 2026-12-25. `data/balloon.json`; `lab::balloon::solve` (`lab/balloon_solve.hpp`),
run at build time by `chem_balloongen`; `docs/TDD_1429_BALLOON_SHAPES.md`.

- **The rubber's law**: Mangan and Destrade 2015, *Gent models for the inflation of spherical balloons*, Int. J.
  Non-Linear Mech. 68, 52-58, doi 10.1016/j.ijnonlinmec.2014.05.016, read in its open copy (arXiv 2009.08752)
  [@mangan2015gent]. Their eq. 3.2, the Gent-Gent strain energy `W = -c1 Jm ln(1 - (I1 - 3) / Jm) + c2 ln(I2 / 3)`,
  and their Table 1's constants fitted to Merritt and Weinhaus 1978's balloon: c1 = 27.65 kPa, c2 = 3851 Pa,
  Jm = 53.33. Their balloon: Merritt and Weinhaus, *The pressure curve for a rubber balloon*, Am. J. Phys. 46,
  976-977 (1978), doi 10.1119/1.11486 [@merritt1978balloon], rest radius 1.9173 cm; its thickness, 0.5 mm, is Mangan
  and Destrade's assumption, not a measurement.
- **What the gate holds**: Merritt and Weinhaus's own pressures are behind a paywall and were not read. The test (`balloon:
  the simulated rubber is Mangan and Destrade's balloon at its own conditions`) holds the solver, which knows no sphere,
  to the published fit's curve, their eq. 2.14 `P = delta W'(l) / l^2` at the source's radius and thickness: within
  0.1 % at every stretch from 1.02 to 4.6, its hump's top (1927 Pa at a stretch of 1.40) and its trough (1349 Pa at
  3.09) within 0.03 of the stretch and 0.1 % of the pressure. It holds the solver to the fit, not to the balloon.
- **The paper's modulus**: its text gives the Gent-Gent shear modulus as "5.8 kPa"; its own constants give
  `mu = 2 (c1 + c2 / 3)` = 57.9 kPa, ten times that (a slip in the text, the table's constants being the fit). It does
  not matter here: the shape depends on `Jm` and `c2 / c1` alone, and the pressure on the thickness times `c1`, which the
  fit fixes together (a wall 0.5 mm thick and 58 kPa, or some 0.08 mm and latex's 350 kPa, inflate alike).
- **Its rest size and mass**: no source gives one real party balloon's rest size and mass together. The rest radius is
  Merritt and Weinhaus's (`estimated`, a stand-in); the mass the palette's 2 g; the thickness that mass of rubber
  (data/instruments.json's 0.92 g/cm3) over the rest sphere's area, 0.47 mm. The two are not one balloon: declared in
  `data/simplifications.json` (`balloon_rest_pair`). For context only: makers list a 9-inch balloon at 1.2 to 1.6 g, a
  10-inch at 1.5 to 2.2 g and a 12-inch at 2.1 to 3.2 g (none gives its flat size); Bustos et al. 2016 measured a
  balloon's walls 0.115 to 0.184 mm thick (Lat. Am. J. Solids Struct. 13, 2657, doi 10.1590/1679-78252622)
  [@bustos2016latex].

## Latex's index (Stage 1429)

GAME_SPEC §12.3. Read 2026-12-25. `data/optics/media.json` "indices" "latex". Wood and Tilton 1949, *Refractive index of
natural rubber for different wavelengths*, J. Res. Natl. Bur. Stand. 43, 57-64 (RP2004), doi 10.6028/jres.043.005
[@wood1949rubber], Table 6: pale crepe rubber by the prism method at 25 C, n = 1.515345 (C, 656.27 nm), 1.519093 (D,
589.29 nm), 1.522415 (e, 546.07 nm), 1.528536 (F, 486.13 nm), 1.536292 (g, 435.83 nm); its change with temperature,
some -3.7e-4 per K, not used (the room's 20 C moves it by 0.002). The test `balloon: latex's index is Wood and Tilton's`
holds the table to those rows. A balloon's latex is compounded and pigmented; its index is taken as the raw rubber's.

## Structures from PubChem (Stage 1423)

A substance's card and page draw its structure (GAME_SPEC §13.26, `docs/roadmap/COMPENDIUM.md` row e, point 4 as the
user accepted it). A species of `data/species.json` with a `"smiles"` (21 of them) is drawn from it; every other
substance of `data/names.json` made of more than one atom was asked of PubChem (NCBI; its data CC0, the user's yes of
2026-12-24) by its scientific name, through PUG REST (`compound/name/<name>/property/Title,IUPACName,MolecularFormula,
Charge,ConnectivitySMILES/JSON`, then the compound's synonyms), read 2026-12-25 by `tools/structures_fetch.py fetch`
(a generic client name, no more than four requests a second; each answer kept in a new folder of
`~/Library/Caches/chem-game-v2/sources/pubchem_smiles/`). What was read: each compound's cid and its ConnectivitySMILES
(no stereo marks), into `data/structures.json` (176 rows). A row is kept only where PubChem's own formula and
charge are the species' (every species of the substance), the name asked (or PubChem's spelling of it: aluminum,
cesium, an ion's name without "ion") is among the record's synonyms, and the SMILES writes every organic-subset atom
within its valence; the build then reads each SMILES (`native/core/include/chem/smiles.hpp`) and holds its atoms,
hydrogens and charge to the species' formula (ST1). Nothing is rewritten: a record that fails is left out, and its
substance's card shows the formula alone. Not kept in `data/species.json`: a smiles there makes a liquid's Joback
estimates and tells isomers apart, which would move the simulation; here it only draws the picture
(`data/structure_pictures.json`).

Left out by rule, no molecule to draw: an atom alone (a metal, a noble gas, carbon, sulfur, a monatomic ion: its formula
is its picture); silica glass (`glass`), a network solid (an amorphous one): no molecule; polyisoprene (`latex`), a polymer: its formula is the repeating unit, PubChem's record a monomer or none; polystyrene (`polystyrene_foam`), a polymer: its formula is the repeating unit, PubChem's record a monomer or none; mullite (`porcelain`), a mineral of no molecular unit (an aluminosilicate network); polypropylene (`polypropylene`), a polymer: its formula is the repeating unit, PubChem's record a monomer or none; polyethylene (`polyethylene`), a polymer: its formula is the repeating unit, PubChem's record a monomer or none; nylon 6,6 (`nylon_66`), a polymer: its formula is the repeating unit, PubChem's record a monomer or none; poly(methyl methacrylate) (`pmma`), a polymer: its formula is the repeating unit, PubChem's record a monomer or none; poly(ethylene terephthalate) (`pet`), a polymer: its formula is the repeating unit, PubChem's record a monomer or none; haemoglobin (`haemoglobin`), a protein: no SMILES; starch (`starch_aq`), a polysaccharide: its formula is a stand-in unit; starch and iodine complex (`starch_iodine_aq`), a polysaccharide's complex: its formula is a stand-in unit; silicon dioxide (`quartz`), a network solid (quartz): PubChem's O=Si=O is the gas's molecule, not the solid; kaolinite (`kaolinite`), a layered mineral of no molecular unit; sodium chloride with a trace of iron(III) oxide (`pink_rock_salt`), a mixture: its formula is a stand-in.

Left out, PubChem has no compound of the name (56): copper(II) sulfate trihydrate (`copper_sulfate_trihydrate`), hydroxidocopper(II) ion (`copper_hydroxide_ion`), phenolphthalein ion (2-) (`phenolphthalein_dianion`), phenolphthalein ion (1-) (`phenolphthalein_ion`), bromothymol blue ion (2-) (`bromothymol_blue_dianion`), bromothymol blue ion (1-) (`bromothymol_blue_ion`), hydroxidoiron(III) ion (`iron_hydroxo_ion`), hydroxidoaluminium ion (`aluminium_hydroxo_ion`), iron(III) chloride (`iron_iii_chloride_aq`), silver oxide (`silver_oxide`), iron(III) hydroxide (`iron_iii_hydroxide`), amminecopper(II) ion (`copper_ammine_1`), diamminecopper(II) ion (`copper_ammine_2`), triamminecopper(II) ion (`copper_ammine_3`), amminesilver(I) ion (`silver_ammine`), trihydroxidozincate ion (`zinc_trihydroxo`), tetrahydroxidozincate ion (`zinc_tetrahydroxo`), tetrahydroxidoaluminate ion (`aluminium_tetrahydroxo`), thiocyanatoiron(III) ion (`iron_thiocyanate`), dithiocyanatoiron(III) ion (`iron_dithiocyanate`), hydrogen edetate ion (`edta_h1`), dihydrogen edetate ion (`edta_h2`), trihydrogen edetate ion (`edta_h3`), magnesium edetate ion (`magnesium_edta`), copper(II) edetate ion (`copper_edta`), iron(III) edetate ion (`iron_iii_edta`), eriochrome black T ion (3-) (`ebt_ion`), eriochrome black T ion (2-) (`ebt_h1`), eriochrome black T ion (1-) (`ebt_h2`), magnesium eriochrome black T ion (`magnesium_ebt`), calcium eriochrome black T ion (`calcium_ebt`), trihydroxidocuprate(II) ion (`copper_trihydroxo`), tetrahydroxidocuprate(II) ion (`copper_tetrahydroxo`), magnesium nitride (`magnesium_nitride`), copper(II) sulfate hydroxide (`brochantite`), aluminium potassium sulfate trihydrate (`alum_trihydrate`), iron(II) phosphate octahydrate (`iron_ii_phosphate`), iron(II) sulfate tetrahydrate (`iron_ii_sulfate_tetrahydrate`), cobalt(II) sulfate hexahydrate (`cobalt_sulfate_hexahydrate`), calcium chloride tetrahydrate (`calcium_chloride_tetrahydrate`), disodium hydrogen phosphate heptahydrate (`disodium_hydrogen_phosphate_heptahydrate`), hydroxidonickel(II) ion (`nickel_hydroxo_ion`), hydroxidozinc ion (`zinc_hydroxo_ion`), hydroxidocobalt(II) ion (`cobalt_hydroxo_ion`), hydroxidoiron(II) ion (`iron_ii_hydroxo_ion`), hydroxidomanganese(II) ion (`manganese_hydroxo_ion`), hydroxidomagnesium ion (`magnesium_hydroxo_ion`), pentabromide ion (`pentabromide_ion`), chloridolead(II) ion (`lead_chloro`), dichloridolead(II) (`lead_dichloro`), trichloridoplumbate(II) ion (`lead_trichloro`), tetrachloridoplumbate(II) ion (`lead_tetrachloro`), hydroxidolead(II) ion (`lead_hydroxo_ion`), iron(III) oxide (`hematite`), nickel(II) sulfate tetrahydrate (`nickel_sulfate_tetrahydrate`), nickel(II) sulfate monohydrate (`nickel_sulfate_monohydrate`).

Left out, PubChem's record is another formula or charge: copper(II) carbonate hydroxide (`malachite`): PubChem CID 156614043 is CH2Cu2O5-4 (charge -4), not Cu2CO3(OH)2; methyl red ion (`methyl_red_ion`): PubChem CID 10303 is C15H15N3O2 (charge 0), not C15H14N3O2-1; methyl orange ion (`methyl_orange_ion`): PubChem CID 23673835 is C14H14N3NaO3S (charge 0), not C14H14N3O3S-1; methyl orange (`methyl_orange_aq`): PubChem CID 23673835 is C14H14N3NaO3S (charge 0), not C14H15N3O3S; edetate ion (`edta_ion`): PubChem CID 6144 is C10H12N2Na4O8 (charge 0), not C10H12N2O8-4; calcium edetate ion (`calcium_edta`): PubChem CID 56845697 is C10H12Ca2N2O8 (charge 0), not CaC10H12N2O8-2; disodium edetate (`disodium_edta_aq`): PubChem CID 636371 is C10H18N2Na2O10 (charge 0), not Na2C10H14N2O8; crystal violet ion (`crystal_violet_ion`): PubChem CID 11057 is C25H30ClN3 (charge 0), not C25H30N3+1; calcium hydrogen phosphate dihydrate (`calcium_hydrogen_phosphate`): PubChem CID 45051564 is CaH5O5P (charge 0), not CaHPO4.2H2O; disodium hydrogen phosphate dodecahydrate (`disodium_hydrogen_phosphate_dodecahydrate`): PubChem CID 6335832 is H5NaO5P (charge 0), not Na2HPO4.12H2O.

Left out, PubChem draws a salt as a molecule (a metal bonded in a neutral part, "Cl[Fe]Cl", "O=[Mg]"), where the design
draws ionic solids as their ions: iron(II) chloride (`iron_ii_chloride_aq`), zinc chloride (`zinc_chloride_aq`), aluminium chloride (`aluminium_chloride_aq`), cobalt(II) chloride (`cobalt_chloride_aq`), silver chloride (`silver_chloride`), magnesium oxide (`magnesium_oxide`), silver iodide (`silver_iodide`), manganese(II) chloride tetrahydrate (`manganese_chloride_tetrahydrate`), lead(II) chloride (`lead_ii_chloride`), manganese(IV) oxide (`manganese_dioxide`).

Left out, PubChem writes a hypervalent atom outside brackets ("[O-]Cl(=O)(=O)=O"), which the game's SMILES reader
refuses (OpenSMILES gives such an atom no hydrogens; `smiles.hpp` asks for brackets): potassium perchlorate (`potassium_perchlorate`), iodate ion (`iodate_ion`), silver iodate (`silver_iodate`), potassium chlorate (`potassium_chlorate`). Iodic acid (`iodic_acid_aq`, Stage 1594) is not drawn either, and PubChem was not asked for it.

Check: `measured: PubChem's SMILES are its species' structures, each its formula's atoms and charge, a few as PubChem gives them (Stage 1423)`
(every row parsed and held to each of its species' atoms and charge; eight rows written out as PubChem gives them, cid
and SMILES); `python3 -I tools/structures_fetch.py check` holds the whole file to the cached answers where the cache is.
## Calculators' constants (Stage 1432)
GAME_SPEC §13.34. `data/calculators.json`'s `constants`; `lab::calcs::constants` (`lab/calculators.hpp`), the names a
formula may use (R, F, N_A). CODATA 2018: E. Tiesinga, P. J. Mohr, D. B. Newell, B. N. Taylor, "CODATA recommended
values of the fundamental physical constants: 2018", Rev. Mod. Phys. 93, 025010 (2021), doi 10.1103/RevModPhys.93.025010
[@tiesinga2021codata]. Since the SI's revision of 2019 the Avogadro constant N_A = 6.022 140 76 × 10²³ mol⁻¹, the
Boltzmann constant k = 1.380 649 × 10⁻²³ J K⁻¹ and the elementary charge e = 1.602 176 634 × 10⁻¹⁹ C are exact, so
the molar gas constant R = N_A k = 8.314 462 618 15... J mol⁻¹ K⁻¹ and the Faraday constant F = N_A e = 96 485.332 123...
C mol⁻¹ are exact too; the file holds them to 15 figures. The rest of the file is no data: the given calculators'
names, units and formulas (Stage 58's sums, GAME_SPEC §13.1). The units' sizes (`lab/calculators.cpp`) are definitions:
the litre 10⁻³ m³, the standard atmosphere 101 325 Pa, the torr 1/760 of it, the thermochemical calorie 4.184 J, 0 °C
273.15 K.
Check: `calculators: the constants are CODATA 2018's, R and F from the SI's defining constants, ...` holds R and F to
N_A k and N_A e from the defining constants (within 1e-15).
## Iodic acid (Stage 1594)
Iodate, IO3⁻, takes up a hydrogen ion in acid: HIO3(aq) = IO3⁻ + H⁺, a fast balance (`iodic_acid_aq`, `iodic_acid_dissociation`).
- **Its constant**: the NBS tables (Wagman et al. 1982), p. 2-53, HIO3(aq): ΔfG −132.6, ΔfH −211.3 kJ/mol; iodate's, p. 2-52, −128.0 and −221.3. So
  ΔG 4.6 and ΔH −10.0 kJ/mol: Ka 0.156 at 25 °C. The entropy, 167.37 J/(mol K), is the one the free energies ask (as Stage 64 does); the
  printed 166.9 would give 0.165. The tables' rounding, 0.1 kJ/mol, is 4 to 6 % of Ka.
- **Its volume and heat capacity**: Swenson and Woolley 2008 (J. Chem. Thermodyn. 40, 54) [@swenson2008iodic], densities and apparent molar heat capacities
  of eight solutions, 0.015 to 1.0 mol/kg at 25 °C, as NIST's ThermoML record gives them (the paper's text was not read). The ions' part is taken off
  (iodate's own row and the game's own activities) and, of the heat capacity, the balance's shift with
  temperature, at Ka 0.156; what is left, over the share still whole, weighted by the record's uncertainties, is the molecule's: 28.2 ± 1.1 cm³/mol and
  87 ± 10 J/(mol K). The volume is one number at every strength; the heat capacity is not: the measured apparent one is -12, 20, 42 and 55 at 0.25, 0.5, 0.8 and 1.0 mol/kg,
  the game's 13, 27, 36 and 40. **One number is a simplification** (`iodic_acid_dilute`): at most 15 J/K of a 1 mol/kg solution's 4200, a third of a percent.
  (A first value, 74, came from the ions' part by a hand-written law beside the game's; its own check failed it, and the fit was made again with the game's.)
- **Nothing here comes from silver iodate**, whose dissolving in nitric acid is an independent check and stays one.
- **Known wrong, not held**: the freezing points of Groschuff 1905 (IUPAC Solubility Data Series 30, pp. 467-474): −0.30 °C at 1.78 % by
  mass, −0.67 at 4.35, −1.01 at 7.17. The particles this law counts are 7, 12 and 20 % too many: the molecules also hold on to each other, more the
  stronger the solution (at 6.7 mol/kg about three times too many). Neither one pair nor a neutral molecule's own term follows the curve,
  so none is put in. For the same reason its solid (17.5 mol/kg saturated at 25 °C) is left out.
- To be read, if found: Pethybridge and Prue 1967 (Trans. Faraday Soc. 63, 2019) and Palmer, Ramette and Mesmer 1985 (J. Nucl. Mater. 130, 280), Ka
  measured in dilute solution and from 4 to 209 °C; Goldman, Bates and Robinson 1974 (J. Solution Chem. 3, 593), the strong solutions.

Confidence: good in dilute solution, medium from 0.1 to 1 mol/kg, wrong above.

## Sal ammoniac's vapour (Stage 1364)
- **Hydrogen chloride, the gas**: NIST-JANAF table Cl-026 (Chase 1998), 298.15 K: ΔfH −92.312 kJ/mol, S 186.901 and Cp 29.136 J/(mol K).
- **Its diffusion in air**: Tang, Cox and Kalberer 2014 (Atmos. Chem. Phys. 14, 9233), (118 ± 7) Torr cm²/s at 296 K. The power of the temperature, 2.135, is fitted to the five rows of
  Mian 1969 they give in nitrogen, 324 to 523 K (132, 198, 259, 318, 370), and lies within 9 % of each. The game carries it on past 523 K.
- **Over hydrochloric acid**: Bates and Kirschman 1919 (J. Am. Chem. Soc. 41, 1991), Table I, 25 °C: 0.00780 mmHg at 3.240 mol/kg, 0.0557 at 5.041, 0.385 at 7.148, 4.260 at 9.990; their mean deviation
  2.8 %. No constant of its own is in `data/`: the balance is the gas's and the ions' own rows, and the ions' activity.
- **Over hot water**: Simonson, Palmer and Carter 1994 (OSTI 889220), Fig. 4: the log of its distribution constant (mol per kg of steam over its ions' activities) at water's own vapour pressure, read off the
  plot: -0.8 at 150 °C, 0.0 at 200. The game: -0.94 and -0.18, held to 0.2, how finely the plot can be read. So boiling salt water gives off a trace of it. Their own paper of 1993 (Geochim. Cosmochim. Acta 57),
  50 to 350 °C, was not to be had: no measured value at 100 °C is in hand.
- **Over boiling salt water**: the acid's mean activity coefficient at 100 °C, 0.691 in 1 mol/kg of salt: Mesmer and Holmes 1991 (OSTI 5388530), Table V, 0.01 mol/kg of acid; in 4.7 mol/kg 1.236, worked out from the
  USGS's `pitzer.dat` (0.678 at 1). The game's pressure is 9 and 6 % under the law with them, held to 20 %.
- **The salt's pressure**: Smith and Calvert 1914 (J. Am. Chem. Soc. 36, 1363), Table VI. The game is 15 to 26 % over it (docs/TDD_1364, 3; `sal_ammoniac_one_crystal`).
- **What it does to the person**: NIOSH's Pocket Guide, npgd0332: a ceiling of 5 ppm, IDLH 50 ppm. (A NIOSH profile of 2025 gives an IDLH of 45 ppm; the Pocket Guide's is used, as for the other gases.)

## The humidity over saturated salts (Stage 1593)

L. Greenspan, "Humidity fixed points of binary saturated aqueous solutions", J. Res. Natl. Bur. Stand. 81A, 89 (1977), read from NIST's own copy:
Table 1's equations at 25 °C, for ten salts. A check only: no number of `data/` comes from it. The new solver's dry salts are held to it
(`test_equilibrium_solve.cpp`); magnesium, strontium and ammonium chloride miss it by 3.4, 2.6 and 4.0 points
(`docs/TDD_1593_A_SALT_IN_DAMP_AIR.md`, 5).

## Air, brine and limewater (Stage 1622)

`data/mixtures.json` (chem-mixtures/1, `docs/TDD_1622_MIXTURES_DATA.md`): the named blends the compendium will list, each a row with its source.
Nothing is fitted: a number is a source's or a choice named as one (`data/sources.json`).

- **Dry air**: A. Picard, R. S. Davis, M. Gläser and K. Fujii 2008 (Metrologia 45, 149-155, doi 10.1088/0026-1394/45/2/004), Table 1 of the CIPM-2007
  formula, read from NIST's own copy of the paper: "Composition of dry air taken as reference for the air density evaluation", mole fractions N₂
  0.780 848, O₂ 0.209 390, Ar 0.009 332, CO₂ 0.000 40, Ne 18.2e-6, He 5.2e-6, CH₄ 1.5e-6, Kr 1.1e-6, H₂ 0.5e-6, N₂O 0.3e-6, CO 0.2e-6, Xe 0.1e-6; its text
  gives their sum, 1 − 2.9e-6, "presumably due to minor rounding errors" in the source it takes them from. Argon's 9.332 mmol/mol is the paper's own new value (KRISS,
  LNE). The CO₂ is the paper's assumed background for laboratory air ("if not measured, one normally assumes 400 µmol/mol"), not a measurement of the
  atmosphere's, which is higher today. The row holds nitrogen, oxygen and carbon dioxide, the species of the table; argon, the noble gases and the trace
  gases are `omitted`, kept with their fractions so that the row's own total is checked, never renormalised: argon because the table lacks it, the rest (helium,
  hydrogen and methane are species of the table) because each is a part in a million or less of air, which a vessel is not asked to hold.
  The recognizer's relative tolerances (nitrogen 1 %, oxygen 3 %, carbon dioxide 50 %) and the `foreign` share (1 % of a vessel's gas or dissolved mass) are choices, not a source's.
- (Stage 1704) `ignored_at_most` 0.5, air's: a vessel whose gas is more than half steam is steam's, not air (the source's air is dry and counts vapour as a separate mole fraction a vessel of air cannot raise past saturation); a stated choice, `data/sources.json`'s design entry.
- (Stage 1704) NIST SRM 2193b's 0.0203 mol/kg does not say per kg of water or per kg of solution; at this strength the two differ by about 0.15 %, far inside the row's nine tenths (0.01827). Read from the page images by the Judge, 2026-12-28 (the certificate's pH(S) table was compared from the text layer only, not by him): `docs/reads/MIXTURES_SOURCES_READ.md`.
- **Brine**: USGS, "National Brackish Groundwater Assessment: Sources of Dissolved Solids in Brackish Groundwater" (archived 2025-02-02): "Brine is water that contains
  very large amounts of dissolved salts (total dissolved-solids concentration greater than 35,000 milligrams per liter)"; and the Water Science School's "Saline Water
  and Salinity" (archived 2025-08-01): the concentration is "the amount (by weight) of salt in water, as expressed in parts per million", 10,000 ppm is one percent,
  highly saline water 10,000 to 35,000 ppm, the ocean about 35,000 ppm. Read here as 0.035 by mass of sodium chloride, the salt it names as the common one. The
  threshold is read in mg/L by the one page and in ppm by weight by the other: 35,000 mg/L of a sodium chloride solution is about 0.034 by mass (35 g in some 1.02 kg), 2 % under
  the by-weight page's 0.035, which the row takes. The two are the sources' own statements and differ; no upper end is stated, and
  the model's saturation (IUPAC-NIST SDS 47, 6.157 mol/kg at 25 °C, Stage 64) is the one found where it lies.
- **Limewater** (the row: calcium hydroxide solution, near saturation at 25 C; not "saturated", for it counts from nine tenths of saturation up): NIST, Certificate of Analysis of SRM 2193b (23 December 2024), p. 2: "approximately 1 week is required to obtain a truly saturated solution
  (0.0203 mol kg-1)" of Ca(OH)₂ at 25 °C. The row counts from nine tenths of it (a choice: the certificate says a day's mixing leaves a pH 0.02 low), with no upper end.
  The model's own saturation is 0.01981 mol/kg of calcium, 2.4 % under the certificate's ((0.0203 - 0.01981) / 0.0203) (Stage 76's pH gate holds it to the certified pH within 0.05).
- **Gates**: `test_mixtures.cpp`: dry air's fractions and the omitted sum to the paper's total within 1e-6; the model dissolves salt past the brine's lower end, saturates it at
  SDS 47's 6.157 mol/kg (saturation index within 0.05) and saturates calcium hydroxide within 5 % of the certificate's 0.0203.
- **Left off, with no source read**: seawater (the ions are in the table; Millero et al. 2008's reference composition was not to be had), alloys (steel, brass,
  bronze: no material in the kernel), dilute acids and normal saline (the sources that were found give per volume, which the recognizer does not read).

Confidence: good for air's fractions and brine's threshold, medium for the limewater range's lower end (a choice).

Read again (Stage 1720, `docs/reads/MIXTURES_SOURCES_READ.md`), fetched 2026-12-28 from the publishers' open copies, kept in `~/Library/Caches/chem-game-v2/sources/` (not in git):
- Picard et al. 2008 (NIST-hosted copy), https://www.nist.gov/sites/default/files/documents/calibrations/CIPM-2007.pdf, sha256 `0266277b62e34253a36af817e70af4ffbe74f079ed7c35ce3770477c2ea822e3`, folder `mixtures_1720_cipm2007/`: all twelve fractions and the total 1 - 2.9e-6 are Table 1's and the text's.
- NIST SRM 2193b certificate (23 December 2024), https://tsapps.nist.gov/srmext/certificates/2193b.pdf, sha256 `da4aef6b4faf3ecdbad35563ff7de7332429f2c9e659cd5eed063cf3e686bd45`, folder `mixtures_1720_srm2193b/`: 0.0203 mol kg-1 at 25 C, p. 2.
No number differs; the table lists what could not be checked.
