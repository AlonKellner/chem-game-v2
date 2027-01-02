# Stage 1850: a goal checked on the whole grid stands on a rectangle round it

The Judge (2027-01-02), from the user's goal labels (goallabels, carrygoals): a goal checked anywhere on the bench stands on
a rectangle round the whole grid, with its label; GL1 (GAME_SPEC §18) is extended over every goal with no skip.

## What there was

A goal with an item hangs its label on that vessel (Stage 1790); a sort or a sized mark places its own (1799); the person's
goals have plates under the bars (1804). Three kinds of goal had no label anywhere: a goal of what every vessel holds
together (Stage 1783: copper_round's black and flakes, first_crystal's grown), and the ten goals of a slot (handed in to
Storage). GL1 skipped every goal with no item ("owed").

## What changes

- **The screen**: `goal_plates()` (`ui_goal_strip.cpp`) lists every goal that hangs on no vessel: `Person` (as 1804),
  `Storage` (its tab, beside the Storage booknote, an arrow to it) and `Grid`. A `Grid` plate is the goal's look (Stage 1772's one
  drawing) on the top line of a dashed rectangle round the whole grid (`goal_grid_rect()`, clamped to the screen and inset
  10 px, so it is not taken for the grid's own edge; 3 px, blue open / green met / red lost as every goal's mark). The plate is as wide as its
  words need. It is a11y `goalplate:<id>` (Region, group goals); `locate` knows it.
- **GL1** (`test_goal_labels_seen.cpp`): every goal of the puzzles, 145 at this tip, has a plate or a label: none is skipped. A level
  goal's plate stands on the rectangle's top line, on the screen; none lies on a vessel. NOT covered, and the storage stage's (01-06): with the Storage
  drawer open a slot goal's label belongs at its slot.
- Stage 1808 A's two minors (the empty loop of `test_mouse_outline_1808.cpp`, `hand_plate`'s comment) ride here; the deleted loop
  (lines 83-86, no body, no assertion) is asked of the Judge.

## Tests

`goal labels: every goal of the 80 puzzles ...(Stage 1850, GL1)`; `goal strip` fit test (a plate's words whole).

passes on base: mouse outline: at a person's pace, resting 0.5 s on the gas burner shows the outline, and 'settings' is reached past what lies between and set the gas (Stage 1808): only its empty loop went (Stage 1808 A's minor, owed by its sign-off); it tests nothing 1850 adds.

## The help tab (request 2491)
The plate of first_crystal lay under the help tab's right end (help 700..820 at y 72..104) in a moved view. `goal_plates()` pushed a plate down from the checklist, the title and earlier plates, and now from the help tab too (`help_layout_as(false)`'s tab). GL1 did not see it: it takes each puzzle at the game's opening view only, where the grid's rectangle, and so the plate, does not reach the tab; the case driven by commands opened the bench alone, with no help card at all. The new case "a level's plate stays clear of the help tab as the view is moved along" opens the puzzle as the game does and pans it over 24 steps: it fails on base if the plate meets the tab at any of them (whether it does on base was not run: no local build, the gate is remote).
