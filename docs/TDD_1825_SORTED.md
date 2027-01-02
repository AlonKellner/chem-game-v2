# TDD 1825: "A little tells all" is sorted into two rectangles

The user, 2027-01-01T16:53:30Z: "The dish works, but the feedback on getting it wrong is bad. What I want is to change the goal to be two
rectangles. And the beakers should be placed in the rectangle they belong to. If three beakers are in a goal and they are not all correct, it
fails permanently, requiring a puzzle reset to succeed, but also gives feedback on which of the beakers were correct and which were wrong. If
all are correct it says so and passes."

## The rule (GAME_SPEC §13.5, "A sorting goal")

| The rectangle holds | It says |
|---|---|
| none to two of the six cups | "cups of salt water: 2 of 3"; nothing of right or wrong |
| three, all its own | done, green, for good |
| three, not all its own | lost, red, for good; "2 of these belong here, 1 does not. Start the puzzle again."; a tick or a cross on each; "start again" over it |
| a cup with under half of its first water (Stage 1837; three quarters, and not counted, before it) | counted, and wrong; "too little left" over it |

- A cup is known by its id: what it was, not what was mixed into it. Two millilitres for the dish leave the smallest cup 87 %.
- What is in the hand stands nowhere (Stage 1559), so the third cup is judged as it is let go, not as it is carried over.
- A cup taken out before the third is no harm: the first two can be changed.
- The goal is a kind of its own in the data (`"sort"`), for any bench with rectangles; no code knows this puzzle.
- The judgement is in the save. The lab has no undo yet (only the trash gives back); the spec says that one, when it comes, carries the
  judgement over: to be agreed with Flow, whose it is.

## The look (the Judge, question 2235)

The stills were read before the gate: the look stands, with two changes. A cup that a rectangle has judged gets no tick or cross on its mystery
label, which would sit under the rectangle's own and answer both ways: the label tells what it held. The goals say what goes there, "cups of salt
water: 1 of 3"; the plates stay "salt water" and "water".

## Other riddles that could take it

None is changed here; the user plays this one first. The same question, which is which, with jugs or trays now: heavier_water (19a),
full_or_not (27a), acid_or_water (37), acid_water_base (38), four_clear_cups (41), two_dyes (44), one_dye_a_little_base (45), and the three lump
puzzles (same_room, same_weight, heavier_for_size).

## Tests

`test_sorted_1825.cpp`: passed and kept; failed and kept, through a save; what is counted; benches refused; and by hand at a person's pace, to
"start again". Main's tests of puzzle 27 (`test_puzzles_1334.cpp`, `test_puzzles_1451.cpp`, `test_mystery_labels.cpp`, both ways in
`puzzle_solutions.json`) put each cup in its rectangle where they poured it into a jug. In the way by density the dish is emptied back into its cup.

passes on base: goal strip: every shipped puzzle's every goal row shows its label whole, inside its box, none ending in "..." (Stage 1722): main has no sorting goal, so the line this stage changes there (such a row's words are followed by ": 0 of 3") has nothing to read on main; the case holds the same of every other row, as before.
