# Stage 789: a remote check takes its branch gate's build and passes

The Inbox, 2026-12-22 (q342, q353 A; Gate's plan, item 2). Tooling only: no behaviour of the lab and no record moves.

## Why

A remote check of named entries (`make remote-check AREA= RE=`, `ENTRIES=`) or of one doctest filter (`LTC=`, `TC=`,
`LSF=`) built its tree on a runner (10 to 25 runner-minutes) and ran every entry it named, the result cache off, at
every sample (`LAB_SPARSE=1`). The branch's commit gate had built the same change merged with main and passed most of
those entries at `LAB_SPARSE=3`. Nothing was shared: the trees differed (merged or not), the sampling differed, and the
cache was off. Gate measured remote runs at about 1,450 runner-minutes in four hours, 475 of them builds.

## What

`tools/remote.py check` on a clean worktree whose tip is pushed (`gate_reuse`):

- finds the gate that judges the tip: its own, or one below it through documents alone (`stage_state`, as Stage 477's
  `branch_gate`);
- reads, from that run's build log, main's commit the gate merged the branch with (`gated_main`, `main_of_log`: the
  merge's output lines, not its script's; "" where the gate ran on the branch as it is);
- puts both in the request (`reuse`: branch, gate, run, main). An entries check runs at the gate's sampling (3) unless
  `SPARSE=` is given; a filter keeps `make check`'s (1), since no result of a filter is kept.

On the runner, `remote.yml`'s build and shard jobs merge that main (`actions/merge-main`, as the gate's jobs do), so the
tree is the gate's. `runner_build`'s `take_gate`:

- takes the kit of that tree's kit key (`ci.kit_reuse`, the gate's own or any run's; `.remote` is in `KIT_FREE_TOP`, so
  the request does not change the key);
- joins the branch's newest gate state into the run's cache (`ci.branch_states`);
- fetches the impact map (the gate keys entries by what they reach).

`run_env` gives the plan and the shards the gate's keys: `GATE_CACHE=1`, `GATE_IMPACT=1`, `GATE_ANY_LEVEL=1`,
`CHEM_GEN_CACHE=on`. The plan then runs only the named entries the gate did not pass at the same key. With no kit of
that key (the gate still building, or its build failed), the tree is built as before, and the passes still count where
the keys match.

As before:

- `THOROUGH=1`: built, every entry at every sample, no cache;
- `ASAN=1`: the commit gate builds no sanitizers' tree;
- a worktree with edits, or a tip not pushed;
- no gate on the tip or below it through documents;
- a gate whose log cannot be read.

Each case is said.

## Measured

Runner-minutes from `ci.py cost`; each check was run both ways on the same tip.

`AREA=lab RE='^lab_tests\.(pour|filter|decant|funnel)'` (24 entries) on dacf55f59, its gate run 51139290192:

| | Run | Runner-minutes | What ran |
|---|---|---|---|
| Before (`THOROUGH=1`) | 51152120192 | 7: build 4, 1 shard 2 | built (warm objects, Stage 543), 24 entries |
| After | 51152115684 | 4: build job 4, no shard | the gate's kit; 0 entries: all 24 passed at their keys |

The build job of the reuse run still restored the compiler cache and the objects (1.5 min of setup), the generators'
outputs, and packed and uploaded a kit no shard read (0.75 min). Since then, the kit is taken before the runner is set
up (`remote.py take`): taken, no compiler cache, objects or generators' outputs are fetched, and no kit is packed for no
shard.

After that change, `AREA=lab RE='^lab_tests\.(state|optics|pour|filter)'` (61 entries) on 4ccd9a41d, its gate run
51191906064 (red only on main's `ghost.1`, which these entries are not):

| | Run | Runner-minutes | Wall | What ran |
|---|---|---|---|---|
| Before (`THOROUGH=1`) | 51197154536 | 9: build, 1 shard (61 entries in 316 s) | 25.5 min | built, every entry |
| After | 51195877645 | 1: the build job alone, no shard | 4.9 min | the gate's kit and passes taken; nothing ran |

A check whose entries the branch's gate already passed at their keys costs a runner-minute and five minutes, against
nine and twenty-five.

## Checks

`remote.py --self-test` (ctest `remote_self_test`), `self_test_789`:

- the merge's commit read from a log, and a log's script lines not taken for its outcome;
- reuse on the tip's gate (passed or failed), and on a gate below it through documents alone;
- no reuse where code changed since, the worktree has edits, the tip is not pushed, no gate ran, the log is unread, or
  the sanitizers are asked;
- the keys' environment;
- `.remote` free of the kit key.

## Phases

| Phase | What | State |
|---|---|---|
| 1 | `gate_reuse`, `gated_main`, `take_gate`, `run_env`; remote.yml merges main | done |
| 2 | Self-test, docs | done |
| 3 | Measured on GitHub: one check, before and after | done |
| 4 | Sign-off (the inbox), land PRIORITY=1 | |
