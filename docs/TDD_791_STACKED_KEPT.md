# TDD 791: a stacked train keeps its own verdict when the train below passes but does not land

Tooling only: no behaviour of the lab and no record moves.

## Why

From 14:00 to 18:30 on 2026-12-22, seven stacked trains were dropped and their CI runs cancelled. In each case the
train below had passed CI but did not land as made: main had moved and its verdict did not carry over, so it was made
again. Each dropped train's branches then waited for a new train and a new full gate.

| Phase | What | Test |
|---|---|---|
| 1 | Where the train below passed CI and did not land, the stacked train's own gate is waited for. Then it is settled over main as any train is (`settle` with the train below as its base): it lands where `carried_over` holds, with what the train below changed counted as main's move, else its branches are made again. Its own failure drops it as before; a train below that failed drops it as before. `LAND_STACK_KEEP=0`: dropped, as before. | the stacked-train cases of `train --self-test`: (ok, did not land, kept): the stacked train settled on its own and landed, its run not cancelled; the earlier cases with `STACK_KEEP=0` |
