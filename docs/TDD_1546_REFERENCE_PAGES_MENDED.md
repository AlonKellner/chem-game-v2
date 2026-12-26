# TDD 1546: the reference pages mended (GAME_SPEC §13.35)

Year1, from Screen's review of Stage 1486. Screen stage (`native/game/src/ui_reference.cpp`).

## What was wrong, and what is so now

| What | Before | Now |
|---|---|---|
| The pages' cache key | the bench's buffer address and length: a bench set again into the same buffer at the same length read the pages (and kept the "why" and the source box) of the one before | `Ui::Impl::BenchText`, the bench's text with `rev`, a number each set takes (never an address); `ref_pages_key` is made of it |
| A dye's two strengths | two 12 px squares and two words in a 44 px row, which strength each was said only by the heading | each strength a swatch 24 px high (a few drops' over the strong's, 4 px apart), its colour's name beside it, "a few drops" or "strong" under that in the dim size; every row of a table with a second strength 64 px high (one rule) |
| The tree | no swatch | `reference:<table>:swatch:<row>:<column>:few\|strong`, a region (looked at, not pressed): label "a few drops" or "strong", value the colour's name; found only while its row is whole in the list |
| Copper sulfate's 19.7 | Stage 58's `drawn("19.7")` weakened at 1486 to the unit line | `test_calculator.cpp` reads the pentahydrate's 20 C cell from `lab::reftab::make` (value starts "19.7"; the wheel brings its number into the list and it is drawn) |

## Tests

- `test_reference_pages.cpp`: the dyes case extended (every row seen: two swatches, each >= 24 px high, labelled, the words
  drawn, the hand glides to one); a new case, which also passed on the old key when tried (the puzzle's open path does not reuse the buffer there, so it guards the result, not the address): two puzzles whose benches differ in one given row (equal length), another
  opened between, the third shows its own row.
- `test_calculator.cpp`: the solubility page's copper sulfate value, from the table.
- The hand's presses are the existing cases' own ("notebook", the reference tab, the page's button); none added.

## Records

No golden or record moves.
