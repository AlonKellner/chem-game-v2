# Stage 1206: a supply's stock

Puzzle system 6, the limited bench (`~/Library/Caches/chem-game-v2/inbox/puzzle-systems.md`): exact stocks, cup
counts and "no more water", for walkthroughs 2, 9, 22, 34, 41, 49 and 58. "No more water" and "only these" were
already the limits' `supplies` (Stage 214); what was missing is a count.

## What it does

- A supply (an item with no square) may say `"stock": n`, a whole number of copies, 0 or more (GAME_SPEC §13.10).
  The cabinet gives it at most n times: `take` refuses the next with `supply_none_left`, "none of "cup" is left: the
  bench gives 2", and changes nothing. A copy trashed gives none back: the stock counts what the bench gave
  (`Supply::copies`, as before).
- The view gives each supply `ItemView::left` (-1: no end), and the cabinet draws "2 left" under its picture, "none
  left" in grey.
- The stock is saved with its supply (`SavedSupply::stock`, written only when there is one, so a bench without a
  stock saves and digests as before). It is taken off the supply's template (a bench of one thing on a square).
- Refused: a stock that is not a whole number of copies, or on a thing on a square.

## Tests

`native/tests/game/test_stock.cpp`: a stock of 2 given twice (onto the bench and into Storage) and then refused with
the reason, the digest unchanged; a stock of 0 refused at once; water without a stock given three times; a copy
trashed gives none back; kept by a save and refused after loading; bad stocks refused; with the limits' `supplies`
the cabinet holds only what is listed. On the screen, the cabinet says "2 left" and "none left".

## Records

No record moves: no bench in `data/` stocks a supply. The bench's and the catalogue's JSON Schemas gain the optional key (+92 lines each, one per kind of item)
(`make schema`), a golden for the user after landing (the inbox's 1112).
