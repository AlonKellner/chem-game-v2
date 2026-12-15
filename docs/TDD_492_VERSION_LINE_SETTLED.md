# TDD 492: a train keeps its own Version line where a branch's merge meets it (Stage 492)

Found from another session's report (Stage 491 left out twice, 2026-12-14 21:36). T-DEV. **In short:** no behaviour
of the lab changes, and no record does. Where a branch's merge into a train stops on GAME_SPEC.md's Version line alone,
the train keeps its own line and goes on.

## 1. What was found

- **The two lanes land side by side** (Stage 375). While the game lane's train ran (465, 473, 474, 476, 481, 482, made
  on main from before 486), the tooling lane landed 486 and 489, each writing GAME_SPEC.md's Version line on main.
- **A branch that merged main then** carried main's newer line (0.489.0). A train stacked on the running one starts
  from that train's tip, made on the older main, which has its own line (0.482.0). The merge stopped on that line, and
  the conductor left the branch out ("stage-491: conflict (GAME_SPEC.md): left out", twice).
- **It is no conflict of substance.** The train writes the line again for each stage it versions (`versioned`, from
  the train's tip so far), and the CHANGELOG has its own driver (Stage 358). Any branch that merges main while the
  other lane's train runs would be left out the same way.
- `git merge-tree origin/stage-491 origin/land/train`: one conflict, GAME_SPEC.md, one hunk, the Version line.

## 2. The design

- **`train.version_hunks_settled(text)`:** a file's text with conflict markers. Where every hunk's lines, on both
  sides (diff3's base aside), are Version lines alone, it gives the text with the train's side in each (the merge's
  theirs: the train's tip merged into the branch). Otherwise None.
- **`train.versions_settled(scratch)`:** where a merge's only unmerged file is GAME_SPEC.md and its hunks settle, the
  file is written and added.
- **`merged_train`:** a merge that stops so is committed with its own message, said in the log ("its merge met the
  train's Version line alone"); any other conflict leaves the branch out as before.

## 3. What was checked

- `tools/train.py --self-test` (`self_test_492`):
  - hunks of Version lines alone, also in diff3's form: settled to the train's line;
  - a hunk with any other line, or no conflict: not settled;
  - in a scratch repository: a branch and a train each changing the Version line, the branch also editing the file
    elsewhere: settled, the edit kept; a second conflict beside it: not settled.
- **The real case:** origin/stage-491 merged with origin/land/train in a scratch worktree: GAME_SPEC.md its only
  conflict, settled to `Version 0.482.0`, nothing else touched.

## Phases

| Phase | What | State |
|---|---|---|
| 1 | Found: a stacked train's Version line against main's | done |
| 2 | `version_hunks_settled`, `versions_settled`, `merged_train` | done |
| 3 | Self-test and the real merge | done |
| 4 | Docs | done |
