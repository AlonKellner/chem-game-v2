# TDD 1433: the reference tables a bench gives (RT-A)

GAME_SPEC §13.35, §18 RT1. `docs/roadmap/REFERENCE_TABLES.md` (Year1's design, checked by Puzzle; Puzzle's iteration
4, the user: "tools ... with more technical info more often"), stage RT-A: the four tables made from the data and the
model, the bench's `"tools"` field, RT1, `chem_tool reference <table>`. Engine-free; no screen (RT-B draws them as pages
of the notebook's reference tab).

| Phase | What | Test |
|---|---|---|
| 1 | `lab/reference_tables.hpp`: the tables, their rows and cells (`lab::page::Fact`, the compendium page's rule) | `test_reference_tables.cpp` (lab_tests) |
| 2 | The bench's `"tools"`: `reference:<table>`, a string or with its rows; one rule for every aid (`given`; `calculator_allowed` reads it) | `test_reference_tables.cpp`, `test_predict.cpp` |
| 3 | RT1 and its self-test | `test_reference_tables.cpp` |
| 4 | `chem_tool reference <table> [--bench FILE] [--data DIR]` | ctest `chem_tool_reference` |
| N | Sign-off | |

## The tables

Each is made from the tables a lab is opened on and the data's sources (`lab::reftab::make(which, tables, sources,
works)`); nothing is typed in for a table. A table has a title, a heading that says what its numbers are, its columns
(each with a unit; a column of words, the dyes' colours and the ion a metal goes in as, says so), its rows, and what was
left off and why. (`waits`, a table declared whose data is not yet in the build, is kept for the next table; none
waits now.)

A row is a kind of substance: a species of the tables (its key the species' id, its name its first name, §13.26), or a
solution of one at a stated strength (its key the solution's name, "salt water"; its species its salt's). It is never
what a vessel holds. Its cells are compendium facts (`lab::page::Fact`): a value with its unit, the values of the data it
stands on (each a `data/sources.json` path with its entry), and `how`, "" for a value as given and the model's words
for its own computation. A cell is kept only where every value it stands on is sourced (`lab::page::keep`, the page's
own rule, now shared: `fact`, `keep`, `species_path`, `dissolving_paths` moved from the page's file into its header,
its behaviour the same).

### Densities: "g in each mL, at 25 °C"

- Each solid and liquid of the tables (no gas, nothing dissolved, no vessel's wall; not a retired unit) with a molar
  volume: its density as the compendium's page works it out (molar mass over molar volume, the table keeping the volume
  made from the data's density), printed to the data's own places: the fewest figures that give the number back
  (aluminium 2.7, iron 7.874, lead 11.34, water 0.997048, mercury 13.53359). The design's examples wrote "Al 2.70, Fe
  7.87"; the data's own digits were kept, never padded or cut (a puzzle's trays read the table's numbers).
- Salt water at 5, 10 and 20 % by mass (`SOLUTIONS`: the strengths are the table's choice, the numbers the model's): 100
  g of the solution as a bench sets it out (the water, the salt as its dissolved terms of its way into water,
  `calc::crystallization_of`), its density by `chem::liquid_density` at 25 °C, the function the bench's columns and
  pours use (Stage 47's floating, the density column's beads). It stands on water's density, the ions' volumes
  (`volume_cm3`) and the elements' weights. Printed to four figures.
- Held to the measured within 3 % (CRC Handbook, "Concentrative properties of aqueous solutions", NaCl at 20 °C: 1.0340,
  1.0707, 1.1478; the band set before the numbers were seen): the model gives 1.032, 1.069 and 1.145 g/mL at 25 °C,
  within 0.3 % (the measured at 25 °C are some 0.002 lower than at 20). 151 rows; 14 densities left off for want of a
  source, each named in `left_off` with why (among them the phases the build makes of a melt or a freeze, molten lead
  or frozen ethanol, whose density no entry of `data/sources.json` names by their own id).

### Solubility: "g in 100 g of water", at 0, 20, 60 and 100 °C

- Each solid with a way into water in the model (`calc::crystallization_of`): its equilibrium molality
  (`calc::solubility_of`, the compendium page's 25 °C number) at each temperature, in grams of what dissolves (each
  dissolved term's molar mass at its count; a hydrate's water is the water's, as Stage 58's page gives copper sulfate in
  g of CuSO4) in 100 g of water, three figures (`lab::page::figures`). A temperature at which the model finds none is a
  dash; a salt with none at any is no row.
- It stands on what the page's solubility stands on (`dissolving_paths`: each term's given log K, else its enthalpy and
  entropy) and the dissolved terms' elements' weights.
- Stage 58's copper sulfate page is one row: `copper_sulfate_pentahydrate` at each temperature equals
  `calc::solubility(pentahydrate_crystallization, copper_sulfate_aq) × 159.61 / 10` to the printed figures.
- 107 salts. At 0, 20, 60 and 100 °C: table salt 35.4, 35.7, 36.9, 38.8 g (measured 35.7, 35.9, 37.1, 39.2);
  saltpetre 12.9, 31.1, 110 g and a dash (measured 13.3, 31.6, 110, 246: past 16 mol/kg); the blue crystals 14.5,
  19.7, 41.4, 75.5 g of CuSO4 (Stage 58's page, the same numbers); potash salt 29.0, 35.7, 46.9, 56.2 g; alum 2.94,
  5.81, 19.4, 159 g. Sparing salts in powers (silver chloride 1.5 × 10^−4 g at 20 °C). Some rows are a hydrate's and its
  anhydrous salt's both (copper sulfate under its blue crystals, and the anhydrous salt's own metastable equilibrium,
  261 g at 20 °C): each is the model's own; which a puzzle shows is its own choice of rows.

### Dyes' colours

Made after Stage 1367's branch was merged in (it carries Stage 1368's acid chart and Stage 1173's metal chart). Each
step of the acid chart (`lab/acid_chart.hpp`) whose two forms the optics colour differently (`AcidStep::colour`) is a
row, keyed by its acid form's species, in the chart's order:

- **In acid, in base:** each form's colour, the model's own: daylight through it as the bench's optics have it
  (`data/optics/media.json`'s spectra), at the strength that takes its strongest absorbance to 1
  (`DYE_PEAK_ABSORBANCE`), named as the readout names a liquid's colour (ISCC-NBS Level 2, `colour_name`); a form that
  absorbs nothing is "colourless". A column of words: no number in it to cite, so RT1 asks only that it says how the
  model made it (`Column::words`).
- **Changes over:** the chart's pKa ± 1 (`AcidChart::CHANGE_HALF`), clipped to 0–14. It stands on the two forms' and
  H+'s entropies and enthalpies of formation. An entry that is a design (H+'s nought, an indicator form's anchor) is
  not cited but named in the cell's `how` ("resting on the game's own conventions"); the measured entropies (Tamura,
  Shimada and Hasegawa, Ramette, Goto, Lindstrom) are cited.
- A step whose two colours have one name is left off and said in `left_off`: hydrogen chromate's (its two spectra differ,
  but both are named yellow).

Six rows:

| indicator | in acid | in base | changes over |
|---|---|---|---|
| methyl orange | purplish pink | yellow | pH 2.4 to 4.4 |
| methyl red | purplish pink | greenish yellow | pH 3.8 to 5.8 |
| eriochrome black T, its first change | purplish pink | blue | pH 6.3 to 8.3 |
| eriochrome black T, its second change | blue | yellowish pink | pH 11.4 to 13.4 |
| bromothymol blue | yellow | blue | pH 6.5 to 8.5 |
| phenolphthalein | colourless | purple | pH 8.5 to 10.5 |

### Metals' willingness

Stage 1173's metal chart is not a willingness series. Its rows are the metal ions in the order of `forms_ph`, the pH at
which each one's hydroxide comes down (iron(III) at 2.06 first, aluminium, copper, zinc, ..., magnesium at 9.56,
calcium at 12.7). That order is not the order in which the metals go into water (it puts copper before zinc and
magnesium near the end). `data/electrodes.json` holds half-reactions and their kinetics, but no standard potentials.
So the table takes its order from the engine's own free energies:

- **Rows:** each solid element of the tables that has thermo and a bare cation in water with thermo (the formula's
  symbol, `+n`): magnesium, aluminium, zinc, iron, lead, copper, silver. This covers every metal of 1173's chart that
  the tables hold as a solid (tested).
- **Goes into water as:** of its ions, the one with the least standard potential (Fe2+ over Fe3+), and the electrons it
  gives up ("Mg2+, giving up 2 electrons"). A column of words, the model's own.
- **Standard potential:** M^n+ + n/2 H2 → M + n H+, ΔG° at 25 °C from the tables' hf and s0, over −nF
  (`reftab::standard_potential`). It stands on the ion's, the metal's and H2's sourced thermo (NBS; CODATA). H+'s
  nought is a convention: named, not cited.
- **Order:** by that potential, the least (most willing) first.

| metal | goes into water as | E° here | E° measured (Bard, Parsons, Jordan 1985) |
|---|---|---|---|
| magnesium | Mg2+, 2 electrons | −2.36 V | −2.37 |
| aluminium | Al3+, 3 electrons | −1.68 V | −1.66 |
| zinc | Zn2+, 2 electrons | −0.76 V | −0.762 |
| iron | Fe2+, 2 electrons | −0.41 V | −0.447 |
| lead | Pb2+, 2 electrons | −0.13 V | −0.126 |
| copper | Cu2+, 2 electrons | 0.34 V | 0.342 |
| silver | Ag+, 1 electron | 0.80 V | 0.800 |

The test holds each potential within 0.05 V of the measured value, a band set before the numbers were seen. Iron's is
the farthest (0.037 V), from the NBS's Fe2+ row. The order is 63a's Mg > Zn > Fe > Cu, with aluminium, lead and silver
in their places.

## A bench's tools

Stage 1391's `"tools"` array now takes, beside `"calculator"`, `"reference:densities"`, `"reference:solubility"`,
`"reference:dyes"` and `"reference:metals"`, each a string (every row) or an object with the rows it shows:
`{"reference:densities": ["aluminium", "iron", "lead", "water", "salt water"]}`. The schema: an element is a string of
those words or an object of the four keys, each a list of strings (`tool_rows`); a table it does not know is refused by
name. `data/schema/chem-bench-2.json` and `chem-experiments-1.json` written again by `chem_tool schema --write`.

One rule for every aid (`lab::reftab::given`, read where `calculator_allowed` read it): a bench that says its tools
gives those alone, wherever it is; one that says none gives every aid, every row, in the free lab and the tutorials, and
none in a puzzle. `lab::predict::calculator_allowed` is now `given(...).calculator`, and `predict::Where` is
`reftab::Where`: its test is unchanged and passes. A table given twice is given once (all its rows where either says
all). `given_rows` cuts a table to the rows named (a key names all its rows: salt water's three); `unknown_rows` says
which names no row has (a bench may name only rows the table has; no bench of the data names any yet).

## RT1

`check_RT1(table, species, works, named, vessels)`: every row shows at least one number, and each shown passes PG1
(every value it stands on sourced: a value as given, or the model's own from such values); where the bench names rows,
none other is shown; each row's species is one the tables have; no row's key or name is a vessel's on the bench
(`vessels_of`: each item's id, its label and its labels' texts), so on a secret bench no row is the answer itself.

Held over the four tables whole, and as each bench and puzzle of the data gives them (every bench of `data/benches/`
and `data/puzzles/`: those with no tools give all in the free lab and none in a puzzle). The self-test fires on a
number whose source entry is gone, a number on no value, a row with no number, a row the bench did not name, a row
named as a vessel (by key, and by an item's label text), and a row that is no substance.

## Found on the way

- **A salt given by its measured solubility had no sourced solubility.** Some 45 salts (saltpetre, the nitrates, most
  sulfate hydrates, the chloride hydrates) are given by their solubility at each temperature
  (`dissolves/molality`, with the heat and heat capacity of dissolving, `dissolves/kj`, `dissolves/cp`), the build
  making their enthalpy and entropy from them. The page's rule named only a given `log_k` or the enthalpy and entropy as
  the data gives them, so their solubility stood on paths no entry names, and was left off, on the compendium's pages too.
  `dissolving_paths` now names the rows and the heats (`dissolves/molality/#`, `dissolves/kj`, `dissolves/cp` where it
  has an entry): those salts' solubility (and solubility product) now shows on their pages and in the table.
  **A change players will see** (Puzzle's line): the 45 salts the data gives by a measured solubility curve
  (`dissolves/molality` in `data/species.json`) now show their solubility and solubility product on their compendium
  pages, where before those facts were missing.
- **The model's solubility missed salts between 10 and 16 mol/kg.** `calc::solubility_of` searched from 1e-10 mol/kg by
  tenfolds; from 10 it went to 100, past the activity model's range, where the affinity turns back, and returned none
  (caesium chloride at 20 °C, sal ammoniac and saltpetre at 60 °C). The last step is now to 16 itself
  (`calc::SOLUBILITY_MOST`, the range the header already said); past 16 mol/kg (saltpetre at 100 °C, 24.5 mol/kg) the
  model searches no further, and the table shows a dash.
- **A vessel named for what it holds.** RT1's first form refused a row whose key was any vessel's name; many benches
  name a bottle by its substance ("water", "copper"). A row is now refused as a vessel only where it is not keyed as a
  kind (its species' id, or a solution's name of its salt), so a bottle called "water" leaves the row "water" alone,
  and a row keyed by "the odd one" is refused.

## Records

None moves: nothing the lab steps, saves or digests reads the tables, and `calculator_allowed` reads the same tools the
same way (no bench of the data says any). The compendium page's helpers moved into its header with their code the
same. The two behaviours found on the way (a measured salt's solubility shown on its page; the search to 16 mol/kg)
change only what the compendium's pages and these tables show: no session, experiment or play opens such a page, and
the lab's steps never call the search. Run: `test_reference_tables.cpp` (8 cases), `test_compendium_pages.cpp`,
`test_calculator.cpp`, `test_schema.cpp`, `test_predict.cpp`'s tools case and ctest `chem_tool_reference` on the
runners; the branch's commit gate.

## Tests (lab_tests, `test_reference_tables.cpp`)

- `reference tables: densities, each solid's and liquid's own sourced number to its own places, salt water the bench's own (Stage 1433)`
- `reference tables: how much of each salt water takes at 0, 20, 60 and 100 C, the model's own; Stage 58's copper sulfate is one row (Stage 1433)`
- `reference tables: the dyes' colours, each indicator's in acid and in base and the pH it changes over, from the acid chart (Stage 1433)`
- `reference tables: the metals' willingness, most willing first, each with the electrons it gives up and its standard potential, the engine's own (Stage 1433)`
- `reference tables: a bench's tools give each table, all its rows or those it names; in a puzzle only those given (Stage 1433)`
- `reference tables: RT1 holds on every table, whole and as each bench of the data gives it (Stage 1433)`
- `reference tables: RT1 fires on an unsourced row, a row the bench did not name, a row naming a vessel and a row that is no substance (Stage 1433)`
  (and a colour that says not how the model made it)
- `reference tables: a table printed, its heading, its rows and their sources (Stage 1433)`
- ctest `chem_tool_reference`: the densities whole and as a bench gives them, the solubility, the metals (magnesium
  first) and the dyes, a table the bench does not give and one that is none.

## Left out

- The screen (RT-B): the notebook's reference pages, their hover cards and the puzzle card's "given: a table of
  densities"; Screen pre-checks a mock-up first.
- The dyes' colours as swatches (RT-B: the screen renders them as the bench does); here they are names.
- The metals' chart (1173) itself is unchanged: its order is the hydroxides' pH, which this table does not use.
- Puzzles naming their tables (the design's stage 3, Puzzle's).
