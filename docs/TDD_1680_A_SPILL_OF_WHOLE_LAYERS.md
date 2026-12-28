# TDD 1680: a spill that takes whole layers

A player's fault: S pressed on `pot1` of the battery bench, a beaker split by a porous divider, stopped the lab: "T1: transfer 12
moves gas out of a cell that is not over-full, into one that is not under-full". Found by Mishap and the sweep of every bench made
for Stage 1663; on main since a carried vessel can spill (Stage 1637).

## The cause

A vessel with layers is a top cell, which holds the air and the uppermost liquid, and a cell for each layer under it. In a step:

1. the settling makes the top exactly full: warmed a little, it lets some air out, by the room it has;
2. the overflow then spills what the tilt no longer holds. Where that takes liquid out of the layers under the top, the top is
   given the room they leave (`World::resize_column_top`).

A sealed vessel's new room was told in the step's ledger (Stage 88), an open one's was not. T1 replays the ledger, so it read the air
of (1) by the room of (2), found the top far from full, and called the air's move a fault. No matter or energy was wrong.

It is not the divider: a cup of 180 g of water under 12 g of cyclohexane, shaken as hard, stopped the lab too. In a split vessel every
liquid stands under the top, so any spill there did it.

## The mend

| What | Where |
|---|---|
| The overflow tells the room it leaves the top, open or sealed (a `Resize` entry, no matter and no energy) | `sim.cpp`, `Simulation::overflow`; `World::resize_column_top`'s `told` |
| T1 reads the gas out of and into a rigid cell by the room it had as the gas moved | `invariants.cpp` |

T1 is not loosened: without a `Resize` it judges as it did, and gas moved after the new room is told is judged by the new room.

## Tests

| Test | Holds |
|---|---|
| `test_spill.cpp`, a vessel split by a divider | battery's pot, the divider's beaker and two sides with nothing between, shaken twice at 10 and 20 m/s^2, begun at the first frame, the second, the third and the thirty-first |
| `test_spill.cpp`, a spill that takes the upper layer whole | the cup of water under a film of oil, and the `sides` bench's two layers, the same |
| `test_invariants.cpp`, T1 | a cell given more room after its gas moved: no fault; before it: a fault; not told of in the ledger: a fault |

On main's kernel all three fail (run 52181977980): the pot at 20 m/s^2, begun at the second frame, stops at step 1 by T1; the cup
stops at its first. With the mend all pass (run 52181984640). What spills is what spilled: begun at the first frame, where main's
kernel went on, the pot goes from 200.592 to 102.022 mL, the divider's beaker from 240.434 to 102.087 and the two sides from 160.289
to 102.035, every digit the same. The cup goes from 196.0 to 103.0 mL.

At 10 m/s^2 only the divider's beaker, the fullest, loses more than its first film: the others have the freeboard.
