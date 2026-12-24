# TDD 1119: a train self-test never touches the conductor's real scratches

Tooling only: no behaviour of the lab and no record moves.

## Why (Watch, 2026-12-24 04:45)

1099's trains 261cfb657 and 612f5e8e1 were rechecked in `.claude/worktrees/train-tools-3`. While those rechecks ran there, the tree was checked out to 1108's and 1116's local heads (04:39 to 04:50). The recheck failed on files that were not the train's: split_build.py was missing, and "a conductor is running already" appeared.

## The cause

The cause was found with a git shim that logged and refused any checkout in `.claude/worktrees/train*`, plus a stack dump at `direct_claimed`. Stage 318's conductor case queues the tree's own HEAD and runs `conduct()`, which also starts the direct lane. On a tooling branch, Stage 811's self-tested path checked that HEAD out in the real scratch: `scratch_dir` read the real primary. So every `train.py --self-test` of a tooling branch did this, whether run by a session or by a train's own recheck.

| Phase | What | Test |
|---|---|---|
| 1 | Stage 318's case runs with DIRECT=0, as the other conductor cases do. In `--self-test`, `scratch_dir` puts the real primary's scratches under a temporary folder (SELF_TEST_PRIMARY). A case that patches `L.worktrees` keeps its own. | train self_test_1119; the shim run shows no git command in a real scratch |
