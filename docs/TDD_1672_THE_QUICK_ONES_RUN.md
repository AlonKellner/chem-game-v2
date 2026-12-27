# TDD 1672: a quick test is never left out by the cover

Tooling only: no behaviour of the lab, no test limit and no record moves. More runs, nothing less.

Stage 1648 changed the words that describe a puzzle's number in `native/game/src/schema_tables.cpp` and did not write
`data/schema/` again. `lab_tests.schema.4` holds the files to the formats: it had to fail. 1648's own gate passed (run
52146667642) and it failed first on its train on 2026-12-27 at 18:15 (run 52149494976), which carried Stage 1664 too.

The gate had not run it. A branch's gate runs the cover (Stage 870): the cheapest test cases that run every line the
others run. `schema.4` was reached by the change and left out, as other tests run the same lines. The cover knows which
lines a test runs, not what it judges of them. Stage 1340 met the same hole for files of `data/`.

| The mend | Where |
|---|---|
| A test case of 1 s or less (as the runners last measured it) runs whatever the cover holds. What it runs is taken as run, so the cover chooses fewer of the slow ones | `gate_cache.py`, `quick_first`, called by `select`; `GATE_COVER_QUICK_S` (0: as before) |

What it costs, from 1648's gate: the cover left 959 test cases out, 546 of them of 1 s or less, 159 s together, some 9 s
on each of the gate's 6 shards of 3 cores (each took 294 s). `schema.4` takes 0.02 s.

The sanitizers' gates keep their cover: they look for faults of the lines run. A train's and main's gates have no cover.

Tests: `tools/test_gate_cache.py` ("Stage 1672").

What stays open: a slow test left out by the cover (413 in that gate, 4 of them never measured) is still first run by
its train. They are named: `python3 -I tools/ci.py left RUN`.
