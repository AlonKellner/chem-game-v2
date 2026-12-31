# Stage 1789: a gate red by main's known failures alone has passed

The Judge, 2026-12-31, from the user's question of 16:15:33Z on failing fast. 5 of the 6 red gates of Stages 1767, 1772 and 1777 looked at here were red by
`lab_tests.rekey.2` alone, a test known to fail on main.

## What was there already

`train.own_gate` tells such a gate from a failed one (Stages 337, 447), and `make ask`, `make review` and the land take its word. Asked again today of those six:
five are main's, and one, with `lab_tests.puzzle_2a.12`, is the stage's own.

## What was missing

`make remote-check`, which a session waits on, said "failed" and left with 1. It now asks `train.own_gate` too, says
`PASSED but for main's own known failures (...)` and leaves with 0. What may be known is not widened.

## Tests

- `tools/remote.py --self-test`, `self_test_1789`: known alone passes and is named; failed, records alone and not known do not pass.
- One failure beside a known one, and a known one past its hours: `tools/train.py --self-test`, there before.

- `tools/review_gate.py --self-test`, `in_hunks`: a record file changed in three hunks is asked as one place, ruled on and signed; a fourth hunk is asked anew.
  It holds Stage 1788's mend of what stopped request 2131 (Stage 1785): the check of Stage 1696 read the same ruling by git's hunks and called the text changed.
  Seen to fail with that check as it was before 1788.

## The cut

`docs/SESSIONS.md`: a stage not asked 8 hours after its first gate is cut. The Judge's order also had "or blocked twice on one function"; since Stage 1786 no
review blocks a stage before its land, so that half has nothing to act on and is left out.
