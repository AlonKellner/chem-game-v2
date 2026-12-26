# TDD: Stage 1282, hydrohalite, the solid that ice and salt meet at -21 C with

Ice and salt met at about -26 C, where they meet at -21.1 at equilibrium. The solid that sets that point was missing: hydrohalite, NaCl.2H2O, which a
strong salt solution grows below about 0 C. (GAME_SPEC §20's row on ice said so; the inbox asked on 2026-12-24 why puzzle 29's bowl reads -22.9 C.)

## 1. What is added

- A solid, `sodium_chloride_dihydrate`, and its crystallization from salt's ions and water. Its entropy, heat capacity, energy and density are Archer 1992's
  (J. Phys. Chem. Ref. Data 21, 793). In full: docs/DATA_SOURCES.md, "Hydrohalite (Stage 1282)".
- No rule for the bath: the point is where three solids' and water's own energies put it.

## 2. What holds it

`native/tests/test_hydrohalite.cpp`. The limits are the spread of the measurements Archer collects (Table 5), set before the first run:

| Where | Measured | First run | Now |
|---|---|---|---|
| ice, hydrohalite, brine | 251.55 to 252.34 K, 5.08 to 5.26 mol/kg | 251.97 K, 5.127 | 252.12 K, 5.099 |
| salt, hydrohalite, brine | 273.20 to 273.35 K, 5.89 to 6.103 mol/kg | **272.56 K**, 6.057 | 273.31 K, 6.058 |

**The first run missed the second point, and the data was changed after it; no limit was.** The heat of formation had been set from hydrohalite's own energy of
solution. This table's salt is NBS's, 38 J/mol from Archer's, and the change between the two solids has an entropy of only 50 J/(mol K), so those 38 J/mol moved
the point by 0.66 K. It is now set by the difference between Archer's two solids, which is what that point measures. Both ways use only his fitted energies, none
of the points above.

## 3. It does not come within the hour, and measurement agrees

With every soluble salt's borrowed rate no hydrohalite came in the lab's baths (`freezing_point`, `freezing_ideal`: 110 g of ice, 15 g of water, 40 g of salt,
stirred): they went on to -26.4 C as before. That looked like a fault of the rate. It is the other way about: Bode et al. 2015 waited 2 to 8 days for the first
crystal in 10 mL of brine at -18 C, and by that the borrowed rate starts it 5 to 50 times too soon. Its nucleation is now set from their four points.

So a fresh bath passes -21 C and stands where ice meets plain salt, a metastable point: -26 C here, near -27 as Drebushchak et al. 2017 saw solid mixtures melt.
Puzzle 29's bowl at -22.9 C is not shown to be wrong. The limit of the gate, 1.5 times each measured mean, was set before the constants were.

**Nor does a bath with some in it settle within the hour.** The test with 2 g of hydrohalite in a million grains, at 247 K beside ice and salt, wanted 252.1 K
within 0.1 after an hour and read 246.35 (2026-12-25). Nothing stops it: the borrowed growth, 58.79 kJ/mol, is carried 50 K below where it was measured, some
1e-4 mol/(m2 s) there, under a gram an hour on those grains. So what a player sees of this stage rests on a growth rate that no source gives yet. The test is
left failing: neither its limit nor the rate is changed to pass it. Bode et al. 2015 measured the facets' growth; the stage waits for that paper.

## 4. Open

- **A real bath was not found measured.** The vials held clear brine; a bath has grains of salt in it, and whether they start hydrohalite sooner is not known.
- **Its growth** is every soluble salt's still. Bode et al. 2015 was read on 2026-12-26 (Crystal Growth & Design 15, 3166, p. 3171 and Figure 9): at 7 %
  over saturation its faces grow at 0.10, 0.14 and 0.17 um/s, some 2.4e-3 mol/(m2 s) by its density. The borrowed rate gives an estimated 2e-4 to
  3e-4 there, about ten times too slow. Next: that growth in place of the borrowed prefactor. It is one supersaturation, so it gives the rate's size
  and neither its order nor its change with temperature; those stay declared as borrowed, and the settling test above is run unchanged.
- The law has no memory: their rate grew with time.
- Archer's Table 6 disagrees with itself on its heat of formation by 0.7 kJ/mol; his fitted energies (Table 2) are used.
