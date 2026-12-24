# Stage 1232: pouring to the line between layers

## The ask

The user, 2026-12-24, on puzzle 1 (Three liquids, three cups: the oil poured off the water into cup C): "the hand
gestures should be good enough to point the hand at the layer between the layers and the pouring logic should round
it automatically, so pouring exactly to the line should be trivial, not a precision job. If you need to make the bars
taller to make it work, that's fine by me."

## What changes

- `bar_layers` (`ui_controls.cpp`): for the vessel in hand, from the top down, what would be left with each layer
  over a boundary poured out: its `held_ml` less each upper layer's solution and solids. Any vessel, any layers
  (immiscible or a miscible front alike), no special case.
- `bar_stops`: those boundaries are stops, so the arrow keys step onto them too.
- `bar_target`: after the marks' lock (Stage 381, unchanged), a boundary locks the target from further (a mark the pointer is nearer to keeps it): within `LAYER_SNAP_PX` (24 px) of it, within half the way to the next boundary (so a thin layer's two
  boundaries each keep their own side), and up to either end of the bar (nothing left, what it holds: past the bar's
  end, all of it or none is chosen anyway).
- A mark within `SNAP_PX` (6 px) of a boundary is one with it and gives way to it: in puzzle 1 the cup's 50 mL mark
  stood 1.3 px from the water's line and took the target, leaving a mL of oil (found by a probe of `bar_target`).
- The bars stay as tall as before: in puzzle 1 the oil's layer is 27 px of the bar (the beaker's print is drawn
  smaller than 300 px a capacity), so half of it (13 px) was too short a reach for a hand 14 px off; up to the end
  it locks from 24 px.
- The pour is as it was: it runs to the target and dies away as ever. Only the target is rounded.

## Tests

- `puzzles: the oil poured off the water by a hand pointed near the line ... (Stage 1232)` (`test_puzzles.cpp`):
  at a person's pace (`lab::hand::reach`) the beaker of layers is picked up by a click, carried over cup C, and
  pressed. The pointer goes to the line's height on the pour bar and 14 px under it or over it, and is held there.
  The target stands on the line (within 1.5 px), and cup C ends with the puzzle's goal: 20 g of oil or more and
  0.5 g of water or less. It fails on main for the hand off the line (see the ask for the run).

## Records

None: the screen's target only, and no journal or experiment uses a layered pour by the bar.
