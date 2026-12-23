# TDD 855: no branch trained twice over a hand over

Tooling only: no behaviour of the lab and no record moves.

## Why (Watch, 2026-12-22 to 23)

train_self_test failed at random in two branches' gates, on self_test_506:
- stage-721 (23:32): ('game-2', [stage-403]) trained twice;
- stage-846 (23:52): the first conductor ended with three lanes' trains.
Both failed only in the slower ASan-on-main pass of the job.

## The race, in conduct() itself

1. The conductor before starts a train, then sees main's tools move and hands over.
2. The new conductor read the queue, with that train's branch still in it, then main_now (a git call) and the lanes.
3. In between, the train before ended: it dequeued its branch and let its lane and claim go.
4. The new conductor saw the lane free and unclaimed, and trained the stale branch again: a branch landed, trained twice.

A single conductor was safe for lane trains. The test also grew the queue before it changed the tools, so the conductor before could start lanes itself.

| Phase | What | Test |
|---|---|---|
| 1 | conduct() reads main and the lanes (alive, held elsewhere, claimed) first, then the queue, then the tools. A round dequeues before it lets its lane go, so a lane seen free has left the queue read after. | self_test_506 (with sleeps injected in the windows: twice before, once after) |
| 2 | self_test_506: the tools change before the queue grows; DIRECT=0 in it (the direct lane's thread is not this test's) | self_test_506 |

Seen by reading, not changed: the stacked trains' claims are per process, so a new conductor's direct lander might take a branch the conductor before has stacked.
