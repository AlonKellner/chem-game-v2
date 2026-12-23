# TDD 952: the records on the runners made side by side, not one at a time

Tooling only: no behaviour of the lab, no limit and no record moves.

`make verify-record` makes the digest records on GitHub's runners (Stage 801): eight runners at most, each its experiments one
after another, on four cores. From 2026-12-22 20:00 to 12-23 09:22 its command took 787 of the 4,133 runner-minutes of all remote runs
(24 runs). Of the 1,577 records that sixteen runs of the whole catalogue made, 464 had moved, some runs' nearly all and others' none,
so which to leave out is not known beforehand; how they are run is.

| Phase | What | Test |
|---|---|---|
| 1 | `records_fan.py`: `REMOTE_TOGETHER` (4) experiments at once on a runner, by Stage 732's `--together` | `records_fan.py --self-test` |
| 2 | Dealt to the runners by their measured seconds (`--costs`), a parted experiment's parts together | the same |

**Measured on runners.** Fourteen experiments on one runner each time (run 51304915724), `experiments at once x LAB_THREADS`: 1x4 563 s,
1x1 1,021 s, 2x2 329 s, 4x1 448 s, 4x4 451 s. Runners differ in speed, so these are rough.

| The whole catalogue | Runner-minutes | The slowest runner |
|---|---|---|
| One at a time (stage-773's, 51279181703) | 57 | 1,156 s |
| Two at once, dealt by cost (51311890663) | 29 | 322 s |
| Four at once, dealt by cost | 27 | 378 s |

One run of each. The two and the four gave the same 202 files byte for byte, and the five ways above one another's. Four experiments (boyle,
henry, siphon, syringes) differed from the records on main at f9d3bc5d5, so those were made again on one code (51315459801): one at a
time, four at once and one at a time again gave the same eight files. They are main's own, byte for byte, once main was
merged in again (ed10e323b and after): its records of the four had been old at f9d3bc5d5, and were made again since.

Only `make verify-record` on the runners is changed; a session's own `make remote CMD='... verify {item}'` runs one at a time unless it
gives `--together`.
