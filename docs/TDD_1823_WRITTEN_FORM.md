# TDD 1823: the puzzles brought to their written form

Stage 1750 compared every shipped puzzle with its text (`docs/roadmap/PUZZLE_WALKTHROUGHS.md`) and left seven open, due 2027-01-05. The
Judge ruled on each (request 2225, 2027-01-01). Data, words and tests only.

| Puzzle | Was | Is |
|---|---|---|
| 2, 48 | beakers of 250 mL for the written 100 mL cups | as it was, allowed: the lab has no 100 mL beaker |
| 41 | five named jugs, six tubes, two pans | as it was, allowed; and a pipette |
| 74 | a thin sulfuric acid and a cup of hydrochloric acid | one acid, 1 M, 60 mL |
| 75 | no word of magnesium | the powder's label: "magnesium: like iron in acid" |
| 76 | a burner | none |
| 71, 72 | no gear | goggles, coat, gloves and mask are offered; the hood stays open |
| 38 | twelve tubes | and a pipette |
| 40 | "2.1 g salt, dry" | the goal says table salt (NaCl) |
| 58 | signs named the salt made | `products_hidden`: a sign says what is used up, and "?" for what forms |

The note on 6, that the speed-up be told, was met already (its third hint, Stage 1779).

## 74: one acid

Played by script on the bench, with the iron left before the last acid:

| On the black | Iron, for | Copper | Grey iron |
|---|---|---|---|
| 20 mL | 0.6 g, 15 min | 0.47 g | 0.18 g |
| 30 mL | 0.6 g, 15 min | 0.47 g | 0.16 g |
| 30 mL | 0.6 g, 1 h | 0.47 g | 0.15 g |
| all 60 mL | 0.6 g, 15 min | 0.47 g | 0.09 g |
| all 60 mL | 0.6 g, 1 h | 0.47 g | 0.08 g |

So the trap stands however the acid is shared: the goal lets 0.005 g of iron through. With the rest of the acid (20 to 40 mL on the black
first) warm for twenty minutes the paper holds 0.45 to 0.46 g of copper and no iron; 0.4 g is asked. Cooler and shorter on the black, 80 °C
twice, gives 0.42 g. Main's own heating (92 °C, eight times) on the 30 mL gives the same 0.46 g, and 0.15 g of iron without
the last acid. The hour with the iron is now a quarter of one: it gives the same.

## Left out, each a stage of its own

- 43, blue, yellow, blue, in the written order (due 2027-01-04). A first form, with a limit on the chloride, lost the puzzle for good to a player
  who starts with acid; the Judge refused it (request 2226). It is to come with goals that count only once the one before is met.
- The scale under the powders of 3 and 12 (and 11, which the same note joins to them): it moves their layouts and opening views.
- The sections split as agreed in round 3 (73 to 77 leave "Gases that hurt, and the hood"): it goes with the one renumbering.

## Tests

`test_written_form_1823.cpp`: the benches as written. Changed in main's tests: `test_puzzles_1327.cpp` (74) uses the one acid, on the black in its
own beaker; the heating and the two checks are as they were. `puzzle_solutions.json`: 74, by the quicker way (85 °C, four times).
