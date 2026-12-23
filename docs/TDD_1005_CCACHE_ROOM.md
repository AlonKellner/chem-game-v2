# Stage 1005: the shared ccache gets room (40G to 80G), its size in its own ccache.conf

The inbox, 2026-12-23 (the Mac is the landing's bottleneck; P2). Builds are 45 % of the Mac's slot time today: 64.3 of
143.6 slot-hours from 00:00 to 17:50 UTC (`slots/history.jsonl`). `core` alone is 35.2, the `lab_tests` binary 15.6.
80 builds took over 2 min each, 29.7 slot-hours in all; 32 of them ran in the trains' worktrees.

The worktrees share one ccache (Stage 68), and it is full:

| | |
|---|---|
| size | 37.2 G of 40 G |
| hits since its stats were zeroed (27 days) | 80.4 % (1,546,686 of 1,923,199) |
| cleanups | 6,283 (about 230 a day) |

Each cleanup evicts the oldest objects of a sixteenth of the cache. With about 40 trees compiling the same sources at
different main tips, what one tree compiled can be gone before the next tree asks for it. The disk has 199 G free.

## What

- `CHEM_CCACHE_SIZE` is 80G. A build configured before keeps its CMake cache's value, so a cached `40G` (the old default) is
  moved to 80G; a size given on the command line (CI's 1500M) is kept.
- The size now goes in the shared cache's own `ccache.conf` (`max_size`, written at configure only when it differs), not
  on every compile's command line (`CCACHE_MAXSIZE`). A later size change then changes no compile command, so no tree
  recompiles for it. This change itself does change the command once: each tree recompiles once through the cache (hits)
  when it next builds after merging main.
- A tree that has not merged main still passes `CCACHE_MAXSIZE=40G`, which overrides the conf, and trims the cache to
  40G when it compiles. That stops once it merges main.

## Measure (the inbox: a day)

Snapshot the cache's counters (`ccache --print-stats`: `direct_cache_hit`, `preprocessed_cache_hit`, `cache_miss`,
`cleanups_performed`) at the land, and again 24 h later. Compare against the window before the land, which started at
the snapshot of 2026-12-23 17:50 UTC. The figures, and whether the hit rate and the slot-hours of `core` builds moved, go
in this TDD.

Tooling only: no behaviour of the lab and no record moves; the objects are the same, ccache keys them by content.

## Phases

| Phase | What | State |
|---|---|---|
| 1 | 80G; the size in ccache.conf | done |
| 2 | Sign-off (the inbox), land PRIORITY=1 | |
| 3 | A day's hit rate, before and after | |
