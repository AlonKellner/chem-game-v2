# TDD 1138: a worktree is dated by its last move

Tooling only: no behaviour of the lab and no record moves.

`tools/worktrees.py` leaves a tree alone for three hours after it was made or moved, and read that from the time of its
reflog's file. Stage 1125's `git maintenance run` expires reflogs, and writes every tree's file again as it does. After
its first run (2026-12-24 06:18) all of this Mac's trees read as fresh, 250 GB of them, with 50 GB free, and
a run every three hours would have kept them so. The time is now the reflog's last line's: when HEAD last moved.
Where there is no line to read, the file's time stands, as before.

Test: `worktrees_self_test`: its old trees have old lines in a file written now, as the maintenance leaves it.
