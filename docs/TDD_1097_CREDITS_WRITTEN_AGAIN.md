# Stage 1097: data/CREDITS.md never a conflict

Watch, 2026-12-24. Pack's 693, and nine stages behind it, waited behind 1040 for a conflict in `data/CREDITS.md`
alone. The file is written from the data by `tools/credits.py --write`: from `data/sources.json`, and since 1040 from
`data/references.json`. So a conflict in it says nothing the data does not. Stage 947's `merge=added` kept both sides'
added rows. A References section added by one side beside another side's lines still stopped it, and so it waited for a
person, or held its branch in the queue.

## What

- `.gitattributes`: `data/CREDITS.md merge=budget`. It is the shader's budgets' driver (Stage 358,
  `tools/merge_budget.sh`): ours kept, so the file stays well formed, and the git directory's `budget_rewrite`
  marked. Never a conflict.
- `tools/train.py`: `BUDGET_WRITER_OF` maps each file written from source to its writer (the credits:
  `tools/credits.py --write`). The train runs only the marked files' writers (Flow: a merge that marks only the credits
  runs no glslang, and does not fail where glslang is absent), writes those files again on the merged source, and
  commits them. A mark naming an unknown file runs every writer. Only the files a tree has are added.
- `make budgets` writes the credits too, for a merge in a worktree. While the mark stands, the gate says which files
  are left to write.
- The land's merge-tree checks (`tools/land.py`) already merge with the repository's drivers and a mark of their own,
  so the conductor's conflict check passes over the file with no change.
- `ctest credits_drift` holds the result to the data, as before.

`tools/merge_added.py` still names the credits among the files written from data (`WRITTEN`). Git no longer calls it
for them. GAME_SPEC.md (its §20 written from `data/simplifications.json`) stays on `added`, because the rest of
GAME_SPEC.md is prose.

## Self-tests

- `tools/test_merge_drivers.sh`: the credits, with a line added on both sides at one place, merge with no conflict.
  Ours is kept and the file is marked, and its attribute is `budget`.
- `tools/train.py --self-test` (`self_test_358`): a writer of the credits run by `budgets_rewritten`, its file
  committed alone; `writers_of` picks each marked file's writer, once.

Tooling only: no behaviour of the lab and no record moves.
