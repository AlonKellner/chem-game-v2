# TDD 1875: the tabs on the screen's sides, and the tables' panel, in look B

The second part of the drawing of question 2302. Supplies, Storage, details and tables are white tabs with blue words; the one whose panel
is open is blue with white words. The tables' panel is a white card with its buttons and its pages: the compendium, the periodic table, the
reactions and the reference tables.

`look_b_from` (Stage 1865) turns the panel as it does the list's: each colour the pages use has its own in look B, a word's by what it
stands on, and no light word is left on a light ground. A picture's own colours stay.

The panels of Supplies, Storage and details are still dark: what stands in the first two is painted under the optics, and they are the next
stage.

Test: `test_side_tabs_1875.cpp`, a hand at a person's pace: each tab at rest, open and shut again, told so to a screen reader; every page of
the panel, each word against its ground (4.5 to 1). `look_b_read.hpp` is the reader it shares with `test_menus_1865.cpp`.

A reader of main's tests reads less: `whites_of` in `test_booknotes.cpp` finds the outline round what is chosen by its white. The tabs are white
now, so the tabs' rectangles join its list of bars, and what lies wholly inside a tab is left out as what lies in a card's bar is; everything else white is still read, and what the test asks of the outline is as it was.

**Mended on the train** (2027-01-02, run 53279675194: `structure_cards.3` failed). A structure's picture stands on a dark inset of the
white panel, and `look_b_from` painted every drawn line of ink in the links' blue, so the bonds were blue (#1f6ba5) on it. A line of ink, and an
equation's arrowhead, now goes by what it stands on, as a word does: on a dark ground it stays as it was, on a light one it is look B's ink. Main's test is unchanged.
A first mend (75a4d824f, never landed) made the bonds dark on that inset, and turned the test to look for it: the still showed it wrong. The
stage's gate had left this entry out. The insets themselves (the structure's, the calculators') are still dark: owed.
