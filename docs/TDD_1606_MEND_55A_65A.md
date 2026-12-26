# TDD 1606: 55a's goals hold the solid apart from its water; the placeholders mended

Stage 1606 mends Stages 1585 (55a, make these solids) and 1588 (65a, blue into brown) after the review's four findings
(Watch's `make review` trial on 1585; the Inbox: one follow-up stage). The exploit comes first.

## The exploit (closed)

A mixed cup handed in whole, unfiltered, with its water, was not checked by 55a's goals: they asked for the solid at least and the
other solids at most, never the water, so the funnels were optional against the walk-through and the third hint. Puzzle's answer:
the solid must be separated from its water ("the solid you separate"): by the paper, or by pouring the water off a settled
cup (the review's finding: `all` carries no solids and leaves only the bed's pore water, about 0.1 g; a test hands such a cup in). Each of the five goals now has a term `water <= 1 g` on the handed-in item:
the allowance puzzle 71's `base_leaves` salt goal holds (for a cup boiled dry), taken, not a new number. Whether a filtered cake's water stays within it is read on
the runner (the messages of the first test: "water on the paper").

## What changes

- `data/puzzles/make_solids.json`: the `water` term on every goal; the note says Stage 1585.
- `data/puzzles/blue_into_brown.json`: the note says Stage 1588 (it said NNNN).
- `native/tests/game/test_puzzles_1585.cpp`: the unfiltered cup now CHECKs "not met" (it was a MESSAGE only); the two-pairs test
  poured about 80 mL into a 50 mL beaker (part spilled): it pours both pairs into the 250 mL `flask_2`, tips what stayed on the
  cups, filters, and hands the paper in to each of the two goals it names in turn, both not met.
- `docs/TDD_1585_MAKE_SOLIDS.md`: its empty rows filled.
- CHANGELOG: the 1585 and 1588 entries were turned into versions' entries when they landed, so the "above the title" finding
  no longer holds; this stage's entry is at the file's head like the other unreleased ones.
- PZ1's steps for 55a stay filtered; no other code, no record moves.
