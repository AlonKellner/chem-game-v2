# TDD 1943: the first grains a stirring lifts

GAME_SPEC §12.8 (SM1). Main's walk (run 53114484005): `entropy` 6 and 9 changed at once as their stirring began, by 9.3 and 5.4.

**Cause** (traced). The lab lifts the crystals step by step, and Stage 1906 has the picture follow, but only from a step that moves a
bed's height by a 128th. The first step lifts 0.13 % of 2.8 g of potassium nitrate: nothing off its bed's height, and a haze
in 10 mL of water. It was there in one frame.

**Now.** What is held up follows from any step whose haze is seen as well (`hazed_by`): 1 % of the light through 3 cm, which is what a
colour turned by a step is judged by (`TINT_STEP`, Stage 1906). Each grain shades its own cross-section twice over, as the scene has it.

**A first version was wrong** and never committed: it took the lab to lift all of a powder in one step, by a test that read the
haze's scale for its amount.

**Not changed.** The lab: no digest, no reading.

**Not in it.** `chem_tool smooth entropy@6-6` still exits 1: one frame cannot be placed again at the time it had (28212499353 ticks for
28217499353), with this stage and without it. Nothing changes at once in it; why it cannot is not known yet.

| walked | main | now |
|---|---|---|
| `entropy` 6 | 1 at once, by 8.8 | nothing at once (one frame not placed, above) |
| `entropy` 9 | 1 at once, by 4.6 | SM1 holds |

Test: `test_sm1_rows.cpp`, both steps walked.
