# TDD 385: an entry cut at its time limit is at least that long (Stage 385)

The roadmap's T-DEV track; the dev-cycle KPI (Stage 361, `make kpi`): main's red time. This stage changes only the
tools. Every digest, record and session is as it was.

## 1. What was found

- **379 worked.** None of its 16 entries timed out after it landed: main's ASan verifications at 2f4431219
  (run 48443376477) and 45eaa734b (run 48457706745).
- **Main is still red on one entry.** `chem_tests.solution.7` was cut at 606 s in both runs (`***Timeout 606.13 sec`).
  - Its limit is Stage 346's ten times its cost: 60.6 s, measured before Stage 341.
  - Since 341 (activities with temperature) it takes about three times as long. In the release tree on CI it took
    102 s before and 238 to 338 s after, so under the sanitizers it is past 600 s.
- **The limit can never grow.** An entry cut at its limit records no cost: ctest's cost file takes a pass's seconds
  alone, and so does the gate's history. Its limit therefore stays what its old cost made it, and the entry is cut
  again at every run. This is 379's loop in another form: the run that would measure the entry is the one its
  limit stops.

## 2. The design (`tools/gate_cache.py`)

- **`run_ctest`** returns the failed entries' seconds too (ctest's junit).
- **`timed_out`**: a failed entry that ran at least 97 % of its limit (`TIMEOUT_SHARE`) was cut at it.
- **`record_timeouts`**: each cut entry's seconds become its floor, by its case. The file is
  `costs/<tree>.timeouts.json` in the gate state, and the most seconds recorded are kept. A pass clears the floor.
  - Written by `execute` (a local run, a shard).
  - Carried in a shard's results (`"timeouts"`) and merged by `merge_state`.
- **`floored`**: the costs a tier and a limit are made from never fall below the floor. This covers `select`'s
  `costs_for` and `plan_costs` after CI's median (`GATE_PLAN_COST=median`).
  - The next limit is ten times the seconds the entry was cut at, at most the tree's most (`GATE_LIMIT_MAX_S`: 900
    s in the release tree, 7,200 s under the sanitizers).
  - The plan weighs the entry as a long one, the longest first.
- **A hang stays bounded.** It is cut at the tree's most and fails, as before.

## 3. Phases

| Phase | What | State |
|---|---|---|
| 385.1 | `run_ctest`'s failed seconds, `timed_out`, `record_timeouts`, `floored`; the results' `timeouts`; tests | built |
| 385.2 | Live: main's next ASan verification after the land. `solution.7` is cut once more if no floor is yet in the state (or passes on 383's cost), then given 6,061 s and passes; the floor is cleared | |
| 385.3 | The user's sign-off ("Approved, land and proceed", 2026-12-10) | done |

## 4. Tests (`tools/test_gate_cache.py`, ctest `gate_cache_fingerprint`)

- A failure at 97 % of its limit or more is a timeout; one well inside it is not.
- `execute`: the cut entry's floor is recorded by its case and written into the shard's results; a failure inside its
  limit records none; a later pass clears it.
- `floored`: 60.6 s with a floor of 606.1 s gives 606.1 s, and a limit of 6,061 s under the sanitizers' most.
- `merge_state`: a shard's floors are merged, the most kept; a shard's pass clears them, including an older shard's
  results without the key.
- The self-test passes with and without `GATE_LIMIT_MAX_S=7200`.

## 5. Open

- Every entry 341 slowed may be near its limit. Chem's Stage 383 takes back 39 % of 341's instructions per step.
