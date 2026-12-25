# Stage 1147: a residue that goes whole is drawn going (separate, step 7)

## What jumped

Separate's step 7 (Until it has drained): the beaker's last residue, tipped onto the filter's cake, went in one frame
(the smooth walk's funnel rows, 70.0 to 95.7, and main's "mix" at 85.8). Stage 720's tips eased a heap only where it was
seen by its height, so a residue too thin to see that way went at once; the filter's cake, gaining it, was too little
to see by its height either, so the tip was not paired.

## What changed (`ui_compose.cpp`, `tipped_out`)

- A residue gone whole or come from none goes over a tip whatever its height: its grains over the floor are seen by
  their colour.
- A tip is paired by what the other vessel moved of the same solid, whether that move was seen, and it is seen if any
  vessel's move in it is.
- The grains fall only into a heap seen growing; a residue onto a filter's cake goes with no stream.
- The grains fall on the layer their vessel was on as the tip began (`Heaped::held_over`), not moved back when the hold
  ends with them still in the air.
- The fall is timed over the path the grains are drawn: from the lip of the vessel held over, or from a lip's gap over
  the vessel gaining them, to where they land.
- **A unit mended:** the fall's time was `sqrt(2 h / 100 / GRAVITY)` with `h` in cm and `GRAVITY` already in cm/s²
  (`contents.hpp`), so a tenth of the fall's time. Every tip since Stage 720 was drawn with its grains falling ten
  times too fast. The last frames of separate's residue went with it.

## Tests

- `smooth: a residue too thin to see by its height, tipped out whole while the clock stands, goes over a tip, not in a
  frame (Stage 1147)` (`test_smooth_screen.cpp`), failing first on main.
- The walk of separate and fizz on the runners: separate's funnel rows of steps 6 and 7 and main's step 7 "mix" (85.8)
  are gone, and nothing new appears. Main's own step 6 "mix" (99.4: the beaker of mix over the funnel, its suspension
  dark, then blue in one frame) is on main as it is and on this branch alike; it is told to Watch, not this stage's.
- The smooth and tip suites (`smooth`, `play`, `tip`, `pour`, `heap`) on the runners.

## Records

Only the screen's drawing changes: no lab digest moves. The SM1 records of separate lose rows (made again on main by
its walk).
