# TDD 1664: the hand's press of a dropper (dropper, stage C: the screen half)

Judge's order on 1631's sign-off: the press comes next, with its gesture row and script, a test at a person's pace that fails first, and a check of the readout's text.

## What changes

- `lab::actions` (`actions.cpp`): a drawing vessel (`glass::drawing`) holding more than `empty_ml` offers the chip "drop" ("let a drop go") beside "deliver".
- `ui_press.cpp`: a press of the chip runs `drop` from the carried vessel to the one under it, the chips staying; when the last drop has gone (no chip left) the panel closes and the vessel is put back, as the heat chip's.
- One rule for "this pair has no amount" (`has_chip("drop")`): paint (`ui_readout.cpp`), locate (`ui.cpp`: `panel:slider@`, `panel:amount`), a press on the track (`ui_press.cpp`) and typing (`ui_controls.cpp`).
- `panel:drop` in the element names; gesture row `drop_a_drop` (on 27a's bench, with its pipette: one law) and script; the "do drop" `not_played` entry is removed.

## Tests (`test_dropper.cpp`, at a person's pace, hand player)

1. Three presses of the chip, each 46 mg off the dropper, the chip staying (failed first: no chip).
2. A dropper standing at its mark by instruments reads "at its mark" and "(+-0.10)", no "class A".
3. The last drop closes the chips; no slider or amount is offered at any point.

## Left out

A burette has no mark, so it gets no chip (`drop` itself works for it by name).
