# TDD 728: an alarm asked once, main's runs alone

Tooling only: no behaviour of the lab and no record moves. The inbox's order (2026-12-22, requests 200, 209, 231, 234
and 235), moved from Dev's queue to Flow's.

## Why

- **The same SM1 alarm went to the Inbox four times in five hours** (requests 200, 209, 231, 235: main at 0931013f8,
  smooth run 50955871664), every one answered. Every make on the machine runs its worktree's own `tools/alarms.py`: a
  worktree on tools older than Stage 657 has no SM1 alarms, so its check rewrote `alarms.json` without them; the next
  check on newer tools found the alarm unheld and asked it again. Each repeat woke the Inbox.
- **Request 234 was a false alarm**: `carry_record` "failing on main" came from run 50845144293, a `make remote-check`
  of stage-662's branch while the branch stood at main's 433820b9f. Main's own verification passes it.

## What

| Phase | What | Test |
|---|---|---|
| 1 | `alarms_asked.json` beside `alarms.json`: every alarm put to the Inbox, by key, a week kept; older tools never rewrite it. A check takes an alarm asked there within `ALARM_AGAIN_H` as held | `alarms.py --self-test`: `alarms.json` emptied, nothing asked again |
| 2 | An alarm asked by tools that keep no such file is found among the inbox's requests by its words, its hours and lands since taken out (`same_alarm`) | the same, the asked file removed: found by words; a day on, asked again |
| 3 | Main's known failures raise alarms from `main.yml` and `verify-main.yml` alone (`MAIN_WORKFLOWS`): a remote run's failure still lets a train past it (Stage 667), and asks no one | a `remote.yml` entry gives no alarm |
