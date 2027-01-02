# TDD 1911: a tube's liquid goes to where the lab has it

Main's SM1 walk (run 53114484005): `capillary` 2 by 63.3 and, walked again on its own, 3 by 103.1 on the eye, one frame each: the
beaker is taken from under three glass tubes that dip in it, and is put down.

**Two causes.**

1. Put down, the beaker leaves the tubes, and each drains to what it holds. The lab's column in the 2 mm tube goes down by 0.7 cm in
   its first step of a sixtieth of a second, and a tube's liquid was drawn where the lab's last step had it. A vessel's has long
   been drawn arriving (Stage 666); a tube's was not.
2. Lifted, a vessel is the hand's once it has risen by half its width (Stage 557); until then it is on the bench's layer, and what
   stands in it rises with it. Tubing does not: it is laid on the bench. The beaker's floor went up through the tubes, and for three
   frames what of each was in the beaker was not in the picture.

**Now.** Each end of each column of liquid in a tube goes to the lab's place over 0.3 s of the screen's clock (`ARRIVE_S`), each
change for itself, so that a clock run fast is never further behind than that. A column that is new opens from the end it stands at,
or its middle; one that is gone closes there (`Ui::Impl::note_tubes`, `tube_drawn`). A vessel with tubing dipping in it is the hand's
from its first movement, the tubes behind it (`lift_need`).

**Every tube**, a thermometer's stem and a hose too: its thread is drawn up to 0.3 s behind the lab's. What is read of it is the lab's.

**Not changed.** The lab, and every reading. No digest.

Tests: `test_tube_eases_1911.cpp`: the 1 mm tube's column by the truth's pixels, a sixtieth at a time, as it drains; the finest
tube's column over the water in the first frames of the lift; `capillary` walked from step 2 into 3.

passes on base: tubes: with the beaker taken from under it at a person's pace, a tube's liquid goes down over many frames to where the lab has it (Stage 1911): at 60 frames a second the lab's own steps in the 1 mm tube are 0.24 cm at most, about 6 px by its scale here, and the stage's 5 px, both under the case's limit (a fifth of the way). It holds that the easing neither stops short nor jumps at a person's pace; what fails on main is the walk's case (steps 2 and 3, by 63.3 and 103.1) and the lift's.
