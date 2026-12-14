# TDD 469: main's sanitizers every six hours, none after each land (Stage 469)

The user, 2026-12-14, asked how often main's sanitizer verification should run and whether the per-land tier should
stay. They chose "Every 6 hours" and "Drop it".

T-DEV. **In short:** no behaviour of the lab changes, and no record does. CI's largest cost is cut by about two thirds.

## 1. What was found

CI's runner time on main, the 48 hours to 2026-12-14 13:00 (`gh run list`, each job's minutes):

| Workflow | What | Runner-hours in 48 h |
|---|---|---|
| `verify-main.yml` | every entry under the sanitizers, by reach, every two hours where main was quiet 30 minutes and unverified: 8 runs of about 420 runner-minutes each (10 shards of 33 to 54 minutes); 18 more decided nothing (main moved, or verified) | 53.6 |
| `main.yml` `main (full)` | the full gate after each land, from the land's gate state | 22.7 |
| `main.yml` `main (asan)` | the sanitizers' short tier (commit level) after each land: 3 to 76 minutes a land | about 9 |

- **A verify-main run's size barely depends on how many lands it covers.** Lands reach nearly every entry (the lab's
  core), so a run after one land costs what a run after five costs. Running a third as often costs about a third.
- **The per-land tier's entries are all in verify-main's** (the commit level is a subset of the full level).

## 2. The design

- **`verify-main.yml`:**
  - its by-reach cron is `23 */6 * * *` (00:23, 06:23, 12:23, 18:23 UTC);
  - there is no wait for a quiet main (`QUIET_S` gone): at a six-hour slot the next chance is six hours on, so an
    unverified main is verified at once.
  - The daily backstop (01:11, by binary), Sunday's uncached run, and the red recheck (Stage 393: a land on a red
    main starts verify-main at once) are as they were.
- **`main.yml`:** the `asan` job (`main (asan)`) is gone. `tools/ci.py`'s `MAIN_ASAN`, which nothing read, goes
  too.
- **`tools/train_shape.py`:** the shape `("asan", "commit", "main")` is gone (no gate runs it).
- **Docs:** WORKFLOW's CI table and Stage 308's line.

**What the user takes on:** a sanitizer failure is seen within about seven hours of its land (the next six-hour slot,
plus its hour's run), not within one to three hours. Since Stage 262 a failure found on main is fixed forward by a new
stage; no land waits on the sanitizers ("don't wait for the two hour sanitizer").

**Expected:** verify-main about 4 runs a day, some 28 runner-hours in two days (from 53.6); per-land ASan 0 (from
about 9). Some 35 runner-hours saved every two days.

## 3. Phases

| Phase | What | State |
|---|---|---|
| 1 | Runner time measured by workflow (§1) | done |
| 2 | `verify-main.yml`, `main.yml`, `train_shape.py`, `ci.py`, WORKFLOW | done |
| 3 | After the land: `tools/ci.py usage` over two days, verify-main's runner-hours | open (after the land) |
