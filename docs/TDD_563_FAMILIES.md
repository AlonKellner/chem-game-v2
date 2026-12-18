# TDD 563: what dissolves comes back, and what gives a proton gives it (Stage 563)

T-GEN-4 (`docs/roadmap/GENERAL_LAWS.md` §3.3, families I); R-GEN-1. GAME_SPEC §8. On Stages 539 (salts on demand), 525 (cost by
what a cell holds) and 552 (activity models).

**In short:** a solution of potassium nitrate boiled down never dried: it ended as a liquid at 574 °C. Most soluble salts had no
solid, iodine crystals did not dissolve, and nickel's, zinc's and iron's salts did not make water acid. Each now has one short
measured row, and its reaction is made with the table. A solution boiled down is dry crystals at its end.

## 1. Why

What the table holds at 6f6945424 (251 species, 146 listed reactions, 23 made):

| Family | What is there | What is missing |
|---|---|---|
| Dissolving and coming out | 18 cations by 19 anions: some 45 pairs have a solid | nitrates (none has one), most chlorides, iodides, acetates; magnesium's, zinc's, iron's, nickel's, cobalt's, manganese's and sodium's sulfates; chromates, permanganate, thiosulfate |
| A molecule dissolving | carbon dioxide, ammonia | iodine, from its crystals and its vapour; oxygen, nitrogen, hydrogen, methane |
| Giving a proton | 27, and the hydrolysis of copper, iron(III) and aluminium | the hydrolysis of iron(II), nickel, zinc, cobalt, manganese, magnesium |

**A solution with no solid never dries.** 20 g of water and 4 or 5 g of a salt in a 50 mL beaker on the burner (its gas a tenth
open), 24 minutes, and as long again with the burner closed:

| Salt | Before | Now |
|---|---|---|
| Potassium nitrate | 4.8 mL of liquid at 574 °C | dry; 2.4 mL of crystals |
| Calcium chloride | 10.2 mL of liquid at 558 °C | dry; 2.9 mL |
| Iron(II) sulfate | 3.8 mL of liquid at 566 °C | dry; 1.4 mL |
| Silver nitrate | 2.9 mL of liquid at 580 °C | dry; 1.2 mL |
| Magnesium sulfate | 5.9 mL of liquid at 567 °C | dry; 2.2 mL |
| Potassium iodide | 2.9 mL of liquid at 579 °C | dry; 1.6 mL |

The lab's time for it is about the same either way (0.7 to 1.5 s each).

## 2. What decides

**No solid on an estimate alone.** `GENERAL_LAWS.md` §3.3 proposed a solid for every pair of ions, taken only where it is
supersaturated past its estimate's error. Stage 519 measured that error: eight powers of ten in root mean square. Silver chloride
comes out eleven powers too soluble. A margin of eight powers lets no true precipitate through; a smaller one makes solids that
do not exist. So a salt has a solid where its solubility was measured, and the trust page says which pairs have none.

**A soluble salt is given by its solubility, not by a constant.** A pack's author finds "38 g in 100 g of water", not log K. The
constant follows: what makes the solution saturated, by the game's own activities, at the measured molality. Where the game's
activity model is good, it comes out as the published constant:

| Salt | mol/kg at 25 °C | log K made | Published (`pitzer.dat`) |
|---|---|---|---|
| Epsomite, MgSO₄·7H₂O | 3.0 | −1.876 | −1.881 |
| Mirabilite, Na₂SO₄·10H₂O | 1.97 | −1.219 | −1.214 |

Where it is poor (iron(II) sulfate has no Pitzer pair: −3.63 made, about −2.2 published) the constant takes up the model's
error, and the salt still dissolves as much as it should.

*(The molalities above are round textbook values, to try the method. Each salt's is read at its source, with its curve by
temperature, before it goes in: §6, 563.2.)*

## 3. The scope

**This stage:**
1. **A salt by its solubility:** `dissolves` takes its molality at saturation by temperature in place of `log_k`. Its enthalpy
   and entropy follow from the curve.
2. **The soluble salts of a first year's shelf,** as many as have a source that may be used.
3. **A molecule that dissolves:** the same short row for a solid or a gas that goes into water whole. Iodine, from its crystals
   and to its vapour: so it dissolves in water a little, and in potassium iodide a lot.
4. **An acid by its constant:** a short row that makes the proton's transfer. The metal ions whose hydrolysis is missing.
5. **A listed reaction overrides its twin,** as in Stage 539.

**Not this stage, and why:**
- **Air dissolved in water** (oxygen, nitrogen). The row of 3 would do it, but it would put two more species in every vessel
  open to the room, and so move every record and cost every step. It is a stage of its own.
- **A hydrate losing its water as it is heated,** but for those listed: it wants a default rate (T-GEN-5). Until then a dry
  hydrate stays one.
- **Crystal rates of each salt's own:** T-GEN-5. Here each takes the rates the listed soluble salts already share, so a solution
  can stay supersaturated and crystals take their time.
- **A salt that melts** when it is heated dry.

**Δ.** Any experiment that concentrates one of these salts can move. Each reading beyond its instrument's resolution is brought to
the user before a record is made again.

## 4. The risks, to look at first

- **The order as the table is read.** The constant needs the activity model, which needs the table. The table without the new
  salts is enough: a solid has no part in a solution's activities.
- **Two solids of one salt** (a hydrate and its dry form) must cross where they are known to: sodium sulfate at 32.4 °C.
- **Alum and the bell jar:** pace, and alum's records, which sit near knife edges.
- **The solutions the game already dries** (copper sulfate's, alum's) keep their listed kinetics.

## 5. Found

- **Hot, strong solutions are past what the activity model was fitted to.** Each point of potassium nitrate's curve gives a constant
  of its own. To 25 °C they agree with its measured heat (34.9 kJ/mol): log K −0.652 at 0 °C against −0.676. At 60 °C, where
  water holds some 10.5 mol/kg, the curve gives 1.35 against 0.53. The pair was fitted to 3.8 mol/kg and has no terms by
  temperature. A crystal bent to that curve has an entropy under nought, and the reader refuses it.
- **So the crystal keeps its measured heat and its solubility at 25 °C, and the hot end is the pair's to mend:** its terms by
  temperature, calibrated on the curve, for the salts whose curve is missed by much (potassium nitrate first: its curve is a
  first-year experiment).
- **The data's generator now holds the thermodynamics** (it must know the activities to make a constant). It writes a file only
  where it changes, so an edit to the thermodynamics that moves no table rebuilds nothing that reads one.

- **Iodine dissolving showed a path that was there before it.** A stoppered flask of iodine standing in a hot bath lost some
  0.02 mmol of 3.94 in 80 s to the bath, its nitrogen none (the same on Stage 554's build). Iodine frosted on the inside of a
  ring was given off on its outside: one cell holds a ring's glass and what lies on both its sides. The bath's water now takes
  that iodine up and colours. Stage 441's "wet face" closes the path (only the side that laid it gives it back): nothing is
  added here, and `test_iodine_lab`'s row through the bath (0.806 for 0.85) is read again once 441 is merged.

- **A solid was not enough: the last water was held by the model's edge.** No reaction takes a solution past an ionic strength of 20
  (Stage 85). Hot potassium nitrate is more soluble than that, so it was never saturated there, and 2.5 g of water stood in it at
  574 °C. A salt and the water its ions hold now leave together, where the two together gain (GAME_SPEC §8, A solution dried out).
  Moving the edge out to 60 was tried instead: 0.8 g of water was held at 60 as it had been at 20.
  First each extent was solved for and the solve's answer kept: it gave up on most, and silver nitrate, whose oxide comes out by a
  trace each pass, kept 0.9 mL. The salt and its water are now written down with no solve, the cell at the edge before and after.
- **X3 asked more than a film can give.** It allows "a quantum's rounding" past the range and took that for a part in a million:
  a film of 16,490 quanta of water stood a part in 43,000 past it. It now allows a quantum of the liquid the cell holds.
- **An edge for every pair was tried and taken out.** A fit read past its end goes wrong: magnesium sulfate's monohydrate reads a
  hundred-thousandth saturated at 100 mol/kg. With every pair's terms ended at I = 60, water's activity turned up again there, and
  white copper sulfate no longer dissolved: the stronger solution read the less saturated. With the salt and its last water leaving
  together no film passes I = 20, and nothing needs that edge. Five pairs whose fits end early keep one at 10 (`held`).
- **Iodine crossed its film as itself alone,** and so went into potassium iodide no faster than into water. It now crosses as
  triiodide too: fifteen times as fast in 0.12 mol/kg.
- **First crystals went with the water's mass,** next to none in a nearly dry film. They go with the dissolved matter's where that is more.
- **In water, heaped and stirred:** potassium iodide to 8.59 mol/kg at 19.7 °C (8.67 measured at 20), sodium nitrate to 10.1 at
  19.1 °C (10.3 at 20), ammonium nitrate cooling its water from 25 °C to 2.
- **The readings that moved,** approved by the user (2026-12-17). 82 of 88 experiments hold within their instruments' resolution;
  six move beyond it, every report's result as it was:

  | Experiment | Reading | Before → now | Resolutions | Why |
  |---|---|---|---|---|
  | galvanic_cell | zinc beaker pH | 6.15 → 5.52 | 63 | zinc's hydrolysis (ZnOH⁺) |
  | activity_series | zinc sulfate pH; iron(II) sulfate pH; four tubes | 6.09 → 5.58; 5.96 → 5.75; 5.50–5.92 → 5.48–5.71 | 51; 21; 2–35 | the hydrolysis of zinc and iron(II) |
  | density_column | dichromate dye pH | 3.42 → 3.94 | 51 | K–Cr₂O₇'s pair, calibrated on its solubility |
  | lechatelier | chromate pH | 9.00 → 9.08 | 8 | K–CrO₄'s measured pair |
  | copper_cycle | first beaker pH; its conductivity; three temperatures; water and sulfate | 4.64 → 4.48; 143.5 → 145.0 mS/cm; ±0.21 °C; ~0.01 g | 16; 2; 1–2; 1.2 | Cu–NO₃'s measured pair |
  | redox_titration | iron(II) solution conductivity; its HSO₄⁻/SO₄²⁻; iodine solution conductivity; water | 171.3 → 164.5 mS/cm; 12.5/4.9 → 13.2/4.2 g; 29.5 → 30.6 mS/cm; ≤ 0.05 g | 8; 68; 8; 1–5 | Fe–SO₄'s measured pair; triiodide now carries current (it had no diffusion coefficient) |

- **Capillary's pace** (`data/pace.json`, found by the commit gate): its beaker's dye is permanganate, and the tubes' films, the beaker
  taken away, now dry to potassium permanganate crystals. 431 steps for 369 (the most in a sample 152 for 127); at 100x's cap 316
  for 250. Its row made again from two surveys (`check_pace.py --update`); every other experiment's steps as they were.
- **Redox titration's pace at 100x's cap** (found by the train's full gate): as the permanganate goes into the flask (step 15)
  its sample takes 99 steps for 76, and runs 131 lab seconds a CPU second for 162 (Stage 568's build, main without this
  stage), the equilibria 29 % of it: the triiodide and the bisulfate's split it now settles. Some 98x to 100x with the steps on
  their own thread, from above 100x; 711 steps at 100x's cap for 663, the 10x pace as it was (1,937 steps, at most 104). Its
  row made again from two surveys. Alum's four parts' points taken again on main's merge (`make pace-parts`), their steps as
  they were.
- **The settlings' corpus** was harvested again as Stage 427's was (`tools/corpus.py --to ammine=21`, the plays on the runners, the
  sample selected here): 1,534 lines from 82 experiments, 1,373 open. The solver answers 1,360 of them, 901 within 2 quanta
  (66.3 %, 65.0 % before); of the 13 it does not, none holds a species of this stage.

## Open

- **A solution left to cool by itself crystallizes slowly.** 80 g of potassium nitrate in 100 g of water, cooled from 70 °C with no
  crystal in it, holds for some two hours at 23 °C, and is not done in five. A real one starts within minutes. Each salt here borrows copper
  sulfate's rates; its own are T-GEN-5's. With crystals in it and stirred it follows its curve.
- **Past 20 mol/kg a salt dissolves no further**: ammonium nitrate above 12 °C (24 measured at 20 °C).
- **No salt melts.** Potassium nitrate (334 °C), sodium nitrate (308), silver nitrate (212) and ammonium nitrate (170) stay solid on a burner.
- **A dry hydrate keeps its water** on the burner, but for those listed (T-GEN-5).
- **No solid yet, for want of a curve read at its source:** copper(II) chloride and nitrate; calcium's, magnesium's, strontium's, zinc's,
  cobalt's and iron(III)'s nitrates; iron(III), aluminium, zinc and lithium chlorides; sodium and potassium hydroxide; the
  ammonium phosphates. The anhydrous sulfates and chlorides of the metals were read in the NBS tables and are not added: nothing here needs them.
- **The solver gives up on a trace of acid under much gas** (as before this stage): 4,000 or 40,000 quanta of water as 10 mol/kg
  sulfuric acid, under 1.4e10 of air, "no rest in 64 rounds"; with a thousandth of the air, or a hundred times the film, it
  settles in some 13 to 20. The step's own rounds answer there. Films that small are left out of the drying above.
- **With the solver off, hardness stops before its end point** (P1): the step's own settling, which answers only where the solver
  fails, runs out of rounds on magnesium shared by its hydroxide, its dye and EDTA. In play the solver settles that flask.
- **Redox titration at 100x's cap: some 98x to 100x** (above): its settling as the permanganate goes in, for T-CORE's pace.
- **Calcium's hydroxo ion, CaOH⁺, is left out** (log K −12.7): limewater is listed without it.
- **Chlorides 10 to 17 % off at their hot ends** (calcium, magnesium, strontium, cobalt).

## 6. Phases

| Phase | What | State |
|---|---|---|
| 563.1 | The survey; the method tried | done |
| 563.2 | Each solubility read at its source, its licence and a second one beside it | done |
| 563.3 | The row by solubility, the molecule's row, the acid's row; refusals; tests | done |
| 563.4 | The salts, iodine, the hydrolyses in the data; a solution dried out | done |
| 563.5 | The readings that move; the records; pace | done: approved by the user (2026-12-17) |
| 563.6 | Documents, the user's look | |
