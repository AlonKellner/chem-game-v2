# Stage 1111: GAME_SPEC §20 written again when a merge takes simplifications from both sides

Flow, 2026-12-24. Tonight's train a394b34df failed `simplifications_drift`. At 944's merge, GAME_SPEC §20 and
`data/simplifications.json` took the added rows in different orders: 944 before 827 in one, after it in the other. Both
files merge by the added-rows drivers (`added`, `tables`), so any two stages that each add a simplification can meet
this, as `data/CREDITS.md` did before Stage 1097.

## What

- `tools/merge_tables.py`: where `data/simplifications.json` merged from both sides (the merged text is neither the
  base's nor theirs), `GAME_SPEC.md` is named in the budget mark (`budget_rewrite`, or `CHEM_BUDGET_MARK` for the land's
  merge-tree looks). `WRITTEN_FROM` maps each data file to the document written from it.

  The mark comes from that file's merge alone. A merge of GAME_SPEC.md's other sections, which stay on the `added`
  driver, marks nothing.
- `tools/train.py`: `BUDGET_WRITER_OF["GAME_SPEC.md"]` is `tools/simplifications.py --write`. The train writes §20
  again on the merged data and commits it, by Stage 1097's `budgets_rewritten`, with only the marked files' writers.
- `make budgets` writes §20 too.

## Flow's two checks

1. `--write` rewrites §20 alone. `simplifications.py --self-test` now writes §20 with its rows reversed and asserts that
   everything before and after the section, the Version line among it, is as it was.
2. The writer never runs on a conflicted file. In the train's `prepare`, a merge that fails is aborted and the branch
   is left out as a conflict (`continue`) before the marks are read, so `budgets_rewritten` runs only on a merge that
   committed.

## Self-tests

- `tools/test_merge_drivers.sh`: a simplification added on each side. It merges by value, both rows are kept, and
  GAME_SPEC.md is marked. One side's change alone marks nothing.
- `tools/simplifications.py --self-test`: --write stays inside §20.
- `tools/train.py --self-test`: passes.

Tooling only: no behaviour of the lab and no record moves.
