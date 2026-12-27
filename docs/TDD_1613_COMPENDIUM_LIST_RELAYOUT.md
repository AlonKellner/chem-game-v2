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

Failed first on the base (Stage 1581's tip, remote run of the new tests; the jar met while the hand glides to it, so the trace starts at the glide's first frame):
the ease-in test (the new row's alpha 0 to 255 in a frame; a row 140 px in a frame), the empty-list test (the line's alpha 255 to 0 in a frame),
the scroll test (a row 70 px in a frame), "anion" with "ions" on and "solids" held (an empty list, no hint), the calculator tab's word.
Did NOT fail on the base: the page-key test (another part of the key moves when a puzzle is loaded, so the stale page is not reproduced:
the door in the key is defensive, as the review said) and the keyboard test (the button was already a plain button). A first run of the ease tests traced
only from the hand's rest and so missed the jump; the traces now start with the glide.

## Unproven / still open

- Focus after Enter on the button is not moved to the table's first slot (the reference strip's entry does not either); a follow-up.
- Whether the jar's press in a test meets in the same frame as in the game is the lab's `meet_frame`, as the older tests use it.

## The review of b0b370f23 (a regression this stage introduced)

Every species newly met started a swap, even one that changes no row (an ion with the chip off, an element's simple substance); during
a swap no row had a name spot, so `names_follow` shut and unpinned a card open on a row. Mended: `meet()` compares the rows the list
would have (`compound_rows` over the memory as it now is) to the shown list and swaps only where they differ (an empty list always swaps:
its lines may change); and a row that stays where it stood keeps its name spot through a swap, so a card open on it stays (a row that
moves has no spot: its card shuts by its own fade, as a word moved further than 2 px always does). The two spec minors: the calculator
section's quote says "compounds", the blank line after the Version line is back.

Tests (`test_compendium_compounds.cpp`): a species that adds no row met with a row's card open (card stays, nothing eases); rows added
under a row whose card is open (card stays, new rows ease); a second vessel handled three frames into the first one's ease (no jump).
Failed first on the previous tip (a remote run of the new tests on it, sources reverted): the first two, the card shut by its fade
(share 1 to 0 over nine frames). The third passed there (it is a guard: the ghosts already carried a change inside a change). UNPROVEN: that the flask's Enter, with the jar selected, meets its contents
(the run showed it met nothing new), so a second meeting inside the first one's ease is not shown by this test; the jar's five species met in one frame
(each a `comp_changed` call on the one before's) are what the ease tests hold. The card tests hand the jar by the keyboard focus and Enter (a press elsewhere lets go of a card).
