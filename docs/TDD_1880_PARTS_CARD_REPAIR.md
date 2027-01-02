# TDD 1880: the parts card's repairs (F39–F43)

Spec: GAME_SPEC §13.1. Watch's review after landing of Stages 1812 and 1798.

- F39 (blocker): a list row says "100 %" only of what is exactly pure; with others listed 99.5 % reads through `share_words`.
- F40: `parts_card_follow` and `parts_card_press` hold back under the notebook, its button, a reference tab, the notices and the debug panel (`covered_by_panels`, as `slot_card_press`).
- F41: `hud_hover_follow` knows the parts card: the pointer on it is with its vessel, so no hover bar opens beneath and the title stays.
- F42: `share_rows` counts the parts as `contents_title` does (a dissolved salt one unit, the air's gases none); the first row is what the title names; "N more" counts the same parts.
- F43: a layer title in its 240 px box is whole, else smaller (down to 10 px), else on two lines (`paint_title_in`); never out of the box.

Tests: `native/tests/game/test_parts_card_1880.cpp`.

## Fail-first
Test 1: on main the card shuts while the pointer reads it (F41).
