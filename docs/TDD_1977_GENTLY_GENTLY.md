# Stage 1977: puzzle 19b, gently, gently

**Why.** The user's list of ideas of 2027-01-02, number 2, "Three in one glass". Its new thing: two liquids that would mix lie apart if the light one is laid on the heavy one gently;
order and pace make layers.

**What changes.** The bench `gently_gently`, its catalogue row after "Heavier water", its steps and text. The screen's numbers after it move up by one. No line of the lab changes: "pour
gently" is there already, and this is the first puzzle that needs it.

## The bench

A 100 mL measuring cylinder with the nylon bead of puzzle 19, and cups of 30 g of water, 15 g of oil and some 29 mL of strong salt water. **Asked:** all three in the glass (one goal), and the bead
at rest between 25 and 33 mL, for a minute (the other, which counts only with all three in). The first draft had one goal whose label told of the bead alone: the bead on the salt water
alone did not win, and the screen did not say why. The bead sinks in water and in the two waters mixed (1.10 g/mL), and floats on the salt water (1.195 g/mL).

| Order | How | The bead at | |
|---|---|---|---|
| salt, water, oil | all gently | 29.4 mL | won |
| salt, oil, water | all gently | 29.4 mL | won |
| oil, salt, water | all gently | 29.4 mL | won |
| salt, water, oil | the salt water plainly, the rest gently | 29.4 mL | won |
| salt, water, oil | the oil plainly | 20.9 mL | the salt water stirred up in part |
| salt, water, oil | the water plainly | 0 | mixed |
| any, the water before the salt water | gently or not | 0 | mixed: the heavy one falls through |
| salt, water, oil | all plainly | 0 | mixed |

An hour after the gentle pours the bead is still at 29.3 mL: nothing depends on being quick.

**The card.** Both waters in the glass (52 g of water, 0.05 mol of chloride) and the bead at 24 mL or lower for five seconds: "the two waters are mixed". Nothing parts them again, so it
cannot be said too soon.

**Not as the idea said.** It had mercury, water and oil. Mercury is not to be poured about, and three liquids that never mix need no care.

## Tests

`test_gently_gently_1977.cpp`: the four ways that win, and the hour; six that do not, each with its card; two with a liquid missing; and the puzzle on the
screen by the mouse at a person's pace, won by the pour panel's "pour gently" (the bead at 30.1 mL) and not by its "pour". PZ1 plays the solution.

## Not covered

No person has played it yet. A pour held by hand, a little at a time, is not tested.
