# TDD 617: the user reads the inbox alone, and a session with no work tells it (Stage 617)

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

The same day, signing the stage off, the user added: "make sure that sessions know that they should generally not
approach me directly and assume I'll read their messages, but approach you and let you relay things to me or make
decisions on your own. You can make the decision to point me back to the specific sessions to interact with them, but
by default I will no longer read sessions except for the Inbox session (you)."

That broke one hand-off of Stage 609. When a question was the user's, `make ask-wait` exited 4, and the session asked
the user in its own window. The user no longer reads that window.

## 2. What changed

- **The user reads the inbox alone** (CLAUDE.md; the charter's "The user reads you alone"). A session writes nothing
  in its own window for the user to act on. Everything goes to the inbox: `make ask` for sign-offs and questions,
  SendMessage for anything else. The inbox decides, or brings it to the user with its recommendation, or points the
  user to the session where a conversation there is theirs to have.
- **`tools/inbox.py`.** A question the inbox brings to the user is waited for like a sign-off. The wait no longer
  exits 4. It says "brought to the user by the inbox: do not ask the user yourself", and ends when the inbox records
  the user's answer (`make inbox-user ID=n VERDICT=answered NOTE='their words'`).

- **CLAUDE.md.** When a session has no active work, it asks the inbox and waits. No active work means nothing claimed
  and building: it is only waiting on the train, or its track has ended. It asks with `make ask KIND=question
  SUMMARY='no active work: ...' QUESTION='next? <proposal>'`. It starts no new work of its own after a track ends.
- **`docs/INBOX_SESSION.md`, "Sessions with no active work".** The inbox answers one of three ways:
  - the next work: an approved track's next item, an unowned issue, or a fix forward the session knows;
  - stop: the inbox tells the user which sessions can be closed;
  - escalate: a new track, an unapproved direction, or a session the user may want kept.
- **The running sessions** were told the same day by message.

Stage 609's question kind carries the "no active work" question.

## 3. What was checked

- `inbox.py --self-test` (ctest `inbox_self_test`): a question brought to the user is still waited for (3 at the limit,
  "do not ask the user yourself"); the user's answer recorded through the inbox ends it (0).
- The commit gate.

## 4. Phases

| Phase | What | State |
|---|---|---|
| 617.1 | CLAUDE.md's rule, the charter's section, the sessions told | done |
| 617.2 | the user reads the inbox alone: CLAUDE.md, the charter, `inbox.py`'s wait on a question brought to the user | done |
