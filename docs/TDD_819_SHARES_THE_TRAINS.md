# TDD 819: a game branch lands alone though main's measured shares are applied with it

Tooling only: no behaviour of the lab and no record moves.

## Why (2026-12-22 21:19, the exception that landed 810)

810's direct land was refused: "made on main's e973283bd it differs from what its gate judged in
bench/verify/shares_pending.txt, data/shares.json". A game scratch writes the shares measured on main after their land
into its tip (Stage 416, `shares_applied`). The stray check then counts that commit against the branch. So every game
branch's direct land (Stage 771) is refused while any share is pending, and a held train's verdict is gated again for
the same reason. The shares' follow-up commit is the train's own, not the branch's: neither check counts its two files.

| Phase | What | Test |
|---|---|---|
| 1 | `SHARES_FILES` (data/shares.json, bench/verify/shares_pending.txt) left out of direct_land's stray files and of a held train's stray merges | `train --self-test` (self_test_811's case: a branch with the shares' files lands) |
