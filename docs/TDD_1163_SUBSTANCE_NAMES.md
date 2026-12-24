# TDD 1163: every substance has its names: everyday, scientific, formula

Puzzle system 4 (the puzzle walkthroughs, "Names (P9)"; the inbox's order of 2026-12-24, on the user's word).

**Today** a vessel's readout names what it holds by formula alone, `NaCl(s)  3.0000 g`; a species has an id
(`sodium_chloride`) and a formula and no name for a reader. A vessel's label is its bench's author's text.

## Design

- **Data**: `data/names.json`, a row for a substance and not for a species: `{"everyday": "table salt", "scientific":
  "sodium chloride", "species": ["sodium_chloride", "sodium_chloride_aq"]}`. Everyday only where there is one in use; the
  scientific name for every species a person can meet in a jar or a vessel. Water, ice and steam: three rows, one scientific
  name. The first rows are the walkthroughs' table.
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

## The choice (inbox question 1086, answered A on the user's behalf, 2026-12-24)

Names in the readout, the search and the lessons on every bench; labels on glass stay as their authors wrote them; a vessel
nobody labelled is labelled by its one substance, dry, pure or in water (`made_label`). Not chosen: every one of the 505
written labels made anew, or puzzles alone.

A made label is told only where what a vessel holds is told anyway: a bench read by instruments leaves that to the student.

Two names of the walkthroughs' table are told otherwise, by what the readout's pictures showed: the air's carbon dioxide is
"carbon dioxide" and only the dissolved one "the fizz"; water in the air is "water vapour", not "steam", which at 20 C it is
not. A lesson may still say either in its own words.

## Not here

Hidden or partial labels (puzzle system 3), hidden pH: the first is Puzzle's, the second not settled.

## Species on their way

A stage that adds a species adds its row to `data/names.json`; the check says so where it does not. The species of stages asked
or queued when this one landed (780's helium, 1177's hematite and pink rock salt, 830's dissolved oxygen, 1196's nickel
sulfates) are named already and listed as `ahead`, so that no train fails on two stages each right alone. Clay (1166) is named.

## Checks

`native/tests/game/test_names.cpp`: every species named and every name's species there; no species in two rows, no everyday
name of two substances; a jar found by each of its names; a lesson's `{name:...}` in full once and short after, an unknown one
refused; the made label for one substance, a solution, a mixture, an empty and a labelled vessel.
Every species' row held to the readout's 52 characters, on more rows where its names are long: on one row 82 of the 349 ran
past the panel, the demo's alum the furthest (80 characters).

The names are the author's of this stage, from the walkthroughs' table and IUPAC's rules; they are words, not measured data.

## Phases

| Phase | What | State |
|---|---|---|
| 1 | The data and its check | done |
| 2 | Readout, and the label nobody wrote | done |
| 3 | Search | done |
| 4 | Lessons | done; no lesson uses it yet: Puzzle's will |

## Read by a screen reader

An item's value to a screen reader is the readout's first line under its title (Stage 273). The name made of what a vessel holds
took that line, and the reading was told no more (`a11y_colour.4`, found by the train of 2026-12-24 16:15). The value is now the
name, then the reading, as it is for a label. The name may take more than one line.
