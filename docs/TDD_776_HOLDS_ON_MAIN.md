# TDD 776: the land's holds move to main

Tooling only: no behaviour of the lab and no record moves.

## Why

- The user, 2026-12-22, about 17:30 UTC: "reduce the amount of jobs which need to run per stage and move them to be
  on main".
- The split agreed with Gate: the CI job set is Gate's; land.py's holds and the Mac's side are Flow's.
- `make land` ran Mac-only holds before a branch was queued: the pace hold (about a minute, plus a chem_tool build) and
  the GPU carry record (some 3 minutes on the GPU). It also refused a branch whose smooth record was walked on an older
  base, which made the session walk it again first.

| Phase | What | Test |
|---|---|---|
| 1 | `make land` holds neither pace nor carry by default and says so (`LAND_PACE=1`, `LAND_CARRY=1`: here too). A smooth record walked on an older base is queued all the same and said; main's walk holds it (`LAND_SMOOTH_STALE=0`: refused). | `land.py self-test` (the holds' own cases with `LAND_PACE=1 LAND_CARRY=1`) |
| 2 | `tools/main_holds.py run SHA`, started by `verify_main.py merged` after each land on the Mac. It runs `make pace-hold` and `make carry-gpu` in `.claude/worktrees/main-holds`, under the slots, where the files changed since the tip that last held can move them. One run at a time; the newest tip is taken after it. | `main_holds_self_test` |
| 3 | A hold that fails is put to the inbox as an ALARM naming the lands since the tip that last held, for a fix-forward stage. The held tip stays where it was, so the next run checks those lands again. A slower pace record still needs the user's word. `MAIN_HOLDS=0`: none run. | `main_holds_self_test` |
