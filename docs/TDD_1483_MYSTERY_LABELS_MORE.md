# Stage 1483: mystery labels on puzzles 37, 45 and 52

**Why**: Stage 1416 gave puzzle 27 its mystery labels and proposed the rest one at a time (the Inbox's q1464: one puzzle
first, then the rest). This stage gives the next three theirs. The mechanism is Stage 1416's, unchanged; this is data
and tests.

**The rule** (Stage 1416's): each vessel whose answer is the puzzle wears a mystery label, **the same guess on each**;
solved, each tag on the bench turns over: a tick where the guess was right, a cross and what it held where not.

**The benches** (data only, `{"type": "mystery", "text": ..., "right": ...}` on each mystery cup):
- **37, Acid or water?** (`data/puzzles/acid_or_water.json`): c1 to c6 each "acid", right on c2, c4 and c5.
- **45, One dye, and a little base** (`data/puzzles/one_dye_a_little_base.json`): cup_1 to cup_4 each "acid", right on
  cup_2 and cup_4.
- **52, Sharp, or deep?** (`data/puzzles/sharp_or_deep.json`): cup_a and cup_b each "dissolves all the chalk", right
  on cup_b (the vinegar).

**Choices for the Inbox to confirm** (the walk-through names no guess for any of the three):
- 37 and 45: "acid", as Stage 1416 proposed: the jugs are "acid" and "water", and acid is what the player tests for.
- 52: "dissolves all the chalk", not Stage 1416's proposed "the strong acid". The guess names what the player must find
  out, the puzzle's own question (its goal is "all of the chalk dissolved in one cup"). "The strong acid" would cross
  "wrong" on the cup that solves it, and "strong" is one of the words `test_puzzle_mysteries.cpp` holds as giving 52's
  answer away.
- 52 hands its answer in: the cup handed in leaves the bench, and its tag with it (the tags are drawn for vessels on the
  bench), so once solved only the cup left behind shows its turned tag (the strong acid's cross, "it held" its chloride).
  Poured the other way (the vinegar onto A's chalk, A handed in), B stays and ticks.

**Looser by this**: in 37 and 45 the guess "acid" is one of the answer words `test_puzzle_mysteries.cpp` looks for; it
takes each bench's guesses out of a line before looking (Stage 1416), so "acid" itself is no longer caught on those
benches. "hydrochloric", "chloride", "hcl" and the rest still are.

**Tests** (`native/tests/game/test_mystery_labels.cpp`, failing first):
- each mystery cup of the three wears its bench's guess, which says neither right nor wrong, and nothing paints "it held";
- at a person's pace: the hand glides to a wrong cup's tag (37's c1, 45's cup_1, 52's cup_a) and presses it: "a guess,
  to check", no value; solved by the walk-through's ending (each cup into its jug; 52: the chalk into the vinegar,
  stirred half an hour, handed in), the right cups' tags read `guess, right: "..."`, the others `guess, wrong: "...";
  it held ...` (water's H2O and no chloride; 52's A its chloride, no acetate); 52's handed-in cup's tag is off the
  bench, its guess right; the pressed tag's chip reads "wrong: it held ...".

**Records**: none moves (a label is not digested).
