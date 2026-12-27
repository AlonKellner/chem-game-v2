# TDD 1345: the trace film's settle

Stage 773 brought the lessons' carried films: a cake's liquor on a tip, a bed's into a dish, dried there on hot glass or
cooled in the room. Its pace (q1310, the inbox) owed the truly slower share, what each step cost over main's at the same
steps: yield about 50 G, separate 26 G, copper_cycle 178 G, demo 50 G, and alum's third part, 14x its record's longest
command. Stage 1345 pays it from the kernel, where it was spent: the step's settle of a dried microgram film.

## The cause

Replayed alone (the settlings' corpus, `chem_tool pace --corpus`, made again as `test_corpus.cpp` makes a line, the solve
on), copper_cycle's cooling dish at "Out, to cool": 0.5 g of copper under 48 ug of water, 1e-7 mol each of bisulfate,
magnesium, nitrate and chloride, four salts crystallizing from it, at the activity model's range's edge (20 mol/kg).

| What | Before | Why |
|---|---|---|
| A solve's rounds | 57 to 75 | The solve began free of the range's edge though the cell stood at it (ionic strength 0.99999 of it). The first round, the ideal slope's, took the film far past (its water up a sixth, its last sodium nitrate dissolved): the bound then held, and a score of part steps (take 0.001 to 0.3) came back, the salts leaving and joining at each rest |
| Solves a step | 16 (8 passes, a solve and a dry solve each) | Stage 256's passes go on while each crystallizes something: at the edge each freed ten quanta of the film's 1.77e6 of water, and every pass ran, every step |
| separate's dish | 30 to 71 rounds a solve | A dried dish keeps a dozen quanta of water on its salts (ions a quantum each, at the edge): the solve crawled to that speck in part steps |

## The rules (general: no experiment, species or vessel named)

1. **A round's step that would take a cell within the range past its edge is taken to the edge, and the edge holds
   from the next round** (`equilibrium.cpp`, `open_from`: the point found by halving the step, `TO_EDGE` 40 times). The
   rounds' slope is an ideal mixture's; at 20 mol/kg the coefficients turn faster than it says, so a full step from a
   film just inside the edge went far past. With it, two smaller rules of the same hold: the edge binds only past it by
   more than the numbers can tell (`EDGE_NOISE`, 1e-12 of the range's sums: a cell let go at the edge stands at it to a
   part in 1e16, either side, and bound again at once on that noise), and a solid joining at rest lets the hold go
   where its multiplier pulls the other way (a film held at the edge while its salt joins, its water fixed, as the dry
   solve's is, otherwise crawled). A first try, beginning a solve held where the cell met it at the edge, kept a salt
   film in dry air from crystallizing (`test_alum.cpp`, Stage 256's): the dry solve's answer lies inside the range.
2. **The dry passes end when a pass moves the cell by no more than the step guide's floor** (`settle_cell`): a pass whose
   dry solve and solve moved no species by more than GUIDE_FLOOR of the cell's matter, or GUIDE_QUANTA, is the film drying
   slower than passes can help; the next step's settling takes it on. Ended as the passes' last two end them: at the
   edge still, the solvent and its salt together first (Stage 563's `boiled_out`), then a solve (below, "Puzzle 71's
   brine").
3. **A speck of liquid with ions in it, fewer quanta than GUIDE_QUANTA, is left to the step's own settling** (a reaction
   at a time, to its quanta), as Stage 560 leaves a speck of mixed liquid: no solution the activity model can say. A speck
   of a liquid and neutral solutes alone is solved: the model says it, and its solve takes its last quanta whole (below,
   "A puddle's last quanta").

### A puddle's last quanta (test_puddles)

Rule 3 as first written took every speck, ions or none, and test_puddles' dry-air acetone puddle ("puddles: an acetone
puddle, thin as it spreads, ... in dry air it is gone within the hour ... (Stage 350)") was gone at 4200 s, not by 3600
(773: 3000 s). The puddle's cell is its liquid alone, on the plate, with no glass or salt to hold heat, and the acetone
held 56,800 quanta of carbon dioxide dissolved from the room's air. Under 1000 quanta of acetone, a reaction at a time,
the carbon dioxide came out into the puddle's own cell (56,799 quanta of gas), the speck stood at 235 K, 57 K under the
room, and its acetone left only as its vapour diffused away, 3 to 5 quanta a step; its last quantum, with a quantum of
carbon dioxide dissolved in it, stood from 3000 s to 4200 s. The solve takes the same speck whole: its liquid gone at
once, the puddle with it. Rule 2 was not it: with rule 3 off and rule 2 on, the puddle was gone at 3000 s as on 773.

The mend is rule 3's ions: the reason the rule gives, a solution the activity model cannot say, is a solution of ions
(the model's range is an ionic strength; a dried dish's film, its ions a quantum each, is at its edge). A liquid with
neutral solutes alone (acetone and its carbon dioxide, water on salt that has not dissolved) is said, and solved as
before. The puddle is gone at 3000 s again, at its coldest 19.94 C as on 773.

A film whose air holds a gas that dissolves in it (X2, Chem's Stages 830 and 890: "a film dries out whether or not the
air over it holds a gas that dissolves in it") is not on this branch; its alum film, built here with carbon dioxide in
place of oxygen (0, 20 % and all of the air), dried at the same step and gave up as many solves with rule 3 as without it
(348 to 426 s, 38 to 167 given up, by the liquor's amount and the gas, each case the same to the step and the solve
either way), and its carbon dioxide left it to the quantum.

## Gate on main's merge (1533)

The gate on 21b0ea7f2 (run 51881679317) failed three lab_tests entries, each main's new work meeting 773's or 1345's.

### lab_tests.puzzles_1320.1: puzzle 71's brine (mended)


Merged with main (Stages to 1533), puzzle 71 ("puzzles: 71, the base that leaves ... (Stage 1320)",
`test_puzzles_1320.cpp`) kept 0.45 g of its 1 g of sal ammoniac boiled dry, not over 0.5 g (main: 0.80 g, Stage 1320's
figure). Its cup, 3 g of salt and 1 g of sal ammoniac in 30 g of water at the burner's 0.12, ran as main's to 1.13 g of
water (550 s). There, on main, the water went to 0.51 g in the next 10 s at 115.8 C, 0.46 g of the sal ammoniac
crystallizing, and none was left by 580 s. Here the brine stood at 0.95 g of water at 185 C (195 C at its hottest, the
burner off), its ammonium dissolved at some 18 mol/kg, and lost a third of it as ammonia and hydrogen chloride (Stage
1364's) until it crystallized at 92 C, 720 s; its last 0.2 g of water stayed. With rule 2 off it ran as main's to the
quantum's share (0.9605 g at 1770 s); rule 1 off changed nothing.

The cause: each pass at the edge crystallized a trace alone, so a pass moved the cell by less than the floor and the
passes ended. On main the passes went on to their last but one, which takes the solvent and its salt together at the
edge (Stage 563's, for "a trace alone each pass") and so boils the brine's water out with what crystallizes from it;
broken off first, no step did, the brine held its water, and the burner's heat went into it. The passes now end as their
last two do: at the edge, the boiling out once, then a solve. Puzzle 71 keeps 0.80 g (2.94 g of salt, no water), main's
trajectory within 0.1 mg of sal ammoniac. A trace crystallizing at the edge each pass is any brine boiled to its last
gram, not this puzzle's alone.

Confirmed remotely (run 51888613652): test_puzzles_1320.cpp's four cases pass. Locally, chem_tests' film settle, guide
and corpus cases (7) and alum's (3) pass with it.

### lab_tests.ui.9: the demo played with the pointer (half mended, left)

"not on the screen: panel:tip:copper_sulfate_pentahydrate", at the crystals tipped from the flask onto the crucible.
Main's Stage 1511 gives a vessel holding more than one solid one tip chip, "the solid" (a hand cannot pick one solid out
of a mixed heap). This walk boils the flask on toward dryness and its flask holds 8.86 g of the pentahydrate with 0.60 g
of the trihydrate and 0.52 g of the monohydrate, so the walk now clicks `panel:tip:solid` (the tutorial's flask holds
the pentahydrate alone, and its own play, naming it, passes). Mended.

Left: the walk then fails its drying, `watch(crucible water < 0.005 g, 6 h)`. The cake (10.24 g of the pentahydrate once
the lower hydrates take up its liquor's water in the first hour) dries to 6.2 mg of water at 2.5 h and stands there:
5.69 mg at 3 h, 5.74 mg at 6 h, 20 C. What holds it is the acid the three washes leave: 4.1 mg of hydrogen sulfate ion,
0.05 mg of hydrogen ion, 0.28 mg of sulfate, some 4.4 mg as sulfuric acid, at about 43 % by mass with that water, as
sulfuric acid stands in the room's air. Physical, to all appearances: a hygroscopic acid's water, not a film the rules
keep. Before 1511 the walk tipped the pentahydrate alone (8.86 g), leaving 1.1 g of the lower hydrates in the flask;
the cake is now some 15 % larger, keeps that much more liquor, and so more acid. 773's own figure for this walk was not
measured here (likely just under 5 mg). Not mended: the 5 mg limit is 773's, set before these numbers; widening it, or
judging "dry" by the water no longer falling, is the owner's call, not made after seeing them.

**Answered (question 1623, the user, 2026-12-26: A).** The limit stays 5 mg; the walk boils its flask down as the lesson
does ("boil it down, not dry": under 12 g of water, where it boiled on to 10 g), so the flask holds the pentahydrate alone
and the walk tips it by name, as the lesson's own play does. Its cake then dries under 5 mg within the walk's 6 h (ui.9
passes on the runners, run of stage-1345 at c97141a772 with this change).

### lab_tests.author.1: lab.json's bath (not mended: for the owner, q1452's question)

The bath's rows (chloride 0, now 1.4e-11 mol; hydrogen ion +7e-12; bicarbonate -7e-12; carbon dioxide +6e-12) are
14 quanta of hydrogen chloride dissolved in its 60 g of meltwater, the bicarbonate taking half its hydrogen ion: the
same as Stage 1364's limewater on lab.json. Every one of lab.json's 57 items is a supply, so the arranged bench's copies
are each made alone (no acid vapour in their air), while the bench written as items and opened again opens them
together, beside the strong hydrochloric acid's 0.0113 mol of hydrogen chloride, and its bath and its limewater draw it
in as they open (bath 1.4e-11 mol, limewater 1.07e-10 mol; the wash water under the test's two units). Over the
bench's items the chloride is 4.35107107613 mol arranged and 4.351071076251 opened again: 1.21e-10 more, the bath's and
the limewater's exactly; the bottles' own the same in both, each lab conserved. It came in with the air the opening
gave them, not from nowhere, and main's lab.json had no bath (773 brought it), which is why it meets 1364 here. The
user's approval for the limewater (q1452, part 2) covers that test alone, so the bath is not left out of the
comparison here: whether it may be is the owner's question.

**Answered (question 1623, the user, 2026-12-26: yes).** The bath is held to its own source as q1452 holds the limewater:
the comparison leaves both out (`test_author.cpp`, `unlike`'s items left out a set). lab.json was not lost in main's merge (773's suction
flask, crucible, bath and wash are there).

### A card gone since the last paint (mended)

A screen hover fix ships in Stage 1345 (found by Stage 773's yield lesson after main's merge): a card or bar left from
the last paint counts for the hover only while its item still has a card, so a burner's card painted earlier no longer
takes the hover of a dish carried to the balance, nor the click there (`test_booknotes.cpp`, "booknotes: a card gone
since the last paint takes no hover: ... (Stage 1345)").

## Why GUIDE_QUANTA is below every reading (rule 3; the inbox's q1392)

A speck is a liquid of fewer than 1000 quanta: 1e-9 mol, of water 18 ng and 1.8e-8 mL. What its solve could move is
bounded by the speck itself: its liquid, and what the liquid can hold dissolved at the activity model's edge (20 mol/kg:
at most 3.6e-10 mol of a salt in 1.8e-11 kg of water, of the heaviest formula the lessons crystallize, alum's 474
g/mol, 1.7e-7 g). Whatever the skipped solve would have done is so bounded, and each reading's resolution is taken
from `data/instruments.json` and `data/glassware.json`.

| Reading | Resolution | What a speck's settle can move it by | Margin |
|---|---|---|---|
| Mass, analytical balance (`balances.analytical.readability_g`) | 1e-4 g | the speck's whole matter, 1.9e-7 g (18 ng of water, 1.7e-7 g of salt) | 500x |
| Mass, top-loading balance | 0.01 g | the same | 5e4x |
| Volume, the finest graduation (`graduation_ml`) | 0.1 mL | 1.9e-7 g at the least density of the table's liquids (0.5 g/mL), 4e-7 mL | 2.5e5x |
| Level a vessel shows | the screen's drawing of it | 4e-7 mL in the narrowest vessel, a 15 mm tube: 2 nm of level | under any pixel |
| Temperature, thermometer (`thermometer.resolution_c`) | 0.1 K | its heat: the speck's water evaporated (1e-9 mol x 44 kJ/mol, 4.4e-5 J) and its salt crystallized (3.6e-10 mol x under 100 kJ/mol, 3.6e-5 J), 8e-5 J, into 1 g of glass (0.8 J/K, lighter than any vessel): 1e-4 K. At 1000 kJ/mol for all of it, 1.3e-3 K | 1000x (75x at 1000 kJ/mol) |
| Pressure, the gauge (`gauge.resolution_kpa`) | 0.1 kPa | none: a sealed cell is never solved (rule 3 is in the open cell's solve). Were it, 1e-9 mol of vapour in 1 mL at 300 K, 2.5 Pa | 40x |
| pH (`ph_meter.least_ml`), conductivity (`conductivity_meter.least_ml`) | read a liquid of 0.05 mL or more | the speck is 1.8e-8 mL: the meters read nothing (Stage 256: "a film reads nothing") | not defined |
| Absorbance, spectrophotometer | a cuvette's solution, its 15 mm beam through it | a dried dish is no cuvette | not defined |
| Refractive index, refractometer; density, density meter | two or three drops of 0.05 mL; 2 mL drawn by its pump | | not defined |

The test (`native/tests/test_film_settle.cpp`, "film settle: a speck of liquid under GUIDE_QUANTA, its solve skipped,
reads as the full solve of it to every reading's resolution ... (Stage 1345)") makes five specks in a rigid dish open to
the room, as the corpus makes a cell again: separate's dried dish at "Out, to cool" (copper oxide, its sulfate's three
hydrates, 12 quanta of water, ions a quantum each), a speck of saturated brine on salt, a speck of water on salt in dry
air, a speck of acetone holding carbon dioxide in dry air, and a speck of copper sulfate's solution on its crystals. Each
is settled by the simulation, solving on, and held:

- where it holds ions, to no solve taken (`Simulation::solved` and `unsolved` nought), and a solve taken with 2000
  quanta more water; where it holds none (water on salt, acetone and its carbon dioxide), to its solve taken;
- to the full solve of the same state (`settle_open` with the simulation's equilibria, as `test_equilibrium.cpp` takes
  it): the solids', the liquid's and the gas's mass to the analytical balance, the liquid's volume to a graduation, the
  temperature to the thermometer, each under a hundredth of its resolution; the energy to the quantum.

The four specks with a solve's answer settle to it to the quantum (0 quanta apart; both moved the same species).
For separate's dish the full solve gives no answer ("no activity for hydrogen_ion": the activity model has none for a
dozen quanta of water and its single ions), so its step's own settling took it before this stage too. The second case
is the comparison's self-test: the copper sulfate speck's settled state with a tenth of a milligram of salt more is told
apart by the solids' mass, and with its energy 0.2 K's worth more, by the temperature.

## Figures

`chem_tool pace ID` at the 10x cap, in instructions (G); main's record is `data/pace.json` on main. The truly slower
share (b) is what a run cost over its samples at main's cost a sample (main's work over its samples): the longer lesson's
samples at main's pace are (a), unchanged here.

| Experiment | main's record: work, longest sample | 773 at the gate (q1310) | 773 with its trace rule | 1345 | (b): 773 at the gate, 1345 |
|---|---|---|---|---|---|
| yield | 7.5 G, 0.59 G | 106.6 G, 30.6 G | 71.1 G, 8.43 G | 56.2 G, 6.52 G | 81.4 G, 31.8 G |
| separate | 4.2 G, 0.58 G | 42.2 G, 2.88 G | 42.2 G, 2.88 G | 21.5 G, 1.13 G | 24.0 G, 3.3 G |
| copper_cycle | 27.9 G, 5.11 G | 197.1 G, 23.6 G | 211.8 G, 22.7 G | 88.0 G, 5.68 G | 124.0 G, 15.0 G |
| demo | 31.1 G, 1.05 G | 91.5 G, 2.77 G | 91.6 G, 2.77 G | 92.1 G, 2.79 G | 33.3 G, 33.9 G |
| alum | 365.2 G, 4.41 G (233 steps) | | 435.4 G, 63.2 G (1531 steps) | 403.4 G, 56.0 G (1514 steps) | |

With rule 3's ions (the puddle's mend), separate's and copper_cycle's figures stand: separate 21.4 G, its longest sample
1.13 G (157 steps); copper_cycle 87.9 G, 5.66 G (663 steps). Their specks hold ions, and are skipped as before.

copper_cycle's longest sample is main's own again ("It turns black", 5.68 G against 5.11 G): its cooling dish's worst
sample (+420 s), 22.7 G, runs at 31 lab seconds a CPU second against 5.4, some 4 G, the settle still most of it (63 %):
the film's few rounds a solve, a step. separate's cooling dish runs at 120 to 180 lab seconds a CPU second against 43.

## What is left

- **demo** is no film's: its samples run at the cap, each step's cost half again main's in the lab (`lab` 40 % of a
  sample against main's 30 %): the bench's four new things (the suction flask and its pump, the crucible, the ice bath,
  the wash) are stepped every step. A lab stage's, not the kernel's.
- **yield**'s pour (379 steps a sample against main's 85) is the hot beaker's wet bed: its temperature and the funnel's
  water hold the step, real transients of 1167's kept liquor on hot gauze.
- **alum**'s burner step (1514 steps against the record's 233) is held by the step guide, not the settle: the dish's
  carried acid liquor, 15 mg of water on a gram of alum (a quarter of its matter, no trace), heated fast; the guide holds
  each species of it by its own share, and its aluminium hydroxo ion (172 quanta, 5e-6 of its aluminium) and hydrogen
  ion, set by the solve again every step, hold it most (960 and 161 of 1514 steps). Measuring a species the fast solve
  sets by its components' share would free it; that changes the guide for every solution (a titration's pH is such a
  species), a stage of its own.

## A species' own slope, credited by its own move (after main's Stage 1393; Chem's rule, 2026-12-26)

Main's Stage 1393 steepens each species' slope in the joint solve by its activity coefficient's own slope, read by a
secant: the activity's non-ideal change over its amount's. Merged into 1345, separate's dried dish (`film_settle.1`)
gave no answer: "the rounds take next to nothing of their steps". Traced on a runner (CHEM_EQ_TRACE, the round's
`stiff` beside each step):
- round 3 read a hydrogen ion of 6e-19 mol at a slope of 6.1e5 and a copper hydroxide ion at 2.8e6, across a step
  that was not cut at the edge: the sulfate rose from 1e-21 to 2e-9 mol between the readings, and the trace ion's
  activity turned with that ionic strength, which the secant gave to its own amount;
- by round 13 the hydrogen ion was at 1e-110 mol and carbonate at 1e-88; their steps of 1e5 in the logarithm held
  every round's take under 2 / most, about 1.2e-5, and from round 14 the steepest slopes were kept (their moves under
  SECANT_LEAST), so the rounds crawled to their last.

A trace's true own slope is its amount times the excess's second derivative, nought with it. So the slope read is now
credited by what the species' own move did to the ionic strength over the same two readings:
- an ion: z² |Δn| over Σ z² n of the liquid's ions;
- the solvent: |Δ ln n|;
- a neutral solute or a gas: none.

The credit is that share over the largest such move in the cell. It is measured against the largest mover, not the
total, because a film's main ions move together and keep 1393's damping together; a trace keeps next to none. No tuned
number. A kept slope keeps its credited value. Stage 1577's temperature rule and SECANT_LEAST are as they were.

This is an approximation of the diagonal. Stage 1589 brings the excess's exact second derivatives; T-CORE-6 can take
the slope from them, and the secants go.

The limits were set by Chem before any run:
1. `film_settle.1`'s cell comes to rest, as a test that failed first (it failed at 60c8f39e3, run 51984885242).
2. Puzzle 40, `test_residue_dries` and sulfate's settling cells pass unchanged.
3. No cell newly without an answer.
4. Sulfate's pace no worse than 1393's record.
5. Every digest moved outside 1345's own experiments listed.

The gate on c83c06ef6 (run 51989434598) does not judge them: its build stopped at the quick checks (alum's pace
points), so no test shard ran, only 168 entries and 16 of verify_golden (Chem's reading). Of those, the sessions'
replays (`chemsim_run`, `chem_tool_tables_in_play`, `pressure_session`) differ by some 1e-5 of a reading. Limits 1 to
3 and 5 are read by runs of their own filters, below.

Yield's step 14 (most_steps 648 against its record's 85) and demo's 10,279 steps against 6,433 were already so before
this rule, from 1393's merge (run 51967653503). They were first owed to Speed. The inbox withdrew that (2026-12-26):
a rise of four to eight times is a fault to find first. Both were found, below ("Yield's step 14, traced").

### The edge's hold let go at the crawl's end (Chem's case, 2026-12-26)

With the slope rule in, the dish still gave no answer, and its trace (with the rule) showed why:
- the cell is held at the activity model's edge from its first round, and from its third round the hold pulls the
  other way (x at the edge -45, -46 by round 10);
- the hold is judged, and let go, only at rest, and rounds of part steps (each 4.7e-4 of its step, 8.3e10 quanta) never
  come to rest;
- so CRAWL ended the solve.

Now at the crawl's end, a cell held where its hold pulls the other way is let go once, and the rounds go on. A second
crawl ends the solve as before.

Tried on the runners, each with every chem_tests case and the release counted:

| Version | film_settle.1 | chem_tests | Releases |
|---|---|---|---|
| Release and slope rule | passes | 836 of 836 | once, the dish (T 312.495 K) |
| Release alone | fails: released at round 28, then crawled again | 835 of 836 | once |

Only the two together close the dish, so both stay. The release fires nowhere else in chem_tests: no cell that settles
today goes another way. The second variant Chem agreed beforehand (the amounts taken back to the round the hold was
taken in) was not needed.

### Yield's step 14, traced (Chem's questions, 2026-12-26)

Traced on a833b3e9f with the guide's trace (`CHEM_GUIDE_TRACE`), the beaker's energy by process
(`CHEM_DEBUG_CELL=beaker`) and scratch prints of each solve, never committed. The pace runs were made on the Mac, since
the runners refuse pace.

The worst sample is step 14's first 10 lab seconds, 648 steps, and step 13's pour is still running in it:

| Window (s) | What | Steps with the slopes | With every slope held at 1 | Limited by |
|---|---|---|---|---|
| 168.7–170.0 | 75 g of liquor at 363 K | 54 | 54 | copper_oxide |
| 170.0–174.7 | the pour | 86 | 86 | copper_oxide |
| 174.7–178.7 | the cake after it | 510 | 241 | the beaker's T (364; 141 at 1), pinned 44 |

- **The cake's 510 steps are 1345's own.** The pour leaves 0.22 mmol (3.9 mg) of liquor in the cake, on a floor at
  473 K fresh off the burner. On main the pour leaves no liquor.
  - It flashes off in about 0.5 s (settling up to 477 W).
  - The cake then cools by about 7.7 K/s.
- **All 717 of the beaker's solves there converge** (at most 34 rounds, median 18). Their T is smooth from 176.8 s;
  before that, a step's two solves are its floor heat in and the flash's latent heat out.
- **The slopes' 510 are the honest count.** With every slope held at 1, 120 of 169 solves give up ("no rest in 64 rounds
  of the same phases"), leaving T standing. That is where the 241 come from. Where the two runs first part, both
  answers are the same to the last digit, with the same entropy gained; only the rounds differ (3 against 5).
- **The exchange's 262 W is no heat.** It is the steam's enthalpy, formation included: 1.04e-3 mol/s, 19 mg/s, against
  Chem's 9 to 15 mg/s by hand, and held to the dry wall's gain of water. The 264 W in is the floor at 536 K through
  G 1.42 W/K.
- **Chem's own finding, not 1345's:** after 174.72 s the floor counts no bed under the cake (the bare branch,
  0.012 W/K).

Demo's step 39 on a833b3e9f: its worst sample is 374 steps, its record's own, with 6292 steps over 73 of 76 samples
against 6433 whole. The 10,279 were measured before the release.


### Main merged by hand (Stages 1589, 1593, 1600; 2026-12-27)

equilibrium.cpp takes main's layout (Stage 1589's `detail` namespace) and keeps 1345's EDGE_NOISE and TO_EDGE in the
solver's constants. The settling still goes through `open()`, the rounds that 1345 changes; 1589's `settle_by_slopes`
does not reach them (Chem's pre-check). known_wrongs.json keeps both sides' rows. On the merged code with 1600, the
corpus, film_settle, equilibrium, equilibrium_solve and residue_dries pass (28 entries), so the corpus needs no new lines.

### copper_ore: a filtered solid now stays wet (Chem's word, 2026-12-27)

Stage 1548's copper_ore lesson, from main, waited for its funnels to hold under 0.3 g of water. Under 773 the sand and
paper keep their pores' liquor, 1.127 g, so the wait never ended.
- Its two funnels now wait on 773's own `"drained": true`.
- Its copper then came off the paper wet and weighed 0.5247 g against the truth's 0.4794 g.
- By Chem's word the copper is now washed on its funnel (two new steps after "Until it has drained"). It then dries in
  a 110 C oven as yield's (yield's steps 20 to 22, the oven added to the bench), cools, and is weighed on the tared
  balance. Room air would have taken 3.4 h of lab time.
- It weighs 0.4714 g of copper: within the report's tolerance (0.01 g of 0.4794, unchanged), and 8 mg under main. That
  is the copper in the liquor the first funnel's sand keeps (Chem's estimate by hand: about 7 mg).

### Alum's and ammine's drying on the suction: 773's air

In alum, the cake starts step 19 ("Dry on the suction") as main's does (4.227 g ethanol, 0.991 g water, 13.74 C). It is
dry 3560 s sooner and colder at the end (11.4 C against 14.6 C). Ammine's step 22 has the same signature.
- **Not the solver.** Every solve of the cake settles on both sides: 73,485 on main and 52,162 on 1345, none failed.
- **The cause is 773's suction air.** It replaced main's frit water chart scaled by viscosity with the frit's measured
  dry-air chart, capped by the pump's free-air flow (sources.json: ROBU's chart, BRAND's water jet pump).
- **By hand,** for the source's 30 mm disc (7.07 cm2): main's air is about 1.0 L/min, and 773's is the pump's 6.67 L/min
  (the frit would pass 19). That is some 6 to 7 times the air, and the cake dries 1.4 times as fast, because it cools
  more and its vapour falls.

Left (no change of code here; Chem, 2026-12-27): the law takes the smaller of the frit's flow at the full 0.85 bar and
the pump's free-air flow, but both cannot hold at once, since a pump that passes its free-air flow has no vacuum left.
Balanced, the frit's 22 L/min a bar against a pump whose flow falls with the absolute pressure at its inlet gives about
0.23 bar and 5.2 L/min where the law has 6.67: some 30 % too much air. That pump line is an estimate, since the source
gives only the free-air flow (400 L/h) and no curve. A small later stage.

### Puzzle 55a's water: `free_ml` (Puzzle's goal, changed with Puzzle's word, 2026-12-27)

Stage 1606 (main, 12-26) gave each of 55a's five goals a term, water at most 1 g on the handed-in item (puzzle 71's
`base_leaves` allowance), so a cup handed in whole is not met; its TDD left "whether a filtered cake's water stays within
it" to the runner. Under 773 a filter paper keeps its pores' liquor: the five funnels handed in 1.30 to 1.39 g each, every
solid there in full and alone, and all five goals failed (puzzles_1585.1, .2, puzzle_solutions.1; kernel-check run
52049470216, 378 entries, these 3 failed).

Chem proposed and Puzzle accepted: the term reads the liquid over what the item's paper, its residue's pores or a settled
bed keep, the very figure 773's `drained` reads (`kept_ml` in conditions.cpp, one function for both, and the drop at a
tip, 0.1 mL), as a new item quantity `free_ml` (GAME_SPEC §13.3); each goal's clause is `free_ml at most 1`, the number
unchanged. A goal has no "or" and no flag term, so `drained` itself could not stand in it.
- A 20 g cup handed in whole: some 20 mL free, refused (1606's test, unchanged).
- A cup poured off its settled bed: its bed's pores kept, met (1606's test, unchanged).
- A funnel lifted off with its liquor still on the paper (37 g): refused; the same funnel drained, 1.3 g in its paper: met
  (a new test).
55a is the only bench whose goals read `free_ml`.
