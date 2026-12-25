# TDD 1311: a train's cancelled run is no verdict, and its early run ends while GitHub says "queued"

Two faults of the conductor (`tools/train.py`), found by Watch on 2026-12-25 at 03:38 UTC, with 34 jobs running and 53 waiting for a runner.

**1. A cancelled run was taken for a failed one.** On 12-23 at 23:50 the train 4733d31cc, its local tier passed, had its CI run cancelled (by whom is not
known). `settle` took the failed path: the train was halved, with no failure of its own to go by.

(What led here was another case, first read wrongly: the run of the stacked train 43432bbe0, cancelled whole on 12-25 at 03:30:00. The conductor had
cancelled it itself, rightly: its local tier had failed at 03:29:38, on `data_sources` (Stage 1315). It said nothing until 04:10, once the train
below had landed. It now says so at once: "failed here ... its CI run cancelled".)

Now `ci_gate` runs the same run once more, at once, on the same tip (`cancelled_again`), and takes its verdict. Not where:

| Case | Why |
|---|---|
| it was run once more already | something keeps cancelling it: its branches go back to the queue |
| a branch of the train was taken out | the train is made again without it (Stage 1035) |
| the conductor stopped it (it failed here, main moved, the train below did not land) | it has its verdict |
| its ref has another tip | that push cancelled it (preland.yml's concurrency), and a re-run would cancel the newer run in turn |

A train settled "cancelled" has its branches queued again as they were: none out, nothing halved.

**2. The early run was not ended.** Once a moved tip's run has planned, its early run is of no use and is cancelled (Stage 1012). That was looked at
only while the run's state is "running". With runners short GitHub says "queued" of a run whose jobs run while others of them wait: 34cc040ac had
planned, with a shard passed and one running, and the early run on 2298d8a9e still held two runners with two jobs waiting. The same look finds a
failed build (Stage 499). Both are now asked while the state is "queued" too: one question of GitHub a minute for each train.

Self-test: `self_test_1311` (`tools/train.py --self-test`); it fails with any one of these taken out: the re-run, the conductor's own stop, the train's own ref
(land/train-moved2, not land/train2), once only, the ref's tip, "queued", and `settle`'s branch. The re-run itself has not been tried on GitHub.
