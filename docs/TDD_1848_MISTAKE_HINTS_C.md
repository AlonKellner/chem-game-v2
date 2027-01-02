# Stage 1848: six more puzzles say when a mistake has lost them (mistake hints, group C)

**Why:** the twelve puzzles whose table said "perhaps, needs a play to tell" (the Judge's answer 2249), played by command; and "Halves of a salt" told one wrong cup
twice (the Judge, on request 2281).

| puzzle | the card comes when | so because |
|---|---|---|
| Rinse, and rinse again (`small_jug`) | the jug is empty (1 g), over 50 mg of chloride is in the dish, and the other cup is empty or holds 0.2 g of it | 7 of some 28 mL stay, so over 13.5 mg do; the other cup's water leaves more than it takes |
| Pure water (`pure_water`) | one cup holds sodium and over 0.75 g of barium sulfate | 1.8 mmol of baryta at most is left, which makes 36 g of pure water of the 50 asked |
| The white that vanishes (`white_vanishes`) | one cup holds over 3 mmol of zinc ions and over 38.5 of the 40 mmol of sodium | what soda is left brings the white to 0.27 g of the 0.38 asked |
| Past the white (`too_much`) | over 2.2 mmol of zinc ions with over 44 mmol of sodium, the soda's jug empty | the same: 0.18 g there and nothing to bring more |
| Which into which (`without_a_bubble`) | all the acid's chloride (44.5 mmol) with over 15.8 mmol of carbonate, 60 s | the charges: baking soda is at most the sodium less the chloride less twice the carbonate, 23.9 of the 40 mmol asked; more soda only adds carbonate |
| The copper out of a grey dust (`copper_from_dust`) | under 0.47 g of copper metal and under 5 mg of iron, 30 s | only iron brings burnt copper back |

**Played, and no card:**
- "Cold from what dissolves": left unstirred an hour it still passes 12 °C on its way. A cup that warms after it is won would bring the card then.
- "Heat when they meet": the soda's heat spent first does lose it (5.9 g of saltpetre lies there after two hours), but a cup that is won cools as well and its crystals come
  back: the two cannot be told apart by what is in the cup.
- The burnt dust with its iron still there: the copper comes back in the acid, slowly (0.18 g after an hour, 0.29 after six).
- "Sharp, or deep?": not lost whatever is done: cup A poured into B still takes all the chalk (reasoned, not played).

**Not played:** "The bead that hangs" (no reading of a liquid's density for a term), "Make these solids" and "Copper, there and back" (many ways to lose them, no one sentence).

**One mistake, one card**: "go on" counts every mistake with the same hint as told (`Ui::Impl::spoil_press`).

**Tests:** `test_mistakehints_1848.cpp`; `test_mistakehints_1840.cpp` plays the solution of every puzzle that declares a mistake, these six with them.

passes on base: mistake hints: what can still be won says nothing: two rinses, the soda in one acid of two, the white taken by the soda, acid not yet past it, half the soda in the acid, burnt copper with its iron beside it (Stage 1848): main says nothing of any mistake on these benches; the case holds that the new cards stay silent there.
