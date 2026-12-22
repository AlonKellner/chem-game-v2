# TDD 730: make sessions-stuck

Tooling only: no behaviour of the lab and no record moves. Flow's bottleneck list, item 5 (the Inbox's yes, 2026-12-22).

## Why

In the 36 hours to 2026-12-22 11:00, about 37 of the sessions' 260 waiting hours were sessions idle with nothing to wait
for: Sep sat 330 minutes after its walks had finished until the Inbox nudged it; Torch lost 142 minutes when a watch on
a runner's fetch did not wake it. No one sees a session that has stopped: its status line still says what it waited on.

## What

| Phase | What | Test |
|---|---|---|
| 1 | `tools/stuck.py`: each background session's state (`~/.claude/jobs/*/state.json`: tempo, tasks in flight, wake); an idle one with nothing in flight and no wake is stuck | `stuck.py --self-test`: Sep's case |
| 2 | Its status line's WAITING read for what it names (inbox requests, remote runs `run/<branch>/<sha>`, GitHub runs by id, its branch's land); all of it ended over `STUCK_GRACE_S` (600) ago and after the session's last move: stuck, with what ended when and its next wake | Torch's case; one still open, one seen, one too recent: not stuck |
| 3 | `make sessions-stuck` (`--json`), for the Inbox to run and wake the sessions it names | run live: none at 11:15 |
