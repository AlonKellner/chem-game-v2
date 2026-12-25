# TDD 1381: A puddle dried at the activity model's range (Stage 1381)

GAME_SPEC §8 (the activity model's range), §11 ("A puddle evaporates", Stage 350), §18 X3. Found in the user's own play: their look at Stage 1196's nickel crystals, 2026-12-25 (Stage 1358's save). Kept apart from 1358 at Watch's ask, so it can land first.

## 1. The fault

A bottle of nickel sulfate solution is boiled down on a burner. About 17.5 minutes into the save (lab step 66575, 10 g of water left), the lab stopped:

> X3: cell 26's solution is carried past the activity model's range: ionic strength 20.0219 after, 20 before (at most 20)

Cell 26 is `floor~0`, the puddle on the floor beside the bottle: about 0.17 mg of water, fed by the bottle's drain. It was traced part by part, with probes since taken out:

- **At the end of a step** the puddle stands at 19.999998. The step's settling has boiled its water off with its salt (`boiled_out`: a crystal and the water it frees together).
- **As the next step begins** (`set_puddles`, the lab's evaporation, before the kernel's step), it loses some 12,600 quanta of water to the air. That evaporation is held to what is there and to nothing else, so it takes the puddle to 20.027.
- **In the step**, the drain dilutes the puddle to 20.022. The bottle's own solution is at 20.000 and carried at 19.99994. The settling's solve gives up there, and X3 is held against the puddle as the last step left it.

The bottle itself is at 20.000 after every part of every step.

## 2. The rule

What a puddle's evaporation takes goes no further than the activity model's range, as the kernel's rated changes do (Stage 85, Stage 256):

- **Within the range:** `within_range` caps what goes at the edge.
- **Past it already** (a quantum's rounding): nothing goes.
- **Changes that weaken the solution** (condensation, or a gas leaving that is not the solvent) are not held.

At the edge, the step's settling dries the puddle with its salt, as it did the step before, and what that frees goes on the next step.

X3's limit is as it was. A puddle of solution under the range evaporates to the digit as before.

## 3. Test

`test_puddle_dry.cpp`, from a resume point of the user's play 0.017 s of the lab before the stop (`native/tests/data/nickel_puddle_dry_x3.json`), made from their save (`native/tests/data/nickel_crystals_specks.json`, which Stage 1358 brings; here only the point). It is played on at a person's pace, frames of 1/60 s, for a minute of the lab past where it stopped: no failure, and the bottle boils on.

- **On the morning's main** (before this stage's merge of main) it failed at frame 17 with X3's message above.
- **With the rule:** a minute on, no failure, and 2.0 g of the bottle's water left.
- **Not shown:** failing first on today's main was not re-run after the merge.

## 4. Records

To be read from the branch's gate: which experiments' digests move, if any (a salt puddle at the range's edge).
