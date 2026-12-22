# Stage 726: the remote's branches cleaned up

Tooling only: no behaviour of the lab and no record moves.

## Why

The user (2026-12-22, through the inbox): "add to the stage development cycle a remote cleanup phase which deletes
unused branches from remote". The remote held 786 branches (693 stage and other branches, 46 `land/`, 45 `run/`, a
`smoke/` and a `package/`); nothing deleted a stage's branch once it landed.

## What

- `tools/branch_cleanup.py landed BRANCH MAIN_SHA`, called by the train once it lands a train (`tools/train.py`):
  BRANCH and `land/BRANCH` deleted on origin where MAIN_SHA's history holds their tips. A branch queued again at a
  newer tip, or one the train held (its remote moved on), is kept; every deletion carries its lease
  (`--force-with-lease`), so a branch pushed again since it was read is kept. The worktree's local branch stays.
- `tools/branch_cleanup.py sweep [--delete] [--json]` (`make branches`, `DELETE=1`):
  - deleted (with `--delete`): a branch whose tip main holds and that nothing uses;
  - in use, kept: a worktree here on it, the train's queue (the branch and its `land/` branch), an inbox request still
    open (`open`, `escalated`) for it;
  - listed, never deleted: a branch main does not hold (the user decides those: rewriting history is theirs);
  - left to their own tools: `run/` and `gate/` (`tools/remote.py prune`), `land/train*`, `smoke/`, `package/`,
    `smooth-blame/`.
- The phase in `docs/WORKFLOW.md` ("Landing") and in `CLAUDE.md`'s Stage Workflow (step 6), the latter asked of the
  user in the sign-off.

## The sweep, before it ran (2026-12-22, 11:2x UTC)

786 branches: 643 main holds that nothing uses (to delete), 41 main holds that are in use (kept), 50 main does not
hold (listed for the user: 10 old `land/` branches of Stages 268-304, five old work branches, 35 stages in flight or
waiting on the train), the rest the tools' own. The one-time sweep runs once the stage is signed (`make branches
DELETE=1`); its outcome is added here.

## Checks

`branch_cleanup.py --self-test` (ctest `branch_cleanup_self_test`): a merged branch and its `land/` branch deleted; one
in use (a worktree's) kept; one main does not hold listed, not deleted; one unread listed apart; the queue's and an
open request's branches in use; after a land, the branch and its `land/` branch deleted with their leases, one main
does not hold kept; a batch refused deletes each alone, the refused one kept. `train.py --self-test` passes.

## Phases

| Phase | What | State |
|---|---|---|
| 1 | `branch_cleanup.py`, its self-test | done |
| 2 | The train's deletion after a land; `make branches`; docs | done |
| 3 | Sign-off (the inbox; CLAUDE.md's line the user's) | |
| 4 | The one-time sweep, its outcome here; land | |
