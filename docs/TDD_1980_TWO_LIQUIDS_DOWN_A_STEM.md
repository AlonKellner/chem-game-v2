# TDD 1980: two liquids down a stem

GAME_SPEC §12.3 ("The air between"), `SM1`.

**What was wrong.** Stage 1857 draws what stands in an outlet's stem as the liquid that leaves now. separating_funnel's step 14 opens the tap
on the cyclohexane with the last of the blue still standing in the stem: all of the column turned clear in one frame (by 7.6).

**Now.** A liquid other than the one standing there comes down the stem from its top, behind the last, in the time a stem fills
(`STEM_FILLS_S`, 0.25 s); under where they meet the last is drawn as it was (`Stem::was`). Another liquid: a species of 0.01 mol/L or more in
one, by over a tenth of it another in the other (`other_liquid`). A liquid whose makeup drifts more slowly than that is drawn as it is.

**Design, not measured.** Both numbers, and that the two meet at a flat face: no mixing in the stem, no film left on its glass.

**Left as it was.** The lab: no digest, no reading. What falls under the tip has the colour the lab gives each length of it.

Test: `test_sm1_rows.cpp`, the first tenth of a second of step 14 walked.
