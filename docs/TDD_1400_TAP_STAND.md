# Stage 1400: the tap, hands-free (tap track T5)

The user (2026-12-24, the tap track): "hands-free: a vessel standing under the tap shows its bar, pressing a height
starts filling to it". The inbox (q1372, 2026-12-25): "T5 hands-free (rest opens bar, press fills; keys: arrows +
Enter)". Session Screen (2026-12-25) on the keys: the bar a stop of the vessel's square reached by Tab, a slider in the
tree, the arrows through the pour bar's own branch (`bar_step`, recorded), Enter fills, Esc back to the square; not the
menu key.

## What changes

- **The screen** (`ui_tap.cpp`), nothing in hand: `tap_stand_frame` finds what the hand rests on, a vessel a water tap
  runs into (`runs_into`), and after `CHIPS_REST_S` (0.3 s, the pair chips' rest) shows its bar (`bar_beside`, the one
  Stage 1398 built for a vessel held under the tap: beside it, on its side away from the pillar, its foot at its foot).
  It stays while the pointer is on the vessel or on the bar (its box and a gap's margin), or while a fill runs; the
  vessel moved from under the tap lets it go. Over the bar the line follows the pointer, locked onto the stops (what
  it holds, its marks, its brim: `bar_line`).
- A press on the bar (`press_stand_bar`, before anything under it): `fill {tap, to_ml}` to the line (less its bed);
  at or under what it holds, the tap shut (`cap 0`). The fill is the lab's (Stage 1378), so it goes on with the hand
  away. Its end (the tap seen open, then shut): said once, "Filled from the tap to N mL: <vessel>".
- **By the keys**: the focus on the vessel's square shows the bar at once. The bar is a stop of that square, after the
  vessel's own (`fill:<id>`, role slider, group the bench's; its value "N mL in it; to be held: M mL"), so Tab reaches
  it. Focused there: Up and Down step its line a mark (`bar_step`, as a pour's, recorded as keys are), Enter or the space
  fills to it (recorded); **while it fills, Enter stops it** (session Screen's: the tap shut, said once, "The tap
  stopped: N mL in <vessel>"; its value then "filling to M mL: Enter stops it"), and Down to what it holds and Enter
  does too. Esc goes back to the square and leaves the fill running: hands-free, the fill is the tap's own and ends at
  its line.
- `locate`: `bar:tap` is the tap's bar, held (1398) or standing (1400); `fill:<id>` is the standing one's stop.

## What a reading means

The bar reads what the vessel will hold after, by its own marks (Stage 1398's reading). What is said is the line as
the marks read it: a 250 mL beaker filled "to 175 mL" holds 169 mL of water, its print's scale (`print_scale`) 1.035
(a beaker's printed marks are approximate). The tests compare the water by its marks.

## Tests

- `test_ui_tap_stand.cpp` (a person's pace, 3): the pointer rested on the beaker under the tap shows its bar (none
  with the hand elsewhere); over to the bar's middle and pressed, the hand away, it fills to the line (175 by its
  marks, within 1 %), the tap shut, said once, the bar gone, nothing more runs. By the keys: the focus on its square
  shows the bar; Tab to `fill:beaker`, Up twice (nothing runs), Enter: filled to the second stop by its marks (50),
  said once; Esc back to `square:21,16`. Up to its brim, Enter, half a second, Enter again: the tap shut within 6
  frames, short of the line, "The tap stopped" said once and no "Filled", nothing more runs.
- Run alongside: `test_ui_tap_held.cpp` (4), `test_ui_tap_front.cpp` (5), `ui: *pour*` (33), `ui: *bar*` (21), `*keys*` (19).

## Records

None moves: no bench, experiment or play has a vessel under a tap rested on, and the lab is unchanged.
