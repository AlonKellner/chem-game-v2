# TDD 1907: a supply's copy grows into the hand

Main's SM1 walk (run 53114484005): `demo` 1 by 11.4 and 3 by 36.3 on the eye, one frame each, as a vessel is taken from Supplies.

**Cause.** A vessel's tile in Supplies shows a picture of it, painted by the screen (Stage 61): no glass of it is in the scene.
Pressed, its copy comes into the scene over that picture, at the picture's size. The walk sees the scene alone, so to it a vessel
appears at once. A person sees the copy come over its own picture, so on the screen the step is much less than these figures say.

**Now.** A vessel's copy begins at a fiftieth of its size, or its tile's where that is less, and grows to its full size over the
0.15 s it took before (Stage 547), held at the same share of it. Anything but a vessel begins at its tile's size, as it did.

**Not changed.** The lab, and the copy's size and place once it is grown. No digest, no reading.

**Not walked here.** `demo` 11, 20, 31 and 37 set out a vessel the same way and have rows of their own on main's walk.

Tests: `test_supply_grows_1907.cpp`: the copy's width frame by frame at a person's pace, and `demo` walked from step 1 to 4.

**An older test changed** (found by the gate): `test_booknotes.cpp`, "an open panel hides what of the bench it covers", read the
beaker's pixel in the frame it was let go, 1 px wide there now. It waits 20 frames first; what it checks is as it was.
