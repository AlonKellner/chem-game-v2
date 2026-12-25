# TDD 1157: main's whole sanitizer run on shards enough to end

Tooling only: no behaviour of the lab, no limit, no schedule and no record moves.

Main's whole sanitizer run at fcdecab54 (51530841917, 2026-12-24) took ten shards. Its plan gave each 5,531 s of work; a shard ends
itself at 6,300 s (Stage 958, before GitHub's own end, so that its times are kept). Three shards ended by themselves in 75 to 93
minutes and one more ran everything in 92; six met the 6,300 s, with 1, 2, 5, 279, 337 and 348 entries not run: 986 of 3,701
between them, with the 14 cut while they ran. What failed otherwise was one entry (Stage 1154).

The entries that ran took 147,180 s in all; 23 of them over 1,200 s each, 52,359 s together, `lab_tests.ghost.1` 5,550 s alone.

| Phase | What | Test |
|---|---|---|
| 1 | `verify-main.yml`: sixteen shards at most for the sanitizers. By the same plan 3,460 s each; the longest entry is then what a shard cannot be shorter than | the next whole run |

The same entries on more machines cost about two runner-minutes more a shard for its setup. While a train runs the sanitizers still give
way (Stages 391, 642, 1013).
