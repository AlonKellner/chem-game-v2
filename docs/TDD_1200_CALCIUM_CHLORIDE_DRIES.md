# TDD 1200: calcium chloride boiled dry gives up its water

For puzzle 42 ("Clean up the spill"), whose solution is boiled to a dry white salt. After Stage 1196 (nickel sulfate), by the same law. Nothing is built yet.

## 1. The rates (read in the source)

Kato, Hotta and Koga 2024 (Phys. Chem. Chem. Phys. 26, 18476; doi 10.1039/D4CP01870B; CC BY-NC, numbers taken alone): 3.0 mg of the dihydrate, grains 300 to 500 µm, in wet
nitrogen at 0.8, 1.8, 4.2 and 7.5 kPa of steam, isothermal and heated at 0.5 to 10 K/min. Two steps, 2 → 1 → 0 waters. Table 1 (p. 18485): energy, prefactor and model a step
at each pressure; at 0.8 kPa 116.4 ± 8.3 kJ/mol and 1.00e14 /s for the first, 332.6 ± 8.3 kJ/mol and 3.02e42 /s for the second. In dry nitrogen 72 and 82 kJ/mol (their earlier work, its
prefactors not in this one). The energies grow with the steam since the steam holds the reaction back: that is the game's own factor (1 - p / p_eq), so the energies in dry
gas are the ones to take, and the wet ones a check.

## 2. What stands in the way: the dihydrate's entropy

The heats are NBS 1982's: dihydrate -1402.9, monohydrate -1109.2, anhydrous -795.8 kJ/mol; the anhydrous salt's S 104.6 J/(mol K).

The table's dihydrate has S 136.3 J/(mol K), what its solubility from 45 to 100 °C gives by the activity model at 12 to 14 mol/kg (Stage 563), not a measurement. With the monohydrate
between it and the anhydrous salt (120.5) the steam over the dihydrate and monohydrate would be over an atmosphere at 50 °C. The only figure read there is about 0.7 kPa (derived from a
rounded table that credits N'Tsoukpoe 2015; not a measurement). So no rate can stand on this row before it is mended.

Wanted, in this order: Meisingset and Grønvold 1986 (J. Chem. Thermodyn. 18, 159; doi 10.1016/0021-9614(86)90130-8), the measured entropies of the 6-, 4- and 2-hydrate; a measured steam pressure over
the pairs 2/1 and 1/0; Kato and Koga's work in dry nitrogen (reference 31 of the paper above).

## 3. Densities

Anhydrous 2.187 g/cm³ (USGS Bulletin 2131, p. 23: 50.75 cm³/mol). The monohydrate's: none read.

## 4. The limit, set before the sources were opened (2026-12-24)

An entropy of the dihydrate and one of the monohydrate are taken only if, with NBS's heats, the steam over the two at 50 °C is within a factor of 2 of 0.71 kPa (0.35 to 1.4), and over the
monohydrate and the anhydrous salt it is less than over the first pair at 50 and 100 °C. The 0.71 kPa is itself derived from a rounded table, not measured: a measured pressure, if one is
read, takes its place with the same factor.

## 5. What the free sources gave (2026-12-24, after section 4 was committed)

- **NBS Technical Note 270-6** (1971), Table 94(4), p. 33, read on the scanned page: the hydrates' heats alone; their S° and ΔG columns are empty.
- **Pitzer and Shi 1993** (J. Solution Chem. 22, 99; OSTI 6709122): the abstract alone. It holds entropies and Gibbs energies of every hydrate from measured steam pressures over the saturated solutions, and finds the
  osmotic coefficient constant from about 7 mol/kg to saturation, 25 to 100 °C.
- **ThermoChimie, as PHREEQC's `sit.dat` holds it** (USGS), from Garvin, Parker and White 1987 (CODATA): log K and heat of dissolving at 25 °C: dihydrate 7.95, −44.79 kJ/mol; monohydrate 7.85, −52.16;
  anhydrous 11.77, −81.36. So S° 194.9, 151.6 and 104.5 J/(mol K) with its own ions (Ca²⁺ −56.2, Cl⁻ 56.6).

| steam over, kPa | 50 °C | 100 °C | the rounded table (section 2) |
|---|---|---|---|
| dihydrate and monohydrate | 19.8 | 257 | 0.71, 7.8 |
| monohydrate and anhydrous | 0.004 | 0.14 | 0.18, 1.6 |
| both steps together, a water | 0.27 | 6.1 | 0.36, 3.5 (geometric mean) |

**By the limit of section 4 the monohydrate's row fails** (19.8 kPa against 1.4) and is not taken. The dihydrate's and the anhydrous salt's agree with the pressures over both steps together, which do not depend
on the monohydrate; that comparison was made after, not set before.

**The table's own dihydrate** has log K 11.4 by its entropy, 3.4 over ThermoChimie's 7.95. Its solubility was fitted at 11.7 to 14.2 mol/kg, an ionic strength of 35 to 43, where the activity model stops at 20
(`MOST_IONIC_STRENGTH`): the crystal took up what the model lacks of the solution. So putting the right entropy in alone would spoil its solubility. The mend is the solution's: Pitzer and Shi's constant osmotic
coefficient past 7 mol/kg would give it, by their numbers, which the abstract does not print.

## 6. What is wanted now

1. Pitzer and Shi 1993 (doi 10.1007/BF00650677): everything missing at once, the solution and the four crystals.
2. Failing it, a measured steam pressure over the dihydrate and monohydrate, to place the monohydrate, and measured activities of water over 7 mol/kg.
