# Stage 1399: the wall its edges were set on

A vessel tipped empty read strain that nothing had put there. `copper_cycle`'s funnel read **59.840 %** of what cracks
it; with this stage it reads **24.179 %**, and no flow, no temperature and no digest of any experiment moves.

*(Both figures, and "no digest moves", were measured on this branch BEFORE main was merged into it -- 831 commits, among
them other people's work on walls and strain. The mend is a reading and cannot move a flow, so the second clause should
hold whatever main did; the two percentages are the ones to re-read on the gated tip, and if they have shifted it is
main's doing and not this stage's. Said here rather than left for whoever notices the branch's date.)*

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

## The check, and the self-test that proves it fires (GAME_SPEC §18 WS1)

The cases above prove the mend on the lab's own vessels. That is not the same as proving the fault would be caught if
it came back, which is what §18 asks of every invariant, so the stage now carries a named check of its own.

**WS1: a wall's strain is read on the wall its edges were set on.** `walls::Row` is a vessel, the split its rings were
cut at for the reading (`read_at`) and the split its edges' conductances were set at (`set_at`, -1 where no wall is set
yet); `walls::check_WS1` returns "" where they pair and what failed where they do not. `lab_step.cpp` fills it on every
checked, traceable step, beside CR1's, and a failure stops the lab as any invariant's does.

**The two fields are written together, at the reading.** `Item::strain_read_at` and `Item::strain_set_at` are both set
inside `strain_walls`, from the branch it actually took: the paired branch writes the split twice, the fallback writes
`wall_split` against -1. That matters, because `strain_walls` runs every `STRAIN_EVERY` steps while `set_walls` runs
every step -- comparing a stored split against `split_set` as it stands later would go stale and fire on nothing. Both
are `derived` in `state_tables.cpp`, so no digest reads either.

**What makes it a real guard and not a tautology.** In the mended code the pair is equal by construction, which is the
point: if `strain_walls` is ever changed back to reading `rings_now`, `read_at` becomes the CURRENT split while
`set_at` stays the one the conductances belong to, and the check fires on exactly the step the fault lives in. The
self-test does that corruption by hand rather than waiting for the regression -- a ring cut at one split against a
conductance set at another, which it holds is named, reported with both splits, and reported for the first vessel that
breaks so a lab of many names the one at fault. It also holds the two honest passes: one split for both, and a vessel
with no wall set yet.

The comparison is exact, not within a tolerance, and the test pins that: the splits are **copied**, never recomputed,
so two that differ in the twelfth digit differ because they are different cuts.

**What the check costs, said before the records are made.** It walks the bench's vessels once more on every step that
is both checked and traceable -- the same loop, under the same condition, as CR1's beside it, so it is one extra pass
over at most a bench's worth of items, and none at all in ordinary play, which is neither checked nor traceable. It
should not move a digest (it reads two derived fields and writes nothing), and it should not move a timing record
either, but a verify run is exactly the kind of run it does touch. If a pace or times reading moves, this is where it
came from, and it is the honest place to look first rather than after the fact.

**It cannot fire on a sound lab.** Worth stating, because a check that stops the game on a false reading is worse than
the fault it guards. In the paired branch both fields are assigned from the same `x.split_set`, so they are the same
double, bit for bit -- not two computations of one number. In the fallback branch `set_at` is -1, which the check
skips. A vessel whose strain has never been read leaves both at -1, and the step's own filter drops retired and burst
vessels. So the only way WS1 speaks is the mismatch it is there to catch.

## The test ran for the first time, and the stage's own claim fails (2026-12-26)

`make check LSF=test_strain_tipped.cpp` had been refused by the Mac four times (waits of 718, 328, 517 and 506 s), so it
went to GitHub's runners instead (`run/stage-1399/d5a97ec44`). **13,922 assertions, 13,920 passed, 2 failed** -- and the
two failures are this stage's own central claim, not the new check:

| | measured | allowed | |
|---|---|---|---|
| `test_strain_tipped.cpp:93` | `worst_after` 0.02161555353779919 | `full` 0.007896542264042945 | **2.7 times over** |
| `test_strain_tipped.cpp:122` | `worst_after` 0.025989856462884618 | `full` 0.00907379276429022 | **2.9 times over** |

Both are `CHECK(worst_after <= full + 1e-9)` inside the cases named "strain: a hot vessel tipped empty does not crack
for nothing (Stage 1399)". The claim is that a vessel tipped EMPTY suffers no more strain than it carried when FULL.
It suffers about three times as much.

**There is no older fault to blame.** `native/tests/game/test_strain_tipped.cpp` does not exist on main at all: the
whole 473 lines are this branch's, and neither failing CHECK appears anywhere in main. So this is not a merge moving
somebody else's numbers under me -- it is this stage's own assertion about its own behaviour, unmet.

**And WS1 passed.** The new check fires on its corrupted trace as designed and reports nothing on the sound lab, so the
reading and its conductances ARE paired at one split. That rules the pairing out as the cause and leaves the tipped
wall's own physics: the strain after a tip is genuinely higher, not merely read from the wrong split. A green
invariant narrowing the search is the use it was built for, but it does not rescue the stage.

**So 1399 is not asked.** The ask drafted for it is withdrawn before sending rather than after; what it claimed --
"already changed how a tipped vessel's strain is read" -- is exactly what the measurement denies. `CHECK_FALSE(cracked)`
does pass: the vessel does not crack. The invariant it breaks is the quieter one, that tipping a vessel empty must not
make its glass worse off than filling it did.

**What this cost, and the lesson's shape.** This stage sat complete, documented, syntax-clean and version-stamped for
days with its central claim never once executed, and I wrote "complete but UNRUN" in my own notes four times without
treating UNRUN as the blocker it was. A stage whose test has never run is not a stage that is nearly done; it is a
stage whose behaviour is unknown.

### Before any mend: is the CLAIM true of real glass? (Chem, 2026-12-26 -- a question, not a finding)

I wrote the failure up as the kernel's fault. Chem's question is whether the fault is in the claim instead, and it is a
physical argument rather than a convenient one:

**Full**, the wall is held near its liquid's temperature on the inside. **Just emptied**, it keeps a wet film that
EVAPORATES and cools the inside, while the outside still holds its heat -- a flux through the glass that was not there
when it was full. A small rise in strain on tipping could therefore be REAL, and the test would be asserting something
that glass does not obey.

The sizes support taking this seriously rather than dismissing it: **0.022 and 0.026 of the glass's strength, where the
lab warns at 0.5**. These are not a vessel near breaking; they are about **a twentieth** of a warning (0.022/0.5 is
one part in 23, 0.026/0.5 one in 19). I first wrote "a fifth" here, out by a factor of four; Chem corrected it. And WS1 has already ruled out
the split-pairing as the source, so what remains is a real flux or a wrong model of one.

**So the next block does arithmetic before it touches code**: work out BY HAND, from GAME_SPEC §6's own formula, the
strain that the film's evaporation gives through that wall, and only then set it beside 0.022.

- **If the hand figure agrees with 0.022**, the kernel is right and the claim is wrong. The stage then needs a claim
  that is TRUE -- no crack and no warning, rather than no more strain than full. That is changing a test's limit after
  a number has been seen, which is loosening unless the user says otherwise, so **it goes to the Inbox as a question
  with the hand figure beside it, never as a quiet edit.**
- **If the hand figure is far below 0.022**, the kernel has the fault and the test stays exactly as written.

Either way the test is not edited first and the number is not the thing that decides -- the formula is.

### A case to keep: a gently boiled tube cracks with its flame already off (Watch, 2026-12-26)

Watch reproduced this on stage-1528's probe and asked that it be kept as a test case for whichever of Stages 946, 1140
and 1399 lands LAST, since all three touch the glass and none of them needs the others to build. Recorded here because
this stage's open question is the same question.

**What it does.** A 5 mL salt-water sample in a test tube, boiled GENTLY at valve 0.04 down to 1.5 g, then the burner
off. At that moment: 102 C, strain 0.64. Within 3 s: "cracked (the heat through its glass)", its liquid gone through
its floor, strain rising to 1.55 and then falling.

**Why it matters as a player's case and not only as a number.** Valve 0.04 is a gentle boil -- what a person actually
does -- and the flame is already OFF when the tube breaks. Real borosilicate survives that. So the case is a fair
test of the glass whatever the strain model says, which is why Watch wants it held rather than argued away.

**The two halves, which should not be run together.** The crack comes FIRST, at a reported strain of 0.64, and the
1.55 comes AFTERWARDS, as the contents drain through the floor of a tube that has already broken. So:

- **the crack at 0.64** is the glass's question -- what cracked it, with no flame, at a strain the lab warns at 0.5 and
  does not break at;
- **the 1.55 afterwards** is very likely this stage's own question wearing a different hat: a vessel losing its
  contents reads a HIGHER strain than it did holding them, which is exactly the shape of the two failing checks above
  (0.0216 against 0.0079, 0.0260 against 0.0091). Watch's phrase for it is "1399's false strain as the contents run
  out", and the guess is a reasonable one.

**What it does NOT settle.** Whether the rise is false. Chem's film argument says a just-emptied wall genuinely gains a
flux it did not have, so a rise can be real; a rise to three times the full value on an intact vessel, and to 1.55 on a
broken one, are different claims and the arithmetic from GAME_SPEC §6 is still owed before either is called a fault.
Two readings of the same shape are a pattern worth chasing, not a second proof.

Puzzle 41 no longer depends on it, so nothing is blocked behind it.
