# TDD 629: each session's status, one line, all of them in one table (Stage 629)

**In short:** a session says what it does and what it waits on in one line:

`make status DOING='...' WAITING='...' WHO=<its name>`

The line is that worktree's, stamped with the time. `make sessions-status` shows every session's line from the last
day (`ALL=1` shows older ones too). Next to each line it shows:
- its branch's train state (queued, on its way, landed, out);
- the inbox requests its branch still has open;
- how long ago it was said, marked STALE past 2 h.

CLAUDE.md gains the rule beside Stage 617's: keep your status line whenever what you do or wait on changes. No
behaviour of the lab changes, and no record does.

This is item 3 of the dev-cycle backlog the user approved through the Inbox (2026-12-20).

## 1. Why

The user reads the Inbox session alone (Stage 617). To know what ten sessions are doing, the Inbox has had to message
each and wait, or read the train log, the queue and the inbox's requests and put them together. A session waiting on
something that will never come (a run lost, a question not asked) looked the same as one working. Stage 617 asked each
session to say what it waits on, but only in its own session, which no one reads.

## 2. What it does

`tools/status.py`, kept in the inbox's folder (`~/Library/Caches/chem-game-v2/inbox/status/`, one JSON file a worktree):
- **`set`** (`make status`): this worktree's line, with its branch and stage (from git), what it does, what it waits
  on, the session's name (kept once said) and the time.
- **`show`** (`make sessions-status`): the lines, newest first. Each one is shown with its branch's train state
  (`land.load_state`) and its open or escalated inbox requests (`inbox.requests`). Lines older than a day are left out
  unless `ALL=1`.
- **`clear`** (`make status-clear`): this worktree's line taken away.

A line is a worktree's, because a session works in one at a time. When it moves on to a new stage's worktree, that
line is the one that holds; the old one goes stale and drops off after a day.

## 3. What was checked

- `status.py --self-test`:
  - a line set in a stage's worktree has its branch, stage and name;
  - set again, the worktree still has one line and the name is kept;
  - shown with its train state and open requests, and no "waiting on" when none was said;
  - marked STALE past 2 h;
  - left out past a day, unless `--all`;
  - cleared, then nothing to clear.
- Live: `make status ... WHO=Dev` here, then `make sessions-status` showed the line.

## 4. Phases

| Phase | What | State |
|---|---|---|
| 629.1 | `make status`, `make sessions-status`, `make status-clear`; the CLAUDE.md rule | done |
