# Stage 1842: look B's numbers in one header

The user (2027-01-01 21:43Z to 22:13Z, `inbox/user_words.md`) chose look B's forms. So that the icon painter (Stage 1836), the reactions and the
menus and tabs (Torch's stage) share one set of numbers, they stand in `native/game/include/lab/look_b.hpp`, namespace `lab::look_b`:

- `CORNER` 2 px; `corner_of(height)`: a quarter of the height where that is less (small things do not grow).
- The icon: `ICON_SQUARE` 46, `ICON_MARGIN` 3.5, `ICON_CIRCLE` 30, `ICON_GAP` 4, `ICON_TO_TITLE` 3, `ICON_INK`; `ICON_COLOUR[4]` (option A, upper row:
  volume blue, mass grey, temperature yellow, pH green) and `ICON_TINT[4]` (the trend section's pale tint), by `Property`.
- The trend section: `TREND_SECTION_H` 13 (one height for an icon's section and a reaction's tab), triangles 10 x 9, `TREND_PAD` 2.
- The reactions: `REACTION_EXO`, `REACTION_ENDO`, `REACTION_NEUTRAL` (OKLCH lightness 0.89), `REACTION_INK`.

## Tests

`native/tests/game/test_look_b_1842.cpp`: the corner is 2 px and a quarter of a height where smaller; the three reaction colours are within 0.01 of
each other in OKLab lightness (and about 0.89); the four icon colours differ and each tint is paler than its colour. Nothing draws with them yet.

## Records

None: no behaviour moves.
