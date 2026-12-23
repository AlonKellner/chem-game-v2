# TDD 1003: a stage held behind a base nobody queued, told to the base's owner and the inbox

Tooling only: no behaviour of the lab and no record moves.

## Why (Flow's measure of 2026-12-23; the inbox's A on q708)

At 17:27 UTC six signed stages were queued 4 to 23 h behind bases nobody had queued: 701 (on 675), and 880, 939, 951, 924 and 946 (on 827). The conductor said each hold in its log and the branch's state. No one read them: the queue's banner shows them only in the held branch's own worktree. And train_held_at was set anew at each conductor's restart, so even a clock on it never ran past an hour.

| Phase | What | Test |
|---|---|---|
| 1 | alarms.held_alarms: a queued branch held past ALARM_HELD_H (1 h) behind a base "not queued" is an alarm. The base's owners come first, then the branch; it is asked of the inbox once and again after ALARM_AGAIN_H (24 h), as the out-of-queue alarm is. | alarms self-test: held 5 h behind an unqueued base: told, the base's owner first; waiting for a queued base, held under the hour, or not queued itself: not |
| 2 | train.held_since: a hold said again for the same reason keeps its first time, so a restart does not reset the alarm's clock. | train self_test_1003 |
