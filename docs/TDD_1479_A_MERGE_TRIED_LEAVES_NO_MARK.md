# TDD Stage 1479: a merge tried leaves no mark

Tooling; Watch; asked for after Chem found the main checkout's git directory full of marks (2026-12-25).

## What was wrong

The merge drivers (goldens, budgets, records) write what has to be made again into the git directory they run in. A merge
only tried (`git merge-tree`) runs them too. `make land-check` and the queue's probes give them a scratch file (Stage
417); the conductor's `merges_nothing` (Stage 877) did not, nor does a session asking git by hand which files two branches
conflict in. The main checkout had 270 lines in `records_remake`, 6 in `golden_rerecord`, 4 in `budget_rewrite`.

## What changes

- `land.git`: a `merge-tree` run with no environment of the caller's own gets the three marks' files in a directory thrown
  away. One place, so a new caller is covered too; the callers that read their marks (`check`) name their own as before.
- `make conflicts B=stage-N [ONTO='stage-M ...']` (`land.py conflicts`): the files in conflict with main, then with each
  named branch merged into main before it, each alone after main and the ones before (as the train merges them). The tips
  are said. Exit 1 where there is a conflict, 2 where a branch is not known.

## Tests

`land.py self-test`, `self_test_1479`: a scratch repository whose driver writes the records' mark. The conflicts are named
as they are; no mark is left by the command or by a bare `land.git("merge-tree", ...)`; the same merge asked of git
directly does leave one, so the test can fail.

## Left out

- **The old marks in the main checkout stay**: nothing is cleared here. What reads them is looked at first.
- `tools/follow.py` tries its merges in a scratch git directory of its own already.
