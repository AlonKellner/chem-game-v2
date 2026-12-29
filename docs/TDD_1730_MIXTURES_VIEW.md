# TDD 1730: the compendium's Mixtures view (stage D of the four views, second part)

Session Year1. `docs/roadmap/COMPENDIUM_VIEWS.md` section 3 and stage D; on Stage 1704 (the memory, the recognizers, CV3's list clause), and stacked on Stages 1712 (the
tables tab, where the view lives) and 1714 (a name's press opens its page). GAME_SPEC §13.27, §13.28, §13.33, §18 CV3. No kernel behaviour changes; no digest moves.

## The design (written before the code)

1. **A page of the panel, not a chip of the compounds' list.** `Impl::PAGES` gets "mixtures" at its END (index 7), so no number that stands in the code moves; the panel's
   first row is elements, compounds, mixtures, reactions (`groups()` in `ui_tables.cpp` gives the order). The loops from `FIRST_TABLE_PAGE` ask `ref_table(k)`, null for it. The
   notebook's old strip does not get the entry (that tab goes in a later stage): `ref_button` answers no for it. In a puzzle it is given where the compendium is.
2. **The list** (`paint_mixtures`, painted by `paint_tables_pages` with the page's own share, so it fades as every page does, SM1): "Mixtures you have met (n)", a row for each
   of `compendium::mixtures_met(memory)`: its everyday name, its scientific name, its kind (solution, gas); "›". None met: one line saying how one is met. The foot says that what is not
   met stays hidden. No number of how many there are. Names `mixture:open:<id>`; a row is a stop of Tab with its words said.
3. **A mixture's page**: `page_open` = `mixture:<id>`, `PageKept` a third kind. Its two names, its kind, its `rule`, the proportions as the source states them, its components (each a
   name: `name:<species>`, its hover card and its page by 1699's and 1714's rule; "solvent", "solute" or "gas" beside it), what the source has and the table lacks (argon in air), each number
   with its source marker (PG1's rule: nothing without a source). Its back goes where the trail says, else to the mixtures' list; while it is open the panel's "mixtures" button is the chosen one.
4. **Links in**: a compound's page has "in mixtures" (`mixtures_with(species)`, met ones only), a line that is not there where there is none.
5. **Names in text**: `{name:<id>}` reads a mixture's id too (one id space, gated by CV2). A rest opens a card (the everyday name, the scientific one, its components), a press opens the
   page and pins nothing: 1699's one-card rule. One not met is written as text, no name of the screen (CV3).
6. **CV3 with what is DRAWN**: the test gathers the ids from the draw list and the element tree (rows, pages, cards), and gives those to `check_CV3`; an unmet row put in fires it.
7. **Met by handling only** (Stage 1704). A card is shown for a met mixture alone, so no route "met by a card" is needed.

## To hold (tests at a person's pace, `test_mixtures_screen.cpp`)

Salt poured into water in the hand: brine is in the list only after; its page; a component's name to sodium chloride's page and back; a beaker of an arbitrary blend adds no row; a hidden row is neither
drawn nor told; the list's and the page's changes eased frame by frame; Tab and Enter reach the same; a secret bench's dish adds none.
RB1 (nothing outside the panel's rectangle), PG1 (each number its source) over all rows.

## Known from Stage 1704

A dish of limewater shows no `air` row; a dish's own headspace is `air` (so a first handled vessel meets air). Screen reviews the look. The science read of the sources is made (`docs/reads/MIXTURES_SOURCES_READ.md`).
