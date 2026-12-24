# TDD 1210: what failed under the sanitizers runs again until it passes

Tooling only: no behaviour of the lab, no limit and no record moves.

Between the whole runs, main's sanitizers run the cover: of the entries a land reaches, the cheapest that between them run every line
and branch of the game's code (Stage 398). What it leaves is not judged. On 2026-12-24 `chem_tests.residue_dries.3` failed on
fcdecab54 (51555596949: an entropy violation in the kernel). The next run of main (51560035162, 4bdc5d9bf) ran 1,352 of 3,726 entries,
not that one, and passed: main read green with the failure still in it (it failed again at 270342ee3, later that day).

| Phase | What | Test |
|---|---|---|
| 1 | `gate_cache.py record_failing`: by its case, an entry that failed when last run in the sanitizers' tree is kept in the gate's state until it passes; from the shards' results too | `gate_cache_fingerprint` (`tools/test_gate_cache.py`) |
| 2 | `cover_pool`: the cover does not choose among those: they run | the same |

The release tree's are not kept: a branch's gate starts from main's state, and is not to fail for what main fails. A failure from
before this stage is not in the state: the next run that fails it puts it there. An entry cut because its shard ended is no failure.
