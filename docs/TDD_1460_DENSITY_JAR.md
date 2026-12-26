# TDD 1460: the density jar

**Spec:** `docs/roadmap/PUZZLE_WALKTHROUGHS.md` iteration 4, "Tools": the density jar on a scale, which shows a thing's weight and
the water it pushes up, together (puzzle 18). Puzzle's choice (b): the general mechanism, no jar kind. GAME_SPEC §13 "balance".

## What changes

- **Lab.** `tare` with a vessel on the balance's pan keeps that vessel (`Item::tare_under`) and its reading by its marks
  (`Item::tare_ml`); saved from Stage 1460, not digested (a remembered reading, as the tare is). The balance's view has
  `tare_ml` while that vessel is still on its pan.
- **Screen.** The balance's readout: "reads 27.00 g, +10 mL": the vessel's reading less the one at the tare, to its marks
  (a step of its marks' spacing, so the number moves as the marks do; nothing finer than the glass is read). Nothing is
  added where the bench keeps the vessel's volume (`Limits::hides(id, "volume")`, Stage 1402). The balance's own grams are as
  before: a balance is the instrument, and 18's weighing is its point. The seven-segment display on the case still shows
  grams alone, as a balance's does; the rise is in the readout, its text and its element's value.
- **Bench.** Puzzle 18 (`data/puzzles/heavier_for_size.json`): a top-loading balance; the 100 mL glass, now "density jar", set on
  it and tared in the bench's setup.

## Tests (`native/tests/game/test_density_jar.cpp`)

- The lab: aluminium's 10 mL lump into the tared jar reads 26.99 g and a rise of 10 mL; the kept level survives a save and is
  forgotten as the jar leaves the pan.
- The screen, at a person's pace (pointed at, chosen with the right button): "+0 mL" at first; lead's 10 mL lump: "reads 113.40 g,
  +10 mL".
- A bench whose jar keeps its volume: "reads 26.99 g" and no mL.

No record moves: no experiment tares a balance with a vessel and then reads its readout's rise (the field is not digested).
