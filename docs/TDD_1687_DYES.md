# Stage 1687: the first puzzles' liquids wear real dyes (the user's note 6, 2026-12-27)

**Why:** "the oil and the acid look the same as water in 'The top layer first'": three clear liquids in three cups, told apart only by
their labels, in the puzzle where the player is learning the basics.

**What I chose (Judge: bromothymol blue and iodine, real and in the table; scope puzzle 1 and at most two more, none whose point is finding
out which liquid is which):** puzzles 1 (`pour_apart`) and 2 (`one_cup_short`): the acid carries bromothymol blue (orange at its pH 0.09),
the water carries the dye made basic by dissolved bicarbonate (sodium ion and bicarbonate ion, pH 8.3: blue), the oil carries iodine
(red-purple, as in cyclohexane). Each label names its dye ("hydrochloric acid (bromothymol blue)", "oil (iodine)"). Not chosen: a tracer dye
such as methylene blue or a Sudan dye (not in the species table; a new species wants sourced spectra: Chem's), and the dye alone in the
water: plain water is pH 5.6, where bromothymol blue is yellow, near the acid's orange (measured, runs of 2026-12-28:
water+dye yellow, acid+dye orange yellow, water+dye+bicarbonate purplish blue, oil+iodine red or reddish purple).

**Tests:** `test_puzzle_dyes_1687.cpp`: at the start of puzzle 2 and at the end of both puzzles' solutions, every two cups have a different one (and the water's is of blue, purple or violet, the acid's of orange or yellow, the oil's of red) of the 29 colour names (the goals' own `colour` quantity; an item's colour is read only through a goal, so each cup's name is found by asking the 29 names six goals at a time); the dyed items' labels name the dye. The goals read species and ions, not colours, and are unchanged; PZ1's solutions are unchanged and pass.

**Left out:** a pour the goal accepts can lose the blue: puzzle 2's water cup may hold up to 1 mmol of chloride, over its bicarbonate (3e-4 mol, four times the 8e-5 mol an oil poured off the acid carries; a careless acid pour beyond that turns the water yellow, near the acid); puzzle 1's label cannot name the bicarbonate too (a label is 40 characters at most, "oil (iodine) on water (bromothymol blue)" fills it);  the margin between two liquids' colours (CIE Lab distance: no reading of it is public, the names are the held test); a wrong pour's colour (not measured); the drawn picture itself.

**Records:** none.
