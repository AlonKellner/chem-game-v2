# TDD 913: The halogens by test tubes (Stage 913)

A first-year experiment, the group-17 half of "Descriptive chemistry of the groups" (T-Y1-6, R-Y1-2;
`docs/roadmap/EXPERIMENTS_FIRST_YEAR.md`), on Stage 898's chlorine and bromine water (`docs/TDD_898_BROMINE_AND_CHLORINE_WATER.md`).
GAME_SPEC §13.7.

**What moves:** no kernel or lab code. A new experiment (`halogens`).

## 1. Its sources

The Royal Society of Chemistry's practical "Halogens in aqueous solution and their displacement reactions"
(edu.rsc.org, article 733): chlorine water and bromine water 0.1 % (w/v), iodine solution 0.1 M in potassium iodide,
potassium chloride, bromide and iodide 0.1 M, about 2 cm³ of each. So a tube takes 28.2 µmol of Cl₂, 12.5 µmol of Br₂
or 200 µmol of I₂ against 200 µmol of halide. The potassium iodide's 0.5 M is from the practical's technician notes as a
web search summarised them; the notes themselves were not read.

## 2. The bench and the report

- Sixteen prepared tubes: chlorine water beside bromide, iodide and unknown X; bromine water beside chloride, iodide and
  X; iodine solution beside chloride and bromide. The pupil pours each halogen into its halide (8 gestures, and
  `panel:pour`). X is potassium bromide.
- The report asks what happened, never a colour: whether a new halogen formed in each of the six pairings (yes, yes,
  no, yes, no, no), the order of reactivity (Cl₂, Br₂, I₂), and X (bromide). The answers are the textbook's, fixed
  before the engine was read.
- The cards name the colours as ranges, as the practical does: bromine yellow to orange, iodine with iodide orange to
  brown.

## 3. The check: what each tube holds

The limits, set from the pour: a displacement leaves more than a tenth of the poured halogen as the new halogen; no
reaction leaves under a hundredth of it as a new halogen (every form counted, the tube's air's too).

| Tube | Holds, µmol | The game names its colour, lightness |
|---|---|---|
| Cl₂ water into Br⁻ | Br₂ 17.8 | greenish yellow, 85 |
| Cl₂ water into I⁻ | I₂ 17.9 | orange yellow, 73 |
| Br₂ water into Cl⁻ | Br₂ 9.1 (its own); Cl₂ 0.001 | yellow green, 86 |
| Br₂ water into I⁻ | I₂ 9.2 | yellow, 78 |
| I₂ solution into Cl⁻ | I₂ 200 (its own) | reddish orange, 44 |
| I₂ solution into Br⁻ | I₂ 200 (its own) | reddish orange, 44 |
| Cl₂ water into X | Br₂ 17.8 | greenish yellow, 85 |
| Br₂ water into X | Br₂ 9.1 (its own) | greenish yellow, 86 |

- The first build found chlorine leaving iodide untouched (no reaction from Cl₂ or HOCl to iodine without bromide);
  Chem added both on Stage 898 (a3992e4d2).
- **Colours, for Chem:** the game's names for the dilute tubes are paler than a teaching sheet's words. Bromine freed by
  chlorine (85) is close to bromine water only diluted (86): against the colourless tube before, a change; side by side,
  hardly. Iodine at these amounts reads yellow to orange yellow, not brown. No colour was changed here.

## 4. Tests

- `test_first_year_halogens.cpp`: followed strict (each tube's amounts above, and the report's choices), played as a
  person strict, followed free.
- `chem_tool verify halogens --modes strict,person,free`, `chem_tool smooth halogens`: see the sign-off's request.

## 5. Phases

| Phase | What | State |
|---|---|---|
| 1 | Bench, tutorial, experiments.json and sources entries | done |
| 2 | Tests; verify in three modes (run 51265745062: strict, person, free ok) | done |
| 2b | SM1: 10 rows (run 51265745062), a test tube's pour seen at once; with Screen's Stage 764 merged (a vessel's gain or loss drawn coming or going) 2 (run 51272942888): a pale stripe at once across a full tube (i_cl2 18.85 s, add_x_br2 37.92 s), Screen's to fix; neither recorded | open |
| 3 | Records (its own only) | to do |
| 4 | Sign-off | |
