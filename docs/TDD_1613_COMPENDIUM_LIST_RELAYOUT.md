# TDD 1613: the compendium list's smooth relayout when a species is met, and five minors

Stage 1581's review (the tip 9cf7a39ea9) left one major and five minors. Session Year1; stacked on Stage 1581 (signed, queued).
GAME_SPEC §13.27; the user's rule SM1: a jump is made smooth in its stage.

## What is built

1. **The major.** Only a search or a chip went through `comp_changed()`; `meet()` moved `memory_stamp` alone, so with the list open
   beside the bench a vessel picked up that met a new species laid the list anew at once. `meet()` now calls
   `comp_changed(false)` while the list is shown (the cache still holds the list shown, the stamp not yet moved): the one mechanism
   a search uses (new rows fade in from 0, rows that stay glide from where they stood, the empty list's lines ease by their words),
   with its `to_top` false so the scroll is kept. Several species in one frame go through it each; the second records the list the first
   made at alpha 0 for its new rows, so nothing is shown at once.
2. **Minors.** (1) `page_now()`'s key holds `ptable_door()`. (2) A `page:slot:` chip is matched on its own: with the door shut it does
   nothing (it no longer falls to the label branch). (3) A label only ions have lets go of the state filter, the search and the label's
   emptiness test whether or not "ions" was on. (4) The calculator tab's link reads "compounds" (its id `calc:compendium` stays).
   (5) Docs: the 1581 CHANGELOG entry's version (0.1609.1), the header comment of `ui_compendium.cpp`.
3. **Item C, the keyboard path of "periodic table".** Tested: Tab reaches `compendium:ptable`, Enter opens the table, Tab on reaches a slot.
   The button is a plain a11y button, so no change was needed for the view; "focus lands on the table's first slot" is NOT built (see below).

## Tests (person-paced, frame by frame)

- `test_compendium_compounds.cpp`: a species met (the jar handled with the notebook open) eases in; into an empty list the empty line
  fades; with the list scrolled the scroll is kept; the keyboard path; "anion" with "ions" on and "solids" held.
- `test_reference_pages.cpp`: the element's page left open into a puzzle that gives the calculator but not "elements".
- `test_calculator_screen.cpp`: the tab's word.

Which failed first on the base: see the report of the early run (recorded below once made).

## Unproven / still open

- Focus after Enter on the button is not moved to the table's first slot (the reference strip's entry does not either); a follow-up.
- Whether the jar's press in a test meets in the same frame as in the game is the lab's `meet_frame`, as the older tests use it.
