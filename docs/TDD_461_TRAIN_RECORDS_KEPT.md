# TDD 461: a train's records kept by what they are made from (Stage 461)

The user, 2026-12-14: "Very well, proceed with your recommendation". The recommendation was A, "the train's alum
records remake, reused when main moves by non-record files, with its parts run side by side", first.

T-DEV. **In short:** no behaviour of the lab changes, and no record does. The conductor no longer makes a train's
records twice when main moved between the two by files no record reads, and a remake's three runs go side by side.

## 1. What was found

- **The train makes records again on its tip** (Stage 359, Stage 367 `points_once`). When a merge marks an
  experiment's records (both sides made them), they are remade on the merged build; when a merge puts a parted
  experiment's points in doubt, its parts are checked. For alum, a remake takes 1,168 to 2,458 s and a check
  68 to 315 s (`train.log`, 2026-12-12 to 14).
- **The remake was paid twice for one train** (2026-12-13, Stage 444):

  | Time | Event |
  |---|---|
  | 22:27 | Train b1f2eaa6c passes CI. |
  | 22:48 | alum's records are remade on its tip (1,259 s). Meanwhile, the tooling lane landed 5 files on main. |
  | 22:48 | `remade_on` merges the train again on main. Its records differ (`alum.points.jsonl` and `data/pace.json`: a record's points sit at CPU shares and move at every record), so its merges "differ": the train is gated again. |
  | 22:48 | Main's `train.py` and `land.py` changed, so the conductor starts again on them. |
  | 23:08 | The new train makes alum's records again (1,168 s), then runs a second CI full gate (2,007 entries). |

  Nothing a record reads had changed: the tooling lane's files (`tools/`, `docs/`, the Makefile, CHANGELOG and
  GAME_SPEC's versions) are not the lab.
- **A remake was one run after another.** First `chem_tool verify IDS --record bench/verify --times data/times.json`
  (alum: two strict runs, the record's and the points', then the person run), then `tools/pace_survey.py` (one more
  run), then `check_pace.py --update` and `--make-parts`. The record, the person run and the survey read none of
  each other's files.

## 2. The design

- **Kept by what they are made from** (`tools/train.py`):
  - `records_key(scratch, ids)` is a hash of the train's merged tip's tree without the tooling lane's paths
    (`tooling_path`, Stage 375). Kept in it: the records' own tools (`tools/pace_survey.py`, `check_pace.py`,
    `shares.py`), and `native/CMakeLists.txt` with its tools' self-test lines dropped (`SELF_TEST_LINE`: a tooling
    stage adds one). The ids made and checked go in too.
  - After `points_once` puts a tip right, `records_kept` writes the result under its key in
    `land/train.records.json`, the last 16:
    - the commit that made the records; or
    - none, where they held.

    It is a file, not the conductor's memory: a conductor started again on main's new `train.py` keeps it, which is
    what happened at 22:48.
  - **On a later train with the same key**, `records_reused` replaces the work, provided that commit is still in the
    repository:
    - records that held hold again, and nothing is run;
    - records that were made have that commit's files taken from it and committed with its message.
  - **The safety net is unchanged.** The train's CI full gate holds every record (`verify_golden.*`), as it holds
    any train's. `LAND_RECORDS_REUSE=0` makes them again every time.
- **A second gate goes too.** The records taken are byte for byte the first train's, so `remade_on` finds no merge
  that differs: the verdict holds on the new main, and no second CI full gate runs (112 runner-minutes, 2026-12-13).
- **Side by side** (`tools/land.py`, `records_remade`):
  - The golden record (`verify IDS --record`, with its fallback to each side's kept record: `recorded_held`), the
    person run (`verify IDS --times data/times.json`) and the pace survey run at once.
  - `check_pace.py --update` and `--make-parts` follow, since the parts take the new record's points.
  - A person run that fails is said ("the person run (its time) failed"), and nothing is committed.

## 3. What was measured

- **A real alum remake**, `land.records_remade(".", "stage-461", ["alum"])` on main's code (8bc46a93), each run
  timed (a load of some 10 from the other sessions, another session's alum record beside it):

  | Run | Length | Start |
  |---|---|---|
  | `verify alum --times` (the person run) | 259 s | 2 s |
  | `pace_survey.py alum` | 391 s | 2 s |
  | `verify alum --record` (two strict runs: the record, the points) | 585 s | 2 s |
  | `check_pace.py --update` | 0 s | 587 s |
  | `check_pace.py --make-parts` | 125 s | 587 s |
  | **The whole** | **712 s** | |

  One after another, the same runs add up to 1,360 s, the train's 1,168 to 1,335 s. Side by side: 1.9x shorter. Only
  `alum.points.jsonl` (its points at CPU shares) and `data/pace.json` (its floor) changed. With Stage 462 the record is
  one run (315 s), so the remake comes to the survey's 391 s plus the parts: some 520 s, 2.6x shorter.
- **Reuse, on main's history.** `records_key` is the same across Stages 453, 456 and 458, which landed one after
  another on the tooling lane (b9c5d986 = 21a6fec4; 032a5785 = ca7de8f1 = 8bc46a93 = 099ea2f3), and it moves with
  Stage 452's lab (21a6fec4 to 032a5785). It takes 0.03 s on the whole tree. On 2026-12-13 the second train would have
  taken alum's records as they were made: no 1,168 s, and no second CI full gate.
- `tools/train.py --self-test` (f) holds both:
  - The train made again on a main moved by a tool's file and a doc takes the records' commit's files and message,
    and runs nothing. One that held holds again.
  - A lab file changed, or `tools/check_pace.py`, makes them again.
- `tools/land.py self-test` holds the side-by-side runs: the record, the person run and the survey in any order,
  then the floor and the parts; a person run that fails is said, and nothing is committed.

## 4. Phases

| Phase | What | State |
|---|---|---|
| 1 | `records_remade`: record, person run, survey side by side; self-test | done |
| 2 | `records_key`, `records_kept`, `records_reused` in `points_once`, kept in a file; self-test (f) | done |
| 3 | Checked on main's history: the key across the tooling lands | done |
| 4 | A real alum remake timed, each run's length (§3) | done |

## 5. Open

- **B, Stage 462:** alum's points are taken in its record's first run, so the second strict run goes.
- **A train whose records moved for a reason of its own** (another train's records landed between) is keyed apart
  and made again, as before.
