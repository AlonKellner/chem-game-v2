# Stage 817: a repeated alarm is answered whenever the inbox looks at it

The Inbox, 2026-12-22: a follow-up to Stage 750. Tooling only: no behaviour of the lab and no record moves.

## Why

Stage 750 answers an alarm asked again by older tools (an open "ALARM:" question whose words match one answered in
the last 24 h) as the earlier one was. It ran only in `inbox.py list` (`make inbox`). The SM1 alarm of Stage 591 (main
0931013f8, smooth run 50955871664, 13 rows) still reached the inbox three times, as requests 392, 399 and 402, each
answered by hand in 15 to 50 seconds. Their words are the same (`alarm_words` equal on all three), so the match was not
the fault. The inbox is told of a new request and goes straight to `show` and `decide`, with no `list` in between, so
750's check never ran before it decided. The asking worktree (stage-591, at aa362325b) holds tools from before 750, so
its own `ask` could not check either.

## What

`tools/inbox.py`:

- `alarms_again(..., only=N)`: that request alone.
- `ask`: a question these tools put is checked as it is put, and answered at once where it repeats an answered alarm.
- `show`: checked before it is shown ("answered as N was: nothing to decide").
- `decide`: checked before the verdict. One answered so is left as it is, and the inbox's verdict is not taken.
- `list`: every open alarm, as 750 does.

## Checks

`inbox.py --self-test` (ctest `inbox_self_test`):

- a repeat asked by these tools is answered as it is put, with the earlier answer's words;
- one whose earlier answer is over a day old stays open;
- `only` touches that request alone;
- an older tool's repeat, left open, is answered by `alarms_again(only=)` (show, decide) and by the list's run, as the
  newest answer.

## Phases

| Phase | What | State |
|---|---|---|
| 1 | `only`; ask, show, decide | done |
| 2 | Self-test, docs | done |
| 3 | Sign-off (the inbox), land PRIORITY=1 | |
