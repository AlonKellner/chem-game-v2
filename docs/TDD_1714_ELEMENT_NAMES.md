# TDD 1714: an element's name opens its page, as a compound's does

Session Year1 (a builder for it), stacked on Stage 1712 (the tables tab, where `open_page` lands: this stage only calls it) and Stage 1699 (main).
GAME_SPEC §13.26 ("What it says"), §13.28 ("Opened"), §18 HV1. No kernel behaviour changes and no record moves (the digests do not read the name cards).

## The user's words (user_words.md, 2026-12-28T21:39:05Z)

"If clicking on a compound's name always opens their compendium page, then I want the same for element names. Also the hover should open the element card. And
finally, I want the pages to open to the right of the screen as a sidebar, in the place where details are today and are planned to be removed."
(The sidebar part is Stage 1712's.)

## What is built

- `Ui::Impl::names_press` (`ui_name_cards.cpp`): a press (or Enter, which is the focus's press) on an `element:<symbol>` word opens `element:<symbol>`'s page at once
  and pins nothing, by the line that opens a compound's (Stage 1699). Wherever the word is drawn: a compound's "made of" line (level 1), a compendium list or page,
  a table, a text of a tutorial, a bench's name word. A periodic table's slot is the table's own door (Stage 1411: `pt_at_screen` is asked first, so a slot press
  opens the page as before).
- `card_laid`: the card's "open the page" line (`page:open:`) is gone; an element's card was the only one that had it. A rest on the name still opens the card
  (`ELEMENT_CARD_W`, the tile, symbol, number, weight); a press on the card's body pins it, Escape lets it go (unchanged).
- The `page:open:` handlers (`names_press`, `names_shown`, `Ui::locate`, the tree) are gone: nothing draws the word.
- The card is no larger than main's in either size: the only change is that its last line (13 px) is gone, so its height is less and its width (250 px) equal.
  No measuring case was run (main's element cards were not redrawn: nothing is made larger).
- `data/gestures/element_card.txt`: rests on copper in malachite's card, checks the page's heading is NOT on the screen, clicks, and says the heading
  (its button "on the periodic table", which only an element's page has; a heading is told by no element of the tree, so the script's first words, the page's heading, could never be said: found by running it, since the gate leaves the gestures' shares out by their time). Its row's words say "open its page".

## What Stage 1712 left, taken here

Its last review (PASS, one major and three minors, each answered "left" to this stage) and two older debts:

1. (major) A rest on the open tables panel over a vessel hidden beneath opened that vessel's card. `Impl::on_tables(x, y)` is the one question "is this point on the open
   panel", asked by `Ui::pointer` (the thing pointed at, an area's outline), `hud_hover_follow` (a card's bar, a card, a thing), `chips_hover` and `tap_stand_frame`.
   `hud_items` leaves out a thing whose middle lies under the panel, so a chosen vessel hidden there shows no card out from behind it; a card beside the panel is laid
   clear of it (`Impl::card_room`: the vessel's card and the burner's), on its thing's other side where it must.
2. `tables_escape` puts the keyboard's focus on the handle only where it was shown; else none is shown, and an Enter or a Space after it is not the handle's.
3. The Escape list's test opens every one of the list's takers by a hand's way: no name is owed any more, and one added to the list without an opener fails it.
4. `CoverOpened` and `CoverClosed`, sent by no screen code, are out of `lab/right_panel.hpp`; the seeded sequences set `covered` before each event, as the screen does.
5. Round 4's minors 5 (a prediction made is no longer typed into) and 6 (the reactions' scroll ends with the last one whole) have their tests.
6. The details' card pinned before the panel opened is not put back when the panel shuts: that is the rule of `lab/right_panel.hpp` ("what was replaced comes back only
   when asked for again"), so nothing is owed there.

| mend taken out | test (`test_tables_front.cpp`) | the failing line |
|---|---|---|
| `on_tables` answers no | `a rest on the open panel over a vessel hidden under it ...` | `:435`, frame 6 of the rest (and Stage 1712's two cases, `:189`, `:209`) |
| `on_tables` answers no | `a chosen vessel hidden under the open panel ...` | `:468` |
| `card_room` gives the screen's edge | the same case | `:471` (the card from 1220 to 1792, the panel from 1340) |
| the focus always shown | `Escape shuts the panel for a hand on the mouse ...` | `:488`, `:491` (Enter opened the panel again) |
| the made prediction's term out of the list | `a prediction made is no longer typed into ...` | `:533`, `:539` |
| the 6 px out | `the reactions scrolled to their end ...` | `:586` (strength 146 of 255) |

### After its first review (354e5d9db) and the Judge's word on request 1934

- A vessel's card is always whole on the screen and clear of the open panel. Where neither side of the vessel has the card's room (a view zoomed in) it stands at the screen's left edge or the
  room's right, whichever hides the less of the vessel; a burner's card likewise is moved in from the right.
- A vessel whose middle lies under the panel and whose side stands in sight keeps its card: chosen, while 16 px of it are seen; under the pointer, while any is.
- `test_tables_round3.cpp`'s Escape list: a taker that lies over another is named with it (`UNDER`: the chips and the pour menu, each over the vessel in hand: one Escape more); every other
  leaves nothing open after its own.
- An element's name on a compound's card BESIDE the open panel is pressed at a person's pace: a case of its own.

| mend taken out | test (`test_tables_front.cpp`) | the failing line |
|---|---|---|
| the card's place as it was | `at 4x, a chosen vessel's card is whole ...` | the vessel 590 to 770, its card from -30 |
| hidden by the middle alone | `a rest on the part of a large vessel that stands in sight ...` | no card |

- Found in the pictures, a fault that came with Stage 1712 (`slide-shut-main.png`, `slide-supplies-main.png` in the ask's evidence; mended: `slide-*-mended.png`): on every frame of the panel's slide the lists' rules ran slanted across the bench to the supplies' handle, and with the supplies
  open straight through them: `onto_screen` took an x past 1920 for a shut panel's own space. The panel's commands (`panel_first` to `panel_end`) are the screen's
  own and go through as they are.
- A card that changes its side (as the panel opens or shuts, or as its thing passes the middle) slides there over `PANEL_SLIDE_S` (`card_slid`, the vessel's and the burner's): SM1.

| on main | test (`test_tables_front.cpp`) |
|---|---|
| fails | `every frame of the panel's slide has its lists' lines and words in the panel alone ...` |
| fails | `a chosen vessel's card that changes its side as the panel opens and shuts slides there ...` |

### After its second review (988c118c9: BLOCK, one blocker, two majors, one minor)

- The panel's range stood beside the draw list, as two numbers of the screen's: stale where the room is drawn flat (`paint_flat` puts the bodies in before the panel: the web build always, the desktop until
  its passes compile), and not seen for a pair's swapped half. It is the list's own now (`DrawList::panel_first`, `panel_end`), moved by `paint_flat` and swapped with the list.
- `at_rest` knows of a card on its way (`cards_sliding`), as of every other ease on the screen's clock.

| before the mend | test (`test_tables_front.cpp`) |
|---|---|
| fails: with the room flat, 4 lines over the bench on every frame of the slide | `every frame of the panel's slide has its lists' lines and words in the panel alone ... drawn by the pass or flat` |
| fails: the swapped half, and either half drawn flat | `a pair's two halves side by side ...` |
| passes: the panel's own slide, as long, keeps the frames from being kept short | `on a busy bench whose step outlasts a frame ...` (it fails on main, where the card jumps) |

The gate's three cases hold every third column. The sweep of every column (0 to 53) at whole view, 2x and 4x ran on the final code (8ca7209f02, its test alone changed, on no branch):
run 52484049036, 9 of 9 cases, 98 cards (46, 34 and 18), each whole on the screen, clear of the handles and of the panel; one of them had room on neither side. An earlier sweep by hand
had, at 2x, a card from 1195 to 1767 over the panel before the mend.

## Tests

New (names end `(Stage 1714)`), in `test_name_cards.cpp`:

- `name cards: at a person's pace, a hover on an element's name opens its card as before and a click on the name opens its page at once and pins nothing (HV1)`
- `name cards: at a person's pace, a click on an element's name in a compound's "made of" line opens the element's page and pins no card`
- `name cards: at a person's pace, Enter on a focused element name opens its page and pins nothing`
- `name cards: at a person's pace, a press on an element card's body pins it, and Escape lets it go`
- `name cards: HV1 fires on an element card's "open the page" line and on a click that opened another element's page`

HV1 takes elements in through `check_HV1` itself (the card's first text is the element's name, the page's title; no chip, label or "open the page" line; the
click opened `element:<symbol>`). The element card was NOT made the page's head through `head_of`: the element page's head is a title and a 120 px picture, the card
has its name, a 96 px tile and three facts: making it the head would change its look and the user asked only for the click and the hover. Named for the Judge.

### Existing assertions changed (the user's words above allow them; listed for the Judge's ruling)

1. `test_compendium_compounds.cpp:339` (case `compounds: at a person's pace, a compound's page tells its ...`, copper oxide's page to copper's): asserted
   `seen("page:open:element:Cu")`, a glide onto the line, `name_at == "page:open:element:Cu"`, a click. Now `CHECK_FALSE(seen("page:open:element:Cu"))` and
   `name_at == "element:Cu"` (the name, still under the pointer), the click; the page asserted after it is unchanged.
2. `test_compendium_compounds.cpp:541` (helper `to_copper_page`): the same lines, the same change.
3. `test_reference_pages.cpp:647` (the compendium's doors, puzzle and free lab): the same lines, the same change.
4. `test_reference_pages.cpp:699` (Stage 1613's case, a page left open into a puzzle without the periodic table): the same lines, the same change.
5. `test_compendium_pages.cpp:149` (helper `open_by_card`): for `element:` names, as for `name:` ones, it clicks the name under the pointer instead of
   gliding to the "open the page" line and pressing it. Used by `pages: ... Enter ... made of copper ...` (`open_by_card("element:Cu", ...)`, line 491) and
   the case below.
6. `test_compendium_pages.cpp:344-370` (`pages: ... a card opened at the screen's foot is moved up whole, a line taller, and its "open the page" is reached and pressed`,
   now `... and its name opens the page`): for the element it asserted `page:open:element:Cu` is seen, below the card's top and above its foot; it asserts
   neither card has a `page:open:` line (the compound branch's assertion, now for both). The card's place assertions (whole on the screen, moved up from its word)
   are as they were; "a line taller" in the name is no longer true of an element's card (it is as tall as its facts need).

7. `test_tables_round3.cpp` (Stage 1712's case `a name in the panel's page has its card, and the panel stays while the pointer goes to it; its element name opens`): its last part
   pressed the element card's "open the page" line. It now asserts no such line is there, goes back to the name and clicks it; the page asserted is that element's by name.
8. `test_tables_round3.cpp`, Stage 1712's Escape list and seeded sequences: as items 3 and 4 above (the list of owed names is gone; two events that no screen sends are gone).

Every other assertion stands. Nothing was dropped; the asserted Enter/Tab on a pinned element card were not in main's tests (only compounds').

## Cases that pass on the base

passes on base: name cards: at a person's pace, a press on an element card's body pins it, and Escape lets it go (Stage 1714): the card's body pins on main too (the case keeps that behaviour held as the word's press changes).
passes on base: name cards: HV1 fires on an element card's "open the page" line and on a click that opened another element's page (Stage 1714): a self-test of `check_HV1`, a function of the test file, on synthetic traces.
passes on base: tables front: a prediction made is no longer typed into: Escape is the panel's at once, though another prediction is still to make (Stage 1714): the mend landed with Stage 1712 without its test (its round 4, minor 5), and this is that test; it fails with the mend taken out (the table above, `:533`, `:539`).
passes on base: tables front: the reactions scrolled to their end, the last one stands whole, out of the fade at the panel's foot (Stage 1714): the mend landed with Stage 1712 without its test (its round 4, minor 6), and this is that test; it fails with the mend taken out (the table above, `:586`).
passes on base: tables round 3: Escape goes through the ONE list of what is open, innermost first: each that can be opened here is, and the panel stays until the last (Stage 1712): Stage 1712's case for a list that landed with it; this stage only opens the takers it had named as owed, and changes no taker.
passes on base: tables round 3: thousands of seeded sequences of events: at most one panel open, the last asked for the one open, nothing opens unasked (Stage 1712): Stage 1712's case for a rule that landed with it; this stage takes out the two events no screen sends and sets `covered` as the screen does, the rule unchanged.
passes on base: pages: at a person's pace, a press on a name opens the compendium on that substance's page (Stage 1295): only its helper's call changed (`open_by_card` lost an argument nothing read); it asserts what it did.
passes on base: tables front: at a person's pace, a rest on the part of a large vessel that stands in sight beside the open panel opens its card, though its middle is under the panel (Stage 1714): main hid no card at all; it holds this stage's own hiding to what is wholly covered, and failed on this branch before the mend.
passes on base: reactions seen: at a person's pace, chalk seen fizzing in acid is then on the page of each substance it takes or makes, and a name in it opens that substance's card and page (Stage 1488): only its helper's call changed (`open_by_card` lost its dead branch and the argument that branch read); it asserts what it did.
passes on base: reactions seen: at a person's pace, a row kept from a puzzle hiding what forms is named whole on every page once that puzzle is in progress's done (Stage 1488): only its helper's call changed (`open_by_card` lost its dead branch and the argument that branch read); it asserts what it did.

## Runs

- The sweep of every column: run 52484049036 (above), and before the second review's mends run 52475637381, the same 98 cards.
- Fail-first on 8ca7209f02: every case that passes on the base has its line above.
- The gestures' four shares (66 to 67 s each, 55 s the third: over a branch gate's limit, so the gate leaves them out): passed on this machine with the script as it stands.
- The reached test files on 0ec5def39f, before the second review's mends: run 52475493573, passed. The runs on the final code are in the ask.

## Not built / not proven

- The element's card is not the page's head (above). The sidebar is Stage 1712's.
- Pictures: a card beside the open panel at whole view and zoomed in, and an element's page opened by its name (the ask's evidence).
