# TDD 1609: puzzle 27a, full or not

**Spec:** `docs/roadmap/PUZZLE_WALKTHROUGHS.md` 27a (iteration 4, the user's round 3): the third road of "salt water or water,
again and again". 19a used weight, 27 used a sample boiled, and 27a uses a pinch of salt in a sample of a full salt water.

## What changes

- `data/puzzles/full_or_not.json`:
  - four 50 mL cups of different heights, as 27's (the Inbox's answer): 20, 35, 25 and 40 g of water: two of full salt
    water (0.2135 and 0.1525 mol, 6.10 mol/kg, 26.3 %: just under 26.4 % at 20 C) and two of thin (0.020 and 0.040 mol, 1 M, 27's);
  - four test tubes, the 0.2 mL pipette (Stage 1451), a jar of 5 g of table salt, and two jugs labelled "full salt water" and
    "not full";
  - mystery tags "full salt water?" on the cups (Stage 1416);
  - `secret` with no rules, as 27's: contents hidden, the weight told (the Inbox's answer). With the heights different and the
    salt in step, a weight (or height) alone does not tell a full cup.
- The goals:
  - the full jug: at least 55 g of water and 0.33 mol of chloride;
  - the other jug: at least 55 g of water and at most 0.08 mol of chloride.
- `data/puzzles.json`: 27a after 27 (section "back", kind T), with its hints and explanation from the walk-through. Needs Stage
  1470's string numbers.
- `data/sources.json`: the bench's design row (the other lettered puzzles are not in Stage 1365's row either).
- `native/tests/game/test_puzzle_mysteries.cpp`: 27a's cups and their answer words.

No lab or screen code. No record moves, because a puzzle's bench is not digested.

## Limits (set before the runs)

- A pinch is 0.02 g.
- "Lies there" means at least 15 mg left after 300 s stirred.
- "Vanishes" means under 0.5 mg left.
- The cups stand more than 10 mL apart in height.
- The full cups hold no solid after 1800 s.

## Runs (`native/tests/game/test_puzzles_1609.cpp`)

| Way | Reading | Goal |
|---|---|---|
| The four cups as set, then half an hour | 20.0 to 40.1 mL (more than 10 mL apart); no solid in any cup (0 mg) | (no goal) |
| A pipette of each into a tube, a pinch, stirred 300 s | full: 19.92 and 19.93 mg of the 20 mg lie; thin: 0 and 0 mg; 0.75 mL taken in all (jugs 59.6 g of water each) | met |
| The same, unstirred, every 100 s to 600 s | full 19.94 to 19.95 mg lie; thin 0 mg from 100 s | the full lie, the thin are gone (checked) |
| A full cup and a thin one in each jug; all four in one jug | | not met (checked) |
| A 20 mg pinch straight into each whole cup (first run) | full: 16.0 and 16.6 mg lie (the cup's room is 15 to 20 mg: marginal); thin: 0 | met, but marginal: the review's finding |
| A 0.1 g pinch straight into each whole cup (Stage 1609, after the review) | full: at least 80 mg lie, however long it is stirred; thin: 0 | met (Puzzle's question 2) |
| The screen: a cup, the pipette from a full cup, its tube with a pinch, each chosen | no room, no word of how full (the weight is told, as in 27) | |

## Notes

- On the engine, the full cup's few drops have about 0.1 mg of room left: 6.10 mol/kg against the engine's 6.11 found in puzzle
  11 (TDD 1259). The measured value is 6.14 (CRC), which would leave 0.5 mg. A 20 mg pinch therefore lies there either way.
- In life, the full cups would stand 3.4 mL higher than the thin ones (1.197 against 1.037 g/mL). The engine reads salt water at
  about water's own volume, as TDD 1465 noted for the science owners.

- The review's finding on the pipette's weight: the details tell "g in it" (the user's rule, weight shown freely), so 0.2 mL from a full cup
  reads about 0.24 g and from a thin one 0.21 g. A road like 27's, accepted and named in the bench's note.
