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
