# Stage 1665: every bar has two sides (S2b of the screen-information design, q1792)

GAME_SPEC §13.26 "The bar's two sides". The user, 2026-12-27: "each bar to have two copies or sides, with a small gap ...
One has evenly spaced milliliters as it does today (left), the other has evenly spaced layers (right)."

## After

`paint_bar` draws a second column (`rx = left + BAR_W + BAR_SIDE_GAP`): slots of one height for the bed, each layer and the
air over them; fills in the layers' colours, a contrasting line between slots (the top layer and the air too), the hovered
layer outlined, the target line at its place. `Bar::left` remains the mL column (`box()` unchanged; `pair()` both); a bar
left of its vessel is placed by `BAR_FULL`. Writing stays outside the pair: a bar's notes' stubs start past it. The vessel
card's text column and the card itself move 36 px (`170 -> 206`) so the notes never lie over its words.
`paint_bar` records what each slot held (`slot_layers`, by item); the card's hover reads it (`layer_at_slot`), so the
pointer on the layers' column picks the layer the slot shows, bed and brim included. The standing vessel's press and its
preview read the mL column only, up to half the gap (S2c reads the layers' column by its own scale).

| Phase | What | Test |
|---|---|---|
| 1 | second side, evenly spaced, a line per boundary | `test_bar_boundaries.cpp` (Stage 1665): two layers; three unequal layers (mercury, water, cyclohexane) one slot height each |
| 2 | outline on both sides | same file, the pointer on the top layer |
| 3 | the pointer on the layers' column picks its slot's layer; one liquid tells what the mL column tells | same file, at a person's pace: one liquid, a dry bed, a wet bed (all mixed vessels) |
| 3b | a bed under two liquids: the lowest slot tells layer 2 of 2 | same file |
| 4 | no word of the card's notes over another word | same file; fails with the old 170 ('max 250 mL' over the pressure line) |
| 5 | a pour's target bar: a line on each column, 36 px apart | same file |

Fail first: before, no second column (side 1 has no lines). 1658's tests read the mL column (`marks_of(ui, 0)`).
No record moves. Next: S2c (the target by side, settle, pour stops at a right-side boundary).

Left, named so it is not lost: over a dry powder the card says "its liquid" (main's wording, for S3's card). The focus-outline test's mask in `test_booknotes.cpp` grows from 44 to 80 px: exactly the second column and its margins, as the user's word asks (Inbox to weigh).
