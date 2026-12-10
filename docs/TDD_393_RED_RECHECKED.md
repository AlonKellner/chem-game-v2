# TDD 393: a land on a red main starts its verification at once (Stage 393)

The roadmap's T-DEV track; the dev-cycle KPI (Stage 361, `make kpi`): main's red hours. This stage changes only the
tools. Every digest, record and session is as it was.

## 1. What was found

Main was red for 36 of the 64 hours the KPI covers (12-07 16:27 to 12-10 08:40), in three spans of 10.0, 6.1 and
19.9 hours. A red span opens at a failed verification and closes at the next one that passes: verify-main's or
main.yml's.

- **verify-main does not run when a fix lands.** It runs at `23 */2 * * *`, and then only when main has been quiet
  for half an hour (`QUIET_S`) and its commit is not verified yet.
- **So a fix waited for the next slot.** That is up to two and a half hours on a quiet main, and longer while lands
  go on, since each land restarts the half hour. Only then came the run (an hour or more under the sanitizers).
- **The span at the end of the window.** It opened at 12-09 12:54 and is still red at 12-10 09:30. Its last failure
  was `chem_tests.solution.7`, cut at 606 s (run 48457706745). The fix, Stage 385 (timeout floors), landed at 08:57.
  The next verify-main slot after it is 10:23, if main stays quiet from 09:53.

## 2. The design

- **`tools/ci.py main-red`** says whether main is red by verify-main.
  - It reads verify-main's newest run on main whose verdict job (`asan (full) / verdict`) passed or failed. A run
    of `decide` alone (main not quiet, or verified already) judges nothing, nor does a cancelled one.
  - It reads the jobs' conclusions itself: runs that `jobs_of` kept before Stage 388 have none.
- **`main.yml`'s `recheck` job**, on every push to main: where main is red, it starts verify-main on main
  (`gh workflow run`, `actions: write` for this job alone).
  - A `workflow_dispatch` run's `decide` goes at once, by reach (not the backstop).
  - verify-main's concurrency keeps one run waiting, so lands in a row start one run, on the newest main.
- **The cost: verify-main runs on every land while main is red**, instead of every two quiet hours. The runs are by
  reach: what passed is not run again, so each runs what the lands since reached and what failed.

## 3. Tests (`tools/ci.py --self-test`, ctest `ci_self_test`)

`self_test_393` checks main_red:
- the newest run that judged main decides it, past a newer run of `decide` alone and past a cancelled verdict;
- a passing verdict is green;
- no runs is green.

Live, `ci.py main-red` on 12-10 09:35 answered `red=true run=48457706745`: the run that cut `solution.7`.

## 4. Phases

| Phase | What | State |
|---|---|---|
| 393.1 | `ci.py main-red`; main.yml's `recheck` | done |
| 393.2 | after the land: verify-main started by the next land while red; main's red span closed by it | after the land |
