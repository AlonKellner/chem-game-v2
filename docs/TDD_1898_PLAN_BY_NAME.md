# Stage 1898: the planner takes a name

Found by Playtest (2027-01-02, main e0fb405a1): the notebook's planner made no plan for "copper oxide", "copper sulfate" or "cuo", which are what a beginner types. Only the
formula as the tables write it worked, and a space could not be typed.

**Now** what is typed is looked for in turn as: a formula as written; a name, everyday or scientific, in any case; the same with its oxidation number left out; a formula in
any case. The first that finds anything says what was meant.

| typed | planned |
|---|---|
| copper oxide, Copper(II) Oxide, black copper powder, cuo | CuO |
| copper sulfate | CuSO4 |
| blue crystals | CuSO4.5H2O |
| iron chloride | none: "which one: iron(II) chloride or iron(III) chloride" |

- It never picks between two. Of one formula's species the solid comes first, as before.
- A goal set from it is named in the words typed; from "cuo" it says CuO.
- A name longer than its field shows its end.

No bench, table or digest changes.

**Tests.** `test_planner.cpp`: the names and formulas above; over the whole table, each formula finds its own, and each scientific name finds one or tells several; and typed
letter by letter on the screen, with the goal it sets. No line of main's tests changes.

**Left.** The fields have no names in text play: Screen's.
