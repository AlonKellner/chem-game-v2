# TDD 1231: a pour by hand is told (Stage 1231)

Playtest (puzzles 1 and 2, four beginners, 2026-12-24; the inbox's word): a pour by hand gave a player by text nothing. 19 of 20 mL had gone over
and only the bottle's own reading had changed. Worse, the pour bar (Stage 345) and the target bar (Stage 381), which let a hand stop at a mark,
were painted and never told, so an exact pour by hand could not be known of without seeing the screen.

| | Before | Now |
|---|---|---|
| the tree, while a hand pours | nothing of the bars | `bar:pour` ("pour bar, layers") and `bar:into` ("target bar, cup c"): the mL in each, its liquids' boundaries, the target, and what the foot and the top of its part on the screen read (a cup low on the bench has its bar's foot past the screen's) |
| a pour stops | nothing | said once: "The pour has stopped: 28 mL poured into cup c, 51 mL left in layers" |

The bars are told from what `paint_bar` last painted, so the words and the picture cannot differ. A pour has stopped when no more than 0.05 mL/s
runs, or it is let go and turns back; the last drops its lip still gives are not counted.

## Tests (`native/tests/game/test_text_player.cpp`), pushed before the code

- Puzzle 1's oil poured off its water by hand from the words alone: the bar's place and size, its top's mL and the boundary give the height to point
  at; the pour stops there and is said, the wait ending with it; 20 g of oil and more over, no more than 0.5 g of water; held on, no more runs.
- By name: a held pour let go says what went over, as the cup reads it; one let go before it ran says nothing.
