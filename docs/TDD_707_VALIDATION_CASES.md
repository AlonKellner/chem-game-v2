# TDD 707: the validation cases (Stage 707)

**In short:** the engine evaluation's third step (`docs/EVALUATION.md` §8): the 24 validation cases of
`docs/evaluation/cases.json` written as runs, frozen before their first run, scored, and reported in full to the sessions
that mend the engine. No behaviour of the lab, no picture and no record moves. Year1 fixes nothing in the engine
(decision d).

## 1. How the cases were written

Each case was written from its entry in `cases.json` and the lab's data tables alone (`data/species.json`,
`reactions.json`, `glassware.json`, the instruments): a bench, a session and a run file where the lab can play it, the run
file alone, naming its gap, where it cannot (§5). Nothing was run before the freeze; no reading time or wait was chosen
from a run. All 24 were frozen together (`docs/evaluation/runs/frozen.json`) and committed (71c5cb2ed) before the first
score.

## 2. The score

`evaluate.py score` on the 24 (the 24th, silver chloride, after §3):

| Case | Area | Result |
|---|---|---|
| potassium-chloride-freezing-point | transport | reproduced, E -0.65 (-0.80 at 0.11679 mol/kg, -0.45 at 0.05818) |
| iodine-water-absorbance-466nm | colour | not reproduced, E -1.40: 705 against 740 L/mol/cm (U95 23) |
| magnesium-cylinder-in-tenth-molar-acetic-acid | rates | not reproduced, E -7.13: 5.30 against 62.3 mL of moist hydrogen in 10 min (U95 8) |
| potassium-chloride-into-water-0.111-molal | heats | not reproduced, E +5.31: 20.27 against 17.61 kJ/mol taken up (U95 0.5) |
| silver-chloride-in-ammonia-25c | solubility | not reproduced, E -11.59: none dissolves against 0.147 mol/L (after §3) |
| 19 others | | gaps: 16 species, 2 instruments, 1 process (`docs/evaluation/VALIDATION.md` names each) |

The headline, with what the 60 do not cover beside it: 1 of 24 reproduced, 4 % (95 %: 1 to 20 %); of the 5 it could
run, 20 %. The report in full: `docs/evaluation/VALIDATION.md`.

## 3. A case written wrong

`silver-chloride-in-ammonia-25c`: its run reads a moment ("before") its session never notes, so the scorer stops before
any reading of it; no result of it has been seen. The scorer refused to freeze a validation case again (§4). The inbox,
request 192 (A): mended (the note on the stir that starts it) and frozen again with its why in `frozen.json`, an exception
kept narrow: `evaluate.py score` now marks a validation or test case read at its first reading, and `freeze --again WHY`
mends one only before that (ctest `evaluate_scorer`). The 23 scored before the change are marked read by hand.

## 4. Findings for the engine's menders

- **The heat of dissolving runs high**: KCl's 15 % (20.27 against 17.61 kJ/mol), the same way as Stage 673's KNO3 (13 %
  over the handbook curve's; roadmap T-CORE-16): one cause is likely.
- **A metal in a weak acid is slow**: hydrogen from magnesium in 0.1 M acetic acid comes 12 times slower than measured.
  The case's own simplifications (the cylinder as one round grain; "stirred" for 300 r.p.m.) may own part of it.
- **Iodine's absorptivity at 466 nm** is 5 % low (705 against 740).
- **Silver chloride does not dissolve in ammonia**: no diammine silver takes it up (0 against 0.147 mol/L).
- **Species most often missing**: benzene (3 cases), methyl acetate (2), the cyanoferrates, tartrates, iodates, lead(II),
  ethane and ethene, nitric oxide, TRIS, urea; instruments: a calomel electrode (2), an osmometer, a bomb calorimeter.

With step 2's three (NH4Cl's solubility, the copper ammine's absorbance, the peroxide-iodide rate).

## 5. Doubts the writers named

- The iodine case: the lab's absorbance table is from Pursell and Pursell 2016; the split did not mark the case as held
  already (§3), and the split stands.
- The KCl freezing case stands a foam cup in a 0 C room for the paper's vacuum-jacketed vessel in ice; the KCl heat case
  has no adiabatic jacket (read at 300 s, about 3 % leaked to the room).

## 6. Phases

| Phase | What | State |
|---|---|---|
| 1 | The 24 written and frozen before their first run | done |
| 2 | Scored; the findings (§4) | done |
| 3 | The silver chloride case (question 192: mended before any reading); the report (`docs/evaluation/VALIDATION.md`), each finding sent by the inbox | done |
| 4 | Gate, sign-off | done (inbox request 215) |
