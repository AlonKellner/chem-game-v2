# TDD 1217: a train that rode stacked is guarded as any

A train made again because main moved has its set kept as its lane's next train (Stage 887) and guarded: no other lane lands over
its files before it (Stage 892). A stacked train, made on the tip of its lane's train before that one landed, was left out of both.

But a stacked train is settled only after the one below it has landed. From then on nothing is under it: it is its lane's train.

On 2026-12-24 the stacked 3da9a489f (692, 1182) passed CI and was voided by 780 at 15:14. It was made again unguarded, about a
hundred records and 40 minutes. At 16:14 the other lane landed seven stages over `sim.cpp` and `sim.hpp`, and it was voided again
18 minutes into its gate: an hour lost, with 693, 701, 703 and 712 waiting behind it.

**Now** its set is kept and guarded as any other's (`set_kept`): in `settle` where it passed, and in `moved_ends` where it had no
verdict yet. `LAND_STACKED_KEPT=0`: as before. The other lane may wait for it, as it does for any train made again, 90 min at most.

Self-test: `self_test_1217`.
