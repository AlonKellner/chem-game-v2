# TDD 1885: main's own checks spaced for two days

Tooling only: no behaviour of the lab, no digest and no golden moves. The Judge's order, 2027-01-02T01:5xZ, on the figures of `docs/TDD_1884_GATES_BEFORE_WIDE_CHECKS.md`: main's own checks took
1,401 of 2,712 runner-minutes while branches' gates waited 14 to 21 minutes for a runner. **None is dropped.**

| Main's check | Before | Until 2027-01-03 11:00Z | 11:00Z to 21:00Z (this Mac offline) | From 21:00Z |
|---|---|---|---|---|
| its full run (`main.yml`) | after each land, one at a time | 2 h after the last one began, at the soonest | one on the newest main, and after each land | as before |
| its verification (`verify-main.yml`) | every 6 h; where main is red every 2 h | the same | one on the newest main | as before |
| its walks (`smooth.yml`) | every 6 h | 8 h after the last set began, at the soonest | one set on the newest main | as before |
| a land that touches `native/core/` or `native/game/shader/` | | full run and verification at once | | |

What it costs: a red of main's is told up to 2 h later, a walk's up to 8 h. The alarm of a known failure already names every stage landed between the last run that passed and the first that failed.

## How

`tools/main_spacing.py gate`, a job of `main.yml` and the first step of `smooth.yml`. A run that is not to go **cancels itself** once its run's small jobs are done. Main's readers (`ci.py`, the banner,
the alarms, the review after landing) take a cancelled run for one that a newer covers; one that ended well with nothing run would have cleared a red. A tip that no land follows is run by
main's own clock, twice an hour on 2 and 3 January alone. GitHub not answering, the last run not known, or the cancel refused: the run goes, as before this stage.

Test: `main_spacing.py --self-test` (ctest `main_spacing_self_test`): each row above at its limit and short of it; a run that waits, was cancelled or built nothing has not begun; the verification and
the walks started once; the run that cancels itself, and the three ways in which it goes. Asked of GitHub on 2027-01-02T01:52Z it found main's last full run begun at 01:14 and its walks at 01:30.

Not tested before the landing: the cancel itself, in GitHub's own run. The first land after this one shows it.
