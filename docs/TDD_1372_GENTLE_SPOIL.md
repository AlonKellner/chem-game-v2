# TDD 1372: a little acid in the water spoils puzzle 2 too

GAME_SPEC §13.7 (A spoilt bench); a follow-up to Stage 1209, stacked on it. Playtest on main e609e6874, through Puzzle and
the inbox: a player poured a little acid into cup A, the water's cup, and nothing said the bench was spoilt. A was at
about 42 g of water and 2 mmol of chloride, under 1209's 50 g term, yet the bench could not be won: water_in_b allows
at most 1 mmol of chloride and there is no other water.

## The rule

The inbox's: a spoil is a state that no further move can bring within a goal's limit, its terms read from the goals, not
picked per puzzle. Water and acid once mixed never part (the puzzle's own premise), so in puzzle 2 a cup is spoilt when
it holds:

- **water above 40 g**: more than any one cup began with, so the two waters met (the acid cup holds
  40 g of water too; the oil's cup none);
- **chloride above 0.001 mol**: more than water_in_b's own limit, at most 1 mmol.

1209 had at least 50 g and at least 2 mmol: the same two quantities, with a margin that let the gentle case through.

| poured from C (the acid) | into | water | chloride | spoilt |
|---|---|---|---|---|
| 2 mL | A (the water) | ~42 g | ~2 mmol | yes (was not) |
| 0.5 mL | A | ~40.5 g | ~0.5 mmol | no: within water_in_b |
| 39 mL | B (the oil): the right first move | ~39 g | ~39 mmol | no: one cup's water |
| 40 mL | A | ~80 g | 40 mmol | yes, as 1209's |

Up to 1 mL of acid stays within water_in_b, so is no spoil.

## Tests

| test | what it holds |
|---|---|
| `test_puzzles_1372.cpp` "puzzles: 2, a little acid in the water spoils the bench…" | the table above; it failed first on 1209's terms (the 2 mL case) |
| `test_puzzles_1209.cpp` (unchanged) | the whole acid onto the water spoils, said once, kept, saved; the right moves spoil nothing; the card at a person's pace |

## Records

None: a puzzle's spoils are history, not digested; no experiment, no record moves.
