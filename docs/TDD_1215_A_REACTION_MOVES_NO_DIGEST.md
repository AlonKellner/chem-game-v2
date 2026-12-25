# TDD 1215: a reaction added to the tables moves no digest

## 1. What was wrong

A lab's digest holds three lists with one number a reaction for each cell: the reactions' and the nucleations' remainders, and
how far each reaction ran in the last step. Since Stage 181 the digest leaves out their noughts, but wrote the lists' lengths
and each number's flat place (cell times the count of reactions, plus the reaction). A reaction added to the tables changes both.
So it moved the digest of every experiment from its first step on, whether or not anything on its bench could run it.

Watch found it on 2026-12-24 looking for why 92 of main's 101 records had other digests than its build and no other reading.
Four records checked at main's commits: they agreed on main of 10:43 and not on main of 11:21, where Stage 1037 had landed, with
one reaction more.

Of the ten stages since 2026-12-20 that landed a reaction, four made 54 to 97 records again (605, 786, 951, 944) and six made
none or one (898, 827, 914, 800, 911, 1037), which left main's records stale. Stage 1166 made 92 again and put it down to its new
substance; it had merged 911's reaction.

## 2. What it is now

To the digest each such number is written by its cell and its reaction's id, those that are nought left out, with no length
(`by_reaction`, native/game/src/state_tables.cpp). The count of the tables' reactions is not digested. (A part of an `object` said not to be digested was
digested all the same, as `some`'s parts were not: `object` in native/game/src/state.hpp holds to it now. This count is the only such part.) The amounts were by species
already (Stages 118, 181). A save is written and read as before.

A substance alone moves no digest (the test), and nothing here had to change for it. So 1166's 92 most likely came with 911's
reaction, which it had merged, not with its clay; 1166 was not built without that reaction to see. (The test's first tables had left
out the new substance's optics and the electrodes, and did move the lab: a table made for a test takes both along.)

A stage that adds a reaction or a substance now moves the records of the benches it changes, and no others.

## 3. Tests

`test_tables.cpp` "a substance or a reaction added to the tables ... moves no digest": benches opened on the tables as they are,
with a substance more, and without the last reaction: the same digests, before a step and after.

## 4. Records

Every digest of a lab that has stepped moves once; no reading does. The records whose digests moved alone pass as they are ("golden
~", exit 3), and are left: the train that carries this stage makes 96 of them again for Stage 890 in any case. Made again here:
the two sessions, and alum's and solubility's points, whose parts are held to a digest; and the three digests of
`test_state.cpp`.
