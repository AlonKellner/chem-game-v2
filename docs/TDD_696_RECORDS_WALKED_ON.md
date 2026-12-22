# Stage 696: a smooth record names the commit it was walked on, and a stale one is refused at the land

**Stage:** 696 (2026-12-22; the inbox, question 173, answer A on the user's behalf). GAME_SPEC §12.8 (`SM1`). Tooling
only: no behaviour of the lab and no record moves.

## 1. Why

Stage 588 rewrote `bench/smooth/*.json` from a walk on its branch at 0baa9d587, a base without stages that had landed
before it. Its records held none of the rows those stages made, and main's next walk read them as new (alum, mixtures
and more; found by Smooth's and Wall's tracing, the inbox 2026-12-22). Session records and golden records are re-made
on the merged build (Stage 359). Nothing tied a smooth record to the code it was walked on.

## 2. What changes

- **A record names its walk's commit** (`walked_on`): `make smooth-record` writes the worktree's commit as the walk
  starts, and `smooth_record.py write` writes the current commit.
- **`make land` refuses a branch whose changed smooth record was walked before the branch last merged main**: its
  `walked_on` must be at or past the merge base of the branch and main. It names each experiment and the command
  (`make smooth-record ID=...` on the tip). A record written before this stage names no commit, and is refused where the
  branch changes it. `LAND_SMOOTH_STALE=1`: queued all the same, said.
- **A record changed in its owners alone passes**: owners are written by hand (Stage 645) with no new walk.

## 3. What it leaves

- **Main moving between the branch's last merge and its land.** The train merges main again, and the records are not
  walked on that merge. This is the window golden records had before Stage 359. The inbox chose the cheap guard that
  refuses early (question 173); the train's re-walk (option B, about 5 runner-minutes an experiment) was not taken.
- **The rows main reads as new today** are not recorded here. That needs the user's word, which comes through request
  170 (Wall's: Stage 591's rows) and Smooth's question (Stage 588's).

## Checks

- `smooth_record_self_test`: a written record names its commit. Of a branch's files, a record walked before the base is
  stale, one with no commit is stale, one walked after is not, one changed in its owners alone is not, and other files
  are ignored. The message names the command.
- By hand, in a clone: a branch whose `alum` record was walked on d18c86239 and which then merged main at d98f6b760 is
  refused, with the command. Walked again on its tip, it is held.

## Phases

| Phase | Status |
|---|---|
| `walked_on` written; the land's check | done |
