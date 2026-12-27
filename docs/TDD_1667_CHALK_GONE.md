# Stage 1667: "the chalk gone" is met when the chalk is gone (the user's note 11, 2026-12-27)

**Why:** "The 'chalk gone' check doesn't work. I dissolve the chalk in the acid but nothing happens." Run on the runner on the old goal
(puzzle 4, `no_room`), four roads: the acid onto the full cup A dissolves every gram of the chalk but pushes 10 g of the solution over
the rim with 11 % of its calcium, so the goal's "calcium at least 0.0098 mol" (98 % of the chalk's 0.00999) failed: "the chalk gone"
said no with the chalk gone. The walk (the water off, then the acid) met both goals; the chalk poured... stays in A (a pour carries no
solid), which is correctly not gone; the chalk tipped into the acid cup is judged in the acid cup, not in A.

**What:** the calcium term is at least 0.0085 mol (85 % of the chalk; the worst real spill, the acid onto the full cup, keeps 89 %): the chalk is dissolved in A, not carried off. Judge's road: half of the chalk tipped out undissolved (0.5 g into B), the rest dissolved, gives 0.005 mol and is no win; a player may still tip out up to 15 % (a pinch) and win, which is the spill's own size. The water kept in
B is the other goal's, and still fails after the acid's spill. `test_puzzle_no_room_1667.cpp` holds four roads: the spill (chalk gone yes, water kept no), the walk (both), half tipped out (no win) and no acid (no).

**Every other goal that asks for something gone:** a survey of every puzzle's goals that pair a solid "at most 0.1 g" with an ion
"at least" (12 goals in 9 puzzles: 3 two_in_one, 5 nothing_takes, 8 swap, 11 too_much_salt, 21 too_little_water, 22 one_burner,
39 hot_without_fire, 52 sharp_or_deep and 4 itself): each judges one vessel that is poured into or stirred, with no road that
spills the solution, apart from 4. The 12 goals are not run for the spill (told, Judge: no need).

**Closed by the review:** the calcium term was also all that kept chalk out of B ("clean" judged water and chloride only); B's goal now also says chalk at most 0.02 g, so chalk tipped or stirred over with the water is no win (a test road).

**Records:** none (a goal's threshold moves no digest; the walk is unchanged).
