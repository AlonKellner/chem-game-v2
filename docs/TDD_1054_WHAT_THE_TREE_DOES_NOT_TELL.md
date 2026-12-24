# TDD 1054: what the element tree does not tell (Stage 1054)

The second stage of the user's gesture track (2026-12-23, 19:15: "I expect that by using the CLI, all expected visual
interactions and gestures will be accessible enough to correctly play the game without actually seeing it"), as approved in
question 877. Stage 1039 plays the game by hand from what a screen reader is told. This one finds, with no player, what
it is not told. No behaviour of the lab changes and no record moves; the stage mends no gap.

## 1. A gap

`lab::a11y::gaps(tree, drawn, also)` (`native/game/include/lab/a11y_gaps.hpp`), of three kinds:

- **no name**: an element whose label is empty, or only its internal name's parts;
- **no value**: a slider with no value;
- **not told**: words painted, nothing painted over them, that no one element tells. An element tells them if it has every
  word of them and every number, at the painted number's own rounding (painted "20.1 C" is told by "20.13 C"). `also` is
  the notice, which is said as it comes.

It does not judge order or sense: an element that has all the words in another order counts as telling them, so the list
is of what is surely not told, and may be short. A state shown only by a colour is not found (a flame's colour; a
report's chosen answer until Stage 1028).

## 2. Held

`test_a11y_gaps.cpp` plays `fizz`, `titration`, `galvanic_cell`, `calorimeter` to their ends by their own gestures, looks after each, and holds what it
finds to a list, both ways: a new gap fails, and so does one that is no more until it is taken out. A number is `#` and a
thing's own name `*`. `metal_unknown` was surveyed too and is not held: it takes 15 s, and adds the balance's readout and
the unknowns' names.

## 3. What was found (64 families, 2026-12-23)

- **No name** (18): `cap:*@#`, `clip:*`, `divider:*`, `jack:*.a`, `jack:*.com`, `jack:*.v`, `panel:slider@#`, `record:*:amps`, `record:*:celsius`, `record:*:kpa`, `record:*:ph`, `record:*:scale_ml`, `record:*:us_cm`, `record:*:volts`, `report:#`, `speed:#`, `stir:*`, `tubing:bridge`.
- **No value**: 0.
- **Not told** (46): `#-# nm`, `#:#`, `#:#  * is empty: nothing more..`, `#:#  CO#(aq) appeared in *`, `#:#  HSO#-(aq) is used up in *`, `#:#  Na+(aq) appeared in *`, `#x`, `*  # C`, `* (vessel, bench)`, `* (vessel, on)`, `* into *`, `A #`, `Everything was made and handed in. What was`, `Experiment: a galvanic cell`, `Experiment: a titration`, `Experiment: the heat of neutralisation`, `M`, `Mixing`, `Only what the step asks is taken`, `Reset (at the top) plays it again.`, `Setting up`, `Titrating`, `Your report: type or choose each result, then check it`, `about # mL, by hand`, `absorbs most at # nm, absorbance #`, `before the bridge was laid, the * read`, `cap #% open, set by player at # s`, `colour: reading`, `every element, mass and energy: unchanged`, `kJ/mol`, `liquid to about # mL by its marks (every # mL)`, `measured:`, `mmol`, `notebook #`, `notices #`, `reads # mL (divisions of # mL)`, `reads # mL from its zero line (class A, +-#)`, `step # of #`, `stir on, set by player at # s`, `tap`, `the * run in`, `the *'s concentration`, `the cell's voltage, *'s lead on v, *'s on com`, `the electrode electrons leave the cell from (its negative terminal)`, `the heat of neutralisation, for each mole of water`, `world: # g, -# kJ`.

What matters most to a player: **the report**. What each answer is to be, its unit and the page's own instruction are in no
element, and its fields have no name, so it cannot be filled in by ear. Then the sliders of the clock and of the pour,
the record buttons and a meter's jacks, which have no name; and in the readout, the tap's state and what the marks read.

Not found by this check, met by Stage 1039's player: a thing in the hand is told at the place it was taken from.

## 4. The first gaps gone

Section 3 is the list as first made, on Stage 1039. On the train of 2026-12-24 Stage 1047 (no record button under a
report) had mended eleven of its entries, and the test said so: `record:*:amps` and `record:*:volts` in `galvanic_cell`,
`record:*:celsius`, `record:*:kpa`, `record:*:ph` and `record:*:us_cm` in `calorimeter`, and those four and
`record:*:scale_ml` in `titration`. They are out of the lists. The
branch holds Stage 1047 for it.
