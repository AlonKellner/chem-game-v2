# Stage 1544: the calculator knows a weak acid joins what it dissolves

Chem, 2026-12-26. Found by a test of Stage 890.

## 1. The fault

Asked of magnesium and acetic acid, the calculator said "the lab knows no process that joins them: none of its reactions
takes of both magnesium and acetic_acid_aq", over its own list, which held Mg(s) + 2 H+(aq) -> Mg2+(aq) + H2(g).

A process joins two substances where it takes of what each is or makes in water (GAME_SPEC 13.32). Water and its two ions
are on every side free, so an acid counts by its hydrogen ion only where that ion is one of its own: hydrochloric acid's
is, being held as its ions; a weak acid's is made by an equilibrium, and was passed over.

## 2. The rule

`lab::predict::family`: the hydrogen ion is of a substance that gives it up itself: a fast equilibrium holds the substance
(or one of its ions) alone on one side, no water beside it, and one other and hydrogen ions on the other. No list of acids.
A metal ion that takes its hydrogen from the water (Fe3+ + H2O -> FeOH2+ + H+) is not one, by the water in its equation: so
zinc in iron(II) sulfate is still told by the iron. What dissolved carbon dioxide does by its water is left out by the same.

## 3. Test

`test_predict.cpp`, "a weak acid joins what its hydrogen ions take": three pairs that must react or be slow by the named
reaction, two that must not, and nine substances' own hydrogen. CP1 over the data's pairs is run with it.
