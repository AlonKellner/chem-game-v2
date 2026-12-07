# TDD 241: The cabinet's tabs, and its parts (Stage 241)

The user's request (2026-12-06): "I don't like the fact that parts are not a section of the supplies. Please merge the
parts menu into the supplies. Also, add tabs to the supplies cabinet, where each tab is a filter for a theme. One of the
tabs may be "parts", another tab is just "all", and another tab may be "vessels", another could be "materials" or
"acids" etc. This should clear a large portion of the screen." GAME_SPEC §13.1 (Layout, Supplies: its parts, its tabs),
§13.3.

**Bit:** no lab behaviour moves: every digest and session record stays as it was. The screen alone: the drawer of
signal parts (460 × 300 px beside the outbox) is gone into the cabinet, the cabinet has tabs, Storage spans the bench.

## 1. What was there (the survey, 2026-12-06)

- **The cabinet** (Stage 48, 61): the bench's supplies (its items with no square), two 100 px boxes to a row from
  y = 96, scrolled a row at a time, a search field over it (`search.hpp`, Stage 225's soft match), the trash at its
  foot. In the author mode (Stage 220) the palette is the cabinet's too. No entry has a category: the closest are the
  item's `kind`, its glassware, and what it holds.
- **The drawer** (Stage 13, 34, 97): `DRAWER{920, 760, 460, 300}` beside the outbox: six tiles (timer, monitor,
  alarm, notice, writer, controller), "create circuit" while parts are chosen, "glass tubing" (Stage 97), three lines
  on wiring. Painted as the screen's own (not the room's: blanked while zoomed). Named `drawer:<kind>`,
  `tubing:new`, `circuit:create`; 8 tutorials' texts and 7 tutorials' plays name it.
- **Storage** (the outbox, 640 px): six slots in sight.

## 2. The user's choices (2026-12-06)

| Question | Chosen |
|---|---|
| The drawer's corner | Storage spans it: the bench's full width (1120 px) |
| The tabs | 8: all, glass, materials, acids, bases, heat, instruments, parts; one with nothing in it on the bench hidden; the search within the tab |
| Where | Two rows of four under the cabinet's title and search |

## 3. Design

- **Themes** (`lab/themes.hpp`, pure): an item's themes a bit each, all's always. Glass: a vessel or balloon holding
  nothing but the room's air, a stopper, the glass tubing. Materials: one holding something. Acids and bases: a
  material whose liquid's pH (`ItemView::ph`, its speciation's) is at most 5, at least 9; where it has none past
  `PH_MOST_EXCESS` (16 mol/kg of hydrochloric acid), its free `hydrogen_ion` against `hydroxide_ion`. Heat: a burner
  (flame, oven, spirit burner). Instruments: a kind written as components names its theme in its entry
  (`KindDef::theme`: ctest `lab_kinds` keeps kinds unnamed outside their entries); a discharge lamp (a burner that
  heats nothing). Parts: the signal parts and the tubing.
  - Why pH and not the species' ions: a carbonate or a bicarbonate is a base and holds no hydroxide; a metal's salt
    whose ion takes water's hydroxide is acid as its solution is (copper sulfate 4.9, iron(III) chloride 2.1,
    aluminium chloride 3.5: chemistry, kept). Water with the room's carbon dioxide (5.6) is neither. A dry powder
    (sodium hydroxide's pellets, KHP) has no liquid and is a material only.
- **The parts' boxes**: after the supplies the cabinet shows (`refresh`: `cabinet_parts`, from box `cabinet_count`),
  the six parts and the tubing that the tab and the search leave (their words: name, "part", what they do). Drawn in
  the room's layer as the cabinet is (zoomed with it; since Stage 290 the cabinet is fixed, not zoomed); pressed as the drawer's tiles were (`begin_signal_drag` via
  `drawn_at`; the tubing's by `tubing_press`); a part let go over the cabinet goes back. Names kept: `drawer:<kind>`,
  `tubing:new` (no tutorial renamed), both now the room's (`room_name`).
- **Tabs**: `tab_rect` (columns as wide as their longer label), `tab_press` (before an item's press; not a tutorial's
  gesture: the search's and the scroll bar's kin), `choose_tab` (from the first row). `composed` filters the supplies
  by the tab (the stepping thread's batch carries it). A tab with nothing hidden (all, glass and parts never: the
  parts and the tubing); the tab chosen falls to all when its theme is gone.
- **Storage**: `OUTBOX{260, 760, 1120, 300}`, ten slots in sight (`SHOWN_SLOTS`); "create circuit" on its top bar
  (the room's layer, `circuit:create` the room's); the lab's six goal slots unchanged (`OUTBOX_SLOTS`).
- **Plays**: `lab::scroll_to` for an `item:`, `drawer:` or `tubing:new` out of sight scrolls the tab shown, then
  presses the tab that holds it (`tab:parts` for a part, `tab:all` for a supply) and scrolls again; `tap` and `drag`
  call it for those names; `Pupil::at` too, a second of a person's time; the Godot test's `_drag` by `reveal`.
- **The recorder** leaves a tab's press out (the view, not a step), and drafts "Take a timer from the supplies'
  parts".
- **The screen's work**: `panels.cabinet_tab` (schema: one of the keys), written only when not "all" (every work
  and journal before is as it was).
- **Texts**: the 8 tutorials' "parts drawer" now "the supplies' "parts" tab".

## 4. Tests (`native/tests/game/test_cabinet_tabs.cpp`, `lab_tests.cabinet_tabs`)

- Every palette supply (every kind, glassware size, species' jar) has a theme besides all; acids and bases are
  materials, by pH; a vessel is glass or a material, never both; every theme but parts has one.
- The kinds: the parts and tubing parts', a stopper glass, a burner heat, a lamp an instrument.
- The free lab: the parts' tab holds the 7 boxes and no supply; each other tab only its theme's, no part; the search
  within a tab; a part found by the search in all; a bench of a flask alone hides acids and heat.
- A part pressed in its box is made where it is put down; the tubing's box lays tubing; the drawer's words gone;
  Storage's search at its right end.
- The tab kept in the screen's work (left out at all); `lab::drag` from a part in another tab; `scroll_to` a supply
  from the parts' tab.
- The free lab's jars: hydrochloric (both), sulfuric, vinegar, copper sulfate, iron(III) chloride acids; hydroxide
  (both), ammonia (both), limewater bases; a salt's solution, a dry salt neither.
- `data/plays/cabinet.json` at a person's pace: the parts' tab and a timer from it, the acids' and a jar from it,
  the materials' searched for salt, all again.
- Changed: `test_supplies.cpp`'s probes of the first box and of a flask over the boxes moved 64 px down with them;
  `test_goals.cpp` presses the parts' tab; `test_ui.cpp`'s player finds a cabinet name as a hand does.

## Phases

| Phase | What | State |
|---|---|---|
| 1 | Themes, the tabs, the parts' boxes, Storage across | done (aad8fe5a) |
| 2 | Plays, pupil, recorder, host's test; texts; schema | done (aad8fe5a) |
| 3 | Records: sessions, golden records, person-paced times: all unchanged | done |
| 4 | Docs: GAME_SPEC §13.1, §13.3, ARCHITECTURE, CHANGELOG | done |

## Records

- `make sessions-check`: every session reproduces its record, digest for digest.
- `make verify-check` (on this Mac, `LOCAL=only`: the macOS runner failed before compiling, its ccache wrapper not
  found): all 72 golden records the same, digest for digest. (On a Linux runner, where records are only checked, 63 moved
  within their resolution and quota, alum and ammine beyond it, the same three alike on this branch's Mac run: the
  platforms' drift, not this stage.)
- `make times-check` (Linux runner): every experiment's person run within its time; `data/times.json` unchanged.

## Open

- A dry acid or base (sodium hydroxide's pellets, citric acid's crystals) is a material only: it has no liquid, so no
  pH. Asked of the user at the play-test.
- Long supply names still run into their neighbour's under the boxes (as before this stage).
