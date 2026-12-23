# Stage 1015: a gate run an ask cites is checked: did it reach the goldens?

The inbox, 2026-12-23: twice today an ask said "every golden the same" citing a CI run that had stopped in its build job
before comparing any golden (Stage 998, request 705), and Watch read such a run the same way. A gate compares the
goldens (`verify_golden.*`) in its shards; a run whose build failed, or that stopped at the quick checks (Stage 938),
skips every shard and compares none, yet its page reads like a gate.

## What

- `tools/ask_runs.py`: the runs an ask cites (a run's URL, or "run N"), each read through `tools/ci.py` (the one reader).
  For each it says what the run reached:
  - "reached and finished the golden comparison (N shards passed)";
  - "reached the goldens; K of N shards FAILED";
  - "every entry unchanged since it passed (the result cache)": the build passed, every shard was skipped, the run passed;
  - "stopped at its build failure: no golden compared", or not every shard finished, or still running.
  It also says whether the run was on the asked tip.
- `inbox.py ask` (every kind) writes those lines into the ask's summary ("Cited runs (checked): ..."), so the inbox reads
  them, not the claim alone. A sign-off citing a run that compared no golden is refused; `RUNS_SAID=1` (`make ask
  RUNS_SAID=1`) asks anyway where the ask cites the run for what it did reach. Its lines are in the ask either way.
- Self-test: `ask_runs.py --self-test` covers a stopped build, all passed, some failed, still running, a shard
  cancelled, unreadable, and the result cache, passed or failed. Tried on today's runs: 51398369002 (stopped at its build)
  refused; 51378152165 (preland, 3 shards) and 51393235466 (2 of 4 shards failed) said as they are.

Tooling only: no behaviour of the lab and no record moves.

## Phases

| Phase | What | State |
|---|---|---|
| 1 | `ask_runs.py`, the lines in the ask, the refusal | done |
| 2 | Sign-off (the inbox), land PRIORITY=1 | |
