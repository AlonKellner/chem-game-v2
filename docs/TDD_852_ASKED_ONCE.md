# TDD 852: a branch's gate asked once a tip, across conductors

Tooling only: no behaviour of the lab and no record moves.

## Why (Watch, 2026-12-22 23:55)

stage-703's own gate was asked on 740662c15 at least 13 times from 21:05: 21:05, 21:08, 21:15, 21:24, 21:32, 21:48, 22:36, 22:45, 22:52, 23:13, 23:45, 23:46, 23:50.

How it happened:
- OWN_GATE_ASKED (Stage 477) lived in memory alone, and most asks came within a minute of a new conductor starting.
- A run waiting in its concurrency group has no check-run yet, so commit_gate.judged said None, and the new conductor asked again.
- GitHub keeps one waiting run a group, so each dispatch cancelled the one before. Its gate never finished.
- The group was held by a stale run of stage-703 from 09:42, which Wall cancelled.

stage-841 and stage-692 were asked again the same way.

| Phase | What | Test |
|---|---|---|
| 1 | The tips asked are kept on disk (land/train.gates_asked.json, a train file land's refresh keeps). A tip asked by any conductor within OWN_GATE_WAIT_S is not asked again. | self_test_852 |
