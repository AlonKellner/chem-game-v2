# TDD 1310: the smoothness walk takes four runners at once

Tooling only: no behaviour of the lab, no test limit, no schedule and no record moves; every experiment is walked as before.

On 2026-12-25 at 03:35 UTC, 38 jobs ran on the repository's 40 runners and 59 waited, 17 of them of three trains (found by Watch). The walk
of main held nine: with 40 runners `smooth.yml` took all its shards at once (Stage 729).

Since Stage 1136 the ninth shard, `long`, sets the walk's length by itself. The two walks with it so far:

| Walk | long | the other eight, summed | the whole walk |
|---|---|---|---|
| 12-24 14:40 | 160 min | 502 min | 170 min |
| 12-24 20:40 | 157 min | 448 min | 166 min |

So the eight need only end while `long` runs: three at a time they take some 150 to 170 minutes. The change: `max-parallel: 4`, and `long` the
first of the matrix, as GitHub starts them in their order.

Not measured yet: a walk so run. It should end within some 20 minutes of the walks above; the next begins 6 hours after the last.
`impact.yml` stands at four at once already (Stage 1114).
