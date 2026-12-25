# Stage 1242: puzzle 22, one burner and a little water

Puzzle content (puzzle system 6's clamp, Stage 1199; the catalogue, Stage 1174). `docs/roadmap/PUZZLE_WALKTHROUGHS.md`,
iteration 3, puzzle 22 (R): "dissolve each solid in its own cup".

## What it does

- `data/puzzles/one_burner.json`: two 250 mL beakers clamped to the bench, labelled "salt" (9 g of table salt in 20 g
  of water) and "saltpetre" (14 g of saltpetre in 20 g of water), each solid as a million grains; 10 g of water more in
  a third beaker; one burner. Two goals, each on its own clamped cup: its solid at most 0.02 g left, with its ions all
  there (0.15 mol of sodium, 0.135 mol of potassium), so pouring a cup out does not count.
- `data/puzzles.json`: a new section, "Heat makes room" (the walkthroughs' section summary), and the puzzle in it, kind
  R. Its labels are plain; session Puzzle relabels the puzzles with its label types (q1176).
- `data/sources.json`: the puzzles' entry names the new file and its numbers (R11's q1.py, run d).

## Tests

`native/tests/game/test_puzzles.cpp`: the walkthrough's two ways, as R11 ran them. The water to the salt and the burner
to the saltpetre, to 60 C: both goals met. The other way round, the salt heated to 80 C: 1.6 g of salt and 7 g of
saltpetre left (R11: 1.603 and 6.979), neither goal met. A clamped cup refuses a move. Stage 1180's list test counts
three puzzles.

## Records

No record moves: puzzles are not experiments, and no record reads them.
