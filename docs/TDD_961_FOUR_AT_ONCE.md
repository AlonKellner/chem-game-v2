# TDD 961: four entries at once on a runner's four cores

Tooling only: no behaviour of the lab and no record moves; the same tests are planned.

GitHub's Linux runners have four cores and CI's gates ran three entries at once on them (`CTEST_JOBS`), and compiled three files at
once (`JOBS`), while `tools/remote.py` uses four for both.

**Measured** (run 51323586610): the 290 entries of one shard of a game gate (stage-738's), run whole again with each number
of jobs on the same runner, one after another in different orders. Runners differ in their processor (each of these four had
another), so only the numbers of one row compare.

| Processor | Order | Three | Four | Five | Four against three |
|---|---|---|---|---|---|
| Intel 6975P-C | 3, 4 | 277 s | 243 s | | -12 % |
| Intel 8573C | 4, 3 | 374 s | 348 s | | -7 % |
| AMD 9V45 | 3, 5, 4 | 234 s | 201 s | 211 s | -14 % |
| AMD 9V74 | 4, 5, 3 | 308 s | 282 s | 277 s | -8 % |

Every entry passed every time. Compiling with four was not measured.

| Phase | What | Test |
|---|---|---|
| 1 | `gate.yml`: the release tree's gates run four entries at once and compile four files at once; the sanitizers run three entries as before | the gate itself |
| 2 | `gate_env.sh`: the commit tier's limit 11 s (10) and its long entries' budget 1,320 s (1,200) | `ci.py --self-test` |

**Why phase 2.** An entry's cost is its seconds on a runner, and with four at once those of more than 2 s took 2 to 13 % longer at the
median. The commit tier is cut by those seconds, so with the old limits a branch's gate would have come to leave out tests it runs
today. The costs are medians of recent runs and rise over some runs: until then a gate runs a few entries more.
