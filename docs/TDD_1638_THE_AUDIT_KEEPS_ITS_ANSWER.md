# Stage 1638: the audit keeps a finished answer

Tooling only; it goes on from `docs/TDD_1632_REVIEW_AUDIT.md`. What the first audit (2026-12-27, request 1778) showed:

- **A finished answer was thrown away.** The day's decision was given and accepted, and the run then ended on its dollars, which reads as
  no answer. `accepted()` takes it from the run's own record: only an answer to the last message, that the run's own check accepted, by the
  auditor's model, with every field; only where the run ended on its dollars.
- **A resumed run's dollars were counted twice.** `claude -p --resume` reports, and limits, the whole session's dollars. So each stage
  looked at was charged its blind turn twice (the audit cost $11.41, not the $16.51 it said), Stage 1293's comparison was stopped as it
  began, and the decision was left $3. The dollars before are now taken out of the cost and added to the limit.
- **It decided about a file it had not read.** `routing.json` and `required.json`, as on main, are now in the decision's message.
- The decision has $5 at least and is told its dollars. A comparison that fails keeps what was seen blind.

Test: `review_audit.py --self-test`; `stopped()` puts a stand-in for `claude` on the path that keeps a record and stops as it does.
