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
waiting on the train), the rest the tools' own.

## The sweep (2026-12-22, after the sign-off, inbox request 232)

`branch_cleanup.py sweep --delete`: 785 branches read; 643 main held that nothing used, all 643 deleted; 45 main holds
kept in use; 47 main does not hold, listed for the user and none deleted: `land/stage-268`, `-269`, `-270`, `-275`,
`-278`, `-281`, `-289`, `-290`, `-294`, `-304`; `mercury`, `reflection-branches-wip`, `scratch-342-conv`,
`spirit-burner-wip`, `stage-112-columns-wip`, `stage-171`, `stage-228`, `stage-404`; and 29 stages in flight or on the
train (648, 652, 665, 669, 670, 675, 677, 679, 680, 683, 691-693, 697, 698, 702-704, 707, 708, 711, 713, 715, 717,
718, 722-724, 726). The remote holds 143 branches after it.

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
| 3 | Sign-off (inbox request 232; CLAUDE.md's line kept: the user's own words) | done |
| 4 | The one-time sweep (643 deleted), its outcome here; land | done; land |
