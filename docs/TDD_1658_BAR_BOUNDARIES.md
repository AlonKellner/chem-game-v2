# Stage 1658: the layers bar's boundaries (S2 of the screen-information design, q1792)

GAME_SPEC §13.26 "The layers bar's boundaries". The user's play of 2026-12-27, item 5d: a layers bar "with clear
boundaries even between same-colour layers".

## Before

The bar's layers were bands of their pass colours: two layers of one colour (or near) showed no boundary.

## After

`paint_bar` (`ui_paint.cpp`) draws, after the layers' fills, a 1 px line across the bar's inner width at each boundary between
two of its layers (the bed's top and the first liquid included; not the surface). Its ink is dark (24, 28, 34) over
light layers and light (250, 250, 252) over dark ones, by the mean luma of the two it divides. The layer the pointer is on
(`hud_layer`, as the card tells it, the view's layers being from the top and the bar's from the bottom) is outlined 2 px
in its own contrasting ink, in the card's bar only (`paint_bar`'s `outlined` argument, given by the hover card alone).

| Phase | What | Test |
|---|---|---|
| 1 | the lines | `test_bar_boundaries.cpp`: at a person's pace on the layers bench, a line for each two of the beaker's layers, each contrasting (luma by more than 0.3) with the fill beside it |
| 2 | the outline | the pointer eased to the card's top layer, then its bottom: one layer outlined each time, and it goes down the bar |
| 3 | 1652's review's minors | `test_card_style.cpp` also reads the burner's knob card (the hover card's look) and a goal's chip (an inset: rounded, edged, no shadow) |

Fail first: before the change the bar has no boundary line (the bar's own level line is not counted) and no outline (0 lines).

The review of 2a0ad3000 (Opus, BLOCK) was mended: the level line left out of the count; the outline given by the card alone; tests of two layers of one colour, a bed, and a pour's target bar (lines, no outline).

No behaviour moves a record: the screen's draw list only. SM1: the lines and outline follow the bar's own bands, which ease with the liquid.

Next: S6 (icons), after the hidden-facts field and Puzzle's pass; then S3, S7, S4, S8; S5 when Year1's tab body is ready (the user, 14:50Z).
