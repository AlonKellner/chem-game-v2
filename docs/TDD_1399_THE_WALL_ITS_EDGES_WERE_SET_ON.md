# Stage 1399: the wall its edges were set on

A vessel tipped empty read strain that nothing had put there. `copper_cycle`'s funnel read **59.840 %** of what cracks
it; with this stage it reads **24.179 %**, and no flow, no temperature and no digest of any experiment moves.

## The fault, in one step

Three things happen to a vessel's wall in a step, in this order:

1. `set_walls()` cuts the vessel into rings at the split of the moment -- the height under which the glass is wet --
   and sets **each edge's conductance from those rings' areas**.
2. `move_splits()` moves the split to where the liquid now stands.
3. the next step's `set_walls()` cuts the rings again, and the two agree once more.

Between 2 and 3 the edges' conductances belong to the wall of step 1 while the rings describe the wall of step 2.
`strain_walls()` read **the rings as they stand** and divided each edge's flow by that ring's face. For the one step in
between, that divides a real flow by an area it never flowed through.

It shows wherever a wall's wet height falls far in a single step -- which is exactly what tipping a vessel out does.
In `copper_cycle`, at step 2281, the solid leaves the funnel's stem in one step:

| | |
|---|---|
| ring 1's wetted inside face, after the move | 0.0684 cm2 |
| the one edge that counts, still carrying | 0.3636 W |
| so the reading | **53,146 W/m2** |
| of what cracks a funnel | **59.840 %** |

Through glass that never saw it. The funnel does not crack -- 59.840 % is under the bar -- but it is four fifths of the
way to a crack warning a player would be shown, and on another shape it would carry one.

## The mend

An `Item` remembers `split_set`, the split `set_walls` cut its rings at, and `strain_walls` reads **the wall its edges
were set on**, not the wall as it stands (`-1` means no wall is set yet, and it falls back to the wall as it stands).

**Only the reading changes.** The conductance itself is left exactly as it was, and that is the whole of the design
choice here: that conductance drives the heat every experiment in the game records. Scaling it to the moved wall would
be defensible physics and would move every digest in the game -- for a mismatch that lasts a single step, and in which
only strain, its warnings and its cracks can differ at all. So the reading is mended where the reading is wrong, and
the flow is left to the solver that owns it. (`split_set` is `derived` in `state_tables.cpp`, so no digest reads it.)

## What this stage does NOT do

The funnel that found this has a second thing wrong with it, and it is not mended here. Its floor ring's inside face is
**2.05e-10 cm2** -- a cell with next to no face at all, sitting behind 7.5 cm of stem. Chem's reading is that a cell
with next to no face should not exist, whatever this stage shows, and I agree; but giving a vessel one fewer cell moves
every digest that vessel appears in, which is a records stage of its own and not a line in this one. It is written
down here so it is not lost: **the degenerate ring is owed, and it is mine.**

## The tests

`native/tests/game/test_strain_tipped.cpp`, which holds the promise as a property and not as this one funnel:

- a vessel tipped empty reads no more strain than it read full, and a HOT one tipped empty does not crack for nothing;
- how far the false strain can go over every shape a lab has, so the bound is measured and not guessed;
- a tipped vessel whose glass has heated unevenly, where the two causes could have hidden each other;
- `copper_cycle`'s own funnel, the case that read 59.840 %.

Owed, and the reason this stage is not yet asked: **a self-test at the walls level** -- one that corrupts the pairing
on purpose (a ring cut at one split against a conductance set at another) and proves the check fires on it, as
GAME_SPEC Section 18 asks of every invariant. The cases above prove the mend on the lab's own vessels; they do not yet
prove the check would catch the fault coming back.
