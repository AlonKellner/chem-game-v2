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

The base's side is the same fault. Milk of magnesia (magnesium hydroxide) and acetic acid run as three processes, as the
signs tell them since Stage 1541: the acid gives hydrogen ions, the solid gives hydroxide ions, the two meet as water. None
took of both. So the hydroxide ions are of what makes water of hydrogen ions alone at once (a hydroxide, silver oxide; magnesium
oxide has a rate and takes the hydrogen ions itself): the meeting is then the process that joins them.

**How far it went.** Told of these processes, the share was of the hydrogen ions passing through: "93 % of the H+" of
magnesium in acetic acid, of which 0.0025 mol of 0.1 had dissolved. Hydrogen ions past what was free at the start came of
an acid that held them back; where the acids fell by as much as is missing, the share is of all they held, and the acid is
named as what runs short: 4.8 % of the acetic acid. Several steps are counted, phosphoric acid's three; a solid hydroxide's
ions the same way.

## 3. Test

`test_predict.cpp`, "a weak acid joins what its hydrogen ions take": three pairs that must react or be slow by the named
reaction, two acids with hydroxides that must react, two pairs that must not, and what ions each of nine substances gives. CP1 over the data's pairs is run with it.
