# TDD 1470: puzzle 19a, heavier water

**Spec:** `docs/roadmap/PUZZLE_WALKTHROUGHS.md` 19a (iteration 4, the user's round 3 on 27), after 19 as the walk-throughs have it.

## What changes

- `data/puzzles/heavier_water.json`: four 250 mL cups ("a clear cup") of 50 mL each, two of 10 % salt water (1.0707 g/mL at 20 C:
  53.54 g) and two of water (49.91 g); a top-loading balance; jugs labelled with each one's grams in each mL, as 18's trays are.
  Its secret keeps each cup's contents and its weight (`"mass"`, Stage 1402) from its details: the scale is the way.
- **Numbers with a letter** (Puzzle's design): a puzzle's `number` may be a string of digits and one lower-case letter ("19a"),
  shown "19a. Heavier water"; the schema takes an integer or a string, and the loader refuses any other string. The walk-throughs'
  headings are read as `(\d+[a-z]?)` by test_puzzle_numbers, both kinds held unique. 2a, 27a, 55a, 62a, 62b, 63a and 65a take it
  too; the one renumbering turns them back into integers.
- Stage 1465 is merged in (19 comes first in the list).

## Tests (`native/tests/game/test_puzzles_1470.cpp`)

- Solved: each cup on the scale reads 133.44 g (salt water) or 129.82 g (water), 3.6 g apart; the heavier two into the salt jug: met.
- On the screen: a cup chosen tells no word of salt and no weight; set on the scale, the scale chosen reads 133.4x g.
- "19a" shown before its title; "19A", "a", "19ab" and "" refused.

The lab reads the salt water's volume as 48.3 mL. Critic's C-1 leaves out the dissolved salt, and Stage 1468 mends it to 50.0.
The level drawn is the kernel's and is right already, so the cups stand alike.

No record moves: a puzzle's bench is not digested.
