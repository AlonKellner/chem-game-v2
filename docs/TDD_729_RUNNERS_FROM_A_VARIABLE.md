# TDD 729: CI's runner count from a repository variable

Tooling only: no behaviour of the lab and no record moves. Flow's first bottleneck stage (2026-12-22), made on Stage 722.

## Why

Stage 722 set CI's caps for GitHub Pro's 40 Linux runners at once. At 10:58 on 2026-12-22, with the account showing Pro,
GitHub ran exactly 20 jobs with 30 waiting (every job `ubuntu-latest`; remote run 50959891512 had waited 8 hours for one
runner). On 20 runners, 722's caps let a run beside a train take 6 shards (3 before) and a walk 8 (4 before): more jobs
queued ahead of the train's, which already waits for runners in 22 of 35 trains (69 % of their wall time).

## What

| Phase | What | Test |
|---|---|---|
| 1 | `commit_gate.RUNNERS` from `CI_RUNNERS` (`runners_of`: 20 unset or not a number, 20 to 500); `SHARE_BESIDE` 3 under 40, else 6; `OTHERS_RUN` the runners less 6 | `commit_gate.py --self-test`: 20's arithmetic and 40's |
| 2 | `gate.yml` and `remote.yml` pass `vars.CI_RUNNERS` (20 unset); `smooth.yml`'s walk 8 shards at once on 40, 4 on 20; `remote.py`'s `YIELD_PARALLEL` 8 on 40, 3 on 20 | `remote.py --self-test` |
| 3 | `remote_hold.remote_most()`: the runners less a train's 14, read from the variable through the shared reader (6 of 20, 26 of 40) | `remote_hold.py --self-test` |

Once GitHub runs 40 at once: `gh variable set CI_RUNNERS --body 40`, nothing landed.
