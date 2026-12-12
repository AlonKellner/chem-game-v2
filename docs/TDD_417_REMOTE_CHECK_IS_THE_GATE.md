# TDD 417: a check of every entry on the runners is the branch's own gate (Stage 417)

The roadmap's T-DEV track. The user approved this on 2026-12-12 ("Approved, proceed"), the second of two ideas after
Stage 415. This stage changes only what `make remote-check` runs when it is given no filter. Every digest, record and
session is as it was.

## 1. What was found

In the 48 hours to 12-12 11:00 the remote runs (remote.yml) were CI's largest consumer: 42 runs, 63.5 runner-hours.
Unfiltered checks (`make remote-check`, at most an `AREA`) made up 8 runs and 26.2 runner-hours. 20.9 of those hours
went to runs that failed or were cancelled.

| Run | Branch | Runner-minutes | Outcome |
|---|---|---|---|
| 4af8f68e8 | stage-316 | 853 | cancelled |
| aef084228 | stage-403 | 183 | success |
| 452954a65 | stage-404 | 142 | failure |
| f0dcd9b4e | stage-387 | 138 | failure |
| 29aeb828b | stage-407 (`area=lab`) | 123 | success |
| d3f59779f | stage-407 (`area=lab`) | 100 | failure |

Such a check runs every entry of the area at every sample (`LAB_SPARSE=1`) with no result cache. Every push of the
branch already gets a commit gate on CI (stage.yml), which runs:

- the fast tier;
- the long entries the change reaches, up to 1,200 s of their cost (Stage 372);
- on the branch merged with main, starting from the passes before it.

The train's full gate then runs the rest. An unfiltered check therefore asks the gate's own question again, at
some five times its cost.

A second waste was found on the way: a gate failing on a merge that was never made. Flame reported it from 316 on
12-12 at 11:22: its gate failed "goldens" before it had merged main.

- **The cause.** `make land-check`, which every gate prints, probes the merge with main by `git merge-tree`. The
  repository's merge drivers run in that probe. `land.py`'s `check` sent the golden driver's mark to a scratch file
  (`CHEM_GOLDEN_MARK`), but not the records driver's (Stage 359, `CHEM_RECORDS_MARK`) or the budgets driver's (Stage
  358, `CHEM_BUDGET_MARK`). So those two wrote `records_remake` and `budget_rewrite` into the worktree's own git
  directory, and the next gate failed while the mark stood.
- **The same leak** was in Stage 285's `merge_conflicts`, which the train and the refresh probe with.
- **Reproduced** in a throwaway worktree of `origin/stage-316`: the old `land-check` left `records_remake` in its git
  directory, and the new one left nothing.

## 2. The design

`tools/remote.py`, with `make remote-check` passing `REMOTE_THOROUGH` on as `THOROUGH`:

- **What counts as unfiltered** (`unfiltered`): a check with no `RE`, entries, `TC`, `LTC`, `LSF`, `ASAN` or
  `SPARSE`. An area alone still counts. Such a check runs nothing (`branch_gate`). It says why, then:
  - **an edit not committed** under the source directories: says to commit and push it (the push's gate runs on
    it) or to name what to check; exits 2;
  - **a tip not on `origin/<branch>`**: says to push the branch; exits 2;
  - **otherwise**: takes the branch gate's state on the tip (`stage_state`). Its workflow run is there from the push
    on, but its verdict's check only once that job starts. Under way, the run's state is read; once ended, the
    verdict's. A gate whose decide ran nothing, such as a documents-only push, counts as none, and the newest of
    the tip's last 10 first-parent commits with a gate is taken instead.
  - It then waits (`REMOTE_WAIT_S`, polling every 30 s) and says the verdict. A failure names its entries
    (`ci.run_failures`). Exit 0 passed, 1 failed, 3 GitHub not reached; `--no-wait` says the state and exits 0.
- **`THOROUGH=1`** (`REMOTE_THOROUGH=1`): the run as before, every entry at every sample with no cache. Any filter
  (`RE`, `LTC`, `TC`, `LSF`, `ASAN`, `SPARSE`) is a remote run as before.

- **Every probe's marks in scratch files** (`tools/land.py`). `check` gives the golden, budgets and records drivers
  each a scratch file, reads them and removes them. It now also says how many experiments a merge of main would
  have made again (`make remake`): 41 for 316 against main at 11:50, against Flame's own count of 40.
  `merge_conflicts` gives all three a scratch file too.

## 3. Tests

- `tools/remote.py --self-test` (ctest `remote_self_test`), `self_test_417`:
  - `unfiltered`: true with no filter or an area alone; false with each filter;
  - `branch_gate`, with the gate waited through queued and running to passed, and a failure with its entry named;
  - a documents-only push's tip takes its newest gated parent, and with none in reach exits 2;
  - an uncommitted edit and an unpushed tip exit 2;
  - `--no-wait` exits 0 under way; GitHub not reached exits 3;
  - `stage_state`: no run, queued, running, cancelled, ended with no verdict (none) and ended with one.
- `tools/land.py self-test` (ctest `land_refresh`): `check` and `merge_conflicts` each give all three drivers'
  marks (`CHEM_GOLDEN_MARK`, `CHEM_BUDGET_MARK`, `CHEM_RECORDS_MARK`); the check fails with any one taken out.
- **Live, on this branch:**
  - before its first commit, an uncommitted edit was said;
  - after its push, "the branch's gate on ea2ccc995: queued" with the run's address.

## 4. Phases

| Phase | What | State |
|---|---|---|
| 417.1 | an unfiltered check waits for the branch's gate; `THOROUGH=1` | done |
| 417.2 | land-check's and `merge_conflicts`' probes mark scratch files alone | done (316's probe, before and after) |
| 417.3 | after the land: the remote runs' runner-hours, unfiltered checks among them, over 48 hours | after the land |
