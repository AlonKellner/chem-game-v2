# TDD 1173: the notebook's reaction log and metal chart

GAME_SPEC §13.29, §18 MC1. Puzzle system 12 (session Year1). The user's answers (inbox question 1089, 2026-12-24): the
notebook gains two tabs, "reactions", every process the player has seen running, and "metals", a row for each metal met
so far, read off by the puzzles of "Bases bring metals out, acids take them back" ("the pH where copper's solid forms",
"aluminium's white dissolves in strong base", "in much ammonia, dissolved, deep blue").

| Phase | What | Test |
|---|---|---|
| 1 | The arrow as a drawn mark in a run: `typeset::Mark::Arrow`, `ARROW_EM`, `arrow_of`; its width in `width_of`, TX1 and `wrap`; `Ui::Impl::paint_laid` (a Line and a Polygon) | lab_tests `the reaction log: an equation's runs, its arrow a mark ...` |
| 2 | The reaction log: `lab/reaction_log.hpp` (`ReactionLog::see`, `equation_runs`, `log_json`), kept with progress (`chem-progress/1`'s "reactions") | `the reaction log: kept with progress ...`, `... at a person's pace: chalk tipped into acid ...` |
| 3 | The metal chart made at build: `lab/metal_chart.hpp` (`make_metal_chart`), `chem_tool metal-chart`, `data/metal_chart.json` embedded, MC1 | `the metal chart: data/metal_chart.json is the engine's speciation made again (MC1) ...`, ctest `metal_chart_drift` |
| 4 | Held to the lab's live speciation | `the metal chart: copper's and aluminium's edges are the lab's own live speciation ...` |
| 5 | What was met (the compendium's memory, Stage 1277), the rows shown, the metals tab | `the metal chart: a row only for a metal met ...`, `... at a person's pace: the metals tab ...` |
| N | Sign-off | |

## The reaction log

**When a process is logged.** As each view of the real lab is taken (`Ui::Impl::refresh`, and a command's view beside the
frames), `ReactionLog::see` reads every item on the bench (on it, on a mouth, under one, standing in one: not the
cabinet, the trash or the outbox) and logs each of its reaction signs (§13.24) that is running and whole whose equation
is not yet in the log. A sign "in shares" (`whole` false) is not logged: its numbers change as its rates do, and each
frame's would be a row of its own. The equation is the sign's `equation` (in formula units where 1165 gives them, else in
ions), the key a process is kept once by: chalk in hydrochloric acid and chalk in nitric acid are two rows, as their
equations differ.

**A row** keeps the equation, the heat per mole of it (1165's `heat_j_mol`, to 0.01 kJ/mol; none where 1165 says "not
known"), the vessel (its label, else its id), the experiment shown ("" the free lab) and the lab's clock. In
`chem-progress/1` they are "reactions": `[{"equation", "heat_kj_mol" (null: not known), "vessel", "bench", "ticks"}]`,
oldest first, written only where the log holds a row; an old file (no "reactions") is read, and written back, as it was
(the Stage 55 test's exact strings hold). A row's heat is rounded to 0.01 kJ/mol as it is logged and as it is read, so a
file read and written again is the same text.

**On the screen.** The fifth tab, "reactions": each row its equation as runs (`equation_runs`: each term's formula by
`typeset::formula_runs`, its counts lowered and an ion's charge raised, the charge as `chem::written` spells it turned
back into the table's, "Ca2+" to "Ca+2", "SO4 2-" to "SO4-2", "HCO3-" to "HCO3-1", by the built-in species' own written
forms (the written form alone cannot tell "Fe3+", Fe+3, from "NO3-", NO3-1; the first run found it); a coefficient glued to its formula a quarter em away; its
phase glued after it; " + " between terms; the arrow a mark), wrapped to the list's width at 15 px; under it, at 13 px,
"heat -17.8 kJ/mol · first seen in flask at 0:12". The newest on top. Each row wholly in sight is a name
(`notebook:reaction:K`, K from 0 the newest), a row of the tree whose words are its equation, heat, vessel and time.

**The arrow.** Open Sans has no → (Stage 1240's TDD: such a character is measured by the face's .notdef and drawn by the
host from another font). A run's `mark` (`Mark::Arrow`) is drawn in place of text: its shaft a Line from 0.12 em in to
the head's base, 0.32 em over the baseline (the middle of the face's "+"), its head a Polygon 0.32 em long and as high,
its stroke 0.08 em (at least a pixel). Its width is a fixed `ARROW_EM` (1.25 em of its run's size), on the advances'
64th of a pixel, in `width_of` (so in a line's width, in `lay`'s placings after it and in TX1's check), and in `wrap` it is
a word of its own (never split, never glued). The host needs nothing new: a Line and a Polygon are commands it draws.

**Scrolling with no jump (SM1's rule on the screen's own panels).** The wheel over the list moves its target a notch, 60
px, within the list's height; where it is drawn eases to it by the screen's clock with a time constant of 0.12 s (13 % of
what is left a 60 Hz frame). A row logged while the tab is open goes on top: the drawn place is moved by its height
(and the target too, where the list is scrolled away from its top), so what was shown stands where it was and eases down
to make room. A row leaving the list fades as it goes (whole while wholly in it, gone with half of it out): no row comes
or goes at once, and no row is cut. Measured in the person-paced test (Linux runner, run 51728798802), both at the 0.12 s time constant, whose 60 Hz frame
moves 13 % (1 - e^(-1/7.2)) of what is left: the wheel, three notches eight frames apart, moves a row by 11.2 px in its
worst frame and 180 px in all; the push-down, the rows the chalk's tip logs while the tab is open coming on top, moves the
rows under it by 14.0 px in its worst frame (13 % of the ~108 px of rows that arrived in one frame; a one-line row is
54 px, so that was two rows at once). The test's
limit for both is 15 px a frame, a quarter notch.

## The metal chart

**Which rows.** Each pair an equilibrium of the simulation's own (`Kinetics::Law::Equilibrium`, as `chem::Simulation`
splits them) joins: a bare metal ion (one element, charge above nought) and a solid of that metal, oxygen and hydrogen
alone (a hydroxide or an oxide). Silver's is its oxide, the rest hydroxides, as the tables have them. A solid that one of
those equilibria dissolves with dissolved ammonia carries the ammonia note (copper's tetraammine, silver's diammine).
None is listed by hand.

**Its edges, by the engine's own speciation.** A kilogram of water holding 0.01 mol of the metal ion and its nitrate (a
spectator the tables join to no metal), and x mol of sodium hydroxide (x below nought: nitric acid). The cell's enthalpy
is set at 25 °C and `chem::equilibrium_open` solves it with the simulation's equilibria; its answer's amounts are set at
25 °C again and solved once more, so a mixing's heat (a few tenths of a kelvin) does not move it. The pH is
`chem::ph` of the answer. The solid "stands" where 0.1 % of the metal is in it. Over a grid of x (strong acid; 0.05 to
1.5 times the base that would bring all the metal out; past that to 2 mol/kg) the first grid point where it stands and
the last after which it no longer does are bracketed, and each edge bisected on x until its two sides' pH differ by
under 1e-4. An edge to dissolve again is kept only at or under pH 14 (the bar's end). Rows by the pH their solid forms
at; pH to three decimals, the base to 1e-7 mol/kg.

**Made at build.** `chem_tool metal-chart --write data/metal_chart.json` (chem-metal-chart/1) writes it; CMake embeds it
as `lab/metal_chart_data.hpp`, read once by `builtin_metal_chart`. Nothing is solved in play. MC1 (`check_MC1`): the
file is a fresh making's, row for row (ion, solid, element), each edge within 0.01 pH (both there or neither), the
ammonia note the same; ctest `metal_chart_drift` runs `chem_tool metal-chart --check`, and lab_tests' MC1 case makes it
afresh and compares, with its self-test (an edge moved 0.05, an amphoteric edge moved 0.2 and dropped, a row dropped, a
note turned).

**Held to the lab.** For copper and aluminium the lab's own vessel (100 g of water, 0.001 mol of the ion and its nitrate,
the base as ions, a room at 25 °C, a lab second) is read 0.002 mol/kg of base short of the forms edge and past it: no
solid short of it and the solid past it, the pH under and over the edge within 0.05, and each the generator's own pH
for the mixture within 0.05; aluminium past its dissolving edge has no solid again.

**The numbers** (engine, 0.01 mol/kg, 25 °C; see below for measured):

| Metal | Solid | Forms at pH (base, mol/kg) | Dissolves again at pH (base) | Ammonia note |
|---|---|---|---|---|
| iron(III) | `iron_iii_hydroxide` | 2.056 (-0.0097129) | stays to 14 |  |
| aluminium | `aluminium_hydroxide` | 4.596 (+0.0010898) | 9.789 (+0.0401) |  |
| copper(II) | `copper_hydroxide` | 5.420 (+0.0000664) | 13.952 (+1.3299) | yes |
| zinc | `zinc_hydroxide` | 6.907 (+0.0000742) | 13.078 (+0.2060) |  |
| nickel(II) | `nickel_hydroxide` | 7.553 (+0.0000508) | stays to 14 |  |
| cobalt(II) | `cobalt_hydroxide` | 7.682 (+0.0000820) | stays to 14 |  |
| iron(II) | `iron_ii_hydroxide` | 7.933 (+0.0002227) | stays to 14 |  |
| silver | `silver_oxide` | 8.326 (+0.0000127) | stays to 14 | yes |
| manganese(II) | `manganese_hydroxide` | 8.753 (+0.0001133) | stays to 14 |  |
| magnesium | `magnesium_hydroxide` | 9.557 (+0.0001523) | stays to 14 |  |
| calcium | `calcium_hydroxide` | 12.671 (+0.0623706) | stays to 14 |  |

Iron(III)'s solid forms in acid (its forms edge is reached with nitric acid still added: the base is negative). Copper's
dissolves again only at pH 13.95, 1.33 mol/kg of base (the engine's Cu(OH)3- equilibrium): within the bar, so the
row says so, but the shaded range reaches nearly its end; aluminium's (9.79) and zinc's (13.08) are the amphoteric
pair the puzzles read. Calcium's comes out only at 12.67, 0.062 mol/kg of base: its hydroxide is soluble enough that
most of the base goes to the water.

**Measured precipitation pH.** `data/` holds none: no source in `data/sources.json` gives the pH at which a hydroxide
comes out (the engine's equilibrium constants are measured, the edges are computed from them). So no row shows a measured
pH, and none is compared here. The chart reads one where a row of the file carries `"measured": {"ph", "ref"}` ("measured:
pH x (ref)" beside the bar; the test gives a row one); a stage that cites measured precipitation pHs adds them, and its
TDD says where the engine and the measurement differ. The engine is never fitted to them.

**What was met** is the compendium's memory (Stage 1277, `lab::compendium::Memory::met`, GAME_SPEC §13.27): the species
of each vessel the player handles (chosen, carried, grouped or paired, as each frame is taken; no wall, no trace) and of
each card they read, kept with progress as "met" (`[ids]`). The chart keeps no memory of its own (`rows_met` reads the
met species' elements, `met_formula` whether NH3 was met), so there is one "met" in chem-progress/1, as 1277 wrote it:
an older file (no "met") loads and shows no row, and is written back as it was. (Until main brought 1277, this stage
kept its own elements and species under the same key; that was dropped at the merge, and with it the meeting of what a
command names: the compendium's rule is the one.) A row is shown once its
element is met.

**The ammonia note** is shown only once the player has met ammonia (a species of formula NH3, in water or as gas): puzzle
72's "a second line that the player has not seen yet". Where the note's solid is copper's: "dissolves in much ammonia (as
its ammine)".

**On the screen.** The sixth tab, "metals": a row each, 92 px: the name (the ion's scientific name without "ion":
"copper(II)", "aluminium") bold in the accent and its solid's formula; a bar 0 to 14 (ticks at 0, 7, 14), the solid's
range shaded green from the forms edge to the dissolving edge or the bar's end, the pH over each edge to one decimal; a
note under it ("dissolves again in strong base", the ammonia note, a measured pH). Each row wholly in sight is a name
(`notebook:metal:<ion>`) whose words are `row_said`: "copper(II): copper hydroxide forms at pH 5.2 and stays solid to pH
14; dissolves in much ammonia (as its ammine)". The wheel scrolls it as the log.

**The tabs' row.** The first four tabs stand where they were (tutorials click them by name, and the verify records play
them); "reactions" (66 px) and "metals" (50 px) follow the planner, their labels at 13 px. The close button is "×" at
22 px in the middle of a 40 by 30 rect at the panel's right edge (Screen's conditions, 2026-12-25: its press area at
least 40 by 30, the drawn rect itself; "×", never a squeezed word); the accessibility tree names it "close". The test
`... at a person's pace: the notebook's close ...` checks its size, its "×" and its name, and that the hand, gliding to
it over half a second and pressing, shuts the notebook.

## Records

No save, digest or export holds the log or what was met (progress, the host's, does). No verify digest moves: the lab
is only read. The notebook's close button moved 34 px right (its middle) and is drawn "×" in place of "close": a screenshot with the notebook open
(main's `make screenshots`) would show it; none of the O4 set opens the notebook. Checked: nothing in `bench/`,
`data/times.json` or `data/pace.json` changed.
