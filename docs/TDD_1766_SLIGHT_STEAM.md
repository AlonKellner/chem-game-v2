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
where, kept up for ten lab minutes (`READ_MINUTES`), the lab's balance (0.01 g) or its thermometer (0.1 C, by the heat
capacity of the vessel's own contents) would read it: a milligram of water a lab minute, or its heat in a few drops. Its
changes stay in `ItemView::untold` (RS1), and `TOLD_GROWTH` holds as for any sign once too small.

Not chosen: holding a small sign back for some seconds before it is first told. No share tells the small sign from the main
one while the main one passes through nought, so every sign would wait, and 1542 already found that a window is a time, not a rule.

## Measured (a probe on the runners, each lab second)

| Vessel (the litre beaker) | Its steam, mg a lab minute | Told |
|---|---|---|
| ice and water at 0 C, 100, 200, 350 g of each | 0.33, 0.43, 0.77 | no |
| 500 g of each, to the brim | 3.0 | yes |
| 200 g of water at 5, 20, 30 C | 0.14, 1.02, 2.7 | no, yes, yes |

## Tests

`test_sign_truth.cpp`:

| What | Case |
|---|---|
| a bath at 0 C, 200 g and 350 g of each, every second 1 to 20: never its steam, its melting told | an ice bath that starts at 0 C |
| 500 g of each, full to the brim: its steam is told, and all told is over the balance's 0.01 g in ten minutes | a bath full to the brim |
| 200 g of water at 60 C tells its steam | a warm beaker's steam |

passes on base: sign truth: a bath full to the brim takes 3 mg of steam a lab minute, and every change of phase told is one the balance reads (Stage 1766): it guards the rule's other side, a steam that is slight beside the melting and still read.

passes on base: sign truth: a warm beaker's steam is told, what the balance reads (Stage 1766): it guards the rule's other side, that steam an instrument reads is still told.

## A tutorial's sentence that was false

`data/tutorials/separate.json`, step 5, said "the stirring keeps the powder up, and much of it goes with the liquid". Played as a
person plays it on main 850248caeb (`docs/TDD_1710_BEAKER_FLIP.md`; measured for Stage 1735's design), none of the 0.951 g of
copper oxide is on the paper after that pour; all of it goes at step 6. It now says the powder stays at the bottom of the beaker.

## Left out

- A coloured vapour (iodine's) could be seen by eye below a milligram a minute; the rule does not ask for colour.
- A bath full to the brim (500 g of each in the litre beaker) condenses 3 mg a minute: true, read by the balance, and told as before,
  until its melting is fifty times it (between 20 and 60 s). It goes then though it goes on: the share's doing, not mended here.
- Plain water at 20 C is just over the line: 200 g in the litre beaker gives off 1.02 mg a minute and is told; cooler, or in a smaller
  cup, its slow drying may no longer be. Water at 5 C (0.14 mg a minute) is not told.

## Records

No save, digest or export holds a sign.
