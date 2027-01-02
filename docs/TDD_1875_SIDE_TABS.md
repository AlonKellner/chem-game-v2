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

**Mended on the train** (2027-01-02, run 53279675194: `structure_cards.3` failed). `look_b_from` painted every drawn line of ink in the
links' blue, so a substance's page had its structure's bonds blue (#1f6ba5) beside letters of dark ink, and a formula's fraction bar blue
too. A line of ink is now look B's ink. `test_structure_cards.cpp` looked for the dark card's light ink (e6e6e6) on the page: `bonds_in` takes the ink it
looks for, and the page's case gives it `look_b::INK`; the small cards' cases, the count of lines, the opacity and the lengths are as they
were. The stage's gate had left this entry out.
