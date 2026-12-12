# TDD 395: a document both add lines to leaves a train's verdict (Stage 395)

The roadmap's T-DEV track; the dev-cycle KPI (Stage 361, `make kpi`): a stage's delay, CI's waste. This stage
changes only the tools. Every digest, record and session is as it was.

## 1. What was found

On 2026-12-10, a game train was gated twice:

- **09:10, the first gate.** Train 2a6e2401e (Stages 383 and 369) passed CI's full gate: 37 minutes, 17 of them
  waiting for runners, 108 runner-minutes.
- **Meanwhile, a tooling land.** The tooling lane had landed Stages 384 and 385 on main.
- **The verdict was thrown away.** `tools/train.py`'s `carried_over` (Stage 375) found that main and the train had
  both changed `docs/ARCHITECTURE.md`. It would not carry the verdict over, so the train was made and gated again
  (317e250a7).

Nothing needed the second gate:

- **Every stage adds its lines to `docs/ARCHITECTURE.md`** (CLAUDE.md's Stage Workflow, step 5).
- **`.gitattributes` merges the file with the `added` driver** (`tools/merge_added.py`, Stage 275): both sides'
  added lines are kept, and only an edit of one line by both is a conflict.
- **No gate's entry reads the file.** No `reads:` label names it, and none of the impact map's 2,184 entries read
  anything under `docs/`.

Every tooling land during a game train's CI would do the same. Since Stage 375 that is the tooling lane's ordinary
case.

## 2. The design (`tools/train.py`)

- **`ADDED_FILES`** names the documents the `added` driver merges and no gate reads: `docs/ARCHITECTURE.md` and
  `docs/roadmap/REQUIREMENTS.md`.
- **`carried_over`** leaves them out of the files both main and the train changed, as it already leaves out
  `VERSION_FILES`. A game train's verdict over a tooling land then holds where the only shared files are these.
- **The merge on the new main checks the rest.** `remade_on` merges the train's branches on the new main. If two
  stages edited the same line, the `added` driver leaves a conflict, `prepare` leaves the branch out, and the train
  is gated again as before.

## 3. Tests (`tools/train.py --self-test`, ctest `train_self_test`)

- Main and a game train both changed `docs/ARCHITECTURE.md`, and main's other change is the tooling lane's: the
  verdict holds.
- Both changed `docs/WORKFLOW.md`, a document the `added` driver does not merge: the train is gated again.

## 4. Phases

| Phase | What | State |
|---|---|---|
| 395.1 | `ADDED_FILES`; `carried_over` leaves them out | done |
| 395.2 | after the land: a game train's verdict carried over a tooling land that added to ARCHITECTURE.md | after the land |
