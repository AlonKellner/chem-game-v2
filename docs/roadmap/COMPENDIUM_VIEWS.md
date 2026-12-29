# The compendium's four views (Stage 1562; design)

Elements, compounds, mixtures, and reactions and phenomena: one view to a tab. The design of the user's decision of
2026-12-26 (via the Inbox), the stages that build it (A to F, proposed), and what each needs. Session Year1 builds
A to F and Screen reviews each screen stage frame by frame; the kernel's alloys (steel, brass, bronze) are Chem's and
wait (stage K, not designed here). Base: `docs/roadmap/COMPENDIUM.md` (rows a to f, q1179, q1211),
`docs/TDD_1487_ELEMENTS_PAGE_IS_THE_TABLE.md` (one view per tab), `docs/TDD_1488_REACTIONS_SEEN.md`, GAME_SPEC §13.26
to §13.29, §13.33. TDD: `docs/TDD_1562_COMPENDIUM_VIEWS.md`.

## The decision, in the Inbox's words (2026-12-26)

> The compendium gets four views. 1. Elements: the periodic table as now (hidden slots). 2. Compounds: pure substances
> with a formula, molecular and ionic alike (water, iron oxide, NaCl, CuSO4). Not 'molecules': iron oxide is an ionic
> lattice. Filters: acids, bases and salts (sourced labels, q1179), and state at 25 °C as a facet. 3. Mixtures: named
> blends with no single formula (solutions like brine and limewater, air; alloys like steel and brass once the kernel
> has them). Only NAMED mixtures, each with a source in names.json/sources.json; never a page per arbitrary beaker.
> Discovered by the same rule as substances. 4. Reactions and phenomena: the reaction log as a collection (dissolving,
> precipitation, flame colours...), unlocked like the hidden slots. Later stage, after 1-3. Rules: states of matter are
> NOT a view (ice, water and steam are one page; the state is shown on the page and as a filter). Pages link across
> views: a compound's elements go to their slots, a mixture's components to their pages (steel -> iron, carbon). One view
> per tab, as 1487 settled. Also add a small 'periodic table' button atop the compendium list: it opens the same view as
> 'elements' (the user couldn't find the table today). There are no alloys in data/ or native/core (no steel, brass or
> bronze), so Mixtures starts with solutions and air, and steel waits for a kernel stage: name that gap in the design;
> don't fake steel.

The user's own words that began it (also in `COMPENDIUM.md`): "iron goes to the periodic table, iron oxide goes to the
molecules, and steel goes to the compounds", then "Recommendations approved, including the reactions and phenomena
view". (The user's "molecules" is the decision's "compounds"; their "compounds" the decision's "mixtures".)

## Where the code is today (read for this design)

- **Tabs.** The notebook's reference tab has a bar of `Ui::PAGES` = elements, compendium, reactions, densities,
  solubility, dyes, metals (`ui_impl.hpp`); `reference_page` 1 is the compendium, whose list or table is chosen by
  `comp_table` through `comp_choose(bool table, bool gently)`, eased by `comp_view_from` over `FOCUS_FADE_S` (SM1; Stage
  1487 retired the switch). Pages 3 to 6 are Stage 1486's reference tables (`ref_table_shown`).
- **The list.** `lab::compendium::rows(table, met, query, filter, label)` makes one `Row` per keepable species met;
  filters `FILTERS` = all, solids, liquids, gases, dissolved, elements; labels from `data/labels.json`, rules over the
  species table's facts (acid, base, salt, hydroxide, oxide, hydrate, ion, cation, anion, element, the Red Book's
  groups), LB1 (§18).
- **Memory.** `compendium::Memory` { `met` (species ids), `looked` (element symbols with a "new" flag) }, kept in
  `chem-progress/1` ("met", "looked", "looked_new"; "reactions" is Stage 1488's log). `chem-screen/1` (Stage 196) is a
  different file: a student's work on the screen for a checkpoint, not progress; this design does not touch it.
- **Pages.** `lab::page::substance_page` and `element_page` (`compendium_page.hpp`): sourced facts only (PG1); a
  substance page lists `elements` (the symbols of its formula), an element page lists `met` (the substances met whose
  formula has it): the compound-element link exists today in both directions.
- **Names.** `data/names.json` (`chem-names/1`): a row a substance, `everyday`, `scientific`, `species` (every phase of
  it: "copper_sulfate", "copper_sulfate_aq" in one row; but water, steam and ice are three rows, each "scientific":
  "water"); marked `{name:species}` in the data's text.

## 1. Elements

- **An entry**: an element of `data/elements.json`, its slot in the table, its page (`page:element:<symbol>`).
- **Classification**: the table's own 118; nothing to classify.
- **Discovery** (as is): `Memory::look(symbol)`: a look at a substance whose formula has it, or its name. Hidden slot:
  "?" and its outline only (PT1).
- **Page**: unchanged, plus a row "as a substance": the neutral one-element species of the table (iron, oxygen O2,
  sulfur, mercury and its vapour) with their sourced facts, see "Elements as substances" below.
- **The button**: a small "periodic table" button at the top of the compounds list (`compendium:ptable`; tree name and
  `Ui::locate` as the tabs'), a press does what a press on `notebook:ref:elements` does (`comp_choose(true, ...)`). It
  is one more door, not a second view: same state, as 1487's entry. It is drawn only on the compounds and mixtures
  tabs; on the elements tab there is no button (the table is shown).

## 2. Compounds

- **An entry**: a substance: all the table's species that are one pure chemical thing in different states, shown as one
  page. Molecular and ionic alike (CuSO4, NaCl, iron oxide; "molecule" is nowhere on the screen: the word the user
  rejected).
- **Classification, the general rule** (never a list): from each species' formula and charge (`species.json`: `formula`,
  `ions`), in `lab::compendium`:
  - **element**: a neutral species of one element (the existing label "element": `labels.json`);
  - **compound**: a neutral species with two or more distinct elements (water, NaCl, Fe2O3, CuSO4.5H2O: a hydrate is a
    compound with its own formula); an aqueous species of such a formula (CuSO4(aq)) is the same substance in another
    state;
  - **ion**: a charged species (the existing "ion" label); where it has two or more elements (SO4 2-) it is a polyatomic
    ion, else an element's ion. Ions are neither elements nor compounds: where they go is Open question 2.
  `kind_of(table, species)` is a function of the species' atoms and charge alone; CV1 holds that each species has
  exactly one kind and that none of a compound's species is an element's.
- **One page per substance, the states folded** (the user: ice, water and steam one page). A substance = the species
  that share one formula and one scientific name (`names.json`: the rows with equal `scientific`, equal formula: water,
  ice and steam today three rows, one substance; copper(II) sulfate's solid and aq species one row already). A general
  rule from the names table, no list of states. `substance_of(species)` gives its page's key; the page key is the
  scientific name's slug. Hydrates stay their own substances (a different formula, as the table has them).
- **State at 25 °C** (the facet): of the substance's species that are not dissolved, the one with the lowest molar
  Gibbs energy at 298.15 K from the table's own `thermo` (G = Hf - T S0 with the standard values the table holds; a
  substance with one such species: its declared phase `s`, `l` or `g`); a substance with only dissolved species
  (an electrolyte the table keeps only in solution) has state "dissolved". It is shown on the page ("liquid at 25 °C")
  and is the facet "state" of the list: chips all, solid, liquid, gas, dissolved (the list's phase chips, now over
  substances instead of species). All the other states of the substance are listed on its page ("also: ice, water
  vapour"), each with its name (everyday names stay on the page: "ice", "water vapour"), its sourced facts (PG1) and the
  species id its tree and calculators use. CV5 holds that no two pages share a scientific name and a formula, and that
  the state is one of the substance's own species'.
- **Filters** (as now plus the facet): the labels from `labels.json` (acid, base, salt, hydroxide, oxide, hydrate,
  ion, cation, anion: sourced rules, q1179; LB1 unchanged: they are labels of species, a substance has the labels of
  any of its species) and the state facet. The "element" label and the phase chip "elements" leave this view (those
  species are on the elements view).
- **Discovery** (as is, `Memory::meet`): a substance is met once any of its species has been in a vessel the player
  handled, or named on a card they read; the page is met when its first species is. No change to progress.
- **Page**: `substance_page` per species today; becomes per substance with its states as sections (A): the facts stay
  species'-keyed and sourced.

### Elements as substances

Iron (Fe, solid), oxygen (O2), mercury (liquid and vapour) are one-element species. The user's own example puts iron on
the table. Recommended: the element's page (`page:element:Fe`) shows its simple substances (all the one-element neutral
species of that element) with the facts the substance pages show today (density, thermo, conductivity), the list
"as a substance"; the compounds list shows none of them; the old substance page for `iron` becomes that section. The
compound-to-element link and the element-to-compound ("compounds with it") link exist as is.

## 3. Mixtures

- **An entry**: a named blend with no single formula. Today in the data: solutions (brine, limewater, seawater) and air.
  Alloys (steel, brass, bronze): none in `data/` or `native/core` (grepped for steel, brass, bronze and alloy over `data/` and `native/`: the hits are a steel wire rack, a sources note and words, no material or species):
  the gap, see "The gap list". The entry is **never a beaker's contents**: a page exists only for a name that
  `data/mixtures.json` has, with a source.
- **Where it lives**: `data/mixtures.json`, `chem-mixtures/1`, read at build time into a table embedded like
  `labels_data` / `names` (the "precompute before runtime" rule), schema in `schema_tables.cpp` with the others. A row:

  | Key | Meaning |
  |---|---|
  | `id` | the slug (`brine`, `limewater`, `air`); unique across species ids and mixture ids so that `{name:id}` is unambiguous |
  | `everyday`, `scientific` | as `names.json`'s rows; the page's names and the search's keywords |
  | `kind` | `solution`, `gas`, later `alloy`: the recognizer's shape and the page's layout |
  | `components` | `[{species, part}]`: the table's species ids, `part` one of `solvent`, `solute`, `gas`, later `base` and `alloying` |
  | `proportions` | how the blend is made, by kind: a solution's solute fraction range (mass fraction, molality or "saturated at 25 °C" where the table can say it); a gas's mole fractions; an alloy's mass fractions |
  | `source` | the ids of `data/references.json`'s works (and the entry in `data/sources.json` that holds the numbers) |
  | `rule` | the one-line words of the definition ("a solution of sodium chloride in water above 3.5 % by mass", as the source states it) |

  Every number in the file has an entry in `data/sources.json` (ctest `data_sources`), a row with no source is left off,
  never filled in (the "fetched data" rule). The gate test (stage C) is at the source's own conditions: dry air's
  mole fractions summing to the source's and each component's within the source's rounding; a solution's range
  holding that its solute is the table's species and soluble to the named fraction at the stated temperature by the
  model's solubility (the gate fails if the model says the named brine cannot be made).
- **Classification, the general rule**: a mixture is **a row of `mixtures.json` with at least two components and a
  source**; there is no other route in (CV2). A pure substance is never a mixture and the file has no row whose
  components are one species in several states.
- **Discovery, the same rule as substances**: `Memory` gains `met_mixtures` (ids). A mixture is met when a vessel the
  player handled (the readout's own test of what is in a vessel: a wall or a trace under 0.05 mg is not, §13.27) holds a
  blend that **matches its row's recognizer**: for a solution, the solvent is the vessel's liquid and the solutes are
  among the row's components with a mass fraction in its range; for a gas, every component present in the row's
  proportions within tolerance; or when its name is on a card they read (`{name:id}`). The recognizer is a function of
  the row, one for each `kind`, never a branch per mixture (the "no special cases" rule). A beaker of arbitrary blend
  matches nothing and gets no page. A mixture still unmet is out of the list, as an unmet substance is.
- **Page**: names, its `rule` and source, its components each as a link (to the compound's or the element's page, by what
  the component is), the proportions as the source states them, its state at 25 °C where it has one (a solution:
  liquid), the facts the kernel can give of the blend as a blend and sources them (density of a stated brine only where
  the source gives it: PG1 leaves off what cannot be sourced).
- **Filters**: by kind (solutions, gases, alloys), by a component (the labels of its components: a mixture with an acid
  in it); search as everywhere.
- **Components not in the table**: a component of the source's definition the table lacks (argon in air: `species.json`
  has no argon) is left out of the row, and the row says so in `rule`'s text ("the table's air is nitrogen, oxygen and
  carbon dioxide") or waits ("ahead", as `names.json` does). Never invented.

## 4. Reactions and phenomena (later, after A to E)

- **An entry**: a kind of event the player has seen: a reaction type (dissolving, precipitation, neutralisation,
  combustion) or a phenomenon (a flame colour, a gas given off, a colour change). The reaction log (Stage 1173/1488) is a
  list of *occurrences* ("this equation, seen in this vessel"); the view is a collection of *kinds*, each opened by an
  occurrence, with the occurrences listed on its page.
- **What the data has today**: `data/reactions.json` has reaction rows with `id` and `explain` (calcium hydroxide
  precipitation, "limewater turns milky"); `ReactionLog` rows keep equation, `takes`, `makes`, `hidden`; Stage 1165's
  signs name a process in words (§13.24); `data/flame.json` has the atoms' lines and the molecular emitters' bands, from
  which a flame's colour is computed by the optics (everything physical is spectral): there are no named flame colours,
  and no phenomena table. No phenomena log exists. A reaction's kind (dissolving vs precipitation) is not a field today;
  the signs' words may carry it (unverified).
- **What it needs first** (a design of its own, F): a `kind` on reaction rows (or on signs), derived by a general rule
  from the equation's phases and species (a solid made from dissolved ions: precipitation; a solid taken into
  solution: dissolving), the name a sourced label like q1179's labels (rules over facts, refs to the Gold Book where it
  defines the term); a phenomena record (a flame test seen: element, colour computed from the spectrum at the flame's
  temperature) kept in progress as the log is; a hidden slot per kind, shown "?" until a first occurrence is seen, with
  the secret benches' rule of Stage 1488 (a secret bench's reaction on no page, PG2).
- **Unlock**: like the table's slots: an entry's slot is hidden until an occurrence is seen; "new" until rested on.

## Cross-view links

| Link | Exists today | Needs |
|---|---|---|
| compound page -> its elements' slots | yes (`SubstancePage::elements`, the page's element words, hover and press open `page:element`) | none; "looks" at the element by the table's rule |
| element page -> compounds met with it | yes (`ElementPage::met`) | grouped by substance (A) |
| compound page -> its other states | no | A: the substance page's states section |
| compound page -> mixtures it is in | yes (Stage 1730) | D: `mixtures_with(species)` (a reverse index of the table) |
| mixture page -> components' pages | yes (Stage 1730) | D: each component a name (`name:<id>`) opening its card and page, the card's nested hover of §13.26 |
| mixture page -> element (steel -> iron, carbon) | no | the component is a compound or an element's simple substance; its name opens the element's page (A's "as a substance") |
| element page -> mixtures it is in | no | D, through components |
| any name in text -> page | yes for species; mixtures need the marker | `{name:id}` read against the species and mixture ids (one id space, gated) |
| reaction/phenomenon -> substances | partly (`takes`, `makes` of the log) | F |

## The screen

- **Tabs.** `PAGES` becomes elements, compounds, mixtures, reactions, densities, solubility, dyes, metals (the
  compendium's tab renamed "compounds", the new "mixtures"; the "reactions" tab is the log of Stage 1173 and in F becomes
  the fourth view's tab: the log's page stays as a list inside it). Eight words in the bar: a width question for Screen
  (Open question 5). Tab ids: `notebook:ref:elements`, `notebook:ref:compendium` (kept: tests and plays name it; the
  word on screen is "compounds"), `notebook:ref:mixtures`.
- **One view per tab.** As 1487: `ref_chosen(k)` is read from one state; one function chooses the view (`comp_choose`
  generalised to `comp_view(int view, bool gently)`).
- **SM1 (nothing changes at once).** The view between two tabs is eased as the table and list are: every view has a share
  `view_share[k]`, eased from where it is over `FOCUS_FADE_S`, the view going faded out as the one coming fades in (a
  turn back mid-ease turns from where it is); a view's scroll is its own and kept; from another reference page it is set
  at once as the reference's pages are. The "periodic table" button's press eases as the tab's does; the button itself is
  not shown at once but follows the tab's share (no pop). New walk names for the SM1 walk by shape (not standing rows):
  each tab pair's switch, once.
- **Keyboard and a11y.** The tab bar is Tab-reachable as now; the button is an element of the accessibility tree
  `compendium:ptable` with the name "periodic table" and the role button; Enter or Space presses; focus after the press
  goes to the elements view's first slot (as 1487's entry). Each mixture row `mixture:<id>` with `said()`'s words
  ("brine; solution; sodium chloride in water; liquid"). Hidden mixture rows are not in the tree at all (as a hidden
  slot says "?" alone, PT1: here the unmet row is not drawn and not told). Person-paced tests for each: the hand glides
  and presses only what `Ui::locate` finds, Tab and Enter reach the same.
- **Search across views.** One search field per the compendium (the present `comp_search`): it narrows the view shown
  as now; and a search finding nothing in the view shown but something in another shows one line "also in compounds (2)"
  that is itself a button, taking that tab with the same query (SM1: eased). A query's results are over met entries only
  (no leak of the unmet: CV4). Typing is never redirected by itself. Recommended: no automatic jump (Open question 4).
- **Reuse.** The row painter (`paint_comp_views`, the list's rows with `Row`, a card each), the scroller
  (`eased_scroll`, shared with Stage 1486's tables), the chips, the card machinery of §13.26 (`name:<id>`, hover cards,
  nested hover), `Memory`, `lab::search`'s keywords, the page (`ui_compendium_page.cpp`) for the substance and element
  pages and its calculators, 1486's reference pages for a view that is a table (the mixtures' proportions can be a small
  table), 1488's `seen_with` for F. Nothing new in layout beyond the mixture page's components section.

## The save format

`chem-progress/1` (not `chem-screen/1`) gains additive keys, written only where non-empty so an older file is written
back as it was (as 1488's "takes", "makes" and "hidden" were): `"met_mixtures": [ids]` (D) and, in F, `"phenomena"`.
The view the person last left is not saved (the reference opens on the compounds list, as 1487's start). A read of an
unknown mixture id is dropped with a warning (a file made when the table had a mixture the build does not: warn, don't
refuse); the round trip is byte for byte (the invariant of 1411's progress round trip, extended).

## The gap list

| Gap | What it needs | Whose |
|---|---|---|
| Alloys: steel, brass, bronze | a kernel stage: a substance that is a solid solution or a phase of several elements with no formula unit: its species or phase model, its thermo and density (an excess mixing term), its melting range (a range, not a point), each number sourced (`sources.json`); under the kernel's conventions (GAME_SPEC §3 to §12: conserved quantities integers, `transfer`/`transform`/`conduct` the only changes, the amounts in the table's species). Not designed here (Chem's, T-CORE-5's "melting hydrates" is the nearest neighbour). Until then no row has `kind: alloy` and the view says nothing about steel. | Chem; after it, a data row each |
| Argon, and the other trace gases of air | species rows in `species.json` with thermo, each sourced | a data stage (Year1's, if wanted) |
| Named solutions' proportions as the model can make them | the gate test of C holds each row against the model's solubility | C |
| A reaction's kind and a phenomena log | see 4 | F |
| An ion's page | Open question 2 | A |

Steel is not faked: no `steel` row, no placeholder, no "coming soon" entry (the compendium shows only what is met and
named).

## The stages (proposed ids; numbers are claimed when taken)

Order: A -> B -> C -> D -> E, then F; K (Chem) is independent and adds data rows to C's file when done. Sizes: S days,
M one mechanism, L several.

| | Label | What | Size | Whose |
|---|---|---|---|---|
| A | T-COMPEND-A | The substance and its kind, engine-free: `kind_of`, `substance_of`, `states_of`, the state at 25 °C, rows over substances with the state facet; CV1, CV5 | M | Year1 |
| B | T-COMPEND-B | The compounds view: the tab's word, the list over substances, the facet chips, the substance page's states section, the elements' "as a substance" section, the "periodic table" button | M | Year1, Screen reviews |
| C | T-COMPEND-C | `data/mixtures.json`: the schema, the loader, solutions and air with their sources, the gate test; CV2 | M | Year1 (Critic may check the brine reading later: the Inbox's word, request 1755; the air and limewater sources' read is stage D's own science review's: see D's "Needs first") |
| D | T-COMPEND-D | The mixtures view: recognizer, `met_mixtures` in progress, the tab, the page, links in and out; CV3 | M | Year1, Screen reviews |
| E | T-COMPEND-E | One search over the views and the "also in ..." line; CV4 | S | Year1, Screen reviews |
| F | T-COMPEND-F | Reactions and phenomena: its own design first (kinds, the phenomena log), then the view | L | Year1, after A to E |
| K | T-CORE-ALLOY | The kernel's alloys (steel, brass, bronze) | L | Chem |

**A. (built: Stage 1563, `docs/TDD_1563_COMPENDIUM_SUBSTANCES.md`; the five unverified things settled there; the tests are `test_compendium_substances.cpp`, not `test_compendium_views.cpp`; the list's rows over substances are B's)** Files: `native/game/include/lab/compendium.hpp`, `native/game/src/compendium.cpp` (the functions, rows over
substances); `docs/TDD_NNNN`. **Tests** (`native/tests/game/test_compendium_views.cpp`, new): the kind of every species
of the table from the formula alone (counts: elements, compounds, ions; none unclassified), water/ice/steam one
substance with state liquid, every hydrate its own substance, the same list for the same species in any order, a
corrupted table (a compound given an element's atoms) failing CV1's self-test. **Needs first**: nothing.

**B. (built: Stage 1581, `docs/TDD_1581_COMPENDIUM_COMPOUNDS.md`; the tests are `test_compendium_compounds.cpp`; the page's "states" section and the mixtures tab are not in it)** **Files**: `ui_compendium.cpp`, `ui_compendium_page.cpp`, `ui_aids.cpp` (tab bar), `ui_impl.hpp` (`PAGES`, the chosen
view), `a11y` names; tests `test_compendium.cpp` (changed: the "elements" chip gone, the phase chips now the facet),
`test_compendium_page.cpp`, `test_periodic_table.cpp`, `test_elements_page.cpp`, new `test_compendium_views_screen.cpp`.
**Person-paced test**: the hand finds the compendium list, cannot find the table, sees the button, glides to it and
presses it (the table eases in, no frame past the share per frame); Tab to the button and Enter reaches the same; the
state chips by the hand: "liquid" lists water (not ice, not steam) and its page lists them. **Needs first**: A.
Screen: the tab bar's width, the button's place, the states section's look.

**C. Files**: `data/mixtures.json`, `data/sources.json` entries, `data/references.json` works, `docs/DATA_SOURCES.md`
rows, `schema_tables.cpp`, `native/game/src/mixtures.cpp`/`include/lab/mixtures.hpp` (loader, `recognizes`), the build's
embed; tests `native/tests/game/test_mixtures.cpp`: each row at its source's conditions (dry air's fractions; a named
solution's range makeable by the model), the id space unique over species and mixtures, a row without source or with a
component the table lacks refused, the CV2 self-test. **Needs first**: nothing of A (the file reads species only);
Critic may check the brine reading later (the Inbox's rejection of request 1755, 2026-12-27: "Critic may check it later"); the air and limewater sources' owed read is made by stage D's own science review (see D's "Needs first"); Critic was not reachable when stage C was asked.

**D. (first part built: Stage 1704, `docs/TDD_1704_MIXTURES_MEMORY.md`: `Memory::met_mixtures`, `meet_mixture`, `mixtures_met`, the progress round trip, the three recognizer mends and the one trace; second part built: Stage 1730, `docs/TDD_1730_MIXTURES_VIEW.md`: the page of the tables' tab, the list, a mixture's page, its card, a compound's page's mixtures, CV3 on what is drawn; NOT built: `{name:<id>}` of a mixture in a text, an element's page's mixtures, the filters)** **Files**: `compendium.hpp/.cpp` (`Memory::met_mixtures`, `meet_mixture`, `mixtures_met(view)`), `ui.cpp`
(progress round trip), `ui_compendium.cpp`, `ui_compendium_page.cpp` (the mixture page), names (`{name:id}`), tests
`test_mixtures_screen.cpp`: **person-paced**: pour salt into water in a beaker the hand holds, a rest on the brine's name,
the mixtures list shows brine only after, the page's component names open the cards, a press goes to sodium chloride's
page and back; a beaker of arbitrary blend adds no row; a hidden row is neither drawn nor told; **owed by stage C's honesty mends (written here, not mended in C)**: a lab-opening case passing a real poured vessel (not hand-typed contents) and the room's air to `recognizes`; the mostly-steam gas (a gas that is mostly water vapour: is it air? the dry basis ignores steam and has no limit: a flask of steam with over 0.05 mg of residual air reads as `air`); two salts sharing an ion (sodium chloride and potassium chloride: each solute is read as formula units of the whole dissolved matter, so the shared ion is counted twice) before any multi-solute row; an OPENED lab's room air (read, not typed: lab.cpp's 0.79/0.21 and ROOM_CO2_PPM) matches `air`, and a room with `co2_ppm` 0 (ksp.json, salts_ph.json) is shown as the design decides (Stage 1622's finding). **Needs first**: A (the
page's component links), B (the tab), C. Also owed before D shows a name: the owed read of stage C's two sources is made by stage D's own science review (Fable), on two conditions: (1) stage D's review is asked to check the two sources by name, CIPM-2007 for air and NIST SRM 2193b for limewater, each held to its row in data/mixtures.json, together with the 2.4 % limewater shortfall and the brine reading; (2) stage D's TDD says the owed read was made there, with the review's SHA. If that review finds a fault in either source, it is mended in stage D before any name shows (the Inbox's word, request 1775 follow-up, 2026-12-27).

**E. Files**: `ui_compendium.cpp` (the search's "also in" line), `compendium.cpp` (a cross-view `search_all`);
**person-paced test**: type "iron" in compounds, the line "also in elements (1)" appears one frame after the typing, a
press takes the tab with the query. **Needs first**: A, D.

**F. Files and tests**: after its own design (`docs/TDD_NNNN` first, asked to the Inbox with a mock-up). **Needs first**:
A to E; a reaction-kind rule, the phenomena log; Stage 1488's PG2 extended.

### Invariants proposed (§18 names checked free with `tools/catalogue_names.py`: CV is unused)

| Id | Statement | Self-test |
|---|---|---|
| CV1 | Each species is exactly one of an element, a compound or an ion, from its atoms and charge alone, and each view's entries are of its kind | a species given a changed atom count, or a compound in the elements' view, fails it |
| CV2 | Each named mixture has a source, two or more components, each a species of the table, and an id no species has | a row without a source, with one component, or named as a species, fails it |
| CV3 | A mixture (and, in F, a phenomenon) the player has not met is drawn and told by none of the screen | a draw or a tree word of an unmet row fails it (as PT1) |
| CV4 | A search's results are over met entries only, each one in the tab that shows it | a hit that is unmet, or that no view shows, fails it |
| CV5 | A substance has one page whatever its states: no two pages share a scientific name and a formula, and its state at 25 °C is one of its own species' | two pages for ice and water fail it |

## What is not in this design

The kernel's alloys; a design of F beyond what it needs; a page per arbitrary beaker (never); an ion's page; the
elements' shells and configuration (still to come, 1487); the unlock of a mixture by a lesson (not asked).
