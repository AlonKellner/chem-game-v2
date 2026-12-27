# Stage 1639: no review too early

Tooling only. The first audit's decision (2026-12-27; the Inbox's order, request 1778), its numbers: 6 of 23 blocks were red tests or
results not run ($8.60), and a branch took 4 rounds on average.

`make review` refuses, and spends nothing, where

- **no gate has passed on what would be reviewed.** It looks as `make ask` does (`ask_gate.look`, Stage 1627): on the very commit, or on an
  earlier one where all that follows is main merged cleanly, documents or generated files. The decision said "the exact sha"; that would
  ask for a second gate after every document commit. `WITHOUT_GATE='why'` goes past it; the reason is kept in `runs.jsonl` for the audit.
- **a blocker or major of the last review has no answer** in `reviews/answers/<sha>.json`. The refusal makes the file, so only `answer`
  (`mended`, `refuted`, or `left` for a major) and `how` are to be written. The next review is shown the answers as the author's word.

It does not touch what a signature needs: the sign-off's own lock is as it was.

Test: `review_gate.py --self-test`, `not_yet()`.
