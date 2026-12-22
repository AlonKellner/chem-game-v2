# TDD 828: The alkaline earths by test tubes (Stage 828)

A first-year experiment, the group-2 half of "Descriptive chemistry of the groups" (T-Y1-6, R-Y1-2;
`docs/roadmap/EXPERIMENTS_FIRST_YEAR.md`; Midwestern State University's CHEM 1141, `docs/roadmap/research/R1_curricula.md`),
on main's data alone: the inbox's question 380 and its word after Chem's (2026-12-22) that strontium's sulfate and
carbonate were already there (their `dissolves` entries, the general law). The halogens' half waits for aqueous Br₂ and
Cl₂ (Chem). GAME_SPEC §13.7.

**What moves:** no kernel or lab code. A new experiment (`alkaline_earths`) and its records.

## 1. The check first: the engine against measurement

Each pair at 0.05 M of each ion after mixing (2 mL of 0.1 M chloride, 2 mL of 0.1 M reagent), the engine's tube against
what the CRC Handbook's solubility products at 25 °C say. A pair where they disagreed would have been left out and sent
to Chem; none did.

| 0.05 M each | Sulfate | Carbonate | Hydroxide |
|---|---|---|---|
| Mg²⁺ | clear / soluble | cloudy / cloudy (the engine: MgCO₃ and some Mg(OH)₂) | thick / thick |
| Ca²⁺ | cloudy / **marginal** | cloudy / cloudy | faint / slight |
| Sr²⁺ | thick / cloudy | cloudy / cloudy | clear / soluble |
| Ba²⁺ | thick / thick | cloudy / cloudy | clear / soluble |

- **Gypsum is marginal:** supersaturated some 2.5 times, it comes out slowly on a real bench and may look clear for
  minutes; the engine clouds it at once (no nucleation delay). Kept, and its card says so.
- The strontium and barium hydroxides take up some 0.25 µmol of carbonate from the air: not visible.

## 2. The bench and the report

- Thirty prepared tubes: four ion tubes with three reagent tubes each, and the unknown's; the pupil pours each reagent
  in (30 gestures). The unknown is magnesium chloride (strontium and barium give the same pattern with these three
  reagents, so neither could be the unknown).
- Report: which ions each reagent clouds (several ticked), the sulfates' trend down the group, the hydroxides' trend,
  the unknown.

## 3. Tests

- `test_first_year.cpp`: followed strict (the pattern and the report's choices), played as a person strict, followed
  free.
- `chem_tool verify alkaline_earths --modes strict|person|free`: ok, 30 gestures each.

## 4. Phases

| Phase | What | State |
|---|---|---|
| 1 | The check of the twelve pairs | done |
| 2 | Bench, tutorial, experiments.json and sources entries; tests; verify in three modes | done |
| 3 | Records (its own only) | done |
| 4 | Sign-off | the inbox, on the user's behalf, 2026-12-22 (inbox request 437) |

Not looked at on screen: whether calcium's faint tubes are seen to cloud.
