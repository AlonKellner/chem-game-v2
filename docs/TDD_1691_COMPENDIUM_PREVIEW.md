# TDD 1691: a page's preview, and a page for every species

Session Year1, S4 of the Inbox-approved screen-information redesign (q1792), Screen's design as confirmed by the Judge. GAME_SPEC §13.28
("A page for every species", "A page's preview"), §18 PV1 and PG3. No kernel or lab behaviour changes and no record moves (the lab's digest does not
read the compendium).

## What is built

1. **The preview.** `Ui::show_preview(species, x, y)` (shut with ""), `Ui::preview_rect(x, y, w, h)`. A card of the species' page's head, drawn by the
   page's own code: `Lay` (`ui_compendium_page.cpp`) holds the functions that lay a page's parts (`head`: names, formula, phase, state and labels;
   `picture`; `facts`), `page_now` lays the page by them and `preview_now` lays the preview by the same three, with the body (the other states, "made
   of", the calculators, the prediction, the reactions seen, the sources) left out; `Impl::paint_page_part` draws a part, called by the page's loop and
   by `paint_preview`. There is no second drawing path. The card is `floating_card` (Stage 1652: no shadow), 320 px wide, 12 px inside; its picture
   at most 120 px; its first three properties (no heading, no source marker); the phase, state and label chips are drawn as plain outlines (a card is no
   button). It fades in and out as a name's card does (`cards::share`, NC1), is moved to lie whole on the screen, and is painted after the names' cards.
2. **The unmet look.** A species not in the memory's `met` is laid with its names in `cards::UNMET` (grey, `0xa8aeb5`) and plain: the title (as the
   predictor's calculator draws a name not yet met, whose constant moved to `lab/name_cards.hpp` for both), the scientific name and the formula; its
   facts (physical data, not names) as any page's. A glance meets nothing.
3. **A page for every species.** The rule was already general: `page::substance_page` and `Impl::open_page` need only that the table has the species;
   what limited pages to the met was the list (rows of `memory.met`) and the door (a name's card only for a name shown). The rule written down
   and swept: every species with `compendium::keepable` (the table has it and it is no vessel's own wall: 370 species; the test sweeps them and says the number has a page; a retired formula unit (`sodium_chloride_aq`, which a layer holds as its ions) is kept too, as the compendium's list has it.
   Opening a page meets the species (one rule, as before: "a page read is a card read"; decided with the Inbox: it stays one rule); so the unmet look is a preview's, and a page's is the same
   look only for a page laid before it was read.
4. **A secret bench keeps the compendium's list, and a preview tells nothing.** `Impl::meet_frame` (the hand's vessel's contents are met each frame, and
   so listed in the compendium) named a secret vessel's contents while `ui_readout.cpp` and the rest of the screen withheld them: it now skips a vessel whose
   bench keeps its contents (`lab_view.secret && limits.hides(id, "contents")`; after the bench is solved the latch lifts it). The preview was first
   refused for the species a secret vessel holds; the review found that the missing card is itself the tell (shown for every other name), so it is shown
   for ANY name, a preview holding only general facts of a named species and a hover being asked only of a name the screen already shows. Decided
   with the Inbox: the `meet_frame` fix stays, the preview's refusal is gone.
5. **A card is an entry.** As a name's card is, each preview is an entry (`Impl::Preview`) with its own share: `show_preview(B)` with A shown shuts A
   (it fades out from the share it has) and starts B from nothing; A shut and B asked for within A's fade does the same; A asked for again within its
   own fade turns back from its share and is moved to the end of the entries (painted over B, which goes on fading; `Ui::preview_rect` gives the
   card shown before one shutting). A card is a species at a place: the same species asked for at another place (a name hovered at two words) shuts the
   first where it stands and begins a second from nothing, so no card crosses the screen in a frame (the place is the name's anchor: a caller gives it
   the same each frame). `Impl::preview_moving()` (a card not at the end of its fade) is in `at_rest()` with `names_moving()` and the
   others: the Godot host runs the lab on a thread and `Ui::frame` returns through `keep_frame` before the clock advances for a screen at rest, so a fade
   not counted crept over many batches (Stage 1663's comment in `ui_impl.hpp`). `Ui::preview_share(species)` gives a card's share, for the tests.
6. **What fits a card.** A name, a scientific name, a formula or a chip wider than the room is set smaller to it (`Lay::head`'s `fit`, the page's
   `Formula` and large formula in `paint_page_part`: the page's own, unchanged where it fits, as the notebook's pixels are pinned); a state chip that
   does not end its row begins the next; a preview keeps the properties whose label ends before the value's column and whose value ends in the card; a
   structure whose bonds would be under `MIN_CARD_BOND_PX` in the card is left to the page (the formula large), as a name's card has it. The first
   run of the sweep found each of these: the card's text outside its rectangle (RB1) for "copper(II) sulfate trihydrate", "aluminium potassium sulfate
   dodecahydrate", a long solubility value and a structure's atom.

## Runs

- The first round's tests alone, against a stub of the two functions (`b37f44fc5`): remote run 52225133493, five of eight failed, each at the check it names
  (no preview card; the secret test: `CHECK_FALSE(has_water)` failed, the contents of the held vessel on a secret bench listed in the compendium).
- The review's round (`make review` of `ecb2f5275`: a blocker, three majors). The new tests on the code as the review read it (only a shim of
  `preview_share(species)` added): run 52239145795: the species change failed (`b.front() < 0.2`: the new card stood at once, NC1 failed on both
  cards), the secret-bench preview was refused (`REQUIRE(g.shown)`), and the new PG3 failed on 152 species (a structure's atoms, drawn in the atoms'
  own colours, were counted as names: the check now reads the head, the texts before the phase chip). Run 52240591510, the same code, the test of a
  frame kept while a card fades (the demo bench heating on a thread, unwaited, frames of 1/120 s): the card never came to its whole in 120 frames, and
  never went (`in > 0`, `out > 0`), and the species change failed again. The new PG3 on the fixed code with the head's unmet ink removed from the scientific
  name and the formula: run 52239043609, 370 species failed it, the only other failures the tests of the same ink.

- The second review's round (a major, four minors): the tests alone on the code as reviewed, run 52246524859: A, B, A again failed (the rectangle
  given was B's, a card shut; A painted under B), and the same species at another place failed (the new card stood at once, NC1). The six benches of the
  secret test (open; secret; a rule hiding only pH; a rule covering the jar only; a rule covering the flask; secret and solved) passed already: they
  hold what the `meet_frame` guard depends on.

## Not done

Wiring the hover cards: no card calls `show_preview` yet (Screen's). A press on the preview does nothing.

## Tests (`native/tests/game/test_compendium_preview.cpp`, names end `(Stage 1691)`)

Made first, against a stub of the two functions (run in the notes below). Each test names what it can fail on:

- the card look and the head (PV1): for copper(II) sulfate, water and calcium carbonate, the page opened in the reference tab, the preview beside it:
  each preview text a text of the page in the same face, no body text, each command within the card, a rounded rectangle with no shadow then a rounded
  edge, one to three properties, the title the list's first name; shut, the card goes. PV1's self-test: a body text, a text the page lacks, a
  command moved out of the card.
- the unmet look (PG3): a species not met has its title, scientific name and every piece of its formula grey and plain (`check_PG3`, given those names from
  `substance_page`), a met one's title in the accent and bold, `met_substances()` unchanged by the glance; PG3's self-test: each of the first five texts
  drawn bold, then in INK (a met name's), the title in the accent, a piece of the formula missing, an empty card.
- a card changed to another shuts the first as its own entry and starts the second from nothing (A then B, and A, "", B): each card's share frame by
  frame is read by NC1 (the fade out backwards, a fade in); a frame is kept while a card fades, threaded and not (the fade is whole, and gone, within 20 frames).
- the card at the screen's foot and right edge lies whole, and its share, frame by frame in and out, changes by no more than NC1 allows.
- the sweep: every keepable species has a `substance_page` with its names, formula and facts each sourced (PG1), and a preview in the unmet look
  within its card; none met by being glanced at.
- the sweep at a person's pace: a name's card for each of them (a name in `show_text`, the pointer onto it, its "open the page" pressed) opens its page
  and meets it.
- the hand and six benches (an open one; a secret one; a rule that hides only pH; one covering the jar only; one covering the flask; a secret one solved): the
  flask's water is met by holding it on all but the secret one and the rule covering the flask (nothing met there); a preview of what the flask holds and of
  what it does not shows the same way (whole, the unmet look where not met) on all.
- A, B, A within A's fade: the rectangle is A's, A is painted over B, B fades out under it; and the same species at another place: the first fades out
  where it stands, the second begins from nothing (NC1), and no card is drawn anywhere else.
