# TDD 1934: a stirring begun turns its liquid's vortex from nothing

GAME_SPEC §11 "A vortex" (SM1). A test alone: the code is Stage 1906's.

**What was wrong.** A stirrer clicked on, the liquid's vortex deepened by up to 5.1 mm in a sixteenth of a frame: the lab steps its
swirl's energy, and the vortex is its cube root, steepest at nothing. `hardness` 9 changed at once three times, by up to 42.9.

**Done.** Stage 1906 (`Flowing::Spin`) has the vortex follow the lab's by the screen's clock. This stage had a mechanism of its own
for it (`note_whirl`), signed and then taken out again: one vortex, one mechanism, and 1906's is the more general.

**Held.** `test_vortex_eased_1934.cpp`: a stirring clicked on by the hand at a person's pace, each frame in sixteenths; the
vortex never moves by more than 0.3 mm in one.

| | before Stage 1906 | with it |
|---|---|---|
| most the vortex moves in a sixteenth of a frame | 5.1 mm | 0.12 mm |
| `hardness` 9 walked | 3 at once, by up to 42.9 | SM1 holds |
| `size_by_settling` 5 walked | 1 at once, by 10.9 | SM1 holds |
