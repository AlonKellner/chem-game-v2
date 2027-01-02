# TDD Stage 1818: a tube's change is traced only where its tube is crossed

GAME_SPEC §12.3 (the Stage 248 clause); O12. Repairs `lab_tests.rekey.2`, red on main and named until 2027-01-05.

## The fault

A kept beam holds the rows of the screen its rays crossed in the bodies it looks through, as one range. A change of what lies in a
body traces the beam again only if the rows that changed meet that range. Through Le Chatelier's bath a ray crosses the water
from its surface to its floor: one range with the tube's own crossing took in every row, so a change in any tube traced again
every pixel that looks through the bath beside it. `rekey.2` allows 8 % of the readings at such a change; main was at 9.08 %.

## What changed

Two ranges in place of one: the rows crossed in wide vessels (4 cm across and more) and in narrow ones. Each is held against the
changes of its own kind. Which a vessel is comes from its own shape, so any width would hold; at 4 cm the lab's tubes are narrow
and what they stand in is wide. No limit and no test's figure moved.

| Where | What |
|---|---|
| `optics_pixel.glsl` | `Traced.span` a vec4; `span_row`, `span_group`, `span_side`, `span_union`, `span_apart`; a path's `zone` and `zone_b` |
| the record's vec 22, a corner's vec 3 | each range packed in one float (`span_pack`) |
| `optics_scene.cpp` | `side_of`, `packed_rows`: shape vec 8 (the rows that changed, and which range), vec 9 (those behind) |

## Two holes, found on the way

1. In a complex a chord can end at another member's wall (the bath's water at a tube's glass) or leave by an open mouth, where no
   surface is met. The crossing was counted only for the member whose surface was hit. `span_group` counts it for each member the
   chord lay in. Found by reading; no case failed by it.
2. What is no vessel, a print or a dew on a tube's glass, has no width of its own, and the number read for one means something else
   there. It was called wide, while the rays that cross it are kept under the narrow tube: its change was never held against them.
   O12 in "through Le Chatelier's tubes in their bath, played on" failed by it at frame 645, pixel (1268, 604), where main passes.
   Such a body is in both ranges now: that can only trace more.

## Tests

- New: "kept: Le Chatelier's tubes in their bath seen close, a tube's contents changing": beams whose rays cross the bath and a tube
  are the beams traced afresh. Self-test: the rows crossed in the tubes said none, O12 fires.
- "kept: while a bottle pours into a flask": its copy of a scene where every row changed writes the two packed ranges. What it asks
  is as it was.
- `kept.1`'s "corners shared and each pixel's own" fails on main and here with the same figures (32 of 1,564,800 samples apart,
  2,545 with other histories): not this stage's.
