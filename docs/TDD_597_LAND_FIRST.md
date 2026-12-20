# TDD 597: land first, approve after (Stage 597)

The user's decision (2026-12-19), asked after the KPI's measure: "Land first, approve after" over "only after a merge"
and "keep approvals as now". T-DEV. **In short:** no behaviour of the lab changes, and no record does. A reading that
moved beyond its instrument's resolution is recorded and listed for the user, and the stage goes on; the user looks at
the list when back (`make approvals`), and a reading not taken becomes a fix-forward stage.

## 1. What was found

- **The KPI (2026-12-19 21:10):** 72 h, 6.46 h wasted a landed stage (42 landed): 90 h of the delay stages out of the
  queue after a failed train.
- **The fixes were quick; the approvals were not.** The stages out longest, by their commits after the train failed:

  | Stage | Out | Fixed | The user's approval of its records | Waited |
  |---|---|---|---|---|
  | 514 | 12-16 11:55 | 12-17 01:42 (its pace on main's) | 08:42 ("approved by the user"), again 09:49 after the next merge | 7 h |
  | 441 | 12-16 00:53 | 04:50 ("three beyond") | 09:44 ("recorded with the user's approval") | 5 h |
  | 567 | 12-18 01:18 | 01:35 (its fix), 03:04 (main merged, records taken) | 17:29 ("quota as the user approved") | 14 h |

  Each merge of main moved the records again, and each move beyond a resolution waited for the user, at night.
- Of the 12 stages out after a failed train since 12-15, the median was out 3.6 h and the mean 10.3 h (123 h in all).

## 2. The design

- **The list** (`tools/approvals.py`): a record made again with readings beyond their resolution leaves a list of
  what moved (the tool's own lines), by whom (the branch, or "the train of ..."), at which commit. This Mac's
  (records are made here alone): `~/Library/Caches/chem-game-v2/approvals/pending/`; taken: `done/`. The same list
  again (a train made again) is one list; one taken is not listed again.
- **Where it is written** (each with `APPROVE_LATER=0` as before):
  - `make verify-record` and `make records` (`tools/records_fan.py --later`): a record chem_tool kept ("MOVED ...
    (kept: --approved ...") is made with `--approved`, its lines listed. `APPROVED=1` (the user approved already):
    not listed; `APPROVED=0`: kept, as before;
  - `make sessions`: a session's readings BEYOND their resolution, recorded, its table listed. One whose readings
    cannot be compared still waits for `APPROVED=1`;
  - the pre-land, the train, `make remake` (`tools/land.py`'s `later`, `sessions_later`): a golden record moved beyond
    both sides' (`recorded_held`), a parted experiment's record (`points_checked`), the sessions (`rerecord`). A run
    that failed (no record kept for a move) and a session with nothing to hold it to are the branch's, as before.
- **Said at every make** (`_approvals_banner`): "N lists of readings recorded beyond their resolution wait for the
  user (make approvals)". `make approvals` prints them, numbered; `make approvals DONE=1,2` or `DONE=all` takes them.
- **The rule's text** (CLAUDE.md "Stage Workflow" 4, `docs/WORKFLOW.md` "Records"): a stage shows its own table at its
  sign-off; after it nothing waits. Smooth's, carry's and the estimators' records still wait for `APPROVED=1` (§5).

## 3. What was checked

- `tools/approvals.py --self-test` (ctest `approvals_self_test`): chem_tool's MOVED lines read with their reports;
  one list for the same move twice; listed, shown, taken by number and all; one taken not listed again.
- `tools/records_fan.py --self-test`: a kept record made with `--approved` and listed under `--later`; without it, or
  a run that failed otherwise, as before.
- `tools/land.py self-test` (ctest `land_refresh`): `records_remade` with a move beyond its resolution: made with
  `--approved`, `([ksp], [])`, listed by the branch; a failed run still the branch's; `APPROVE_LATER=0` as before;
  `sessions_later` lists moved readings and keeps a session with nothing to hold it to.
- `tools/train.py --self-test` (ctest `train_self_test`): case (c') the train of three whose second merge moves alum
  beyond its resolution, said as chem_tool says it: all three carried, `--approved` on the tip, one list by "the train
  of stage-1, stage-2, stage-3". Case (c), the old fake's bare "MOVED", still leaves stage-2 out.
- Every self-test lists into a scratch directory (`CHEM_APPROVALS`), never the user's.

## 4. Phases

| Phase | What | State |
|---|---|---|
| 597.1 | `tools/approvals.py`: the list, `make approvals`, the banner | done |
| 597.2 | verify-record (`records_fan.py --later`) and `make sessions` record and list | done |
| 597.3 | the pre-land, the train and `make remake` record and list (`land.py`: `later`, `sessions_later`) | done |
| 597.4 | CLAUDE.md, WORKFLOW.md: the rule as the user set it | done |

## 5. Open

- 597.5 (after the land): the KPI's "left out: records" and stages' waits for approvals, over some days.
- 597.6: smooth's, carry's and the estimators' records (`APPROVED=1` for a row new or worse) are not on the list;
  the user's question was the readings' resolution. The same mechanism would take them, if the user asks.
