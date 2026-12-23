# TDD 1018: the inbox's sign-off queues the signed tip itself

Tooling only: no behaviour of the lab and no record moves.

## Why (Flow's measure of 2026-12-23; the inbox's answer to q734)

70 game stages landed on 12-23, with 537 stage-hours from sign-off to land (median 7.0 h). 125 h of them (23%) were signed and not yet queued: 683 18 h, 716 16 h, 752 12 h, 714 8 h, 785 7.5 h. The session's own `make ask-wait COMMIT=1 && make land` is the one step that queues a stage. A session that is busy, asleep or on other work leaves it signed.

| Phase | What | Test |
|---|---|---|
| 1 | inbox.py queue_signed: a sign-off signed, or provisionally signed, by `inbox.py decide` or `inbox.py user` has its tip queued. Its sign-off commit is made in its worktree (commit_signoff, as ask-wait COMMIT=1 makes it), and `make land` is started there with LAND_WAIT=0, detached, its log in the inbox's queued/ID.log. Nothing is done where the worktree is gone, has moved past the tip asked (a changed tip is a new ask or the session's make land), or cannot be committed in (a merge under way). The session's own ask-wait then finds the commit there already, and its make land finds the branch queued at its place. A conditional sign-off is queued too; the train's gate holds it. INBOX_QUEUE_ON_SIGN=0: as before. | inbox self_test_1018: queued once where asked; not on a moved tip; not for a question or an open request |
| 2 | alarms.py unqueued_alarms: a stage signed over 30 min ago and not queued since (no land state of its since the verdict, not in the queue) is an alarm to its owner and the inbox. | alarms self-test |
