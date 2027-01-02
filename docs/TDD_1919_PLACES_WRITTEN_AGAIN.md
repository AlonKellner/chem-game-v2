# Stage 1919: docs/roadmap/PUZZLE_PLACES.md never a conflict

Year1, 2027-01-02. `PUZZLE_PLACES.md` numbers every puzzle by its place, and is written from `data/puzzles.json` by
`tools/puzzle_places.py --write`. Every stage that adds or moves a puzzle renumbers the rows after it, so any two of them
conflict there, and the train holds the second until the first has landed (1900 behind 1903, this morning). The conflict
says nothing that the data does not.

## What

As Stage 1097 did for the credits:

- `.gitattributes`: `docs/roadmap/PUZZLE_PLACES.md merge=budget`: ours kept and marked (`tools/merge_budget.sh`).
- `tools/train.py`: `BUDGET_WRITER_OF` names its writer, so the train writes it again on the merged data.
- `tools/land.py`: `WRITTEN_FROM_DATA` names it, so a land whose merge left it behind writes and commits it first.
- `make budgets` writes it, for a merge in a worktree.

`test_puzzle_numbers.cpp` holds the file to the data, as before.

## What is left

The other file that puzzle stages meet in is `native/tests/game/test_puzzle_labels.cpp`, whose list of benches is one
line. It names 28 of the 81 puzzles. Reading it from `data/puzzles.json` ends the conflict and checks the other 53, but
changing it now would conflict with every puzzle stage queued. It is a stage of its own, after them.

## Tests

- `tools/test_merge_drivers.sh`: a puzzle put in on each side; no conflict, ours kept, the file marked. With main's
  `.gitattributes` it fails: "PUZZLE_PLACES.md conflicted".
- `tools/train.py`, `self_test_358`: the marked file's writer is the places' alone.

Tooling only: no behaviour of the lab and no record moves.
