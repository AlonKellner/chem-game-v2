# TDD 1699: a hover over a compound name shows its page's head, a click opens its page

Session Year1, S4 (the hover wiring) of the screen-information redesign (q1792), after Stage 1691's preview. GAME_SPEC §13.26 ("Its card",
"What it says"), §13.28 ("A page's preview"), §18 HV1 (new), NC1. No kernel behaviour changes and no record moves (the lab's digest does not read
the compendium or the name cards).

## The words this stage keeps (the user's, as the Judge answered question 1869)

- 2026-12-24: "Hover: It should just say names and have the diagram. The table of properties belongs just in the compendium page itself. ...
  hovering an atom name in a molecule page should open an atom preview, leading to the atom page. It's a sub hover thing."
- 2026-12-27 (play feedback, item 5e): "A click on a compound name always opens its compendium page; a hover shows the page preview; the preview never
  overlaps the info card."
- The Judge's rulings (question 1869): ONE card; the name card stays the one card of a name (its 0.3 s rest, its hover spots, side, hold, fade,
  FOLLOW_PX), its content becomes the page's head by the same code, the "made of" line kept with its element names opening their nested cards; a click on
  a compound name opens its page at once, wherever the name is drawn, and no longer pins; the "open the page" line goes; no properties.

## What was found

A hover over a compound name already opened a name card (`Impl::open_card`, `ui_name_cards.cpp`): its names, its picture or formula, its "made of" line
(element names whose cards nest over it, q1179) and an "open the page" line; a press on the name pinned the card. Every name drawn as a name is a
`NameSpot` (the lesson's runs, `Ui::show_text`, the compendium's list and pages), so the one mechanism covers every place. The 1691 preview drew the
same names with chips and three properties. The two cards were one card's two heads; there is now one head.

## What is built

1. **One head, one drawing path.** `Impl::head_of(species)` (`ui_compendium_page.cpp`; kept by species, the memory and the table, in `head_cache`) lays
   the page's names and formula (`Lay::head(..., chips=false)`: no phase, state or label chip) and its picture (`Lay::picture`): no `Lay::facts`. The
   preview (`preview_now`) and a compound name's card (`card_laid`, `paint_name_cards`) both draw it by `paint_page_part`. `show_preview` stays as the
   API for a card at a place (its 1691 tests unchanged except where listed); nothing calls it, since the name card is the card.
2. **A compound's card.** `cards::Content::head` (set for `name:<species>`) makes `card_laid` lay the head at `PREVIEW_PAD` 12 px inside a
   `PREVIEW_W` 320 px card, then the "made of" line (the element names keep their `element:` hover: their cards open over it, as before); no "open the
   page" line. An element's card, a reaction sign's panel and the nested cards are as they were.
3. **A click opens the page.** `names_press` on a `name:` word opens its page (`open_page`, the door a card read already used) and pins nothing; a
   compendium list row's press opens its page too (it pinned the row's card before). A press on a card's body (not on a name) and on an element's
   name still pins, and Esc still lets a pinned card go (the user's words say nothing of an element's name).
4. **The anchor rule (A2) is obeyed**: the name card's anchor is the word's own rectangle, held by `cards::follows` (FOLLOW_PX 2 px); the preview
   API's rule is stated in `ui.hpp`. **A1:** `Ui::show_preview` matches a place to one entry (the one shown, else the nearest, within 0.5 px) and shuts
   every other (Stage 1691's second review left both).
5. **HV1 (§18)**: a hovered compound name's card shows its own species' head and never another's; a click on the name opened the same page. Named check
   `check_HV1` (`test_name_cards.cpp`), self-test `name cards: HV1 fires ...`.

## Tests

New (names end `(Stage 1699)`): in `test_name_cards.cpp` `name cards: at a person's pace, a compound's card is its page's head ... (HV1)` (the card at
320 px, its texts the preview's texts in the same faces, "made of" kept, no "open the page" line, the element's word seen; a click opens the page at the
second frame and no card is pinned) and `name cards: HV1 fires on ...`; in `test_compendium_preview.cpp` `preview: two entries of one species within half a
pixel ... exactly one stays shown, NC1 held` (A1: failing on main).

### Existing assertions changed, each with the words above

`test_name_cards.cpp`:

1. `name cards: at a person's pace, the card is held while ... pinned by a press ...`: the last part pinned the card by a press on its WORD ("and Esc lets a
   pinned one go"). The word's press opens its page now ("a click on a compound name always opens its page"); the card is pinned by a press on its body
   instead (the pointer rested on the word, then moved onto the card), and the Esc assertions are as they were.
2. `name cards: at a person's pace, Tab reaches a name and Enter pins its card` (now `... Enter opens its page, pinning nothing`): Enter is a click on
   the focused name; it asserted `pinned`, `open` and the tree's `On` state of the name's card. It asserts the compendium's page is the name's species and
   that no card is pinned.
3. `name cards: at a person's pace, an item under an open card is located at a part of it the card leaves seen ...`: the card is 320 px wide and 283 px
   tall now (the page's head), so no word's card could leave a part of the jar seen (it is bottom-clamped over the jar's top). The test uses the flask,
   a word at its left edge, whose four places are all taken, so the card opens on its side over the flask's left edge; the assertions (the located part
   outside the card, the card's part named `card:name:malachite`, a square well inside the card not on the screen, a press on the seen part not pinning
   the card) are as they were, except "the card is over the item's middle", which is "over its left edge".

Other files, each changed by the click or by the line that went (the user, 2026-12-27: "a click on a compound name should open the compendium page, always"; the Judge:
"the 'open the page' line goes, since the name itself does it"):

- `test_structure_cards.cpp`: the helper `open_page` pressed the card's "open the page" line; it presses the name (still under the pointer). Two assertions of
  `structure cards: ... resting on a substance's name opens its card with its structure picture ...`: the picture's width `CARD_BOX_W` (272 px) is the head's
  inner width (`c.w - 24`, the page's own picture); the formula "on its own line under the box" is above the box (the page's head order). Every other
  assertion (the box in the card, its bonds' count and length, its labels, the fades, the card whole in view, a big dye's formula alone) holds as it was.
- `test_compendium_pages.cpp`: the helper `open_by_card` presses a compound's name (an element's card keeps its line and its press); the sweep over the name
  cards asserts a compound's card has no "page:open:" and an element's has it, as before; `pages: ... Enter on a card's "open the page" opens it` (now `Enter on a
  compound's name opens it`) rested on the name instead of pinning it by a press, and focuses the name in the tree instead of the line; its assertions about the
  page's tree are as they were.
- `test_reactions_seen.cpp`: the helper `open_by_card`, as above.
- `test_reference_body.cpp`: `reference body: a name in the tab opens its card beside the tab ...`: the page opens by a press on the name, "page:open:water" is
  absent.
- `test_compendium.cpp`: `a press on a row pins its substance's card` (now `opens its substance's page at once and pins no card`) and `... Enter pins a row's
  card` (now `Enter opens a row's page`): a row's press is a press on a compound name.
- `test_compendium_preview.cpp`, Stage 1691's sweep `pages: at a person's pace, a name's card opens the page of any species ...`: the page opens by the press on
  the name, not on the card's line; and (items 4 and 5 below).

`test_compendium_preview.cpp` (Stage 1691's own tests, the preview's head no longer has chips or properties):

4. `preview: the card is the one card look, and holds the page's head ... (PV1)`: `facts >= 1` and `facts <= 3` (a few properties) became `facts == 0`
   and no phase text (`solid`, `liquid`, `gas`, `dissolved`).
5. `check_PG3` (PG3's check) took the head as the texts before the phase chip; it takes the texts up to the last name (the formula's last piece) and fails
   on a phase chip; its self-test lost the chip from the good trace and has a case with one (fires). `preview: PG3 ...` and the sweep call it unchanged.

## Cases that pass on the base (Stage 1697)

passes on base: preview: PG3 fires on a title in the accent, a bold title, a scientific name or a formula piece drawn as a met one is (INK), a missing name and no text (Stage 1691): a self-test of `check_PG3`, a function of the test file, on synthetic traces; it holds the changed check (a chip now fires) and needs nothing of the stage's code.
passes on base: name cards: at a person's pace, the card is held while the pointer travels to it, pinned by a press, and once let go and left fades out with no frame's jump (Stage 1254): its changed part pins the card by a press on its body, which main does too (main also pinned by the word's press, the part dropped); every other assertion is as it was.
passes on base: name cards: at a person's pace, an item under an open card is located at a part of it the card leaves seen, and one wholly under it is not on the screen (Stage 1254): the claim (what a card leaves seen of a vessel is located, what it covers is not on the screen) holds on main's smaller card as well; only the place of the word was changed to find a place where the bigger card still covers part of a vessel (the flask's edge).
passes on base: name cards: HV1 fires on another species' name, a phase chip, a property's label, the "open the page" line, a title missing and a click that opened another page (Stage 1699): the self-test of `check_HV1`, a function of the test file, on synthetic traces; the check on a real card is the case before it, which fails on main.

## Runs

- A1's test on main: `make fail-first` run 52282337006 (`run/stage-1699-fail-first/c8d59accd`, main at 276da7ed1): failed at the case named; Part A
  alone passed on the runners, run 52282488194.
- The name-card, preview and the 43 other test files that touch name cards, hover or focus (`grep -l 'name_card\|hover\|focus\|names_press\|open the
  page\|preview' native/tests/game/*.cpp`), one remote batch: see the notes at the end of this document.

## Not done and not proven

- "The preview never overlaps the info card": a name card keeps the placement rule it had (beside the panel it is read in, or off the vessels on the bench);
  the vessel's own hover card is not in that rule, so a name card may still open over it. Not built here.
- The player's look: no person has yet looked at the card. The head's height varies by species (about 190 to 285 px).
