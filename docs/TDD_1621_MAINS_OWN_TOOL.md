# Stage 1621: a branch is reviewed by main's own tool

Tooling only, the review gate (Stages 1591, 1619, 1620). Found by reading the first two reviews made after 1619 landed (Stage 1613,
b1b48baf1 and 26e87a0c2).

`make review` ran the branch's copy of `tools/review_gate.py`, and took the instructions from main. 1613 left main before 1619: its
reviewer was told to judge each changed check, and had no field to say it in. A branch that far behind could loosen a test, and
neither the tool nor the lock would have asked about it. 1613 itself changes no such place.

- **`make review` runs main's tool** (`by_main`): where the branch's copy is another, main's `tools/` is unpacked aside and run on the
  branch's worktree. A branch that changes the gate is reviewed by main's gate too.
- **The lock asks** (`sound`): the reviewer's answers are kept in the record (`judged`). A record made under prompt v3 or later without
  them, for a change that has such places, does not count. Records under v1 and v2 stand as they did.

A branch from before this stage still has the older `make review`; the lock is what holds it, and says to merge main.

Test: `review_gate.py --self-test`: such a record is refused by both locks, with the answers it is taken; a branch whose tool differs
from main's runs main's, with its arguments and its exit code.
