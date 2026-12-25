# Stage 1371: the thing pointed at told by its label, whatever is chosen

Playtest on main e609e6874 (the inbox, 2026-12-25): once anything had been taken up and put down, or chosen by the right
button, pointing at another thing no longer told its label, though that thing was put down. one_cup_short: the hand on
cup C said "C: holds acid, wants the oil"; cup A taken up and put down at square 20,18; the hand on cup C again said
"Nothing that can be told changed", and its element had no label. Esc, or the right button on that very cup, brought it
back (they clear or move the choice); a press on the bare bench did not.

## Why

A vessel's value in the tree, its label first (`told_of`, the one door, Stage 679), was given only to the item the
details show (`told_shown`: the one chosen once a choice is made) and, since Stage 1349, to the one under a hand that
carries something. Nothing else pointed at was told by its label.

## The mend

`ui_a11y.cpp` (`pointed_at`): the item the hand points at is told as the chosen one is, whatever is chosen; while the
hand carries something, the one under it (Stage 1349's). A sighted player in that state saw no fault: the details tell
the chosen cup A on the right, and the hand on cup C shows cup C's own card, its label on it. Only the tree had lost it.

Stacked on Stage 1349 (the one line both change).

## Tests

`puzzle help: at a person's pace: after a cup is taken up and put down, pointing at another cup tells its label, as before
anything was chosen (Stage 1371)` (`native/tests/game/test_puzzle_help.cpp`, a hand player's lines): on 1349's tip without
the mend it fails (three checks: "Nothing that can be told changed", no label in the element); with it, it passes, and
the tree's suites with it (hand player, a11y, a11y gaps, text player).

## Records

No record moves: the tree only.
