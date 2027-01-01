# Stage 1785: no goal of grams is won by a hair

**Why.** The user, playing on 2026-12-31, found "The swap" too tight ("slightly more forgiving"). Measured then over every written solution: about 30
goals that ask for at least so many grams left the script under 8 % to spare, the tightest 0.1 %, and a hand loses more than a script. The Judge: one
rule instead of single wishes.

**The rule (PZ2).** Every goal's "at least" of grams leaves the puzzle's written solution at least 8 % over. `test_puzzle_solutions.cpp` holds it where
it plays every solution already, so a new puzzle cannot come in under it, and it costs no time.

**What changes.** Data only, and that test. A little more on the bench where that is enough (the goal and its label unchanged), else a lower ask with a true label.

| Place | Puzzle | Goal | To spare before | Change | Now |
|---|---|---|---|---|---|
| 7 | wait_pour | chalk | 0.1 % | 1.1 g of chalk, 1 before | 10.8 % |
| 35 | chalk_with_acid | chalk | 1.8 % | 1.1 g of chalk, 1 before | 12.0 % |
| 15 | pink_saved | pink salt | 2.5 % | 6.5 g of pink salt, 6 before | 11.6 % |
| 55 | clean_chalk | chalk | 3.1 % | 1.1 g of chalk, 1 before | 14.6 % |
| 11 | wrong_kept | salt | 3.4 % | 3.2 g of salt in each jar, 3 before | 10.3 % |
| 63 | copper_from_dust | copper | 4.1 % | 0.55 g of copper, 0.5 before | 14.5 % |
| 19 | filter_hot | sand | 5.3 % | 2.1 g of sand, 2 before | 10.5 % |
| 6 | nothing_takes | sand | 5.3 % | 1.1 g of sand, 1 before | 15.8 % |
| 58 | everything_back | chalk | 6.1 % | 1.1 g of chalk, 1 before | 16.8 % |
| 78 | not_that_one | magnesium | 7.1 % | 0.32 g of magnesium in each lot, 0.3 before | 14.3 % |
| 5 | no_room | water | 0.9 % | asks 64 g, 69 before (the cup is full: no more goes in) | 8.8 % |
| 27 | both_alone | table salt | 1.1 % | asks 3.5 g, 5 before (below) | 44 % |
| 72 | too_much | white, rust | 3.4 %, 6.9 % | asks 0.31 and 0.29 g, 0.33 and 0.3 before | 10.0 %, 10.5 % |
| 79 | three_metals | white, brown | 5.8 %, 6.9 % | asks 0.18 and 0.29 g, 0.19 and 0.3 before | 11.6 %, 10.6 % |
| 75 | ammonia_keeps_copper | rust | 6.9 % | asks 0.29 g, 0.3 before | 10.6 % |
| 43 | salt_from_two | salt | 5.5 % | asks 2.1 g, 2.2 before | 10.5 % |
| 3 | one_cup_short | water, oil | 5.2 %, 6.7 % | asks 36 and 26 g, 38 and 27 before | 11.1 %, 10.8 % |
| 40 | acid_or_water | water | 2.8 % | asks 66 g, 70 before | 9.0 % |
| 46 | two_dyes | water | 4.8 % | asks 40 g, 42 before | 10.0 % |
| 25 | hold_salt | salt water, water | 5.0 %, 6.1 % | asks 75 and 62 g, 80 and 65 before | 12.0 %, 11.3 % |
| 41 | acid_water_base | water | 6.2 % | asks 31 g, 32 before | 9.6 % |
| 33 | heavier_water | salt water | 7.1 % | asks 88 g, 90 before | 9.5 % |

The last five are sorting puzzles, whose strip shows no grams. In each, the smallest cup left out still falls short: 58 g of 66, 30 of 40, 70 of 75
and 60 of 62, 22 of 31, 48 of 88.

**Two ways back, more than the rule.** Grams alone hid how sharp it was. Boiled down to 7 g of water, the solution gives 5.05 g of salt; to 8 g, 3.86; to
10 g, 1.11; to 12 g, 0.28. One mL misread lost it at 5 g, and would have at 4.5. At 3.5 g a boil to 8 passes and one to 10 does not: the lesson, boil it
right down, stands.

Neither way alone solves it (`test_puzzles_1353.cpp`, Stage 1785's case). Boiled alone, filtered at 14.8 to 17.5 g of water, the first paper holds 3.9 to 6.0 g of
salt: clean from 17.5 to 15.5, so the salt's goal could be met so at 5 g too (5.1 g at 16.5). But what is left never gives 8 g of clean saltpetre: 1.2 to 7.0 g
of it come, with 0.3 to 3.6 g of salt. Cooled alone, 14.3 g of saltpetre and no salt. **Found, and as it was before this stage:** the powder stirred in
the water at the room's warmth, what stays filtered off (11.9 g of saltpetre, clean) and the rest boiled down to 7 g (6.1 g of salt) wins without the ice bath, at 5 g as at 3.5.
The Judge, 2026-12-31: a fair second way, to be left. It uses what the puzzle is about (little saltpetre and much salt dissolve in the cold) and still needs both
separations. It is written in as the puzzle's second solution ("stirred at the room's warmth"), so that no later stage closes it by accident.

**Left out, by name** (`EXACT` in the test):
- `lighter`: nothing poured away is the lesson; a looser weight of water would let some be.
- `same_room`, `same_weight`, `heavier_for_size`: lumps handed over whole. None of it can be lost.
- `water_three_ways`, `no_cold_bath`: all of a tube's water is to freeze, and none leaves the tube. What may stay liquid is told on the label.

**The careless ways.** 23 plays (no wait, little stirring, a cold step, acid first, a boil stopped early) on main's benches and on these:
only "Wait before you pour" changed. Settled 15, 30 or 60 s, it kept 0.991, 0.932 and 0.941 g of chalk of the 0.99 asked, so a real wait was won or lost by luck;
now it is won by all three (1.08 to 1.10 g). Not waited for, stirred 30 or 60 s, or not stirred, it is still lost.

**Tests.** PZ2 over every solution and every way; "PZ2 fires" (a goal barely met is told as tight; each goal left out is one the game has).

passes on base: puzzles: PZ2 fires: a goal its solution barely meets is told as tight, and each one left out is a goal the game has (Stage 1785): it tests the check itself on made margins, and that the names left out exist; it reads no amount this stage changed

passes on base: puzzles: 28 needs both ways: boiled down alone, wherever the two filterings are made, or cooled alone, it is not solved (Stage 1785): it guards the lower ask; at main's 5 g neither way alone won, and at 3.5 g it must stay so
