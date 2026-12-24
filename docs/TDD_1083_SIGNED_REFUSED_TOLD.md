# TDD 1083: a signed stage its land did not queue is told at once, with why

Tooling only: no behaviour of the lab and no record moves.

## Why (2026-12-23)

Stage 1078 was signed at 22:04 (request 942). Its own land did not queue it (a conflict with main in tools/train.py), and
said so in one line of `inbox/queued/942.log`, which nothing read: its session waited 38 minutes for a land that was not
coming. The ledger (`make errors`) would have told it at 23:04, an hour after the sign-off, and without the reason. A
branch named past its number (`stage-914-alone`) it did not look at at all.

| What | Test (`tools/errors.py --self-test`) |
|---|---|
| A signed stage, neither queued nor landed, whose `queued/ID.log` ends in a refusal is an error 5 minutes after its sign-off (SIGNED_REFUSED_S), the refusal in its line; without one, after an hour, as before | `signed_idle` with a refusal: 10 min old fires, 2 min old does not, 10 min old with no refusal does not |
| A log whose later line says it queued is no refusal: its last line counts | `land_refused` |
| A branch `stage-N-word` is looked at as `stage-N` is; any other branch is not | `signed_idle` of `stage-4-alone`, of `main` |

The ledger asks nothing more of GitHub: it reads one small file for each signed request.
