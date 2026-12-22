# TDD 713: the sealed test set, ready to score (Stage 713)

**In short:** the engine evaluation's fourth step made ready (`docs/EVALUATION.md` §7 and §8): the 24 test cases written as
runs inside the sealed set, frozen before their first run, sealed again, and a workflow that scores them and prints the
total alone. Nothing is scored here: the first score is a run of `sealed-test.yml` on main that the user approves, in an
environment the user makes (the set-up sent with Stage 690's sign-off). No behaviour of the lab, no picture and no record
moves.

## 1. The runs

The test set's own `cases.json` (the 24 of the list the split gives the test, in the format of
`docs/evaluation/cases.json`) and its runs were written into the sealed folder on this Mac alone, as the validation cases
were (`docs/TDD_707_VALIDATION_CASES.md` §1): from the lab's tables alone, nothing run, no reading time chosen from a
run; each moment a run reads is noted in its session (707's fault). Frozen together (`test/runs/frozen.json`); the
scorer's check refuses none. Nothing of a case is written here or in the repository's other files (§7).

## 2. Sealed again

`docs/evaluation/sealed.tar.enc` now holds `test/` beside what Stage 690 sealed: SHA-256 in `docs/EVALUATION.md` §7.
Opened again with the key, it gives back the same files, and the scorer's check of them refuses none.

## 3. The workflow

`.github/workflows/sealed-test.yml`: by hand (workflow_dispatch), on main alone, in the environment `sealed-test` (its
secret `SEALED_TEST_KEY`; the user approves each run). It builds `chem_tool`, opens the sealed set in the runner's own
temporary folder, scores the test set (`evaluate.py score --set test`: its total and nothing of a case, ctest
`evaluate_scorer`), and prints that alone. On any failure it prints one line and none of the scorer's messages, which name
cases. A case is marked read in the runner's copy only; after the first score, `test/runs/frozen.json` in the sealed
folder is marked read by hand and sealed again, so the frozen-once rule (§4) holds on this Mac too.

## 4. Phases

| Phase | What | State |
|---|---|---|
| 1 | The 24 runs written and frozen in the sealed folder | done |
| 2 | Sealed again; the workflow; the docs | done |
| 3 | Gate, sign-off | done (inbox request 217) |
| 4 | The first score: the user's environment, then a run the user approves | waits for the user |
