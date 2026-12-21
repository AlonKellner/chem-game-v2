# TDD 657: a red daily walk's SM1 rows attributed to the land that made them (Stage 657)

**In short:** the daily smooth walk (`smooth.yml`, SM1, Stage 579) goes red when a row is new or worse than its record,
but it says only that main now has it. Nobody owned it: it waited for a session that happened to look. Now a red walk
starts `smooth-blame.yml`, which finds each new or worse row's good commit in the walks kept before it, bisects main's
first-parent line from there with shared builds, and names the land that made the row. The alarms (Stage 628) put each
stage's rows to the Inbox with that stage's owner. Main's records are not touched.

No behaviour of the lab changes, and no record does.

The inbox's answer to q97 (2026-12-21, on the user's behalf): "Then (c), SM1 attribution on a red daily walk, before
(b)."

## 1. The measurement

- `smooth.yml` at 2026-12-21's 02:37 (run 50715737092) was red: 22 rows new or worse in 15 experiments. Nothing said
  whose, and the rows had stood on main for between one and three days.
- Bisecting each experiment alone (the first version, run 50770294900: `rate` alone) placed its row on Stage 589 in 6
  probes and took 43 minutes, about 7 a probe, 5.5 of them the build. For 15 experiments that is about 17 runner-hours
  a red walk: too much.

## 2. What changes

- **`tools/smooth_record.py`**: `more_rows(now, kept)` gives each row new or worse than the record, with its kind;
  `compare` says them from it as before (its output over the 93 walks is the same, 457 lines).
- **`tools/smooth_blame.py`**:
  - `plan`: the red run's walks (artifacts `walks-K`) against main's records at its commit (`flagged`); the walks of the
    `RUNS_BACK` (10) runs before it give each row its good commit, the newest whose walk played and showed without the
    row (`plan_rows`). Rows older than every walk read are said so and not searched. The experiments with a row to
    search are shared by their measured walk costs into `BLAME_SHARES` (3) jobs (`smooth_record.shared`).
  - `bisect --share K`: one job's experiments searched together. A probe is a commit: one build of `chem_tool`, then
    each experiment with a row still open across that commit walked there (`BLAME_WALKS_AT_ONCE`, 2, side by side).
    The probe goes to the middle of the widest open range. A walk that did not play or show is a skip, for its
    experiment alone. Each row ends on its first bad commit (`owner_of`: the stage its merge names), or on the
    candidates left.
  - **Rows placed before** (`carry`): the earlier blames' rows (`BLAMES_BACK`, 5 runs of smooth-blame that passed)
    keep their answers: a row left unfixed is red every day, and is bisected once. Not where the row's good commit is
    newer than that answer (it was fixed and came back: searched anew).
  - `collect`: every row with its land, or why it has none; the probes counted; written as `blame.json` and as the
    run's summary.
- **`.github/workflows/smooth-blame.yml`**: on `workflow_run` of smooth (completed, failure), `workflow_dispatch` (a
  run, some ids), and pushes to `smooth-blame/<ids>` (testing the workflow before it is on main). Jobs: plan, a
  bisect a share (340 minutes at most), collect (`blame.json`, 30 days).
- **`tools/alarms.py`**: an SM1 kind. While the newest smooth run is red, the newest blame of it (`read_smooth`, through
  `ci.gh`, downloaded once a run) groups its rows by stage (`stage-N`, the owner said from the claims), by commit where
  no stage merge names it, or as unplaced; each group is an alarm to the Inbox, said at every make in the owner's
  worktree. The conductor's `alarms.check` reads it (`tools/train.py`).
- **`native/CMakeLists.txt`**: `smooth_blame_self_test` (labels `reads:tools/smooth_blame.py`,
  `reads:tools/smooth_record.py`).

## 3. Verification

| Phase | What | Result |
|---|---|---|
| 1 | `plan` on run 50715737092, two runs back | 22 rows in 15 experiments; goods 41b1a6d4f or 0b6a1a2cb; extraction's two rows older than the walks read |
| 2 | one experiment a job, on CI (run 50770294900, `rate`) | rate's row: Stage 589 (26a3d5df7), 6 probes, 43 minutes. 15 experiments: about 17 runner-hours |
| 3 | shares with a shared build a probe, on CI (run 50780407086: rate, fizz, freezing_ideal, charles, heating_curve, density_column in 3 shares) | every one of the 9 rows placed: rate and heating_curve Stage 589 (6 probes, 63 min); charles's two Stage 646 and fizz Stage 647 (47 min); density_column and two of freezing_ideal's Stage 647, its third Stage 585 (12 probes, 143 min). 253 runner-minutes for 6 experiments; the night's 15 about 10 runner-hours |
| 4 | a row an earlier blame placed carried, not bisected again (`carry`): a row left unfixed is red every day | self-test: kept where the earlier answer is at or after the row's good commit; a row fixed and back is searched anew |
| 5 | self-tests: `smooth_blame`, `smooth_record`, `alarms`, `train` | pass |
| 6 | `make gate SKIP_GODOT=1` | ok (115 s, after main merged) |

## 4. Left

- A red walk's rows stay on main until their owners fix them forward (each a stage of its own); this stage only says
  whose they are.
- Rows older than the walks kept (7 days of artifacts, `RUNS_BACK` runs) are said as such and not searched.
