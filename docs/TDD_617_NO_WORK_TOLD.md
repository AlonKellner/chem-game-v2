# TDD 617: a session with no work tells the inbox (Stage 617)

**In short:** a session with no active work tells the inbox and waits. The inbox gives it work, tells it to stop, or
brings the choice to the user. No behaviour of the lab changes, and no record does.

T-DEV; the user's request, 2026-12-20.

## 1. What was found

The user asked: "Are there any idle sessions with nothing to do?"

Answering it took reading every session's transcript. `ListAgents` shows a session as idle both when it has nothing to
do and when it waits on a run it started itself. On 2026-12-20, five sessions showed idle:
- Torch and Dev had nothing to do. Their stages were only waiting on the train.
- Ray, FPS and Smell were each waiting on their own background run.

A session with nothing to do either sat unused, or started work nobody had asked for. The user, 2026-12-20: "Make sure
that sessions also inform you when they have no active work, then you can decide whether they should do something or
be closed." And: "you can escalate any of the decisions to me if you think it's appropriate."

## 2. What changed

- **CLAUDE.md.** When a session has no active work, it asks the inbox and waits. No active work means nothing claimed
  and building: it is only waiting on the train, or its track has ended. It asks with `make ask KIND=question
  SUMMARY='no active work: ...' QUESTION='next? <proposal>'`. It starts no new work of its own after a track ends.
- **`docs/INBOX_SESSION.md`, "Sessions with no active work".** The inbox answers one of three ways:
  - the next work: an approved track's next item, an unowned issue, or a fix forward the session knows;
  - stop: the inbox tells the user which sessions can be closed;
  - escalate: a new track, an unapproved direction, or a session the user may want kept.
- **The running sessions** were told the same day by message.

No new tooling: Stage 609's question kind carries it.

## 3. What was checked

- The commit gate. Documents only: the inbox's tooling is unchanged.

## 4. Phases

| Phase | What | State |
|---|---|---|
| 617.1 | CLAUDE.md's rule, the charter's section, the sessions told | done |
