# TDD 680: the pace Stage 591 cost, won back (Stage 680)

Stage 591 made a vessel's wall three cells and a profile. Its own cost was measured on the demo alone (653: 26 % more
instructions a step). The dev cycle's Stage 676 then counted the instructions of all 72 paced experiments, before 591
and after: 31 of them were over a quarter dearer, ten over twice. The inbox, on the user's behalf (2026-12-21): win it
back with every digest as it is, in parts; the first two as this stage, the third (the dew's empty knots) apart.

**Status: built** (every digest as it was: §3).

| Phase | What | Status |
|---|---|---|
| 680.1 | A bounded profile reads each height once (lab, `wall_profile.cpp`) | Done (§1) |
| 680.2 | A kept vessel's radii worked out once (lab, `glassware.cpp`) | Done (§2) |
| 680.3 | Every digest compared; the cost before 591, with it and now | §3, §4 |

## 1. A height read once

Where a wall's cells would take its profile past what its glass touches (591's WP3), `Profile::bound` tries up to some
twenty ramps, and for each finds two sums and eight pulls by Simpson's rule. Each of those ten read every height afresh:
its piece searched for, that piece's constants worked out again (three exponentials and a division), two exponentials
more for the height, all through a `std::function`.

Now a piece's constants are kept in it once it is solved; each height's clamped temperature is read once and kept for
the parts the next ramp leaves as they are; and the five sums of a cell are made together over them, each term for term
as before. On 300,000 walls drawn at random (one to seven stretches, 188,403 of them bounded) the old code and the new
gave the same bits at every height, mean, integral and source read; a bounded wall took 22 us for 168.

## 2. A radius worked out once

A vessel's radius at a height is a search along its outline, 80 halvings of it. Five parts of a step asked it, at much
the same heights step after step (the walls' cuts and middles, their profile's, their exchanges', a flame's reach, the
knots'). A vessel `glass::find` keeps never changes shape, so each thread keeps the last answers (4096, a slot by the
vessel, its side and the height). The search itself ends where its halvings can no longer move it, as Stage 312's own
does. Its test: a kept vessel against a copy of it, for which nothing is kept, at 12,000 heights, bit for bit.
