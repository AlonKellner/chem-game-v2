# TDD 390: a pass kept at its reach and its binary (Stage 390)

The roadmap's T-DEV track; the dev-cycle KPI (Stage 361, `make kpi`): CI's waste and a train's length. This stage
changes only the tools. Every digest, record and session is as it was.

## 1. What was found

A new impact map (`impact.yml`, nightly at 02:17 UTC) changes the reach key of most entries at once. The first gate
after it then runs most of them again, though their binaries and data are the ones that already passed.

- **The tooling train after the map re-ran most of the suite.** Stage 384's train (run 48503669168, 58c60c6f4)
  changed only `tools/` and `.github/`, yet ran 1,822 of 2,499 entries (79 runner-minutes over 12 shards). Its tree
  was main's 45eaa734b, which Stage 370's train (run 48445792392) had just passed. Of the entries it ran:
  - 1,168 had a reach key at 370's train as well, but a different one;
  - 612 were keyed by their binary at 370's train and by reach now.
- **The map changed in between.** 370's train read the map of 2026-12-09 02:27 (2,060 entries); 384's read the map
  of 2026-12-10 02:33 (2,184 entries). Between them:
  - 489 entries' test files changed (keyed by binary until the new map);
  - 125 entries were new;
  - 1,172 had a different reach.

  Every one of those 1,172 reached a file that changed that day, so coverage is deterministic: no entry's reach
  moved unless its code did. The day's lands had already run those entries, under the old map. The new map ran them
  again, on the same code.
- **The sanitizers follow the same pattern.** `verify-main`'s run at 02:35 (48457706745, on 45eaa734b, two minutes
  after the map) ran 2,365 entries with 20 unchanged: 617 runner-minutes. Main had also moved (370 at 02:11), so
  only part of that run is the map's.

## 2. The design (`tools/gate_cache.py`)

- **Two keys, either one passes.**
  - `select` computes every ctest entry's binary key (its binary, linked libraries, arguments, environment, the
    data's fingerprint).
  - Where the map has the entry, it also computes the reach key. The entry's key is then the pair `[reach, binary]`.
  - `passed` takes a list: passed at either key.
- **A pass is kept at both keys** (`record`: the reach newest). A failure takes both away.
- **Why the binary key is safe.** It names everything that could change the run: the same binaries reading the same
  data run the same. A pass at it carries over a new map's moved reach:
  - a tooling train on a reused kit (Stage 384);
  - `verify-main`'s reach run after the daily backstop (keyed by binary), main unmoved;
  - a branch's gate on binaries it already passed.
- **Files read outside `data/` and `bench/` go into the binary key** (`read_outside`): a corpus under
  `native/tests/data`, or a test that reads the sources. They are the map's reads, as one fingerprint. For an entry
  that read none, the binary key is what it was before this stage, so the passes already recorded stay valid.
- **`KEEP` goes from 16 to 32**, because a pass now takes two places.

## 3. Tests (`tools/test_gate_cache.py`, ctest `gate_cache_fingerprint`)

- **Passed at the binary key** where the reach key moved; passed at neither when neither matches; a single key
  works as before.
- **A pass is kept at both keys,** the reach first. A second pass does not keep the binary key twice. A failure
  takes both away, at both levels.
- **`read_outside`** returns the files outside `data/` and `bench/` as one fingerprint. It returns nothing for an
  entry with no such reads, or one not mapped.
- **A smoke test** on main's release tree: a plan of 2,346 entries, of which 1,567 have both keys and the rest
  their binary key alone (scratch cache, no state written).

## 4. Phases

| Phase | What | State |
|---|---|---|
| 390.1 | `select`: the binary key always, the pair where mapped; `passed` and `record` over a list | done |
| 390.2 | `read_outside` in the binary key; `KEEP` 32 | done |
| 390.3 | after the land: the first gate after a nightly map, entries unchanged against 384's train (677 of 2,499) | after the land |

## Open

- **Game trains still re-run most entries.** Each records its sessions again, so the data fingerprint (and with it
  every binary key) moves. Narrowing the generated blanket in the reach keys is Stage 389.
