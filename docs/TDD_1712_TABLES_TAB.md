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
   its panel `TABLES` in the details' place (520 x 920, a floating card), opened as every booknote (the rest on it, `BOOKNOTE_REST_S`; a press pins it)
   and slid in over `PANEL_SLIDE_S` by `drawn_share`, shut as the hand leaves it. Unlike the other panels it has no x-space of its own (`space_of` is 0):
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
   handle opened the panel, which put the ring round the panel and the Storage's for ever. The pointer the keys leave on a handle now opens no panel (`kb_still_px/py`,
   `booknotes_rest`: a rest at the point the keys put the pointer at, with the keys shown, restarts and opens nothing); a moved pointer opens by its rest as before.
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

## Claims

- **SM1**: the panel's buttons move by at most a fifth of their travel in a frame, opening and shutting (test 1 below), as the other panels (Stage 1326).
- **Pour clear**: a vessel carried, opened or opening, to the bench's last columns under the panel's place finds the panel gone, and is seen where it
  is set down (test 2). The panel shuts as the hand leaves it; pinned, it stays (as the details).
- **Smallest size**: the screen is laid in 1920 x 1080 and scaled by the host; the tab is in that layout, and its body in a rectangle holds RB1 (Stage 1649's
  tests, unchanged). No second size exists to test.

## Tests (each fails on main: no handle)

- `tables tab: from a fresh bench a person finds the elements page and a compound's page by the words written on the screen (Stage 1712)`
- `tables tab: at a person's pace the panel slides in from the right edge over frames, and slides back as the hand leaves, no frame jumping it (SM1) (Stage 1712)`
- `tables tab: a vessel carried to a square under the panel's place finds the panel gone, opened or opening as the hand took it (Stage 1712)`
- `tables tab: the keyboard reaches the handle, Enter opens its panel with the buttons as stops, Escape shuts it (Stage 1712)`
- `tables tab: Tab round the ring comes to the bench's squares and the outbox, the pointer left on the handle by the keys opening nothing (Stage 1712)`
- `tables doors: a name in a lesson opens its page in the tables' panel, over the lesson's card; Escape brings the lesson back at its step (Stage 1712)`
- `tables doors: a row of a reference table, a slot of the periodic table, the list's row and a page's back all land in the panel (Stage 1712)`
- `tables tab: a press that opens a page lands in the tab, the notebook left shut; its buttons open densities and reactions (Stage 1712)`
- Gestures: the row `tables_tab` (`data/gestures/tables_tab.txt`).
- `calculator screen: closing the screen with a prediction held on the page trail ends it before any member goes ... (Stage 1712 ...)`:
passes on base: calculator screen: closing the screen with a prediction held on the page trail ends it before any member goes, and does not wait for a job that cannot end (Stage 1712, the teardown mend left by Stage 1699's review): no seam shows the destruction order without changing production code, and the freed read is a race that ASan did not catch
  in the run made; the mend is by reading the order in `Ui::~Impl` (the jobs end before any member goes).

## Existing assertions changed

One: `test_reactions_seen.cpp` ("a secret bench's process is on no page ...", Stage 1488) pressed `notebook:tab:reactions` after a page had opened, which then opened the notebook; a page now opens in the tables' panel (the user, 2026-12-28), so the test presses `notebook` first, as a person does. No assertion on a value changed. The four keyboard tests (`test_compendium_compounds.cpp` Stage 1613, `test_elements_page.cpp` Stage 1487, `test_periodic_table.cpp`,
`test_reference_pages.cpp`) failed on the first build of the tab and pass unchanged.

## Not proven here

The real pictures of the optical pass (`make pass-cost PLAY=data/plays/tables_tab.json`) wait for a machine on which nobody plays; the screen-layer SVGs
(`wip/s1712pics`) are what was looked at.
