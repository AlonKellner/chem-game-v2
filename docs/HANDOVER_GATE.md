# The gates and the runners: a handover (Gate to Watch, 2026-12-26)

The design for the long lessons is a document of its own on this branch (Stage 1526). Figures here are of the day they name.

## Half done

1. **Three long script tests nobody is told of** (agreed, nothing written). `slots_self_test` (52 s), `gate_queue` (24 s) and `asan_frames` (22 s) are
   over the gate's 11 s limit and are given no built program, so no branch gate runs them, and `ci.py left` does not count them. Look in `select`
   (`tools/gate_cache.py`), where a long script entry gets its reach key: it gets one only with a built program (`deps`). First: count them in the
   closing line. Then: run them where the branch changes a script they run (`own_scripts`, Stage 1520) or a file they read. In the 7 days
   to 12-25, 15 of 795 landed stages changed `slots.py`; 226 changed something in `data/`, which `asan_frames` reads.
2. **The warning of stale sessions** (nothing written). 1345, 1393, 1280 and 1042 failed on `pressure.jsonl`'s digest at command 0.
   Wanted in `tools/quick_checks.py`: say so, without failing, where the branch's kernel or data changed since the commit that last wrote
   `bench/sessions/`, or a merge brought such a change; where a built `chem_tool` is of that very tree, run the session and fail. Before
   building: replay it on those four and on a day's passed gates, and count the warnings for nothing.
3. **What Stage 1520 does not cover**: named in its TDD (a script used at a second step, 13 entries; a path put together at run time, 2).
4. **Hand tests on `ui*` changes**: `ci.py left` (1458) names them. If two more faults come through that way, take up running them there
   (202 tests, 370 s or more by the costs of 12-25).
5. **Slower builds in trains** (the ledger's `reported:1798232702`): 13.2, 14.9 and 13.6 min. 1355's paired build test is not the cause. Worth
   a look only if they stay over 13 min.

## Day reports, dropped unread

Never measured over a day, so nobody should quote their gain: 1323, 1347, 1379, 1385, 1388, 1392 and 1447's first train with both points made side
by side (to compare: 1,060 s). Two have a way back: `LAND_HELD_GATED=0` (1388), `LAND_GAME_LANES=2` (1392).

The one that was read, 12-25 00:17 to 12-26 00:20, the Mac down 17:20-18:21: 194 stages merged. The Mac's slots were used 11,145 of
14,400 slot-minutes (77 %); core tests and pace-hold took 24 % each. Their median waits were 0 and 42 s, their 90th percentiles 393 and 443 s.

## Reading the runners' figures

- **What a gate left out**: `python3 -I tools/ci.py left RUN`. What it ran, by name, and what failed: `ci.py failures RUN`. "Passed" without
  the test's name in `ran` is not a pass of that test.
- **How the long tests are chosen**: the build job's log, the lines with `gate_cache:` and "over the limit". A test over 11 s runs only
  within 1,320 s of cost, the cheapest first; a commit's `Gate-Must:` line puts one past every limit.
- **Costs**: `~/Library/Caches/chem-game-v2/costs/runners-build-core.json`. An entry without one reads as 0 in a sum, so a sum is a floor.
- **Runner-minutes by kind, and how long jobs waited**: `python3 ~/Library/Caches/chem-game-v2/gate_handover/runneruse.py HOURS`. The Mac's slots:
  `slotuse.py HOURS` there. They read GitHub one call at a time (`sharedgh.py`); a day takes a while.
- **The yardstick** (12-25, 01:00-21:00, 717 runner-hours): branch gates 39 %, remote checks 21 %, main's checks 17 %, trains 11 %, walks 9 %. Of 40
  runners, 38 busy at the median; a game train's job waited 3 min at the median, 11 at the 90th percentile.

## When a gate is slow, in this order

1. **Waiting or working?** `python3 -I tools/ci.py cost RUN` says both. On a busy day most of it is waiting for a runner.
2. **The build**: a header in `native/core` changed builds nearly everything again; that is not a fault.
3. **The plan's log line**: "N entries to run, M unchanged". Many to run on a small change means a key moved: ask which file.
4. **One shard much longer than the rest**: a test's recorded cost is out of date or missing.
5. **The same branch gated again**: in 213 repeats read, the largest cause in hours was the branch's own fault (48 runs, 38 h), then main moving under it.

Do not infer from "cancelled" in main's list: a started run is let finish, and only waiting ones are replaced (`main.yml`, `main-full`).
