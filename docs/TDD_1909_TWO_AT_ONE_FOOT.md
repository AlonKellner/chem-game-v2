# Stage 1909: two things at one foot, both names whole

**Why.** "A pinch of each", solved: under the first rectangle stood "table..." with empty bench on both sides. The same happens to the salt's cup put under a tap
(Stage 1854's still). The user asked for whole labels; the Judge asked for one rule for both (request 2345).

**What was wrong.** A label stands under its own foot with its line straight. A jar in its rectangle has the same middle as the rectangle, so the second of the two
labels cannot. It was put beside the first, its line slanting, and looked right; but it was counted as having found no place. So every goal label on the
screen was made short, then the longest name among the failed was cut, pass after pass, until both stood under the one middle.

**What changes** (`ui_labels.cpp`, `follow_labels`), for two things whose middles are within 24 px:

- what stands in a rectangle has its label straight under the rectangle's name and goal, so every rectangle reads down alike: its name, its goal, its jar;
- any other second thing may stand under the first too, their lines one; where neither place is free, beside it, its line slanting, between the neighbours' lines;
- none of these counts as a failure, so nothing is cut for it. Where there is no room there either, what was done before is done still.

The first try put the second label at the side always. The names were whole, but the three rectangles had three layouts, and one "powder" stood nearer the next rectangle.

GAME_SPEC §13.10. No digest is touched: it is the screen's alone.

## Tests

`test_label_pairs_1909.cpp`, both fail on main's placing ("table..." drawn, "table salt" not):

- the three jars in their rectangles, at the opening view and the whole one: every name whole, no label on another, and at the opening view each jar's under its rectangle's;
- at a person's pace: the three carried there one after another, a second each, and the same asked.

Measured by hand on Stage 1854's tree, old placing against new: its 200 shipped benches as they open, in both views, have the same cut names and the same short goals.
Two of its benches have a tap: "Too much salt", the cup at nine places, and the small jug's, the dish at 26. At the one place of each where a name was cut ("table...",
"wet...", the vessel's middle on the sink's) it is whole with this rule.

**What this does not test.** The tap's case is not in a test here, for its bench lands with 1854.
