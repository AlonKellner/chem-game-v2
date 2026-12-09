# TDD 366: a train's culprit search looks past an entry a later branch adds (Stage 366)

The roadmap's T-DEV track; the dev-cycle KPI (Stage 361, `make kpi`): its "failed trains" delay. Tooling alone: every
digest, record and session as it was.

## 1. What was found

- **Train 623d7599f** (2026-12-09 14:04, 11 stages) failed CI's full gate on six entries new to main:
  `lab_tests.a11y_colour.6`, `alum_lab.3`, `kept.3`, `play_person.1.0`, `play_person.1.1`, `ui.39`.
- Stage 337's culprit search ran them on the first branch's merge (Stage 354's). Five ran and passed; `ui.39` was not
  in that build: an entry is its file's n-th case (`lab_tests.<file>.<n>`), and a later branch added cases to
  `test_ui.cpp`. `probe` took "not every entry found here" for a probe that could not run, so the search stopped:
  "stage-354's merge could not be run here: halved" (15:06).
- The halving cost one more CI gate (the halved train's own, some 55 minutes with its waits). The half then failed
  its local tier on `kept.3` alone, and that search found Stage 345 at once.

## 2. The design

- **`present(entries, listing)`**: the entries a build has, from `ctest -N`'s "Test #n: name" lines.
- **`probe`** lists its merge's build (`ctest --test-dir native/build-core -N`) after building it. It runs only the
  failed entries the build has, and says in its log which it has not. With none of them it is a pass: what a merge
  has not cannot fail there. When the listing itself fails, every entry is run, as before.
- **What the search is then:** a merge where the entries the build has pass is not the culprit's, and the bisection
  goes on. An entry named by position may be another case in an earlier build (cases inserted above it). It is run as
  it is there, and a failure there is still a failure that merge brings.

## 3. Phases

| Phase | What | State |
|---|---|---|
| 366.1 | `train.present`, `probe` runs what its build has; self-test | built |
| 366.2 | The user's sign-off ("Approved": 365-368 signed off together, 2026-12-09) | done |

## 4. Tests

- `tools/train.py --self-test` (ctest `train_self_test`): `present` keeps the listed entries in their order, drops
  one a build has not (`ui.39` against a listing of `ui.3`), and gives none for an empty list. The real `ctest -N`
  format was checked on the train's build tree (`  Test  #586: lab_tests.a11y_colour.6`).

## 5. Open

- None.
