# Stage 1763: two puzzles: 17, up to the mark, and 20, the balloon on the empty flask

**Why.** The fourth group of the approved walk-throughs that were not in the game (the user, 2026-12-29T18:03:44Z and 18:05:44Z; Stages 1760 to 1762 are
the first three). 17 stands before 17a, 20 after 19a, first and last in the section of room and weight, whose summary now speaks of gases too.

**What changes.** Data only: two benches (`up_to_the_mark`, `empty_flask`), their catalogue rows, design rows and steps.

## Where they differ from the walk-throughs

| Puzzle | Written | Built | Why |
|---|---|---|---|
| 17 | glass beads, a glass with a mark | aluminium beads, a 100 mL volumetric flask | the lab has no glass to pour; the flask has a mark of its own |
| 20 | a balloon on each flask; "without boiling anything" | one balloon, put on either flask; "with no steam in it" | a goal names its balloon, which with two would name the flask |
| 20 | a flask "full to the neck" | 310 g in the 250 mL flask | with 245 g the air and steam over the water fill the balloon more (80 mL at 90 C) than the empty flask's air (68 mL): the wrong way won |

## Goals against what is reached (trial runs, `chem_tool`; the balloon's gas worked out from its amounts at 20 C)

| Puzzle | Goal | Scripted solution | The tempting way |
|---|---|---|---|
| 17 | within 0.3 mL of the mark | 26.5 g of beads | none: there is no water |
| 20 | 60 mL, at most 3 mg each of water and steam | 68 mL at 90 C, 75 at 100 C, 115 at 164 C, where half an hour of the low flame leaves it; under 1 mg | the water flask: 34 mL at 90 C, 45 at 97 C, 13 and 28 mg of water; boiled on over a flame at 0.3 it passes 60 mL full of steam and bursts within a minute |

20's glass over the low flame is strained to half of what cracks it and no more in half an hour; over a full flame it cracked at 48 s, at about 130 C, long
after the 60 mL. The hint says a low flame.

## Tests

`native/tests/game/test_puzzles_1763.cpp`: 17 by handfuls, and past the mark; 20 on the empty flask, left on the flame, fallen back; 20 on the water, hot
and boiled, past 60 mL with steam and water in it. PZ1 plays each solution.

## Not covered

Nobody has played them by hand yet.
