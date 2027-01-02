# Stage 1854: a tap and its sink in two puzzles

**Why:** the user, 2026-12-27: "In any puzzle where there's a large amount of water available and having infinite water won't change the puzzle, I want a tap
instead"; 2026-12-31, of "Rinse, and rinse again": "it's a puzzle that needs a tap and sink instead of two beakers"; 2026-12-29, of "Too much salt": "a beaker 90% full
of salt", the goal "closer to 45g dissolved salt", down the sink. The first of two or three groups; the table of all 80 is question 2301 (8 get a tap).

## What changes

| puzzle | before | now |
|---|---|---|
| Too much salt (`too_much_salt`) | 10 g of salt, two cups of 20 mL of water | 49 g of salt in a 50 mL beaker (its bed at 45 mL), a tap over its sink; 45 g down the sink, dissolved (17.7 g of sodium at the drain) |
| Rinse, and rinse again (`small_jug`) | a jug of 75 mL, a waste beaker | the tap over its sink; a second goal, at most 100 mL of water down the sink, and a mistake card when it is passed |

- **The limit of 100 mL.** Left running over the dish the tap rinses the sand by itself: under 1 % of the salt after 116 mL or more. Five rinses by hand use 67 mL, six 80.
- **Its row** says what has gone so far: "no more than 100 mL of water used: 67 mL" (`goal_row_words`, for a limit on the measure `spent_g`: what stands in the sink and what has gone down its drain. The drain alone let the tap wide open win for a moment, its water still in the sink); it keeps its width as
  the figure grows.
- **The card** ("more than 100 mL of water was used") asks what the two cards of Stage 1848 on this bench asked, which spoke of the jug and the waste beaker. They are gone with them; `test_mistakehints_1848.cpp`
  plays the tap left running, and two rinses, in their place.
- **No limit in "Too much salt".** A tap left running over the unstirred beaker wins it too, in about half a minute (said in question 2301).
- **The sink says what it is** (the Judge, 2027-01-02; `ui_labels.cpp`). A goal judged at a tap wears its label as a vessel's does, under the sink; until now only the checklist told it
  (GL1, `test_goal_labels_seen.cpp`, failed on both puzzles: found in Stage 1877's run, left out of this stage's first ask). In a puzzle the sink has its name on a plate. "Too much salt"'s row
  and label read "45 g dissolved salt, down the sink".
- **The view takes in the sink** (`fit_box`, `ui_notebook.cpp`: a fit's box alone, so a free bench opens as before, `test_ui_tap_held.cpp`). A fit counted what hangs of a tap alone, so the sink stood at the screen's foot and its labels were pushed up over the pillar (seen in the
  first stills). Counted to its sink, the band for labels that the opening keeps under the lowest thing lies under it. The opening is 3.06x where it was 3.3x.
- **The lab:** a bench's spoil may name a water tap, as a goal does since Stage 1682 (`lab.cpp`).

## Played by hand

Both from start to win with the pointer, by text at a person's pace (`tools/play.py --hand`, 2027-01-02, Stage 1894 in):

- **Too much salt:** filled to the brim by the bar, stirred 40 s, settled 30 s, poured down to the bed's line on the pour's bar: won in four fills (6, 41, 88 %, met). Tipped out salt and all, the goal
  stands at 20 to 44 % with the cup empty; the salt lies in the sink, which only the details tell, and the tap run for a minute wins. No card: nothing is lost.
- **Rinse, and rinse again:** stopped just over the sand, seven rinses, 67 mL. Stopped at its very edge, a few grams of sand go with the water and the sink does not give them back (the waste beaker did): the
  puzzle could not be won, and nothing said so. Card `sand_gone` now does: less than 15 g left in the dish. Its margin: of the 20 g the careful hand lost
  0.001 g in all seven rinses (the journal replayed, the save read), 5 g from the limit; the pour to the edge lost 8.1 g in two.
- Seen, and main's own: a cup two squares wide, taken hold of exactly at its middle, may be put down one square to the side.

## Tests

- `test_puzzles_1854.cpp`: the fills counted, a longer stir dissolves no more, solid salt stays behind and does not count; rinses by 1, 4, 5, 6 and 7; the tap left running at three openings spends its
  water before the sand is clean.
- Taken out of main's tests, replaced by those: "puzzles: 11, too much salt: in one cup nearly 3 g stay" (`test_puzzles.cpp`) and "puzzles: 9, clean sand from a small jug"
  (`test_puzzles_1762.cpp`): the cups and the jug they pour from are gone.
- `test_goal_share.cpp` took "Too much salt" as its sample of a solid that dissolves in the goal's own cup: it reads that bench from `native/tests/data/too_much_salt_two_cups.json`, main's file
  unchanged. No check in it changes.
- `test_puzzle_fit_1725.cpp`: a tap's box is what hangs, its pillar down to the bench and its sink (6 x 11 squares), not the 4 x 2 that hang: nothing stood on a puzzle's bench with a tap before. Counted
  as 4 x 2 it made the least rectangle one that no tap fits in. The limit (1.2) is unchanged.
- "Too much salt" opens at 3.06x, not 4x: its floor in that file is 3.0. The tap stands 12 rows high to its sink, and the view takes all of it in. `test_goal_strip.cpp` reads the new row with its "0 mL".

Run on main without the stage (`make fail-first`, 173e5d0fd): six of the eight cases it adds or changes fail there. The other two are main's own, which hold every puzzle and only follow this stage's benches:

passes on base: goal strip: every shipped puzzle's every goal row shows its label whole, inside its box, none ending in "..." (Stage 1722): it only learns to read the new row with its "0 mL", and main has no such row
passes on base: a laid-out puzzle opens at its floor zoom and its labels stand clear (Stage 1725): its floor for "Too much salt" goes from 4.0 to 3.0, where the tall tap puts it; main's bench has no tap and opens at 4
