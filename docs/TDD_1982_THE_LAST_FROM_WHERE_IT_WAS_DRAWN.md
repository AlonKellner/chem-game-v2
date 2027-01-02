# TDD 1982: the last of a liquid goes from where it was drawn

GAME_SPEC §12.8, `SM1`.

**What was wrong.** standard's step 8 runs a 25 mL pipette out at 60 times the clock. What drips from it is eased, so its level is drawn a
little behind the lab's. With 0.04 mL left in the lab it was drawn 4.3 cm up; the lab's last drop gone, what it had yet to go was
dropped, and the ease of an emptied vessel (Stage 764) began at the lab's 0.04 mL: the level fell to 1.0 cm in one frame (by 5.3).

**Now.** That ease begins with as much as the screen drew last (`Flowing::Held::drawn_ml`), its makeup the lab's last.

**Left as it was.** A vessel no frame has drawn. The lab: no digest, no reading.

Test: `test_drained_1982.cpp`, step 8 walked.
