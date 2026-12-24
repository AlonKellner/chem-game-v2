# TDD 1168: copper burns black

T-PUZ-10 (the puzzles' track; puzzles 63 and 77): copper dust heated in air stayed copper, 10 min at 823 C.

## 1. The law

`Kinetics::Law::Scale` (`rate_scale.cpp`): a metal's grains under a coat of their own oxide, by Wagner's parabolic law on a sphere (Ginstling and
Brounshtein), exact over a step. How thick the coat is, is read from how much oxide is with the metal, so a cell keeps nothing new and a save is as it was.
Any metal with a measured parabolic constant can take it.

## 2. One oxide, not two

A real coat is red Cu2O under a thin black skin of CuO. The lab colours a solid by what it is made of all through, so a true Cu2O would look red where the
eye sees black, and the powder's end in air is CuO. So the oxygen is taken at the measured rate and all of it makes CuO: half the metal the real coat uses
(GAME_SPEC §20 `copper_scale_black`). No substance is added.

## 3. Held to

`docs/DATA_SOURCES.md` "Copper burning black (Stage 1168)": Zhu and others' points and Wang and Cho's, 500 to 900 C, the limit 1.6 times either way, set
before the first run. Zhu's printed prefactor contradicts their own points and is not used.

## 4. Tests

`native/tests/test_copper_scale.cpp`: the constants at the sources' temperatures; fine powder and a thick piece; long and short steps; nitrogen; the cold.

**Metal lumps (T-PUZ-9): nothing to build.** `native/tests/game/test_lump_level.cpp`: one piece of aluminium, iron or lead of 10 mL, tipped into a 100 mL
measuring cylinder, takes its reading from 50.1 to 60.1 mL.

## 5. Records

Made on Stages 1166 and 1177 (each changes every digest by a longer list), so that the three need them once.

All made again: a state's digest lists the reactions, one more now. Of 113,472 readings of 101 experiments three move beyond their resolution, all in `copper_cycle`:

| Experiment | Readings | The most | Before and after | Of its resolution |
|---|---|---|---|---|
| `copper_cycle` | 3 | step 13: The dish on the balance, funnel celsius | 59.80 -> 59.68 | 1.2 |

Its drying copper is warm in air, so the new law gives it a rate; a wait there ends one step later (2,392 against 2,391) while the funnel cools. What the copper
itself gains is no reading's.
