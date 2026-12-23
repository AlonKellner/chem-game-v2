# Stage 1047: the screen tells the truth

## 1. Why

Playtest's rounds 3 and 4 (2026-12-23, journals in `~/Library/Caches/chem-game-v2/play/`) found the screen saying what
was not so, or not saying what was:

| Found | Journal | Cause |
|---|---|---|
| demo step 28 ("An alarm ... onto a free square"): a part set where the monitor stood answered "Not now. The tutorial asks: ... a free square" about eight times; the player gave up | r-demo, dem6 | `guided_signal_drop` (and `guided_drop` for an item) refused any square something stood on with `not_now()`, never naming it |
| the monitor's quantity: a volume's measure button named "purity", beside purity's own | dem8 | `measure_name` had no case for `ml` (nor `rests_ml`) and fell back to "purity"; drawn so on the screen too |
| record buttons named "B is" (metal_unknown), "grow less soluble" (alkaline_earths) | p-metals, p-earths | `record_buttons()` kept their rects under a report drawn in the readout's place; the element tree read the report's text under them |
| a flame's colour told nowhere in words: the flame tests (qualitative, flames) can't be done by who reads the screen | | the element tree told a burner's state, never its flame's colour |

The square 34,24 Playtest's report called free was never pressed: the journal's three presses were all at the monitor's
square; 34,24 lay below the screen at that view.

## 2. What changes

| | Before | Now |
|---|---|---|
| A part or an item set on a taken square, in a step that asks a free one | "Not now. The tutorial asks: ..." | "\"monitor\" stands there: set it on a free square. The tutorial asks: ..." (an item where the step lets nothing be set aside) |
| A measure's button | `ml`, `rests_ml`: "purity" | "volume", "settled to"; any other its own key, never another's name |
| Record buttons under a report | in the element tree, named by the report's text | none: the report is drawn in their place |
| A burner whose flame its metals colour | its state | its state, and "its flame coloured <name>": its metals' glow (as the flame draws it, Stage 82), brought to a lightness of 70, named by `colour_name` (ISCC-NBS Level 2, Stage 922's names) |

## 3. Tests (`native/tests/game/test_screen_truth.cpp`)

- demo step 24, the alarm's editor: every measure's button named its own, the volume's "volume".
- demo step 28: an alarm dragged onto a square something stands on: what stands there named, and "free square".
- standard_addition step 1 at a person's pace (the inbox, request 909): the spectrophotometer taken up, carried to a
  vessel's square and let go: refused, the vessel named; carried to the step's free square: set down, the step passed.
- oil_and_water's report, the details open on it: no `record:` element in the tree.
- flames step 5, sodium in the flame: the burner's element says "its flame coloured orange".

The four of words fail on main (run 51424302271, their file alone on main: red by design): two buttons named "purity"; "Not now"; five record buttons under the report; no flame colour.

## 4. Left

- A word when a vessel stands too far above a flame to be heated (Playtest, magnesium_oxide step 6).
- The demo's burner set under a flask on row 26 stands on row 28, below the opening 2x view (dem4): the view does not
  follow what a gesture sets past its edge.
