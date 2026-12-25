# Stage 1223: a goal by a colour's name

Puzzle system 2 (`~/Library/Caches/chem-game-v2/inbox/puzzle-systems.md`): goals and judging, "colour by name" (the
walkthroughs' "until it turns blue"). The user's iteration-2 note: goal wording is plain.

## What it does

- A quantity `"colour"` (GAME_SPEC §13.5) whose measure is a colour's name, one of ISCC-NBS's 29 Level 2 names as the
  readout spells them (Stage 273, `lab::colour_names`). Its value is 1 where daylight through the vessel's liquid is
  named so, 0 where it is named otherwise, and none without a liquid. `lab::colour_named(ItemView)` gives the name
  itself: the vessel's absorbance spectrum (Stage 288) turned back into transmittance, its colour under daylight, and
  the nearest block's Level 2 name (`colour_name`), as the readout's colour line does.
- It is read through the view lightness is read through (`coloured`), so a goal, a monitor or a condition naming it is
  judged on the liquid's spectrum, built only where a colour is asked.
- A goal asks it with `"compare": "at_least", "value": 1` (is) or `"below", 1` (is not). The goal's slot says it plainly:
  "is purplish blue", "is not yellowish pink", and where a vessel is in the slot, the colour it is now. A name not of the
  29 is refused, naming them.

## Tests

`native/tests/game/test_goals.cpp`: at a person's pace (`lab::Pupil`), the ammine's beaker carried by hand to a slot whose goal is its colour: the slot says "now purplish blue", the goal met. On the complexes' bench, the ammine beaker (named purplish blue, the copper
sulphate's greenish blue, the cobalt's yellowish pink) meets "is purplish blue" and "is not yellowish pink" and not "is
yellowish pink"; the quantity shown as the name or "not" the name; the slot draws "is purplish blue" and "is not
yellowish pink", never "at least"; "sky" refused with the reason.

## Records

No record moves: no experiment's bench, play or tutorial asks a colour by name.
