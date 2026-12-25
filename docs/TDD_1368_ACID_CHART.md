# TDD 1368: the notebook's acid chart

GAME_SPEC §13.30, §18 AB1. The user's item 53, answered by the inbox (question 1384): "a tool which visualizes some
chart which explains the interactions of an acid or a base with its environment, with important thresholds pointed
out". The design approved: a speciation chart per acid or base, the share of each of its forms against pH from 0 to 14,
each pKa marked, and where an indicator the player has met changes colour. Stacked on Stage 1173 (its notebook lists,
its metal chart's way of being made at build); the substance's own compendium page (Stage 1295) will link to it.

| Phase | What | Test |
|---|---|---|
| 1 | The chart made from the tables: `lab/acid_chart.hpp` (`make_acid_chart`, `form_shares`), `data/acid_constants.json` (measured, cited) | lab_tests `the acid chart: its rows are the tables' proton transfers, each pKa the tables' free energy, beside the measured where data/ holds one` |
| 2 | Made at build: `chem_tool acid-chart`, `data/acid_chart.json` embedded, AB1 and its self-test | `the acid chart: data/acid_chart.json is the engine's equilibria made again (AB1); AB1 fires on a corrupted chart`, ctest `acid_chart_drift` |
| 3 | Held to the lab's live speciation at 0.01 mol/kg | `the acid chart: its shares are the lab's own live speciation at 0.01 mol/kg, within what the activities move them` |
| 4 | What was met; an indicator's colour change marked once met | `the acid chart: a row only for what was met, an indicator's colour change marked once the indicator was` |
| 5 | The acid chart's tab, its rows drawn, the tree's words; the three new tabs narrowed (tests written first, failing) | `the acid chart: at a person's pace: the acids tab shows a row once vinegar is handled, ...` |
| N | Sign-off | |

## Which rows

**The steps.** Each equilibrium of the simulation's own (`Kinetics::Law::Equilibrium`, as `chem::Simulation` splits them)
whose terms, besides liquid water, H+ and OH-, are one dissolved species on each side (each once), and which moves one
hydrogen ion between them: an acid giving it (`HA -> A- + H+`, `CO2(aq) + H2O -> HCO3- + H+`), a base taking it from water
by OH- (`NH4+ + OH- -> NH3 + H2O`), or written the other way (`CrO4 2- + H+ -> HCrO4-`, EDTA's protonations). A step
that moves several at once (zinc's `Zn+2 + 3 H2O -> Zn(OH)3- + 3 H+`) is none. A form holding an element the tables hold
as a bare cation of one atom (Na+, Cu+2: a metal's) is the metal chart's (§13.29): copper's, iron's and aluminium's
hydroxo ions make no row here. **The rows**: from each form no step makes (the most acid), along the steps each next form
gives, to the form that gives none. A form that gave a hydrogen ion two ways, or steps that came back on themselves,
would refuse the making; none does. Rows by their first pKa. Nothing is listed by hand.

**Named** by the most acid form's scientific name (`data/names.json`), an ion's without "ion" ("ammonium", "bromothymol
blue", whose table holds it only as its ions).

## Each pKa, the engine's own

`(G(base) + G(H+) - G(acid) - n G(water)) / (R T ln 10)` at T = 298.15 K, G = ΔfH − T S° of `data/species.json` (the
engine's own potentials at its reference temperature, where its constant heat capacities add nothing), n the water the
step takes (the oxygen the base gained). Three decimals. The lab_tests case computes it again from the species table
and holds the file to it within 6e-4.

**Analytic shares, not a sampled grid.** The parent's choice was a pH grid of the engine's speciation (as the metal chart
is made) or the pKa's analytic curves if the equilibria are simple. They are: every step is one hydrogen ion between two
forms, every row a chain. So the file keeps each step's pKa and nothing else numeric; the shares are drawn from them
(`form_shares`: each form over the first the product of 10^(pH − pKa) over the steps to it, scaled by the largest, so
none overflows), exactly, at any pH and any zoom, a file of 16 rows and not some 12 000 sampled numbers, and AB1 a
comparison of pKa, not of grids. A sampled grid would also have needed a counter-ion and an acid or a base added to each
row, whose ionic strength would move its own curves.

**The cost of that choice: activities.** The analytic shares are the ideal dilute solution's (activities as molalities).
The lab's vessels hold Pitzer's activities, which move each step's crossing by the charges it joins. Held to the lab's
own vessels (phase 3), limits set before the numbers from Davies' estimate: acetic acid half neutralised at 0.01 mol/kg
(ionic strength 0.005), a step between charges 0 and 1, moves its base's share by about 0.02 (limit 0.03); dihydrogen
and hydrogen phosphate half and half (ionic strength 0.02), charges 1 and 2, by about 0.10 (limit 0.13). Measured
(Linux runner, [run 51777834314](https://github.com/AlonKellner/chem-game-v2/actions/runs/51777834314)): acetic acid, the
lab's pH 4.738, acetate 0.502 of the row against the chart's 0.483 there (0.019); phosphate, the lab's pH 7.010, hydrogen
phosphate 0.498 against 0.393 (0.105). Both as Davies said, both within their limits, and both the way activities go
(the charged form favoured).

## Measured beside the engine

`data/acid_constants.json` (new, chem-acid-constants/1): each step's measured pKa at 25 °C and no ionic strength, keyed by
its acid, with its reference (`data/references.json`) and what the source says; the numbers the tables' own tests
already hold the species' free energies to. Copied into the chart as it is made, shown beside the engine's (the row's
words, and on screen beside a single step's), never fitted to. lab_tests hold each within 0.04 of the engine's.

| Row | Forms | Engine pKa (tables' free energies) | Measured (data/acid_constants.json) | Colour change |
|---|---|---|---|---|
| sulfur dioxide | SO2(aq), HSO3-, SO3 2- | 1.857, 7.173 | 1.857, 7.172 (goldberg1985thermodynamics) | |
| hydrogen sulfate | HSO4-, SO4 2- | 1.988 | 1.988 (phreeqc2026pitzer) | |
| phosphoric acid | H3PO4 ... PO4 3- | 2.149, 7.199, 12.342 | 2.148, 7.198, 12.375 (nist2026srd46) | |
| EDTA | H4Y ... Y 4- | 2.160, 3.119, 6.273, 10.948 | the same (nist2026srd46) | |
| phthalic acid | C8H6O4 ... C8H4O4 2- | 2.949, 5.408 | none in data/ | |
| tartaric acid | C4H6O6 ... C4H4O6 2- | 3.036, 4.366 | 3.036, 4.366 (goldberg2002thermodynamic) | |
| methyl orange (Stage 1307) | HMO, MO- | 3.431 | none in data/acid_constants.json (1307's 3.298 at 0.10 mol/L, its source) | 2.4 to 4.4 |
| acetic acid | CH3COOH, CH3COO- | 4.767 | 4.757 (nist2026srd46) | |
| methyl red | HMR, MR- | 4.820 | none in data/ | 3.8 to 5.8 |
| carbon dioxide | CO2(aq), HCO3-, CO3 2- | 6.371, 10.337 | 6.352, 10.329 (phreeqc2026pitzer) | |
| hydrogen chromate | HCrO4-, CrO4 2- | 6.477 | 6.51 (nist2026srd46) | 5.5 to 7.5 |
| eriochrome black T | H2In-, HIn 2-, In 3- | 7.344, 12.359 | none comparable (Lindstrom's at I = 0.1) | 6.3 to 8.3, 11.4 to 13.4 |
| bromothymol blue | HIn-, In 2- | 7.500 | none in data/ | 6.5 to 8.5 |
| hypochlorous acid | HOCl, OCl- | 7.641 | none in data/ | |
| hypobromous acid | HOBr, OBr- | 8.534 | none in data/ | |
| phenolphthalein | H2In, HIn-, In 2- | 9.050, 9.500 | none in data/ | 8.5 to 10.5 (the second step) |
| ammonium | NH4+, NH3 | 9.258 | 9.252 (phreeqc2026pitzer) | |

The largest gaps to the measured: HPO4 2- (−0.033) and HCrO4- (−0.033); every other within 0.02.

Not in the file, as `data/references.json` has not their works yet (`docs/DATA_SOURCES.md`, "The acid chart"):
phthalic acid's (Hamer, Pinching and Acree 1945: 2.950, 5.408), the indicators' (Tamura et al. 1996: 9.05, 9.50;
Shimada and Hasegawa 2017: 7.5; Ramette, Dratz and Kelly 1962: 4.82), from which the engine's own were set, so equal;
Eriochrome Black T's (Lindstrom 1959: 11.50 and 6.91 at 0.1 ionic strength, a mixed constant: the engine's, calibrated to
them in its own activities at that strength, is 12.36 and 7.34 at none). Hypochlorous and hypobromous acid's come from
NBS's free energies alone: no measured pKa of theirs is read (the literature's 7.5 and 8.6 lie near the engine's 7.64 and
8.53, but no source is cited, so none is shown).

## Indicators

**Which steps change colour**: a step whose two forms the optics colour differently (`table.media()`: one absorbs and the
other not, or each by a spectrum of its own; `data/optics/media.json`). So: phenolphthalein's second step (its two first
forms colourless), bromothymol blue's, methyl red's, Eriochrome Black T's two (red, blue, orange) and hydrogen chromate's
(orange to chromate's yellow): a rule, no list. Its range is its pKa ± 1, within 0 and 14 (the parent's design).
**Methyl orange** (Stage 1307, Chem's, merged here from its branch while it rode the same train): its species and its
equilibrium `methyl_orange_change` make a seventeenth row by the same rule, nothing listed by hand: its pKa 3.431 from
1307's entropy (Goto's spectra, taken to zero ionic strength) and its change from pH 2.4 to 4.4, from 1307's colours
(`data/optics/media.json`). The train of 2026-12-25 (run 51815376364) carried both, and AB1 found the chart one row
short: the chart is made again with it (`chem_tool acid-chart --write`, on the runners) and `methyl_orange_aq` entered by
name in the chart's entry in `data/sources.json`. No other row moved (main's newer stages changed no species, reaction,
name or colour the chart reads). AB1 now names the rows a fresh making adds or drops, and the test says AB1's words where
it fails. The tests list no closed set of indicators: they hold the six coloured and the colourless acids uncoloured, so
a new indicator passes by the rule.
**Marked** only once the player has met the indicator: a form of its row met. Then every row met shows it under its plot
(a green bar over the range on the same axis, the indicator's name and the range), and says it in its words
("...; changes colour: phenolphthalein from pH 8.5 to 10.5"). A chromate met marks chromate's change as an indicator's:
it is one the player sees.

## What was met

The compendium's memory (Stage 1277, `lab::compendium::Memory::met`): a row is shown once one of its forms is met, or a
retired formula unit whose ions hold one (a card's "sodium bicarbonate": its hydrogen carbonate; KHP: its hydrogen phthalate). The chart
keeps no memory of its own. An older progress file (no "met") shows none.

## On the screen

**The tab.** The seventh, after the metal chart's. The tabs' row was full: the first four stand where the records' hands
find them (the hand's way is Fitts's, its time by its distance: moving them would move the verify records), and 1173's
close, at least 40 by 30, stands at the row's top right, where the player has learned it. Between the planner's tab
(ending 352 px into the panel) and the close (from 484) are 124 px for three tabs. Screen's verdict (via the coordinator,
2026-12-25): keep the close; narrow the three new tabs, at 16 px text; a second row only if they cannot fit, the bottom
corner last. Measured in the bundled font (`data/font_metrics.json`, Open Sans SemiBold at 16 px): "reactions" 71.9 px,
"metals" 52.3, "acids" 39.4: 164 px of words alone, so the whole words cannot fit; "log" 23.1, "metal" 44.6, "pH" 22.0 can.
So the three tabs are "log" (33 px wide), "metal" (54) and "pH" (31), each its word and 6 px before it (the buttons'
inset) and 3 to 4 after, 3 px apart, the last ending 4 px before the close. ("acid", 31.6 px, would need 128 px with the
others: over by 4; "pH" is what the chart is drawn against.) The tree says each tab whole, its name's word ("reactions",
"metals", "acids"), not its short one. The person-paced test holds, on each of the seven tabs, that no other element of
the notebook is under the close; 1173's own close flow (`test_reaction_log.cpp`) ran with it.

**A row** (`paint_acid_row`): its name bold in the accent and its forms' formulas in runs (§13.25); a plot 0 to 14, 60 px
high, the forms' shares stacked from the bottom (the most acid first, warm to cool colours), drawn as a fifth of a pH
unit's trapezoids, the edges between forms lines over them; each form's formula where it is most, if it is half or more
there; each pKa a tick through the plot, its number over it to two decimals (a number too near the one before moves
along to clear it); the axis's 0, 7, 14 and "pH" under it; a line a colour change met. A row of one step with a measured
pKa says it beside its name ("measured 4.76"). Rows are all one height (36 + 60 + 16 px, 15 a colour change, a 12 px
gap). **Scrolled** by the wheel, a notch 60 px, eased with the same 0.12 s time constant as 1173's lists; a row leaving
the list fades as it goes.

**Accessible**: each row wholly in sight is `notebook:acid:<its most acid form>`, a row of the tree, its label its name,
its value `acid_row_said`: "acetic acid: CH3COOH below pH 4.77, CH3COO- above; pKa 4.77, measured 4.76 (nist2026srd46)"
and the colour changes marked.

## Records

No save, digest or export holds the chart; the lab is only read. No verify digest moves. The log's and the metal chart's tabs (1173's) are
narrower, their words shorter: a screenshot with the notebook open would show it; none of the O4 set opens the notebook. Checked: nothing in `bench/`, `data/times.json` or `data/pace.json` changed.
