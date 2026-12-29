# Stage 1740: puzzle 2's words, and the free burners on the row (grouped: two parts, one branch)

## (a) The words of puzzle 2 ("The top layer first", pour_apart)
**Finding (Playtest, main 1688de8872, four haiku players):** both stopped at step 2, the oil off the water. The card, hint 3 and the
walk-through said "let go when the line reaches the lip". Letting go by eye passed at 1 of 9 moments; Flow's let-go at the line passed at
all nine, on today's game and on the faster pour (1673); Playtest's let-go, about 1.3 g of oil earlier, mostly failed. (Judge, 2026-12-29.)
**The words now** (card in `data/tutorials/pour_apart.json`, hint 3 and the explain in `data/puzzles.json`): press and hold with the
pointer on the pour bars at the line between the layers, and keep holding until the pour has stopped: it stops at the line. Aiming always works,
where the moment of letting go does not. Nothing is promised about the run-on after a release; the goal and its limits are as they were.
**Other pours:** the pour section's summary card (`data/puzzles.json`, explain) said the same and now says to aim at the line; puzzle 3's hint ("aim the right-hand bar at the line above the chalk") already says to aim; the tap puzzles' "the line comes down
to the tap. Be ready." are a tap to close, not a pour to stop, and stay.

## (b) The free burners stand on the row
19 puzzles had a burner at row 22 or 23, three squares tall, over a floor at row 29 (water_three_ways': drawn about four squares up in the air).
Each free-standing burner is now at row 26 (feet at 29, the row the vessels stand on). New test `every free-standing burner stands on the row the
vessels stand on` (`test_puzzle_fit_1725.cpp`) over every puzzle's start: failed first on those 19 (feet at 25 or 26, vessels at 29). A burner
with a vessel over it is exempt (held). The goal strip under the air bar (nothing_takes, two_small_cups) is 1722's.

Records: none moved by the words; the burners' positions only.

## Debts of 1729 (Judge's)
- **Why puzzle 18's jar cannot stand at row 21** (measured: set `cylinder` to [26, 21], the Stage 1402 walk-through fails at "the glass tells no level"): the hand's
  right-click goes to the jar's centre, (940, 900) in the whole view, and there stands `label:tray_al:goal`, the first tray's goal label (937..1082 x 889..919)
  hanging over the jar. The columns' offsets are the same in 17a, 17b and 18; what differs is not found (a label's place follows the tray's goal text and the zoom): 17a and 17b's jar at row 21 passes the right-click, 18's does not, so 18's stays at row 22, where its centre is below the label. The test clicks in the whole view, as the Stage 1402 hand does (not the fitted opening view).
- **A right-click on the jar in 17a, 17b and 18 opens its details**: test `the density jar of 17a, 17b and 18 opens its details to a right-click at its centre` (passes on all three).

passes on base: the density jar of 17a, 17b and 18 opens its details to a right-click at its centre (Stage 1740): it holds a debt's answer (the layouts as they stand work); it fails only if a jar is moved onto a goal label, as 18's at row 21.

**Not tested here:** the words (a) are data; whether a person following only them wins is for Playtest's two fresh players (pour_apart, then one_cup_short), asked once this is on main.
