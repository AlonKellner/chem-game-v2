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
