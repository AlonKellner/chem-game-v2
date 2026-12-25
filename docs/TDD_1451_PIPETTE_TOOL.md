# TDD 1451: the pipette (a few drops), a tool

**Spec:** `docs/roadmap/PUZZLE_WALKTHROUGHS.md` iteration 4, "Tools": the pipette, for a few drops from one place to another,
with nothing wasted (27, 37 onward). Puzzle's choice (a): no new glassware, the 0.2 mL pipette already in `data/glassware.json`
(ISO 7550), labelled for what it is for. A dropping pipette that counts drops waits for a puzzle that needs one (48's drops are
0.05 mL pours).

## What changes

- `data/puzzles/hold_salt.json` (27) and `data/puzzles/acid_or_water.json` (37): a 0.2 mL pipette, "pipette (a few drops)".
- `native/tests/game/test_puzzles_1451.cpp`, three cases:
  - 27 solved with it: a pipette of each cup on the dish, boiled dry: 11.5 mg of crust from each salt cup, none from water;
    the six cups gave 1.19 mL in all (the 2 mL pours took 12).
  - 37 solved with it: a pipette of each cup on a 5 mg crumb in its tube: eaten in the acid, whole in water.
  - On both secret benches, the pipette drawn from a mystery cup and chosen on the screen paints and tells no word the cup
    did not (the mystery words of Stage 1362's test, and no pH as a number), and the cup keeps its tag.
- The walk-through's "Run" for 27 and 37.

No lab or screen code; no record moves (a puzzle bench is not digested). The every-puzzle-solvable list (Puzzle's 1439) is not
on main yet; its 27 and 37 solutions take the pipette when it lands.
