# Stage 1640: the Version line settles itself

Tooling only. The first audit's own idea (2026-12-27; the Inbox's order, request 1778), its numbers: 13 of 34 repeated asks restarted on
GAME_SPEC.md's Version line (Stage 1619's count). The same day 1627, 1628 and 1630 edited it by hand, and 1630's land was refused for it.

- `merge_added.py` (GAME_SPEC.md's merge driver): a hunk that is the Version line alone, changed on both sides, takes the merged-in side:
  main's in a stage's merge of main, the train's in a train's, as `train.version_hunks_settled` has it since Stage 492. Any other line
  changed on both sides is a conflict as before.
- `make ask` refuses a stage whose Version line is not that of the main it stands on, or whose CHANGELOG.md does not begin with its title,
  and says the line to put back. INCOMPLETE does not go past it: its land would be refused.
- The title needed nothing in a merge: `merge_changelog.py` puts it first since Stage 1607.

Tests: `merge_added.py --self-test`, `ask_gate.py --self-test`.
