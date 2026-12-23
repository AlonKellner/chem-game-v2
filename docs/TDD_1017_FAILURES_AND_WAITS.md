# TDD 1017: the ledger tells failures from waits, and how fast it closes them

Tooling only: no behaviour of the lab and no record moves.

## Why (the Inbox, 2026-12-23 18:03)

The ledger (Stage 849) said one number, 46 to 54 open, most of them branches waiting for another by plan. It hid that the
oldest real failures were 11 to 37 hours old: each acknowledgement put an entry off again, so an owner was asked again and
again and nobody weighed whether it should go to another, be split, or wait.

| Phase | What | Test |
|---|---|---|
| 1 | Two counts: failures, and waits (held in the queue, signed and idle, a passed train held, a branch left out once acknowledged) | `errors.py --self-test` |
| 2 | With the count: failures opened and closed in 6 hours, and the open ones' median age | the same |
| 3 | A failure 12 hours old is due to the Inbox with a proposal, whatever its owner last answered (`errors.py proposed KEY NOTE`, for 12 hours); a new one still goes to its owner first | the same |
| 4 | What holds the most landings first: the branches the queue holds for its stage, or as said (`errors.py holds KEY N`) | the same |

At its first run: 32 failures (median age 2.1 h), 22 waits, 61 failures opened and 55 closed in 6 hours.
