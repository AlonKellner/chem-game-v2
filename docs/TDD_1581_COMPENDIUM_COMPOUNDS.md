# TDD 1581: the compendium's compounds view (stage B of the four views)

`docs/roadmap/COMPENDIUM_VIEWS.md` stage B (T-COMPEND-B), the design `docs/TDD_1562_COMPENDIUM_VIEWS.md` with the Inbox's
answers, on stage A's functions (`docs/TDD_1563_COMPENDIUM_SUBSTANCES.md`). A screen stage: GAME_SPEC §13.27, §18 CV1 (the
list's clause). Session Year1; Screen reviews. The progress and save format is untouched (`met_mixtures` is C and D's).

## What is built

- **The tab's word.** The strip's second entry reads "compounds" (`Ui::Impl::page_word`); its id `notebook:ref:compendium`
  and `Ui::reference_pages()` are unchanged (tests and plays name them). The list's title reads "Compounds you have met (N)".
- **The list over substances** (`lab::compendium::compound_rows`): the rows of the species met, folded by `substance_of`: a
  substance once (water, ice and steam one; the row is the species of the state at 25 C where it is met, else the first met),
  its `phase` the substance's state at 25 C; an element's simple substance never (iron is on the table only); an ion only where
  the "ions" chip is on (default off). Search and label chips as before (acid, base, salt are the sourced labels of q1179).
- **The facet.** The filter chips are the state at 25 C (all, solids, liquids, gases, dissolved) and "ions"; the old
  species-phase chips and the "elements" chip are gone (`FILTERS` is kept for `rows`).
- **The pages.** A compound's page shows its own phase and "at 25 C: <state>" (`SubstancePage::state`). An element's page has a
  section "AS A SUBSTANCE" (its simple substances met: `ElementPage::simple`, `simple_met`; O2 and O3 would stand together) and
  "COMPOUNDS YOU HAVE MET WITH <ELEMENT>" (compounds and ions, a substance once). The section was small, so it is built here.
- **Links.** Existing: a compound's "made of" names (element card, "open the page"), a row's "›", the goto "›" of an element's
  page. **New link types** (two): `compendium:ptable` (the button) and `page:slot:<symbol>` ("on the periodic table", an
  element's page to the table; the page closes, the table eases in).
- **The "periodic table" button** (`compendium:ptable`, role button, label "periodic table") atop the list, right of its
  title, under the strip: `comp_choose(true, true)`, the call the strip's "elements" makes, so it is the same view, eased the
  same; it is part of the list's painting, so it fades with the list (no pop).
- **SM1.** A change of rows (a search, a chip) eases over `FOCUS_FADE_S`: a row that stays moves from where it stood (so
  `Ui::locate` follows it), one that goes fades out where it stood, one that comes fades in (`comp_prev_y`, `paint_comp_entry`).
  The view switch is the existing crossfade.
- **CV1, the list's clause** (`check_CV1_rows`): no element among the rows, an ion only with its chip, each substance once, each
  at its state at 25 C; its self-test fires on each corruption.

## The reference bar (design question 5)

Seven words in the free lab (elements, compounds, reactions; densities, solubility, dyes, metals), in two rows
(`ref_button`: 8 px between, 24 px rows). The screen is one 1920 x 1080 plane scaled to the window, so a gap of 8 is 5.3 px at 1280 wide:
the test records each word's rect and requires no overlap, inside the notebook and at least 4 px between at both widths. Nothing moved
behind a "tables" entry; "compounds" is the longest of the first row (about 82 px) and the row has room (about 490 px).

## Tests (`test_compendium_compounds.cpp`, all `(Stage 1581)`)

The list is over substances; CV1's clause holds and fires; at a person's pace: the tab says compounds and the ions chip shows
and hides ions; the state facet and the acid, base and salt chips; the button opens the same view as the strip's entry (a second
screen compared slot by slot) and back; a compound's page tells its state and an element's page goes to its slot (the hand rests
on the element's name until its card opens); a change of rows eases (alpha steps and a row's position per frame); the strip's words
fit. Changed, honestly (no limit widened): `test_compendium.cpp` (the title; rows over substances: the list's size is
`compound_rows`'s, not the met count; the "elements" chip replaced by the ions chip), `test_periodic_table.cpp` (the
title string), `test_compendium_pages.cpp` (the heading string).

## Left out

- The compound page's "other states" section (water's ice and steam as links): a substance's page opens by a species; the
  states list is a later stage's. The keyboard focus after the button's press stays where it was (1487's entry has no focus move).
- Search is over the compounds view only; no jump (E).
- The state of bromine: a gap in the data (stage A), shown as a gas.
