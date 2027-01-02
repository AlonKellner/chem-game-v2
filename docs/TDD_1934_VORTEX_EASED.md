# TDD 1934: a stirring begun turns its liquid's vortex from nothing

GAME_SPEC §11 "A vortex" (SM1).

## What was wrong

`hardness` step 9 ("Until it turns blue"), walked from the closer opening view: the flask's liquid changed at once three times
in its first tenth of a second, by up to 42.9 on the eye's measure, in frames halved down to 32 ns. What differs between the two
pictures is the vortex: 0.566, 0.691, 0.803 cm deep in one step of the lab after another, and the level with it.

The swirl's energy goes toward what the stirrer keeps up once a step (1/60 s), and the vortex is its cube root: steepest at
nothing. Its first steps are its largest, and nothing was drawn between them.

## What is done

The screen keeps the vortex it draws (`Flowing::whirl`) and lets it follow the lab's, exponentially over 0.04 s of the screen's
clock. It is the lab's own once within a thousandth of the vessel's space. A screen opened or a lab loaded shows it as it is, and
so does a command's wait, the lab run on by over 0.1 s more than the screen's clock did. A pour's own ease (Stage 1710) starts
from the vortex as drawn.

By the screen's clock and not the lab's: the scene is noted twice in a frame, once with the lab's step taken and what the screen
owed it not yet lessened by it, so the lab's time seemed a whole step on for that moment and then back. Each step was then a jump
of up to 1.2 mm, a 1/60 s of the ease at once.

Nothing of the lab's is changed: its heat, its blend, what it holds up.

## What it does not do

- The solids a stirring lifts are the lab's own, by its steps.
- A stirrer's start at a clock far over 1x goes in as few frames as the clock has for it.

## Measured

| | before | after |
|---|---|---|
| most the vortex moves in a 16th of a frame, a flask's stirring clicked on by the hand (`test_vortex_eased_1934.cpp`) | 5.1 mm | 0.13 mm |
| `hardness` step 9 walked (`chem_tool smooth hardness@9-9`) | 3 at once, by up to 42.9 (on an older main with other stages) | SM1 holds |
