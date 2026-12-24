# TDD 1163: every substance has its names: everyday, scientific, formula

Puzzle system 4 (the puzzle walkthroughs, "Names (P9)"; the inbox's order of 2026-12-24, on the user's word).

**Today** a vessel's readout names what it holds by formula alone, `NaCl(s)  3.0000 g`; a species has an id
(`sodium_chloride`) and a formula and no name for a reader. A vessel's label is its bench's author's text.

## Design

- **Data**: `data/names.json`, a row for a substance and not for a species: `{"everyday": "table salt", "scientific":
  "sodium chloride", "species": ["sodium_chloride", "sodium_chloride_aq"]}`. Everyday only where there is one in use; the
  scientific name for every species a person can meet in a jar or a vessel. Water, ice and steam: three rows, one scientific
  name. The first rows are the walkthroughs' table; every name has its source in `data/sources.json`.
- **Check** (ctest): every species a bench, a supply or a reaction's product can put before a person has a scientific name;
  no species is in two rows; no everyday name stands for two substances; every species named exists.
- **Lab**: `lab/names.hpp`: `names_of(species)`, its three names; read once, as the colours' names are.
- **Readout**: a content's row says its name first: `table salt, NaCl(s)  3.0000 g`; the scientific name beside it where
  there is an everyday one, on the row the pointer rests on and in the reader's (a11y) text. Dissolved ions: the scientific
  name alone (`sodium ion, Na+`).
- **Search**: supplies, storage and the author's add find a substance by any of its names.
- **Lessons**: a lesson's text may write `{name:sodium_chloride}`, told as all three the first time in a tutorial and as the
  everyday name after.
- **Records**: names are of the screen, not of the kernel: no golden record moves. The screen's text digests, where one
  holds a readout, are made again and listed.

## The choice (asked of the inbox)

A. Names in the readout, the search and the lessons everywhere; labels on glass as their authors wrote them, and a label that
   nobody wrote made from the names. **Recommended**: no bench is rewritten.
B. As A, and every glass label also made from the names (505 labelled vessels): labels grow to three lines, and
   concentrations and jar codes the authors wrote must be kept beside them.
C. As A, in puzzles alone; the student experiments stay on formulas.

## Not here

Hidden or partial labels (puzzle system 3), hidden pH: the first is Puzzle's, the second not settled. Clay (kaolinite) is no
species of the lab yet (system 14, Chem's).

## Phases

| Phase | What | State |
|---|---|---|
| 1 | The data and its check | next |
| 2 | Readout and reader's text | |
| 3 | Search | |
| 4 | Lessons | |
