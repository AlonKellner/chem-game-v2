# TDD 831: A validation case's harness mendable after its reading (Stage 831)

The user, 2026-12-22, the inbox's question 421: A. `docs/EVALUATION.md` §4 had let a case written wrong be mended only
before any reading. Chem found the validation case `silver-chloride-in-ammonia-25c` misread by its own harness: its
"before" was the flask's first reading, which comes after the silver chloride has come to its balance with the ammonia,
so before less after was about 0 (E −11.59) while the engine dissolves some 0.13 mol/L. Tooling and docs only: no
behaviour of the lab, no record moves; the test set's rule unchanged.

## 1. The rule (EVALUATION.md §4)

A validation case's harness error, a reading taken at the wrong moment or of the wrong quantity, may be mended after a
reading: its working changed and nothing else (never a value, a constant, the setup, the session or the bench). Its why,
the working before and after and the score before and after are logged in `frozen.json` and `VALIDATION.md`. A test case
is frozen once, as before.

## 2. The scorer (`tools/evaluate.py`)

- Each frozen entry keeps, beside its whole hash, its `parts`: the hash of its run file with every reading's working
  left out (`frame`) and the hash of its session's and bench's files (`rest`), and the workings themselves (`values`).
  Entries frozen before are given theirs when frozen again unchanged (all 36 here).
- `freeze CASE --harness WHY --e-before E`: for a validation case alone; refused where the parts differ (anything but a
  working changed) or E is not given. History gains the old hash, its reading's date, the workings before and after and
  E before; the case is unread again, and its next score writes E after into that entry.
- `tools/test_evaluate.py`: a change to what was measured refused, one without `--e-before` refused, a working's change
  mended with its history, the score after logged, a test case refused.

## 3. The case mended

`(({cell silver_chloride s g @ before} − {cell silver_chloride s g}) / 143.32) / …` became `((8.6 − {cell
silver_chloride s g}) / 143.32) / …`: the 8.6 g weighed in is the bench's own amount, as the run's working already takes
the water's 96.5 g and the ammonia's amount. Scored again: 0.1327 against 0.147 mol/L (U95 0.013), E −1.10, just outside
(the open flask's ammonia leaving, its simplification). The validation set stays 1 of 24; the median |E| of the five run
falls from 5.31 to 1.40.

## 4. Phases

| Phase | What | State |
|---|---|---|
| 1 | §4's rule; the scorer's `--harness` and its tests | done |
| 2 | Every case's parts kept; the case mended and frozen; the set scored again | done |
| 3 | Sign-off | the inbox, on the user's behalf, 2026-12-22 (inbox request 436) |

Stage 829 (the provisional note, before the user's answer) is superseded by this: its VALIDATION.md row is this one's.
