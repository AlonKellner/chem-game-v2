# TDD 1661: the signing session is named "Judge"

Tooling only: no behaviour of the lab, no limit and no record moves. The session that answers `make ask` was named "Inbox"; since the
user's split of 2026-12-27 another session, "Front", talks with them, and this one is to be called "Judge". "The inbox" stays the name of
the queue: `make inbox`, `make ask`, its folder, and every record already written (`by the Inbox`) are as they were.

| What | Test |
|---|---|
| `tools/session_hooks.py`, `tools/stuck.py` `SKIP`: both names, so neither the hooks nor the list of stuck sessions takes hold of it, before the switch or after | each one's `--self-test`, by both names |
| `tools/errors.py` `JUDGE`: open alarms and requests are "Judge"'s, what it says to do names the Judge, and a row kept under "Inbox" reads as the same session's | `errors.py --self-test` |
| `tools/usage.py`'s self-test, `docs/SESSIONS.md`, `docs/INBOX_SESSION.md`, `docs/WORKFLOW.md` | |

**Not here**: `CLAUDE.md`'s one word (SendMessage to "Inbox") is the user's to change. The name before can go from the tools once the session
has switched.
