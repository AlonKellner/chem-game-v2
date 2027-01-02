# TDD 1968: what an open panel holds is whole and plain

Four faults seen in Stage 1941's stills (the inbox, 2027-01-02), all on main before it.

- **A Storage slot's asks.** They ran past the slot's edge and read "Cl-(aq) amount (mol) at least 0.03900 mol". A slot now writes the goal list's
  own plain names (`term_plain`) and figures (`plain_zeros`), in lines no wider than the slot as they are drawn (`lines_within`): "chloride ion",
  "at least 0.039 mol". A figure stays with its unit.
- **The parts' pictures.** A part was drawn 68 px tall with its ports' overhang in a picture of 74, so its top was cut. It is now as large as its
  picture holds whole. The pictures' key is 6, so no old one is shown.
- **The glass tubing.** Its picture, clear glass a few pixels thick, was next to nothing on the tile. It is drawn in lines, as the other glass.
- **The help card's shadow.** It had none, as the host drew a shadow at one strength, which would stand at once under a card fading in (SM1). The
  host now gives a shadow the strength of its card's own alpha, and the help card asks for the other panels'.

**Left out.** With Storage open, the labels of cups just above it stand out of their order, and the goal list goes away. The Storage stage replaces
that panel and has both.

Tests: `test_open_panels_1968.cpp`: no word of a slot ends past its edge, none has a formula, a phase or needless zeros; the help card has the
panels' shadow in every frame, those of its fade too; the tubing's two walls are drawn. `test_goals.cpp`: a colour's name may go on in a slot's
next line. The gesture `goal_chip` hears "calcium ion" in the slot where it heard "Ca2+". That a part stands whole in its picture is seen in the stills, not tested.
