# Stage 1641: a stacked stage is reviewed once

Tooling only. The first audit's own idea (2026-12-27; the Inbox's order, request 1778), its case: 1570 held 1559's work, and the same
blockers were paid for twice ($6.43 and $9.12, then $2.23 and $1.93).

`stands_on(sha, branch)` finds, in what a stage holds that is not on main, the newest commit of another stage with a review here.

- **It passed**: `make review` reads what this stage adds to that commit (main's changes left out, as in a re-review), and says so to the
  reviewer. The record keeps that commit as `on`.
- **It has not**: `make review` waits, and names it. `AGAIN=1` reads both together now, as before.
- **It was never reviewed** (an Opus stage's needs none): read with this one, as before.

**The lock is no looser.** A review with `on` counts only while the other stage's review of that very commit is itself one that counts
and a pass: gone, blocked, of this same stage, or not under this one, the signature is refused. Once that commit is on main it has been
through the lock itself, and its review is not asked again: a landed stage's re-reviews find nothing left to have read (25 of the 83 kept
on 2026-12-27), which would have refused the upper stage the moment the lower one landed.

A stage begun on another's reviewed commit no longer goes on from that review as if it were its own.

Test: `review_gate.py --self-test`, `stacked()`.
