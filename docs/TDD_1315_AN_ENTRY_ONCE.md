# TDD 1315: an entry of the data that main moved is there once after a merge

**The fault** (Playtest found it, the Inbox passed it on, 2026-12-25). The train of 1230, 1290 and 1283 failed `data_sources`: `data/sources.json`
held the entry of `tutorials/pour_apart.json/**` twice. 1230's tip had it once and main had it once, in another place.

`tools/merge_tables.py` merges the data's JSON by value. An array's element is known by its id, symbol or name; an entry of
`data/sources.json` has none, and is paired by its place. Where main had moved an entry and the branch still had it, one was taken for main's new
one and the other for the branch's. Three elements are enough: base a b, the branch a b p, main b a p gave b a p p.

**The change.** `once`: in a merged array, an object that is there twice, where neither side has it twice, is kept once, the first. Only
whole, equal objects: two entries that differ in a letter both stay, as before, for `data_sources` to judge. Numbers and words in arrays
are left alone.

**Tried.**
- The merge that failed (b54eceb96, 1230's of main), made again: one doubled entry by the driver before, none now. 16 more
  merges of `data/sources.json` on main's and the train's history: none doubled by either.
- 84,050 small cases (base of 2 or 3, up to 4 entries a side): none doubled, and no entry gone that the driver before kept.
- The 26 branches queued at 04:15, merged with main as it was: none doubled by either driver, so none needs mending by hand.

Test: ctest `merge_drivers` (`tools/test_merge_drivers.sh`); it fails with the driver as it was.

Not done: `check_sources` run by the conductor before a train's runners are booked (the Inbox's other thought). This fault is mended at
its source; and the train's local tier runs `data_sources` already: it failed this train five minutes after its push, and its CI run was cancelled then.

**Beside it: Stage 1311 put right.** 1311 landed at 04:16 with a wrong account of the case that led to it (`docs/TDD_1311_CANCELLED_IS_NO_VERDICT.md`, now
corrected): the conductor had cancelled that run itself. Its code was right in this already; what is added is the test of it (`self_test_1311`) and
one log line, "failed here ... its CI run cancelled", where the conductor had said nothing for 41 minutes.
