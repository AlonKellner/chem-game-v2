# TDD 772: the impact map whole again, and an experiment's replay keyed by what it plays

No behaviour of the lab and no record moves. A gate runs less of what its change cannot reach.

## Why (2026-12-22)

CI's gates key an entry by what it reaches (Stage 305), from the map `impact.yml` makes at night. Of four trains' test time
that day (core-minutes, by the shards' own results):

| Train's run | In all | Keyed by binary | of which replays and scripts never mapped |
|---|---|---|---|
| 51096582847 (754) | 227 | 108 | 52 |
| 51108360092 (719, a new experiment: data alone) | 314 | 183 | 127 |
| 51115452497 | 140 | 84 | 63 |
| 51113065505 (711) | 34 | 1 | 1 |

1. **No map since 2026-12-19.** 12-20 and 12-22: the coverage build solved the flame fields until its two hours ended (it did
   not take the gates' `gen-cache`). 12-21: one shard of eight met its four hours in `carry_record_over`, and the other seven's
   maps went unread, since `fetch` took successful runs alone. An entry whose test file changed since the map is keyed by its
   binary: about 600 of 2,866 mapped entries by 12-22.
2. **The replays were never mapped.** `verify_golden.*` and `carry_record*` run through `sh -c`, and `verify_keys.*` names its
   binary by file, so CMake's `TEST_LAUNCHER` wrapped none of them (Stage 668 left this open).
3. **A replay read every experiment.** `chem_tool verify ID` opened the whole catalogue (108 benches, 97 tutorials) and the
   trust page's files (`sources.json`, which most stages change), so its key would have moved at nearly every stage.

| Phase | What | Test |
|---|---|---|
| 1 | `lab::verify` with ids given opens those entries alone, and no file of the trust page; the whole catalogue stays `chem_tool_verify`'s (`--static`) | `test_verify.cpp` as it was |
| 2 | In the coverage tree every entry's environment says its profile and its reads; `binaries_of` finds a script's binaries. A script that failed, was stopped or was not traced is not mapped | `impact_keys` |
| 3 | A replay's key holds its own row of `experiments.json`, `times.json`, `pace.json`, `parts.json` and their other fields; a script's holds the files its `reads:` labels name | `impact_keys`: another's row moves nothing, its own and the other fields move it |
| 4 | `impact.yml`: the flame fields taken from `gen-cache`; shards by cost; the entries stopped at 9,000 s, what ran by then mapped; `whole` joins the shards that ended well to the map before | the run on the branch |
| 5 | Every three hours by day, `--only-stale`: the entries with no map or a changed test file alone, where main moved | the run on the branch |

## What it does not do

An entry whose test file a branch changed is keyed by its binary on that branch, as before. The daily backstop by binary
(`verify-main`) stays, for what a map misses.

## Measured

Run 51121763828 (every entry, 8 shards, this branch, 2026-12-22): the build 29 min, where 12-20's and 12-22's had been stopped at
120. At 19:21 UTC five of the eight shards had ended, in 46 to 71 min each (280 runner-minutes); three still ran, at 84 to 86.
The run made again every three hours (what is stale alone) is not measured yet: no map of this kind is on main.

What it is for: of the 371 core-min the train of 17:27 ran (docs/TDD_787, six stages), 168 were in entries over 10 s keyed by
their binary alone, no map naming them, which none of its branches' gates had passed.
