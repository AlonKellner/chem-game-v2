# Stage 1665: every bar has two sides (S2b of the screen-information design, q1792)

GAME_SPEC §13.26 "The bar's two sides". The user, 2026-12-27: "each bar to have two copies or sides, with a small gap ...
One has evenly spaced milliliters as it does today (left), the other has evenly spaced layers (right)."

## After

`paint_bar` draws a second column (`rx = left + BAR_W + BAR_SIDE_GAP`): slots of one height for the bed, each layer and the
air over them; fills in the layers' colours, a contrasting line between slots, the hovered layer outlined, the target line
at its place. `Bar::left` remains the mL column (hit tests, `box()` unchanged); a bar left of its vessel is placed by
`BAR_FULL`. Writing stays out of the pair (for a bar right of its vessel, a stub crosses the layers' column).

| Phase | What | Test |
|---|---|---|
| 1 | second side, evenly spaced, a line per boundary | `test_bar_boundaries.cpp` (Stage 1665), at a person's pace on the layers bench |
| 2 | outline on both sides | same test, the pointer on the top layer |

Fail first: before, no second column (side 1 has no lines). 1658's tests read the mL column (`marks_of(ui, 0)`).
No record moves. Next: S2c (the target by side, settle, pour stops at a right-side boundary).
