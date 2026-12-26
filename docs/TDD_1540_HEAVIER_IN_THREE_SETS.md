# Stage 1540: puzzle 18 in three sets: 17a the same room, 17b the same weight, 18 neither (GAME_SPEC §13.7 Puzzles, §13.5 "A spoilt bench")

**Asked by:** Puzzle (the lead), from `docs/roadmap/PUZZLE_WALKTHROUGHS.md` 18 (the user's round 3, iteration 4): "sort the lumps into the
trays aluminium, iron and lead, one set at a time; each set shows when it is sorted right, or when an obvious mistake is made". On Stage 1460
(the density jar), Stage 1470 (lettered numbers).

## Behaviour
- **Three benches, given in turn by the list.** A bench cannot set out items in turn, and its goals (six slots, one vessel each) cannot judge
  three sets in three shared trays, so each set is a puzzle: `data/puzzles/same_room.json` (17a, "The same room"),
  `data/puzzles/same_weight.json` (17b, "The same weight") and `data/puzzles/heavier_for_size.json` (18, Stage 1324's five lumps). The
  list's "next" (Stage 1180) gives them one after another. No lab, screen or schema code.
- **Every lump fits its jar (LW1, the inbox's q1626).** The jar is a 100 mL measuring cylinder, 29 mm outside (ISO 4788), about 25 mm
  inside; a sphere of V mL is (6V/pi)^(1/3) wide, so a 5 mL lump is 21.2 mm and fits, a 6 mL one 22.5 mm, a 10 mL one 26.7 mm and an
  18.5 mL one 32.8 mm do not. The first draft's lumps (10 mL in 17a and 18, 18.5 mL in 17b) did not, and the lab (no size check in `tip`)
  let them in and read +18.5 mL while the picture showed a lump wider than the jar. So all three sets are of lumps that go in:
  - **17a**: lead 56.70 g, aluminium 13.50 g, iron 39.37 g, each 5 mL by the data's densities. The jar reads 56.70, 13.50 (13.496,
    conventional mass, OIML D 28) and 39.37 g, each "+5 mL".
  - **17b**: three lumps of 16.2 g: iron 16.200 g (2.06 mL), aluminium 16.205 g (6.00 mL, 22.5 mm), lead 16.199 g (1.43 mL). The balance
    reads conventional mass: m (1 - a/rho) / (1 - a/8000) with a = 1.199 kg/m3 (20 C), so these masses each read 16.20 g, and a true
    16.2 g of aluminium would read 16.19: air's buoyancy would tell the lumps apart by weight to the last digit. The jar reads +2.1, +6.0
    and +1.4 mL. **Readability** (Puzzle's): the marks are 1 mL and the jar's reading is to a tenth; iron and lead differ by 0.6 mL, less than
    a mark, so the set is held to sort even as a person rounds the reading to half a mL (iron 2.0 mL: 8.1 g/mL, lead 1.5 mL: 10.8 g/mL, the cut
    at 9.6; tested). The rises are small (1.4 and 2.1 mL): the set is the hardest read of the three, which a look may judge.
  - **18** (the kept set, its lumps changed): five lumps of at most 5 mL, halved from 5 and 10 mL: aluminium 5 mL 13.50 g; iron 2.5 mL
    19.69 g and 5 mL 39.37 g; lead 2.5 mL 28.35 g and 5 mL 56.70 g (the data's 2.70, 7.874, 11.34 g/mL). By weight (13.5, 19.7, 28.4, 39.4,
    56.7 g) the two lightest go to aluminium's tray, the two middle to iron's and the heaviest to lead's, wrong the same two ways as
    before (iron in aluminium's tray, lead in iron's); tested. Its goals follow the lumps (12.8, 56 and 80 g).
- **Trays** on all three: "aluminium: 2.70 g in each mL", "iron: 7.87 g in each mL", "lead: 11.34 g in each mL", the data's densities.
  18's iron lumps at the data's 7.874: 39.37 and 78.74 g (were 39.35 and 78.7).
- **The lumps of 17a and 17b hide their mass** (tags and details; the density jar's scale is the one weigher). This is the user's own yes,
  2026-12-26 09:25 (the Inbox's relay, q1620): weight is shown freely on every bench, and an exemption is the user's to make; "weight shown
  only on the bench scale in mass-hiding puzzles" covers 17a, 17b and 19a. Without it 17b's tags would say 50.02, 50.00 and 50.00 g and the
  set's lesson ("the scale says the same") would be off by the 0.015 g of air. 18's lumps tell their weight as before (Stages 1402, 1424).
- **Each set shows when it is sorted right** (three goals, one a tray, about 95 % of the one lump it takes and none of the other two metals) **or
  when an obvious mistake is made** (a spoil, Stage 1209's card, with the set's one hint), only the tempting mistake of each set (Puzzle's
  word): 17a the extremes swapped (lead in aluminium's tray, aluminium in lead's); 17b by size (the biggest, the aluminium, in lead's tray,
  the lead in aluminium's); 18 by weight (iron in aluminium's tray, lead in iron's).
- `data/puzzles.json`: 17a and 17b before 18, hints and explanations from the walk-through. Their solutions are in
  `native/tests/data/puzzle_solutions.json` (PZ1, Stage 1439).

## Why these numbers
Cut points between the trays' labels: 5.3 and 9.6 g in each mL. 17a 13.5/5 = 2.70, 39.37/5 = 7.87, 56.7/5 = 11.34; 17b 16.2/6.0 = 2.70, 16.2/2.06 = 7.87,
16.2/1.43 = 11.34. The lumps were first 100 g, then 50 g (an aluminium sphere of 37, then 18.5 mL), each wider than the jar: LW1 is why they are small.

## Tests
`test_lump_width.cpp` (LW1, GAME_SPEC §18, for every puzzle's bench; its self-test fires on today's old 10 mL and 18.5 mL lumps, and the check
failed first on exactly 17a's, 17b's and 18's data: 7 lumps) and `test_puzzles_1540.cpp`: each set sorted by the walk-through's way meets its goals with nothing spoilt; each tempting mistake spoils the
bench with the set's hint and meets no goal; the three come one after another in the list, each secret, the trays' labels the data's; at a
person's pace on the screen, a lump of 17a or 17b tells neither weight nor room and the hand reads only the scale's "reads 26.99 g, +10 mL"
and sorts them. `test_puzzle_mysteries` gains 17a and 17b's rows. Stage 1324's 18 case still holds (its lumps unchanged but iron's 39.37).
Numbers from the run: (below).

## Records
No record moves: a puzzle's bench is not digested.

**Numbers from the run:** 17a the jar reads 56.70 g +5 mL, 13.50 g +5 mL, 39.37 g +5 mL (11.34, 2.70, 7.87 g in each mL); 17b 16.2 g +2.1 mL (7.9),
16.2 g +6.0 mL (2.70), 16.2 g +1.4 mL (11.4); 18 19.69 g +2.5, 56.7 g +5, 13.5 g +5, 28.35 g +2.5, 39.37 g +5 mL (see the run's messages).
