# TDD 1068: every experiment played in free mode, once a day

Tooling only: no behaviour of the lab, no limit and no record moves.

Watch found on 2026-12-23 that no gate, record or schedule played an experiment in free mode (`chem_tool verify ID --modes free`):
titration's notebook answered 2.775 where the truth is 2.593, and nothing said so. Stage 1066 mends it and puts the experiments
with a tap and an answer in the gate. This stage plays them all, daily (the inbox's question 926: in the samples run the user
approved for Stage 995, no schedule of its own; a day's delay accepted; no land waits).

| Phase | What | Test |
|---|---|---|
| 1 | `tools/free_play.py`: the catalogue's experiments with a bench and a tutorial (101 that day, the ones Watch played), four at once, the most steps first; each failure with its last lines and in the run's summary. One cut at an hour, one that cannot run, or none to play is a failure | `free_play_self_test` |
| 2 | `samples.yml`'s job `free play`, after `every sample`, whatever that one said, with the `chem_tool` it built | the first daily run |

One job, not an entry an experiment: an entry would have to be left out of every gate, the map and every session's own runs. So all
are played each day main moved, not only those reached.

**Tried** (run 51438205510, 2026-12-23, before Stage 1066): 101 experiments in 16.6 minutes on one runner, titration alone failed, with its
answer and its truth said. The longest was solubility, 616 s. The kit's way from `every sample` to this job is first seen in the daily run.
