# TDD 1822: "Where a crystal starts" asks 32 % on the paper

Owed from Stage 1816 (the Judge, 2027-01-01). That stage lowered the two goals' grams, so that the shortest fair way, 5 minutes of cold and
10 of stirring, wins with a third to spare. The share of the paper's load that must be saltpetre stayed at 40 %, and there the same way had
8 % to spare: the crystals lie in the water the paper keeps, and a small crop is the wettest.

Goal 2 is now 1.2 g of saltpetre on the paper, at least 32 % of what lies there: its name, its label and its value. The hints and the
explanation never said a share, so they stand. Nothing else of the bench changes.

| cooled, stirred | on the paper | share | over 32 % by |
|---|---|---|---|
| 5 min, 10 min | 1.90 g | 43.3 % | 35 % |
| 10 min, 10 min, a quarter left in the cup | 2.08 g | 45.1 % | 41 % |
| 10 min, 20 min, a quarter left in the cup | 2.66 g | 48.0 % | 50 % |
| 5 min, 15 min | 2.77 g | 48.3 % | 51 % |

Stirred 15 to 40 minutes after 5, 10 or 20 of cold: 48 to 52 %, as before.

## No way without the seed

Left still or stirred, with the table salt or with nothing, 15 minutes to an hour, then filtered and left two minutes on the paper:
neither goal is met. In two hours of stirring, with a tenth more ice too, no crystal comes at all (Stage 1806's case), so there is
nothing to have a share of. The spoonful tipped straight on the paper is pure and weighs 1 g: the 1.2 g keeps it out.

Found on the way, on main too and no part of this change: two of those cups, left on the paper for about 25 minutes, break the kernel's own
check T1 (a cell conducts 0.1 K past the warmest thing round it). It is in the error ledger for Chem; `inbox/evidence_t1_paper/` has the
two sessions. So a cup without its seed was not held for longer on the paper.

## Tests

`test_level_goal_1783.cpp`: the four forgiving ways are held to a third to spare on the share as well. `test_puzzle_first_crystal_1806.cpp`:
the new case of the cups without a seed. No line of main's tests is changed or taken out; one is added to an older case.

passes on base: puzzle Where a crystal starts: with the lower share asked on the paper, no cup without the seed meets either goal once it is filtered: still or stirred, with the table salt or not, 15 minutes to an hour (Stage 1822): a guard on the lowered share: with nothing solid in the cup it holds at 40 % too
passes on base: puzzle Where a crystal starts forgives: cooled 5 or 10 minutes, stirred 10 to 20, a quarter of the crystals left in the cup, both goals are met with grams to spare (Stage 1783): the crystals are the same, only what is asked moved; the spare is now measured from 32 %
