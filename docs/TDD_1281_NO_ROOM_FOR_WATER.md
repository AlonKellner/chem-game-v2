# Stage 1281: puzzle 4, no room for water

Puzzle content: `docs/roadmap/PUZZLE_WALKTHROUGHS.md`, iteration 3, "4. No room for water", as Puzzle reworked it
(stage-677 at 8d8380dc4c) after Stage 1266 found the first riddle did not hold. Stacked on Stage 1276, with Chem's Stage
1252 merged (the pour over a full beaker, X3), queued but not yet on main.

## What it does

- `data/puzzles/no_room.json` (R), in "What water takes, and what it leaves" after puzzle 3: 1 g of chalk under 70 g of
  water in cup A, filled to the brim; 20 mL of acid (0.021 mol); cup B empty. Two goals: the chalk gone from A, and all
  of the water kept clean in B (at least 69 g, at most 0.0005 mol of chloride).
- Its own entry in `data/sources.json`, with `"refs": []`; its tests in `native/tests/game/test_puzzles_1281.cpp`.

## Tests

The three ways, with no CHEM_ASSERT:
- the acid into the full cup: it sinks and pushes 10 g of plain water over; the chalk goes, B is empty. Not met.
- the acid into B, then A's water: B holds 90 g of acid water (0.74 g of chloride), the chalk stays. Not met.
- A's water poured off into B (69.99 g, no chloride), the acid onto the chalk: the chalk gone. Both met.

## Records

No record moves.
