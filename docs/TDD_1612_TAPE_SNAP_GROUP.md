# TDD 1612: a selection let go on a mark's tape

Stacked on Stage 1559 (its follow-up, named in its ask). GAME_SPEC §13.24 "The hand".

## Why

Stage 1559's fifth review (Opus 5.6, PASS) found the tape's snap (`snap_to_mark`) only in a single thing's drop:
- a chosen pair carried by a cup's middle and let go on the tape went through `drop_group`, which moves by the pointer,
  and landed a row low, `on_mark` 0;
- a cup standing a row low over a tape (left so by such a drop), taken through the tape and let go there again, was
  `own_place` and nothing moved.
1559 narrowed its spec sentence to a single thing's drop and left these here.

## What is built

- `drop_group`: the square the carrying item goes to is snapped as a single thing's is; the selection moves by the
  same step.
- `own_place`: on the bench, a release whose snapped square differs from where the thing stands is not its own place,
  so the drop goes on and the snap places it.

## Tests (`test_marks.cpp`, at a person's pace)

1. A pair chosen with Shift, dragged by a cup's middle and let go with the pointer on A: that cup on A, the other moved
   by the same step, nothing said.
2. A cup standing a row low over B, picked up by a press on B's tape and let go there again: on B.

Both fail on 1559's controls (`on_mark` 0 each).

## Left out

A water tap's pillar under a mark (1559's skip in `item_at`'s tap test) has no test of its own: no bench holds both yet.

## Records

None move: no experiment's bench holds a mark.
