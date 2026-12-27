# TDD 1562: the compendium's four views (design)

The user's decision of 2026-12-26, via the Inbox, in full in `docs/roadmap/COMPENDIUM_VIEWS.md` and
`docs/roadmap/COMPENDIUM.md`: the compendium gets four views (elements, compounds, mixtures, reactions and phenomena),
one per tab; states of matter are no view; a "periodic table" button atop the list; no steel until the kernel has
alloys. Documents only: no code, no test, no record. Session Year1. GAME_SPEC §13.27 (a pointer), §18 (CV1 to CV5
proposed in the design).

## Decided (by the user, or read off the data)

- Four views, one per tab (1487's rule); the compendium's tab is "compounds" (id `notebook:ref:compendium` kept),
  a new "mixtures" tab, the reactions tab becomes the fourth view in F.
- A compound is a neutral species with two or more elements, folded with its other states into one substance page (ice,
  water, steam: one); the state at 25 °C is a facet from the table's own thermo.
- A mixture is a row of `data/mixtures.json` with a source and two or more of the table's species as components; met
  by a vessel matching the row's recognizer, or a card naming it; never a page per beaker.
- Mixtures starts with solutions and air; steel, brass and bronze wait for a kernel alloys stage (named gap, not
  faked); argon is not in `species.json`, so air's row is the table's (nitrogen, oxygen, carbon dioxide) and says so.
- Progress: additive keys in `chem-progress/1` (`met_mixtures`); `chem-screen/1` is untouched.
- Stages A to E in that order, then F; K is Chem's.

## Open questions (each with a recommendation), answered 2026-12-26

The Inbox answered (question 1640, on the user's behalf): agreed, all six. Two sharpenings: question 1's
section holds allotropes (O2 and O3) together; question 6's Gibbs energy is per formula unit, across the phases of one
compound. Conditions: (1) stage A settles the five unverified things below, each with a test, before anything builds
on them; above all that the progress reader takes an unknown key without refusing it (a test on an old file); no guess
is written as fact. (2) The recognizer is one general function per kind, held by a self-test that fires on a corrupted
vessel. (3) Critic reads the mixtures' sources at stage C. (4) The design lands as Stage 1562 (docs only), then A.
Alloys: the Inbox takes K to Chem's group when D is on main.

1. Do an element's simple substances (iron, O2, mercury) have a page of their own, or a section on the element's page?
   Recommended: a section on the element's page, so iron is on the table only (the user's example), and the compounds
   list shows none.
2. Where do ions (SO4 2-, Cl-, Cu2+) go? Recommended: they stay in the compounds list as today, under the "ion" label,
   filtered out by default (a chip "ions"), since the decision gives them no view of their own.
3. Should `data/mixtures.json` share `names.json`'s `{name:id}` marker (one id space, gated)?
   Recommended: yes, one marker, one gate that no mixture id equals a species id.
4. Should a search with no hit in the view shown jump to the tab that has one? Recommended: no jump; one line "also in
   compounds (2)" as a button (SM1, nothing changes at once).
5. Eight words in the reference bar: does it fit, or do the tables (densities, solubility, dyes, metals) move behind
   one "tables" entry? Recommended: ask Screen at stage B; keep eight if it fits at 1920 and 1280 wide.
6. Is the state at 25 °C the species of the lowest Gibbs energy from `thermo`, or the species' declared phase? Recommended: the
   lowest Gibbs energy (water gets liquid, from ice and steam's own rows), the declared phase where `thermo` is missing.

## What could not be verified in the code

How a vessel's contents are read for the recognizer (the readout's form); where the room's air composition lives
(the kernel's air cells); whether signs (§13.24) carry a reaction's kind; whether `thermo` Gibbs comparison across
species is already a routine; whether the progress file's reader refuses or ignores a key it does not know. Each is a
first step of the stage that needs it. (Stage 1563 settled all five, each with a test: `docs/TDD_1563_COMPENDIUM_SUBSTANCES.md`.)

## Phases

The stages A to F of `COMPENDIUM_VIEWS.md` ("The stages"): one document and its tests per stage. Nothing is built by
this one; no record moves.
