# TDD 232: The author tests keep the report they read (Stage 232)

A fix to main (`docs/WORKFLOW.md`: "fix it on a branch and land the fix"). Main's gate after a land at 47b6d6828
(GitHub run 47598215777, `main (asan) / shard (1)`) failed five `lab_tests` entries under ASan: `author.1` to `.4`
and `.6`, each a heap-use-after-free. **No code changes**: the test alone; every digest, record and picture as it was.

## 1. The evidence

- ASan: a read of freed memory in `nlohmann::json`'s iterator, in `holdings(const lab::Lab &)`
  (`native/tests/game/test_author.cpp`), freed by `~basic_json` in the same function, allocated by `json::parse` there.
- **The cause**: `for (const json &item : json::parse(l.report()).at("items"))`. A range-for keeps alive only the
  range expression's own result; `.at("items")` is a reference into `json::parse`'s temporary, which C++20 destroys
  before the loop's body (C++23, P2718, extends it). The release builds read the freed tree and passed.
- **What it hid**: with the report kept, D14's check of each item's holdings (Stage 220: written as items, opened
  again, the same temperature and species) ran for the first time, and failed in one place among the 79 benches:
  `data/benches/lab.json`'s `limewater` (a supply taken onto the bench), made again at the opening, holds 1e-12 mol
  of `ammonia_aq` the one taken lacks, with a unit of nitrogen less and of oxygen and water more. That is one unit of
  the amounts (1e-12 mol) rounded the other way by the fast equilibrium through N₂ + water ⇌ NH₃ + O₂: a copy made
  at the opening settles from a different start than one taken. Every other species of every item agreed within the
  check's 1e-9.

## 2. What was done

- `holdings` keeps the parsed report in a local while its items are read.
- `written_as_items` compares every species either side holds (one the other lacks as none), within the margin as
  before or within two units of the amounts (2e-12 mol). The per-item count check is gone: the union covers it.
- No other range-for over a member of a parsed temporary in `native/` (searched: `for (... : json::parse(...).at(`,
  and a reference bound to one).

## 3. What was measured

- `make check LSF=test_author.cpp`: 12 of 12 (before the second change: 11, `lab.json: limewater` 12 holdings
  against 11).
- The author entries under ASan on a macOS runner (`make remote-check ASAN=1 OS=macos AREA=lab RE='lab_tests\.author\.'`):
  13 of 13 (run 47624755236); with the report kept alone, no ASan report and `author.1` failing on the limewater
  (run 47624430335).
- The commit gate (55 s); the pre-land (43 s).

## What was done

| Phase | Work | State |
|-------|------|-------|
| 232.1 | The report kept while read; the holdings compared over every species, within two units | done |
| 232.2 | ASan on the runners; the commit gate; the pre-land; the user's sign-off (2026-12-06); the land | done |
