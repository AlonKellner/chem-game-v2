# TDD 1331: a run that yields to a train waits on no runner

Tooling only: no behaviour of the lab, no test and no limit moves.

Stage 1013 made a run about to start several shards wait up to 10 minutes while a train's jobs wait for a runner. It waited inside its
build job, so it held one runner to keep others free. Watch found it in the step times of the gates of 12-25. From 02:30 to 06:30 UTC,
by the jobs' logs:

| runs | holds | slept, runner-minutes |
|---|---|---|
| branches' gates | 42 | 354 |
| remote runs | 18 | 154 |
| main's gate, the samples | 2 | 13 |

That is 2.2 of the 40 runners in the mean, and 48 of the 62 slept the whole 10 minutes with a train's jobs still waiting.

Now (the inbox's yes, 2026-12-25):

- **A session's ask of its gate** (`make gate`, `remote.py gate`) waits on its Mac before GitHub is asked: the same test, at most the same
  10 minutes. It holds no runner and no slot of `tools/slots.py`, and says what it waits for and how long. A tip that a gate judges
  already, or `--no-wait`, is not waited for.
- **A remote run** of more than one job waited on the Mac already, with the keeper of Stage 682 (`tools/remote_hold.py`): the second
  wait, on the runner, is gone.
- **A gate the conductor asks** does not wait: a queued stage needs it to land, and the conductor caps them (Stage 807). Its log says so
  ("at once: not held for the trains"), and so does the gate's own plan.
- Main's gate, the samples and the walk keep the hold: they are few, and nobody on the Mac asks for them.

To be measured a day after its land: the trains' job waits, before 2 min in the median, 15 at p90 and 30 at most (12-25, 01:05 to
04:05). If p90 is worse by more than 5 minutes, the conductor's gates get the wait back, in the conductor.

| Phase | What | Test |
|---|---|---|
| 1 | `commit_gate.py` `yield_here`, told through `trains_first`'s `say` | `commit_gate.py --self-test` |
| 2 | `ci.py parallel_of`: main's gate alone holds; `remote.py parallel_now`: no hold | their self-tests |
