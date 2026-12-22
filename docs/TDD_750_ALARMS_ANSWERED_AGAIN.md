# TDD 750: an alarm asked again is answered as it was

Tooling only: no behaviour of the lab and no record moves. A follow-up to Stage 728.

## Why

Each make checks the alarms with its own worktree's `tools/alarms.py`. 88 worktrees still run tools older than Stage 728.
One from before Stage 657 drops an SM1 alarm from `alarms.json`. One from 657 to 727 then finds it missing and asks it
again. 728's guard, which looks for the request already asked, lives only in the new tools. SM1's 13 rows of 591 were
asked at 11:56, 12:09 and 12:31 (requests 261, 270, 274), and each cost the inbox a turn.

## What

| Phase | What | Test |
|---|---|---|
| 1 | `inbox.py alarms_again`, run by `make inbox` (`list`) before it lists: an open "ALARM:" question whose words (hours and lands taken out, as `alarms.same_alarm`) match one the inbox answered in the last 24 hours is answered at once with that answer, saying so | `inbox.py --self-test`: the same alarm answered, another left open, one answered over a day ago left open |

The fix sits in what the inbox runs (its own worktree, on main), so it holds whatever tools the asking worktree has.
