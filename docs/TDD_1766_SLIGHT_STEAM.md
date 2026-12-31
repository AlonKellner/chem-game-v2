# TDD 1766: a change of phase no instrument reads is not told

GAME_SPEC §13.24, §18 RS3. Follow-up of Stage 1542 (`docs/TDD_1542_SIGNS_ALONG_THE_STEPS.md`). Found while making Stage 1752's puzzles.

## What was wrong

An ice bath that starts at 0 C with as much water as ice freezes a little (0.46 W at 1 s), then melts. For the 9 s its main
process passes through nought, `H2O(g) -> H2O(l)` (0.018 W, 0.43 mg a lab minute) was told beside it.

## The cause

A sign is told where it is a fiftieth (`TOLD_SHARE`) of the instant's largest, which is no measure while the largest passes
through nought. Stage 1542's memory (`sign_untold`) helps only where the small sign was judged too small first; here it is
told from the first reading. The other floor, a micromole a lab minute (`LEAST_MOL_MINUTE`), is right for an ion or a dye,
which a meter or an eye reads, and far too low for water only changing its phase: a micromole of it is 0.018 mg.

## The rule (general; no species named)

A sign whose terms are all one formula, none dissolved, only moves mass between solid, liquid and gas, and heat. It is told
where, kept up for ten lab minutes (`READ_MINUTES`), an instrument of `data/instruments.json` would read it:

- the gas it gives off or takes up, by the finest balance that carries the vessel with all it holds (`instruments::finest_balance`):
  0.1 mg up to 220 g, 10 mg up to 620 g, none above. Melting and freezing move no mass out of a vessel, nor does steam out of a sealed one, so no balance reads them;
- or its heat, by the thermometer (0.1 C, over the heat capacity of the vessel with its contents). The heat is that at the vessel's own
  temperature, from the table's formation enthalpies and heat capacities: ice melting at 0 C takes 6010 J/mol.

Its changes stay in `ItemView::untold` (RS1), and `TOLD_GROWTH` holds as for any sign once too small.

(The first review) The balance was at first always the 0.01 g one, which kept a small cup's drying from being told though the
analytical balance reads it, and it was asked of melting too.

(The Judge, request 2072) The case that holds the melting to 0.1 C in ten minutes was first left out. Put back, with 6010 J/mol, it failed
at two of the readings: the rule used the sign's own heat, the table's at 25 C (6947 J/mol for ice), 16 % too much. The sign's panel still
shows the 25 C heat, as every sign's does.

Not chosen: holding a small sign back for some seconds before it is first told. No share tells the small sign from the main
one while the main one passes through nought, so every sign would wait, and 1542 already found that a window is a time, not a rule.

## Measured (on the runners, each lab second)

| Vessel | With its glass | Its steam, mg a lab minute | Told |
|---|---|---|---|
| litre beaker, ice and water at 0 C, 100, 200, 350 g of each | 430, 630, 930 g | 0.33, 0.43, 0.77 | no |
| the same, 500 g of each, to the brim | 1230 g | 3.0 (0.02 C in ten minutes) | no: no balance carries it |
| litre beaker, 200 g of water at 5 C (the air's, taken up) and at 15 C | 431 g | 0.14, 0.52 | no |
| the same at 20 and 30 C | 431 g | 1.02, 2.7 | yes |
| 50 mL beaker, 5 g of water at 15 C | 25 g | 0.17 | yes: the analytical balance |

Between its freezing and its melting a bath tells nothing for a few seconds (200 g of each: 4 to 6 s; 350 g: 3 to 6 s; 500 g: 2 to 6 s).

## Tests

`test_sign_truth.cpp`:

| What | Case |
|---|---|
| a bath at 0 C, 200 g and 350 g of each, every second 1 to 20: never its steam, its melting told | an ice bath that starts at 0 C |
| 500 g of each, over what any balance carries: the same | a bath full to the brim |
| 200 g of water at 60 C tells its steam | a warm beaker's steam |
| water at 15 C: 5 g in a small cup is told, 200 g in the litre beaker not | a small cup's slow drying |
| every melting or freezing told, in both baths, moves the vessel by 0.1 C or more in ten minutes | the two bath cases |
| puzzle 26's bath at 3 s, 0.055 C in ten minutes: untold | a melting too slight for the thermometer |
| 100 g of water at 30 C in a flask: told open, not stoppered (0.4 mg a minute into its own air) | a flask's slow drying |
| which balance carries 50, 220, 221, 620 and 621 g | the finest balance |

passes on base: sign truth: a warm beaker's steam is told, which the balance reads (Stage 1766): it guards the rule's other side, that steam an instrument reads is still told.

## A tutorial's sentence that was false

`data/tutorials/separate.json`, step 5, said "the stirring keeps the powder up, and much of it goes with the liquid". Played as a
person plays it on main 850248caeb (`docs/TDD_1710_BEAKER_FLIP.md`; measured for Stage 1735's design), none of the 0.951 g of
copper oxide is on the paper after that pour; all of it goes at step 6. It now says the liquid is poured off the powder.

## Left out

- A coloured vapour (iodine's) could be seen by eye below a milligram a minute; the rule does not ask for colour.
- Plain water at 20 C in the litre beaker (1.02 mg a minute) is just over the 0.01 g balance's line; a little cooler, its slow
  drying is not told. In anything of 220 g or less it is.
- A vessel over 620 g is judged by its heat alone.
- A sign's panel shows the table's heat at 25 C (6.95 kJ/mol for ice), the rule uses the heat at the vessel's temperature (6.01 at 0 C):
  the same data at two temperatures, no contradiction (the Judge, 2026-12-31: the panel stays).
- An ice bath of 220 g or less with its glass still tells its steam where that is a fiftieth of its melting, as on main: the
  analytical balance reads it. So do six puzzles' baths for their first 5 s or so (195 to 205 g; next section).

## What it changes in the puzzles

No goal, hint, reading or record reads a sign: the badge on the screen and the reaction log do. Every puzzle's opening (20 s, each
second) and written solution (each step for 6 s, its waits for 10 s, read every 2 s), on main's code and on this one: no sign is
new, no reaction's first row in the log is lost, and these are no longer told:

| Place (walk-through) | Puzzle | Vessel | What |
|---|---|---|---|
| 1 (2a) | Carry it safely | acid, 230 g and over | its water's slow drying |
| 34 (20) | The balloon on the empty flask | water, 390 g | the same, before it is warmed |
| 48, 49 (46, 47) | Ten times, Ten thousand times thinner | the jug | the same |
| 50 (48) | Green | the jug | the same |
| 73 (69) | The base that cannot go too far | flask | the same |
| 56 (55a) | Make these solids | flask 1 | the same |
| 24 (26) | Heating for a change | bath, 630 g | its melting, for one second as it turns from freezing |

Still told, for the first 5 s or so, `H2O(g) -> H2O(l)`: the baths of Where a crystal starts, Ice that melts to freeze, Clean chalk out of
dirty chalk, Red copper out of blue crystals, The blue out of the water and The base that leaves.

## Also here: mends promised at the sign-offs of 1760 and 1761

- 63a's screen case (`test_puzzles_1760.cpp`) reads the details of the cup, the funnel and the flask each time round, and
  requires the reaction's sign to be up at 60 s, so it cannot pass by reading nothing.
- Puzzle 50's guesses joined `test_mystery_labels.cpp`; `test_puzzle_meter.cpp`'s header says why 50 reads no pH;
  `docs/TDD_1761_THREE_ACID_PUZZLES.md` says which dates moved.
- The balloon of puzzles 20 and 35 lay half under the bottom bar: it lies on the row its flask stands on (`test_puzzles_1763.cpp`).

passes on base: puzzles: 63a, who goes first: once the red is there, in the cup and on the paper, no line the screen adds names it, and a hand names it where the funnel stands (Stage 1760): the screen was right; the case is made stricter, so that it cannot pass by reading nothing.

passes on base: mystery labels: puzzles 37 and 45's cups each wear the guess "acid", puzzle 50's "strong acid", puzzle 52's two cups "dissolves all the chalk", which tell nothing until the bench is solved (Stage 1483): puzzle 50 joins a case that held for the others; its labels were right.

passes on base: mystery labels: puzzles 37, 45, 50 and 52 at a person's pace: the hand presses a cup's tag, "a guess, to check"; solved, each tag on the bench turns over, right where it was, wrong and what it held where not (Stage 1483): puzzle 50 joins a case that held for the others; its labels were right.

## Records

No save, digest or export holds a sign.
