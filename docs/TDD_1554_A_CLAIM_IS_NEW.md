# Stage 1554: a claim of a new topic is a new number

Tooling; no behaviour, no record, no limit moves. Asked by the Inbox, from Torch's report (2026-12-26).

## What happened

Torch claimed a follow-up of Stage 1429 inside 1429's own worktree and took the number to be 1545, which was the Inbox's and had landed.
Two faults, both read from the tool and Torch's command:

- **The same number again.** In a `stage-N` worktree a claim without `N=` asks for N (Stage 453), and one's own claim of N stands (nothing
  written). So a claim of another topic there gave 1429 back, as if it were new.
- **The news came first.** `make` prints its banners before the goal. The command joined both streams and kept the first "Stage N", which was a
  land's.

## The change

- `claim` (`tools/peers.py`): where N is claimed already by the caller, a claim of another topic gets the next free number. The same topic,
  or none, is still N's own claim. The refusals are as they were: N landed, or claimed by another.
- `make claim` alone runs without the banners (`Makefile`); every other goal, and a claim given with other goals, prints them as before.

## Tests

`peers.py --self-test` (ctest `peers_self_test`): in a worktree whose number is claimed, the same topic and no topic give it again, and two new
topics give two new numbers, one after the other. With the old rule it fails. The banners: `make claim` read by hand, with a land's news due.
