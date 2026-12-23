# TDD 1013: the trains' waiting jobs get the runners first

Tooling only: no behaviour of the lab, no limit and no record moves; the same tests run.

GitHub gives a free runner to whichever job asked first, and has no priority between them. A run's share (Stages 408, 501,
755, 942) limits how many of its shards run at once beside a train, but the first of them ask at once, even while a train's
jobs stand in the queue. On 2026-12-23 at 17:40, 39 jobs ran, one of them a train's, and 18 waited (Watch's count).

**Measured before, 2026-12-23 06:47 to 17:45** (each job's start less its making). 45 game train runs: the build waited 0.7
minutes on average and the last shard to start 2.7. Build, slowest shard and the slowest other job (the Godot suite's among
them) add to 187 minutes of the runs' 930. Most fell in three busy spells: 08:50 to 09:40 (up to 13 minutes), 15:39 to 16:14
(10) and 17:01 (12). 39 tooling train runs: 128 of 513. The three waits can overlap, so these sums are an upper bound.

| Phase | What | Test |
|---|---|---|
| 1 | `commit_gate.trains_waiting`: the Linux jobs of `land/train*` gates that are queued | `commit_gate.py --self-test` |
| 2 | `commit_gate.trains_first`: a run off `land/*` about to start two shards or more asks each minute and starts them once no train's job waits, `CI_HOLD_MOST_S` (10 minutes) at most. Its share is worked out after that. GitHub's silence holds nothing | the same |
| 3 | A gate's plan (`ci.py parallel_of`: a branch's, main's, the sanitizers'), a remote run's (`remote.py parallel_now`: probes too) and main's smooth walk (`ci.py trains-first 8`) hold so | `ci.py`, `remote.py --self-test` |

What it does not do. A run already past its plan keeps its share: its later shards still ask as its earlier ones end. A run's
build and its `decide` job are not held. A shard cannot stop once a runner has it, so a train still waits for shards to end when
all 40 are taken.

What it costs: a held run starts up to ten minutes later, on the one runner its build had.

**Measured after**: to be read over the same hours of a day once it has landed.
