# TDD 1077: a layered vessel boils by its layers (Stage 1077)

The user's play (2026-12-23, 19:55): "Two layers" (`data/benches/layers.json`), a lit burner under the two-layer
beaker, no bubbles. Traced by Sep (Stage 1051, the test alone): its lowest layer reached 100.4 °C and boiling was said
from frame 880, but its bubbles ended 0.035 to 0.063 cm over the floor in every boiling frame. They were reckoned against
the whole beaker's mean temperature (63.9 °C, 36.9 K under the boil) and in the top layer's depth alone (1.22 to 2.38 cm
of a 4.6 cm column). GAME_SPEC §11, "Boiling's bubbles", "A layered vessel". The inbox (2026-12-23): general, each layer's
own temperature and depth decides its boiling, the bubbles rising through the layers above; right after Stage 1042.

## What

- `Lab::Impl::floor_now` (`lab_views.cpp`), the one place a vessel's floor is read for its bubbles, its boil-over and
  its bump: a layered vessel's floor liquid is its lowest layer's (`lowest_cell`), at that layer's own temperature and
  water activity, its depth the whole column's (`fill(item)`); `bubbles::Floor::layers` its layers from the floor up,
  each one's top over the floor and its own temperature.
- `bubbles::boil`: a bubble's subcooling at a height is the boiling point there less the temperature of the layer it
  is in. With no layers the arithmetic is as before, bit for bit (an unlayered vessel's bubbles and digests stay).

## Tests

| Test | What it holds |
|---|---|
| `layers boil: the two-layer beaker on a lit burner at a person's pace ... (Stage 1051)` (`test_layers_boil.cpp`, Sep's) | bubbles drawn and moving whenever boiling is said; the depth reckoned within 0.1 cm of the column drawn; bubbles reaching 1 cm once its lowest layer boils; SM1 on its surface and colour; no layer merging and parting (Stage 909's) |

Failing first on main (Sep's, Stage 1051). On this branch before Stage 909 lands: every check holds but the layers'
flips (3, Stage 909's mend); the depth within 0.0004 cm, no bubbles short in any frame.

## Found

- The floor boils from frame 825, with the lowest layer still at 31 °C: subcooled boiling, the floor at 107 °C. Its
  bubbles die within the lowest layer until it nears its boil (frame 6239, 100.6 °C), then reach the boundary.

## Open

- A reaction's gas in a layered vessel (`bubbles_into`'s rated gas) is still read from its top cell alone.

## The test's cost

Sep's case plays some 6,500 frames at 1/60 s (the lowest layer reaches its boiling point near frame 6,240) and timed out
at CI's 900 s in the gate's build. Sep lightened it (Stage 1051's tip: the picture read on a pair of frames in twenty,
and on every frame where it matters: the first two seconds, boiling's first two, and the lowest layer within a kelvin of
its boil). No limit moves: the case keeps the gate's 900 s (Watch: a case's own limit would put up to its length
into every gate that reaches it; such a mark, if wanted, is a stage of its own with Gate's view).
