# TDD 358: CHANGELOG.md and the shader's budgets merge without a hand (Stage 358)

The user, 2026-12-09: "There seem to be a lot of dev friction in general, try to analyze it and think of ways to
improve the dev cycle", then "Go with your recommendation" (the friction analysis's items 3 and 4).

**In short:** tooling only. Every digest, record and session stays as it was.

## 1. What was found (12-07 to 12-09, the train's log and main's history)

- **CHANGELOG.md:** each stage adds `## Unreleased (DATE, Stage N; ...)` at the top, merged by git's union.
  - A branch carrying another stage's Unreleased entry (from an earlier merge of a branch, or main's before that
    stage landed) keeps it after merging main, where that stage is now released. The union keeps the Unreleased
    heading, and whatever of its body differs, above or below the released entry.
  - The train's lint refuses that: two branches were left out (336 for 141 minutes; 348 on 2026-12-09), and four
    refusals held a train 40 minutes.
  - Seven commits fixed it by hand after merging main (293, 297, 299, 331, 336, 344, 346), plus 352's on 2026-12-09.
  - The train's own settling (`settled_changelog`, Stage 306) dropped only an Unreleased entry the same as its
    released one, not a heading left alone.
- **The shader's budgets** (`tools/shader_budget.json`, `tools/pass_budget.json`): written from the per-pixel source
  by `tools/check_shader_budget.py --write` and `tools/pass_compile.py --write`.
  - Two stages that each grew the shader change the same numbers, and git's merge is a conflict: three branches
    were left out of a train (290 twice, 78 minutes; 330, 40 minutes).
  - Stage 357's check found two more coming on 2026-12-09: 352 and 319 against 345.
  - Neither side's numbers are the merged source's anyway. Both writers take six seconds on the Mac and give main's
    files to the byte.

## 2. The design

- **The `changelog` driver** (`tools/merge_changelog.py`, `.gitattributes`): git's union (`git merge-file --union`),
  then `settle`:
  - an Unreleased entry of a stage that also has a released entry goes, where its body is empty or every line of it
    is in the released one;
  - an Unreleased entry of a released stage with a new line stays where it is, for a person (the lint names it);
  - the Unreleased entries of stages not released go first, in their order (the train's own first, as before);
  - one blank line between entries.
  `land.settled_changelog`, the train's, is now this same rule, so a worktree's merge and the train's agree.
- **The `budget` driver** (`tools/merge_budget.sh`): where both sides changed a budget, ours is kept (well formed)
  and the file is named in the git directory's `budget_rewrite`, as `merge_golden.sh` marks a session.
  - **The train** (`make_train`): after a branch's merge marked them, `budgets_rewritten` runs both writers on the
    merged source and commits them ("Stage N: the shader's budgets written again on the merged source"). A writer
    that fails leaves the branch out as a conflict in them, with why.
  - **A worktree:** `make budgets` writes them and clears the mark. The gate (`gates.sh`'s `goldens_unchanged`)
    fails while the mark stands and says to run it.
  - `CHEM_BUDGET_MARK` sends a dry run's marks elsewhere, as `CHEM_GOLDEN_MARK` does.
- **Registration:** `tools/setup_git.sh` installs both drivers in the shared `.git/chem-drivers/` and registers
  them. A branch uses them once its `.gitattributes` names them, that is, once it has merged main after this stage.

## 3. Phases

| Phase | What | State |
|---|---|---|
| 358.1 | `merge_changelog.py` (`settle`, the driver), `land.settled_changelog` on it; `.gitattributes`, `setup_git.sh` | built |
| 358.2 | `merge_budget.sh`; the train's `budgets_rewritten`; `make budgets`; the gate's line | built |
| 358.3 | The user's sign-off | |

## 4. Tests

- ctest `merge_changelog_self_test`:
  - a heading left alone, dropped;
  - a copy, dropped;
  - a released stage's entry with a new line, kept where it is;
  - an Unreleased entry below a released one, put first;
  - the train's own stage first of all;
  - a blank line;
  - as git's driver on 2026-12-09's case: 348 holding 346's Unreleased entry, main having released 346 and 265.
- ctest `land_self_test`: the train's settling cases of Stages 306 and 318, unchanged, now on the shared rule.
- ctest `merge_drivers` (`tools/test_merge_drivers.sh`, a scratch repository):
  - both sides grow `tools/shader_budget.json`: no conflict, ours kept, marked;
  - main released Stage 6 while the branch held it Unreleased beside its own Stage 7: settled to three entries,
    Stage 7's first, no Unreleased copy of 6.
- ctest `train_self_test` (`self_test_358`):
  - the budgets written and committed with the stage's message;
  - nothing new, no commit;
  - a writer that fails said with its output.

## 5. Open

- **Branches before this stage** merge CHANGELOG.md by union until they merge main, and the train settles them as
  before (now by the shared rule).
- **The runners' glslang** may count a pass's SPIR-V a little differently (`shader_compiles` allows 2 %). The train
  writes the budgets with the Mac's tools, as a stage does.
