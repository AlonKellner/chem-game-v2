# TDD 614: no missed hand-offs with the inbox (Stage 614)

**In short:** a sign-off from the inbox means "land now", and a session that tells the user it is waiting says on what.
No behaviour of the lab changes, and no record does.

T-DEV; the user's request, 2026-12-20: "I want you to make sure this kind of miscommunication doesn't happen anymore."

## 1. What was found

The user saw Torch's session (Stage 613) "still waiting" for the inbox, though the inbox had answered both of its
requests within minutes:
- question 14, answered at 10:59;
- sign-off 15, signed at 11:09.

Both sides were asked, and their transcripts read:
- **The inbox's part.** Its signed verdict ended "Land after 608, once CI's lab gate on 2267226dc passes". That was a
  precondition. Torch held `make land` back until that run passed. `make land` already does that wait itself ("its own
  gate runs: the conductor holds it until it passes"), so the condition only added a wait by hand.
- **The session's part.** Torch told the user it was "waiting on CI's lab run". After Stage 609 sent every question
  through the inbox, "waiting" read as waiting on the inbox.

## 2. What changed

- **`docs/INBOX_SESSION.md`, judging rule 7: signed means land now.** A signed verdict carries no precondition. If
  something must happen first, the inbox leaves the request open, or rejects it with what to do.
- **`tools/inbox.py`'s wait.** On a signed request it says: commit the sign-off, then `make land` at once, in the
  background; the land waits for the branch's own gate, so wait for nothing else first.
- **CLAUDE.md.** Once `make ask-wait` says signed, commit and `make land` at once. Whenever a session tells the user it
  is waiting, it names on what: the inbox's request N, a run's URL, or the user's answer to a question the inbox gave
  them. Never "waiting" alone.

## 3. What was checked

- `inbox.py --self-test` (ctest `inbox_self_test`): the signed wait's text says land at once and to wait for nothing
  else.
- The commit gate.

## 4. Phases

| Phase | What | State |
|---|---|---|
| 614.1 | the charter's rule 7, the wait's text, CLAUDE.md's waiting rule | done |
