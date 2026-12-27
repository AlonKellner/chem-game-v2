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

The margin rule is general (a share of what is fitted), not a pixel padding: a small thing fits at 4x with the same
proportion, a grid-wide one at the grid, and the top bar and the booknotes' columns are not in the room's rectangle.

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

`test_view.cpp`: the Stage 290 fit case (name, the fitted scale `ROOM_W / (460 * 1.1)` from `1.5`, the box's left edge at
`ROOM_W * 0.05 / 1.1` from `ROOM_W / 6`) and the first-view case's gap beside what is placed (0.03 of the room's width, from
0.1), each only where the margin is.

## Records

The first view of every experiment is a little closer, so a golden or a screenshot that shows it moves: the records are
remade on the runners and listed (`make records`, `make approvals`).

## The gate's three screen tests (run 52152338480), each changed measure at the same scale

Each is the user's word only where note 4 requires it (the user, play note 4, 2026-12-27): the opening view of a bench is now
1.364 times larger (a twentieth's margin, 1 + 2 * 0.05 = 1.1, for a quarter's, 1 + 2 * 0.25 = 1.5; 1.5 / 1.1).

| Test | Old value (old scale) | New value (same scale) |
|---|---|---|
| `test_ui_tap_held.cpp` "moved mid-fill...", the vessel's most travel in a frame back to the hand (SM1) | 60 px | 60 * 1.5 / 1.1 = 81.8 px (measured at its peak: 76.4 px, a smooth ease, 107 px only where the hand was in the top bar) |
| `test_puddles.cpp` a puddle's drawn height | 4 px at the old view (at most 4x: 4 / (5.875 px per cm * 4)) | 0.1702 cm thick (the film is 0.169 and 0.165 cm) and drawn within a pixel of its thickness at any view |
| `test_knob_area_screen.cpp` `square:22,14` of the author bench on the screen | in the first view (a quarter's margin) | not changed: an author now opens on the grid whole (`default_view`, `author_open`): the level's bounds are what an author works on |

`square:22,14` is inside the 56 x 30 grid; the closer fit had cut it off, so the opening view of an author is the grid.

**Found, not mended: a carried vessel jumps when the pointer leaves the room.** Predates this stage; owner Screen. `Ui::pointer`
(`ui.cpp`, "viewed = zoomed() && in_view(x, y)") gives `hand_px`/`hand_py` the layout's coordinates only while the pointer
is on the room's part of the screen and the screen's own where it is not, so a vessel in hand drawn at the hand moves by the
view's offset in one frame as the pointer crosses the top bar's edge (y = 64) at any zoom above 1x. Reproduction: open
`data/benches/tap.json` (first view, 3.6x), take `beaker_250ml` in hand by a click, and move the pointer straight up
across y = 64 a frame at a time: `held:beaker` (`Ui::locate`) moves by hundreds of pixels in one frame (measured on the
runners at the tap held test: 288 px and 257 px, the hand at (286, 56) in the top bar). The test keeps the hand in the room
(`std::max(b.at.y - 200, 140)`) and is not marked known-wrong.
