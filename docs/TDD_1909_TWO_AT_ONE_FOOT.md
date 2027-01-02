# Stage 1909: two things at one foot, both names whole

**Why.** "A pinch of each", solved: under the first rectangle stood "table..." with empty bench on both sides. The same happens to the salt's cup put under a tap
(Stage 1854's still). The user asked for whole labels; the Judge asked for one rule for both (request 2345).

**What was wrong.** A label stands under its own foot with its line straight. A jar in its rectangle has the same middle as the rectangle, so the second of the two
labels cannot. It was put beside the first, its line slanting, and looked right; but it was counted as having found no place. So every goal label on the
screen was made short, then the longest name among the failed was cut, pass after pass, until both stood under the one middle.

**What changes.** For two things whose middles are within 24 px, standing beside the other is a place like any other (`ui_labels.cpp`, `beside`), as near its foot as it
can be, between the neighbours' lines. Nothing is cut for it. Where even that finds no room, what was done before is done still.

GAME_SPEC §13.10. No digest is touched: it is the screen's alone.

## Tests

`test_label_pairs_1909.cpp`, both fail on main's placing ("table..." drawn, "table salt" not):

- the three jars in their rectangles, at the opening view and the whole one: every name whole, no label on another;
- at a person's pace: the three carried there one after another, a second each, and the same asked.

Measured by hand, old placing against new: the 203 shipped benches as they open, in both views, have the same cut names and the same short goals. The tap's bench is not
on main yet: on Stage 1854's branch the cup stood at nine places, and the one where its name was cut (its middle on the sink's) has it whole with this rule.

**What this does not test.** The tap's case is not in a test here, for its bench lands with 1854.
