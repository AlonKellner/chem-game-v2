# Reference tables a puzzle gives (Puzzle's iteration 4, the user)

Designed by Year1 on 2026-12-25 and checked by Puzzle. It matches the user's words ("tools ... with more technical info
more often"). Puzzle found nothing the user must decide; the user left the panel's form to the design.

The ask: reference tables as a bench tool, shown when a puzzle gives one:
- densities: aluminium 2.7, iron 7.9, lead 11.3 g/mL, water 1.00, salt water;
- how much of each salt water takes, cold and hot;
- the dyes' colours;
- 63a's "willingness" of metals to go into water (Mg > Zn > Fe > Cu), with an optional deeper "why" (electrons given up).

## Where: pages of the notebook's reference tab (recommended)
- The reference tab already holds tables made from the simulation's own data:
  `notebook:ref:<elements|compendium|reactions|solubility>` (Stage 58). The compendium is one of its pages (1277).
- Each new table is one more page of that tab, `notebook:ref:<densities|solubility|dyes|metals>`. That gives one place
  for every fact a player looks up, and no new panel.
- Rejected: a panel of its own on the bench. It would be a second place for the same kind of thing, and it would cover
  the bench.
- Each table's rows lead to a substance's compendium page through its name (§13.26), so the table and the page stay one
  system.

## When a page shows
- A bench's existing `"tools"` field (Stage 1391, now `["calculator"]`) takes `"reference:densities"`,
  `"reference:solubility"`, `"reference:dyes"` and `"reference:metals"`.
- In a puzzle, only the pages the puzzle gives are in the tab, plus the compendium of what has been met.
- In a free bench and in experiments, every page shows, as the calculator does today.
- A page given is listed on the puzzle's card ("given: a table of densities").

## What each table holds: never typed in by hand for the table
- **Each page heads its table with what its numbers are:** "g in each mL, at 20 °C"; "g in 100 g of water, at 0 / 20 /
  60 / 100 °C".
- **A table shows its own sourced numbers, to their own places** (Al 2.70, Fe 7.87, Pb 11.34). A puzzle's trays read the
  table's numbers, not rounder ones: puzzle 18's tray labels change to match when Flow builds its three sets.
- **Densities:** each solid or liquid species' `density` from `data/species.json`, already sourced: Al 2.70, Fe 7.87,
  Pb 11.34, water 0.997 at 25 °C. Salt water comes from the model's own solution density at stated strengths (e.g. 5,
  10, 20 % NaCl), the same number the bench produces. A puzzle can limit the rows to its own substances
  (`"reference:densities": ["aluminium", "iron", "lead", "water", "salt water"]`), so a table does not give away a
  mystery.
- **Solubility, cold and hot:** each salt's solubility at 0 and 100 °C, or every 10 degrees, from the model's own
  equilibrium (`lab::calc::solubility_of`, as 1295's pages show it). Stage 58's copper sulfate page becomes one row of
  this table. Rows a puzzle names.
- **Dyes' colours:** each indicator's colour in acid and in base, and its change range, from Stage 1368's acid chart
  (the engine's own spectra, Chem's methyl orange included). The swatches are rendered as the bench renders them.
- **Metals' willingness:** the order in which metals go into water as ions, from Stage 1173's metal chart (the engine's
  own reactions with acid), most willing first.
  - Optional "why" (a press opens it): the electrons each metal gives up, and its standard potential. The potentials
    are sourced (`data/electrodes.json` or a cited table), each with its marker.
  - The words are plain: "gives up its electrons most readily".
- **Sources:** each table's facts have their source marker, as PG1 holds for pages. A new invariant, RT1: every table
  row stands on sourced data or on the model's own computation, and a puzzle's page shows only the rows it names; a
  row is always a kind of substance, never one vessel's contents ("this cup's liquid"), so on a secret bench no row is
  the answer itself.
  Self-test included.

## On screen (Screen pre-checks a mock-up)
- A table page uses the compendium's look: a title, rows with names (hover cards), numbers with their units, source
  markers.
- Changing pages eases (SM1). Person-paced tests are written first: open the tab, the given pages are listed and no
  others, rest on a row's name and its card opens.
- Order with Screen: after the calculators' C and D, or between them if Screen prefers.

## Stages
1. RT-A, engine-free: the four tables made from data and the model; the bench's `"tools"` field; RT1;
   `chem_tool reference <table>`. **Built** (Stage 1433, `docs/TDD_1433_REFERENCE_TABLES.md`, GAME_SPEC §13.35, RT1):
   all four made: densities, solubility, the dyes' colours (Stage 1368's acid chart, colours by name) and the metals'
   willingness (the engine's own standard potentials: 1173's chart orders the hydroxides' pH, not willingness, and
   `data/electrodes.json` holds no potentials).
2. RT-B, the screen: the pages in the reference tab (mock-up to Screen first, person-paced tests first).
3. Puzzle: puzzles name their tables ("How much room", 63a, ...).
