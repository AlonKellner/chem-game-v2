# TDD 1767: a pass ends the rounds (audit 2026-12-30, decisions 1 and 2)

Tooling only: no behaviour of the lab, no digest and no golden moves. The Judge's order, 2026-12-30 (request 2043), on Fable's daily audit: in 72 h 183 of
277 review runs passed, over four a branch where one is needed, since each mend of a passed review's majors bought another review.

## What is built

| Phase | What | Test (`review_gate.py --self-test`, `pass_ends`) |
|---|---|---|
| 1 | `make review` refuses a third read after two passes in a row on a stage, nothing spent: "passed twice: make ask". `WHY='...'` (20 letters) buys one, kept in `runs.jsonl` as `after_pass` | refused after two; refused with a short why and with `AGAIN=1`; bought with a why, which is kept; a why nobody needed is not kept |
| 2 | A block starts the count again. A read of the lightest route or of documents alone is made all the same, counts for nothing and ends no row. Another stage's reads are not counted; the same stage's under another branch name are | the same |
| 3 | The read of a final version (Stage 1734) is bought once: after its pass a second is refused in the same way; after its block it is made. Its pass counts as one of the two | the same |
| 4 | A pass says what is next: after the first, one commit for the majors that a player can meet, that lose data or that weaken a test; after the second, `make ask` | the same |
| 5 | A major answered 'left' on a pass, and one of the last read not answered, goes to `inbox/left_majors.tsv` (branch, file, line, text, why, commit), once, and is named in the request (`!! major left`) | the same |
| 6 | `make review-long`: each open branch past 8 reviews or 24 h since its first. Not told: a stage on main, one with no branch on origin, one not reviewed for 48 h | the same |
| 7 | `docs/SESSIONS.md` step 5 has the rule | read |

`inbox/sessions_plan.py`, which is not in the repository, prints phase 6's lines once this is on main.

## What stays as it was

The two locks ask what they asked: every landed commit has a review that passes, by the user's rule, and a science stage has Fable's pass of its final version ("Fable: C.").
`required.json` is not touched. So what is committed after the second pass cannot land unread. The refusal names the commit that passed and the two ways on: ask from a branch at
that commit and leave the rest to a stage of its own, or give the `WHY`. A mend that the Judge asks for at the sign-off, a train's failure or a merge by hand needs the `WHY`.

The audit would have a mend of the final's majors read by Opus alone. The user's rule wants Fable's read of what lands, so such a mend needs the `WHY` for both reads;
this was not changed here.

## A pace row, by the Judge's word (2026-12-31)

Main's daily hold found gravimetric's step 14 over its limit: 1.960 G instructions, the limit 1.956 G (1.25 of its record). It is narrowed to Stage 1752, which added about
0.3 %: the holds before it read 1.952 to 1.955 G. No record is raised. `data/pace.json` has it as owed, by Watch, mended by 2027-01-05, up to 1.964 G; dearer than that still fails
(tried on `check_pace.held`: 1.960 and 1.9639 G are owed, 1.966 G is a miss). `make pace-hold` does not play this experiment; the daily hold does.

## The rule on six stages that have landed

Each stage's reads replayed in their order, with main as it was before its land:

| Stage | Reads | Refused by the rule | Their cost | Blocks among those |
|---|---|---|---|---|
| 1722 | 14 | 8 | $7.27 | 1 |
| 1745 | 11 | 2 | $2.96 | 1 |
| 1749 | 15 | 5 | $4.98 | 1 |
| 1753 | 28 | 22 | $31.24 | 0 |
| 1758 | 12 | 4 | $5.31 | 1 |
| 1763 | 3 | 0 | $0 | 0 |

41 of 83 reads, $51.76. It counts reads alone: with the rule its authors would have worked otherwise, so it is no forecast.

**What it may cost.** Four of the 41 found a blocker. By the lines they name: 1722's was written after the second pass, which the rule keeps from landing. 1749's was the specification
left behind the code. 1758's was a test that would fail. 1745's was a hidden slider still reached by Tab, in lines already there at the second pass, so it may have been missed twice and
would then have landed. Whether later commits brought those three faults was not looked into.
