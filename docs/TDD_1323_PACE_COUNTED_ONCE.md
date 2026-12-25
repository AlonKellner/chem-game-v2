# TDD 1323: a branch's pace counted once

Tooling only: no behaviour of the lab, no record and no limit moves.

Since 2026-12-25 00:17 UTC a branch's gate counts its short experiments' instructions on GitHub's ARM runner (Stages 1118, 1272). From
then to 05:14 pace holds still took 1,060 of the Mac's 2,641 used slot-minutes, main's own 152 of them. The lands made 31 full holds, 551
slot-minutes, and none refused a branch; much of the rest was sessions' own, many for their asks.

- **The ask** (`tools/ask_complete.py`, Stage 1001) wanted `make pace-hold` because CI counted nothing. It does now.
- **The land** took ARM's word only where the gate of that very tip had ended. Often the land began minutes after the gate was asked, or
  main had been merged in since, and the conductor asked a new gate later: the Mac counted, and the gate counted too.

## The rule: q-Gate-1317b, the inbox's change to Stage 1001's rule (2026-12-25)

1. The ask takes the Mac's hold, or a passed ARM pace job of the gate of the exact commit asked, if that job counted every experiment
   `make pace-hold` would. The request says which held it: the Mac, or ARM with its run's number.
2. An experiment whose count, turned into the Mac's, is within 2 % of its ceiling, over or under, is held on the Mac (`make pace-hold
   ONLY='...'`). 2 % (`check_pace.NEAR`) stands over the ratios' error on tips they were not made from (1.27 %, 95 in 100, Stage 1317).
3. The land leaves the count to the branch's gate where that gate runs and its pace job has not ended, or where no gate judges the tip,
   other stages are queued and the variable `CI_PACE_ARM` is 1: the conductor then asks the gate and boards the stage once it passed. A
   stage alone in the queue with no gate, or one whose pace job failed or did not run, is held on the Mac as before.
4. Until 2027-01-02 the first three stages a day whose ask ARM would carry are held on the Mac too. Where the Mac refuses what ARM
   passed, no ask takes ARM's word until it is explained (`ask_complete.py understood WHY`). Main's own slowdown, which ARM lets through
   beside main and `make pace-hold` does not, is no such case, and neither is a close count (2). `ask_complete.py both` lists them all.

## What can still pass

Two ways lead past a branch's pace, both held on main after the land as before: a stage left alone in the queue after its land, which may
board with no gate of its own (Stage 845), and one whose gate gives no verdict in 90 minutes. A dearer branch is refused by its gate, some
20 to 60 minutes later than the Mac would have.

| Phase | What | Test |
|---|---|---|
| 1 | `check_pace.py`: a hold on ARM says what it counted, what is close and what is main's own (`near_ceiling`) | `check_pace.py --self-test` |
| 2 | `land.py`: `arm_job`'s states, `arm_counts`, `gate_will_count` | `land.py self-test` (self_test_1023) |
| 3 | `ask_complete.py`: `arm_held`, `pace_lacks`, the week's sample; `inbox.py` says who held it | `ask_complete.py --self-test` |
