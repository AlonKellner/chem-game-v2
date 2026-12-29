# TDD 1712: the tables tab, under the details' handle

Session Year1, S5's screen part (q1792). GAME_SPEC §13.1 ("The tables' tab" in §13.33), §13.27, §13.28, §13.33, RB1 (kept), SM1. No kernel
behaviour changes and no record moves: the lab's digest reads no screen state (the tab is the screen's; the lab's trace does not see it).

## The user's words (user_words.md, 2026-12-27T12:41:19Z)

"It's not clear how I should open the elements page, I can't see the option in the compendium, all I see in `reference` is `compounds` and
`solubility`, not even `compendium` or `elements`. In general, I don't like the design of the tables tab. It should not be part of the help tab, it
should be independent. I want it where `details` is today. I want to completely deprecate `details`..."

New words (user_words.md, 2026-12-28T21:39:05Z): "If clicking on a compound's name always opens their compendium page, then I want the same for element
names. Also the hover should open the element card. And finally, I want the pages to open to the right of the screen as a sidebar, in the place where
details are today and are planned to be removed." The sidebar is this tab (`open_page` calls `open_tables(1)`); element names come in the next stage.

`details` stays until Screen's S8. The old `reference` tab of the notebook stays and works as before; a next stage removes it (the split of 1712, as
Year1 and the Judge settled it after the first look).

## What is built

1. **The handle and the panel.** `Drawer::Tables` (`ui_impl.hpp`), its handle `booknote:tables` on the right edge directly under `details`' (y 440..552),
   its panel `TABLES` in the details' place (520 x 920, a floating card), opened by a PRESS only (the handle's, Enter on it, or a page that opens it pinned; a rest of the pointer on the handle opens nothing: item 10)
   and slid in over `PANEL_SLIDE_S` by `drawn_share`, shut by the handle, Escape or the notices. Unlike the other panels it has no x-space of its own (`space_of` is 0):
   it is laid in the screen's own coordinates, so `to_panel` leaves it alone.
2. **Two rows of buttons** (`src/ui_tables.cpp`, a file added; no header): "compendium": elements, compounds, reactions; "reference tables": densities,
   solubility, dyes, metals. A button only where its page is given (`ref_given`), named `tables:<word>`; a press shows that page in the panel.
3. **The panel hosts Stage 1649's body** (`paint_reference_body(ref_tab_rect, page)`): the elements' table, the compounds' list and pages, the reactions
   (`Impl::paint_reactions`, extracted from `paint_reference`, windowed, scrolled and edge-faded in the panel; the notebook's pixels are the same) and
   the four tables (`ref_list()` is host-aware: the notebook's 744 px at its 1010). The wheel and the trackpad scroll the host under the pointer.
4. **Every press that opens a page lands in the tab**: a name's press (`open_page`), the calculator's "compounds" link, an element's name, a given
   page (`ref_open_given`) all call `open_tables(page)`: the tab opens pinned on that page. The old notebook tab opens only by its own tab and doors.
5. **In the panel host only**: the small "periodic table" and "compounds" door buttons are not drawn, pressed, named or Tab stops (`doors_dropped()`);
   the empty band between the chips and the "A" is closed (`panel_list_top()`, eased over `FOCUS_FADE_S`). The notebook's pixels do not change.
6. **The keyboard**: Tab reaches `booknote:tables` in the details' ring; the buttons are Tab stops of the group `reference tab` (as the handle); Enter on the
   handle pins its panel; Escape shuts it (`ui_a11y.cpp`). Focus alone does not open the panel (a panel opened by focus took the notebook's stops from
   the ring in four existing tests: the Tab-order failures of the first run, which were this stage's bug and are mended in the stage, those tests untouched).
   The first gate found two more (verify_keys.divider, .manometer): the focus moves the pointer onto the focused element, and the pointer's rest on the
   handle opened the panel, which put the ring round the panel and the Storage's for ever. The pointer the keys leave on a handle opened no panel (`kb_still_px/py`); since item 10 no rest opens the tables at all, and those two members only keep the keys' focus from opening the other booknotes.
   Test: `tables tab: Tab round the ring comes to the bench's squares and the outbox ...`.
7. **The teardown mend** (the first commit after 1699's merge, from its review): `Ui::~Impl` ended a running prediction after members declared later than
   `page_trail` (`pred_held`, `sources_read`) were destroyed; it now ends every job (`page_trail`'s, `pred_job`, `pred_dropped`) first.

8. **The review's mends** (`make review` of 0338274a89, BLOCK; each with its test, `test_tables_review.cpp` unless said):
   - The tables' foot, the dyes' and metals' notes and a low row's source box are placed by `ref_dh()`, the host's height, not the notebook's 1010 px
     (`test_tables_tab.cpp`: each table's foot within the panel, RB1).
   - `tables_press` clears the trail through `trail_clear()` (1699's rule; `test_calculator_screen.cpp`: a held prediction, the panel's two buttons) and takes
     presses by `hit_open(Drawer::Tables)`: sliding shut, nothing of it is pressed and `tab_covers` covers nothing (test: no press taken while it slides shut).
   - The Escape that shuts the panel is `Impl::tables_escape`, called in `Ui::key` after the other keys and recorded in the journal (a replay's panel shuts
     with it); it comes after what else in view takes Escape: the experiments' list, a source box, the search, a calculator's field, a page's back (tests for
     each; so from a page, one Escape goes back to the list and the next shuts the panel).
   - With the debug view open the panel's presses are its own (`to_panel` leaves a point of it alone; `panel_over` asks it before the details; `open_tables` closes
     the debug view as the old `open_page` did); the clock's menu stays over it.
   - The compendium's body (page 1) is painted by `paint_tables_pages` by `ref_share(1)` like the other pages: a page change fades list and table, no frame's
     jump (SM1; test frame by frame).
   - `Ui::Booknotes::drawn` carries the tables' third share (a screen placed while the panel is open starts it open; test); `TABLES_BUTTONS`, used nowhere, is gone.
   - The tests of the buttons for densities and reactions assert what only those pages draw (a density row; a reaction's equation); the reactions' name
     door is not claimed: the reactions' page draws plain text with no name spots.
   - The lesson-return test asserts the card's place after the return as well as its step: a lesson's card has no scroll of its own to restore.

9. **The second review's mends and the Judge's rules** (`make review` of 899a4ac09a, BLOCK; tests `test_tables_round3.cpp`):
   - **One panel at the right** (superseded by item 10: the notices and the tables lie on one place and `lab/right_panel.hpp` decides which is open).
   - **Escape by one ordered list**: `Impl::escape_takers()` (`Ui::escape_takers()`), innermost first: the relabel field, the ring, the tutorial author's field, the
     inspector's, the author's name, the experiments' list (`menu`), tubing laid, the supplies' or storage search, a page, the compendium's search, a source box, the prediction's and
     the report's fields, the planner's, the calculator's and the note field (each only while the notebook shows it: a field clicked and the notebook shut is no field in
     view), the pour menu, the part or goal editor, the brush, a line, probe, camera frame or part in hand, the chips, a vessel in hand. `tables_escape` is the last of
     them. The test goes through the whole list by itself: every name in it has a hand's way to open it in the test or is named OWED there, and a name in neither
     fails; a count of the places in `ui_*.cpp` that name `KeyEscape` is pinned, so a new taker not put into the list fails it.
   - **A name's card belongs to the panel**: `Drawer::Tables` is in `open_card`'s, `label_covered`'s and `next_under`'s lists of panels, so `name_holds(Tables)` holds the
     panel while the pointer is on the card or on its way (Stage 1254's rule for the details).
   - **A page to a table, one ease**: the compendium's body, going out while another page comes, is painted as the page it was (`paint_page_one`), so its page fades
     out as any page does, with no list drawn in its place.
   - **OWED, left out to keep the pass short** (the user's words are met without them): (a) the details' pinned card is not put back when the panel shuts (`open_tables`
     overwrites `right_notes.pinned`; the card comes back by its handle); (b) in the panel the last reaction at the end of the scroll is at 57 % strength (its line stands
     6 px past the fade's edge); (c) the tests of the Escape list have no hand's way to open: the relabel field, the ring, the tutorial author's field, the inspector's, the
     author's name, tubing laid, the prediction's and the report's fields, the planner's field, the pour menu, the part or goal editor, a brush, a line, a probe, a camera frame,
     a part or a vessel in hand, the chips; their entries in the list are read from the code of `type()`.
   - **Changed existing assertions of this stage's own tests**: the two review-1 cases `a page change in the panel is eased ...` and `sliding shut ...` were hollow (the first sampled
     after the fade, the second could not fail) and are replaced by the cases of `test_tables_round3.cpp`.

10. **The third review's findings and the Judge's direction (round 4)**: the findings were three cases of one kind, and are closed as the kind.
   - **Which panel is open is ONE small function** (`lab/right_panel.hpp`, `next(State, Event)`): events are the handle pressed, a page opened from anywhere, the notices
     pressed, Escape. The last asked for wins whatever is pinned (the notices pressed unpin the tables: the first finding, the menu opened by a rest with the panel pinned
     showed the notices one frame); a page opened always pins the tables; what was replaced comes back only when asked for again. `Impl::right_event` is the one writer of the
     tables' pin and the notices' flag (handle press, `open_tables`, the notices' button and close, Escape, and `open_page` for a page opened from a card beside the panel).
     Other writers of the notices' flag (the notebook opening closes them, the debug view, a resume) are other panels' events and unchanged.
   - **The hover-opening is CUT** (the Judge's choice, taken because the findings were all in hover and pin together): resting on the handle opens nothing; the panel opens by a
     press (the handle's, Enter on it, or a page that opens it pinned) and shuts by the handle, Escape or the notices. The panel eases in and out on a press (`booknote_press`
     does not snap the tables' share as it does the cabinets'). With no hover state the finding of a page opened from a card beside a panel open by hover only (3) has no
     case left: the panel is pinned already; `open_page` pins it anyway. The three tests of resting (fresh bench, slide, pour clear) are rewritten for a press and a rest that opens nothing.
   - **Presses**: `tables_press` is asked first in `Impl::press`, in SCREEN positions (`screen_px`, `screen_py`), not the room's after the zoom. The property test (the panel
     over the battery bench's jacks and clips, at 1x and zoomed 2.5, a press on every 40 px of the panel and on every tool under it, then a press on another tool) finds the
     lab's save unchanged. It does NOT fail with the old order put back (checked: N3 below): the jacks under the panel are protected earlier in the press, so that finding is a
     property held and tested, with no mend of mine to show failing; the order is kept as the Judge asked.
   - **The notebook's own densities row** turns the notebook to the page as before and opens no panel (`open_page`: the notebook's reference tab, not hosting).
   - **Minors**: 5 (the prediction field is open only as `type_predict` takes it) and 6 (the reactions' scroll ends 6 px longer) are one line each, no test (a test of each: Stage 1714);
     8 the source markers are REQUIRED (the review's densities case, and at least two of the four tables of the RB1 case); 9 the comment names `test_tables_round3.cpp` and the entry is
     the experiments' list.
   - **Tests**: `tables round 3: the clock's menu opened by RESTING ...` (the first finding, with the tables pinned), `thousands of seeded sequences` (3000 sequences of the four events
     on the one function: at most one open, the last asked for open, nothing opens unasked), `seeded random presses at a person's pace` (six seeds of eight presses on the real screen),
     `a rest on the handle opens nothing`, `the panel open over the lab ...`, `a row pressed in the NOTEBOOK's own densities table ...`, and the card test now presses the card's door to its page.

| mend (round 4) | taken out as | test | the failing line |
|---|---|---|---|
| the notices pressed unpin the tables | `State.tables` kept | `tables round 3: the clock's menu opened by RESTING ...` | `test_tables_round3.cpp:471`, `:475`, `:476` |
| the notebook's row as before | the branch out | `tables round 3: a row pressed in the NOTEBOOK's ...` | `test_tables_round3.cpp:636` |
| a rest opens nothing | the rest's skip out | `tables round 3: a rest on the handle ...`, `tables tab: from a fresh bench ...` | `test_tables_round3.cpp:487`, `:488`; `test_tables_tab.cpp:88` |
| the press eases the panel (SM1) | `panels_slide(1e300)` for the tables | `tables tab: at a person's pace ...` | `test_tables_tab.cpp:144` |
| Escape through the one function | `hover = None` only | `tables review: ...` | `test_tables_review.cpp:20`, `:66`, `:92` |
| the panel's press first | order put back | `tables round 3: the panel open over the lab ...` | does not fail (see above) |

11. **Round 5, the leftovers of the cut** (`make review` of 945e8a143f, BLOCK; the Judge's rules):
   - **A release over the open panel never reaches the bench** (the hollow case of the pour clear is rewritten to open the panel by a press first, and to REQUIRE it open): the release
     branch of `Ui::pointer` is asked first whether the pointer is on the open panel (screen positions); what was held (a vessel, supply, tool, lead, frame, probe, part) is let go back
     where it was taken from and no menu opens. The property test has a DRAG and a RELEASE added in round 6 as real drags (below); a lead has no release (it begins and ends on presses), so no lead
     drag is claimed.
   - **The toggle acts on what is SHOWN** (`lab/right_panel.hpp`: `covered`, events `CoverOpened`, `CoverClosed`): the tables pinned and the details over them, one press on the handle brings them
     into sight, the next shuts them; Escape does not drop a pin hidden under the details. The seeded sequences carry the two cover events; the seeded random presses have a rest on the details.
   - **The play** `data/plays/tables_tab.json` clicks the handle (a rest opens nothing); a test runs it and requires the panel open at its "open" step and `missed()` empty.
   - **Every other case needing an open panel** was searched for a rest on the handle: each opens it by a press (the helper requires the panel's own button on the screen) or requires it open first;
     the words 'rest' and 'hover' about the tables panel were searched in this TDD, CHANGELOG, GAME_SPEC §13.33, ARCHITECTURE, the gestures (`tables_tab.txt` clicks) and the screen's texts (none).
   - Minors 5 and 6 of round 4 have their tests in Stage 1714. (The debug view's covered names, owed here in round 5, are mended in item 12.)

| mend (round 5) | taken out as | test | the failing line |
|---|---|---|---|
| a release over the panel is a drop outside | the guard out | `tables tab: a vessel carried onto the open panel ...` | `test_tables_tab.cpp:201` (the vessel is no longer where it was taken from) |
| the toggle reads what is shown | `pinned` read instead | `tables round 3: the tables pinned and the details over them ...` | `test_tables_round3.cpp:720`, `:723` |
| the play clicks the handle | the click out | `tables round 3: the tables' play ...` | `test_tables_round3.cpp:701` `opened`, `:703` `missed` |

12. **The seventh review's findings and the Judge's two rules** (`make review` of 652e88e610, BLOCK: `tables_press` came first in `press()` and skipped both what is painted in front of the
   panel and what a press does to a field elsewhere). Two rules replace the exemptions made one by one (tests `test_tables_front.cpp`):
   - **In front wins**: `Impl::over_tables(x, y)` is true where something pressable that is painted AFTER `paint_tables_panel` lies at the point; there `press()` does not ask the panel, and a
     word of the panel's page under it neither takes the press nor opens its card (`word_behind`: the words are asked before `press()`, so a name in the page under a vessel's fill bar took the
     bar's press; found by the bar's test, in no review). The table below says of each paint call where its press is taken; a test counts the calls and fails when one is added.
   - **What is under is under**, for presses, the chips and the fill bar: a pointer resting on the panel raises no fill bar of a hidden vessel (`tap_stand_frame`) and no chips of a hidden vessel
     for the one carried (`chips_hover`). NOT for the vessel's card: a rest on the panel over a vessel hidden beneath still opens that vessel's card (`Ui::pointer`, `hud_hover_follow`, `hud_items`);
     mended in Stage 1714, with its test. Also the words of a lesson painted under the panel (the details kept open by the debug view) are dropped as the panel is painted.
   - **A press elsewhere lets a field go**: `Impl::leave_fields()`, called as the panel takes a press, in `open_tables` and in `open_page`, ends the searches of Supplies and Storage, a vessel's label being
     typed, the note, calculator and planner fields, the author's inspector and tutorial fields (as main's press elsewhere ends them, what was typed dropped) and the authored bench's name. That last one main's press
     elsewhere does NOT end; it is ended here because `type()` asks it before the panel's search. The report's and the predictions' fields are left as they are: main's press elsewhere leaves them, and
     `type()` asks them after the panel's.
   - **The covered region** is the whole panel's rectangle, head included (`Impl::tab_rect`: the keyboard's and the screen reader's regions, `covers()`, `tab_covers`).
   - **One line of main's changed**: a press in a label's field that stands at its label is judged by the screen's point, not the room's (zoomed, a press in the field let it go). At 1x the two are the same.
   - **With a part's or a goal's editor open** the panel takes its presses (before, it was drawn and dead); the editor's own rectangle, 440 to 1160 across, never meets the panel's (from 1340).

   - **LEFT to Stage 1714** (request 1929; the last review's major and three minors, and older debts): the vessel's card above; most takers of the Escape list have no opener in its test (18 of 25);
     the Escape that shuts the panel puts the keyboard's focus on the handle for a mouse user too; `CoverOpened` and `CoverClosed` are sent by the seeded test alone; tests of round 4's minors 5 and 6;
     the chosen vessel's card sticks out from behind the panel. Left as they are: the details' pinned card is not put back when the panel shuts; the notices have no slide; a HELD chip over the panel
     cannot be built in the tested layouts (that test slides onto the invert chip); a held chip let go just off the panel's edge passes also with its helper taken out.

| painted after `paint_tables_panel`, in order | can it lie over the panel | where its press is taken |
|---|---|---|
| `paint_reference_tab` | it is the panel's own body, or a host's tab | the panel's; `ref_tab_press` |
| `paint_debug` (the debug view; its two buttons are the clock's menu's) | the view no (it stands on the left), the menu yes | `over_tables` (`DEBUG`, the menu's card) |
| `paint_panel` (the pour's and the tip's chips) | yes | `over_tables` (`chip_at`) |
| `paint_label_ring`: a label's ring of chips | yes | `over_tables` (`label_at`, where `label_press` takes it); the box of words over the ring is not pressed |
| `paint_label_ring`: the field of a label being typed | yes | `over_tables` |
| the count of mL poured by a held chip (a text) | yes | nothing in it is pressed |
| `paint_editor` | no | `over_tables` (`EDITOR`) |
| `paint_help` | no (its cards end at 1280) | `over_tables` (`help_at`) |
| `paint_next` | no: it is not shown where the panel lies (`next_under`) | before `press()` (`next_press`), and `over_tables` |
| `paint_menu` (the experiments' list) | yes | before `press()` (`menu_press`: while open it takes every press) |
| `paint_guide` | yes | nothing in it is pressed (an outline about where to press) |
| `paint_replay` | yes | outside the lab's screen (`ScreenReplay::pointer`) |
| `paint_keep` | yes | before `press()` (`keep_press`) |
| `paint_pour_bar`: a standing vessel's fill bar | yes | `over_tables` (`stand_bar_at`) |
| `paint_pour_bar`: a pour's bars | yes | no press: the button is held, or the pointer's height is read as it moves |
| `paint_flat` | the vessels where no optical pass runs | the room's: under the panel |
| `paint_spoilt`, `paint_minimised` | yes | before `press()` (`spoil_press`, `mini_press`) |
| `paint_name_cards` | yes | before `press()` (`names_press`) |
| `paint_shown_text`, `paint_preview`, `paint_preparing`, `paint_frame_log`, `paint_focus` | yes | nothing in them is pressed (a host's text has its names, taken before `press()` by `names_press`) |

| test (`test_tables_front.cpp`) | the failing line on 652e88e610's code |
|---|---|
| `a label's ring of chips and the field it opens ...` | `:137` (the chip "remove" did nothing, 1x and zoomed); the field's half passes there |
| `a standing vessel's fill bar ...` | `:171`, `:173` (the press opened a page), `:189` (a hidden vessel's bar shown) |
| `a vessel carried and rested on the open panel ...` | `:209` |
| `a goal's editor open beside the panel ...` | `:227` |
| `with the debug view keeping the details open ...` | `:256` (the hidden word's page opened) |
| `each field typed into is let go ...` | `:336` for all nine fields, `:348` for the six that `type()` asks first |
| `the open panel covers the room under its head ...` | `:368` |
| `every paint call after the panel's own ...` | passes there (the calls are as they were); its last line is its self-check: a call added is found |

## The mends and the test that fails without each (mend taken out, its test run, the failing line)

Each mend of review 1 and 2 was taken out by hand, its test run locally (`make check LTC=...`), and put back.

| mend | taken out as | test | the failing line |
|---|---|---|---|
| foot and notes by `ref_dh()` (review 1) | `ref_dh()` back to 1010 px | `tables tab: ... foot ... within the panel` | `test_tables_tab.cpp:313` `c.y + 0.25 c.h <= 1012.75` |
| `trail_clear()` in the panel's buttons (review 1) | `page_trail.clear()` | `calculator screen: ... a held prediction ... the panel's two buttons` | `test_calculator_screen.cpp:410` `in_time` |
| a sliding-shut panel takes no press (review 1; review 2 no. 3) | `hit_open` returns the drawn rectangle while sliding shut | `tables round 3: sliding shut ...` | `test_tables_round3.cpp:169` `densities_page` (a press taken turned the page) |
| Escape in the journal (review 1) | the `recorded` call out | `tables review: the Escape that shuts the panel is in the journal` | `test_tables_review.cpp:22` |
| Escape after what else is open (review 1; review 2 nos. 4, 5) | the list not asked | `tables review: Escape first goes to ...`, `tables round 3: Escape goes through the ONE list` | `test_tables_review.cpp:38`, `:88`; `test_tables_round3.cpp:375` |
| the panel before the details with the debug view open (review 1) | `to_panel`'s early return out | `tables review: with the debug view open ...` | `reference_hand.hpp:87` (the press on `tables:compounds` lands on the details') |
| the body's page 1 faded by its share (review 1; review 2 no. 2) | page 1 not faded | `tables round 3: a page change fades the outgoing list on every frame from the click` | `test_tables_round3.cpp:66` `between >= 4` and `:67` (sampled from the press frame) |
| the drawn share of the tables carried (review 1) | not set in `set_booknotes_state` | `tables review: a screen placed while the panel is open ...` | `test_tables_review.cpp:131` |
| a table's button opens its page (review 1) | `reference_page = 1` | `tables tab: a press that opens a page ...` | `test_tables_tab.cpp:253` `density_row`, `:263` `equations >= 3` |
| the tables shown shut the notices (review 2 no. 1) | the notices left open | `tables round 3: ONE panel at the right` | `test_tables_round3.cpp:208`, `:213`, `:218` |
| the calculator's field only while the notebook shows it (review 2 no. 4) | `calc_focus >= 0` alone | `tables round 3: a calculator's field clicked and the notebook shut ...` | `test_tables_round3.cpp:428`, `:432` |
| an entry of the list (review 2 no. 5) | "calculator field" out of the list | `tables round 3: Escape goes through the ONE list` | `test_tables_round3.cpp:347`, `:367`, `:377` |
| a place that takes Escape added (review 2 no. 5) | one more `KeyEscape` in `ui_menu.cpp` | `tables round 3: a new place that takes Escape ...` | `test_tables_round3.cpp:409` `found == pinned` |
| a name's card belongs to the panel (review 2 no. 6) | `Drawer::Tables` out of `open_card`'s list | `tables round 3: a name in the panel's page has its card ...` | `test_tables_round3.cpp:258`, `:259`, `:260` |
| the page going out still hosted (review 2 no. 7) | `paint_page_one` not set | `tables round 3: from an open compound's page to a table ...` | `test_tables_round3.cpp:66`, `:67`, `:128` (the list's heading drawn while the page went out) |

| round 6 no. 1: a chip over the panel is in front of it (press) | `!press_on_chip` out of `tables_press` | `tables round 3: a pour chip lying over the open panel ...` | `test_tables_round3.cpp:783` `with == without` (pinned or not, a chip that acts and `cancel`) |
| round 6 no. 1: the body's press (`ref_tab_press`) leaves a chip | `!press_on_chip` out of `ref_tab_press` | same | `test_tables_round3.cpp:783` (the pinned menu's press fell to the body) |
| round 6 no. 1: the release guard leaves a press that began on a chip (`cancel` keeps the vessel in the hand) | the `press_on_chip` and chip-point terms out of the release guard (`ui.cpp`) | same | `test_tables_round3.cpp:782` (the message) and `:783` |
| round 6 no. 2: the release guard over the open panel | the guard's condition made false | `tables round 3: things CARRIED ...` (round 7: released over a real target of the bench under the panel) | `test_tables_round3.cpp:906`, `:910` `lab_of() == before` for all six (`port:`, `sense:`, `frame:`, `drawer:`, `item:`, `outlet:`, 1x and zoomed 2.5), with `:905` for the two cabinet drags |
| round 6 no. 3: a supply's copy goes with the release | `m.follow()` out of the guard | same | `test_tables_round3.cpp:905` `count() == items`, for `item:chalk` and `drawer:alarm` (1x and zoomed) |
| round 6 no. 4: pinned turns on only by the handle or a page | none (a property of the one function) | `tables round 3: thousands of seeded sequences ...` | `test_tables_round3.cpp:528`, `:529` (the exemption for `CoverClosed` is gone) |

Round 6 said that with the release guard out only the camera's frame failed: the drop point (1600, 600) was off the bench (x 400 to 1520), so port, sense, outlet and cabinet-part drags
placed nothing, and the "in the hand" assertion was `hand_busy()`, true whenever the pointer is down. Round 7 mends the test (below): each of the six is let go at a point UNDER the panel and ON
the bench, over a real target (an alarm part on a free square, a vessel for the sense line and for the outlet, the free square for the part and the supply, a far room point for the frame), and
"in the hand" is what is DRAWN (the line, the ghost, the frame's place, the supply's copy). A lead has no release: it begins and ends on presses, so `a lead dragged onto
a jack under the panel` is removed from the claims; a press on a jack or a clip under the panel is the press test's (`a press on every place of it changes nothing`). `CoverOpened` and
`CoverClosed` are sent by no screen code (`right_event` computes `covered` from `drawer_shown`): only the seeded sequences send them, as the comment in `lab/right_panel.hpp` says. The release
guard carries `press_on_chip` alone (set at the press, `ui_impl.hpp`; round 7 dropped the release-point term): a press on `cancel` closes the chips and leaves the vessel in the hand.

| mend (round 7, the Judge's last rulings) | taken out as | test | the failing line |
|---|---|---|---|
| M1: the release guard is decided by where the PRESS began (`press_on_chip`), not by a chip lying under the release | `&& !(m.chips_shown() && m.chip_at(m.screen_px, m.screen_py))` put back (`ui.cpp`) | `tables round 3: a vessel carried with the pour chips shown, pressed on the bench ... slid onto a chip ...` | `test_tables_round3.cpp:1043` (the save differs by more than `in_hand`: the vessel was set down at the chip), 1x and zoomed |
| M2: ONE helper (`press_at_chip`) for the three synthetic presses on a chip (`chip_let_go`, both in `type_amount`): the pointer's place (screen and bench) is the chip's centre for the press, then put back | the two assignments out of `press_at_chip` | `tables round 3: an amount typed in the pinned menu, the pointer resting on the open panel ...` | `test_tables_round3.cpp:1073` (a tip's grams), `:1075` (a pour's mL), `:1077` (a row of the panel was pressed), 1x and zoomed |
| M2: the same for `chip_let_go` | same | `tables round 3: a held chip pressed and let go at once somewhere else ...` | `test_tables_round3.cpp:1106`, let go on a tab of the panel (1x and zoomed) |
| M3: the carried-things test could not fail | the guard's condition made false | `tables round 3: things CARRIED ...` | see the round 6 row above: all six fail at `:906`, `:910` |

`chips_press` ignores its two arguments and reads the pointer's SCREEN place, so the helper sets `screen_px`, `screen_py`, `pointer_screen_x`, `pointer_screen_y`, `px`, `py` to the chip's
centre: a chip's press by `chips_press` (a pinned menu's own press) and by the buttons of `press` further down are one and the same as the click's; the place is put back after, so a pointer resting on the open panel (a
density being read) stays where it was and the panel as it was. Not shown failing: a pressed chip let go "just off the panel's edge" (x = 1335, the second variant of the `a held chip ...` test) passes with the helper's
assignments out too, because `press` further down finds the chip's button by the position it is given; the variant stays as the edge's claim. No held chip (`pour`, `gentle`) lies over the panel in the
tested layouts (the ring puts them on the side of the vessel carried), so the chip pressed over the panel is the `invert` chip of the guard test (M1), which is not held.

No test to take a mend out of: `TABLES_BUTTONS` removed (the compiler), the lesson's card place asserted after the return (an assertion added; the code did not change),
the rows' content asserted by the buttons' test (the last line of its row above).

## Claims

- **SM1**: the panel's buttons move by at most a fifth of their travel in a frame, opening and shutting (test 1 below), as the other panels (Stage 1326).
- **No drop on the panel**: a vessel, supply, tool, frame or part carried onto the OPEN panel and let go never reaches the bench under it: the release is decided first, in screen
  positions (`Ui::pointer`, the release), what was held goes back where it was taken from, no menu opens (test 2; `the panel open over the lab ...` for presses on tools, a lead's jack and clip included, and `things CARRIED ...` for the drags, at 1x and
  zoomed). Main's own details and notices panels were not tried on a build of main: the details' points lie in their own space (`to_panel`), so a drop there cannot reach
  the bench by the same road; that is read, not run.
- **Smallest size**: the screen is laid in 1920 x 1080 and scaled by the host; the tab is in that layout, and its body in a rectangle holds RB1 (Stage 1649's
  tests, unchanged). No second size exists to test.

## Tests (each fails on main: no handle)

- `tables tab: from a fresh bench a person finds the elements page and a compound's page by the words written on the screen (Stage 1712)`
- `tables tab: at a person's pace the panel slides in from the right edge over frames, and slides back as it is shut, no frame jumping it (SM1) (Stage 1712)`
- `tables tab: a vessel carried onto the open panel and let go goes back where it was, no menu opens, nothing is set down out of sight (Stage 1712)`
- `tables tab: the keyboard reaches the handle, Enter opens its panel with the buttons as stops, Escape shuts it (Stage 1712)`
- `tables tab: Tab round the ring comes to the bench's squares and the outbox, the pointer left on the handle by the keys opening nothing (Stage 1712)`
- `tables doors: a name in a lesson opens its page in the tables' panel, over the lesson's card; Escape brings the lesson back at its step (Stage 1712)`
- `tables doors: a row of a reference table, a slot of the periodic table, the list's row and a page's back all land in the panel (Stage 1712)`
- `tables tab: a press that opens a page lands in the tab, the notebook left shut; its buttons open densities and reactions (Stage 1712)`
- Gestures: the row `tables_tab` (`data/gestures/tables_tab.txt`).
- `calculator screen: closing the screen with a prediction held on the page trail ends it before any member goes ... (Stage 1712 ...)`:
passes on base: calculator screen: closing the screen with a prediction held on the page trail ends it before any member goes, and does not wait for a job that cannot end (Stage 1712, the teardown mend left by Stage 1699's review): no seam shows the destruction order without changing production code, and the freed read is a race that ASan did not catch
  in the run made; the mend is by reading the order in `Ui::~Impl` (the jobs end before any member goes).

- `test_tables_front.cpp`, eight cases `tables front: ...` (item 12's table).

## Existing assertions changed

One: `test_reactions_seen.cpp` ("a secret bench's process is on no page ...", Stage 1488) pressed `notebook:tab:reactions` after a page had opened, which then opened the notebook; a page now opens in the tables' panel (the user, 2026-12-28), so the test presses `notebook` first, as a person does. No assertion on a value changed. The four keyboard tests (`test_compendium_compounds.cpp` Stage 1613, `test_elements_page.cpp` Stage 1487, `test_periodic_table.cpp`,
`test_reference_pages.cpp`) failed on the first build of the tab and pass unchanged.

## Not proven here

The real pictures of the optical pass (`make pass-cost PLAY=data/plays/tables_tab.json`) wait for a machine on which nobody plays; the screen-layer SVGs
(`wip/s1712pics`) are what was looked at.

passes on base: tables round 3: a new place that takes Escape in the screen's sources is not in the list until it is put there (Stage 1712): it pins the count of KeyEscape per ui_*.cpp file, and main's counts are as pinned, so it passes there by design; it fails when a file gains one more KeyEscape (shown with one more in ui_menu.cpp: test_tables_round3.cpp:409)
