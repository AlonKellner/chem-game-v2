# TDD 398: main's two-hourly sanitizer runs run the cover (Stage 398)

The roadmap's T-DEV track; the dev-cycle KPI (Stage 361, `make kpi`): CI's minutes beyond the floor, and the runners
a train waits for (Stage 391). This stage changes only CI's workflows. Every digest, record and session is as it was.

## 1. What was found

- **The cost of a run:** verify-main's two-hourly runs (by reach, Stage 374) took 400 to 680 runner-minutes in their
  ten shards. Six of them between 12-09 12:36 and 12-10 02:35 came to 3,300 runner-minutes. Run 48457706745 planned
  2,365 entries with 20 unchanged: ten shards of 3,488 s.
- **The sanitizers' cover had no part on CI.** Stage 123's cover was used by the Mac's own verification
  (`GATE_ASAN_COVER=1`). It is the cheapest set of entries that between them run every line and branch the others run
  (`tools/impact.py`'s `cover_select`, over `cover.json`, which impact.yml makes nightly). Since Stage 193 moved that
  verification to CI, no CI run used it.
- **What the cover would do:** a plan on this Mac's release build with CI's map and cover (impact.yml's artifacts of
  12-10), the result cache off:
  - the cover holds 2,184 of 2,507 entries, and runs 752 of them: 3,396 s of their 8,828 s;
  - the plan goes from 2,507 entries to 1,075, and from 437 s a shard to 265 s (−39%);
  - the longest entries are among those it spares (`lab_tests.bent.15` 674 s, `chem_tests.column.2` 418 s,
    `alum_lab.3`/`.4`), and they set the sanitizers' makespan.

  Under the sanitizers the cover's share of the seconds is about the same: 49% on this Mac's asan costs.

## 2. The design

- **`gate.yml`'s input `cover`** (default false):
  - the impact map's step fetches the cover too (`impact.py fetch --force --cover`, some 64 MB);
  - the plan step sets `GATE_ASAN_COVER=1` (where `impact` is on), so `make asan-run`'s plan passes `--cover`;
  - the shards run the plan's entries, as before.
- **`verify-main.yml`:** `cover` where it is not the backstop, the same condition as `impact`. The two-hourly runs
  take the cover of what main's lands reached. The daily backstop (by binary) and Sunday's uncached run take every
  entry.
- **What is left:** an entry the cover spares is not recorded as passed, so the next run keyed by binary runs it.
  That is the daily backstop, at most a day later. The cover's premise (Stage 123) is that a memory error is met on a
  line or branch, and the cover runs every line and branch the others run.
- **Untouched:** the trains' and branches' gates (the release tree), and main.yml's short sanitizer tier.

## 3. Tests

- `gate_cache_fingerprint` (`tools/test_gate_cache.py`): the cover's selection, as before (Stage 123).
- **The plan with and without `--cover`** on CI's map and cover, as in §1.
- **The workflows parse** (YAML).
- **After the land:** the first two-hourly run's plan says "the cover: ..." and its shards' runner-minutes.

## 4. Phases

| Phase | What | State |
|---|---|---|
| 398.1 | gate.yml's `cover`, verify-main's two-hourly runs | done |
| 398.2 | after the land: a two-hourly run's plan and runner-minutes against §1's | after the land |
