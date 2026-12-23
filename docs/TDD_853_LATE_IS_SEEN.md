# TDD 853: main's sanitizers late are seen to be late

Tooling only: no behaviour of the lab, no limit and no record moves.

Stage 642 gives main's sanitizers as many shards at once as end a run within four hours of the last that finished, and all
where it is late already. It looked for that last one among the ten newest runs. On 2026-12-22 a job GitHub lost held
verify-main from 09:43 to 20:51; the runs asked for meanwhile were cancelled as they waited, 33 of them, so the ten newest
held none that had finished: "unknown", and the run that at last began at 22:33 got 3 shards of 10, 13 hours late.

| Phase | What | Test |
|---|---|---|
| 1 | `ci.sanitizer_due`: ten of the runs that ended by themselves, among the newest hundred; cancelled ones alone: late | `tools/ci.py --self-test` |

The lost job itself is met by the conductor's guard (Flow's stage): a run whose job is far past its time limit is cancelled.
