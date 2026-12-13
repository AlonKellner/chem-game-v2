# TDD 451: a land's refresh reads only branches' records (Stage 451)

The user, 2026-12-13: "Yes, go ahead with 451". The proposal was that the shares measured after a land are not
measured again where nothing they read has changed.

T-DEV. **In short:** no behaviour of the lab changes.
- The refresh after each land had been deleting the shares' follow-up state, so each land's follow-up measured again
  what the last had measured.
- The same refresh had been failing at every land since 2026-12-08.
- It now reads only branches' records. It forgets those of branches merged or gone, and makes no pre-land again
  unless asked.

## 1. What was found

- **The shares' follow-up already keys each measurement by its golden record's hash** (Stage 416, `follow_todo`).
  An experiment is measured again only where its record moved. Yet battery's record was the same at main's 34db7f83d,
  57fcd34ef and 4e791ab62, and it was measured at the first and again at the third.
- **Its state file was deleted.** `shares_follow.json` was gone at 21:20, minutes after it was last written. The land
  directory's `*.json` are read by `land.py refresh` (started after every land) as branches' records. A file whose
  name is no known branch is deleted as a branch gone. That covers `shares_follow.json` and the train's
  `train.results.*.json` and `train.estimate.*.json`.
- **The refresh had failed at every land since 2026-12-08** (90 tracebacks in `refresh.log`): `AttributeError: 'list'
  object has no attribute 'get'`. The train's `queue.json` is a list (Stage 276), and `recent_outcome` read it as a
  record. The files before it in the directory's order were deleted, and the rest of the refresh never ran.
  - The last pre-land a refresh made again was at 2026-12-08 09:50. For five days no other branch's pre-land was
    made again after a land, and nothing was missed: the train's own CI gate is a land's (Stage 306), and a pre-land
    is optional.
  - Made to work again, it would now make two branches' pre-lands again after each land (stage-404, stage-438), on
    this machine's CPU, for nothing a land reads.
- **What the deleted state cost** (`shares_follow.log`, each follow-up's runner-minutes from its run's jobs):

| main | experiments | runner-minutes | measured again with the same record |
|---|---|---|---|
| b57139489 | 12 | 44.5 | 0 |
| cef8e1b5d | 12 | 46.1 | 10 |
| fdb629d95 | 4 | 33.9 | 0 |
| feb0a8108 | 18 | 69.3 | 0 |
| 34db7f83d | 1 | 10.7 | 0 |
| 4e791ab62 | 1 | 8.9 | 1 (battery) |

  Of 213 runner-minutes, some 47 (22 %) measured again what was measured already.

## 2. The design

- **`land.a_state(f, s)`**: a file is a branch's record only where its JSON is an object and it is none of the files
  the tools keep beside the records: `queue.json`, `shares_follow.json`, `train.*.json`. A refresh never forgets any
  of those. It prunes the train's own files after a week, as the train's gate logs are pruned.
- **A refresh forgets the records of branches merged or gone, and that is all.** Re-making the other branches'
  pre-lands is off, as it has been in effect since 2026-12-08. `LAND_REFRESH_PRE=1` turns it on again. The refresh
  says what it did not make again, in `refresh.log`.
- **`make land`'s line** now says the records are forgotten, and says pre-lands are made again only where
  `LAND_REFRESH_PRE=1`.

## 3. What was measured

- **The refresh on a copy of the real land directory** (`LAND_STATE_DIR`, 199 files, a `shares_follow.json` and a
  train file dated two weeks back added):
  - exit 0;
  - "104 records forgotten; pre-lands not made again (stage-404, stage-438)";
  - 87 files left, among them `queue.json` and `shares_follow.json`;
  - the old train file pruned, the newer ones kept.

## 4. Tests

- **`land_refresh` (`land.py self-test`):** `a_state` holds a stage's and any branch's record, and never the queue (as
  a list or an object), the shares' follow-up, a train's results, or a list.

## 5. Phases

| Phase | What | State |
|---|---|---|
| 451.1 | The study: the follow-up's measurements again, its state deleted, the refresh failing since 2026-12-08 | done |
| 451.2 | `a_state`; the refresh's pre-lands off by default (`LAND_REFRESH_PRE=1`); the train's files pruned | built |
| 451.3 | The user's look | signed off (2026-12-13) |
| 451.4 | After the land: the next follow-ups measure no record twice (`shares_follow.log`) | after the land |

## 6. Open

- **The first land after this one** forgets the 104 stale records. Their branches are merged or gone, but for a
  train's outcome of the last day (Stage 296), which is kept.
