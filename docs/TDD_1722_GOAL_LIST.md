# Stage 1722: the goal list (design B, round 2: rows with #n labels)

Design and pictures: `evidence/designs/goal_list/` (README, goals_table.md). Built over parts:

| part | what | test |
|---|---|---|
| 1 | `Goal::label` (<= 40 characters; 91 goals labelled; a secret bench keeps its name); the strip is a list: rows 312 x 22, 2 apart, a #n pill, the label, a small bar, a tick or cross box; a vessel's and a person's goal are rows too | `test_goal_strip.cpp` |
| 2 | hover card: the goal's label, each term with its limit, what is there now (round 4) and its state beside its row, eased over 0.15 s (SM1) | `a hover card` |
| 3 | the row's vessel lit in orange with the card; a double click on a vessel goal's row eases the view to the vessel (a single click moves nothing) | `a double click` |
| 4 | the old goals pill is not painted (its goals are rows); the lost mark of puzzle 2a is read off the row's box; the card's step 2 says "pour C back into the oil-and-water cup" | `test_puzzle_2a.cpp`, `test_puzzle_next_1670.cpp` |

## Not in this stage (owed)
The #n pill on marks, gear and health bars; a sweep of long lists at every zoom; pictures from the final commit. The row tells its state by bar and box (the state words "open", "NN %" are the hover card's).

## Fail-first
passes on base: at a person's pace: nothing of a lost goal appears or vanishes in one frame (Stage 1644): its only change is that it no longer asserts the chip's "open" word (rows carry no state word now); the other readings in it are unchanged and held already on main.

## Review round 1 (Opus, aa03389a3), mended

- Double click: the view is now truly eased over frames (`goal_view_on`, most of the way in about 0.3 s); the test counts part-way frames and the final distance from the room's middle.
- `lighter` label reworded to "2 g lighter, 49 g water kept" (the calcium term, 0.045 mol, is left out of the label on purpose: "chalk dissolved" would give the third hint away) (round 3: the chalk is the calcium term, not an amount of chalk in the cup); the loader holds a label to 40 characters, not 48 bytes.
- A vessel named by a goal on a secret bench tells open / not met / met alone (no live count of terms); a goal read in a slot keeps its count (Stage 1513). A goal of the person shows not met / met, never "0 %" (`goal_judged`).
- (superseded in round 4: no row's words are cut; the list is as wide as its widest label.)
- Moving from row to row crossfades the cards (the leaving one fades while the next comes in); tested frame by frame.
- Dead pill code and the stale words removed.
- Checks judged less: the on-screen 60 % draw check was dropped with the pill's own drawing (rows' bars are tested by their element values); the "open" word check is the row's value, tested in `test_goal_strip`; the repainted-pill check looks for the short label because the pill is gone (its full name is now checked absent); the notices-panel case in `next_under` is covered by the rewritten 1670 case, and its notices branch is back in `next_under` (review round 3: an opened circuit moves the list right, under the notices panel's edge).

## Review round 2 (the inbox's rulings, q1969), mended

- The share is held as drawn: `test_goal_strip` reads the red row's bar fill (0.6 of 40 px, within 2 px) and the hover card's "#1: 60 %", gone again when the pointer leaves.
- `most_open` and the "open" word reading are deleted from the 1644 chip case; the box's crossfade is held by "the goal row's box eases its lost mark" (`test_puzzle_2a`), which takes the box's strongest alpha, its part-way frames and its jumps.
- The notices branch of `next_under` is taken out: the list is one column, and a sweep over every shipped puzzle with Supplies pinned open (`test_puzzle_next_1670`) shows the button never stands at or beyond the panel's x 1340 (and that no list has over 24 rows).
- The gear goal's element is REQUIREd before it is read.
- A player's zoom, pan or grab ends the double click's easing at once (the view that is not the one the ease set last is the player's); tested for a zoom and a pan.

## Review round 3, mended

- Labels made true to their terms: `two_small_cups` "salt beaker empty" / "saltpetre beaker empty" (the term is the supply beaker holding at most 0.02 g, not a dissolving); `without_a_bubble` "all of both in A, no gas lost" (the terms are bicarbonate and chloride ions, and a number would name the product); `lighter` "2 g lighter, 49 g water kept" (the calcium term, 0.045 mol, is left out of the label on purpose: "chalk dissolved" would give the third hint away).
- `goals_table.py` now reads each goal's shipped `label` (40 characters at most) and holds it to its terms; the terms a label says in words, or leaves out on purpose, are named in its `WAIVED` (each held to its words by `WAIVED_WORD`), and a goal of upper limits alone has its label read against them in `AT_MOST_REVIEWED`.
- The notices branch of `next_under` is back (one line); an opened circuit moves the list right (`goal_strip_x`).
- A row's element carries its label with the goal's name (a screen reader hears "0.3 g rust, no zinc white" too); `GOALS_PILL_AT` and GAME_SPEC's "goals' pill" are gone.



- Stage 1750 (main merged): the goals' labels are part of a bench's mark, so 57 of the written puzzles asked to be compared again; the only change to any bench is a `label` on its goals, so each was stamped again as it stood (`says` and its allowance kept), by `written_puzzles.stamp`.

## Review round 4 (the inbox's rejection of request 1986), mended

- **What is built**: one column of up to 24 rows (`GOAL_CHIPS_A_COLUMN`), not two columns; the list is as wide as its widest label in the screen's own font (`goal_chip_w()`: 42 px + `typeset::width(words, 13)` + 70 px, never under 312 px). No row's words are cut with "...".
- Held by `every shipped puzzle's every goal row shows its label whole, inside its box, none ending in "..."` over every goal of every bench in `data/puzzles.json`. Mutant: `goal_chip_w()` returning 312 fails it (9 assertions).
- The hover card tells the label, each term with its limit ("calcium_ion ...: at least 0.045 mol"), what is there now ("now 57.9 g total mass ...") and the state; a secret bench keeps its name and state alone (`the hover card tells the label, each term ...`).
- Pictures of the built screen (Godot play, real pixels): `inbox/pictures/stage1722_row_card_lit_1920.png` (row, card whole, vessel lit), `stage1722_met_1920.png` (a goal reached), `stage1722_widest_label_1280x720.png` (`pink_saved`, the widest label, whole, at 1280 x 720), `stage1722_row_card_1280x720.png`. Storage is shut in all. A part-way goal picture is not owed here: the bar's fill is read by the existing bar test.
- Review of round 4, mended: the person's bars read in % ("99 %", not millilitres); a small amount keeps its digits (4.5e-06 mol, not "0.00000"); the card's "now" is withheld where `card_values` is false; a real test over a secret bench and a `card_values: false` bench (no "now", and on a secret bench no limit); GAME_SPEC's list and card wording says what is built.
- Round 5 (review PASS with minors, mended): a yes/no term (worn, on a mark, in the hand) reads "yes"/"no"; a bar shows a tenth of a percent where it is not whole (98.5 %); the state-line check wants the card's own `#k: ` line; CHANGELOG and the table's part 2 say what the card holds.
- Owed (left in round 5): the card says a term as "name: value" with a mark by its label ("on mark A"), with the other terms' wording; the card now reads "now no on mark spot_a".
