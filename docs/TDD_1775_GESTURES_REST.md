# Stage 1775: two gesture scripts rest on the burner before its knob (fix forward of Stage 1764)

Main failed `lab_tests.gestures_2.1` since Stage 1764 landed: `burner_air_knob` (line 4: `move <knob:air:burner@0>`: not on the screen). Since 1764 a card comes after 0.5 s of rest (the user, 2026-12-30T16:21:09Z: "hover cards requires some stability"), and the two scripts went from `move <item:burner>` straight to the knob, which is on the burner's card.

## Rule
`burner_air_knob.txt` and `burner_gas_knob.txt` say `wait 0.6` after `move <item:burner>` (a person rests on the burner for its card). No other script in `data/gestures` moves to a knob, bar or layer straight after `move <item:...>`. No game code moves.

## Fail-first
fails on base: gestures: burner_air_knob (data/gestures/burner_air_knob.txt): line 4, move <knob:air:burner@0>: knob:air:burner@0 is not on the screen
