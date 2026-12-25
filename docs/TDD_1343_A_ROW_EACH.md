# TDD 1343: each request not looked at has a row of its own

Tooling only: the error ledger. No behaviour of the lab, no test limit and no record moves.

On 2026-12-25 at 07:45 the ledger said that request 1329 (Stage 779) had not been looked at. Watch noted the row as
waiting for a look at the screen. Requests 1165 (Stage 1207) and 1212 (Stage 1225) joined it after: Stage 1243 made one
row for them all, so the note hid them too, and three stages waited until 08:13 for one word. All three had been asked
again under the ids they had, which the Inbox's own wake did not count.

`tools/errors.py`, `of_inbox`: a row a request, its key the request's id and when it was asked. A note on one hides no
other, and one asked again later is a new row. It says when a request was asked again under its id.

Self-test: `tools/errors.py --self-test`, which fails with one row for all.
