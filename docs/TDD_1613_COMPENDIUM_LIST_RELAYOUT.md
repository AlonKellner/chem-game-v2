# TDD 1613: the compendium list's smooth relayout when a species is met, and five minors

Stage 1581's review (the tip 9cf7a39ea9) left one major and five minors. Session Year1; stacked on Stage 1581 (signed, queued).
GAME_SPEC §13.27; the user's rule SM1: a jump is made smooth in its stage.

## What is built

1. **The major.** Only a search or a chip went through `comp_changed()`; `meet()` moved `memory_stamp` alone, so with the list open
   beside the bench a vessel picked up that met a new species laid the list anew at once. `meet()` now calls
   `comp_changed(false)` while the list is shown (the cache still holds the list shown, the stamp not yet moved): the one mechanism
   a search uses (new rows fade in from 0, rows that stay glide from where they stood, the empty list's lines ease by their words),
   with its `to_top` false so the scroll is kept. Each species of a frame that adds a row goes through it (see the review of 66caa9159); a later one records the list the earlier one
   made, its new rows at alpha 0, so nothing is shown at once.
2. **Minors.** (1) `page_now()`'s key holds `ptable_door()`. (2) A `page:slot:` chip is matched on its own: with the door shut it does
   nothing (it no longer falls to the label branch). (3) A label only ions have turns "ions" on and lets go of the state filter and the search only where they would leave the list
   empty (see "The review of 4cc3e281a" below; the first draft let go of them whether or not "ions" was on). (4) The calculator tab's link reads "compounds" (its id `calc:compendium` stays).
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
(share 1 to 0 over nine frames). The card tests hand the jar by the keyboard focus and Enter (a press elsewhere lets go of a card).

## The review of 66caa9159 (a blocker in the mend)

`meet()` read the list shown from the cache AFTER `memory.meet` had inserted the species, and the cache holds the old list only while the
stamp has not moved. A species of the frame that changed no row had moved the stamp (the else branch), so for the next species `comp()`
rebuilt with it in, `after` equalled `shown`, and its new row appeared at full strength with the rows below jumping (the 'gases' chip held,
the jar: malachite adds no row, then carbon dioxide cuts in). Mended: `meet()` calls `comp()` BEFORE `memory.meet`, so the cache is the list
as it stood before this species whatever the earlier species of the frame did; the comparison is against it. In the code, within one frame,
the first species that adds a row calls `comp_changed(false)`; each later species that adds a row calls it again on the list the one before
left (its new rows at alpha 0, as the ghosts and `comp_prev_a` carry); species that add no row only move the stamp.

Tests: the 'gases' and the 'liquids' chip held with the jar handled (a no-row species, malachite, then a row-adding one in the same frame);
a second vessel (the buffer bench's salt, then its acid) handled inside the first one's ease, REQUIRING that the met count grew. Early run on a worktree snapshot of 4cc3e281a-era
code with the mend reverted (run id `run/stage-1613/88fbf502f`): the 'gases' and 'liquids' chip cases both FAILED (alpha jumps of the new row, and the
row not easing in over at least 4 frames); the second-vessel test did NOT fail there, it stopped at an earlier REQUIRE (the buffer bench's salt was never met by
the keyboard), so it is a guard, not shown to fail first. It was then rebuilt on the demo bench (the fizz flask stands under the notebook, so a press at its
centre hit the notebook), where its REQUIRE that the second vessel met something new holds.


## The review of 4cc3e281a: the label chips

The label chips above the list were rebuilt from every substance met and painted at full strength at their new places, so a species met
brought a chip in, or pushed the others, in one frame; `meet()` compared the rows only. Mended through the rows' own mechanism: `comp_changed`
records each label chip as shown now (`comp_chip_prev`: its place, its strength, the ones still leaving too); a chip is drawn where it is shown
now (eased from where it stood, by its name), at its strength (a new one in from 0), and a chip that went fades out where it stood (not pressable).
`meet()` compares the rows AND the chip keys (`comp_label_keys`) against the list shown, so the first ion met with the ions chip off, which adds
"ion", "cation", "anion", starts the ease. A species that adds neither a row nor a chip still only moves the stamp.

The minor: with "ions" on, an ion-only label clears the state filter and the search only where they would leave the list empty.

Tests (`test_compendium_compounds.cpp`; early run `run/stage-1613/49e6e4163` on the code before this mend, ui_compendium.cpp and ui_impl.hpp reverted):
water met then the jar (chip texts and places traced frame by frame): FAILED there (the "acid", "oxide", "salt" chips 0 to 255 in one frame);
the first ion met with the ions chip off (the acid vessel, by the keyboard): FAILED there (the "ion", "cation", "anion", "base", "oxide" chips 0 to 255 in
the first frame); 'sul' typed and 'in solution' held with ions on, then "anion": FAILED there (the search cleared). The test of the ion chips first
claimed that no row changes; the run showed the acid vessel's species change a row too, so it traces the chips and says so.

## The Inbox's rejection of 1740 (the chips-only case)

The ion-chip and jar tests of the chip mend pass with `meet()`'s `comp_label_keys(memory.met) != before.labels` comparison deleted, since a row
(carbon dioxide, malachite, the acid) comes first in them and starts the swap. The test `a species met that adds label chips and no row eases the
chips in, the rows untouched` (`chips only`) isolates the chips: a first bench meets what the acid vessel meets (`met_substances`); a second remembers all of it
but the ions (`compendium::kind_of` is Ion), so the vessel's next species are ions alone; it REQUIRES that an ion was met, that the rows are the same after
(`compendium_rows()` equal), that the chips drawn changed, and that none comes, goes or jumps in a frame (`check_chips`).

PROOF it needs the comparison: one remote run on a worktree snapshot with `comp_label_keys(memory.met) != before.labels ||` deleted from `meet()`
(run id `run/stage-1613/9ba81977f`; filters `*chips only*`, `*brings a new label chip*`, `*first ion met with the ions chip off*`). Result: of the three cases `chips only` FAILED (the "anion", "base", "cation" and "ion" chips 0 to 255 in the first frame, "oxide" moved at once; its
rows-unchanged check held), and the jar test and the acid-bottle test PASSED, as they should (a row starts their swap): 2 passed, 1 failed, 5 assertions failed.
On the real code all three pass (the 14-filter check on the final code, run `run_stage-1613_97a485cec`).

## The pace hold

`make pace-hold` (docs/WORKFLOW.md) is the Mac's: `tools/check_pace.py --hold chem_tool` counts the short experiments' instructions (the kernel's, by
`chem_tool pace`), about a minute, and holds them to `data/pace.json`; it is for a change that moved the game or its data. This stage changes the screen
(`native/game/src/ui_*.cpp`) alone: no experiment's instructions can move. The gate's own ARM pace job (`gate (commit) / pace`, on with the repository
variable `CI_PACE_ARM=1`, `tools/pace_arm.py due`) is remote and ran green on the previous tip's gate (run 52045303176); the final tip's gate runs it again.
