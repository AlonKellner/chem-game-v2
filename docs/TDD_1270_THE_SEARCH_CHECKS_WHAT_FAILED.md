# TDD 1270: the search for whose failure checks what failed, and ends where a branch was taken out

Where a train's records or points do not hold on its tip, the train is bisected (Stage 1004, `bisect_whose` in `tools/train.py`): the first
half of its branches merged and checked, then the half with the failure, until one is left.

On 2026-12-24 at 20:40 a train of nine failed on one line, `separate`'s pace floor. Each check of the search made again every record its
merges had marked, some 80 experiments: 33 minutes for the first four branches, 32 for the first six, with two more checks to come. No
other experiment's record says anything of whose `separate` is.

At 21:25 the branch at fault, stage-1167, was taken out of the queue to end the search. It did not end: the merges skip a branch taken out
(Stage 1099), so no check after it can fail, and the last branch in line, stage-1091, would have been left out for a failure not its own.

- `failed_ids`: the experiments the failure names. The search's checks make those alone again. Where a line names none of the train's marked
  experiments (a build that failed), every one is checked, as before.
- A branch of the train taken out of the queue ends the search before its next check: the train is made again without it, and no branch is
  blamed. If the failure was another's, that train fails and is searched in its turn.

What lands is held as before: the train made again after the search has all its records and points checked on its tip, then CI's full gate.

Self-test: `tools/train.py --self-test` (`self_test_1004_bisect`): the failing experiment alone checked; the branch at fault taken out after the
first check, and after the last.
