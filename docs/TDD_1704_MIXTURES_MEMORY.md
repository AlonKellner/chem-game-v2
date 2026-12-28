# TDD 1704: the mixtures' memory and stage C's honesty mends (stage D of the four views, first part)

`docs/roadmap/COMPENDIUM_VIEWS.md` section 3 and stage D (T-COMPEND-D), on stage C (`docs/TDD_1622_MIXTURES_DATA.md`). GAME_SPEC §13.27, §18 CV3. Session Year1.

## What this stage is, and what it is not

Stage D as the roadmap names it is the mixtures' memory, its progress round trip, the recognizer's mends owed by stage C, the tab, the list, the page, the names in text, the hover
and click, and CV3. **This stage builds the first part: the memory, the progress, the recognizer mends and the unified trace.** The tab, the list, the page, the
`{name:id}` links and the hover card are **not built**: they touch the reference strip's numbered pages (`Ui::Impl::PAGES`, `comp_table`'s two-state view and its easing),
`PageKept`'s kinds, the name card and the notebook's body (Stage 1649), some twenty more files, with Stage 1699 changing the name card at the same time. They are the stage's second
part, written in `docs/roadmap/COMPENDIUM_VIEWS.md` stage D and not claimed here. No name shows a mixture: nothing on the screen reads `Memory::met_mixtures` yet, so the owed
science read (below) does not gate a name.

## What is built

- **`Memory::met_mixtures`**, `Memory::meet_mixture(id)` (true where new; an id that is no row of `data/mixtures.json` is never kept: there is no other route in, CV2),
  `compendium::mixtures_in(contents, table)` (the rows a vessel's contents are, by each kind's recognizer) and `compendium::mixtures_met(memory)` (the rows met, in the file's order).
- **Met by handling**: `Ui::Impl::meet_frame` hands each vessel the player handles (the same vessels and the same readout test that meet species: no wall, no dissolved trace)
  to `mixtures_in`; a blend of a row is met, an arbitrary blend adds none. `Ui::met_mixtures()` reads them. Not yet by a card read (no card names a mixture).
- **Progress**: `"met_mixtures": [ids]` in `chem-progress/1`, written only where not empty (additive: an older file loads as none met, an older game ignores the key). An id the
  file lacks is kept on load and not listed (as a species' the table lacks is); a value that is no array of strings refuses the load and changes nothing.
  `chem_api.h`'s `cg_ui_progress` comment names it. No digest depends on it (it is the screen's memory, not the bench's).
- **CV3** (§18, `compendium::check_CV3`): what a list shows is a row of the file, met, listed once. Only that clause is built; the page's (its composition is exactly its sourced
  one, its components open their own pages) comes with the page.

## Stage C's honesty mends

- **(a) A real poured vessel and the room's air.** `test_mixtures_screen.cpp` opens a lab, tips salt from a jar into a dish of water with the lab's own `tip` command, stirs, waits,
  and gives the dish's contents as the view lists them to `mixtures_in`: brine for 6 g in 50 g, none for 0.5 g, none for potassium nitrate, none for the water alone. The opened
  lab's room air matching `air` was held already by stage C's `room_air` case. A room with `co2_ppm` 0 shows no `air` (the row's carbon dioxide is the source's assumed background): decided, kept.
- **(b) A gas that is mostly steam.** Decided by a rule, with its one number declared: the air row gets `ignored_at_most` 0.5, "a gas whose ignored species (steam) is more than half its moles is
  that species', not air". Why: the CIPM-2007 formula is for moist air with the vapour's mole fraction a variable, and a vessel of air cannot hold more vapour than its saturation (some 2 % at 20 C); a vessel
  carries no temperature to ask whether steam is at its saturation, so the rule is the word "mostly". It is a stated choice, not the source's: `data/sources.json` gives it a design entry (`mixtures.json/mixtures/air/proportions/ignored_at_most`),
  the schema (`schema_tables.cpp`, `data/schema/chem-mixtures-1.json`) names it, and a row that gives none has no limit (1). 2 % vapour is air; 90 % steam with air left in it is not.
- **(c) Two salts that share an ion.** `recognizes_solution` read each solute's formula units from the whole dissolved matter, so a shared ion was counted for each salt. It now reads
  them in the row's order from what the solutes before it left (`chem::formula_units` on a copy, the ions of each unit taken off). A row of two solutes is not in the file; the test builds one
  by adding potassium chloride to the brine row and holds the case that was wrong: 0.1 mol each of sodium, potassium and chloride with 0.1 mol of hydroxide (the potassium that has no chloride is potassium hydroxide, a foreign solute) was read as brine
  before and is not now. The order is the row's: with a shortage of the shared ion the first solute has it. That is a stated convention, the dissolved matter does not say which salt the chloride came from.
- **(d) One trace.** `lab::mixtures::TRACE_G` (0.00005 g, §13.27's 0.05 mg: the readout's own test since Stage 63, a design choice held by no measurement) is read by `ui_compendium.cpp`, `names.cpp`,
  `ui_readout.cpp` and `ui_booknotes.cpp`; a test fails if a bare `0.00005` stands in any of them.

## The owed science read

Stage C's two sources (CIPM-2007 for dry air, NIST SRM 2193b for limewater, each held to its row in `data/mixtures.json`, with the 2.4 % limewater shortfall and the brine reading) were owed a read by someone who opens them. This stage's review (Fable) could not open either; it checked only the repo's own record and arithmetic. **The read is made, in two parts (`docs/reads/MIXTURES_SOURCES_READ.md`, merged from `stage-1720-sources`, which says which is which): the builder's text-layer read (text extracted with PDFKit; the page images were not compared with it), and the Judge's own page-image read, 2026-12-28, of the pages as images, with both files' sha256**: CIPM-2007 p.151 Table 1, all twelve mole fractions equal the file's digit for digit; p.150, the sum is 1 - 2.9e-6, the row's total 0.9999971; CO2 0.00040 is the default for laboratory air. SRM 2193b p.2: 0.0203 mol/kg for the truly saturated solution, the bottle kept at 25 C. Not checked by the Judge: the certificate's pH(S) table on p.1 (Stage 76's, not used by mixtures); it was compared from the text layer only. The certificate does not say per kg of water or of solution; at this strength they differ by about 0.15 %, far inside the row's nine tenths (`docs/DATA_SOURCES.md`).

## Tests

`native/tests/game/test_mixtures_screen.cpp` (lab_tests; names start "mixtures screen:" and end "(Stage 1704)"): the poured vessel; the steam gas; the shared ion; the trace constant; progress's round trip and
`Memory`; CV3 and its corrupted traces. Person-paced pointer tests of the list, the page and the cards are the second part's.

No NEW case passes on base: each reads an API stage D adds (`mixtures_in`, `met_mixtures`, `check_CV3`, `TRACE_G`'s readers), so base does not build them; the steam, shared-ion and trace cases would also fail by assertion on base's recognizer and sources.

passes on base: compendium substances, fact (e): the progress file's reader takes a key it does not know, an old file with an extra key loads, and a newer one's keys are dropped when it is written again (Stage 1563): it is a changed existing case, not a new one: only its example key changed ("met_mixtures" -> "phenomena", stage F's, still unknown), so it passes on base by design; it holds that an unknown key is dropped.

## A changed existing test, for the user's decision

`test_compendium_substances.cpp`, "compendium substances, fact (e)" (Stage 1563), gave its progress file the key `"met_mixtures"` as an example of "a mixtures' key of a later stage" that is dropped,
and `"met_mixtures": 3` as an unknown key of any form that is accepted. This stage reads that key, so both lines failed (the commit gate on `6efb585ba`: `lab_tests.compendium_substances.11`). The two lines now use `"phenomena"`, the key
stage F's design names (`COMPENDIUM_VIEWS.md`), still unknown; the case's purpose (an unknown key is read past and dropped when written again) and every other assertion are unchanged. No limit was widened. The user's words and the
inbox rules for a changed assertion are not looked up here: the test's own comment, "a stage that adds a key reads it", is the only authority for it, and Year1 decides whether it is enough.

## Mends after the review (Fable PASS, three majors)

- **The Ui case** (`mixtures screen: at a person's pace, a dish of salt water ...`): a dish the hand picks out meets brine and air and progress keeps them; 1 % salt water meets air only; a secret bench's dish meets none and writes no `met_mixtures`. It reads the screen's own path (`meet_frame`'s trace-filtered contents), not the dish's raw contents.
- **CV3 on a real run**: NOT CV3 held on a screen. The case checks that the list the screen reports met (`Ui::met_mixtures()`) agrees with the memory saved in the run's progress, and that `check_CV3` fires when an unmet mixture is added to the list; the two sets are the same filtered set, so the agreement cannot fail on its own. No list is drawn yet: the second part must pass `check_CV3` the ids actually drawn.
- **Shared ion, the limit**: `recognizes_solution` takes a unit's ions off by the ion species the unit names, clamped at 0. `chem::formula_units` counts by masters (carbonate is read as hydrogencarbonate's), so a solute whose ions are held as another species is taken off only in part. No row has two solutes today, so this is unreachable; no test row of the limit is added.
- **Met by a card**: no route is built (comments say vessels only).
- **Limewater poured** (finding, nothing fitted): 0.5 g of calcium hydroxide tipped by the lab into 100 g of water, stirred, an hour on, read as the screen reads a handled vessel (no wall, no trace) is `limewater` and is no longer `air`: the limewater has taken the headspace's carbon dioxide, so the gas has none. The player meets the row; the dissolved oxygen and carbonate beside the calcium hydroxide stay within its 1 % `foreign`. Nothing was fitted. For the second part: a dish of limewater shows no `air` row.
- **Renames of this stage's own new cases:** `limewater poured in an opened lab, is it met?` is now `calcium hydroxide a lab tipped into water, an hour on, is limewater and no longer air, read as the screen reads a handled vessel`; the Ui case keeps its name, its CV3 lines are commented as the list agreeing with the saved memory.

## Proof the tests can fail

On this machine (`make check LTC='mixtures screen*'`, 6 cases, all passing with the fix; the 4 existing `mixtures*` cases of Stage 1622 pass too): `mixtures.cpp` with the steam limit never firing and the shared ion not taken off
what the next solute reads failed 2 of 6 cases, 3 assertions: the 0.9 and 1.0 steam flasks still read as air, and the sodium/potassium/chloride/hydroxide case still read as brine. Both were restored.
A first run showed that a dish's own headspace is the room's air, so a poured dish is `air` (and `brine`): the test says so.

## Unproven

- Nothing of the tab, list, page, name or hover exists; Screen has nothing to look at yet.
- The poured vessel is salt in water by the lab's `tip`; the brine reading by 0.035 of mass (a stated choice, Stage 1622) is not re-read here.
- The steam rule's 0.5 is a word's, not a measurement; a vessel at a boiling point with half steam is the edge.
- Only the `mixtures*` cases were run (this machine); the other tests that touch the compendium, names, progress or save are for the remote batch in the report.
