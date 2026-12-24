# TDD 1243: the ledger says when nobody looks at the requests

On 2026-12-24 at 18:22 eight requests stood open at the Inbox, the oldest from 17:54, and it had decided nothing since 17:48: it was
idle, and the loop that wakes it was not running. Each of those stages was ready and could not land, and no tool said so: the ledger
knew an alarm unanswered and a stage signed and idle, not a request nobody had looked at. It was found by hand.

`make errors` has a kind for it, `asks_open`: requests with the status `open` for `ASKS_OPEN_S` (20 min; the Inbox decides within
a few where it is awake). One row for them all, the Inbox's, with the oldest's age and each one's stage. One escalated to the user is
looked at, and waits for a person: it is none.

Self-test: `tools/errors.py --self-test`.
