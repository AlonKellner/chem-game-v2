# TDD 767: a branch queued two hours rides the priority trains

Tooling only: no behaviour of the lab and no record moves.

## Why

A lane carries the highest priority queued in a train of their own (Stage 371). On 12-22 many tooling stages were queued
at priority 1. Year1's 707 was queued at 10:40, and its own gate passed. It rode three stacked trains, each of which fell
when the train below it did not land as gated. Its own train a7ad82f4b passed CI at 15:11, but main had moved under it,
by a land that reaches evaluate_scorer, so it was made again. From then on, the tooling lane made priority-1 trains only.
707 was listed in the lane's round but carried by none, so the second tooling lane could not take it either. The inbox
took it for a dropped branch.

| Phase | What | Test |
|---|---|---|
| 1 | `priority_of`: a branch queued longer than `LAND_AGE_P1_H` (2 h) counts as priority 1, so it rides the priority trains. A higher priority stays higher. `LAND_AGE_P1_H=0`: never | `train --self-test`: three hours: 1; ten minutes: 0; priority 2 stays 2; `lane` takes the old one with the priority one, not the new one |
