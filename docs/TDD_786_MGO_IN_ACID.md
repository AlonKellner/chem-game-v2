# TDD 786: magnesium oxide dissolves in acid

The engine side of Hess's law by magnesium oxide (first-year experiment `hess_mgo`, Year1's Stage 784; the order of
inbox question 347: MgO first, then Stage 780's effusion, then 41). `magnesium_oxide` (MgO, solid) was in the table
already (burned magnesium, Stage 111); no reaction took it into an acid.

## 1. The reaction

`magnesium_oxide_dissolution` in `data/reactions.json`: MgO(s) + 2 H+ -> Mg2+ + H2O, at the oxide's surface
(GAME_SPEC §7 Surface law), in series with the acid's transport to it, as copper oxide's (Majima's, Stage 23).

| Quantity | Value | Source |
|---|---|---|
| Rate per area | 1.2e-4 mol/(m² s) at pH 1, 30 °C | Segall, Smart and Turner 1978, as Fedoročková and Raschman 2006 tabulate it |
| Order in H⁺ | 0.5 | the same table (0.47-0.49); Raschman and Fedoročková 2008 (0.4-0.7) |
| Activation energy | 57 kJ/mol | Bugajski and Gamsjäger 1986, in HCl, as Aguilar-Pozo et al. 2024 cite it |
| Prefactor | 2.5145e6 mol/(m² s) per (mol/kg)^0.5 | calibrated: the law gives the rate above at 0.1 mol/kg and 303.15 K |

All second-hand (`docs/DATA_SOURCES.md`, "Magnesium oxide in acid (Stage 786)"; low confidence), declared in GAME_SPEC
§20 (`magnesium_oxide_rate_secondhand`): the rate is one powder's, the area the grains' geometric one.

Its heat is the tables' own (MgO's, Mg²⁺'s and water's enthalpies of formation: some −151 kJ/mol); no number of the
reaction's.

**What it means for a bench.** The table's MgO grains are 10 µm: 0.5 g is 0.084 m², and in 1 M acid at room
temperature it goes in some ten minutes. Real light-burned MgO (tens of m²/g) goes in a minute or two: a bench that
wants it gives its MgO finer grains (told to Year1 for `hess_mgo`).

**In water** its hydrogen ions are a ten-millionth: a thousandth of the rate in 0.1 M acid, and the oxide's own
hydroxide holds them down as it goes. The magnesium oxide experiment's few drops of water (its step 15) take a trace:
its pH 5.46 → 5.56, its conductivity 1.33 → 1.20 µS/cm (slow Mg²⁺ for fast H⁺), its crucible at the drying step
0.2 °C cooler; its masses and its answer (Mg : O) as they were.

## 2. Tests

- `measured: magnesium oxide dissolves in acid at Segall's rate, half order in the hydrogen ions (Stage 786)`
  (`native/tests/test_measured.cpp`): 1.2e-4 at 0.1 mol/kg and 303.15 K (1 %), twice it at 0.4 mol/kg (half order), the
  Arrhenius step to 313.15 K at 57 kJ/mol, transport in series, and in water under a five-hundredth of it.
- `data_sources`, `credits_drift`, `simplifications`.

## 3. Records

- `magnesium_oxide`: 123 readings moved, the most 19 of its resolution (the wet step's conductivity and pH, above);
  made again (land first, approve after: `make approvals`).
- The pressure session's, the demo session's and the demo record's digests: moved by the reaction list's layout alone (one
  listed reaction ahead of the generated ones), 0 readings; made again.

## 4. Phases

| Phase | What | State |
|---|---|---|
| 786.1 | The reaction, its sources, its test (green on the runners) | Done |
| 786.2 | magnesium_oxide's record made again | Done |
| 786.3 | Docs; the sign-off: the inbox's, on the user's behalf (request 366) | Signed |

- Made again on main with 766 and 867 (2026-12-23): alum's kept points held (steps 6164/4080/3840/5781, main's), every pace part within its ceiling; magnesium_oxide as before; nothing else beyond its resolution.
