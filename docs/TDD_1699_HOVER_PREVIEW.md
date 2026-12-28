# TDD 1699: a hover over a compound name shows its page's head, a click opens its page

Session Year1, S4 (the hover wiring) of the screen-information redesign (q1792), after Stage 1691's preview. GAME_SPEC §13.26 ("Its card",
"What it says"), §13.28 ("A page's preview"), §18 HV1 (new), NC1. No kernel behaviour changes and no record moves (the lab's digest does not read
the compendium or the name cards).

## The words this stage keeps (the user's, as the Judge answered question 1869)

- 2026-12-24: "Hover: It should just say names and have the diagram. The table of properties belongs just in the compendium page itself. ...
  hovering an atom name in a molecule page should open an atom preview, leading to the atom page. It's a sub hover thing."
- 2026-12-27 (user_words.md, 12:41:19Z): "A click on a compound name should open the compendium page, always. A hover should bring the page preview. The
  page preview should not overlap the info card."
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
2. **A compound's card.** `cards::Content::head` (set for `name:<species>`) makes `card_laid` lay the head at `CARD_PAD` 14 px inside a
   `NAME_CARD_W` 300 px card (main's width), then the "made of" line (the element names keep their `element:` hover: their cards open over it, as before); no "open the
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
300 px, its texts the preview's texts in the same faces, "made of" kept, no "open the page" line, the element's word seen; a click opens the page at the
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
3. `name cards: at a person's pace, an item under an open card is located at a part of it the card leaves seen ...` is main's, word for word (the card is no larger than
   main's again). It was changed twice while the card was larger (a flask and a left edge; a flask and a covered middle, with `part_seen` broken on purpose on a
   temporary branch, run 52300899954); both are superseded.
3b. The same case's last part (a press on the card's body pins it, Esc lets it go) also asserts the tree's `On` state of `name:malachite`: set while
   pinned, not after Esc (restored, the Judge's ruling 1874, place 3; the first build of this stage had dropped it).

Other files, each changed by the click or by the line that went (the user, 2026-12-27: "a click on a compound name should open the compendium page, always"; the Judge:
"the 'open the page' line goes, since the name itself does it"):

- `test_structure_cards.cpp`: the helper `open_page` pressed the card's "open the page" line; it presses the name (still under the pointer). Two assertions of
  `structure cards: ... resting on a substance's name opens its card with its structure picture ...`: the picture's width `CARD_BOX_W` (272 px) is the head's
  inner width (`c.w - 24`, the page's own picture; 296 px: `PREVIEW_W` less two `PREVIEW_PAD`, and the `card_structure` gate agrees); the formula "on its own line under the box" is above the box (the page's head order). Every other
  assertion (the box in the card, its bonds' count and length, its labels, the fades, the card whole in view, a big dye's formula alone) holds as it was.
- `test_compendium_pages.cpp`: the helper `open_by_card` presses a compound's name (an element's card keeps its line and its press); the sweep over the name
  cards asserts a compound's card has no "page:open:" and an element's has it, as before; `pages: ... Enter on a card's "open the page" opens it` (now `Enter on a
  compound's name opens it`) rested on the name instead of pinning it by a press, and focuses the name in the tree instead of the line; its assertions about the
  page's tree are as they were.
- `test_reactions_seen.cpp`: the helper `open_by_card`, as above.
- `test_reference_body.cpp`: `reference body: a name in the tab opens its card beside the tab ...`: the page opens by a press on the name, "page:open:water" is
  absent.
- `test_reference_pages.cpp`: `reference pages: ... Enter opens a row's page` (was `Enter pins a row's card`): Enter on the focused row of a reference table
  asserted its pinned card; it asserts the page is the row's species and no card is pinned (the user, 2026-12-27: "A click on a compound name should open the
  compendium page, always"; a reference row's name is a compound name). The row's press does the same (`ref_press`).
- `test_calculator_screen.cpp` (the Stage 1404 case: a grey unmet product is pressed): the press opens the product's page (it opened and pinned its card);
  the case does its notebook step first, as the press leaves the prediction; the tree's words are "not yet met: press to open its page" (were "its card").
- `test_reference_body.cpp` (two cases): the Stage 1649 grey-name case asserts the press opens the page (the card beside the tab, level with the name, in its
  first frames, no longer exists); the Stage 1649 notebook case, the same ("its page opens"; its level-card assertion is gone with the card). Same words.
- `test_compendium.cpp`: `a press on a row pins its substance's card` (now `opens its substance's page at once and pins no card`) and `... Enter pins a row's
  card` (now `Enter opens a row's page`): a row's press is a press on a compound name.
- Production code that follows the same words: a grey unmet product in a prediction (`pred_unmet_press`), a reference table's row (`ref_press`) and the
  compendium list's row open the page; the `pred_unmet_boxes` helpers (the unmet name's box) are gone with the card they served.
- `test_compendium_preview.cpp`, Stage 1691's sweep `pages: at a person's pace, a name's card opens the page of any species ...`: the page opens by the press on
  the name, not on the card's line; and (items 4 and 5 below).

`test_compendium_preview.cpp` (Stage 1691's own tests, the preview's head no longer has chips or properties):

4. `preview: the card is the one card look, and holds the page's head ... (PV1)`: `facts >= 1` and `facts <= 3` (a few properties) became `facts == 0`
   and no phase text (`solid`, `liquid`, `gas`, `dissolved`).
5. `check_PG3` (PG3's check) took the head as the texts before the phase chip. It is stricter, not looser (Judge's ruling 1874, place 2): it takes the head as
   an ordered list of the pieces the page lays (the title, the formula's pieces, repeats counted), holds the unmet look per text, and fails on any text
   after the names that is a phase chip, in the accent, or a word of three lowercase letters or more (a stray text); its self-test has a repeated piece
   drawn in the accent, a stray word after the names and a chip, each firing.

### The card is no larger than main's (the user, 2026-12-28)

The user saw the card grow: "How did the card get bigger? Didn't I ask you to have less information in it?" (user_words.md, 2026-12-28T15:12:08Z). The head now
has a profile of the card's own sizes (`head_of(species, card=true)`, one path with the preview's): the title in the card's 20 px (main's), the names and the
formula each a line of the card's pitch, the formula ONCE (a compound with no real diagram has no picture box), the box only for a real structure and no taller
than its drawing needs with its margin (at most `CARD_BOX_H`), and the card is main's 300 px wide with main's 14 px pad (the box's width 272 = `CARD_BOX_W`).
The page's head and the preview's are as they were. Main's size of every compound's card was MEASURED first (a temporary case `MEASURE name card sizes` in a
worktree at origin/main d82d42554c, never committed; run 52323629560, 374 compounds): `native/tests/data/name_card_sizes_main.json`; the case `name cards:
... every compound's card is no wider and no taller than the card main drew for it, and its formula is written once` holds all 374 (the largest height against
main's 0.92, crystal_violet_carbinol; no compound exceeds; every width equal) and that no text of a card is drawn over 20 px.
Restored: main's jar case (`an item under an open card ...`), word for word (the card no longer covers the jar's whole middle); `test_structure_cards.cpp`'s box
width is `CARD_BOX_W` again; its height is "at most `CARD_BOX_H`" where main's was "equal to it" (the box is no taller than its drawing needs: the user's words
above); the HV1 case's width is 300 (main's), and its comparison with the preview is over the head's texts (the preview, the page's head, repeats the formula
large in its box). Dropped with it: the flask case, the covered-middle claims of places 8 to 10 and the part_seen break (the jar case runs as on main).

Two small mends after the Judge looked at the pictures: the title's room above it is 7 px less (its baseline is 35 px under the card's top, as main's;
it was 42) and those 7 px stand between the formula and the box, so no card grows (the sizes case still holds for all 374, the largest height 0.92 of main's); the
case `name cards: ... carbon dioxide's card has its title no lower than main's ... and a gap between its formula and its structure's box` holds both. The
preview (`show_preview`) takes the same rule through the same flag (`tight`): a box only for a real structure, the formula once; it was a one-flag change, the
page's head is not touched, and the preview's own cases pass as they were. The user's words, word for word (user_words.md, 2026-12-28T15:12:08Z): "How did the card
get bigger? Didn't I ask you to have less information in it?" Not re-pictured by a window: the spacing is held by the geometry case (a picture of the carbon dioxide card was retaken once, see the report).

### The made-of line's overflow (found in the pictures, mended in this stage)

The pictures of the card (`~/Library/Caches/chem-game-v2/wip/s1699pics/`) showed methyl orange's "made of carbon, hydrogen, nitrogen, oxygen, sulfur" with
"sulfur" outside the card, and "made" alone on a line. Cause: the line's runs were joined by an em's gap and by glued commas, never by a space, and the wrap
(`typeset::wrap`) breaks only at spaces, so everything after "made" was one unbreakable unit, wider than the card's inner width. Mend (`name_cards.cpp`): a
space run after each comma, where the line may break; "made", "of" and the first name stay one unit (no space between them). One rule: the card's inner width.
New cases (names end `(Stage 1699)`), written first and failing on the code before (early remote run 52317680740: "sulfur" ends at 699 px, the card's edge
at 670): `name cards: ... a compound of five elements has every text of its card inside the card ...` (methyl orange, nickel sulfate tetrahydrate, malachite,
at a person's pace; `check_HV1_inside`) and its self-test `name cards: HV1's second clause fires ...`. Changed assertion:
`structure cards: ... a card's "made of" line puts commas between the element names ...` (Stage 1423) joins the runs' texts to "made of aluminium, sulfur,
oxygen" and skips the one-space runs after the commas (they are no word); its comma count (2) is as it was.

### The review's mends (fbd1cdf86, request 1889)

- The calculator's caption under a product list said "press one to open its card, and then it is met": now "its page" (`ui_predict.cpp`); the calculator
  case holds the DRAWN words (and that "open its card" is not drawn).
- A press on a grey product opened its page and `open_page` threw the prediction away (and `page_back_to` again): BACK came to an empty calculator.
  Now a page left for another keeps its calculator (`Ui::Impl::PredKept` in `page_trail`: the fields typed, the second substance, the search, the
  answer or the job running) and BACK restores it, the product drawn as a met name where it stood (GAME_SPEC §13.32 says so). Tested at a person's pace in
  `test_calculator_screen.cpp` (press the grey product, the page opens, back: the answer, the second substance, the minutes typed are as left and the
  grey name is gone) and in `test_reference_body.cpp` (the tab's and the notebook's cases, which had stopped at the press).
- The card's formula was laid at 18 px (`CARD_FORMULA_PX`) and drawn at a literal 20 by `paint_page_part`: it now draws at its part's size (the page's
  head sets 20 itself, so its pixels do not move); the sizes case holds the formula at 18 and the title at 20 (no 20.01 allowance hiding it).
- `data/gestures.json`: "name_card" said "press a substance's name to keep its card open" marked "click name": the click on a compound's name opens its
  page, so that is the new row "compound_page"; "name_card" is now "rest on a compound's name to read its card, and let it go with Escape" (mark "key
  escape"); the family "card" stays a read family (no script presses it: the card's body cannot be pressed by the hand CLI); the scripts that clicked a name to meet it (`compendium_page`,
  `compendium_page_scroll`, `element_slot`, `element_card`) rest on it instead, and `reference_row` says what its row's press says. The body of a card
  cannot be pressed by the hand CLI (`name_at` names the bench there): the pin by a press on a card's body stays held by `test_name_cards.cpp` only.
- Renames (no check dropped): `reference body: with the notebook and the tab both showing the page, a grey name pressed in the notebook opens its page
  (Stage 1649)`; `pages: at a person's pace, a press on a name opens the compendium on that substance's page (Stage 1295)`; `structure cards: ... its formula
  above it, the box as tall as its drawing needs (Stage 1423)`; `calculator screen: ... opens a grey product's page, comes back to the answer as it was and
  writes it to the notebook (Stage 1404)`. The structure box's height is now asserted equal to what its drawing needs, not a range.
- `docs/ARCHITECTURE.md` and this document's "What is built" and "Tests" no longer say a 320 px card with 12 px pads: the card is main's 300 px with 14 px pads.

### The second review's mends (bfdd7a336, request after 1889)

- A press on the page's OWN substance (its answer's equation names it as a `name:` word) skipped the trail but still cleared the fields and ran
  `pred_reset()`: the answer, second substance and conditions were lost. `open_page` now returns at once when the page asked is the page shown. Test (in
  the calculator's person-paced case): the press on the first reactant's name leaves the answer text, the "with" and the minutes as they were; it failed
  with the return taken out (the answer gone).
- A running prediction kept on `page_trail` was joined (`~Job()`) by every `page_trail.clear()`: a frame stall. Every clear goes through
  `Impl::trail_clear()` (`ui_predict.cpp`), which moves each kept job into `pred_dropped` ("never waited for"). Test: a job held (`hold_predictions`)
  on a page left for another; the strip's press returns within 10 s while the job still runs (a thread presses and is waited on; the hold is released
  after, so a joined job cannot hang the run); it failed first (the press did not return) with the direct `clear()`.
- The gesture rows said Escape lets a card go; it only unpins. "name_card": rest on a compound's name (the card's element words, which only an open card
  puts on the screen, are listed: `says symbol Cu`), move off it, and after two seconds they are gone (`not symbol Cu`); its one mark, `key escape`, is a last Escape with nothing pinned (the
  gate wants a counted action; Escape does nothing there, and the row does not say it lets a card go). "compound_page": the screen has none of the page's calculator before the click and its text after it. The hand CLI cannot see the card as one
  element, only its words.
- The sizes case holds the title at 20 px where the title is short (20 characters or fewer; at least 100 compounds are held to it); a long one is shrunk
  to fit its line, and the loop above holds every text at 20 px or less. The headers of `ui_predict.cpp` and `test_calculator_screen.cpp` now say a press
  opens the page.

## Cases that pass on the base (Stage 1697)

passes on base: preview: PG3 fires on a title in the accent, a bold title, a scientific name or a formula piece drawn as a met one is (INK), a missing name, a repeated piece in the accent, a stray word after the names, a chip and no text (Stage 1691, Stage 1699): a self-test of `check_PG3`, a function of the test file, on synthetic traces; it holds the changed check (a chip now fires) and needs nothing of the stage's code.
passes on base: name cards: at a person's pace, the card is held while the pointer travels to it, pinned by a press, and once let go and left fades out with no frame's jump (Stage 1254): its changed part pins the card by a press on its body, which main does too (main also pinned by the word's press, the part dropped); every other assertion is as it was.
passes on base: name cards: HV1 fires on another species' name, a phase chip, a property's label, the "open the page" line, a title missing and a click that opened another page (Stage 1699): the self-test of `check_HV1`, a function of the test file, on synthetic traces; the check on a real card is the case before it, which fails on main.
passes on base: name cards: HV1's second clause fires on a text past the card's edge, a text below it and a "made" alone on its line (Stage 1699): the self-test of `check_HV1_inside`, a function of the test file, on synthetic traces; the check on real cards is the case before it, which fails on the code before the mend.

## Runs

- A1's test on main: `make fail-first` run 52282337006 (`run/stage-1699-fail-first/c8d59accd`, main at 276da7ed1): failed at the case named; Part A
  alone passed on the runners, run 52282488194.
- Before the review's mends: the 45 files that touch name cards, hover or focus (`grep -l 'name_card\|hover\|focus\|names_press\|open the page\|preview'
  native/tests/game/*.cpp`), one remote batch, run 52290008598 on `ba9cd2710`: passed (24.6 min); `make fail-first` run 52289986460; gate run 52290185826
  (835 reached tests not run); the a11y run 52294358363 passed.
- The flask case's break: `part_seen` made to return false on the temporary branch `stage-1699-break` (deleted, never merged), `make remote-check
  LSF=test_name_cards.cpp`, run 52300899954: the case failed at `REQUIRE( hand.ui->locate("item:flask", lx, ly) )` (test_name_cards.cpp:635); the
  intact code passes it. (A first try with a `LTC` filter, run 52299598268, matched nothing and proves nothing.)
- After the card was made no larger than main's (code tip 5e347c1c6, main at d82d42554c with Stage 1703): the 45 files that touch name cards, hover or focus,
  run 52327597705, passed (24.6 min); the a11y run `lab_tests.(a11y.(1|3|10)|a11y_twins.3|secret_log.(2|3))`, run 52328032068, passed; the commit gate, run 52327613974:
  ok (861 reached tests not run: left out is not passed); `make fail-first` run 52327563559: the overflow case, the sizes case, the spacing case and the HV1 case
  failed on main, every other changed case failed or has its line above. The sizes case against the earlier 320 px card (a temporary branch, deleted): run
  52326340368 failed with "acetate_ion: width 320 over main's 300". Earlier runs of this stage (45 files 52301621785, 52290008598; gates 52308825867,
  52318607505) judged the larger card and are void.

## Not done and not proven

- "The page preview should not overlap the info card" (the user, 2026-12-27) is OWED WITH S3 (the info card: Screen's). The vessel's info card is drawn
  only while the pointer rests on a vessel, and no name spot exists inside it yet; a name card keeps the placement rule it had (beside the panel it is
  read in, or off the vessels on the bench), so it cannot open over an info card today. Once S3 puts name words in the info card, its rectangle
  (`hud_cards`) must be added to `open_card`'s obstacles. This stage does not hold the sentence; no test claims it.
- Pictures of the card were made by `LAB_SHOTS=<dir> make pass-cost PLAY=<play>` (Godot under the GPU lock; its second phase opens a window for a few seconds):
  carbon dioxide, methyl orange, nickel sulfate tetrahydrate at the screen's foot, in `~/Library/Caches/chem-game-v2/wip/s1699pics/` (scratch plays, not
  committed). No dye's structure is drawn on a card (bonds under 16 px: the formula alone, Stage 1423's rule), so "the biggest structure the card draws"
  is not pictured. No person has yet looked at the card in play; the head's height varies by species (about 190 to 285 px).
passes on base: structure cards: at a person's pace, a card's "made of" line puts commas between the element names, none in a name's box (Stage 1423): its changed part only skips the one-space runs after the commas, which main's line does not have; the claim (commas between the names, none in a name's box, two commas drawn) holds on main.
