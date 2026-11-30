# TDD 122: Main's verification runs what changed (Stage 122)

## The request

The user, 2026-11-30: a land needs enough confidence for most cases; the full check after a land covers the rest. That
check had stopped keeping up: started at 08:30 on a main from before the day's four lands, it had done 6 of 1,205
release entries and 3 of 1,179 under the sanitizers two hours later (`sides.3` 2,166 s, 527 s on its last run). Two
causes: it ran at nice 15 on a third of the cores (Stage 119's throttle) under a load of 50 to 60, much of it other
projects'; and it ran every entry with the cache off, those nothing had changed since the last verification too.

## The design

- **What changed** (`tools/verify_main.py`): `GATE_CACHE=1` at the full level: an entry whose key (what it reaches:
  the sources and headers, the data it read, its arguments and environment, `LAB_SPARSE=1` among them) passed a full
  verification is not run again; the same inputs give the same result. Then `make impact-map` for the entries that ran
  (`IMPACT_RE`, from the run's own log, `ran_in`): their reach may have moved; the others' did not.
- **Once a week everything** (`VERIFY_UNCACHED_DAYS`, 7; `uncached.json` beside the status): the cache off and the
  whole map, which catches what a cache or a map could miss (a test that is not deterministic, a reach the map lost).
  The first was 827ab3d's (2026-11-30 02:23, every entry, passed).
- **At the gates' priority** (nice 10, every core): the throttle went with `make gates` made optional (Stage 119) and
  lands made short (Stages 120, 121).
- **The run in progress restarted on main** (the user's leave, once: a verification is not otherwise interrupted).

## Phases

| Phase | What | Status |
|---|---|---|
| 1 | the cache at the full level, the map for what ran, weekly uncached, nice 10 | done |
| 2 | the stale run restarted on main; a cached verification timed (c5a8b0d: passed in 6,465 s against the uncached 10,554; every release entry ran, 554 of 1,199 under the sanitizers; the rest, Stage 123) | done |

## Sign-off

Signed off by the user, 2026-11-30: "Approved, land and proceed".
