# TDD 1927: the trains first on the runners

Tooling only. GitHub gives a free runner to whoever asked first. On 2027-01-02 from 05:58Z to 07:18Z (80 min, about 30 runners busy), stage gates
used 1284 runner minutes, two trains 495, a walk of main 236. A train's job waited 22 min for a runner in the median and 55 at most, a stage gate's 6 in the median;
the train had run 80 minutes where the median is 14, with 19 signed stages behind it.

Nothing that can wait is asked while a train's job waits for a runner (or its build is near its end, Stage 1379), and each hold has an end:

| what | before | now |
|---|---|---|
| a gate the conductor asks | at once | held, 90 min at most, over a new conductor too; an entry of priority 1 at once |
| a gate a session asks (`make remote-check`) | held 10 min at most | 45 min at most; `REMOTE_PRIORITY=1`, a mend of main's red, at once |
| main's walk (`smooth.yml`) | 10 min at most | 5 h at most |
| main's samples (`samples.yml`) | at once | 5 h at most |

The Judge set 90 min and 6 h as the ends. Five hours, since a job of GitHub's own runners ends at six and the walk's build is in the same job. A walk or
samples that wait hold one runner, and look every 3 min. They judge the commit they were started on.

Gates that run already are not stopped, and there is no cap on all gates at once.

Off: `LAND_GIVE_WAY_S=0` (the conductor's), `CI_ASK_HOLD_S=600` (a session's, as before).

## To be measured

For a day after the land, the same way (runs and jobs of GitHub's API): a train's wait for a runner, median and most, and its whole time, beside 22, 55
and 80 min. If a train still takes over 40 min, the cap is proposed.

Tests: `train.py --self-test` (`self_test_1927`), `commit_gate.py --self-test`.
