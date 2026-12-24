# TDD 944: a heated liquor dries to its salts (Stage 944)

Inbox q608, q613, q692. GAME_SPEC §9, A solution dried out.

## Why

On Stage 773's branch (a tipped wet solid carries its pore liquor) alum's crucible kept liquid water at 447 C. Past an
ionic strength of 20 the equilibria among dissolved species stand, and water leaves a solution only as its ions
crystallize. The liquor's aluminium beyond its potassium had no solid to come out as, and burnt alum had no way out of a
solution.

## What

- Anhydrous Al2(SO4)3(s): NBS 1982, Table 29:Al p. 2-129; its density from COD 1545122.
- `aluminium_sulfate_crystallization` and `burnt_alum_crystallization`, dry-rated (rated reactions, so a solution at the
  range's edge brings them out). Their rates are borrowed from KHSO4's and marked estimated.
- Declared: `aluminium_sulfate_heat_of_solution` (`data/simplifications.json`): -348.97 kJ/mol by the tables' ions against
  NBS's ai row's -350.16. The entropy of solution is NBS's to 0.1 J/(mol K).

## Phases

| Phase | What | Test |
|---|---|---|
| 944.1 | diagnosis: what the kernel holds in a residue heated dry | `test_residue_dries.cpp`, three cases |
| 944.2 | the species, its density, the two crystallizations, their sources | `test_alum.cpp`: NBS's Gibbs energy and the cell's density; NBS's entropy of solution |
| 944.3 | the residue's exits held; the heat of solution declared | the alum liquor dries; no dissolved aluminium is left |

## Sources

`docs/DATA_SOURCES.md`, "Aluminium sulfate and burnt alum out of a drying liquor (Stage 944)"; `data/sources.json`.

## Evidence that this suffices

Stage 773 with this stage merged plays alum back to main's result (run 51373274876; without it, run 51373278271):

| | with this stage | 773 alone | main |
|---|---|---|---|
| water given off | 0.495 g | 0.0043 g | 0.488 g |
| water left in the dish at 447 C | 1.4e-8 g | 0.163 g | |

With the stage: 11.54 waters in the formula, 0.592 g of burnt alum at the end, no warnings.

## What is left, and why it is its own stage

A liquor of potassium and acid alone, or dilute sulfuric acid, still keeps water at the edge (the diagnosis cases hold
this; a fix turns them round). A second part was built: past I 20 a mole-fraction law (ideal x and Pitzer and Simonson's
Debye-Hückel term), joined C^2 to Pitzer's, with the edge's bound gone. It was reverted here and is kept on branch
`stage-944-psc`: without sourced short-range parameters it is worse past the edge than the bound (NH4NO3 +161 %, AgNO3
+182 %), and it left 37 entries failing. It lands only as its own stage, with the parameters of Clegg, Brimblecombe and
Wexler's E-AIM/PSC papers (ROADMAP T-CORE-PSC; inbox q692).
