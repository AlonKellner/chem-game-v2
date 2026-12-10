# TDD 379: an entry never measured is not 0 s (Stage 379)

The roadmap's T-DEV track; the dev-cycle KPI (Stage 361, `make kpi`): main's red time. This stage changes only the
tools. Every digest, record and session is as it was.

## 1. What was found

Main's verification at f5a58d90e (Merge Stage 341, run 48395682654) failed in three places. None of them came from
341's physics.

- **Sixteen ASan entries timed out at exactly 300 s.** They were:
  - `verify_golden.{alum.0-3, alum.person, solubility, ksp, dumas, iodine_clock, hydrogen_volume}`;
  - `lab_tests.alum_lab.3`, `kept.6`, `knobs_rates.9`, `cabinet_tabs.13` and `recorder.1.0`.

  The sanitizers' cost file in the gate state (`costs/build-asan.txt`, artifact `gate-state-asan-commit`) holds
  exactly 16 lines of no runs, `name 0 0`, and they are these 16. ctest writes `0 0` for an entry it has never seen
  pass, a timeout included.

  `gate_cache.costs_of` read such a line as 0 s, and that had three effects:
  - **the tier:** `ASAN_OWN_MOST_S` found no entry over it, so the entries went into the short tier;
  - **the limit:** Stage 346's `limit_of` gave them the least limit, 300 s, and they timed out at it;
  - **the loop:** their lines stayed at `0 0` (never passed), so the next run did the same.

  A `0 0` line also took the place of a measured cost wherever files are merged: `share_costs`, `merge_state` (a
  shard's results) and `select`'s `costs_for` (over the seed).
- **`gate_cache_fingerprint` failed in the sanitizers' tree alone.** Its limit checks assumed Stage 346's bounds (300
  to 900 s). `tools/gate_env.sh` sets `GATE_LIMIT_MAX_S=7200` for the sanitizers' tree, and the self-test read that.
- **The full gate's `shard-linux (1)` died in its setup** (apt exited with 100 after 5 s). That was a runner's flake,
  and this stage does nothing about it.

## 2. The design (`tools/gate_cache.py`)

- `read_cost_file` and `costs_of` leave out an entry of no runs. It is unmeasured, not 0 s.
- `merge_state` takes a shard's cost only if it has runs.
- An unmeasured entry is then what Stage 346 meant it to be:
  - its limit is the tree's most (`limit_of(None)`; 7200 s under the sanitizers);
  - the seed's cost, where it has one, is no longer covered by a 0.
- `tools/test_gate_cache.py` pins the limits' bounds (10×, 300 s, 900 s) before its limit checks, so it passes in any
  tree's environment.

The 16 entries run once to the end under the sanitizers. The longest, `verify_golden.alum.person`, took 2168 s
(Stage 363) inside a shard's 120 minutes. From then on their measured cost holds them past `ASAN_OWN_MOST_S`, out of
the short tier, as before. That is a one-time cost, against a red main at every verification.

## 3. Phases

| Phase | What | State |
|---|---|---|
| 379.1 | `read_cost_file`, `costs_of`, `merge_state`: no runs is unmeasured; the self-test's bounds pinned; tests | built |
| 379.2 | Live: main's next verification after the land: the 16 entries pass or are left out; `gate_cache_fingerprint` passes under the sanitizers | |
| 379.3 | The user's sign-off ("Approved, land and proceed", 2026-12-09) | done |

## 4. Tests (`tools/test_gate_cache.py`, ctest `gate_cache_fingerprint`)

- "costs: an entry of no runs is not measured": a file of `m 3 40` and `z 0 0` gives `{m: 40}`, through both readers.
- "merged: a cost of no runs leaves the measured one": a shard's `[0, 0]` over a shared 1.5 s keeps 1.5 s.
- The self-test passes with `GATE_LIMIT_MAX_S=7200` in the environment (it failed before).
- Against main's `gate_cache.py`, the two new checks fail.

## 5. Open

- Why these 16 had no runs in the sanitizers' state. They may never have run there since the state was last started
  afresh, or they may have timed out once under load. Either way, the loop is now broken whatever the first cause.
