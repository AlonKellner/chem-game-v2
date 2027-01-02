# Stage 1868: a tap in "Ten times thinner", and why two other puzzles keep their jugs

**Why:** the user, 2026-12-27: "In any puzzle where there's a large amount of water available and having infinite water won't change the puzzle, I want a tap instead." The table of
all 80 was taken by the Judge (request 2301); Stage 1854 is the first group. This stage was to do three. The trial below took two of them back.

| puzzle | the jug before | now |
|---|---|---|
| Ten times thinner (`ten_times`) | 400 g, 90 used | a tap over its sink, after the cup and the measuring glass, which stand as they stood |
| Ten thousand times thinner (`ten_thousand_times`) | 300 g, 198 used | its jug, as on main: endless water solves it |
| Green (`green`) | 600 g, 99 used | its jug, as on main: endless water solves it |

Data only. No goal, hint or amount changes.

## The trial: the tap left running

Asked by the Judge (requests 2456, 2457). Each bench had its tap (commit 0682883fe). The cup stood under it, the tap was left open, and the cup ran over its brim (335 mL) into the
sink. `chem_tool gestures`, the whole game without graphics; the pH and the volume read off the screen every 2 s in the first minute and every 10 s after it, "Green" every 5 s.

| puzzle | in the cup first | tap wide open | tap at 0.1 | solved by the tap alone |
|---|---|---|---|---|
| Ten thousand times (pH 3.8 to 4.2) | one drop of the acid | 3.54 at 3 s; met at 4.8 to 6.8 s (3.80 to 4.05); 4.30 at 9 s | met at 46 to 70 s (3.80 to 4.10) | yes; stirred or not, the same |
| Green (pH 6.8 to 7.4) | its dye and acid alone, no soda | 5.16 at 6 s, 6.79 at 21 s, 7.08 from 46 s on | 6.83 at 214 s, 7.10 from 334 s on | yes, and it stays so |
| Ten times (pH 1.8 to 2.2) | 10 mL of the acid | solved between two readings, before 3 s (2.45 then) | met at 5.3 to 13.3 s (1.80 to 2.17) | yes |

- In "Ten thousand times" the two steps are the riddle, and in "Green" the soda is. Water that runs over carries the acid away, so neither is needed. Both keep their jugs, as
  "Wait before you pour" does (Stage 1877).
- In "Ten times" nothing is lost (the Judge's ruling): water could be poured bit by bit from the jug before too, with an eye on the pH.

## Tests

- The solution of "Ten times" and its case in `test_puzzles_1761.cpp` fill the cup at the tap where they poured from the jug; no check changes.
