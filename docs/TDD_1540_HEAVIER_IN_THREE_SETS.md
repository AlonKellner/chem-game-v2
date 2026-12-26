# Stage 1540: puzzle 18 in three sets: 17a the same room, 17b the same weight, 18 neither (GAME_SPEC §13.7 Puzzles, §13.5 "A spoilt bench")

**Asked by:** Puzzle (the lead), from `docs/roadmap/PUZZLE_WALKTHROUGHS.md` 18 (the user's round 3, iteration 4): "sort the lumps into the
trays aluminium, iron and lead, one set at a time; each set shows when it is sorted right, or when an obvious mistake is made". On Stage 1460
(the density jar), Stage 1470 (lettered numbers).

## Behaviour
- **Three benches, given in turn by the list.** A bench cannot set out items in turn, and its goals (six slots, one vessel each) cannot judge
  three sets in three shared trays, so each set is a puzzle: `data/puzzles/same_room.json` (17a, "The same room"),
  `data/puzzles/same_weight.json` (17b, "The same weight") and `data/puzzles/heavier_for_size.json` (18, Stage 1324's five lumps). The
  list's "next" (Stage 1180) gives them one after another. No lab, screen or schema code.
- **17a**: lead 113.40 g, aluminium 27.00 g, iron 78.74 g, each 10 mL by the data's densities. The jar reads 113.40, 26.99 and 78.74 g
  (the balance reads conventional mass, OIML D 28), each "+10 mL".
- **17b**: three lumps of 50 g (the 100 g the walk-through first named is wider than the 29 mm jar): iron 50.00 g (6.35 mL), aluminium
  50.015 g (18.52 mL), lead 49.998 g (4.41 mL). The balance reads conventional mass: m (1 - a/rho) / (1 - a/8000) with a = 1.199 kg/m3
  (20 C), so these masses each read 50.00 g, and a true 50.00 g of aluminium would read 49.97: air's buoyancy would tell the lumps apart by
  weight to the last digit. The jar reads +6.3, +18.5 and +4.4 mL (its marks), each 0.1 mL below the lump's room.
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
50 g lumps: aluminium 18.52 mL is a sphere about 33 mm across, wider than the jar's 29 mm outside; `tip` has no size check, as set A's and
18's 10 mL lumps (27 mm) already live with. A look at 17b on the screen will say whether it shows wrong (Puzzle's call). Cut points between the
trays' labels: 5.3 and 9.6 g in each mL. 17b: 50/19 = 2.63, 50/6 = 8.3, 50/4 = 12.5.

## Tests
`test_puzzles_1540.cpp`: each set sorted by the walk-through's way meets its goals with nothing spoilt; each tempting mistake spoils the
bench with the set's hint and meets no goal; the three come one after another in the list, each secret, the trays' labels the data's; at a
person's pace on the screen, a lump of 17a or 17b tells neither weight nor room and the hand reads only the scale's "reads 26.99 g, +10 mL"
and sorts them. `test_puzzle_mysteries` gains 17a and 17b's rows. Stage 1324's 18 case still holds (its lumps unchanged but iron's 39.37).
Numbers from the run: (below).

## Records
No record moves: a puzzle's bench is not digested.

**Numbers from the run:** 17a the jar reads 113.40 g +10 mL, 26.99 g +10 mL, 78.74 g +10 mL (11.34, 2.70, 7.87 g in each mL); 17b 50 g +6.3 mL
(7.94), 50 g +18.5 mL (2.70), 50 g +4.4 mL (11.36): the scale tells the same and the rise sorts them; 18 as Stage 1324's (39.37 g +5 mL,
113.4 g +10 mL, 26.99 g +10 mL, 56.7 g +5 mL, 78.74 g +10 mL). The 29 cases of the stage's reach (test_puzzles_1540, mysteries,
secret_log, secret_walkthroughs, density_jar, puzzles_1324, puzzle_numbers) pass: 51,403 assertions.
