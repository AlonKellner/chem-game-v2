# TDD 1325: a gate nobody waits for counts no more

Tooling only: no behaviour of the lab, no limit and no record moves.

The conductor runs at most `LAND_GATES_MOST` (6) branch gates at once (Stage 807), so trains get the runners first. It counted every gate it had
asked in the last 90 minutes that had no verdict yet, whatever became of the branch. On 2026-12-25 at 05:36 UTC five of the six it counted judged
tips no longer in the queue: Stage 1245 had landed, so 1254 and 1277 were queued again at merged tips, 1207 and 1225 were left out by a conflict, and
1209 was taken out by its owner. So no gate was asked for 1298 (priority 1, one of two mends main needs), nor for any branch queued after it, for
up to 90 minutes. The log said of 1298 "its own gate runs on 670ab10b6"; there was none.

| Was | Now |
|---|---|
| each gate asked and not judged counts | only one whose tip the queue still holds (`gates_in_flight`, `queued_tips`) |
| a branch held for the cap: "its own gate runs" | "its own gate on ... not asked yet, 6 run already: held till one ends" (`CAPPED_NOW`) |

The cap itself is as it was. A gate that counts no more is not cancelled: it runs to its end beside, so for that time more than six may run.
A branch queued at a newer tip has its gate asked there; GitHub runs one gate a branch at a time (`stage.yml`, `concurrency`, nothing cancelled), so
that one starts when the older has ended.

Self-test: `self_test_807` (`tools/train.py --self-test`), its new lines fail with the queue's tips not asked.
