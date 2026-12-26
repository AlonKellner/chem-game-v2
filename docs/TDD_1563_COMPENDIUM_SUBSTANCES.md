# TDD 1563: the compendium's substances and kinds (stage A of the four views)

`docs/roadmap/COMPENDIUM_VIEWS.md` stage A (T-COMPEND-A), the Inbox's conditions of `docs/TDD_1562_COMPENDIUM_VIEWS.md`.
Engine-free (lab layer, no screen file): the functions the compounds view (B) and the mixtures view (D) stand on. GAME_SPEC
§13.27, §18 CV1 and CV5. Session Year1. The compendium's list (`rows`) is untouched; no record, digest or golden moves.

## What is built

In `native/game/include/lab/compendium.hpp`, `src/compendium.cpp`:

- `Kind` (`Element`, `Compound`, `Ion`) and `kind_of(table, species)`: a function of the species' atoms and charge alone, no
  list: charged is an ion; neutral with one element an element's simple substance (iron, O2, mercury, dissolved iodine);
  neutral with two or more a compound (water, NaCl, CuSO4.5H2O, dissolved CuSO4). It agrees with the labels' own "element"
  and "ion" rules (`data/labels.json`), which the test holds.
- `Substance` and `substances(table)`, `substance_of(table, species)`: the species that share one scientific name
  (`data/names.json`) and one formula (the table's) are one page, whichever of the names table's rows they are in (water, ice
  and steam are three rows, one substance; copper(II) sulfate's solid and dissolved one row already). The page's key is the
  scientific name's slug (and the formula's, where two substances share a name). A hydrate has its own formula, so its own
  page. A species the names table has not is folded by its id's words. A vessel's own wall is on no page.
- `simple_substances(table, symbol)`: an element's simple substances, together (the Inbox's sharpening): the pages of kind
  Element whose element is SYMBOL, so O2 and O3 are two pages listed under oxygen's, and mercury with its vapour one. The
  data has no allotrope pair of different formulas today (graphite alone is carbon; iodine's four states are one formula): the
  rule is held on a small table of O2, O3 and water, built in the test, in either order of its species.
- The state at 25 C: of the page's species that are not dissolved, the one of lowest `standard_gibbs` (hf - T s0 of the
  table's own values at 298.15 K), every species of a page being of one formula, so per formula unit; the first species
  by phase then id where none has thermo; `a` ("dissolved") where all it has is dissolved (then `state_species` is its first).
- `check_CV1`, `check_CV5` (§18), each a named check over a trace (`kinds_of(table)`, `substances(table)`) with a self-test that
  fires on a corrupted one.

## The five things the design could not verify (the Inbox's condition 1), each with its test

All in `native/tests/game/test_compendium_substances.cpp`, run on GitHub's Linux runner (passed there).

(a) **How a vessel's contents are read.** `ItemView::contents`, a `std::vector<SubstanceView>`: each its species id (a
    species of the table), `formula` (written as the screen writes it: `chem::written`, "CO3 2-" where the table has
    "CO3-2"), `phase` (`s`, `l`, `g`, `a`), `wall` (the vessel's own glass is in the readout and must be left out:
    `keepable` is `!wall`), `mol`, `g`, `particles`. There is no composition by share: a recognizer takes its fractions from
    `mol` and `g` of what is not a wall. The existing meeting rule (`Ui::Impl::meet_frame`) is `!wall` and not (dissolved and
    under 0.05 mg). Test: "fact (a)" (a dish of water and salt: the wall, the water at its grams, the salt, every species an id
    of the table, every formula the written one, `wall == !keepable`). The met rule by a hand is held by Stage 1277's own
    test ("a substance is met by handling its vessel").
(b) **Where the room's air lives.** In the kernel's air cell (`impl->air` of `lab.cpp`, filled at `Lab::open` from the room's
    `air_mol`, `co2_ppm`, `humidity_pct`) and read as `LabView::air_mol` (species id: mol): nitrogen 0.79 and oxygen 0.21 of
    the dry air, carbon dioxide at `co2_ppm`, water vapour (`steam`) at the humidity; no argon (the table has none). Test:
    "fact (b)".
(c) **Whether signs carry a reaction's kind.** They do not. A `ReactionSign` has `reactions` (the kernel's ids), `equation`,
    `ionic`, `molecular`, `changes` (species and mol/s), `heat_j_mol`, `watts`, `running`; no kind, and none of its words names
    one. What a rule needs is in them: for chalk in hydrochloric acid, a solid taken (a negative change of a solid species)
    and a dissolved species made. A kind is stage F's derivation from the phases of `changes`, not a field to read. Test:
    "fact (c)" (the chalk bench: no kind word in the three equations, a solid taken and an aqueous species made).
(d) **Whether `thermo`'s Gibbs comparison across species is a routine.** It is not: `chem/thermo.hpp` has `affinity` of a
    reaction in a cell, `AffinityProbe`, `potential_over` (the pressure's part) and `electron_gibbs`; no per-species Gibbs
    energy. This stage's `standard_gibbs` is it (hf - T s0 of the table). Test: "fact (d)": water's liquid is below its steam
    by 8.56 kJ/mol at 298.15 K (the textbook's +8.57, formation Gibbs energies -237.13 and -228.57 kJ/mol), equal to the
    table's own (Hf steam - Hf water) - T (S steam - S water), and a species has a Gibbs energy exactly where it has thermo.
    Not done: a cross-check against `affinity` in a cell (it needs a cell of known amounts and the activities' terms).
(e) **Whether the progress reader refuses a key it does not know.** It takes it: `Ui::set_progress` reads `done`, `reactions`,
    `met`, `looked`, `looked_new`, `in_order`, `reached` and refuses only a known key of the wrong form. An old file with an
    extra unknown key (`met_mixtures`, `something_later`) loads, and written again it is the file without them (the reader
    does not keep what it does not read). So nothing needs fixing for D's `met_mixtures`: the stage that adds it reads it in
    `set_progress` and writes it in `progress` only where non-empty; an older game that opens a newer file and saves it loses
    the newer key. Test: "fact (e)", on an old file with unknown keys, and a known key of the wrong form still refused.

## The counts (the lab's table: 372 species)

- kinds: 27 elements' simple substances, 243 compounds, 102 ions; none unclassified (the table refuses a species with no
  atoms).
- substances: 314 pages, 42 of them folded from two or more species (acetone, aluminium, ammonia, bromine, butane, calcium
  hydroxide, carbon dioxide, chlorine, copper(II) sulfate, cyclohexane, dodecane, ethanol, hydrogen chloride, ... water of
  three: ice, water, steam).
- state at 25 C (from the run): water liquid; mercury liquid; carbon dioxide gas; sodium chloride solid; iron solid; ethanol
  liquid; sulfur solid; iodine solid; carbon (graphite) solid; sulfuric acid dissolved (the table keeps it dissolved only);
  bromine **gas**: the table has no liquid bromine species (only its vapour and its solution), so the lowest Gibbs energy of
  what it has is the vapour's: a gap in the data (a stage for it), not in the rule. Hydrogen chloride is a gas.

## Tests (all `(Stage 1563)`, `lab_tests`)

Kinds from the atoms and charge (counts, the labels' agreement, named examples); water, ice and steam one page, a hydrate its
own, each keepable species once, ordered keys; the state at 25 C (named species, the lowest Gibbs by recomputation,
water's three Gibbs energies); allotropes together and the same pages from the species in either order (a small table); CV1
holds and fires (a kind changed, a species dropped or given twice, a compound among an element's species, an element's
page naming none); CV5 holds and fires (two pages of one name and formula, a state that is none of a page's species, a state of
higher Gibbs energy, a state letter that is not its species' phase, a species on two pages, a page dropped); the five facts.
No existing test changed.

## What this stage left out

- The compendium's list is untouched (it is stage B's: rows over substances and the state facet). Ions stay where they are
  (Open question 2 of 1562: the "ions" chip is B's).
- `fails first`: the tests were written with the implementation, not run on stubs first (the machine cannot build the lab
  tests inside the local limit); the self-tests' firing is proven by the passing cases that assert the corrupted trace fails.
  A run of the tests on a stub was not done.
- A recognizer for vessels (D), the page of an element's simple substances on the screen (B).
