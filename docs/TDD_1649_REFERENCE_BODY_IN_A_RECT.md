# TDD 1649: the compendium's body drawn into a rectangle the screen gives

Session Year1, S5 of the Inbox-approved screen-information redesign (q1792): Screen puts the compendium in a right-edge reference
tab outside the notebook (where the `details` panel is today); this stage gives it the body to put there. GAME_SPEC §13.27 (the list),
§13.28 (a page), §13.33 (the periodic table), §18 RB1. A refactor for the notebook: no behaviour of it changes, no digest, no record moves.

## The mechanism

The body (a page if one is open, else the list or the table, the views fading by the door as before: SM1) is laid out ONCE, in the
notebook's own coordinates (its **design**: the notebook is 530 px across; its body starts 100 px under its top and is `dh - 100`
tall, `dh` 1010 for the notebook). Every geometry function the body uses (the search field, the chips, the rows, the table's cells,
the page's parts and its calculators, the scroll windows) is the notebook's own, untouched: that is what keeps the notebook
pixel-identical. A **host** is a rectangle of the screen; `RefMap` (`ui_impl.hpp`) maps the design to it by a uniform scale:

```
s  = host.w >= 530 ? 1 : host.w / 530           (a wider host keeps the size and is centred: ox = (w - 530) / 2)
x' = host.x + ox + (x - DESIGN.x) * s           y' = host.y + (y - DESIGN.y) * s
dh = 100 + host.h / s                           (a taller host lengthens the list's window and the page's view, nothing else)
usable  <=>  s >= 0.6  and  host.h / s >= 420
```

The notebook's host is the identity (`identity()`: no command is touched). Painting the body into a host is: paint in the design under
a `RefScope` (which sets `ref_cur`, hence `ref_dh()`), then put each command painted, each point of a polygon and each name spot where
the host shows it (`put_command`: positions, sizes, strokes, a corner's radius and a shadow's reach scale by `s`; a text's face and style
do not). A press at a point of the screen is the point in the design, given to the body's own handlers (`page_press`, `comp_press`,
`pt_press`) under the same scope; a name's place is the design rectangle put in the host (`ui.cpp`'s `locate`); the wheel and a trackpad's pan
go to the host the pointer is in. Because the geometry is the design's, the table scales by the rule above and not by a number of its
own: a cell of the tab (380 px wide: `s` 0.717) is 25 x 40 at `s`.

**How small a rectangle may be.** Below `s` 0.6 (318 px of the 530) or under 420 design px of height (252 px at 0.6) the host is not
`usable`: it draws a single word, "too small" (nothing at all in under 70 x 20 px), finds no name and answers no press. This is one
rule for the list, the page and the table (the page's calculators need the 490 px of its view at 0.6, the table its 484: both
fit at the floor; the text is 60% of its size at the least, 7 px numbers on the table's tiles 4 px: legible only as a map, as its
own scale says). The least that shows in the tests is 320 x 255.

**One state.** The page open and its back trail, the list's query, chips, ions, label, scroll and ease, the door, the table's marks and
their eases, the typing focus are the lab's one `Ui::Impl` state; each host paints it. A page opened in the tab is the page the notebook
shows (`body_hosted()`: the notebook's reference page, or the tab given and open). A press in the tab that opens a page does not open the
notebook (`open_page` leaves the notebook as it is where the tab shows the body); a card's "open the page" goes to the tab where it is
open. Both hosts' names are on the screen (a card of a name in the tab opens beside the tab, `ref_panel_at`). Where both show the body,
`locate` answers with the notebook's first.

**A host without the reference strip** (the tab) has no "compounds" / "elements" entries, so the table has its own button back to the
list, `ptable:compounds`, where the list has its "periodic table" (`pt_back_rect`, the same place; it eases the door as the strip's
"compounds" does). The notebook, which has the strip, has none.

## The API Screen wires

`native/game/include/lab/ui.hpp`:

```cpp
// the rectangle the reference tab is given (screen pixels), each frame it is placed; open: whether it shows
void Ui::set_reference_tab(float x, float y, float w, float h, bool open);
```

Inside `native/game/src` (`ui_impl.hpp`, `ui_reference_body.cpp`; `Rect` and `Impl` are internal to it):

```cpp
void Ui::Impl::paint_reference_body(const Rect &host);                          // the body into the draw list, in `host`
bool Ui::Impl::press_reference_body(const Rect &host, float x, float y);        // a press at a screen point; true where it fell on `host`
bool Ui::Impl::ref_tab_press(float x, float y);                                 // the tab's, in the order of the screen's presses
void Ui::Impl::paint_reference_tab();                                           // where the screen paints it (after the notebook)
RefMap ref_map_of(const Rect &host);                                            // the scale, its usable
const RefMap *Impl::ref_host_at(float x, float y, RefMap &out) const;           // the host showing the body at a point
```

Screen's tab owns its button, its open and close, its placement and its panel; it calls `set_reference_tab` with the body's rectangle
(the whole tab's, or what is under its title: the body fills it) and `open`, and `paint_reference_tab` / `ref_tab_press` are already in the
paint and press sequences (`ui_paint.cpp` after `paint_notebook`; `ui_press.cpp` after `notebook_press`): move those two calls
where its panel is painted and pressed. The names found in it are `compendium:*`, `ptable:*` and `page:*` as in the notebook, the tree's
rectangles the host's. Typed keys (the search, a page's calculator) need nothing: the body's typing is the lab's one focus. **Not
done:** the keyboard's Tab order and focus ring over the tab's names are the notebook's (`names()` lists them while the body is shown
in either; Screen's tab decides where its group sits in the order); `Ui::periodic_table()`'s slot views are the notebook's design
rectangles, not the tab's (the tests find a slot of the tab by `locate("ptable:<z>")`).

## What is not touched

The details panel, `chem_api.h` (the screen's C API needs nothing: `set_reference_tab` is the screen's own), the Godot host, every digest and record.
`COMP_LIST` and `PAGE_VIEW` (constants) became `comp_list()` and `page_view()` (the design height in them is `ref_dh()`, 1010 for the
notebook, so their values are the same: 692 and 832 tall).

## Tests (`native/tests/game/`, names end `(Stage 1649)`)

- `test_reference_body_pins.cpp`: the notebook is what it was. A hash of every command the notebook paints over its body (type, colour,
  widths, places and sizes as bits, texts, polygon points) in five states at a person's pace (the list, a search typed, a page, the
  table, an element's page), and the places `locate` gives for the search, the door, the first chip, the back button and a slot, from the
  base's own sums. **Made on the base**: the file compiles on 17e1aa5268 (it uses nothing of the tab), was run there on the runners
  (remote run 52112487439: the five hashes read off its failures against pins of 0) and then pinned; the tip passes it unchanged.
- `test_reference_body.cpp`: RB1 and its self-test (a command moved out, a text made large, a name found elsewhere: each fires); the list
  in a tall narrow rectangle (1500, 60, 380 x 900) and a small one (330 x 420) with every slot found and nothing drawn outside; a rectangle
  too small (300 wide, 300 tall) says so, finds nothing and answers nothing, and the least (320 x 255) shows; presses in the tab at a
  person's pace (the chips, a search, a row's page, back, the door, a slot's page, the way back) with the notebook left shut; the table's
  118 slots, the f-block rows and the two blocks inside the rectangle, a slot's cell the notebook's at the scale; one state in two hosts
  (a page opened in the tab, the notebook opened after it showing the same page, the query and the door in both); the wheel in the tab (a
  row a notch, scaled) and a page scrolled; a name's card beside the tab, on the screen, its "open the page" opening the page in the tab and
  not the notebook; the door's ease in the tab and the table's button back, frame by frame (SM1: no alpha jumps by more than a step of its
  ease); a tab given and shut draws and finds nothing.
- `reference_hand.hpp`: the shared hand, `check_RB1` (commands) and `check_RB1_names` (the tree), `body_of` (the commands the tab added, from
  two paints of one state).

## Failed first

On the base (17e1aa5268) the new API does not exist: `test_reference_body.cpp` does not compile there (`Ui::set_reference_tab`); that is its
failing first, as the task allows. The pins' file was run on the base to make the pins (its five hashes failed against zero and gave the
values). A test that claims a property fails with the check removed: RB1's own test corrupts a body (three ways) and requires it to fire; a
"too small" rectangle that drew its body would fail `body.count <= 2`; a press that reached the notebook (opening it) fails
`CHECK_FALSE(hand.seen("notebook:close"))`.

**The first run of the new tests on the tip** (remote run 78ee49d6b, GitHub 52113058164; the mechanism built, before the two mends below): the
RB1 test and its self-test, the list in two rectangles, the too-small rectangle and the shut tab passed; the six that press in the tab failed: a
press there did nothing. Two causes, both found by reading the press's path: (1) `room_at` took the tab's points for the room's, and the
zoomed view (an experiment opens zoomed to fit) moved the press's point into the room's layout before the screen's presses saw it (the tab's
rectangle is now no part of the room, as the notebook's is); (2) a press on an open slot is a name's press (`names_press`) that asked
`pt_at` of a point of the screen, in the design's coordinates (`pt_at_screen`: the host that shows the table at that point). After them:
run d21ce8bad (GitHub 52114060217), 22 test files, 256 cases, 92948 assertions, all passed, the notebook's pins unchanged; the cut tests (`lab_tests.a11y.(1|3|10)`, `a11y_twins.3`, `secret_log.(2|3)`, six entries) passed in run 0e99107ab (52116488260); the commit gate on the merged tip 70813edef6 (stage.yml run 52116590046) passed.

**The pins are this stage's proof, not a standing record**: they hold the notebook's compendium as 17e1aa5268 painted it (a page of water,
copper's page and the table's tiles among them), so a later stage that changes what a page says re-pins them in its own TDD, as it
re-makes any golden; a stage that changes no page moves none.

## Unproven / open

- The tab's own panel (background, title, the button that opens it) is Screen's: the body's commands are tested within the rectangle given.
- The table at 60% has 7 px numbers at 4 px; a person's reading of that is Screen's judgement of the tab's width (the user judges by eye).
- Two hosts with different heights share the list's scroll (design px): at the shorter one the scroll is clamped to its own most, so a
  scroll set in the taller one shows clamped in the shorter.
