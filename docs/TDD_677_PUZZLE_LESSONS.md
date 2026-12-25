# Stage 677: the puzzle lessons, designed with the user

**What it is**: the design of the game's puzzles, worked out with the user over four iterations (2026-12-21 to 2026-12-25). It is docs
only, apart from four puzzle titles in `data/puzzles.json`.

- `docs/roadmap/PUZZLES.md`: the principles (P1 to P19), the four kinds of puzzle (introduction, riddle, test, show-off), the label
  system (q1176), and the safety track.
- `docs/roadmap/PUZZLE_WALKTHROUGHS.md`: every puzzle solved step by step, with what the player will try first, the aha, the
  solution, and what was run on the engine. It is iteration 4, from the user's round 3 (`# Puzzles Feedback.md`: "ready for
  implementation"). The user's questions were answered in q1481, every recommendation approved.
- `docs/roadmap/Puzzle_Feedback.md` and `docs/roadmap/# Puzzles Feedback.md`: the user's notes on iterations 2 and 3, as written.
- `docs/roadmap/research/R10` to `R13` and their scripts: the amounts played on the engine.
- `docs/roadmap/labels/`: the label mock-ups.

**Data**: four titles, from the user's round 3 (names point the way without giving it away). 23 "Filter it hot" becomes "While it is
warm", 60 "Without a bubble" becomes "Which into which", 61 "Blue, with no base" becomes "The stronger half", 73 "Blue water with no
acid in it" becomes "More than it can eat". `test_puzzle_numbers.cpp` (Stage 1365) holds them to the walk-throughs' headings.

**What follows** (the plan, A to H, sent to the Inbox): tools and setup puzzles first (the pipette, the density jar, 18 in three sets,
55a, 62a, 62b, 63a, 65a), then the calculators (Year1's), the upgrades (44 with methyl orange, 52 stronger, 41's fifth cup, 73 and 77's
goals), the safety gear (Mishap's), and the mystery puzzles. Then one renumbering of everything (letters until then).

**Tests**: `test_puzzle_numbers.cpp` (the titles). **Records**: none moves.
