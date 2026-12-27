# Stage 1652: one look for every card (S1 of the screen-information design, q1792)

GAME_SPEC §13.26 "One look for every card". The user's play of 2026-12-27, item 5f: "many style mismatches".

## Before

- The hover card: `BACKGROUND`, radius 12, shadow 14, no edge.
- The name card: a square `CARD_FILL` with a 1 px `CARD_EDGE`.
- A page's source box and a table's: `CITE_FILL`/`CITE_EDGE`, square.
- A goal's chip: `CHIP_FILL`/`CHIP_EDGE`, square. A page's boxes: `BOX_FILL`, no edge.
- Four constant sets in four files.

## After

`ui_impl.hpp` holds the one look: `CARD_SURFACE`, `CARD_BORDER`, `CARD_RADIUS` for a card floating over
the room (`floating_card(rect, share)`: surface and edge, each at `share` for a card easing in or out; no shadow: the host
paints one at a fixed strength, so under a card fading in it would stand at once, Opus review of a85b04a81), and
`INSET_FILL`, `INSET_EDGE`, `INSET_RADIUS` for a box inside one (`inset_box(rect, share, fill, edge)`). The hover card,
the burner's knob card, the name card (and its inner edges), the page's and the table's source boxes use the first; the goal chip (its edge
still mixing toward green as the goal is met) and the page's boxes use the second. The panels (cabinet, menu, details,
notebook) are left as they are: they are the screen's own surfaces, not cards floating over it.

Fail first: `test_card_style.cpp`, at a person's pace, reads the hover card (the beaker on the layers bench, the
pointer eased onto it and at rest) and the name card (malachite on fizz's tutorial card) off the draw list: their fill,
corner radius, shadow and edge colour are equal. Before, the hover card had `BACKGROUND`, no edge.

Next: S2 the layers bar's boundaries, then S5, S3, S4, S6, S7, S8 (q1792).

## The review of a85b04a81 (Opus, BLOCK), and how it was mended

- The burner's knob card (`ui_booknotes.cpp`) kept the old `card(BACKGROUND)`: now `floating_card`.
- The shadow did not fade with the card (the host paints it at 0.28 always): `floating_card` has none; the hover card
  loses the shadow it had, which is the price of one look that can fade.
- A chosen toggle's accent outline is rounded to the inset's corners.
- The test now also reads a name card part way through its fade: its surface is weaker than at rest, and it draws no shadow.
- The prediction search list keeps its accent edge (it marks the list in use): the spec says so.
- The section is §13.26 (the comment and the test header said §13.28).

Second review (PASS, three minors): the CHANGELOG, the spec's list and ARCHITECTURE now name the knob card and the lost
shadow. Left: a test of the knob card, the source boxes, chips and page boxes (all go through the same two helpers
`floating_card` and `inset_box`; a test of the helpers' draw commands is the test_card_style one).
