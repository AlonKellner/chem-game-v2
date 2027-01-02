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

## A passed train made again (the Judge, 2027-01-02)

The game train 74e1b827c (1910, 1864, 1903, 1909, 1901) passed at 08:16:56Z and was made again a second later: two hours of the runners. 1919, a tooling
branch, had landed alone beside it at 07:26Z, and both had lines in `tools/train.py`. Two rules let that happen, and both change:

- **(a) The land alone waits.** Stage 840 holds a game branch that would void the train that gates, and let every tooling branch pass. One that changes a file the
  train changes now waits for it and says which file. Not counted: the documents, the version's and the changelog's lines, the registries every stage adds to.
- **(b) The train lands over a tool both changed.** Where main moved by the tooling lane alone and all that both changed is `tools/*.py`, the train is merged again on
  the new main, and the scripts that read those tools run there before it lands. This is Stage 771's rule for tooling trains, for a game train. It is made again as before where
  the merge conflicts, where a script fails or cannot be listed, where a test of the game reads the tool, or where main moved by a game stage too.

On today's own commits: (a) holds 1919 for `tools/train.py`; (b) lands 74e1b827c after 48 scripts, 143 s of them by their measured costs, no test of the game among them.

(b) does not hold for `.github/`, a shell script or `native/`: what those do to a gate cannot be told by running scripts here.

## To be measured

For a day after the land, the same way (runs and jobs of GitHub's API): a train's wait for a runner, median and most, and its whole time, beside 22, 55
and 80 min. If a train still takes over 40 min, the cap is proposed.

Tests: `train.py --self-test` (`self_test_1927`, `self_test_1927_beside`), `commit_gate.py --self-test`.
