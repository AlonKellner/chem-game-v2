# TDD 1059: a land after the inbox queued the signed tip waits for it

Tooling only: no behaviour of the lab and no record moves.

## Why (Flow, 2026-12-23 19:58)

Stage 1018 queues a stage's signed tip itself once the inbox signs it. The sessions still run `make ask-wait COMMIT=1 && make land`, which commits the sign-off, pushes it and queues the branch again at that commit.

For 1055 and 1056 (on train 91aa8b4f9), that had three effects:
- the queued tip moved under the train carrying the stage;
- the conductor asked the new commit's own gate and held the stage for it ("at most 90 min");
- a second train was due for a sign-off commit alone.

Every stage the inbox signs takes this path.

| Phase | What | Test |
|---|---|---|
| 1 | land.py land: where the branch is queued by its sign-off (an entry with "signoff") at an ancestor, and the commits since are sign-off commits alone, the land waits for that entry (train.wait_for). It queues nothing again. Any other commit since is a change: queued again, as before. LAND_SIGNED_RIDES=0: as before. | land self_test_1059 |
