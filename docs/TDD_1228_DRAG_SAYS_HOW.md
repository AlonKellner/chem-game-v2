# TDD 1228: a drag is never silent

Playtest A (2026-12-24): in puzzle 1 (`data/puzzles/pour_apart.json`) a beaker pressed, dragged onto a cup and let go
there did nothing and said nothing, so the player could not tell how to pour. By Stage 27 items are carried by a click
and set down by a click, and a drag over an item moves nothing. That rule stays as it is (the design question, whether
a drag should also carry, is asked of the inbox, q1182).

## What changes

- `ui.cpp` (the pointer's release): an item pressed, moved past a hand's shake and let go away from its own place
  (`own_place`) sets the message `CARRY_HOW` (`ui_impl.hpp`): "Nothing is dragged: click an item to pick it up, then
  click where it goes. Clicked onto a vessel, it asks what to pour into it." Let go back on its place, nothing is said
  (a hand's slip).
- GAME_SPEC §13 "Gestures": a drag is never silent.

## Tests

- `puzzles: a beaker pressed, carried at a person's pace onto a cup and let go there is never silent ... (Stage 1228)`
  (`test_puzzles.cpp`): the pointer reaches the beaker, presses, goes at a person's pace onto cup A held down, and lets
  go. Either the acid and cup A each moved by more than a millilitre (a pour, not evaporation), or what is said names
  pouring. It fails on main (nothing poured, nothing said).
- Earlier the test read any change of the liquids as a pour (evaporation over 30 frames) and passed on main: Playtest
  caught it. It now reads the two vessels by name and a pour by more than a millilitre.

## Records

None: a message only; no lab state, no digest, no picture.
