# Stage 1669: fit closer, and no zoom out past the grid

GAME_SPEC §13.1 "The view of the room". The user, play note 4, 2026-12-27: "The margins for `fit` are too large. On most
levels, the default view fits the entire grid within, and the grid is the definition of the level bounds. The farthest
zoom should at most fit the entire grid on screen, no more than that. In general, fit should be closer."

## Before

`view_fit` grew what it fits by a quarter of its size on every side (`FIT_MARGIN` 0.25), and the wheel and the hand could
take the view out to 1x, the whole screen's room (the bench's 1120 px grid in a 1920 px room, a third of it wall).

## After

- **The margin: a twentieth.** `FIT_MARGIN` 0.05 (of the fitted box's own size, every side), one rule for every level and
  for "fit", Home, Ctrl/Cmd+0 and a play's first view alike; `FIT_MOST` (4x) is unchanged.
- **The bounds: the grid.** `Impl::view_limit` (`ui_notebook.cpp`) is the level's bounds: the bench's grid
  (`BENCH.x, BENCH.y`, `cols * square` by `rows * square`) with its front's `BENCH_SHOWN` px under it, and whatever is
  placed past it (a tall vessel, a tubing) so nothing placed is ever cut off. No level is special: the grid is the level's.
- **The farthest zoom out** is `view_least(room, limit)`: the scale at which the limit just fits the room whole (the
  tighter of its two sides), never below 1x. `view_zoomed` takes no view past it (a view already farther out, the
  `whole` view's 1x, is not taken in by a zoom out), and `view_within` keeps a view at or past it inside the limit,
  centred in the side where the room is larger than the grid. The wheel, a trackpad's pan and the first view
  (`default_view`) use it; the keys' reveal, a resume and the `whole` view (`Ui::whole_view`, the 1x room, the tests'
  and the replay's) are as they were.

The margin rule is general (a share of what is fitted), not a pixel padding; `view_fit` with a box smaller than the grid
fits it with a twentieth's margin (the pure function, the `fit` case of `test_view.cpp`); the opening view fits the level's bounds.

| Phase | What | Test |
|---|---|---|
| 1 | the farthest zoom out on the demo, titration, a 40 x 20, a 75 x 40 and a puzzle's bench: wheel out at three points, then a hand dragged to the limit: scale above 1x, no more than the grid on its tighter side | `test_fit_closer.cpp` |
| 2 | the margin: `FIT_MARGIN` <= 0.05, the fit's gap a twentieth, the limit held, the first view no farther out than the grid | `test_fit_closer.cpp` |

Fail first (on main): the wheel took each bench to 1x (no scale above 1), and the fit's margin was 0.25.

## The way to a bar (the gate's `verify_golden.tap`, person mode)

With the closer fit the `tap` lesson opens at the 4x cap and its drop target `square:40,16` is no longer in the first view,
so the person presses "whole" and the second step's bar press is at 1x. Traced on the runners: at 1x the vessel under the
tap is 46 px wide and its drawn body is narrower than the gap to its bar, so a hand going straight from the vessel to its
bar crossed a place that was neither (`stand_vessel` -1 at the press, the bar gone, no fill). A real player's hand does the
same. Mended in `tap_stand_frame` (`ui_tap.cpp`): the bar's hover zone is the hull of the vessel as drawn and the bar's zone,
a general rule (the way to a control is the control's), not a lesson's. The golden is not re-recorded, no limit widened.
Test: `test_fit_closer.cpp`, the whole view, a hand from up-left to the vessel, rested, straight to the bar, a press: the tap opens.

## Tests whose measure changed (the user, play note 4, 2026-12-27)

`test_view.cpp` (the pure `view_fit`, the user, play note 4, 2026-12-27): the Stage 290 fit case (name, the fitted scale `ROOM_W / (460 * 1.1)` from `1.5`, the box's left edge at
`ROOM_W * 0.05 / 1.1` from `ROOM_W / 6`) and the first-view case's gap beside what is placed (0.03 of the room's width, from
0.1), each only where the margin is.

## Records

The first view of every experiment is a little closer, so a golden or a screenshot that shows it moves: the records are
remade on the runners and listed (`make records`, `make approvals`).

## The user's note 4, its three parts and where each is tested

| Part | Rule | Test |
|---|---|---|
| (a) "the default view fits the entire grid within" | the opening view is the grid whole, with what is placed past it | `test_fit_closer.cpp` (first view is the grid whole, on four grids), the 18 screen tests that need a view with the lesson's squares on it |
| (b) "the farthest zoom should at most fit the entire grid on screen, no more than that" | the wheel, the pan and the "whole" button stop at the grid | `test_fit_closer.cpp` (zoom out at three points, pan to its limits; "whole" after a zoom in is the first view) |
| (c) "the margins for `fit` are too large... fit should be closer" | `fit_view`: what is placed (and a step's squares) with a twentieth, not a quarter | `test_view.cpp` (the pure `view_fit` margins, the Stage 42 case), `test_fit_closer.cpp` (fit closer than the opening view and never wider than the grid; the step's far square in view) |

## The opening view is the grid whole (after the wide run, 52161983804)

The first mend left the opening view fitted to what is placed (twentieth margin, at most 4x): 18 lab tests that read the
screen's geometry then failed (the burner's card no longer over the balance, a panel's zone, rays past the view's edge, the
author bench's `square:22,14`, lessons' squares out of the first view: `tap`'s `square:40,16`, gestures_2 `balance_away`,
gestures_4 `spectro_take_out`, ...). Each was a lesson or a test needing a square of the grid that a tight fit left off
the screen, so the rule is the user's own: "the grid is the definition of the level bounds" and "on most levels, the default
view fits the entire grid": `default_view` fits the level's bounds (`view_limit`: the grid and what is placed past it)
with `FIT_MARGIN` (a twentieth), where the screen allows, never farther than the grid whole, so the opening view of a level with
something placed is the grid whole (1.58x for a 56 x 30 grid), the farthest zoom out. **The fit command is a second view** (note 4's third part, "fit should be closer"): the top bar's "fit" (`Impl::fit_view`) is what is placed with `FIT_MARGIN` (a twentieth of its size) more on every side, no closer than `FIT_MOST`, never wider than the grid, and is shown wherever the view is not it (also at the opening view when the content is compact); Home, Ctrl/Cmd+0 and a reset are the opening view (the grid whole). The fit's box also holds the squares a lesson's step asks the hand to reach (`step_gestures`' `square:C,R`). `test_view.cpp`'s Stage 42 case changed with it (the user, play note 4, 2026-12-27): at the first view "fit" is shown (it was hidden: the fit was the first view), and pressed it is closer than the first view (`>` its scale, `<= FIT_MOST`; it was `== first`). The 'whole' button is the opening view now (the grid whole; it was 1x, the screen's whole room): it is shown wherever the view is not that, so the player's farthest view is the grid's too (`Ui::whole_view()`, the API the tests and the journal use, is as it was).

No other test's measure changed: the three
tests changed in the first mend (`ui_tap_held`, `puddles`, `knob_area_screen`) and the author mode's own first view are
back as they were on main. Nothing is special-cased: an empty bench opens as before (its middle, 2x).

**Found, not mended: a carried vessel jumps when the pointer leaves the room.** Predates this stage; owner Screen. `Ui::pointer`
(`ui.cpp`, "viewed = zoomed() && in_view(x, y)") gives `hand_px`/`hand_py` the layout's coordinates only while the pointer
is on the room's part of the screen and the screen's own where it is not, so a vessel in hand drawn at the hand moves by the
view's offset in one frame as the pointer crosses the top bar's edge (y = 64) at any zoom above 1x. Reproduction: open
`data/benches/tap.json` zoomed to 3.6x by the wheel (the first fit, before the opening view was the grid whole), take `beaker_250ml` in hand by a click, and move the pointer straight up
across y = 64 a frame at a time: `held:beaker` (`Ui::locate`) moves by hundreds of pixels in one frame (measured on the
runners at the tap held test: 288 px and 257 px, the hand at (286, 56) in the top bar). The tap held tests no longer reach it (the opening view is the grid whole); it is not marked known-wrong.
