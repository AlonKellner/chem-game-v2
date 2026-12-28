# Stage 1687: the first puzzles' liquids wear real dyes (the user's note 6, 2026-12-27)

**Why:** "the oil and the acid look the same as water in 'The top layer first'": three clear liquids in three cups, told apart only by
their labels, in the puzzle where the player is learning the basics.

**What I chose (Judge: bromothymol blue and iodine, real and in the table; scope puzzle 1 and at most two more, none whose point is finding
out which liquid is which):** puzzles 1 (`pour_apart`) and 2 (`one_cup_short`): the acid carries bromothymol blue (orange at its pH 0.09),
the water carries the dye made basic by dissolved bicarbonate (sodium ion and bicarbonate ion, pH about 8.3: blue), the oil carries iodine
(magenta, as in cyclohexane). Each label names its dye ("hydrochloric acid (bromothymol blue)", "oil (iodine)"). Amounts: puzzle 1: the acid
4e-6 mol of the dye; the layered cup's water 5e-7 mol of the dye with 2.5e-4 mol of bicarbonate ions, its oil 2.5e-5 mol of iodine; puzzle 2:
8e-6 mol in its acid, 4e-7 mol with 3e-4 mol of bicarbonate in its water, 3.3e-5 mol of iodine in its oil. Not chosen: a tracer dye such as
methylene blue or a Sudan dye (not in the species table; a new species wants sourced spectra: Chem's), and the dye alone in the water: plain
water is pH 5.6, where bromothymol blue is yellow, near the acid's orange (measured, 2026-12-28: water+dye yellow, acid+dye orange yellow,
water+dye+bicarbonate purplish blue or violet).

**The pictures caught what the names test could not:** the first amounts (2e-6 mol of the dye in the water, 6e-4 mol of iodine in the oil)
passed the names test (violet or purple water, red oil) while both liquids were drawn near black with a thin magenta line, so they looked
alike. Diluted to the amounts above, the pictures (Judge looked at all four: puzzle 1 and puzzle 2, at the start and solved) show a clear
orange acid, a clear blue water and a magenta oil, and the names measured with those amounts are: acid orange, water blue, oil reddish
purple, at puzzle 2's start and at both puzzles' solved states. That is why "blue" is now required of the water, the oil's name must hold "red" (it lands as "reddish purple"), and a lightness floor of L* 30 is required of each liquid. Two of the pictures' frames were taken as the next step began (the goal bar already ticks the acid at
puzzle 1's "start" and the water at puzzle 2's); the colours are the same.

**Tests:** `test_puzzle_dyes_1687.cpp`: at the start of puzzle 2 and at the end of both puzzles' solutions, every two cups have a different one of the 29 colour names (the goals' own `colour` quantity; a cup's spectrum and contents were empty in the plain view after the solution's pours (seen on the runner; the cause was not found), so each cup's name is found by asking the 29 names six goals at a time), the water's name has "blue", the acid's "orange" or "yellow", the oil's "red" (it lands as "reddish purple"), and each liquid is lighter than L* 30 (read by lightness goals, steps of ten from 10 to 60); the dyed items' labels name the dye. Measured with the landed amounts, in all three states: the water L* 40 to 50, the acid L* 60 or more, the oil L* 30 to 40; with the first amounts (2e-6 mol of the dye in the water, 6e-4 mol of iodine in the oil) the water and the oil were under L* 10 (near black) and the names test passed them, so the floor is what holds that fault. The goals read species and ions, not colours, and are unchanged; PZ1's solutions are unchanged and pass.

**Left out:** a pour the goal accepts can lose the blue: puzzle 2's water cup may hold up to 1 mmol of chloride, over its bicarbonate (3e-4 mol, four times the 8e-5 mol an oil poured off the acid carries; a careless acid pour beyond that turns the water yellow, near the acid); puzzle 1's label cannot name the bicarbonate too (a label is 40 characters at most, "oil (iodine) on water (bromothymol blue)" fills it); the margin between two liquids' colours (CIE Lab distance: the held test reads names and lightness through the goals' own quantities, because the plain view's spectrum was empty for these cups, cause not found; the pictures are looked at); a wrong pour's colour (not measured).

**Records:** none.
