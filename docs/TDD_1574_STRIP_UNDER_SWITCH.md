# TDD 1574: the goal strip under the shadow lab's switch

Fix forward of Stage 1513 (`docs/TDD_1513_GOAL_STRIP.md`), GAME_SPEC §13.5 "The goal strip".

## The fault

Playtest, playing 1438's gesture script `ideal_sides` over 1513 (6e96cff71) with 1382 merged: in the free lab, the
knobs' preset "no losses" puts the ideal lab beside the real one, and its switch ("real", "ideal", "both"; Stage
300/301) stands at the room's top-left, (48, 84) to (312, 112). 1513's strip stands at (12, 76), its first chip 320 by
52, so it lay over the whole switch: a press on "both" opened Storage at slot 1 and the switch stayed on "real".

## The mend

`Ui::Impl::goal_strip_y()`: 76, or, while the lab has an ideal (`Lab::ideal()`), the switch's row's foot and 8 px
(`shadow_rect(0)`: 84 + 28 + 8 = 120). The strip's shown top eases to it as its x does (most of the way in 0.15 s, at
most 1500 px/s), so a preset turned on or off moves the strip and never jumps it (SM1); `goal_strip_moving()` holds
the screen awake while it moves. A bench opened with a pair shows it there at once.

## Test (fails first)

`test_goal_strip.cpp`, "with a shadow lab standing the strip stands under its switch": the copper bench with
`"shadow": {"preset": "no_losses"}`; the first chip's top under the switch's row; `name_at` at the switch's middle is
`shadow:both` (on 1513 it is `goals:red`: the chip, x 12 to 332 and y 76 to 128, holds (270, 98)); the pointer walked
to "both" over 24 frames and pressed: the halves stand side by side and Storage is not opened.

Records: none moved (no walked experiment has goals handed in and a shadow lab at once).
