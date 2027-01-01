# TDD 1836: the four property icons and their trend triangles (look B, stage 1)

Spec: the user's look-B rules (inbox/user_words.md 2027-01-01T20:59:37Z `[look-B-icons-pills]`, and 21:13Z: the drop's tail toward the corner;
the triangles BELOW the icons). Pictures: `inbox/pictures/lookB/` (`icons_x4`, `stack_x3`, `layers_x3`). Requests 2257, 2258, 2259.

## Decisions kept (written before any drawing)

- ONE painter, `paint_icons(ItemOrLayer, size, trends)`, used by the vessel's stack and by each layer's; no second copy.
- Four icons in a row, no background: volume (cup, mL), mass (kettlebell, g), temperature (sun, C), pH (drop, tail toward the corner).
- Each icon: a circle core of one diameter in a square, centred, equal margin on every side; the text fits inside the circle; the extras
  (handle, rays, tail, cup corners) lie only around the circle.
- Two sizes, each its OWN drawing (not a scale): BIG square 46, core 34, margin 6, figure 10.5 px (9.6 px at 5+ characters), the unit
  (7.5 px) inside; SMALL square 30, core 24, margin 3, figure 9 px (the floor, no exception), no unit text, pH the figure alone.
- Trend row BELOW the icons, between icons and title: one row of constant height (BIG 13 px: 9 px triangles, 2 px above, 2 below; SMALL 9 px:
  5 px triangles), each icon's triangles side by side, 1 to 3, centred on the icon: dark red pointing up (rising), dark blue pointing down
  (falling), none when steady. Size by the row, never by the level.
- Which size: full where a row of stacks stands clear, the whole row small otherwise (q2259). The raised tier is NOT in this stage (awaits the user).
- An i mark stands at the title and at the contents (the i sweep's test is stage 1840's).

## Trend levels (thresholds)

A trend is the change of the reading over a window of W = 2.0 s of the lab's clock, as a share of a scale S per property; one triangle per step:

| property | S | level 1 | level 2 | level 3 |
|---|---|---|---|---|
| volume | 1 % of the vessel's volume | >= 0.5 S/s | >= 2 S/s | >= 8 S/s |
| mass | 1 % of the reading (floor 0.05 g) | >= 0.5 S/s | >= 2 S/s | >= 8 S/s |
| temperature | 1 K | >= 0.25 S/s | >= 1 S/s | >= 4 S/s |
| pH | 0.05 pH | >= 0.5 S/s | >= 2 S/s | >= 8 S/s |

Rules: below level 1 nothing is drawn; a level rises at once and falls only after 0.5 s below its threshold (no flicker, SM1); the sign is the
sign of the change over W. The numbers are a start to be looked at against a heating, a pour, a titration; a change is a record, not silent.

## Tests

`paint_icons` at both sizes: circle diameters equal, each core exactly centred, margins equal; every figure inside its circle; every extra outside
it; the row heights equal with 0 and with 3 triangles; the painter is the one call of vessel and layer; thresholds table against a scripted trace.
