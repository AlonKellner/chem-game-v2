# Stage 1374: a cup carried onto an unlit burner is told how a vessel is heated, the burner named once

Playtest on main e609e6874 (the inbox, 2026-12-25), one_burner: the salt's cup dragged onto the gas burner (the player
meant to heat it) said "the burner burner is not lit"; with the burner lit, the cup coloured the flame and nothing was
said. base_leaves' same gesture, with an empty cup, already said "To heat a vessel, pick up the burner and click it onto
the vessel" (Stage 1028).

## Why

A vessel of a solution dropped on a gas burner is a flame test (Stage 82: a loop dipped in it, held in the flame), and
the gesture stays one. But its refusal named the burner twice ("the burner {id}", the burner's id "burner"), and its
success said nothing, so a player who meant to heat the cup was told neither what happened nor how to heat it.

## The mend

- `lab_commands.cpp`: the refusal `burner_not_lit` names the burner once, quoted (`"burner" is not lit`); its key is the
  same.
- `ui_press.cpp`: refused, the refusal with how a vessel is heated after it (`HEAT_HOW`, Stage 1028's). Done, nothing is
  said: the screen's message is a refusal's (`Ui::message`, "a refusal's reason"), and verify fails a play on any message,
  so the first version's "...: a flame test. To heat a vessel..." failed qualitative's flame test step (strict and person).
  The flame's colour is what the test shows; a notice of what was done (a line of its own, not a refusal) is left to a
  stage that gives the screen one.

## Tests

`puzzle help: at a person's pace: a cup carried onto the burner tells what was done and how a vessel is heated, out or lit
(Stage 1374)` (`native/tests/game/test_puzzle_help.cpp`, Playtest's gesture by a hand player's lines, the burner out and
then its valve opened): on main it fails as Playtest found ("the burner burner is not lit"); with the mend it passes (lit:
no message), with test_flame_limits and test_bunsen.

## Records

No record moves: a message only (no command a play sends changes).
