# TDD 967: a branch held behind another is looked at again: a merge now clean drops it

Tooling only: no behaviour of the lab and no record moves.

## Why (Watch and the Inbox, 2026-12-23 12:16)

Stage 859 queues a branch that conflicts with a branch ahead as "behind" it, and works that out once, at the queuing. stage-827 was queued behind stage-800 at 09:17, over DATA_SOURCES.md and ROADMAP.md. Those two merge by `added` since Stage 947, so the pair merged cleanly by 12:13 with no push by either. It held all the same until 800 left the queue. 675, 692, 880 and 914 (behind 827) and 924 and 939 (made on 827) waited with it, up to 3 hours.

The Inbox's other half, "a stage takes the highest priority of what waits on it", is Stage 796's `inherited` (LAND_INHERIT): the lanes order by it already. The queue's listing shows each branch's own priority, Stage 767's age rule included, which is what Watch read.

| Phase | What | Test |
|---|---|---|
| 1 | behind_looked_at, each round of the conductor: every "behind" pair, where the other branch is still queued, is merged again onto main (land.queue_conflicts, the train's own merge; once per tip pair and main). A pair now clean is dropped from queue.json and the branch's state, and said; one still conflicting, or not looked at, is kept. | train self_test_967: 827 behind 800, clean, dropped; 675 behind 827 (demo.results.txt), kept; asked once a tip pair |

Checked on the real pair at 12:25: queue_conflicts(827's 4a085e523, origin/main, [800]) gives no conflict.
