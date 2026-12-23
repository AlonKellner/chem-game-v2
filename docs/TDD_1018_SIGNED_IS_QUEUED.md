# TDD 1018: the inbox's sign-off queues the signed tip itself

Tooling only: no behaviour of the lab and no record moves.

## Why (Flow's measure of 2026-12-23; the inbox's answer to q734)

70 game stages landed on 12-23, with 537 stage-hours from sign-off to land (median 7.0 h). 125 h of them (23%) were signed and not yet queued: 683 18 h, 716 16 h, 752 12 h, 714 8 h, 785 7.5 h. The session's own `make ask-wait COMMIT=1 && make land` is the one step that queues a stage, and a session that is busy, asleep or on other work leaves it signed.

The first build (request 736) committed in the asking session's worktree. The inbox rejected that: it reads the sessions' worktrees and never changes them. That build's alarm also put 105 false alarms into the live inbox (requests 744-849, withdrawn): a make in its worktree ran its alarms.py, which counted landed stages (their land state cleaned) as unqueued, 72 h back.

| Phase | What | Test |
|---|---|---|
| 1 | inbox.py queue_signed: a sign-off signed, or provisionally signed, by `inbox.py decide` or `inbox.py user` has its tip asked (the request's head, resolved in the repository) queued by `tools/land.py queue-signed BRANCH TIP ID`, started detached from the inbox's own checkout, its log in the inbox's queued/ID.log. No worktree is touched and no commit made: the queue entry carries the sign-off (`signoff: {request, by}`), and the train reads the queue alone. The session's own ask-wait COMMIT=1 and land still work: the land finds the branch queued in place. INBOX_QUEUE_ON_SIGN=0: as before. | inbox self_test_1018: queue-signed started on the tip asked, the worktree untouched; not for an open request, a question, or a tip not in the repository |
| 2 | land.py queue-signed: the checks of a land that need no worktree (the request signed for that stage and branch, the records' scope at the tip, the conflicts the train would meet, its own gate), then train.enqueue with the sign-off. A branch queued already or in main is left as it is; a refusal leaves it to the session. pace, carry and smooth hold on main after the land (Stage 776). | py_compile; the train's queue as before |
| 3 | alarms.py unqueued_alarms: a stage's newest sign-off over 30 min old (24 h at most), not queued since, not in the queue and not merged into main in the last four days is an alarm to its owner and the inbox. | alarms self-test |
| 4 | alarms.py: a checkout whose alarms.py or inbox.py is not main's (an unlanded branch, or one on older tools) writes its alarms to a scratch inbox and ledger of its own (inbox-scratch/BRANCH), never the live ones; main's tools, or a branch landing (LAND_LANDING=1), write there. | alarms self_test_1018 |
