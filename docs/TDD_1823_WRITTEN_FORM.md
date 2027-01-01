# TDD 1823: the puzzles brought to their written form

Stage 1750 compared every shipped puzzle with its text (`docs/roadmap/PUZZLE_WALKTHROUGHS.md`) and left seven open, due 2027-01-05. The
Judge ruled on each (request 2225, 2027-01-01). Data, words and tests only.

| Puzzle | Was | Is |
|---|---|---|
| 2, 48 | beakers of 250 mL for the written 100 mL cups | as it was, allowed: the lab has no 100 mL beaker |
| 41 | five named jugs, six tubes, two pans | as it was, allowed; and a pipette |
| 43 | one goal, the end alone | three goals in the written order |
| 74 | a thin sulfuric acid and a cup of hydrochloric acid | one acid, 1 M, 60 mL |
| 75 | no word of magnesium | the powder's label: "magnesium: like iron in acid" |
| 76 | a burner | none |
| 71, 72 | no gear | goggles, coat, gloves and mask are offered; the hood stays open |
| 38 | twelve tubes | and a pipette |
| 40 | "2.1 g salt, dry" | the goal says table salt (NaCl) |
| 58 | signs named the salt made | `products_hidden`: a sign says what is used up, and "?" for what forms |

The note on 6, that the speed-up be told, was met already (its third hint, Stage 1779).

## 43: the order

Goals are live, so "blue, then yellow, then blue" needs Stage 1802's kept goals. The first asks the dye blue with at most 0.1 mmol of
chloride, the second the dye yellow with at least 1 mmol, both kept; the third is the old goal. The chloride is what makes it an order: blue
with no acid in yet can only come first, and the last goal needs the blue after the acid. Without the chloride's limit a player who starts
with acid meets all three and has seen blue once.

The price: acid before any soda cannot be undone. The bench says so at once (a spoil, as in puzzle 2), with what to think of. A drop of acid
after the first blue does no harm.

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
twice, gives 0.42 g. The hour with the iron is now a quarter of one: it gives the same.

## Left out, each a stage of its own

- The scale under the powders of 3 and 12 (and 11, which the same note joins to them): it moves their layouts and opening views.
- The sections split as agreed in round 3 (73 to 77 leave "Gases that hurt, and the hood"): it goes with the one renumbering.

## Tests

`test_written_form_1823.cpp`, three cases: 43 in order; 43 with the acid first, and with a drop of acid after the blue; the benches as written.
Changed in main's tests: `test_puzzles_1305.cpp` (43) no longer pours acid first, which now ends the bench: that part is the new file's second
case; `test_puzzles_1327.cpp` (74) uses the one acid, its two checks as they were. `puzzle_solutions.json`: 43 and 74.

passes on base: puzzles: 43, blue, yellow, blue: the caustic soda turns the cup blue, the acid yellow, the soda blue again; the colour follows the pH (Stage 1305): the chemistry of the three pours, which this stage leaves as it is; only its acid-first opening went, to the new file
