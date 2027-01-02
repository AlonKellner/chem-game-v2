# Stage 1868: a tap in the three thinning puzzles

**Why:** the user, 2026-12-27: "In any puzzle where there's a large amount of water available and having infinite water won't change the puzzle, I want a tap instead." The table of
all 80 was taken by the Judge (request 2301); Stage 1854 is the first group.

| puzzle | the jug before | why endless water changes nothing |
|---|---|---|
| Ten times thinner (`ten_times`) | 400 g, 90 used | the one part in ten is measured, not poured till it runs out |
| Ten thousand times thinner (`ten_thousand_times`) | 300 g, 198 used | a drop in the fullest cup is pH 3.5: the steps stay the riddle |
| Green (`green`) | 600 g, 99 used | the soda must be thinned before it goes into the cup |

Data only. The cups and the measuring glass stand as they stood, the tap after them (in "Green" the glass and two cups move up into the jug's place, with the soda one square further right and the glass clear of it, so that the soda's label is whole at the wider opening view). No goal, hint or amount changes.

## Tests

- The solutions, `test_puzzles_1761.cpp`, `test_puzzle_green_drops.cpp` and `test_puzzles_1335.cpp` fill a cup or the glass at the tap where they poured from the jug; no check changes.
- One part of a case is gone with the jug: "a drop in all the water there is" (pH 3.58). There is no such amount at a tap; the drop in the fullest cup stays.
- "Green" opens at 3.1x, not 3.8x: its floor in `test_puzzle_fit_1725.cpp` is 3.0. The tap stands 11 rows high, and the view takes it in.
- passes on base: a laid-out puzzle opens at its floor zoom and its labels stand clear (Stage 1725): its floor for "Green" goes from 3.8 to 3.0, where the tall tap puts it; main's bench has no tap and opens at 3.8 or closer.
