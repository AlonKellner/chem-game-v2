# Stage 1558: a label is constant by default

**The user, 2026-12-26 (via the inbox):** most labels are pre-written and constant; they do not change when the contents change, so a puzzle controls exactly what a label says. Only very specific labels update automatically. Empty vessels wear no label (Q-23, closed by 1508's test).

**What main does (read, not changed):** the declared label types (`lab/label_types.hpp`: given, mystery, marker; the player's own) all carry the bench author's text; none reads the vessel's contents. The goal label's words are its goal's name; only its met state and progress change (the goal's, not its words). A mystery's tick or cross shows only after the bench is solved, and then what it held. So no label updates with the contents today, and **no auto-updating kind exists**: the opt-in kind is to be added by the first puzzle that needs one, with its own test. Puzzles that keep an auto label: none.

**Change:** the rule in GAME_SPEC §13.10 and the walkthroughs' Names section; `test_label_constant.cpp`: the labels of puzzle 2's three cups and puzzle 37's six cups read the same words after pours that change their contents, and a self-test that the comparison tells different words apart.
**Records:** none move.
