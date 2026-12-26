# TDD 1487: the reference's "elements" page is the periodic table

The inbox's answer to q1473 (2026-12-25): the notebook reference tab's own "elements" page (Stage 58: periods 1 to 4,
every element the tables hold lit, with its standard atomic weight) shows what Stage 1411's hidden slots hide. That is
against the user's unlock design (2026-12-24: "hidden slots ... When a slot is encountered and looked at by the player,
it's discovered and opened in the periodic table") and against q1211's first point (a hidden slot shows "?" and its
outline only). Puzzle advised on 12-24 to grow the reference's table, not to make a second one. So the page becomes the
table: one view, not a second list. Stacked on Stage 1367 (which holds 1411's table). GAME_SPEC §13.33, §13.1's
reference line (Stage 58), §18 PT1; `docs/roadmap/COMPENDIUM.md` row d2.

## The decision

Two ways were weighed:

- **A. `notebook:ref:elements` opens the compendium's periodic table**: the same view (`paint_comp_views` with the
  table chosen), the same slots (`ptable::slots` of the same `compendium::Memory`), the same keys, cards, pages and
  PT1. The tab's entry is a door to it, and Stage 58's page (its 36 hard-coded symbols, its list of the tables'
  weights) is deleted.
- **B. The page and its tab entry are removed**: the table stays reachable only by the compendium's switch.

**Chosen: A.** One view reachable from both places, with no code of its own: the entry is the compendium's switch's
"periodic table" half seen from the tab bar. B would hide the table one step deeper than the page a player has found
since Stage 58, and would change the tab bar (four entries to three) and the play that pictures it for nothing gained.

### What A means on the screen

- **One state, told by both controls.** `reference_page` stays the tab bar's index, but 0 ("elements") is no longer a
  page of its own: a press on `notebook:ref:elements` sets `reference_page = 1` (the compendium) and chooses the
  table; a press on `notebook:ref:compendium` sets it and chooses the list. The tab bar's chosen entry is read from
  that one state: "elements" is chosen while the compendium shows the table (`reference_page == 1 && comp_table`),
  "compendium" while it shows the list. The compendium's own switch (`compendium:view:substances`,
  `compendium:view:table`) sets the same `comp_table`, so the tab bar and the switch never disagree: a press on the
  switch's "periodic table" half lights the tab bar's "elements".
- **Eased as the switch is (SM1).** The choice goes through one function, `comp_choose(bool table)`, factored out of
  `comp_switch_press`: while the compendium's views are shown it eases from where it is over `FOCUS_FADE_S` (Stage
  1411's rule); from another reference page (reactions, solubility) it is set at once, as the reference's pages have
  always swapped.
- **A page open closes.** As a press on "compendium" does since Stage 1295 (`page_trail.clear(); page_back_to()`), a
  press on "elements" with an element's or a substance's page open goes back to the table. A page opened from the table
  goes back to it (`page:back`), the "elements" entry still chosen.
- **Where the reference opens.** On the compendium's list (`reference_page = 1`, `comp_table = false` at the start,
  1411's start), where Stage 58 opened it on its "elements" page. Not on the table: `page_back_to` returns to the
  compendium's views as the switch was left, so with the table as the start a page opened from a card on the bench (the
  notebook never turned to the table) would go back to the table, where Stage 1295 sends it to the list ("from a card
  elsewhere: back is to the list"), and 1295's back cases would move. (The other way is a question for the inbox, low.)
- **Nothing else moves.** `ptable_shown()`, `pt_frame`, `pt_press`, `pt_locate`, `pt_said`, `paint_ptable`, the tree's
  `ptable:<z>` group, the cards and the pages are 1411's, untouched: the table is still drawn only by
  `paint_comp_views`. Memory: a slot is seen only by a rest on it, the keys' focus on it, or its page opened from it;
  the entry itself sees nothing (the pointer is on the tab bar). Progress's file (`chem-progress/1`) is unchanged.

### What goes

- `paint_reference`'s `reference_page == 0` branch (ui_aids.cpp): the 36 symbols of periods 1 to 4, `held` lit from
  `lab_table()`'s elements, and "in the simulation's tables (standard atomic weights):" with each element's weight. The
  weights are not lost: an open slot's page (Stage 1295, `page:element:<symbol>`) and its tree value give its standard
  atomic weight from `data/elements.json` (CIAAW's), sourced; the tables' own `mass_ug_per_mol` is the calculator's
  (it refuses an element the tables lack, naming it).
- Nothing else is deleted; the tab bar keeps its four words ("elements", "compendium", "reactions", "solubility") and
  its names (`notebook:ref:<...>`), so the play and every test that presses the entry still find it.

## PT1, still held

`ptable::check_PT1` is unchanged and still reads every slot's drawn words and tree words. What changes is that the
reference no longer has a second drawing beside it: Stage 58's page drew every symbol of periods 1 to 4 and every weight
the tables hold whatever the memory said, which PT1 never looked at because it was not the table. Stage 1487's third
case holds the whole page to it: no word drawn in the notebook, and no word of the tree's `notebook:`, `compendium:` and
`ptable:` elements, is a hidden element's symbol, name (any case) or weight (as the file has it, or to three places as
the old page drew it). Against today's code it fails on the old page's "Na", "Fe", "He" and their weights.

## Tests

`native/tests/game/test_elements_page.cpp` (new; person-paced, as `test_periodic_table.cpp`: the pointer glides as a
hand does, a frame at a time, and presses only what `Ui::locate` finds on the screen). All three fail against today's
code (the entry draws Stage 58's page; `compendium_view()` stays "substances"; no `ptable:<z>` is located):

| Case | What it holds |
|---|---|
| `elements page: at a person's pace, the reference's elements entry is the periodic table: a hidden slot is "?", a found one open, and Stage 58's list of weights is gone (Stage 1487)` | the reference opens on the compendium's list ("compendium" On); the entry shows the table ("Compendium: periodic table", "2 of 118 found"); the tab's "elements" On and "compendium" not, the switch's "periodic table" On; `ptable:29` (looked: open, "Cu" drawn) and `ptable:11` (hidden: "? " alone) located; the old page's line and weights not drawn |
| `elements page: at a person's pace, an element looked at in the compendium opens on the elements page too, the same slot with its new dot, seen by a rest, its page by a press, and back to the table (Stage 1487)` | a rest on malachite's name in the list looks at Cu, H, C, O; the entry then shows Cu's slot open, new, faded in, its dot; the switch's table gives slot for slot the same view (open, new, symbol, rectangle); a rest on the slot opens its card and clears its dot; a press opens `element:Cu`; back comes to the table, "elements" still chosen |
| `elements page: a hidden element's name, symbol and weight are drawn nowhere on the elements page and told by none of its tree, PT1 on the screen (Stage 1487)` | every element of the file looked at but Na, Fe, He, Cs; reached by the entry; each slot's words (drawn and the tree's) pass `check_PT1`, each hidden slot draws "? " alone; then the whole notebook's drawn words and the tree's notebook, compendium and table elements tell none of the four |

### Tests that change, and why

| Test | Today | After |
|---|---|---|
| `test_calculator.cpp`: `calculator screen: the notebook's tabs, the reference's pages from the tables, a formula refused saying why (Stage 58)` | presses `notebook:ref:elements`, `CHECK(p.drawn("Cu  63.546 g/mol"))` | **fails**: the line is gone. Changed to `CHECK(p.drawn("Compendium: periodic table"))` and `CHECK_FALSE(p.drawn("Cu  63.546 g/mol"))`, each press followed by a third of a second's frames (the Pupil's `tap` runs no frame, and the list and the table ease one into the other over `FOCUS_FADE_S`: at the press's own frame the view coming is not yet drawn); the case's words "the reference's pages from the tables" stay true of reactions and solubility |
| `test_compendium.cpp`: the 1277 progress case (`... a slot is new until it is seen in the periodic table ...: the reference's elements' page sees nothing`, line ~314) | presses `notebook:ref:elements`, checks `looked_elements()` and `progress()` unchanged | passes unchanged (the pointer rests on the tab bar, not on a slot), but its comment names a page that no longer exists: reworded to "the elements entry shows the table, and opening it sees no slot: a slot is seen by a rest on it" |
| `test_periodic_table.cpp`: `periodic table: progress round-trips byte for byte, ... a slot seen is kept seen (Stage 1411)` | "the old elements' page clears nothing now", presses `notebook:ref:elements` then `ref:compendium` then the switch's table | passes unchanged (the entry now shows the table, but sees no slot); comment reworded, and the three presses may become the one entry press |
| reached by the start's change (the reference opens on the compendium's list, not Stage 58's page), expected to hold: `test_acid_chart.cpp` (every tab's close button overlaps no element of its group: the slots are the group `periodic table`), `test_calculator_screen.cpp` (`open_page`, and the frame-by-frame case at line ~463, which presses `ref:compendium` and looks for a row in the next frame: the list is already shown), every 1277/1295/1404/1411 case that calls `open_compendium` (presses `ref:compendium`: the list) | | run all of `test_compendium.cpp`, `test_compendium_page.cpp`, `test_periodic_table.cpp`, `test_calculator.cpp`, `test_calculator_screen.cpp`, `test_acid_chart.cpp`, `test_name_cards.cpp`, `test_elements_page.cpp` before the ask |

No GUT test of the Godot host names the page (`engines/godot/tests`: none), nor does the host (`native/hosts/godot`:
`ChemLab::elements` is the accessibility tree's, Stage 262).

## Tutorials, puzzles, plays, records

- `data/tutorials/`, `data/puzzles/`, `data/puzzles.json`, `data/experiments.json`: none names the reference's page
  (grepped for `ref:elements`, `tab:reference` and "elements" as a word of a check or a step).
- `data/plays/calculator.json` (Stage 58's play, for pictures) presses `notebook:ref:elements` and takes the shot
  `reference-elements` with the mark `elements`: it still plays (the name stays), and its picture is now of the table.
  No record holds that shot (`bench/o4/screenshots.json` does not name it) and no test plays the file.
- `bench/sessions/` (demo, pressure), `bench/smooth/` (the SM1 walks), `bench/verify/`, `data/sessions`,
  `data/smooth.json`: none opens the notebook's reference tab. **No record moves**, no digest, no session's record; `data/`
  is unchanged.

## Docs the build owes

- GAME_SPEC §13.1's reference line (Stage 58's; the "elements" entry: "the periodic table's first four periods with the elements
  the tables hold lit and their weights") becomes "(Stage 1487) the compendium's periodic table (§13.33)"; §13.33's
  "The reference's "elements" page (periods 1 to 4, the tables' elements) sees no slot" becomes "The reference's
  "elements" entry opens this view, its tab chosen while the table is (Stage 1487)"; the version's minor.
- `docs/roadmap/COMPENDIUM.md`: row d2 (built: the reference's entry is the table, 1487) and the paragraph above the
  answers ("It grows the notebook reference tab's table (periods 1–4 today, `paint_reference`)").
- `docs/ARCHITECTURE.md`: the lab's clause (no new header or directory: the map is unchanged); the CHANGELOG entry.

## Questions

- **For Screen**: with the tab bar's "elements" and the compendium's switch both choosing the table, the view has two
  controls for one state. Recommended for this stage: keep both (the switch is where a reader of the list looks; they
  cannot disagree). Should a later stage retire the switch (the tab bar then the one switch of q1211's fourth point), or
  should the tab's word become "periodic table"? Neither is built here: either changes 1411's tests and the search
  field's width.
- **For the inbox (low)**: the reference now opens on the compendium's list, where it opened on Stage 58's page.
  Recommended as written (no 1295 case moves: a card's page goes back to the list). The other way, the table first,
  needs `open_page` from a card elsewhere to choose the list (at once) so that back still comes to it, and changes one
  check of the first case.

## Phases

| Phase | What | Test |
|---|---|---|
| 1 | `comp_choose` out of `comp_switch_press`; the tab presses (ui_notebook.cpp), the tab bar's chosen from the one state (ui_aids.cpp), the start (`reference_page = 1`, ui_impl.hpp; `comp_table` stays false); the old page's branch deleted | the three cases |
| 2 | the changed tests above; GAME_SPEC, COMPENDIUM.md, ARCHITECTURE.md, CHANGELOG | the reached files, one run |

**Tests run** (2026-12-25, night): every changed source syntax-checked alone (`c++ -fsyntax-only` with the lab_tests
flags: `test_elements_page.cpp`, `test_calculator.cpp`, `test_compendium.cpp`, `test_periodic_table.cpp`, `ui_aids.cpp`,
`ui_notebook.cpp`, `ui_ptable.cpp`). Not yet run: `make lab-tests` was refused by the slots (8.9 min here, past 300 s),
and no runner was started. Owed before the ask: the files listed under "Tests that change", in one remote run.

## Screen's review (2026-12-25)

**Retire the compendium's switch to the periodic table.** Each tab is then one view, with no second route to the same state, and 1411's tests reach the table through the tab. Nothing is renamed. The build follows: drop the switch's "periodic table" choice, and move 1411's tests to the tab.

## Built after Screen's review (2026-12-26)

The switch is retired as the review says: `comp_switch`, `comp_switch_press`, the names `compendium:view:substances` and
`compendium:view:table` (the tree, `Ui::locate`, `names_now`), the switch's drawing and `comp_search`'s narrowing are gone;
each tab is one view and `comp_choose` is called only by the tab bar. SM1: the view between the two tabs is eased, as the
switch's was (`FOCUS_FADE_S`, from where it is), not absent; from another page (reactions, solubility) it is at once.
1411's tests reach the table through `notebook:ref:elements` (`test_periodic_table.cpp`, the same presses; the tree check
reads the tab bar's On). A fourth case, `elements page: at a person's pace, the elements entry is reached by the hand's
glide and by the keyboard ...` (`test_elements_page.cpp`): Tab to the entry and Enter, the ease frame by frame (no frame
past half the share), the title drawn, then the hand to copper's slot, its card at a rest, its page by a click. No
record moves. Merged with main (Stages 1173 to 1541); version 0.1541.1.
