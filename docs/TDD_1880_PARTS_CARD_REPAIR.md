# TDD 1880: the parts card's repairs (F39–F43)

Spec: GAME_SPEC §13.1. Watch's review after landing of Stages 1812 and 1798.

- F39 (blocker): a list row says "100 %" only of what is exactly pure; with others listed 99.5 % reads through `share_words`.
- F40: `parts_card_follow` and `parts_card_press` hold back under the notebook, its button, a reference tab, the notices and the debug panel (`covered_by_panels`, as `slot_card_press`).
- F41: `hud_hover_follow` knows the parts card: the pointer on it is with its vessel, so no hover bar opens beneath and the title stays.
- F42: `share_rows` counts the parts as `contents_title` does (a dissolved salt one unit, the air's gases none); the first row is what the title names; "N more" counts the same parts.
- F43: a layer title in its 240 px box is whole, else smaller (down to 10 px), else on two lines (`paint_title_in`); never out of the box.

Tests: `native/tests/game/test_parts_card_1880.cpp`.

## Fail-first
passes on base: parts card, person-paced: read with the pointer on it, it stays open; no row says 100 % beside others (Stage 1880): on the fizz bench nothing lies beneath the card, so F41's shutting (a hover bar opening beneath it) does not arise, and its jar is a pure liquid whose one row is rightly 100 %; the test holds these two as regression guards. F40, F42 and F43 were repaired without a case of their own; owed, with a bench that puts a neighbour under the card, a salt in water, and a long layer title.

## Cases (Stage 1880, the Judge's ruling on 2366)
- `a 99.8 % water with a salt in it is not 100 %…` (F39, F42): 300 g water with 0.0085 mol sodium chloride; on main a row says "100 %" and the list counts the ions. Person-paced: the pointer travels to the title a step a frame.
- `a title lying under the open notebook opens no card` (F40).
- `a long layer title stays in its box, its characters whole` (F43): 0.2 mol iron(III) nitrate in 100 g water; `paint_title_in` cuts by whole characters (`drop_last`) and holds the second line to the box too.
- `read with the pointer on it, it stays open` (F41) passes on base: the fizz bench has nothing beneath the card.
