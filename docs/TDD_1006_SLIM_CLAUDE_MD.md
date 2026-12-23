# Stage 1006: a slimmer CLAUDE.md; the session rules in docs/SESSIONS.md

The inbox, 2026-12-23 (the bottleneck work, P4): CLAUDE.md is read on every request of every session. It was 14.3 KB,
about 3.6k tokens; half of it was the Stage Workflow and the long Testing rules, with the user's words and dates.

## What

- `CLAUDE.md` is 8.3 KB, 42 % less, about 1.5k tokens a request. It keeps the stack, the architecture, the commands, the
  code style and the references whole. Each long rule becomes one line, pointing to `docs/SESSIONS.md`.
- `docs/SESSIONS.md` holds the long rules verbatim:
  - the Stage Workflow and the Testing rules on runs, Godot and GitHub;
  - the target (landings per usage week, Stage 1009).
  It is read before a session's first stage, and whenever a rule's line in CLAUDE.md is not enough.
- **Checked word for word:** each of the 70 lines taken out of CLAUDE.md is in `docs/SESSIONS.md` as it was.

The user approved it (question 713, 2026-12-23) and made the change to CLAUDE.md themselves.

Docs only: no behaviour of the lab and no record moves.

## Phases

| Phase | What | State |
|---|---|---|
| 1 | docs/SESSIONS.md; the slim text proposed | done |
| 2 | CLAUDE.md replaced (the user), sign-off, land PRIORITY=1 | |
