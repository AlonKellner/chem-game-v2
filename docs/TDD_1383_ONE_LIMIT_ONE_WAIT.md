# TDD 1383: one limit of GitHub's is one wait

Tooling only. No behaviour of the lab, no test limit and no record moves.

On 2026-12-25 at 11:47:03 GitHub refused a question (its rate limit). Every session then waits, a minute at first, twice as
long each time it is refused again, 15 minutes at most (Stage 626). The conductor alone asks on in a wait, and it met the
same limit five times more by 11:48:16. Each time doubled the wait: it stood at 15 minutes, to 12:03, though at 11:51 GitHub
had 4,216 of the hour's 5,000 questions left. In that time a session read old answers or none.

`tools/ci.py`, `gh`:
- refused again while a wait stands: the same limit. Its step stays, counted from there. Refused once the wait is over: the
  step doubles, as before.
- an answer while a wait stands: GitHub answers again, so at most the first wait (a minute) is left. The step is kept, so a
  refusal soon after doubles it.

How often a session may ask (60 questions a minute, `CI_READS_SOFT`) is as it was, and so is the longest wait.

Who asked in the hour before (`ci_reads/reads.jsonl`): remote.py 1,979 of some 3,100, remote_hold.py 446, errors.py 293, the
conductor 304. remote.py's waits are the first place to save, if the limit is met again.

Beside it, a fault that cost two sessions their asks the same day: a text with a line break given to make (`make ask
QUESTION='...'`) ended the command there, and the shell's message, a quote not closed, was read as the apostrophe's fault.
The Makefile's `text` now hands line breaks on, from the environment, in any `sh`.

Tests: `ci_self_test` and `inbox_self_test` (Stage 1383's lines); each fails without its mend.
