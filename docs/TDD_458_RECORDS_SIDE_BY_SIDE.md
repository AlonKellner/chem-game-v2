# TDD 458: the Mac's records made with the experiments side by side (Stage 458)

The user, 2026-12-14: "Go ahead with 1 and 3". Item 1 was the records' wait, the largest on this machine.

T-DEV. **In short:** no behaviour of the lab changes, and no record does. `make verify-record` and `make times-record`
run each experiment as its own `chem_tool verify ID`, six at a time and the longest first, where one run took them one
after another. The same records, in about half the time or less.

## 1. What was found

- **Records are the longest local waits** (`tools/slots.py` history, the 48 hours to 2026-12-14 10:00):
  - `verify-record` 20 runs, 384 minutes, 16 to 27 minutes each;
  - `times-record` 17 runs, 241 minutes, 12 to 20 minutes each;
  - `pace-parts` 18 runs, 35 minutes.

  They are 40 of the 47 local runs over five minutes. Every behaviour stage runs them (`make records`), and its
  session waits: records are the Mac's (Stage 263), so they never go to the runners.
- **Both ran on one slot.** `chem_tool verify` played the catalogue's 89 experiments one after another, though no
  state passes between two, and it takes experiment ids.
- **Skipping the experiments a change cannot reach is not possible yet.** The impact map (`tools/impact.py`) covers
  only the test binaries' entries; no `verify_golden.*` entry is mapped. That waits on mapping the experiments.

## 2. The design

- **`tools/records_fan.py`**:
  - `record TOOL [--approved]`: `chem_tool verify ID --record bench/verify`, one process an experiment;
  - `times TOOL`: `chem_tool verify ID --times COPY`, each on a copy of `data/times.json`, their entries merged back.
  - **RECORD_JOBS** at a time (the Makefile's `JOBS`, half the cores), the longest first by `verify_golden.ID`'s
    measured cost.
  - **Each experiment's output** goes to the log in the catalogue's order, as the one run printed it. Its progress
    ("records_fan: 22/89 antacid") goes to the terminal.
  - **The exit:** 0 where all are 0; 1 where any is 1 (a run failed, or a reading beyond its resolution kept); else
    the largest.
- **The runs never meet.** A record is its experiment's own files (`bench/verify/ID.*`). The times are one file, so
  each run writes a copy of its own. The copies' entries are merged into `data/times.json` as `chem_tool` writes it:
  its JSON dumped with a tab, every other experiment as it was. Python's dump reads `data/times.json` back byte for
  byte, held by the self-test.
- **The Makefile:** `verify-record` and `times-record` take `RECORD_JOBS` slots and run `records_fan.py`. Their
  output is read as before.

## 3. What was measured

On main's code (ca7de8f1, `stage-458`), whose records are current, at a load of 9 to 13 from the other sessions:

| Target | Before (one at a time) | Now (six at a time) | What changed |
|---|---|---|---|
| `make verify-record` | 16 to 27 min | 8.7 min (520 s) | `alum.points.jsonl` alone |
| `make times-record` | 12 to 20 min | 5.4 min (323 s), a wait for another session's slots in it | nothing |

- **`alum.points.jsonl`:** its points sit at shares of the CPU the run took, and they move at every record, as they
  did one at a time (main's history re-makes them often). That is the same noise, not a change.
- **verify-record's floor is alum.** It plays twice, the record and then its points (4 parts), some eight minutes.
  The rest, 88 experiments, end well within it. More jobs would not shorten it. Taking alum's points in its first run
  would.

## 4. Tests

- **`records_fan_self_test`** (a new ctest entry):
  - the exit codes as one;
  - the longest first, one not measured at the median;
  - the experiments side by side, every one once and no more than the jobs at a time;
  - `data/times.json` merged back byte for byte, an entry changed and one added, the others as they were, the ids
    in order.

## 5. Phases

| Phase | What | State |
|---|---|---|
| 458.1 | `records_fan.py`; the Makefile's two targets; measured on main | built |
| 458.2 | The user's look | signed off (2026-12-14) |

## 6. Open

- **alum's points in its first run:** the record's wait, eight minutes, is alum's two runs.
- **The experiments a change reaches** (`verify_golden.*` in the impact map): records then made only for those.
