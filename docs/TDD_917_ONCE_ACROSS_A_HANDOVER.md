# TDD 917: a train made again once for its records stays once across a handover

Tooling only: no behaviour of the lab and no record moves.

## Why (Watch, 2026-12-23; the Inbox's B on q572)

Stage 618 makes a train whose CI failed on golden records alone again once, with those records made on its tip. It knows "once" by MOVED_ALONE, which is held in memory.

On 2026-12-23, stage-780's train was made again for torricelli's records and failed the same way. A conductor that took over before that failure settled would have had an empty MOVED_ALONE, and made it a third time. Handovers come with every land that changes the tools (several an hour tonight).

| Phase | What | Test |
|---|---|---|
| 1 | moved_noted: the ids a train (its branches at their tips) was made again for, written to train.moved_alone.json with the time; entries older than a day are dropped. moved_alone: this conductor's memory, else the file's. records_moved, marked_moved and 904's make_train read it. LAND_MOVED_KEEP=0: memory alone. | train self_test_917 |
