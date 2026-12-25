# Stage 1365: each puzzle shows its walk-through number

**Why** (the user's look of 2026-12-25, through the Inbox): the user could not match the game's puzzles to the
walk-throughs. "The fourth puzzle of pH and the dye" is "Green", walk-through 48, but the game showed no numbers and
holds 59 of the 77. Now the list and the card say "48. Green", and the user's notes, Playtest's reports and the docs use
one number.

**What changes**
- `data/puzzles.json`: each entry has a `"number"`, its heading's number in `docs/roadmap/PUZZLE_WALKTHROUGHS.md`
  (matched by title; all 59 matched).
- chem-experiments/1 (`schema_tables.cpp`, `data/schema/chem-experiments-1.json`): `"number"`, an integer.
- `Ui::Impl::parse_catalogue`: an entry with a number has the title "N. title", in the list and in its search; the help
  card (`help_layout`) now heads a puzzle's hints with that title, where it named no puzzle before.
- `docs/roadmap/PUZZLE_WALKTHROUGHS.md` comes to main from the branch `stage-677`, with a line at its top: still under the
  user's review (q707, iteration 3), its numbers changed only with the user's word (the Inbox's choice (a)). `stage-677`
  merges main after this lands, so there is one copy.

**Tests** (`native/tests/game/test_puzzle_numbers.cpp`, failing first on main):
- each puzzle has a number, no two the same, and its title is that walk-through heading's title;
- at a person's pace, the list shows "1. Three liquids, three cups", Green's entry is "48. Green" (its row is far down,
  out of sight), and puzzle 43's help card says "43. Blue, yellow, blue".
- `test_puzzles.cpp`'s list line now reads "next: 1. Three liquids, three cups" and "next: 2. One cup short".

**Records**: none moves (no bench, no tutorial changes; a level's identity is its bench and tutorial).

**Sources**: every number in `data/` has its entry (ctest `data_sources`): one entry names each puzzle's `number` by its
id. A new puzzle's stage adds its number to `data/puzzles.json` and its path to that entry.
