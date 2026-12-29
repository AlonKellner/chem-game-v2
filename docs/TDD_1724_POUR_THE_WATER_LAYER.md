# Stage 1724: puzzle 4 is solved by pouring the water layer off by the right-hand bar (the user's play note 10, 2026-12-27)

**Why:** the user, 2026-12-27 (play note 10): "'No room for water' is confusing. Pouring gently should not be a thing anymore, let's just make
it a pour which targets the layers correctly. The chalk is a layer of solids at the bottom. Once we have the evenly spaced layer bar this
will be trivial, pouring just one layer, leaving the other, their sizes are irrelevant." Stage 1678 gave the bar its layers' column; this
plays the puzzle by it, at a person's pace, and finds what the goal did not allow.

**Found:** a hand's pour of cup A's water layer, the pointer on the layers' column at the line above the chalk (the line snaps), leaves
the chalk (0.945 g in A) and brings 69.64 g of water to B, but the stream drags **0.053 g of the bed's top** over with the last of the
water (the scripted `pour all` drags none: it is no stream). B's goal said chalk at most 0.02 g, so the intended pour did not win
(same 0.053 g at 628-655 px, waiting 120 s first changes nothing, a line higher in the water leaves water in A and no chalk in B).

**What changed**
- `data/puzzles/no_room.json`: B's chalk term is at most 0.08 g (a pinch the stream drags, 1.5 times as much as measured; a tenth of a gram
  tipped out, Stage 1667's road, is still no win). `data/sources.json` says why.
- `data/puzzles.json`: puzzle 4's third hint and its explain no longer say "gently": they say to pour just the water layer, aimed by the
  right-hand bar at the line above the chalk.

**Not done, named:** puzzles 6 and 7's hints still say "pour gently" (a slow pour for a settling cloud): a rewrite for each belongs with its
own goals review; the pour's gentle control is Flow's to remove.

| Phase | What | Test (`test_puzzle_no_room_layer_1724.cpp`, at a person's pace) |
|---|---|---|
| 1 | the water layer poured by the bar's line above the chalk leaves the chalk in A, the water in B, the pinch under 0.08 g | "puzzle 4: at a person's pace, the water layer poured off by the right-hand bar ..." |
| 2 | then the acid onto the chalk: both goals | the same case |

Fail first: on main the case fails on `water_kept` alone ("B holds 69.64 g of water and 0.053 g of chalk"); `chalk_gone` holds.

**Records:** the walk's records do not move (the scripted pour drags no chalk); no digest moves.
