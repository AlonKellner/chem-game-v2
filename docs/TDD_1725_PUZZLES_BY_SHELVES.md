# Stage 1725: puzzles laid out in shelves, and a check that holds the layout (the user's play note 5, 2026-12-27)

**Why:** the user, 2026-12-27 (play note 5): "Most levels arrange their vessels horizontally. I want to use the vertical space. Try to make all
puzzles fit their vessels on the smallest possible screen ratio rectangle on the grid."

**What the lab does with height (measured, Stage 1725)**
- A thing's square (`at`) is where it hangs: no gravity. A beaker put at row 7 stays at row 7 and is poured from and into as at row 23 (the
  floor is the grid's bottom row's plate; a footprint's bottom is at row 29 for a thing standing on it).
- A spill or an overflow above another vessel does not land in it: acid poured on a full cup at row 7 over cup B at row 22 sent 10 g over the rim
  and cup B held 0 mL: it goes to the floor's puddle (GAME_SPEC §6 "the floor's puddle").
- A burner heats what stands over it (what the player puts there); nothing is placed over one in the layouts.

**The measure** (`test_puzzle_fit_1725.cpp`; a stack is a funnel over what it drains into, not shelves that touch): the area of the smallest rectangle of the bench's ratio (28:15) round
every thing on the bench, against the least area these sizes allow: the best of k = 1..5 shelves, a shelf as tall as the tallest stack (a funnel
over its flask) and a square between neighbours. The limit is **1.2**, set before any layout; today's puzzles stand at a median of 1.6 and 54 of 70
files over it. A puzzle not yet laid out stands by name in `UNMOVED`: the list may only get shorter (a name that passes is an error).

**What the user's wish is worth: the opening zoom.** The game opens a puzzle on the rectangle round all its things plus a quarter, centred, no closer
than 4x (GAME_SPEC §13.1, Stage 290; Judge's correction: it is not the whole grid), so a smaller rectangle does enlarge the vessels. The lab's own first
view, `LAB_ZOOM_PRINT=1 make check LTC="a laid-out puzzle*"`:

| puzzle | zoom before | zoom after |
|---|---|---|
| four_clear_cups | 1.11x | 2.29x |
| filter_hot | 2.15x | 3.05x |
| balloon_full | 2.51x | 3.55x |
| too_little_water | 1.77x | 4.0x (the cap) |

The test holds each at its floor (2.2, 3.0, 3.5, 4.0), and holds the HUD labels of those four clear of each other and of the other things.

**Laid out** (positions only; no goal, amount or limit moves; each rectangle in the middle of the grid's columns, where the bench's edge no longer stops
the camera from centring it):
| puzzle | before (squares, ratio to the least) | after |
|---|---|---|
| four_clear_cups | 55 x 9, 2.9 | three shelves, 26 x 19, 1.19 (limit 1.2, set before the first layout): the five jugs (the stock) on the upper shelf, in an order that is not the cups' below them (acid is over the second cup, the salt water over the last); the cups and the chalk on the middle shelf; the six tubes, the dish and the pans on the floor, the ice bath and the burner at its right end, nothing over the burner |
| filter_hot | 29 x 14, 1.23 | 18 x 14, 1.0: mix, cup, the funnel over its flask, the burner beside the flask |
| balloon_full | 25 x 8, 1.9 | 19 x 8, 1.1: acid, chalk, flask, burner, balloon in one row (one shelf is the least) |
| too_little_water | 35 x 7, 7.2 | 11 x 7, 1.0 |

`tools/relayout.py PUZZLE id=col,row ...` sets squares and nothing else.

**Found, not mended (height in the lab):** a vessel stands where its square says (no gravity), so a vessel on a shelf with nothing under it hangs.
An overflow or a spill from a vessel above another vessel does not fall into the one below: it goes to the floor's puddle (acid poured over a full
cup at row 7 above cup B at row 22: cup B held 0 mL). A burner heats what the player stands over it; no layout puts anything over one (four_clear_cups: the burner has empty squares above it).

**Pour and carry between shelves** (`four_clear_cups: a cup poured into a jug...`, at a person's pace): a cup carried up over the jug of the shelf above
and poured into it, the jug held over the cup of the shelf below and poured into it: both vessels' bars are on the screen (inside 1920 x 1080) at
the opening view, and the liquid reaches the other vessel each way. How high a shelf may be is decided by the bars: a pour from a vessel on the upper
shelf of the three has its bars inside the window at 2.1x.

**Not done, named:** a line aimed on the *receiving* vessel's bar (Stage 1724's `by_into`) and a bed in the receiver. The receiving bar's line sits in the
receiver's own scale; the bed that could be tipped is the pouring vessel's, whose own layers' column takes the drop. Not tried at a person's pace here
(it needs a source with a bed and a hand that aims at the receiver's mL bar); owed to the next stage.

passes on base: four_clear_cups: a cup poured into a jug on the shelf above it, and the jug back, with the bars inside the window (Stage 1725): it holds a behaviour that was already true on main (a pour between two vessels on different rows works and its bars stay on screen); it is here to keep the shelves' heights honest, so a later layout that puts a vessel's bars off the window fails it.

The review (Opus, on 9e0ea6e1d) found the measure judged a layout by its own shelves (touching shelves counted as one tall stack, so four_clear_cups passed at 1.32); the test now counts only a funnel's stack, the layout was made again to 1.19, and `tools/fit_measure.py` (it repeated the fault) is dropped.
