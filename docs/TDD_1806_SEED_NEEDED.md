# Stage 1806: "Where a crystal starts" needs its seed

The user's list, "unseeded" (2026-12-29): the puzzle could be won by stirring on with no seed, 25 minutes of it after ten of cold. The
physics is right (an overfull water starts by itself), so the bench changes, and no time limit is set.

## The bench

90 g of water with 15.3 g of saltpetre (17 g in 100 g; it was 80 g with 16 g, 20 in 100), a bath of 90 g of ice and 410 g of water (it was 250 and
250). A thinner water starts later, and less ice is gone sooner: the bath is warm before a crystal starts. The goals are 2 g solid and 1.4 g
on the paper (they were 3 g and 2 g). The whole cup goes through the 100 mL funnel in one pour; 95 g of the
same water would spill 1 mL of it, so it stays at 90.

| | measured |
|---|---|
| no seed, or the table salt, two hours | 0 g at 90 and 99 g of ice; 0.33 g at 105 g |
| seeded at 5, 10, 20 min, stirred 15 to 40 | 2.89 to 3.99 g in the cup, 2.77 to 3.81 g on the paper, 48 to 52 % pure |
| seeded at 10 min, stirred 10 | 2.89 g in the cup; 2.08 g on the paper with a quarter left in the cup |
| seeded at 5 min, stirred 10 | 1.94 g: goal 1 is not met yet |
| an hour in the bath | 3.2 g |
| the seed into the warm cup | dissolved; crystals by themselves, 2.87 g at 50 min, 1.45 g at 80 |

After only five minutes of cold the puzzle wants about five minutes more of stirring than before; goal 1 shows its way, so a player sees to stir on.

## The edge

It rests on the first-speck law, the soluble salts' stand-in (`data/estimators.json`, `first_crystal_exponent`). When saltpetre's own is
sourced, `test_puzzle_first_crystal_1806.cpp` says whether the bench still holds.

## Cases that pass on main too

They hold what the thinner water must not lose: that the seeded cup is still won with room to spare. Main's bench was easier, so it passes them.

passes on base: puzzle Where a crystal starts forgives: cooled 5 or 10 minutes, stirred 10 to 20, a quarter of the crystals left in the cup, both goals are met with grams to spare (Stage 1783): the forgiving side, which the tighter bench must keep
passes on base: puzzle Where a crystal starts: seeded after 5, 10 or 20 minutes of cold and stirred 15 to 40, both goals are met with a fifth to spare, the cup poured in one go (Stage 1806): the forgiving side, which the tighter bench must keep
passes on base: puzzle Where a crystal starts: an hour in the bath is not too long for a seeded cup; the seed in warm water dissolves, and the cup can still be won (Stage 1806): a long wait and a seed put in too early stay winnable on the tighter bench
