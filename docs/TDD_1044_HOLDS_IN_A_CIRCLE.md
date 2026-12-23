# TDD 1044: branches that hold each other in the queue are an alarm

Tooling only: no behaviour of the lab and no record moves.

## Why (the Inbox, 2026-12-23 19:23)

Stage 827, its gate passed and at priority 1, was queued behind 880, with which its new tip conflicted; 880 was made on 827
and so held until 827 landed. Two trains left without them and nothing said why: it was found by reading `queue.json`.
Stage 1043 ends that one circle. The next may come of other holds.

| Phase | What | Test |
|---|---|---|
| 1 | `errors.hold_cycles`: every hold between queued branches is an arrow (behind one it conflicts with; made on one; queued with its top), read from what the conductor holds by; a circle of any length is an error, `hold_cycle` | `errors.py --self-test`: 827 and 880 as they stood; three deep by both kinds; two circles apart; a row, a broken circle: none |
| 2 | Branches queued to board together (Stage 1038) count as one, so a hold inside such a stack is no circle; one that goes out of it and back is | the same |
| 3 | It is due at once to the owner and the Inbox, and `tools/alarms.py` puts it to the Inbox by itself at the next `make` | the same; `alarms.py --self-test` |

Run on the real queue of 19:27 with 880 put back at its old tip, it names 827 and 880 and why, in 1.7 s.

Left out: a passed train held for another lane's (Stage 892). Those are trains, not branches; the ledger's `land_held` says
one after 20 minutes.
