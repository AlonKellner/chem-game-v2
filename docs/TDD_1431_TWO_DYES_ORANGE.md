# Stage 1431: puzzle 44's second dye is methyl orange

Puzzle 44, "two dyes, six cups" (Stage 1305; `docs/roadmap/PUZZLE_WALKTHROUGHS.md`, iteration 3), was built with methyl red
in methyl orange's place, the engine having none: water read orange-yellow (23 % red) against the acid's red, so the second
dye also told water from base by a shade. Chem's Stage 1307 brought methyl orange. Puzzle (2026-12-25): build 44 with it,
and hold in a test, before the puzzle relies on it, that in methyl orange water and caustic soda take one colour and the
acids red; in the first dye acid and water one yellow and the base blue; so neither dye alone sorts the six, and both do.

## What changes

- `data/puzzles/two_dyes.json`: `dye_2` holds methyl orange, 2 µmol in its 10 g of water, as its sodium salt (as it is
  sold: the dye's acid met by as much caustic soda). The dye's acid alone took a water tube to pH 4.4, where methyl orange
  is a tenth red (water against base 6.3 apart); its salt leaves water at pH 5.6 (0.4 apart). Ten times methyl red's
  0.2 µmol: at 0.2 µmol methyl orange's acid tube was a pale pink (L* 90), 13.6 from water.
  Its strength: 2 µmol of sodium methyl orange (327.3 g/mol) is 0.65 mg in 10 mL, a 0.0065 % solution (65 mg/L), about a
  fifteenth of the bench's usual 0.1 %; a tube takes 0.5 mL of it (some ten drops), 0.1 µmol in its 2.5 mL (4e-5 mol/L,
  over its 1.5 cm an absorbance near 1 in the acid). The bottle's 2 µmol is about 13 drops (0.65 mL) of the usual 0.1 %.
- `test_puzzles_1305.cpp`: 44's walk reads methyl orange's red share.
- `test_puzzles_1431.cpp`: the colour table below. Each tube as the walk-through's (2 mL of the cup, 0.5 mL of the dye, 30 s),
  its colour the screen's (daylight across its liquid, `lab::shown`), two colours told apart by the game's eye metric
  (`lab::eye_difference`, GAME_SPEC §12.2: above `EYE_VISIBLE`, 8, a difference is seen; the limit the game's, fixed
  before this ran).

## The colour table

| Tube | pH | L* a* b* | The first dye | Methyl orange |
|---|---|---|---|---|
| acid (1 M HCl) | 0.2 | first 76.5 17.6 79.8; orange 63.0 62.8 12.0 | yellow | red |
| water | 5.4; 5.6 | first 78.0 14.4 80.7; orange 83.9 5.8 73.7 | yellow | yellow |
| caustic soda (1 M) | 13.9 | first 13.1 47.5 −64.5; orange 84.1 5.2 74.3 | blue | yellow |

Apart, by the eye metric (seen above 8):

| Pair | The first dye | Methyl orange | Told apart |
|---|---|---|---|
| acid, water | 2.2 (alike) | 39.8 | by methyl orange |
| water, base | 128.0 | 0.4 (alike) | by the first dye |
| acid, base | 123.9 | 40.1 | by both |

Neither dye alone sorts the six (each leaves a pair alike); together every pair is told apart. In the walk, methyl orange's
acid tubes are 99.9 % red, its water tubes 0.6 %.

## Records

No experiment's record moves: a puzzle's bench is not digested.
