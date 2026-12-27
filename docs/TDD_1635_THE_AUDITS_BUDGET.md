# Stage 1635: the audit's budget is its own word

Tooling only; it goes on from `docs/TDD_1632_REVIEW_AUDIT.md`. The Inbox, signing Stage 1632 (request 1776): "$15 a day for the first three
audits, so it can look at four to six stages and set a baseline. After that Fable sets its own budget in its decisions, up to about 2 % of
a week, and I apply it."

- `budget(before)`: $15 while fewer than three audits have decided anything; then `budget_usd` of the last one's answer, held between $5 and
  2 % of a week's use over seven days ($15.43 at $54 a %). A failed audit does not count as one of the three.
- One audit runs at a time (`reviews/audit.lock`): a run is noted only as it ends, so an hourly call would have begun another beside it.

Test: `review_audit.py --self-test`: the first three, each bound, an answer without the field; a second run while one holds the lock.
