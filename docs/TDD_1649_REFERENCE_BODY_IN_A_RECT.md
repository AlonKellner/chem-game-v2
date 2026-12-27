# TDD 1649: the compendium's body drawn into a rectangle the screen gives

Session Year1, S5 of the Inbox-approved screen-information redesign (q1792): Screen puts the compendium in a right-edge reference
tab outside the notebook (where the `details` panel is today); this stage gives it the body to put there. GAME_SPEC §13.27 (the list),
§13.28 (a page), §13.33 (the periodic table), §18 RB1. A refactor for the notebook: its pixels are pinned against the base and move nowhere (the calculator's search list, which an earlier form of this stage moved, is main's again in the notebook: "The cut" below), no digest, no record moves.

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
usable  <=>  s >= 0.6  and  host.h / s >= REF_MIN_H     (REF_MIN_H computed: 516 design px, below)
```

The notebook's host is the identity (`identity()`: no command is touched). Painting the body into a host is: paint in the design under
a `RefScope` (which sets `ref_cur`, hence `ref_dh()`), then put each command painted, each point of a polygon and each name spot where
the host shows it (`put_command`: positions, sizes, strokes, a corner's radius and a shadow's reach scale by `s`; a text's face and style
do not). A press at a point of the screen is the point in the design, given to the body's own handlers (`page_press`, `comp_press`,
`pt_press`) under the same scope; a name's place is the design rectangle put in the host (`ui.cpp`'s `locate`); the wheel and a trackpad's pan
go to the host the pointer is in. Because the geometry is the design's, the table scales by the rule above and not by a number of its
own: a cell of the tab (380 px wide: `s` 0.717) is 25 x 40 at `s`.

**How small a rectangle may be: a computed floor.** Below `s` 0.6 (318 px of the 530), or under `REF_MIN_H` design px of height, the host is
not `usable`: it draws a single word, "too small" (nothing at all in under 70 x 20 px), finds no name and answers no press. `REF_MIN_H` is
not chosen but derived (`reflayout::least_body()` in `ui_impl.hpp`), the largest of three bodies' needs, each from the constants the layout
itself uses (`Impl::PT_*`, `COMP_ROW`, `comp_list()` and `page_view()` are written from the same `reflayout::` constants, so that a layout
change moves the floor): the table: its first row at 196 from the notebook's top, 8 rows of 43, the f-block's gap 12 and a tile 40, and a
24 px room for its foot line, from the body's top (100): **516**; the list: its header and chips (280) and three rows of its window and its
foot, 350; a page: its view's top (142), 160 px of view and its foot, 238. The table is the tallest, so the floor is 516 design px: 311.6
px at 320 wide (`Ui::reference_least(width, w, h)` gives it to Screen). The earlier floor, 420, was a number chosen: the table's last
row (ending 492 below the body's top) and its foot line were painted and found below a 255 px tab (the review of cbe8a5b73's second
round, RB1); this stage had written "both fit at the floor", which was false. **Which rule:** the floor is raised (the table does not scroll):
a table that scrolled would be a second way to hold the table, and the least is not large (312 px of a screen's 1080). A part of a page
taller than its view (a calculator's answer, 490 design px at its most, against a view of 438 at the floor) is not covered by the floor, it
is held to the view by its own rule: `page_part_shown` fades a part by how far it passes the view beyond what its height must, and a box
taller than its view is painted as far as the view (ground and outline clamped to it, its title where it stands, fading as a line does);
its fields and answer lines are parts of their own with their own fades. In the notebook's view (832: NOTEBOOK.h 1010 less 178) no part is taller, so nothing there
changes. The text is 60% of its size at the least (7 px numbers on the tiles 4 px: legible only as a map, as its own scale says).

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
rectangles the host's. Typed keys (the search, a page's calculator) need nothing: the body's typing is the lab's one focus (its limit with two hosts: "The cut"). **Not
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
  too small (300 wide, 300 tall) says so, finds nothing and answers nothing, and the least (320 x 312: the floor at 320 wide) shows, a pixel under it in height and in width says "too small"; presses in the tab at a
  person's pace (the chips, a search, a row's page, back, the door, a slot's page, the way back) with the notebook left shut; the table's
  118 slots, the f-block rows and the two blocks inside the rectangle, a slot's cell the notebook's at the scale; one state in two hosts
  (a page opened in the tab, the notebook opened after it showing the same page, the query and the door in both); the wheel in the tab (a
  row a notch, scaled) and a page scrolled; a name's card beside the tab, on the screen, its "open the page" opening the page in the tab and
  not the notebook; the door's ease in the tab and the table's button back, frame by frame (SM1: no alpha jumps by more than a step of its
  ease); a tab given and shut draws and finds nothing.
- Added by the second review round (the review of 9447ccaa3): every body at the least rectangle (the list, the table with its last slot,
  an element's page, a substance's page, the calculator's search open, a source's box) within it (RB1), and a pixel under it too small; an
  answer's box taller than the view painted (its ground found in the tab's commands) at the least; a long source (the K and Q facts of a
  reaction) opened with its marker at three heights of the least tab, its box within it; the search open with the page scrolled under it,
  frame by frame (SM1): no frame moves the list by more than 8 px (it moves as the button does); the floor from the layout: the table's
  last slot's row, drawn, lies under the floor by no more than its foot line's room, and the floor is tight to it
  (`reference body: the least rectangle is computed from the layout ...`), the API's own rectangle shows the table and a pixel under it
  does not.
- `reference_hand.hpp` / `reference_tab.hpp`: the shared hand, `check_RB1` (commands) and `check_RB1_names` (the tree), `body_of` (the commands the tab added, from
  two paints of one state). The tab-only pieces (`tab`, `Extra`, `body_of`) are in `reference_tab.hpp`, which the pins' file does not include: the one
  `refbody::Hand` is the same in every test file of the program (one definition; the first form had it with and without `tab` under a macro).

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

**Re-pinned once, after merging main (Stage 1652's rounded inset boxes, `inset_box`, drew the page's calculator boxes differently)**: the
page's hash and the element page's moved to 0xa004c72d7cd7f480 and 0xae0aa3be7843f348, and the pins (with these) were run on a worktree
of origin/main alone, without this stage's code: run 15da93d92 (GitHub 52134486561), all five held. The list, search and table pins did not move.

**The pins are this stage's proof, not a standing record**: they hold the notebook's compendium as 17e1aa5268 painted it (a page of water,
copper's page and the table's tiles among them), so a later stage that changes what a page says re-pins them in its own TDD, as it
re-makes any golden; a stage that changes no page moves none.

## The review of cbe8a5b73 (one round)

The review (blocked) found that the first tests pressed the list, the table and a page's rows, and none a page's own controls; six findings,
all of one kind: a place that did not know the body might be hosted elsewhere, or that the host's design is not the screen.

1. **RB1 with the search open.** The "with ..." search hung under its button with no bound (`pred_list_rect`), so in a small tab its list was
   painted over the room and its choices named there, while the tab refused the press. Now one rule, in `pred_search_rect`: the list stands
   under the button; where the most it can take (8 rows and its note) would leave the page's view it stands over the button; and it is held
   within the view. It takes the room of its most, not of its rows, so that it does not jump as the typing narrows it (SM1). In the notebook,
   where the button stood low enough that the most would have left the view, the list now stands over it (a list that fewer rows would fit
   under moves too: the rule is the same one there); where the button is high the list is where it was (the pins open no search).
2. **A grey name pressed in the tab** pushed its box (the design's) as a `NameSpot` (the screen's): `pred_unmet_press` maps it with
   `ref_to_screen` (the host's `to_host`; the notebook's identity).
3. **The search's hover row** compared the row (design) with the pointer (screen): `ref_ux(name_px)`, `ref_uy(name_py)`, as `comp_press` does.
4. **The tab is a cover.** One helper, `tab_covers(x, y)` (`tab_live()` and the rectangle), used by every place that treats a panel of the
   screen as over the room: `room_at` (the zoomed view, hover, the room's presses), `knob_press` (a burner card's knob under the tab took the
   press before `ref_tab_press` ran), `a11y_regions` (a region "reference tab": `covered_by`, the HUD labels' `label_covered` and the tree's
   group of a thing under it) and `covers()` (the kept beam's tiles hidden). The places that name the notebook as a cover, searched
   (`NOTEBOOK.has`, `notebook_open &&`): `room_at`, `knob_press`, `a11y_regions`, `covers()` (these four: the tab too); `lists_wheel` and
   `ui_log` (the notebook's own lists: not a cover); `notebook_press` and `ui_reference_body` (the notebook's own presses, the tab's after);
   `Ui::locate`'s notebook rows (its own names).
5. **Tests of a page's own controls in the tab**: see below.
6. **The wheel test** now compares the distance with 3 x 44 x s (a row a notch at the tab's scale), in a tab (380 x 500) in which the list is
   far longer than its view, so that the scroll's limit is not what stops it (in the tall tab the 30 met substances overflow its view by
   33 design px, which is what the first test's loose bound hid).

**Design against screen, searched.** Every `NameSpot` pushed (`ui_compendium.cpp`, `ui_compendium_page.cpp`, `ui_ptable.cpp`,
`ui_reference.cpp`, `ui_name_cards.cpp`) is pushed while painting, under the host's `RefScope`, and is mapped by `paint_reference_body`; the
one pushed at a press (`pred_unmet_press`) was the one that was not (2). Every use of the pointer (`name_px`, `name_py`) in the body:
`pt_frame` (`pt_at_screen`), the wheel and the pan (`ref_host_at`), the search's hover row (3). No other.

New tests (`test_reference_body.cpp`): the search open with its button low in a tab a page scrolls in (`check_within`, every choice located
within the tab, the hover row lit under the pointer, a choice pressed); the calculator's fields typed into (minutes, degrees); a run, its
grey name pressed frame by frame (its card beside the tab, level with the name, from its first frame: not placed by the design and moved), a
source's box open within the tab; `page:goto` and a property's source box in the tab; the tab as a cover (the knob under it takes no press,
`covered("item:burner")` says "reference tab").

**Failed first**: one run of the new tests on the unmended code (the tests alone on 388a3fb38d's source, before any of the mends: remote run
483b0131b, GitHub 52122932369; the two before it, 80ad5daa7 and 10b52e407, showed (3) and (4) only: the first of them the test's band for
"low" was too high and the card was looked at after the frames that moved it, so (1) and (2) passed; both were made to see what the review
read). In 483b0131b: (1) `check_RB1`: "the search open, its button low: command 168 (a text) at 1518, 511 is outside 1500, 60, 380 x 500"
(the list's first choice painted under the tab's foot); (2) the grey name's card, in the first frame after the press, "beside the tab: no, at
797, level with the name: no, 670 to 862 against 442", and open in 1 of the 12 frames; (3) "the row under the pointer is not lit"; (4)
`covered("item:burner")` empty and "the knob under the tab took the press: valve 1". Seven assertions failed of 3797; the rest of the file
passed (the tab's other presses, the wheel in its new tab, `page:goto` and the source's box).

## The second review (of 9447ccaa3): six findings, one round

(Its finding 3, the list's side latched as the search opens, is CUT: see "The cut" below.)

1. **The floor was a number, and wrong.** 420 design px held the list, not the table (its last row ends 492 under the body's top, its foot
   line under that): at 320 x 255 the f-block and the foot were painted and found below the tab. The floor is now computed (see "How small a
   rectangle may be"), `Ui::reference_least` tells it, a test derives the table's extent from what is drawn and holds the floor to it, tight.
   The false "both fit at the floor" is corrected above.
2. **The least rectangle with every body**: the list, the table (its last slot found within), an element's page, a substance's page, the
   search open, a source's box (RB1), and a pixel under it (in height, in width): "too small", nothing found, nothing answered.
3. **The search list's side jumped** (330 design px, in one frame, as a scrolled page's button passed the line where the longest list no
   longer fit under it): the side is decided as the search opens (`pred_over`, from `pred_overflows`) and kept while it is open; the list is
   held within the view, so it moves as the button moves and then stays at the view's edge. A frame-by-frame test scrolls the page under the
   open search. The notebook's reference page changes here and only here (the opening line, the CHANGELOG and GAME_SPEC §13.33 say so): with
   the search opened with the button low, the list is over it.
4. **A source's box above its marker** was not bounded at the top: held within the view (`page_cite_rect`), as the search is.
5. **A part taller than its view** (the calculator's answer, its box with it) lost its ground, outline and title: `page_part_shown` and the
   Box's painting now hold such a part to the view (above). At the new floor the view is 438 design px and the answers tried (silver
   nitrate with sodium chloride; sodium chloride with potassium nitrate, "it would go back", with its K and Q) have boxes the view holds, so
   the test that their ground is painted passed on the unmended code too: the rule is a defence for an answer taller than any tried, and no
   state reachable in the tests exercises it (unproven, below).
6. **One `Hand` in every file** (ODR): the tab's pieces moved to `reference_tab.hpp`; the macro is gone.

**Failed first** (the new tests alone, on the tip 9447ccaa3's sources: remote runs `47a39f19d` (GitHub 52130446893) and `f7b8a4735`
(GitHub 52131285170); `42609d525` (52129868352) before them stopped at a test of mine that did not scroll to the run button): in
`f7b8a4735`, seven assertions of 4882: (1) a rectangle a pixel under the new floor (320 x 311) still shows the list and the door
(`compendium:search`, `compendium:ptable` seen, 71 commands drawn) and the one under it in width a page's "back" is found; (3) "the list
moved 224.017 px in a frame" (the allowed 8); (4) "the K source open at 0.45: the cite's box at 1570, 49.7, 229 x 164 is outside 1500, 60, 320 x
310" (its top above the tab: 10 px over). Not shown failing on the tip: (2) at the least itself (the table fits 312 px: the tip's floor
fails it only below 311, which (1) shows) and (5) (above). The floor test and the ODR split do not compile or are not seen on the tip (the
API is new).

**Runs of the second round**: early (new tests on the old sources) 47a39f19d and f7b8a4735, above; the batch with main merged 0c89f61cc
(GitHub 52132003876: the pins of the page and the element page moved with main's Stage 1652, and two of my tests did not scroll to the answer);
the cut a11y and secret_log tests d1862730a (52132120439) passed; the new tests and the pins 06ec7ac (4.3 min) passed on the tip c20e1c83a;
the commit gate on c20e1c83a (GitHub 52137495085) passed.

## The third review (of 3219ba15a): two majors, three minors, one round

(Its findings 1, 2 and 3, the side kept through the fade, the single place for typing and the eased list over a low button, are CUT: see "The cut" below. Findings 4 and 5 stay.)

1. **The side was reset as the search shut** (`pred_over = pred_picking && ...` ran on the closing press too, so a list over a low button
   fell to the under side while it faded: 44 px in one frame). Now `pred_over`, the rows and the query are set only as the search OPENS and
   kept through the fade; the closing press no longer clears the query (the fading list is the list that was there). Tested frame by frame
   for the three ways it shuts: its own button, Esc, a press elsewhere on the page.
2. **Typing had no single place** with the tab and the notebook both open. One rule (`ref_focus_press`, run before the screen's press chain):
   a press outside the body (anywhere else, the notebook's own fields too) gives up the body's focuses (`comp_focus`, `page_focus`, the open
   "with" search, shut as a press elsewhere shuts it); a press on the body in the tab gives up the notebook's (`note_focus`, `calc_focus`,
   `plan_focus`). Typed letters then land in the field pressed last: tested both ways for the compendium's search, a page's field and the
   open "with" search against the notebook's calculator field.
3. **The list over its button was placed for eight rows** whatever it held (190-220 px above the button with one or two matches): over the
   button, the box's FOOT is anchored to it and the rows it takes are eased (`pred_rows`, `FOCUS_FADE_S`) as the typing changes how many it
   holds, so its top moves by a step a frame (see the fourth review: the first form of this took the room of the choices at once, and its test could not fail).
   Under its button the list is as it was.
4. **A float's last bit** refused the least rectangle at 529.26 (one width in 38 200 a hundredth apart): `usable` allows 1e-5 of slack on the
   scale and on the height; the test asks the API for every width from 318 to 700 in hundredths and adds nothing to what it returns.
5. **Docs**: ARCHITECTURE says 516 (`reflayout::least_body`), and the notebook's page view is 832 here (1010 less 178), not 732.

**Failed first** (the new tests alone on the unmended sources: runs `ca0a49c80` (GitHub 52141207296) and `19fa39b49` (52141880260)): (1) "the
list moved 44 px in a frame while it faded"; (3) "the list's foot note is at 331, the button at 503"; (2) "the tab's search took letters typed in the
notebook's field: 0 rows, 1 before" and "the notebook's field says ''"; (4) "1 of 38200 widths' least rectangles are refused, the first at 529.26"
(found by the same arithmetic in float before the run). Not failing on the unmended code: the narrowing frames test (the search field did
not move on the unmended code, whose box stood for eight rows always; it holds the step on the mended) and Esc and a press elsewhere (they
never reset the side: the tests cover them as the paths the latch must keep).

**Runs of the third round**: the batch with main merged `fix6` (GitHub run of the 21 files; its one failing case was my focus test's own
reading of the notebook's field, mended), the cut a11y and secret_log tests `42e5cbc48` passed, the new tests alone `2f467f877` passed, the
commit gate on the tip (GitHub 52145920665) passed.

## The fourth review (of c6e7b54e4): one blocker, one major, one minor

(All three belong to the cut list work: see "The cut" below; the honesty pass's rows for the list, the shut search and the focus go with it.)

1. **The list jumped as rows were added** (BLOCKER): over its button, `pred_rows()` eased from 1 while the room it kept in the view took the
   number of choices at once (8), so the box's top went up 178 px in a frame and, for the 0.15 s, the foot was off the button and all
   eight choices were painted under a box sized for one. Now the room is taken from the eased rows alone, and the choices shown are as many
   as the eased box holds (`pred_shown()`: the painted rows, the pressed ones, the tree's and the located ones agree): they appear as rows
   are added, none is outside the box; growth and shrink are the same rule.
2. **The narrowing test could not fail** (MAJOR): `open_silver` remembered only two substances (the page's own left out), so the search
   offered 0 or 1 and the rows were 1 for every query. It now remembers `many()` and the silver nitrate (`open_silver(hand, true)`), asserts
   that eight are offered at the start, that typing "nacl" takes rows away and that deleting the letters brings eight back, and asserts per
   frame that the box's foot does not move (1.5 px) and the field's top moves at most 10 px (the run measured 7.2 px: seven rows eased over 9 frames; the unmended code 20.5).
3. **A press outside the body gave up the body's focus only after earlier handlers** (MINOR): `ref_focus_press` now runs at the start of
   `Ui::pointer`'s press edge, before any handler (a booknote, a Supplies search, a knob, a label, a name); a press in the body or in the tab
   keeps its own focus as designed. Tested with a burner's knob and a Supplies search.

**Failed first** (run `99408e15f`, GitHub 52149746767, the new tests on the unmended sources): the list test "the list's foot moved 20.5
px: it is not on the button as rows come and go" and "the search field moved 20.5 px in a frame"; the knob "the compendium's search took
letters typed after a knob was pressed: 0 rows, 1 before". The Supplies search part passed on the unmended code (the letters go to the
Supplies search, whose handler is before the compendium's in `type`): it guards, it does not fail first.

**An honesty pass over this stage's frame tests** (each: does it fail on the code before its mend?):
- the grey name's card, frame by frame: yes (run 483b0131b: the card open in 1 of 12 frames).
- the search under a page scrolled, frame by frame: yes (224 px, runs 47a39f19d, f7b8a4735).
- the search shut by its own button: yes (44 px, run ca0a49c80); shut by Esc and by a press elsewhere: no, those paths never reset the side
  (they guard the latch).
- the list gaining and losing rows: no, before this round (its memory offered no rows to add); yes now (20.5 px, run 99408e15f).
- the door's ease in the tab and the table's button back (the first round): not shown to fail: the "compounds" button and the strip-less
  door are new in this stage, so there is no earlier code to fail; the test holds the ease of Stage 1581 the tab reuses, and would fail on
  a button that appeared at once, which was not tried.
- the least rectangle at every width: yes (run 19fa39b49, 529.26).


## The cut (the Judge's order, the user's authority relayed, 2026-12-27)

The list work had grown past the stage: four review rounds on the calculator's "with ..." search list (where it stands, how it eases, whose
typing it is) and one real regression it caused. The stage lands the Rect mechanism alone; the notebook changes NOTHING.

**Cut (returned to main's code, `ui_predict.cpp` is main's but for the two mappings below):** the list's side latched as the search opens
(`pred_over`, `pred_overflows`, `pred_most_h`); the list's foot on the button and its eased rows (`pred_rows`, `pred_rows_aim`, `pred_shown`);
the query and side kept through the fade; `ref_focus_press` (a press outside the body gives up the body's focuses, one in the tab the
notebook's). Their tests went with them (the search shut by its button, Esc or a press elsewhere; the list gaining and losing rows over a low
button; typing to the field pressed last; a press outside the body before an early handler). The whole work stands unchanged on
`origin/stage-1649-list-work` at a2c9b2a561 (not pushed to again).

**Kept (the Rect mechanism's):** the hover row and the grey name's spot mapped between the screen and the host's design (`ref_ux`/`ref_uy`,
`ref_to_screen`); the tab's own press path; `page_view()`, `comp_list()`.

**The list's place.** In the notebook it is main's, exactly: its field 4 px under the "with" button, the box under it. Main's list can pass the
notebook's view's foot where the button is low (nothing holds it there), so "exactly as main" wins in the notebook and the clamp is not applied
there: the notebook's own host (the identity map) takes none. In any other host (the tab) the list's top is shifted up by what it would take
below the body's view (and not above the view's top): one rule, continuous in the page's scroll, so the list stays within the tab (RB1; the
tests keep the search open with its button low in a tab, and at the least rectangle). Pinned: `test_reference_body_pins.cpp`'s search pin hashes
the notebook's commands with the search open, the button as the page opens and the page read down, the numbers made on origin/main.

**Typing, honestly.** With no exclusivity rule: the compendium's search and a page's fields take letters before the notebook's calculator,
planner and note fields (the order of `Ui::type`), as on main in the notebook. A press in the body sets the body's focus, a press in a notebook
field gives the body's up (the notebook's own code, as on main). A press in the tab on something that is not a field leaves a notebook field's
focus as it was; a press elsewhere on the screen than the notebook leaves the body's focus, so with the tab open and a body field focused,
letters typed after a press on, say, a knob still go to that field. That limit is the list stage's.

**Checked in this stage:** the "with" choice is picked by the pointer in the notebook, in the tab and in a pair side by side, as on main
(three person-paced tests; the pair's is a bench that opens `both`, its notebook pressed through `window_to_half`). No test existing on main
is changed (the stage's tests are all new files).

**Findings left for the list stage** (the last review's, with the earlier rounds'; the work stands on `origin/stage-1649-list-work` a2c9b2a561):
1. The focus rule read the window's point before `window_to_half`, so in a side-by-side pair every press on the notebook counted as outside
   the body and a "with" choice could not be picked (the regression).
2. The old test limits must not widen (6 px field top, 1.0 px foot, three rounds), and the eight-row case beside it needs a limit derived,
   not measured.
3. and 4. As relayed by the Judge, the same kind as 2 (a limit chosen from the run; a case that could not fail): the stage's order did not
   carry their text, to be read in the review of a2c9b2a561.
5. The reason given for 10 px was wrong: seven rows of 30 design px at 0.717 over 9 frames is about 16.7 px a frame; a one-key 1 to 8 case is needed.
Earlier rounds, one line each: (round 1) the search's choices below the tab's foot and the grey name's card placed by the design; (round 2) the
side of the list jumped as a scrolled page's button passed the line where the longest list no longer fit under it, a floor that was a number;
(round 3) the side reset as the search shut, typing with no single place, the list placed for eight rows whatever it held; (round 4) the list
jumped as rows were added (the room taken at once, the rows eased), a narrowing test that could not fail, the focus rule after earlier handlers.

## The cut stage's review (of 737a1f2ef): four findings, one round

1. **BLOCKER: the source box's clamp ran in the notebook too**, so on a long page (oxygen's) the box, once its marker scrolled away, stayed
   at the top of the notebook's view over the rows and took presses on their "›": "the notebook changes nothing" was false. The clamp (and
   the list's) now runs only outside the notebook's host. The notebook's source box is pinned (`test_reference_body_pins.cpp`: copper's page,
   a source open, read down a little, read to the end; numbers made on origin/main).
2. **MAJOR: in a tab the box stayed at the view's edge after its marker left**, nothing showing what it belonged to, covering controls that
   `locate` still reported. In a tab the box now shows as much as its marker is in the view (`page_cite_share`: the part's own fade by how
   far it passes the view, so no pop), is found (`page:cite:`) and pressed only while it is wholly shown, and is out of the tree when the
   marker is out. Decision: it stays OPEN (a press on the marker or Esc shuts it as before) and comes back with the marker when the page is
   read back. A test scrolls the marker out and back.
3. **MINOR: `pred_unmet_boxes` was one map for both hosts** (cleared and refilled by each host's paint, the tab's last), so a grey name
   pressed in the notebook took the tab's box, at the tab's scroll. Each host has its own (`pred_unmet_boxes`, `pred_unmet_boxes_tab`). A
   test has both hosts showing the page, the page read to the tab's (later) end, and a grey name pressed in the notebook.
4. **MINOR: `RefMap::identity()` went by position and scale** and `ref_has_strip()` and the clamps used it to mean "this is the notebook":
   a tab at the notebook's corner and width would have lost its "compounds" button and the clamps. `RefMap::notebook` is an explicit flag,
   set by the notebook's own paint and press path alone (`ref_map_of(REF_DESIGN, true)`); `identity()` stays what the arithmetic needs
   (the same map). A test puts a tab at the notebook's corner and size: the table has its button back, the search list is held within it.

### The same review's second pass (of f8639acd1): one major, three minors

1. **MAJOR: the source-box test asked the tree and `locate`, never what is painted.** It now reads the box's texts from the draw list: at full
   alpha with the marker in view, none drawn once the marker is out, and the alpha's step a frame bounded as the fade's own formula says
   (`1 - out / COMP_FADE_PX`, 14 design px: a page step of d design px moves it by 255 d / 14; d is the greatest step the marker made in
   view, and must be under 14 or the test says so). Shown failing with `* page_cite_share()` dropped from the paint.
2. **`page_cite_share` was 1 in a tab with no marker on the page** while `page_cite_rect` is empty at the design's corner: an empty card painted
   outside the tab for the ~0.15 s the box fades after "work it out" is pressed again. It is 0 there (the notebook's stays 1: main's); a test
   presses "work it out" directly with a source's box open and clear of the button (no field pressed first: a field's press shuts the box through `shut_cite` before the marker goes) and checks RB1 on each frame until the answer is back. Shown failing with `page_cite_share` returning 1 for a missing marker: an empty card is painted at 926, -57, outside the tab, in every frame of the box's fade, about nine (run ff41af0a8); the first frame after the press is required to have the old answer and its source marker gone, so that a press not taken fails the test.
3. **Docs and the press.** The pin is on copper's page (the TDD said oxygen's). The box is pressed only while wholly shown, as it is found
   and listed (`page_press`: `page_cite_share() >= 1`); a press on a half-faded box goes to what lies under it (a test).
4. **`details_foot` was put back only where the map is not the identity**: a tab at the notebook's corner and width left the buttons' foot in
   the details column's. It is put back for every host. The mend has no visible effect and no test: `paint_readout` runs before the tab in `paint_screen_own` and sets `details_foot` to 0 on each paint, so a leftover foot changes nothing drawn (the corner test checks the "compounds" button and, with the search open and then shut and the page's way back pressed, RB1, the names and that the tab changes only its own commands, in a tab at the notebook's corner and size; it does not check the foot).

The pair test is still not shown to fail: the preserved list-work tip, which has the focus bug, passed it (run 124de9614), and no corruption of the cut
code was tried; it guards the pick on main's behaviour and nothing more is claimed.

## Unproven / open

- The tab's own panel (background, title, the button that opens it) is Screen's: the body's commands are tested within the rectangle given.
- The table at 60% has 7 px numbers at 4 px; a person's reading of that is Screen's judgement of the tab's width (the user judges by eye).
- Two hosts with different heights share the list's scroll (design px): at the shorter one the scroll is clamped to its own most, so a
  scroll set in the taller one shows clamped in the shorter.
- A calculator's answer taller than its view (438 design px at the floor): the rule that holds its box to the view is untested by any state
  reachable here (no answer tried is that tall); its pieces (`page_part_shown`'s slack, the Box's clamp) are read, not run, in a short tab.
- The floor's foot-line room (24 px) is a layout constant (`reflayout::PT_FOOT_ROOM`); a later change of the table's foot must move it, and
  the floor test holds the foot line to within 36 px of the last row, not to a drawn foot.
