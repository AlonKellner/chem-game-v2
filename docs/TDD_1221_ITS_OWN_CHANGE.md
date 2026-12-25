# TDD 1221: a remade set holds what a branch itself changes

While a train is made again because main moved, no other lane boards a branch over its change (Stage 1122). What the branch
changes was read against the main the set was first made on. But main has moved since, which is why it is made again: a branch
that had merged the newer main was taken to change everything that had landed in between, and was held for that.

On 2026-12-24 Stage 1217, signed at 16:30, was held for the set of 692 and 1182 as over its change. Against that set's main it
changed 66 files, `sim.cpp` among them; its own change is three: the conductor, its document and the changelog. It shares none
with the set. A tooling stage lands in a few minutes; this one waited for the whole of 692's train.

**Now** a branch's change is read against main as it is (`remade_apart`), from their merge base. A branch over the set by its own
change is held as before. `LAND_REMADE_OWN=0`: as before.

Self-test: `self_test_1221`.
