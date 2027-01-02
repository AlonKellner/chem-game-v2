# Stage 1921: every puzzle's vessels say what they hold

**Why.** The user, 2026-12-27: "The vessel label should always be visible regardless". The test that holds the rule read 33 puzzles written by hand, and opened each
bench by itself, as an experiment, where a plain name is not written under the glass.

**What was wrong in the first count.** Opened by themselves, 51 benches showed 192 vessels without a label (inbox request 2404). Opened from the puzzles' list, as a
player does, plain names have been written under the glass since Stage 1790, all but those of mere glassware ("cup", "density jar"). That left 25 vessels on 8 benches:

| Vessels | Puzzles | Now under it |
|---|---|---|
| the density jar, with 50 mL of water | same_room, same_weight, heavier_for_size | water |
| 21 cups the player is to find out | heavier_water, acid_water_base, four_clear_cups, two_dyes | clear liquid |
| the tall glass | bead_hangs | bead |

The cups' word is the Judge's (2027-01-02): it says what is seen, the same under every one, and gives nothing away. Names, hints and goals stay as they were. Stage
1790's rule in the code stays too: an empty cup still has no name under it.

**Room is a row's** (`ui_labels.cpp`). A plate's words were cut to the room between the vessels at its left and right, however far below or above they stood: with the
cups' labels in, "second dye: red in acid, yellow in base" lost its words to cups half a screen under it, and two jugs of four_clear_cups to the cups below. Now only
vessels whose feet are within 160 px in height count, as far as a label hangs under a foot. What would really meet is still found by the placing itself.

**A neighbour is cut only where that helps.** A plate that finds no place had the plates next to it in the order of the screen cut as well, whatever their row or
distance: zoomed out, "caustic soda" on a jug was cut for the cups' row under it. Now only one in its row, no further off than both are wide. (Pack saw the same in
"Green" with its tap, where "strong caustic soda" is cut for the sink's label far to its right; it is to be looked at once Stage 1868 is on main.)

**Not reached.** Zoomed out to the whole room, the six cups of acid_water_base stand 60 px apart at the foot of the screen, and "clear liquid" is cut there, as the
plates of most benches are (`crowded` in test_labelwords_1815.cpp, which reads names alone and so does not see it). `two_dyes` leaves that list: its names are whole now.

## Tests

`test_puzzle_labels.cpp`, over every puzzle of `data/puzzles.json`, opened from the list, at its opening view:

- a vessel that holds anything says so in a label of its own, with no list of exceptions; a goal's label no longer counts for it;
- what a vessel is given to say is written whole. The layout is one plane scaled to the window, so this holds at 1280 wide too.

- `test_puzzle_labels.cpp`, at a person's pace: in "Two questions, one answer" a cup is taken up, carried out over the tubes and back, and put down a square further. All the way
  the second dye's long label on the shelf stays whole, and at the end six cups say "clear liquid", the carried one's under it.

passes on base: puzzle labels: at the opening view what a vessel is given to say is written whole (Stage 1921): a guard: main's benches, which lack the labels this stage adds, keep it; nothing checked it, and the new labels are held to it from now on.

passes on base: puzzle labels: no declared label on any puzzle bench says what is wanted (Stage 1292): it reads every bench of the catalogue now and not a list; main's benches, those the list left out too, keep the rule.

## The Judge's rulings on the changed tests (request 2475)

Main's check that each vessel wears a label of its own (`unlabelled`) stands letter for letter. The stricter reading is a second check beside it, `goal_alone`: no vessel that
holds something wears a goal's label alone. It fires on "cloud" with its cloudy cup's labels taken off and its goal asked of that cup. A puzzle opened from the list as a
player opens it is `tests/support/puzzle_opened.hpp`.
