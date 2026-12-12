# TDD 421: the KPI counts a held verdict as used and a dropped stacked train as a failed train's (Stage 421)

The roadmap's T-DEV track. The user approved this on 2026-12-12 ("Approved, proceed"), after a measurement of what the
KPI's "queue" was. This stage changes only how `make kpi` (`tools/dev_kpi.py`) and `tools/ci.py usage` count. Every
digest, record and session is as it was, and so is every gate and train.

## 1. What was found

The KPI over 72 hours to 12-12 12:20 put "queue" first among a landed stage's delays: 53.0 of 150.6 hours. That made
it look like the next lever. Splitting each landed stage's "queue" (a scratch script over `train.log` and `queue.log`)
showed:

- **Most of it was time in trains that neither failed nor landed the stage.** About 59 hours over the stages, almost
  all from 12-09 and 12-10. Those trains had **failed in fact, but were not read as failed**:
  - **A train failed on the conductor's own tier.** "the train 66813a38a: local tier failed ..." has no CI run, and
    `parse_train_log`'s `VERDICT` reads only "CI ok|failed": the train stayed without a result.
  - **A stacked train dropped as its base failed.** "the stacked train f39330e29: the train 66813a38a failed: its 6
    branches wait for the next train" (`train.py`'s `unstacked`). Its branches' time in it was a failed train's, and
    was counted as the queue's.
- **The rest was waiting before a stage's first train**, about 26 hours, under that day's load (some 22 lands a day,
  many trains failing).
- **Over the last 24 hours the queue cost 0.9 hours** for 8 landed stages: it is not a lever now.

And the CI part counted used runs as wasted:

- **A held verdict counted as superseded.** A game train's verdict holds where main moved by the tooling lane's files
  alone (Stage 375, `train.py`'s `remade_on`): the train lands as another commit ("the train 9d6355258's verdict holds
  on main's e7ecf153a as 73e28e6bc"). `ci.classify` takes a train's passed run as superseded when its own commit is not
  on main. On 12-12 that was 404's and 407's trains: 128 + 84 runner-minutes, half of the day's CI waste, all used.

## 2. Design

1. **`tools/ci.py`'s `held_verdicts`** reads the train log's "verdict holds ... as Y" lines: {a train's tip: the
   commit it landed as}. **`on_main_of(ref, held)`** takes a run's commit as on main where the commit it landed as is.
   `ci.py usage` and `dev_kpi.py` pass it.
2. **`tools/dev_kpi.py`'s `parse_train_log`** reads "local tier failed" as a failed train, and "the stacked train X:
   the train Y failed" as X failed at that moment. A stacked train whose base passed and did not land ("did not land")
   is `unstacked`: its branches' time in it is said apart, "stacked on a train not landed".

## 3. Verification

- `tools/ci.py --self-test` (`self_test_421`): a held verdict read from the log; a train run whose commit landed as
  another is used with the held map and superseded without it.
- `tools/dev_kpi.py --self-test` (`self_test_421`): a train failed on the local tier and a stacked train dropped with
  it both read as failed; a stage's time in the dropped train is a failed train's, not the queue's; a stage's time
  stacked on a train not landed is said apart.
- The KPI on the same logs and runs, main's code and this stage's, side by side (12-12 13:05):

| | main's | Stage 421's |
|---|---|---|
| 72 h: the KPI | 3.427 h a stage | 3.343 h |
| 72 h: queue / failed trains | 53.0 / 27.4 h | 41.9 / 37.3 h (and 1.1 h stacked on a train not landed) |
| 72 h: superseded CI | 8.9 runner-h | 3.3 runner-h |
| 24 h: the KPI | 5.624 h a stage | 5.183 h |
| 24 h: CI bought nothing | 7.2 runner-h (superseded 3.5) | 3.7 runner-h (superseded 0.0) |

## 4. Phases

| Phase | What | State |
|---|---|---|
| 421.1 | held verdicts used; local-tier failures and dropped stacked trains failed trains | done |

## 5. Open

- The 24-hour KPI is now mostly Stage 404's 35.7 hours out of the queue by hand: a stage's own pause, not the tools'.
  The next lever is chosen from the corrected KPI once it holds some days of data after Stage 415.
