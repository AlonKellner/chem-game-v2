# TDD 424: the train's self-test keeps to a land state of its own (Stage 424)

The roadmap's T-DEV track. The user approved this on 2026-12-12 ("Approved, proceed"), after a status read found a
phantom entry in the land queue. This stage changes only `tools/train.py`'s self-test. Every digest, record and session
is as it was, and so is every gate, train and land.

## 1. What was found

`make land-status` listed "stage-1: on its way" (12-12 15:14). No branch `stage-1` exists. Its state,
`~/Library/Caches/chem-game-v2/land/stage-1.json` (`{"train": "on its way", "train_with": ["stage-1"]}`), was written
by a test:

- Every tools self-test that ctest runs was run under a scratch `HOME`. Only `tools/train.py --self-test` left files in
  its land folder: `stage-1.json`, `queue.json` (empty) and `queue.json.lock`.
- A trace of every write into that folder named the case: Stage 397's (`self_test_397`) calls `prepare`, which marks
  its branches "on its way" (`outcome`), outside the temporary `LAND_STATE_DIR` the other cases set for themselves.
- The same call took the real queue's lock, read it, took out the branches `prepare` left out (none in the case)
  and wrote it back as it was: no queued branch was ever lost, the queue only written again unchanged.
- ctest `train_self_test` runs in every gate, local and CI, so every local gate wrote it again: deleting the file did
  not last. It never moved a real land (no branch of that name), but the queue's display carried it.

## 2. Design

1. **`self_test()` runs the cases (`self_tests()`) in a temporary land state**: `LAND_STATE_DIR` set to a folder of
   its own for the whole suite. A case that keeps its own, as most do, restores the suite's afterwards, not the real one.
2. **A case that lets `LAND_STATE_DIR` go is caught.** For the suite's length `land.cache_dir` is wrapped: with the
   variable unset it gives a stray folder of the suite's, not the real state. After the cases, a file there fails the
   suite and is named. Every path the train and `land.py` write in the land state comes from `cache_dir`.

## 3. Verification

- `tools/train.py --self-test` (`self_test_424`): a case that saves a state with `LAND_STATE_DIR` unset fails the suite,
  its file named, and nothing reaches the land state outside; a case that saves within the suite's state passes.
- Every ctest tools self-test under a scratch `HOME` (`HOME=... python3 tools/X.py --self-test`): with this stage none
  writes into the land folder (before: the three files above). `tools/ci.py`'s failed there only because the scratch
  `HOME` has no `gh` login (its `train_states` case asks GitHub the repository's name; see Open).

## 4. Phases

| Phase | What | State |
|---|---|---|
| 424.1 | the train's self-test in a land state of its own; a case writing outside it fails the suite | done |
| 424.2 | after the land: the stray `stage-1.json`, `queue.json`'s empty write gone from the real land state; delete `stage-1.json` once | open |

## 5. Open

- `tools/ci.py --self-test`'s `train_states` case calls `gh repo view` where `GITHUB_REPOSITORY` is unset: a test that
  needs GitHub's login. It passes on this machine and on CI (the variable is set there); left as it is.
