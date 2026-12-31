# Stage 1781: every vessel goal's label is seen: placed clear of the checklist and the help card (GAME_SPEC §13.5)

The user (2026-12-31): "Every goal should have a goal label visible on screen, pointing toward where it's checked."
Place 20 and four_clear_cups showed goals with none. This stage is the first part: the placing, and the check (GL1).

## Cause (found by a sweep of the 80 opening views, `choose()`, 1.5 s, 1920x1080)
`follow_labels` placed each vessel's stack knowing only the other stacks. `label_covered` then took any label that met a
screen region (the help tab or card, an open drawer) out of what is drawn and told, and the checklist painted over a label
beside it. four_clear_cups: the soda and saltpetre labels fell under the help tab (not drawn, not told), the water's half
under the checklist. Balloons wore no label at all (`kind == "balloon"` was left out).

## Change
1. `Ui::Impl::label_keep_clear()` (ui_labels.cpp): the checklist's rows as one rectangle, the help tab or card, the open
   drawers and the other regions `label_covered` hides a label for. Placing keeps a stack off them (a leader may pass behind).
2. One placing rule: a goal's label stands over its OWN vessel's mouth on the lowest tier free; none free: its SHORT form (the
   tab with its number and sign, 50 px; the words stay in the checklist, and grow from the tab, eased, under the pointer, drawn
   over the others); still none: the short form at the nearest place clear of every cover, never over another vessel's mouth, its
   leader slanting; a vessel behind a drawer: the short form beyond the drawer's edge. Nothing is hidden. In four_clear_cups'
   opening view the water's mouth lies under the checklist's column (no tier is free there): its tab stands 30 px beside it.
3. A balloon wears its goal labels as a vessel does.

## Tests
`native/tests/game/test_goal_labels_seen.cpp`: GL1 over all 80 opening views (135 goals) and its self-test.
With the cabinet open (carry_safely, four_clear_cups) every goal label told without it is told, clear of the cabinet and of each other.
GL1: a vessel with n goals has n goal labels told; a goal with an item has a goal label of that item told, inside 1920x1080, meeting neither a checklist row nor the help tab.
The self-test: the check fires on a label taken away and on one set under the checklist.

## Moved tests
`goal look: the pointer over a goal's label that an open panel covers lights no row (Stage 1772)`: with the cabinet open the labels
stand clear of it, so the case holds a control (the panel shut: the pointer on a label lights its row, 30 frames) and then the
pointer where a label stood, on the cabinet, settled: no row.

## Fail-first
fails on base: the opening-view case (four_clear_cups: soda, saltpetre not told, water under the checklist; empty_flask, balloon_full: no label)
passes on base: goal look: the pointer over a goal's label that an open panel covers lights no row (Stage 1772): it holds a pointer over a covered label lights no row, true before and after; only where it looks changed

## Not covered (owed, the next parts of goallabels)
- With the cabinet open a label displaced by the checklist's column pushes the next along (GL1 holds only: told, over no other mouth, clear of each other); the edge arrow.
- A tail to the wrong vessel (the elements carry no tail: needs the label's anchor in the tree).
- Drawers opening and panning/zooming a vessel off the screen: the label at the edge, pointing toward it (SM1).
- The check along each puzzle's solution, a few frames a second (the walks; the long tier).
- The 17 goals with no item: the whole-grid rectangle (checked anywhere on the bench), the storage tab (handed in to a slot); owed to the storage stage.
- Place 20 (no_cold_bath): at its opening view the tube's label is told and clear; the user's case is a state after play.
