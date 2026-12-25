# TDD: Stage 1282, hydrohalite: ice and salt meet at -21 C

Ice and salt met at about -26 C, where a real bath of them stands at -21.1. The solid that sets that point was missing: hydrohalite, NaCl.2H2O, which a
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

## 3. Open

- **How fast it comes** is not known: no rate was read, and every soluble salt's stands in. Bode et al. 2015 (the abstract alone read) call its nucleation
  extremely low, so a real bath may cool past -21 C before it appears.
- Archer's Table 6 disagrees with itself on its heat of formation by 0.7 kJ/mol; his fitted energies (Table 2) are used.
