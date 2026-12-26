# Stage 1480: a substance's page puts commas between its "made of" names

Year1, in Stage 1423 (which put commas on a name card's "made of" line, Screen's find): the compendium page's own "made
of" line ran its element names together too ("made of Copper Oxygen"). Not in 1423; placed here.

## What changed

- `ui_compendium_page.cpp`, the page's `MadeOf` part: a comma after each name but the last, glued to the name before (on
  its line, never wrapped from it) and dim, as the card's (`name_cards.cpp`). The names keep their hover (their cards).

## Tests

- `test_compendium_pages.cpp`, at a person's pace (the hand opens the compendium, then copper oxide's page): one comma
  between copper and oxygen on their line, and copper's name still leads to its card. Fails on the commit before the mend.

No record moves.
