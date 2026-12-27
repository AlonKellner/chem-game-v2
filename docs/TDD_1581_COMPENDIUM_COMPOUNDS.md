# TDD 1581: the compendium's compounds view (stage B of the four views)

`docs/roadmap/COMPENDIUM_VIEWS.md` stage B (T-COMPEND-B), the design `docs/TDD_1562_COMPENDIUM_VIEWS.md` with the Inbox's
answers, on stage A's functions (`docs/TDD_1563_COMPENDIUM_SUBSTANCES.md`). A screen stage: GAME_SPEC §13.27, §18 CV1 (the
list's clause). Session Year1; Screen reviews. The progress and save format is untouched (`met_mixtures` is C and D's).

## What is built

- **The tab's word.** The strip's second entry reads "compounds" (`Ui::Impl::page_word`); its id `notebook:ref:compendium`
  and `Ui::reference_pages()` are unchanged (tests and plays name them). The list's title reads "Compounds you have met (N)".
- **The list over substances** (`lab::compendium::compound_rows`): the rows of the species met, folded by `substance_of`: a
  substance once (water, ice and steam one; the row is the species of the state at 25 C where it is met, else the first met),
  its `phase` its species' own and its `state` the substance's state at 25 C; an element's simple substance never (iron is on the table only); an ion only where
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

- The compound page's "other states" section was left out, and is built after the pass (below). The keyboard focus after the button's press stays where it was (1487's entry has no focus move).
- Search is over the compounds view only; no jump (E).
- The state of bromine: a gap in the data (stage A); after the review it is told no state (below).

## After the review

A strong-model review of the tip 220647d300 found two blockers, four majors and minors. Each is mended, with a test of its own
(`test_compendium_compounds.cpp`, the cases "(Stage 1581, review N)"); the proof that they failed first is the run on the old code
(a branch with the old sources and these tests, `stage-1581-ff`, its run named in the stage's report).

1. **A label chip on a page** (blocker). The list holds no elements and ions only behind their chip, so a chip on an element's or an
   ion's page opened an empty list. Now by the page's substance kind (`kind_of`): an element's label goes to the periodic table (as
   "on the periodic table" does), an ion's turns "ions" on, a compound's filters the list; the view is the list's (`comp_choose(false)`)
   where it was the table's. The test presses each label chip of a compound's, an element's and an ion's page at a person's pace.
2. **A state at 25 C told only where the table can tell it** (blocker). A general rule (`state_told`, no species named, CV5 holds
   it): of a substance's dry (not dissolved) species the lowest Gibbs energy is the candidate; it is told unless the substance is an
   element and the candidate is not its standard state (hf 0: bromine's vapour has 30.9 kJ/mol, and the table has no liquid). A
   compound is told by its Gibbs energies where it has two or more dry rows, and by its declared phase where it has one (the second
   review: a first mend left every lone gas compound, carbon dioxide, ammonia, methane, sulfur dioxide and hydrogen chloride, with
   no state, and the gases facet empty of them; the declared phase of a lone row is the table's own statement, as a lone solid's is).
   A substance held only dissolved is `a`, shown as "this lab keeps it only in solution" (a limit of the game's table, not a fact about
   laboratories) and the facet "only in solution" (renamed from "dissolved", which is no state of matter); a substance with no state
   told is `n`: no chip on its page, no mark of a state (only an element's simple substance, bromine, is `n`; the list never holds it, so no facet needs to name it). Counts (the table's 315 substances after main's Stage 1602 and the others merged, with ions; the test
   `a state at 25 C is told only where ...` holds them): 158 tell a state (138 solids, 8 liquids, 12 gases), 156 in solution only, 1
   none (bromine). Of the compounds (195 when this was first counted, by a replica; one more in solution only since): 7 gases, 7 liquids, 128 solids, the rest in solution only, none without. (The counts come from the
   C++ test's assertions, which the gate holds.) Tests: bromine none, oxygen, carbon dioxide, ammonia gas, sodium hydroxide only in
   solution, water and mercury liquid, sodium chloride solid; a gas compound met stands under the gases chip; CV5 fires on a state
   it cannot tell and one it could.
3. **The row's name and its state** (major). The row is the species met that stands for the substance (the one of its state at 25 C
   where met, else the first met), and its name, mark and `said()` are that species' own (steam met alone: "water vapour", a gas); the
   substance's state at 25 C is the row's own field `state`, the facet's and CV1r's (steam files under liquids). Naming the row by an
   unmet state species was tried and dropped: a substance met only dissolved (silver nitrate) would have changed row and id to its
   solid, which no experiment's plays and tests name. A search runs over the folded row: the names of every species met find it
   ("ice" where water is met too), none where ice is not met.
4. **Labels** (major). A row and a page carry the labels of any of the substance's species (`substance_labels`, COMPENDIUM_VIEWS.md
   2): ammonia gas is a base, hydrogen chloride an acid, the chip stays. Test: ammonia and hydrogen chloride, met alone and with their
   solutions, and the page.
5. **SM1** (major). `comp_changed` keeps each entry's alpha beside its place (`comp_prev_a`) and the rows still leaving from the
   change before (ghosts), so a second change inside 0.15 s goes on from what is shown; the "no match" line keeps its alpha where the
   list stays empty (`comp_empty_a`) and a line that was shown fades out when rows come. Test: fast typing, frame by frame, no text's
   alpha moves more than the views' own step (the card's fade); typing into an empty list does not blink the line.
6. **The heading** (major): "COMPOUNDS AND IONS YOU HAVE MET WITH COPPER" (the section holds ions); a test that heading and contents agree.
7. **"On the periodic table"** (minor) passes `gently = comp_views_shown()` as the strip does (false from a page: the table at once,
   the page easing out), so the list never stands at full strength on the way. Test: the list's title alpha, frame by frame.
8. **The page's header** (minor): "Compendium: compounds you have met (M)", M the list's count of compounds (the title's too: ions are not counted, so the number does not change with the chip). Test: it equals the
   list's count with an element, an ion and water's three states met.
9. **Docs** (minor): GAME_SPEC 13.27's old bullet rewritten (title, chips, mark), the 18 row CV1r given its Stage, tolerance and
   self-test, ARCHITECTURE's backtick, the CHANGELOG sentence.

Existing tests changed, honestly (no limit widened): `test_compendium_substances.cpp` (none: the first mend that told carbon dioxide and
hydrogen chloride no state was undone by the second review; they are gases, as before; bromine alone is told `n`), `test_compendium_compounds.cpp`
(ice met alone is a row "ice" filed under liquids; the "dissolved" chip is "in solution"), `test_compendium.cpp` (the chip's name),
`test_compendium_pages.cpp` (the heading).

### The second review

Blocker: the gases (above, item 2). Majors: the SM1 test of "on the periodic table" watched "Compounds you have met (4)", a text never drawn
(copper handled gives two compounds), so it passed on any code: it now watches the title with its real count, requires it drawn at full
strength before the page opens, and holds that it never shows on the way to the table (it fails on the old code: the early run
of the new tests on it); the gases facet is tested with rows in it (carbon dioxide, ammonia); the empty list's lines said "nothing met yet" with
elements or ions met and "no substance ... matches" of an element: they speak of compounds and point to the periodic table or the ions chip
(tests); LB1 is held over the compounds' rows by substance (`check_LB1_rows`, with its self-test; GAME_SPEC 18 LB1). Minors: "this lab keeps it only
in solution"; the title counts compounds alone; ARCHITECTURE, `compendium_page.hpp`, `ui_impl.hpp` and the CHANGELOG's version brought in line.
The Stage 1563 test that pinned carbon dioxide and hydrogen chloride as gases is as it was.

### The third review

- **Blocker: a gas's solution.** data/names.json folds hydrochloric acid (the solution) and hydrogen chloride (the gas) into one substance, whose
  state at 25 C is a gas, so the solution's page said "dissolved" and "at 25 C: gas" and the gases facet listed "hydrochloric acid". The rule, true
  for every pair the table folds this way (4 gas and solution pairs: carbon dioxide, ammonia, hydrogen chloride, sulfur dioxide; 22 solid and
  solution pairs, sodium chloride first; no liquid and solution pair): a row whose species is the dissolved one stands under the facet "in
  solution" (`row_state`; renamed from "only in solution": it lists solutions, held only so or not), whatever the substance's state, and CV1r holds it; the
  dissolved species' page says which substance the state is, "hydrogen chloride at 25 C: gas" beside its own "dissolved" (a substance held only
  dissolved still says "this lab keeps it only in solution"). With both met, the row is the dry species' under its state. Tests: each pair class (hydrogen
  chloride, ammonia, carbon dioxide, sulfur dioxide, sodium chloride), the row, the facets, CV1r firing on a solution filed as the gas, and the pages of
  hydrochloric acid and ammonia's solution at a person's pace.
- **Major: the doors to the periodic table** (the "periodic table" button, an element page's "on the periodic table", an element's label chip) are the strip's
  "elements" entry's (`ptable_door` = `ref_given(0)`): none in a puzzle that does not give it, where a label of an element is plain text. Test
  (`test_reference_pages.cpp`): the free lab has each, a puzzle (densities given) none and its view stays "substances".
- **Major: the fading empty line** kept no words once rows came (its text was overwritten with ""): the words are kept while it fades. The fast-typing
  test watches the line go out (the field cleared, a key 4 frames on): a step a frame at most.
- **Minor: the empty line's width.** The hints are a line of their own under it ("elements: the periodic table; ions: the ions chip", some 330 px); a
  test holds each line inside the notebook's right edge as the strip test builds it.
- **Minor, docs:** this document's list of changed tests; GAME_SPEC 13.27's title is "the compounds met".

## After the pass

A third review (the tip 87b59f8b12, passed) left majors; three are mended here (the keyboard path of the periodic-table button, a minor, is a
named follow-up: Tab to the button and Enter reaching the view with focus on the table's first slot; the TDD's "focus stays" is a button no longer shown).

1. **"This lab keeps it only in solution"** (major). A substance is keyed by exact name and formula, so the words were untrue for dissolved
   lead(II) chloride (PbCl2 is a solid in the table under another name), iron(II) sulfate, magnesium chloride, barium chloride and sodium
   thiosulfate (their hydrate crystals are there) and every ion. A general rule (`kept_only_dissolved`): the substance's state is `a`, it is no
   ion, and no dry (solid, liquid, gas) species of the table has its formula or its formula and water of crystallisation (`F.nH2O`). Else the
   page shows no state chip beside "dissolved" (the list's facet is "in solution", a claim of no "only"). Tests: the rule's cases and a replica over the
   whole table; the pages of sodium hydroxide (still says it), PbCl2, iron(II) sulfate and sulfate ion (do not).
2. **The label chips and the ions chip** (SM1). The chips were built from the rows with ions, so "ion", "anion" appeared or vanished in a frame.
   Their set is now of every substance met, ions included, whatever the chip says: pressing it changes none (position, strength). A label only
   ions have, pressed with the chip off, turns the chip on (as the same chip on an ion's page does), the list never being left empty by it.
   Test: frame by frame, the ions chip pressed on and off, no label chip appears, vanishes, moves or changes strength.
3. **Other states** (major: a folded row opens one species' page). Chosen the smaller correct mend: a substance's page lists "OTHER STATES YOU
   HAVE MET", each a row with a link to that species' page (the element page's rows, `page:goto:<species>`), so each met species of water, ammonia or
   carbon dioxide is reached by presses from the list, and its page keeps its own facts and "REACTIONS YOU HAVE SEEN" (an ammonia solution's
   ammines are on its page, one link from the gas's). Not gathered over species: PG2 and the prediction are per species and a gathered page would name
   reactions that do not take or make the page's own species. Test: water/ice/steam, ammonia and its solution, carbon dioxide and its
   solution, each reached and back.

Existing tests changed: none.

### The fourth review (the pass's)

- **Blocker: "hydrochloric acid" still under gases.** `data/names.json` gave the gas species `hydrogen_chloride` the everyday name of its solution
  (one row held both), so a flask of the acid, which holds ions and a trace of the gas, never the retired `hydrochloric_acid_aq`, made a row
  "hydrochloric acid" with a gas mark under "gases". The earlier tests `remember`ed the solution or checked the species id, not the name shown.
  Mended in the data: the gas has its own row, "hydrogen chloride" (carbon dioxide's way); the fold is by scientific name and formula, so it is
  still one substance. A scan of every row with a gas and a dissolved species (oxygen, ammonia, hydrogen chloride, iodine, chlorine, bromine,
  sulfur dioxide) found no other with an everyday name. Tests: `test_names.cpp` holds the rule over the data (`check_names_phase`: a row with an
  everyday name holds no gas beside a dissolved species) and that it fires on a corrupted row; `test_compendium_compounds.cpp` handles the real
  flask of `data/benches/buffer.json` (a press on `item:hcl`, so the game's own `meet_frame`) and holds that no met row of a gas is called "hydrochloric acid",
  and shows the gas's row on the screen: its name, mark and facet are the gas's. Unproven: that this flask gives off a trace of the gas at that moment (the
  first run of the test on the old tip, which asked for it, found none met); the rule is held on the data and on the gas met by `remember`.
- **Minor: other states say which.** The row paints its species' phase before the link, and the link's spoken label ends ", dissolved" (and so on). Test.
- **Minor: a label only ions have, with a state filter held.** The press lets go of the state filter and the search as it turns "ions" on, as a page's
  label chip does. Test: "anion" pressed with "solids" held lists the ion.
- **Minor, docs:** GAME_SPEC 13.28 says the element page's "AS A SUBSTANCE" and `page:slot:<symbol>`, the substance page's state chip, "OTHER STATES
  YOU HAVE MET", and that an element's label chip goes to the table; "What is built" names `phase` and `state` apart.

### After the withdrawn sign-off (SM1, the user's rule: a jump is mended in its stage)

- **The empty list's lines ease by their own words.** Only the message's alpha was carried, so the hint under it ("elements: the periodic table")
  came or went in a frame at full strength when the list stayed empty across a change ("copper" to "copperz", a state chip on an empty list). Each
  line of the list that was (`CompLine`: its words, its slot, its alpha when the rows last changed) keeps its own alpha, and the new list's lines ease on from it by their words: one that stays
  goes on, a new one comes in from 0, one dropped goes out from where it was, a changed message crossfades. Test (frame by frame, at a person's pace):
  the hint goes out and comes in by the views' own step, the message beside it never moves, by key and by chip.
- **The fast-typing test saw only what was drawn.** A watched text not drawn is alpha 0 now (as the other SM1 cases take it), so a row that vanishes at
  once is a jump. The kept rows in `comp_changed` are what stop it; the test shows the check fires by a corrupted trace inside it (the row that went
  out, dropped to nothing where the second key came: its step must exceed the limit) and requires such a row to exist. It was not run on a variant with
  the kept rows dropped (that variant would need a build of its own); the corrupted trace is the proof.
- **The cache key holds the door.** `comp()` is kept by what is met and the table; the hint depends on `ptable_door()` too, so a puzzle that gives no
  "elements" entry could show the hint of the free lab with nothing new met between. `CompKept::door` is in the key. Test (`test_reference_pages.cpp`): the free lab's hint, then a puzzle, nothing met between.
- **A loop that could not fail** (bromine under no facet; `compound_rows` never lists an element's simple substance) is dropped, and GAME_SPEC 13.27 and this
  document no longer say a listed substance may stand "under all alone": only an element's simple substance lacks a told state.
