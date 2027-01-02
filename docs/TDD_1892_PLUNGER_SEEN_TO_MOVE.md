# TDD 1892: a syringe's plunger is seen to move

Main's SM1 walk (run 53114484005) has four rows of 10.5 on the eye by a syringe's plunger: `henry` 2, `effusion` 8, `syringes`
3 and 4. (`heating_curve` 4 has the same value and another cause: it stands.)

**Cause** (traced in `henry`). The carbon dioxide, over the room's pressure, flings its plunger out: by the lab's own law (its
friction, its drag) some 35 px of the screen in a step of 25 ms. The picture had the whole step's way at once, at its end.
Liquids, heaps and colours that change in a step are eased (`note_flows`); the plunger was drawn as the lab had it.

**Now.** It is drawn from where it was last seen to where the lab has it, evenly, over 0.05 s of the screen's clock, begun
again from where it is seen at each step that moves it. It is grasped where it is drawn.

**Not changed.** The lab: no digest, no reading. What it costs: a hand's push is seen up to 0.05 s late.

Tests: `test_syringe_lab.cpp`, by the hand at a person's pace: pushed in to 50 mL and let go, its plunger goes out by 2 px a frame at
most (11 of its 21 without the easing), and is taken hold of on its way where it is seen. `test_sm1_rows.cpp`, `henry`'s first
moments (three jumps before, none after). Walked again: `syringes` 3 and 4 and
`effusion` 8, SM1 holds.
