# TDD 305: CI's gates run what a change reaches (Stage 305)

The user asked on 2026-12-08 for a stage's whole path, done to landed, to be faster ("Let's try all of those ideas"),
taking the manual test as seconds. This is the first of Stages 305-310: a land's gate runs only what its change can
affect.

**Bit:** tooling only. Every digest, record and session stays as it was.

## 1. What was found

- **CI keyed every entry by its binary.** `gate.yml` has set `GATE_IMPACT: "0"` since Stage 191's first cut, when CI
  had no map of what each entry reaches. A change to any lab source changes `lab_tests`, so every one of its some
  1,200 cases ran again: Stage 299's pre-land ran 2,172 of 2,192 entries, 20.4 minutes. This machine's gates have
  keyed by reach since Stage 118. Since Stage 274 the map is made on the runners every night (`impact.yml`), and CI
  never read it.
- **This machine's map had not been fetched since 2026-12-05.** `impact.py fetch` (`make quick`) downloaded every
  shard's map with its cover, 64 MB, in a 20-second limit. It timed out every time, and said only "the map not
  fetched". Since it stamped only a success, it was tried again at every `make quick`. The map it kept was three
  days old: a key by reach on it can miss a source an entry has come to reach since.
- **A branch's gate state did not last an hour.** The repo's caches hold 10 GB; on 2026-12-08 they held 8.4 GB, some
  1.4 GB a ccache save (main kept two of each tree, one keyed by commit and one by run). A stage branch's gate state
  (120 KB) was evicted within the hour: stage-305's first run saved `gate-state-core-commit-48077334499-1` at 14:15,
  and its next push at 15:21 found only main's, so it ran 1,723 of 1,728 entries again. Keyed by reach or not, a
  stage's every push ran nearly all of it.

## 2. The design

- **The map at CI's plan.** `gate.yml`'s build job fetches the newest map before its plan (`impact map` step:
  `impact.py fetch --force`, into the runner's `~/.cache/chem-game-v2/impact.json`, where `gate_cache.py` reads it),
  and `GATE_IMPACT` follows the new input `impact` (default true). Not fetched (GitHub down, no map), every entry is
  keyed by its binary as before. The shards run on the plan's keys and need no map.
- **The backstop keeps the binary.** `verify-main.yml`'s full sanitizer run (every two quiet hours, and Sundays
  uncached) passes `impact: false`: whatever the map misses, it runs everything a binary change touches.
- **A map a few MB.** `impact.yml` uploads each shard's map (`impact-N`) apart from its cover (`cover-N`: the lines
  each entry ran, the sanitizers' cover alone reads them). `impact.py fetch` takes the map alone (`--cover`: both).
- **A failed fetch is said.** It returns 1, is stamped, and is tried again after `FETCH_RETRY_S` (ten minutes), not
  at every make. Its line says the map's age where it is over two days (`MAP_OLD_S`).
- **A branch's gate starts from its own last state** (`ci.py branch-states`, in `gate.yml`'s build and verdict jobs on
  every branch but main and `land/train`): the newest of the branch's finished runs (`BRANCH_RUNS`, three, looked in)
  that left the artifact `gate-state-TREE-LEVEL`, joined to the cache's (`gate_cache.py union`); a pre-land
  (`land/stage-N`) takes its stage's newest commit gate's too (CI samples alike at both levels, `LAB_SPARSE=3`: a
  pass's key is the same). GitHub's cache alone did not keep it (section 1).
- **The first gate after this runs everything once.** Every pass the gate states hold is keyed by binary; a key by
  reach matches none of them. From then on, a pass of a key by reach is a pass of what that entry reaches, in
  any run: the trains' and pre-lands' states joined (Stages 285, 298) carry them.

## 3. Tests

- `impact_keys` (`tools/test_impact.py`), with a stand-in for `gh`:
  - the map fetched alone, the cover not; the cover where asked;
  - a failure returns 1, is not tried again before `FETCH_RETRY_S`, is after;
  - a map over two days old said.

## 4. Measured

- The fetch on this machine: the newest run's artifacts (before the split, 64 MB) in 29 s; its map 1,922 entries,
  made 2026-12-08 02:27. On CI, the map alone in 5 s at the plan.
- **CI's commit gate on stage-305's pushes** (2026-12-08; the map of 1,922 entries, 1,691-1,698 keyed by reach):

  | push | what changed since the last run | entries run | shards | the run |
  |---|---|---|---|---|
  | first (keys by binary before) | everything, once | 1,728 | 2, ~7 min each | 10 min |
  | main merged (Stage 300's lab) | the shadow lab's sources; the branch's state evicted (section 1) | 1,723 | 2 | 13 min |
  | `branch-states` | `tools/ci.py`, `gate.yml` | 30 | 1, 41 s | 6.8 min |
  | the probe | a comment in one lab source (`report_docx.cpp`) | 48 | 1 | |

  Before, a change to any lab source ran every `lab_tests` case: some 1,200 of a gate's entries. The run's floor is
  now its build (2.4 min) and the jobs around it; the verdict's download of the shards' results took 3 min once
  (GitHub's artifacts), Stage 308's to look at.
- This machine's commit gate on the merge with Stage 300: 178 run, 1,573 unchanged, 1,710 keyed by reach (915 before
  the map was fetched again); 67 s.

## Open

- **The verdict's artifact download** (3 min of a 6.8-minute run, once) and **the build** are now most of a small
  change's run: Stage 308.

- **ccache's saves on main** fill most of the 10 GB (two of each tree: one keyed by commit, one by run). Fewer would
  keep other caches longer; Stage 308 (CI's shape) takes it.
