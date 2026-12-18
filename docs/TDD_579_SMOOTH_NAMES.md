# Stage 579: a change on a vessel is the vessel's, not a rod's across it (main's verification, SM1)

Main's daily smoothness walk (SM1, `smooth.yml`) failed on 2026-12-18 at 8b0517353 with 76 rows new or worse in 27
experiments, where on 2026-12-17 at c87b25665 it had 5. Most of them were "the screen's own": a change the walk found and
could not name.

| Phase | What | Status |
|---|---|---|
| 579.1 | Why the rows are new | Done (§1) |
| 579.2 | The body a change lies on, by its shape | Done (§2) |
| 579.3 | Every experiment walked again: what stays new | (§3) |

## 1. Why the rows are new

The walk names a change by the body at its hottest tile's point, the smallest whose rectangle holds it
(`smooth.cpp`'s `body_at`), and that body by the item it is (`chem_tool smooth`'s `named`); a body no item is, is
"the screen's own". In heating_curve, walked on this machine at main (110 s), the record's rows on the ice
("Stir it": by 18.4, 3 tiles; "The first plateau": by 26.9, 9 tiles) came back as the screen's own, by the same: the
bodies at their points were bars (form 4) of 126 by 139 and 30 by 106 pixels and a slab of 164 by 8, none an item. A
bar's rectangle is its line's: a stirring rod or a tripod's leg across a vessel has a rectangle over most of the vessel
and smaller than it. Stage 547 (landed 2026-12-17, in the window) draws a tripod's legs as they unfold, bars across the
vessel on it.

## 2. The body a change lies on, by its shape

`body_at` holds a bar to where it lies: within half its width of its line, and a pixel more, as the pass draws it
(`thing_at`). Test: `smooth: a change in a beaker a rod lies across is the beaker's, where the rod's rectangle holds
the most of it (Stage 579)` (fails without it: body 1, the rod). heating_curve walked again: steps 11 and 12 are the
ice's as recorded; step 3's 21 tiles are the cubes' (the record's screen's own).

## 3. Every experiment walked again

(to come)
