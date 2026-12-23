# TDD 958: a shard ends itself before its job is cut, its times kept

Tooling only: no behaviour of the lab, no limit and no record moves; every entry is still planned, and one that did not run
is still a failure. Asked by Watch, whose ledger has it.

**What happened.** Main's sanitizers (verify-main 51216756440, 720eafcc8) did not end whole: shard 7 reached its job's two hours
(gate.yml's `timeout-minutes: 120`) with 338 of its 341 entries passed, one running and two not started. GitHub says "cancelled".

**Why it came back.** A shard writes its results once its ctest ends, so a shard cut by its job left none: nine results of ten
came back. Not one of the 338 was then in the state's costs by name, `lab_tests.walls.5` (3,804 s) and `lab_tests.shares.6` (1,727 s) among
them. The plan had put the shard at 4,556 s, from seeds and medians. Whatever makes a shard too long was the one thing no plan
could learn.

| Phase | What | Test |
|---|---|---|
| 1 | `gate_cache.py`: a plan's shard ends after `GATE_SHARD_MOST_S` seconds (ctest's `--stop-time`), and fails | `test_gate_cache.py`, by a real ctest |
| 2 | Its results are written: what passed, with its times; an entry cut while it ran is no failure but has a floor for its cost (Stage 385's); it and those not started are "never ran" in the verdict | the same |
| 3 | `tools/ci/gate_env.sh`: 6,300 s, for every shard of CI's gates; a job takes 2 to 3 minutes before its entries start | |

An entry cut at its own time limit is a failure, as before.

**What it does not do.** It makes no shard shorter by itself: the first run whose shard is too long still fails, and the next one
is planned by what that one measured. Not seen on a runner yet: a shard that ends itself needs a run of two hours. `walls.5` is
not split: known to the plan, its 3,804 s fit a shard of their own.
