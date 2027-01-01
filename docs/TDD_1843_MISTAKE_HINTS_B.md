# Stage 1843: six more puzzles say when a mistake has lost them (mistake hints, second half)

**Why:** as Stage 1840 (the Judge's answer 2249). Data alone: the card, the sums over every vessel and "any one vessel" are 1840's.

| puzzle | the card comes when | so because |
|---|---|---|
| Only the red (`only_red`) | under 0.8 g of copper metal is left, 30 s | nothing there makes oxide metal again |
| Who goes first (`who_goes_first`) | under 0.02 g of iron and under 0.11 g of copper, 60 s | 0.02 g of iron brings 0.023 g of copper: under the 0.14 g asked |
| No helper on the shelf (`own_helper`) | one vessel holds sodium (over 0.05 mmol) and over 5.2 mmol of the nitrate | the rest, and what the helper gives back, is under 3.8 mmol of copper |
| Ammonia keeps the copper (`ammonia_keeps_copper`) | over 0.042 g of black oxide, 30 s | 2.5 of 3 mmol are asked; all the ammonia took 0.01 mmol of the black in an hour |
| Not that one (`not_that_one`) | under 0.28 g of magnesium is left, 30 s | both portions met the acid |
| Halves of a salt (`four_salts`) | one vessel holds sodium and potassium, or chloride and nitrate: over 2.1 mmol of the one, 0.1 of the other | each bottle holds 40 mmol, and its two cups ask for 38 |

**No card, though the first table had one.** Each way back was played or reasoned: "The chalk off the rust, no vinegar" (the acetate brings 0.50 g of rust down again), "Red
copper out of blue crystals" (the copper is tipped off the paper without the sand, 0.57 g), "Green" (reasoned, not played: the cup is poured out in part and thinned from the jug as often as wanted).

**Tests:** `test_mistakehints_1843.cpp`: each mistake is said; first tries and ways back are not. `test_mistakehints_1840.cpp` plays the solution of every puzzle that
declares a mistake, these six with them.

passes on base: mistake hints: a first try, and a mistake with a way back, say nothing: each powder alone in its own small acid; a sample with the soda; the blue flakes before they blacken; one portion in acid; a drop of the wrong base (Stage 1843): main says nothing of any mistake on these benches; the case holds that the new cards stay silent there.
