# TDD 1471: puzzles 22, 24 and 34 as round 3 has them

**Spec:** `docs/roadmap/PUZZLE_WALKTHROUGHS.md` 22, 24 and 34, round 3 (approved, q1481); Puzzle's iteration-4 build order, item 6.

## What changes (data only)

- **22, one burner, a little water** (`one_burner.json`): it starts the wrong way round. The bench's setup sets the burner under
  the salt cup, unlit. The cups are clamped (Stage 1199), so the burner is what moves: `unheat`, then under the saltpetre.
- **24, saltpetre back by the cold** (`cold_back.json`): no burner. Boiling the water off would get the saltpetre without the lesson.
- **34, count the acid** (`count_the_acid.json`): the two chalk cups and the two acid cups are clamped. The water can't be shared
  out first; the acid is what's shared.

## Tests

- `test_puzzles_1471.cpp`: 22 opens with its burner under the salt cup. After 300 s the salt cup is at 18.5 C: not heated, and
  cooled a little by its salt dissolving. The burner can't be put under the saltpetre until it is taken off. 24 has no burner. 34's
  four cups refuse a move.
- The puzzles are still solved as before: 22 (`test_puzzles.cpp`, which now takes the burner off first), 24 (`test_puzzles_1353.cpp`),
  34 (`test_puzzles_1324.cpp`).

No record moves: a puzzle's bench is not digested.
