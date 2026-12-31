# Stage 1787 — a vessel's title is its purity share

The user, 2026-12-31: the title is the purity share, the everyday name and the formula ("90 % water" with H2O); "100 %" is a strong
statement, written out and only for what is exactly pure.

## Behaviour

- `share_words`: from 99.999 ">99.99 %"; from 99.99 two decimals; from 99 one decimal (all rounded down); below, whole per cent, at most 98.
- Counted: every non-wall, non-air species; a dissolved salt as its one unit; the air's gases and water's ions are not counted
  against purity. A solid under water is part of the whole.
- A secret bench that hides contents, and an instruments bench, say "hidden"; one that hides only the mass says "? %".
- Tubes in a rack or on a black card are drawn with it while a hand carries it (`holder_of` reads `held_by`).

## Tests

- `test_bar_boundaries.cpp`: the rule's cases; the invariant "100 %" iff exactly pure over every vessel of `data/benches` and
  `data/puzzles` (527), with a self-test on a corrupted vessel.
- `test_black_card.cpp`: a tube on a carried card moves with it.

## Sweep of the 80 puzzles (Judge, 12-31)

66 show the number, 14 say "hidden". Judge: the number stands in all 66 (the goals ask to make something; the share is the progress);
no "? %" word is added.

## Fail-first

passes on base: bar boundaries: the title's invariant fires where a title says 100 % over a vessel with something else in it (Stage 1787): it is the checker's self-test on a corrupted vessel built in the case itself; it reads no new title, so it holds on base by design, while the invariant over every vessel and the rule cases fail there.
