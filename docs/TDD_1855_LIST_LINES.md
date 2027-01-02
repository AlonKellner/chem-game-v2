# TDD 1855: the list's lines stand apart

Playtest's picture round of 2026-12-31: in the puzzles' list the summary of puzzle 1 ran into its section's title, puzzle 3's too, and
the line that counts the solved lay half under the tabs, as did the "in order" button. The list cut its texts by their letters' count
and set them at fixed places; nothing was measured.

| where | before | now |
|---|---|---|
| the line that counts, and "in order" | under the tabs' feet | between the tabs and the search |
| a summary's first line | 112 letters, over the section's title | the row wide, under the buttons, as the font measures it |
| a summary's second line | 112 letters, over the minutes | left of the minutes or the section's title, "…" where more is left out |
| the minutes, the section's title | at a fixed place in the row's middle | at the row's right end, left of "summary" where that stands |
| a title, a pack's name | as long as it is | cut with "…" before the next thing in its line |

The experiments' list is painted by the same lines and is mended with it. Sizes, colours and the rows' height stay: look B's menus are
a stage of their own.

Test: `test_list_lines_1855.cpp` reads both lists from their first row to their last (the puzzles none solved, in order, and all
solved): no text on another, on a button not its own, or out of the panel. The order's button, the search and a row are worked by a
hand at a person's pace.

passes on base: list lines: puzzle 1's summary is told whole, and the line that counts stands between the tabs and the search (Stage 1855): it holds what the stage must not cost: the cutting of long summaries leaves a short one whole, and the moved button and field leave the line that counts where it was clear.
