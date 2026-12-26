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

Measured (Screen's reading from run 51979986587; the design's eighth word became the "periodic table" button):

- At 1280 wide the strip is two rows. Row 1, y 76-92: elements x 546.7 w 46.8, compendium 598.8 w 57.2, reactions 661.3 w 46.9. Row 2,
  y 97.3-113.3: densities x 546.7 w 45.6, solubility 597.6 w 46.1, dyes 649.1 w 27.2, metals 681.6 w 36.4. The narrowest gap is 5.3 px,
  between neighbours in a row and between the rows; everything spans x 546.7-718.0.
- At 1920 wide: x 820-1077, y 114-170, gaps of 8 px.

The test checks each word's rectangle against the notebook's own (its edges from the tree: the first tab and the close button), not
only x >= 0; a copy of a word widened past the notebook's right edge, and one pushed left of its left edge, are checked not to pass.

## Tests (`test_compendium_compounds.cpp`, all `(Stage 1581)`)

The list is over substances; CV1's clause holds and fires; at a person's pace: the tab says compounds and the ions chip shows
and hides ions; the state facet and the acid, base and salt chips; the button opens the same view as the strip's entry (a second
screen compared slot by slot) and back; a compound's page tells its state and an element's page goes to its slot (the hand rests
on the element's name until its card opens); a change of rows eases (alpha steps and a row's position per frame); the tab opens with no frame's jump (the rows' and the
button's alpha a step a frame, a row's place within 8 px); the strip's words fit. Changed, honestly (no limit widened): `test_compendium.cpp` (the title; rows over substances: the list's size is
`compound_rows`'s, not the met count; the "elements" chip replaced by the ions chip), `test_periodic_table.cpp` (the
title string), `test_compendium_pages.cpp` (the heading string).

## The sanitizers' finding

`lab_tests.compendium.7` (the 7th case of `test_compendium.cpp`: typing in the search) crashed under ASan on the runners: a
heap-buffer overflow, read at a string past a 864-byte vector, from the case's own line `compound_rows(table, { many().begin(),
many().end() })`: `many()` returns a vector by value, so the two iterators were of two different temporaries. The code under test
was right; the test now holds one vector. `lab_tests.reference_pages.4` and `.10` (main's tests, red in main's sanitizers) read
an element through a pointer into `hand.ui->elements()`, a vector let go at the end of its statement: the tree is held now.
Neither was proved to fail first on old code by a local run (no local builds): the ASan log of run 7ed639fef is the proof.

## Left out

- The compound page's "other states" section (water's ice and steam as links): a substance's page opens by a species; the
  states list is a later stage's. The keyboard focus after the button's press stays where it was (1487's entry has no focus move).
- Search is over the compounds view only; no jump (E).
- The state of bromine: a gap in the data (stage A), shown as a gas.
