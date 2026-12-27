# TDD 1675: a review kept is read-only

Tooling only: no behaviour of the lab, no test limit and no record moves.

On 2026-12-27 at 20:40 the author of Stage 1644 wrote the answers to its review into the review's own record
(`reviews/<sha>.json`), not into `reviews/answers/<sha>.json`. The record's digest no longer matched, and `make review-show`
called it corrupted. The digest did its work, but only when somebody next read the file. With the two added keys taken out,
the digest matched: the reviewer's words had not changed. The other 145 records were whole.

| The mend | Where |
|---|---|
| A review's record is saved with no write permission: a script that opens it to write stops with an error there and then. A second review of the same commit still takes its place (the file is replaced, not written into) | `review_gate.py`, `save` |
| `make schema` builds `chem_tool`, which writes the files, and not all of `core`: Stage 1663's author twice lost a build of some 8 minutes to its time limit for it | `Makefile`, `schema` |

It guards against a mistake, not against intent: an owner can give the permission back, and the digest is still what tells.
Records saved before this stage keep their permissions.

Tests: `tools/review_gate_test.py` ("Stage 1675") reads the saved record's permissions.
