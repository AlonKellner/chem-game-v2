# Stage 1773 — S3, the compact hover card

Screen's redesign S3 (the user, 2026-12-27: "the bar to the side, and controls or anything additional at other positions around the
vessel"). Judge's design, with its five looks and its hidden rule.

## Behaviour

- A vessel's hover card holds its layers bar alone, with its mL (`paint_item_card`, `bar_only`). Its name, reading and rows come back
  with the debug panel's "facts" switch (`Ui::set_card_facts`; off as opened; button `facts`).
- The contents title (the everyday name of the heaviest species, `contents_title`) stands above the vessel, on the hover; it belongs to
  the hover, not the label layer. It is drawn in `paint_item_card` (a pill over the vessel's top), not through `ui_labels.cpp`.
- A slot of the layers' column rested on 0.2 s opens a second card: the layer's contents title first, then "layer 2 of 2, the bottom"
  smaller (no title: as before); its compounds below, each a link to its compendium page. An empty vessel shows its empty bar and no text.
- Look 1: the card's width is its content's: one even margin (`CARD_PAD`, 14 px) at every side around the writing, the bar and its
  numbers. Look 3: the second card's width is its widest line's, measured by `lab::typeset::width` (the font's real advances), plus two
  margins; a line cut to fit is cut by the same measure. Look 4: the slot the pointer rests on is outlined while the second card is open.
- Layer borders clear even between two layers of one colour.
- HIDDEN (`view.secret && limits.hides(vessel, what)`): contents hidden: no title above the vessel, the second card says "contents:
  hidden" with no compound and no link, and the debug facts' layer rows name none; volume hidden: the bar's mL is the word "hidden".
- Look 2 (the card begins past the icons) is not done here. The icons beside a vessel are the reaction signs' badges (`ui_signs.cpp`,
  GAME_SPEC §13, "beside the vessel's top-right corner"); Judge opened their own row ("badge row and card don't collide", 01-05).
  A card 82 px from the vessel instead of 48 lost the pointer on its way over (a neighbour under the card's body takes the pointer,
  Stage 1764's rule 4), so the gap stays 48 px.

## Counts for the ask

- Cards of things other than vessels, over the 80 puzzles' opening benches: balloon (2 of 2 have one), burner (23 of 23), balance
  and mark (none). Each keeps its card as it was; only the vessel's changes.
- Texts that send a player to a card's reading: 5, all tutorials: neutralisation ("Point at the beaker: the readout shows its
  temperature."), demo ("Point at the flask and watch its temperature climb"), solution_heat ("point at the beaker to read its temperature"),
  dilution ("the readout shows its pH"), seed ("Point at the right beaker ... their mass"). With the card holding the bar alone these
  texts have no reading to point at (the temperature, pH and mass are in the tables and the debug facts). No test added: a text's
  meaning is not a thing a test can hold; the five are listed for the user.
- Cards that cover another item's centre, over every vessel of the 80 benches: old card 439 of 527, new card 432 of 527. The new card
  is narrower but the benches stand close: more than a few remain, so, as Judge's rule says, the proposal is brought and nothing is
  built here (a card placed where it covers nothing, or the neighbours' hover rule, is its own stage).
- Draw order: the hover cards are painted over the lesson arrows and frames (Judge's rule); no change was needed.

## Tests

- `test_bar_boundaries.cpp`: the second card at a person's pace (slot rest, row, press, page); the secret benches' test (every bench
  with `limits.secret`, facts off and on: no compound of a hidden vessel on either card, the title or the elements; the vessel's
  own label written by the puzzle excepted); the second card's words keep one margin at both sides over every puzzle's vessels.
- `test_hover_outline.cpp`: the card holds its layers bar alone, facts off; its name and rows, facts on.
- `test_main.cpp`: the debug facts are ON for all the older tests (they read a vessel's card by its name and rows): their lines are
  unchanged, and they now test the old card; the tests of the bar-only card turn it off for their own screens.
- Not done: the solved half of the secret test (a solved puzzle names what the second card holds); `view.secret` is false then.
