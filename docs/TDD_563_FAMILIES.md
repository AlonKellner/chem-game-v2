# TDD 563: what dissolves comes back, and what gives a proton gives it (Stage 563)

T-GEN-4 (`docs/roadmap/GENERAL_LAWS.md` §3.3, families I); R-GEN-1. GAME_SPEC §8. On Stages 539 (salts on demand), 525 (cost by
what a cell holds) and 552 (activity models).

**In short:** a solution of potassium nitrate boiled down never dries: the game ends with a liquid at 574 °C. Most soluble
salts have no solid, iodine crystals do not dissolve, and nickel's, zinc's and iron's salts do not make water acid. Each gets
one short measured row, and its reaction is made with the table.

## 1. Why

What the table holds at 6f6945424 (251 species, 146 listed reactions, 23 made):

| Family | What is there | What is missing |
|---|---|---|
| Dissolving and coming out | 18 cations by 19 anions: some 45 pairs have a solid | nitrates (none has one), most chlorides, iodides, acetates; magnesium's, zinc's, iron's, nickel's, cobalt's, manganese's and sodium's sulfates; chromates, permanganate, thiosulfate |
| A molecule dissolving | carbon dioxide, ammonia | iodine, from its crystals and its vapour; oxygen, nitrogen, hydrogen, methane |
| Giving a proton | 27, and the hydrolysis of copper, iron(III) and aluminium | the hydrolysis of iron(II), nickel, zinc, cobalt, manganese, magnesium |

**A solution with no solid never dries.** 20 g of water and 4 or 5 g of a salt in a 50 mL beaker on the burner (its gas a tenth
open), 40 minutes:

| Salt | Today | With its solid in the table |
|---|---|---|
| Potassium nitrate | 4.8 mL of liquid at 574 °C | dry; 2.4 mL of crystals |
| Calcium chloride | 10.2 mL of liquid at 558 °C | dry; 4.6 mL |
| Iron(II) sulfate | 3.8 mL of liquid at 566 °C | dry; 3.9 mL |
| Silver nitrate | 2.9 mL of liquid at 580 °C | dry; 1.2 mL |
| Magnesium sulfate | 5.9 mL of liquid at 567 °C | dry; 6.1 mL |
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

## Open

## 6. Phases

| Phase | What | State |
|---|---|---|
| 563.1 | The survey; the method tried | done |
| 563.2 | Each solubility read at its source, its licence and a second one beside it | |
| 563.3 | The row by solubility, the molecule's row, the acid's row; refusals; tests | the first done |
| 563.4 | The salts, iodine, the hydrolyses in the data; their look | |
| 563.5 | The readings that move; the records; pace | |
| 563.6 | Documents, the user's look | |
