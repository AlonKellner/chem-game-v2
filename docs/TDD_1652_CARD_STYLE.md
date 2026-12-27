# Stage 1652: one look for every card (S1 of the screen-information design, q1792)

GAME_SPEC §13.26 "One look for every card". The user's play of 2026-12-27, item 5f: "many style mismatches".

## Before

- The hover card: `BACKGROUND`, radius 12, shadow 14, no edge.
- The name card: a square `CARD_FILL` with a 1 px `CARD_EDGE`.
- A page's source box and a table's: `CITE_FILL`/`CITE_EDGE`, square.
- A goal's chip: `CHIP_FILL`/`CHIP_EDGE`, square. A page's boxes: `BOX_FILL`, no edge.
- Four constant sets in four files.

## After

`ui_impl.hpp` holds the one look: `CARD_SURFACE`, `CARD_BORDER`, `CARD_RADIUS`, `CARD_SHADOW` for a card floating over
the room (`floating_card(rect, share)`: surface, shadow and edge, each at `share` for a card easing in or out), and
`INSET_FILL`, `INSET_EDGE`, `INSET_RADIUS` for a box inside one (`inset_box(rect, share, fill, edge)`). The hover card,
the name card (and its inner edges), the page's and the table's source boxes use the first; the goal chip (its edge
still mixing toward green as the goal is met) and the page's boxes use the second. The panels (cabinet, menu, details,
notebook) are left as they are: they are the screen's own surfaces, not cards floating over it.

Fail first: `test_card_style.cpp`, at a person's pace, reads the hover card (the beaker on the layers bench, the
pointer eased onto it and at rest) and the name card (malachite on fizz's tutorial card) off the draw list: their fill,
corner radius, shadow and edge colour are equal. Before, the hover card had `BACKGROUND`, no edge.

Next: S2 the layers bar's boundaries, then S5, S3, S4, S6, S7, S8 (q1792).
