# Stage 1669: fit closer, and no zoom out past the grid

GAME_SPEC §13.1 "The view of the room". The user, play note 4, 2026-12-27: "The margins for `fit` are too large. On most
levels, the default view fits the entire grid within, and the grid is the definition of the level bounds. The farthest
zoom should at most fit the entire grid on screen, no more than that. In general, fit should be closer."

The first sentence describes the opening view that is (on most levels it already fits the grid); the note asks two things.
A first round of this stage clamped every view at or past the farthest zoom to the grid, panned and zoomed alike; the
review found that slid the bottle from under the wheel's pointer (the meniscus play's bottle, 202 px over four notches,
which is what moved `meniscus_stripe`'s picture) and broke "zoomed about the pointer". The rule below is the mended one.

## The note's parts, and where each is tested

| Part | What | Test |
|---|---|---|
| the farthest zoom: "at most fit the entire grid on screen, no more" | one floor, `view_least(room, limit)` (`Impl::view_limit`: the grid with its front's `BENCH_SHOWN` px, and what is placed past it, within the room), for the wheel, a zoom in from the whole room (one notch in rests at the farthest at most) and the opening view of a wide bench (`default_view`'s last step) | `test_fit_closer.cpp`: zoomed in then out as far as the game allows at three points of the screen on five benches, no more than the grid on its tighter side; whole room then one notch in, and the opening view of demo, torricelli and density_column, no wider than the grid |
| "fit should be closer" | the top bar's "fit" (`Impl::fit_view`): what is placed, and the squares a lesson's step asks the hand to reach, with `FIT_CLOSE` 0.05 of its size on each side (the opening view keeps `FIT_MARGIN` 0.25), no closer than `FIT_MOST`, never wider than the grid; shown whenever the view is not the fit already | `test_fit_closer.cpp`: the pure `view_fit` margin; "fit" pressed at a person's pace: strictly closer than the opening view where the opening is not at `FIT_MOST`, never wider than the grid, the button there at the opening and gone once pressed, Home the opening view; a lesson's far square in view |
| "the default view fits the entire grid" | as it was, except a wide bench's opening view is floored at the grid | the first-view cases of `test_view.cpp`; the wide bench above |

## The rule (GAME_SPEC §13.1)

- **A zoom in is exactly about the pointer, always** (`view_zoomed`), also the first notch from the whole room and where it
  lands at the farthest scale: the floor is a limit on the SCALE, not on the PLACE, so the view may stand somewhat off the
  grid, as a pan may leave it ("fit" brings it home). Tests: `test_fit_closer.cpp`, notches in at three points from the
  farthest zoom: the point stays within half a pixel, the new view within the old; the first notch in from the whole room:
  the point under the pointer within a pixel.
- **A zoom out is about the pointer too, and is pulled onto the grid by the weight its scale gains**: of what is left to
  pull, `1 - (1 - w_new) / (1 - w_old)` (`view_on_grid_weight`, a smoothstep of the scale from twice the farthest to the
  farthest), none where `w_old` is 1 (already at the farthest: a further notch out moves nothing). Eased, the one place the
  pointer's anchor gives way; at the farthest the view shows the grid and no more, centred where the room is larger. The
  first form of this applied the whole weight afresh at every event (review: a pinch of 0.99 at 1.9x panned to the room's
  left edge lurched about 680 px). Test: pinches of 0.99 and wheel notches of 0.8, starting at 1.9x panned to each of the
  four sides: no event moves the view more than the same event from the view on the grid, plus the share of the pull it
  gains (and the offset). Read on the pure `view_zoomed` (off the tree), pinch 0.99 from 1.9x pulled to the left edge: the
  grid's corner moves 79, 74, 69, 65, 60, 55, 51, 47, 43, 39, 34, 28, 22, 17, 12, 6 px an event (the plain zoom's own step
  is about 7 of those); the worst of the four sides 79 / 100 / 77 / 16 px (left, right, top, bottom).
- **The pull is owed and paid over time** (the Judge's design call; `ViewOwed`, `view_owe`, `view_pay`, `Impl::view_owed_pay`,
  one mechanism with the fit button's way home, which had none and goes home over the same quarter second now,
  `VIEW_GLIDE_MS` 250 on the screen's clock, a smoothstep). The wheel's scale answers at once; the pull is what `view_zoomed`
  gives apart (`pull`), of what is left after what is owed already; a pan or a zoom in drops it (`set_view` without
  `keep_owed`). A frame at 60 fps from the four sides at 1.9x, wheel notch of 0.8 and a run of twenty pinches of 0.99, the
  pull alone (pure, `test_fit_closer.cpp`): from the left and right edges 56.4 px most in a frame, 13.0 px most change
  between frames, the whole 564 px; from the top 59.6 px, 13.8, 597; from the bottom none owed (the view is on the grid
  vertically). Each is no faster than the fit button's own way home over the same distance (peak = 1.5 x the distance /
  15 frames: 56.4, 59.7 px), starts from rest and ends at rest, paid. The first form paid it all in one frame (696 to 1044 px
  for a wheel notch) and was refused.
- **The pan is as on main**: the room's own clamp; only at the farthest zoom (where there is nothing to pan to) the view
  stays on the grid (`view_within`).
- **The whole room (1x) is the player's own choice** and the button is as it was; a zoom out from it takes no view in, a
  zoom in from it lands at the farthest at most.
- **The fit command** goes to `fit_view`; its button is shown whenever `vw != fit_view()`, the opening view of a level
  included (it was hidden at the opening view).

## Found with it, mended: the way to a bar

On the `tap` lesson, seen whole (1x), a hand going straight from the small vessel under the tap to its fill bar crossed a
place that was neither (the vessel's drawn body is narrower than the gap to its bar), so the bar went and a press on it
filled nothing (traced on the runners: `stand_vessel` -1 at the press). Mended in `tap_stand_frame` (`ui_tap.cpp`): the bar's
hover zone is the hull of the vessel as drawn and the bar's zone, a general rule (the way to a control is the control's).
Test: `test_fit_closer.cpp`, the whole view, a hand from up-left to the vessel, rested, straight to the bar, a press: the tap opens.

## Tests whose measure changed (the user, play note 4, 2026-12-27)

`test_view.cpp`, the Stage 42 case: at the first view `view:fit` was not there (`CHECK_FALSE`); it is now (the fit button is
shown while the view is not the fit); pressed, "fit" was the first view (`== first`); it is the fit now, as close or closer
(`scale >= first.scale`, `<= FIT_MOST`) and the button gone. The Stage 294 acid case (view.11) is as on main (the pan is
the room's own again). `tools/test_meniscus_stripe.sh` is as on main (region `926,824,200,10`, guard 1000, limit 100).

The gesture scripts `data/gestures/zoom.txt` ("says + button fit" after the wheel) and `view_key.txt` ("says - button fit"
after Home) read the old appearance of the button; the fit button is there at the opening view now, so they read the
view's other button, "whole", which a zoom shows and Home takes away (the same gestures, the same keys).

On the bench "fizz" (a flask, nothing near the room's size) the opening view is the grid's, already zoomed, so the "whole"
button is there from the start and a zoom adds nothing the screen's list marks "+", and Home leaves it ("whole" is shown
while the view is not the whole room). The scripts `zoom.txt` and `view_key.txt` read the flask's own card instead
(`says ~ item "flask, conical flask"`, the item the wheel or Home resizes: 390 by 627 after the wheel, 200 by 341 after
Home on fizz); `view_fit.txt` reads the whole screen after `wait 1` and says it has no fit button (`not button "fit"`).
Same gestures, same keys.

The case "no event lurches" (Stage 1669) held a zoom out's step to the event's own step and the pull it gains, the offset
read at the scale the event ended at, in the pull paid at once; at factor 0.99 from the room's right side it read 110.86
px against 102.43 allowed (the offset read from the grid at the old scale, and twice the own step added). It now reads the
event's own step (the zoom about the pointer, `view_zoomed` given `pull`) and the offset left at the new scale, plus 1 px
(1225 checks hold). The limit is tighter in its parts and the same in meaning; nothing was widened for a number.

The three failures of the wide run 52249020471 (code 9b3013f0c), and what was mended (no code changed for them; the commit
after it changed only these tests, scripts and this table):

| Failure | mended | why | limit before / after |
|---|---|---|---|
| fit_closer.8 (110.9 against 102.4 px, factor 0.99, side 1) | the TEST | the case measured the pull paid at once (`view_zoomed` without `pull`), which the screen never does (it owes it, next case), and read the offset from the grid at the old scale; the code's rule (the pull gained by the scale change) was right: the event's own step, and `gained x offset` at the new scale, hold at every one of 1225 checks | `own + gained*(offset + 2*own) + 2` px / `own + gained*offset + 1` px: tighter, not wider (the failing step 110.9 is within the new bound as a check of its parts) |
| gestures zoom (fizz), line 3 `says + button "whole"` | the SCRIPT | fizz opens at the grid's scale, already zoomed, so "whole" is shown before the wheel and nothing marks it "+" | no count or limit; now says the flask's own card changed (`~ item flask`) |
| gestures view_key (fizz), line 4 `says - button "whole"` | the SCRIPT | the same: Home goes to the grid, not the whole room, so "whole" stays | the same, `~ item flask` after Home |
| gestures view_fit (fizz), line 6 `says - button "fit"` | the SCRIPT | said holds only what changed; after `wait 1` the fit button was already gone from the list, so "- fit" had nothing to say | `not button "fit"` on the whole screen (`screen`), after the glide's `wait 1` |

The two shimmer plays (`data/plays/shimmer.json`, `shimmer_vessel.json`, read by `test_rest.cpp`'s Stage 550 case) were
written from the free lab's opening view of 2x ("from the free lab's 2x to 4x and then 8x"). The free lab has nothing
placed, and the farthest zoom is its grid (2.52x), so it opens at that (the first view fits the grid): the plays are
expressed at the same scale, the first zoom two frames of 1.26 (2.52 -> 4.0x, as three were 2 -> 4.0x) and the pan 12.6 px
a frame (252 px, the same 100 layout px as 200 px at 2x). The case read the plays at 5.04x and 10.1x before this (its
elsewhere reading 0.08 levels, under 1); now at 4.0x and 8.0x it reads what main's does (bend 0.609 / 0.757 / 1.127 / 3.039 px
against main's 0.609 / 0.757 / 1.129 / 3.040; 21798, 31296, 33546, 47817 pixels over an even wall against main's 21798,
31296, 33546, 47823; https://github.com/AlonKellner/chem-game-v2/actions/runs/52248393130 and main's
https://github.com/AlonKellner/chem-game-v2/actions/runs/52247420823). The limits (0.01 levels, 1 level) are as they were.

## What moves, listed

The wide run (`make remote-check AREA=lab THOROUGH=1`, every lab entry at every sample, 6 shards;
https://github.com/AlonKellner/chem-game-v2/actions/runs/52225817910) had two failures: this stage's own new easing case
(its check of the end view assumed the view lies inside the grid on both sides; at the farthest zoom the view is wider than the
grid on one side and centred on it, now held so) and the `zoom`/`view_key` gestures above. No golden, record, screenshot or
other entry moved: the fit button drawn at the opening view and a wide bench's floor at the grid moved no digest the lab's
entries hold (no bench's opening view was wider than its grid among the entries run).

## Cases that pass on the base (main without the stage), and why they stay

Run on main's code by Watch: four of `test_fit_closer.cpp`'s cases pass there. They guard what must stay as it was.

- passes on base: `fit: seen whole, a hand that goes from a small vessel under the tap to its bar by the straight way keeps the bar, and a press on it fills (Stage 1669)`: it guards the tap bar's hull. The hand lost the bar at 1x on an earlier tip of this stage (a closer opening view put the lesson's square out of view, the whole press followed, and at 1x the hand crossed a gap between vessel and bar); main's opening view does not meet it, so main passes and so does the hull mend (`tap_stand_frame`), which keeps it so wherever the view stands. It does not show the mend; it holds the way to a bar.
- passes on base: `fit: zoomed, a vessel in hand moves by the hand's own step as the hand crosses the top bar's edge (Stage 1669)`: it guards the hand-step: main's largest step is 6.0 px for a 6 px hand (the tip's 6.00049, the same), so the carried vessel's jump found in this stage's earlier runs is not on main and not on this tip.
- passes on base: `fit: zoomed in a notch at a time, the point under the pointer stays under it to half a pixel and the view stays within the grid it started in (Stage 1669)`: the "exactly about the pointer" guard: a zoom in is as on main (the stage's first form broke it, and the review caught it); it holds that the floor, the pull and the glide never touch a zoom in.
- passes on base: `fit: the first notch in from the whole room keeps the point under the pointer within a pixel (Stage 1669)`: the same guard from the whole room, where the first form's one-floor rule pulled the view.
- passes on base: `goal strip: a player's zoom, pan or grab ends a double click's easing of the view at once: the two never pull against each other (Stage 1722, review)`: mended to read the nearer opening (zoom out half a step, then in 1.3); what it guards, a player's hand ending an easing, is the same on main, so main passes it.
- passes on base: `four_clear_cups: a cup poured into a jug on the shelf above it, and the jug back, with the bars inside the window (Stage 1725)`: mended only in where the first play presses (a third in from the jug's left, near its foot, as the bars stand at a vessel's left); the law it holds, bars inside the window, is main's too.
- passes on base: `a puzzle opened after the view was changed in another one opens at its own fit (Stage 1669)`: a puzzle opened after another's zoom opens at its own fit on main as well (main's fit is the far one); the case guards that the closer opening does not carry the first puzzle's view over.
- passes on base: `puzzle next: on a zoomed view a vessel carried over its place is dropped where the pointer is, not at the raw screen point (Stage 1670)`: mended to zoom about (300,200) since the opening is closer; the drop law is unchanged and main passes it.
- passes on base: `puzzles: a beaker pressed and carried at a person's pace, held down, onto a cup and let go there asks what to pour, and poured by it; onto a free square, it stands there (Stages 1228, 1248)`: mended with `whole_view()` before the play so the vessels stand where the case was written; the carry and the pour are main's behaviour.
- passes on base: `text player: a cup behind the storage panel, pinned open, is said to be under it, not gone; its booknote pressed again, the cup is there (Stage 1230)`: mended with a first click on view:whole so the cup is behind the panel as written; the text player's words are main's.
- passes on base: `view: a zoom is about the cursor, from 1x to 16x, and back to all of the room (Stage 42)`: mended not to expect "fit" at the first view and the scale to stay at most FIT_MOST; the zoom law is main's.
- passes on base: `fit: a play's press on fit rests at the fit of what is placed, the lab on its own thread as the Godot host has it, and not (Stage 1669)`: the case passes without the pay in the threaded branch too (12 of 12 on the earlier tip), so it does not prove that mend the cause of the host's missing fit; the host's fit press was read again on this tip (12-30, puzzle no_room, silent, time-limited): the wheel took the view out to the grid's floor (1.587), a press on fit glided it back to 4.000 (-2838.1, -3240.0) within a quarter second and it rested there (evidence/stage-1669/zoomed_out_no_room.png, fit_press_no_room.png, fit_press_views.txt): the press works in the host, and the earlier dead read is not seen on this tip (its cause was not found: the untried ones below stay untried). The earlier `docs/HANDOVER_1669.md` is dropped. Its facts that the TDD lacked: the gate's a11y_colour.7 failure on an earlier tip (fizz by keyboard, D29, frame 2144, "greenish blue, lightness 61") was not looked at (the later gates pass it); the causes not tried for the host's dead press are a press kept for later (Stage 527) while a batch is in flight, and host frames carrying 0 seconds so that an owed glide's clock never advances.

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

## What happened to meniscus_stripe in the first round

Its play zooms in about the pointer. With the first round's clamp the wheel's zoom slid the bottle 202 px right over four
notches (the bottle under the pointer at x = 1270; the view's x 667 instead of 750), and the lit liquid with it (its left
edge at row 653: 990 on main, 1192 then; https://github.com/AlonKellner/chem-game-v2/actions/runs/52205687335 and
https://github.com/AlonKellner/chem-game-v2/actions/runs/52205690592); its region was moved 202 px to follow. A zoom in is
now exactly about the pointer, the region is as on main (`926,824,200,10`, guard 1000, limit 100). The check fires on a
corrupted trace (300 lit pixels' green raised by half their red: 334 yellower of 1620 lit, limit 100; as drawn 34;
https://github.com/AlonKellner/chem-game-v2/actions/runs/52223648632).

## Records

The opening view is as it was for a bench but a puzzle's (opened at a twentieth of margin between the booknotes, right of the goal strip, below the next button's strip: `opening_view`, tables above) except the fit button (drawn, now, at every opening view with something placed), a wide
bench's floor and an empty bench's (the free lab opens at its grid, 2.52x, not 2x); what moves is listed above.

**The GPU fit plays, read again this round** (`make carry-gpu CARRIED=data/plays/view_moves.json`, no game open, the
headless build then the window under the time limit): the record `bench/carry/view_moves_gpu.json` is held by NEITHER main nor this
tip. On main (the same play, at the main commit read): `zoom_in_again` hole_most 5 where 0 is recorded (WORSE; ghost 0). On this tip:
`zoom_in_again` ghost_most 8 and hole_most 8 where 0 is recorded (WORSE); of 54080 sampled pixels, 0.2 % ghosts and
3.5 % holes in the mean for that mark, the other marks as recorded; `pan` holds nothing (nothing moved). So the mark that
moves is one main already fails, by a few more sampled pixels. Not re-recorded here. `pan.json` and `floor.json` (the
other plays that click "fit", with `flicker` and `shadow_pan`) have no GPU record of their own in `bench/carry/`.

## Six cases the gate found on the merged tip, mended in the test (12-30, run 52785925794)

The puzzles open at their fit now, close on the things between the booknotes, so six cases that read the old far view failed. Each is told
for what changed: the code was right in all six, the case read a layout.

- `view: a zoom is about the cursor ... (Stage 42)`: the first view is the opening view (the fit, in a room that keeps the next button's strip clear), so "fit" is there or not by
  the bench at first, and is there once the view is moved; the scale the fit's last step lands on may be a rounding over `FIT_MOST` (a `1.0001` allowance).
- `goal strip: a player's zoom, pan or grab ends a double click's easing ... (Stage 1722)`: its zoom was a zoom out (0.5), and a zoom out is
  pulled onto the grid over a quarter second, an ease of its own (this stage): the case zooms in (1.3), the double click's ease is what it
  tests.
- `puzzles: a beaker pressed and carried ... (Stages 1228, 1248)`: it looks for a bare square a beaker's footprint fits in; close on the things
  there is none on the screen, so it first sees the bench whole.
- `puzzle next: on a zoomed view a vessel carried over its place ... (Stage 1670)`: the zoom is about a point high on the screen, so the
  button's place maps to a square of the grid (about the bottom left it mapped above the grid and the vessel went home).
- `four_clear_cups: a cup poured into a jug ... (Stage 1725)`: a pour is begun on a bar; the bars stand at the vessel's left, not under its
  middle, so the press is at a third of the jug's width in, near its foot (it was at its middle, a few pixels off the bar: no pour, a press
  that begins none, as designed).
- `text player: a cup behind the storage panel ... (Stage 1230)`: the cup stood behind the panel because the room was seen far; it sees the
  bench whole first.

## The next button's strip (the gate's third run, NX1 of Stage 1670)

With the opening at the fit, `filter_hot`'s funnel label stood under the solved puzzle's "next" button (`NEXT_SOLVED`, y 66 to 100): NX1 held
by the far views only. The opening view's room now starts below that strip and a label's height (`NEXT_LABEL_CLEAR`, 24 px): a puzzle whose
fit is limited by height would open a little farther; read in the host, the three puzzles below keep their scales (1.712, 4.000, 1.823) and puzzle 1's view moves 47 px down the room (y -769.3 to -722.0). The stills and the table below were made again from this build.

## The opening in the Godot host (the Judge, 12-30: puzzles 1, 5 and 26 "too far out")

Read in the host itself, from the list (menu: experiments, puzzles, the puzzle), every frame's view printed (`LAB_VIEW_PRINT=1`),
on a 1920 x 1080 screen, main's opening (the base of this branch) against this tip:

| puzzle | main: scale, view x, y | this tip: scale, view x, y |
| --- | --- | --- |
| 1 `carry_safely` | 1.256, -243.1, -183.3 | 1.712, -680.6, -722.0 |
| 5 `no_room` | 4.000, -2838.1, -3040.0 | 4.000, -2838.1, -3240.0 |
| 26 `both_alone` | 1.337, -263.6, -326.3 | 1.823, -708.5, -888.9 |

The tip's view stands from the first frame and does not change in the 240 frames after (no glide owed). Stills of the three, before
and after, in `~/Library/Caches/chem-game-v2/evidence/stage-1669/` (`before_*.png`, `after_*.png`). The host agrees with the native
test (`LAB_OPEN_PRINT=1`: 1.8231, 1.71228, 4). The window's size is not used for the view: the host draws the screen's own
1920 x 1080 and scales it to the window, so a full-screen window shows these pictures larger or smaller, not a different fit; this
is read from the host's code and from the room printed with each frame (0 64 1920 1080), not played at a second window size.

New case: "a puzzle opened after the view was changed in another one opens at its own fit" (each of the three opened on one screen after
a zoom, a pan and the whole view in the one before, held to the view it has opened alone).

**The print aids**: `LAB_VIEW_PRINT` (host `optics_frame`: one static `getenv` read once, then a bool test a frame) is kept and costs nothing measurable when off. `LAB_BENCH` (a line in `play.gd`) is taken out: the gdscript budget (300 lines) has no room for it; the plays open the puzzle from the list instead.


## The review of the tip (12-30, 8cc0d06ea): what was mended, what is left

(The goal-strip case also holds a zoom out from well above the floor, a variant added at the Judge's word.) Mended in one commit: a pan from a view standing off the grid (after a zoom in from the whole room, or mid-pull) is kept to the
room's clamp, not the grid's, so it is not put on the grid in one frame (the blocker: a lurch of hundreds of px); a zoom out
keeps what is still owed of a "fit" glide in place only, its scale is the wheel's; a "fit" pressed during a goal row's double-click
ease ends that ease; the clear-of-the-goal-strip check names `goals:` (it named `goal:`, a Storage slot, and could never fire); the
first-view case holds that what is placed stands inside the room after "fit"; the spec's opening rule is written (§13.1).
Left, with why: the opening room's top counted from the screen's y is added to the room's y once more (the room starts 24 px below
the strip plus 64: about 7 % farther on height-limited puzzles; mending it moves the three opening readings and the gate again,
owed to the barmarks stage); the strip's width reckoned at GOAL_CHIP_W where long labels grow it (same
stage); 

- passes on base: `goal strip: a player's zoom, pan or grab ends a double click's easing of the view at once: the two never pull against each other (Stage 1722, review)`: with the zoom out variant added (4x in, then 0.8) it holds the law main held; main passes it.
- passes on base: `every puzzle opens at the fit: its things between the booknotes, clear of the goal strip (Stage 1669)`: see its first-line check: main's opening is the far view, inside the booknotes and clear of the strip as well; the case guards that the closer opening keeps that.
- passes on base: `view: a zoom is about the cursor, from 1x to 16x, and back to all of the room (Stage 42)`: now holds that what is placed stands near the room's middle after fit; main's fit does too.

## The second review (12-30, e5a77c121)
Mended: the pan's "on the grid" is read to half a screen pixel (`view_near_grid`), not by float equality (a wheel's glide is a sum of
rounded steps); the farthest-scale drag case pans in all four directions and holds both edges; a zoom out during a "fit" glide drops
the glide whole, with a case; the TDD carries the handover's facts. Left: the opening room's top and the strip's width (above); a case
for a press on "fit" during a goal row's ease (the press sets `goal_view_on` false: owed to the barmarks stage); the table's rows and
CHANGELOG line 6 still call the opening view as it was for benches, which holds; for puzzles they are the table above.
- passes on base: `fit: a zoom out while the view glides to the fit takes the glide's remainder with it (Stage 1669)`: main's fit is at once (no glide to take along), so the view rests where the wheel left it there too; the case guards that the glide this stage adds is not paid on after a wheel.
- passes on base: `puzzle help: at a person's pace: after a cup is taken up and put down, pointing at another cup tells its label, as before anything was chosen (Stage 1371)`: mended only in where the cup is put down (square 24,25, between cups A and B below them, for 20,18, which the closer opening view of one_cup_short no longer shows); every CHECK is as it was, and the case passes on main with either square. Two checks are added right after the put-down (the review of bdfb59b2b found that a first try, 26,25, lies on cup B: the click began a pour and A stayed in the hand): nothing is in the hand, and cup A's place moved; both fail at 26,25 and pass at 24,25 (read from the bench: A at 22,22, B at 26,22, C at 30,22, each 3 by 7 squares, so columns 23-25 below row 25 are clear). The train's gate found it (lab_tests.puzzle_help.12, run 52863484871).
