# TDD 1944: the periodic table shows its structure

The user, 2027-01-02T09:47:24Z: "The periodic table should have colors or other common periodic table indicators which help understand its
structure"; of the three ways drawn, 10:09:31Z: "Colour the whole tile, and yes to the hidden element hints". The colours and the
indicators are this stage; the hints of a hidden tile are the next.

**What is told, and from what.** A tile's family is its place's alone (`family_of`), so a hidden tile's colour tells nothing that its place did
not. Every word of a head's card is made of elements found (`column_told`, `period_told`): the names, and the charges of the ions the game
has in water. How many are hidden is told, as the table shows that anyway. A test walks every head by the hand, and the weights, with
most of the elements hidden, and looks for the name, the symbol and the weight of each hidden one in all that is drawn and told.

**The names** are the Red Book's (IR-3.5, `docs/DATA_SOURCES.md`). Groups 13 and 14 have no approved name and share one tint.

**The tints.** The first drawing's were as little as 0.013 apart to some eyes. The rule was written first (GAME_SPEC §13.33), then nine tints were
sought by computer: families that touch 0.0909 apart at least, any two others 0.0455, words on each 10 to 1. A word keeps its ink while
another head is lit; the first version faded words with the tints, and they fell under 4.5 to 1.

**Room.** Heads, buttons and card need 220 px more of the page's height. The first version made the body's least rectangle taller by
them, and a low panel said "too small" where main shows the table. So they stand only where the body has room, and the least is main's.

**Left out.** A view of the densities was drawn and is not built. The look at 1280 px wide is the scale's, as every panel's.

Tests: `test_periodic_structure_1944.cpp` (families, the tints' rule and that it fires on the first drawing's, the names, what a head tells,
the weight's scale); `test_ptable_screen_1944.cpp`, by a hand at a person's pace (heads and card, nothing hidden is told, the weights eased).

Main's tests changed: the notebook's table stands 108 px lower under its heads, and its pin is made again (`test_reference_body_pins.cpp`; the
four other pins are as they were); the least rectangle is read from a tab with no heads (`test_reference_body.cpp`); Tab passes the heads' stop,
which is looked for, before the first slot (`test_periodic_table.cpp`); RB1's check measures a turned word upright, and its self-test has a
turned word that sticks out (`reference_hand.hpp`, `test_reference_body.cpp`).
