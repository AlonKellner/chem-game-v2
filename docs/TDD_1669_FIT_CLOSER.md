# Stage 1669: fit closer, and no zoom out past the grid

GAME_SPEC §13.1 "The view of the room". The user, play note 4, 2026-12-27: "The margins for `fit` are too large. On most
levels, the default view fits the entire grid within, and the grid is the definition of the level bounds. The farthest
zoom should at most fit the entire grid on screen, no more than that. In general, fit should be closer."

The first sentence describes the opening view that is (on most levels it already fits the grid): the opening view is not
changed. The note asks two things, and this stage does those.

## The note's parts, and where each is tested

| Part | What | Test |
|---|---|---|
| the farthest zoom: "at most fit the entire grid on screen, no more" | the wheel and a hand's drag stop at the grid: `view_least(room, limit)`, `Impl::view_limit` (the grid with its front's `BENCH_SHOWN` px, and what is placed past it, within the room) | `test_fit_closer.cpp`: zoomed in, then out as far as the game allows at three points of the screen, on five benches of four grids (56 x 30, 40 x 20, 75 x 40): no more than the grid is shown on its tighter side, and a pan to the limits stays within it |
| "fit should be closer" | the top bar's "fit" (`Impl::fit_view`): what is placed, and the squares a lesson's step asks the hand to reach, with `FIT_CLOSE` = 0.05 of its size on each side (the opening view keeps `FIT_MARGIN` 0.25), no closer than `FIT_MOST` (4x), never wider than the grid | `test_fit_closer.cpp`: the pure `view_fit` margin, closer than the opening view's; "fit" pressed at a person's pace on three benches: as close as the opening view, never wider than the grid, Home the opening view again; a lesson's far square in view after "fit" |
| "the default view fits the entire grid" | not changed | the existing first-view cases of `test_view.cpp` |

## The rule

- **The margin: a twentieth.** A general share of what is fitted (not a pixel padding): a small thing fits at 4x, a grid-wide
  one at the grid. `FIT_MARGIN` (the opening view's quarter, the user's word of Stage 290) is as it was.
- **The farthest zoom.** `view_zoomed` takes no view out past `view_least`, and never takes a view in that is farther out
  already (the "whole" view, 1x, is the screen's whole room, not a zoom); `view_within` keeps a view at or past it inside the
  limit, centred where the room is larger than the grid. The wheel, the pan and `fit_view` use it; the first view, the keys'
  reveal, a resume and the "whole" button are as they were.
- **The fit command** is shown where the view is not the first view (as before) and goes to `fit_view`.

## Found with it, mended: the way to a bar

On the `tap` lesson, seen whole (1x), a hand going straight from the small vessel under the tap to its fill bar crossed a
place that was neither (the vessel's drawn body is narrower than the gap to its bar), so the bar went and a press on it
filled nothing (traced on the runners: `stand_vessel` -1 at the press). Mended in `tap_stand_frame` (`ui_tap.cpp`): the bar's
hover zone is the hull of the vessel as drawn and the bar's zone, a general rule (the way to a control is the control's).
Test: `test_fit_closer.cpp`, the whole view, a hand from up-left to the vessel, rested, straight to the bar, a press: the tap opens.

## Tests whose measure changed (the user, play note 4, 2026-12-27)

`test_view.cpp`, the Stage 42 case: pressed, "fit" was the first view (`== first`); it is the fit now, as close or closer
(`scale >= first.scale`, `<= FIT_MOST`).

## Found, not mended: a carried vessel jumped when the pointer left the room (not shown on main)

Seen in this stage's own earlier runs (a closer opening view, since dropped): `Ui::pointer` (`ui.cpp`, "viewed = zoomed() &&
in_view(x, y)") gives `hand_px`/`hand_py` the layout's coordinates only while the pointer is on the room's part of the screen
and the screen's own where it is not, and the tap held test measured a held vessel moving 288 px and 257 px in one frame as
the hand crossed the top bar (y = 64). Owner Screen if it is real. Run on main (de553817b6, a throwaway test, `data/benches/tap.json`,
the bench's `beaker_1000ml` taken in hand at 3.6x by the wheel, the hand moved 6 px a frame straight up across y = 64): the
largest step of `held:beaker_1000ml` was 6.0 px, so main did NOT show the jump in that reproduction
(https://github.com/AlonKellner/chem-game-v2/actions/runs/52199028451). So it is not shown to be pre-existing; it may need the
hand's own ease at a closer view. The reproduction is now a test of this stage (`fit: zoomed, a vessel in hand moves by the hand's own step ...`), its limit one
pointer step (6.01 px), set from main's measured 6.0 px; its reading on this stage's tip (9ab30ce9b3 and the test commit; https://github.com/AlonKellner/chem-game-v2/actions/runs/52199530541): 6.00049 px, main's 6.00049 px.
Not marked known-wrong.

## Changed measure: meniscus_stripe's region

`tools/test_meniscus_stripe.sh` reads a 200 by 10 region of the play's close mark. The view's pan now stays within the grid, so
the same picture stands 202 px further right (read on the runners, the lit liquid's left edge at row 653: 990 on main
(https://github.com/AlonKellner/chem-game-v2/actions/runs/52205687335), 1192 here (https://github.com/AlonKellner/chem-game-v2/actions/runs/52205690592);
every row and width the same). The region is the same cut of the picture: `926,824,200,10` -> `1128,824,200,10` (x + 202).
The guard (1000 lit pixels) and the limit (100) are as they were.

Why, and what was read (a throwaway probe printing the play's last mark's scene, never pushed to the stage branch; the same
play, main de553817b6-era `origin/main` vs this tip). The dichromate beaker, the play's last mark: layout left 964.18 on main
(https://github.com/AlonKellner/chem-game-v2/actions/runs/52223652433), 1166.33 here
(https://github.com/AlonKellner/chem-game-v2/actions/runs/52223648632): the vessel stands 202.15 layout px further right, the
same 202 as the region's move; the view's scale is the same 2.4414 on both and its x 749.81 -> 667.01 (the pan stays in the
grid), so the beaker's drawn left edge is 523.38 -> 1219.05 on the screen, its size 301.15 by 616.31 on both. Not reconciled:
the lit liquid's left edge moved 202 px on the screen (990 -> 1192, the dump's own x) where the beaker's drawn left edge
moved 696, so the region follows the lit liquid (what the check reads), not the beaker's rect; the play's pointer steps are
squares on screen, so a view that stands elsewhere puts the carried vessel elsewhere. The check on a picture with the
stripe put back (a corrupted trace of this tip's own close mark: 300 lit pixels' green raised by half their red, the rest as
drawn): as drawn 34 yellower pixels of 1620 lit (at most 100); corrupted 334 (the check fires).

## Records

The opening view is as it was: no screenshot or golden moves.
