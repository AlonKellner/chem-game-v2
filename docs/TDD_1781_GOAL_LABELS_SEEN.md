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
2. Where no tier over its mouth is free, a label goes ASIDE: first clear of the other vessels' mouths, then anywhere in the view,
   nearest its mouth, its leader slanting to it (the leader already slants while a label eases). A stack put aside gives up the
   straight-line rule (its leader may cross another label): it is told, not hidden. With the Supplies cabinet open in carry_safely
   the labels stand at 830, 1182 and 582 (they stood at 40, 265, 617); with it open in four_clear_cups all five stand right of it.
3. A balloon wears its goal labels as a vessel does.

## Tests
`native/tests/game/test_goal_labels_seen.cpp`: GL1 over all 80 opening views (135 goals) and its self-test.
With the cabinet open (carry_safely, four_clear_cups) every goal label told without it is told, clear of the cabinet and of each other.
GL1: a vessel with n goals has n goal labels told; a goal with an item has a goal label of that item told, inside 1920x1080, meeting neither a checklist row nor the help tab.
The self-test: the check fires on a label taken away and on one set under the checklist.

## Moved tests
`goal look: the pointer over a goal's label that an open panel covers lights no row (Stage 1772)`: with the cabinet open the labels
stand aside from it, so the case runs twice: one frame after the press (a label still easing under the cabinet, the pointer at its
old place) and settled (the pointer where a label stood under the cabinet). The pointer lights no row in both.

## Fail-first
fails on base: the opening-view case (four_clear_cups: soda, saltpetre not told, water under the checklist; empty_flask, balloon_full: no label)
passes on base: goal look: the pointer over a goal's label that an open panel covers lights no row (Stage 1772): it holds a pointer over a covered label lights no row, true before and after; only where it looks changed

## Not covered (owed, the next parts of goallabels)
- A tail to the wrong vessel (the elements carry no tail: needs the label's anchor in the tree).
- Drawers opening and panning/zooming a vessel off the screen: the label at the edge, pointing toward it (SM1).
- The check along each puzzle's solution, a few frames a second (the walks; the long tier).
- The 17 goals with no item: the whole-grid rectangle (checked anywhere on the bench), the storage tab (handed in to a slot); owed to the storage stage.
- Place 20 (no_cold_bath): at its opening view the tube's label is told and clear; the user's case is a state after play.
