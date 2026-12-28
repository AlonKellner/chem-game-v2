# Stage 1685: the pour's bars stacked about the press, the target on the pointer's side, a running pour's bars a quarter opaque

GAME_SPEC §13.26 "The stacked bars". The user, 2026-12-27 23:53Z: "the side of the cursor should dictate the side of the target line";
"from now on I want the bars of the pouring vessel and the bars of the target vessel to be horizontally aligned, both an equal vertical
small margin distance from the pouring click position, and always the same height ... the player clicks, and then brings their cursor
up or down to decide how much to pour, and left or right to decide whether to focus on milliliters or layers." 2026-12-28 07:44Z: "Pouring
bars: 2, Stacked". 07:46Z: "Shifting away is fine. When the pouring is in progression, the bars should be semi transparent, so the
player can see the rendered pour animation. Maybe 25% opacity?"

## After

- `Ui::Impl::bar_stack(left, y)`: the pairs' left (the press's x less half of `BAR_FULL`, kept in the view) and the height of the
  press (kept `BAR_STACK_GAP` + `BAR_PX` from the view's top and foot, so the stack shifts as one near an edge). `pour_bar()` is the
  pouring vessel's pair above it (its foot `BAR_STACK_GAP` (14 px) over the press height), `into_bar()` the target vessel's under it (its top the same
  margin under); both 300 px tall, both in the same two columns, `out` 1 (the words to the left).
- The target on the pointer's side: while a pour is driven, `pointer_on_layers` is true at or right of the pair's centre line (the
  pair's x + `BAR_FULL`/2), for either pair, so the layers' column's line stands at the pointer's height there and the mL column's
  left of it.
- The gap between the pairs (`BAR_STACK_GAP` each side of the press height) chooses nothing once the pointer has moved: `bar_target` returns what is held there. A press's `bar_ml` is 0 as on main and the dead zone
  is SNAP_PX as on main, so a press held still pours all of it after the bar's wait (the user, 2026-12-08 23:21Z: "if the cursor didn't move
  up or down after one second - the pour starts, with the goal of pouring the full vessel"; Judge's ruling, 12-28).
- A running pour (`Hand::Pours`, not a tap's fill): `paint_bar` draws the bar's frame, fills, marks, words and wedges at `POUR_VEIL` (25 %)
  of their alpha, eased over 0.25 s on the screen's clock (`bar_veil`), the target's line and its words solid.
- 1678's two majors: `at_rest()` counts the bars' eases (`bars_easing`: a slot's, a crossing's, the veil's) so a slow bench's frame is
  not kept short through them; a wedge is drawn only where the line can lock (a pour's bar: every boundary; the target pair: the boundaries
  of the pouring vessel's layers as they would lie in it, and no mark past what is poured; a tap's fill: from what is held up).

| Phase | What | Test (`test_bar_boundaries.cpp`, at a person's pace) |
|---|---|---|
| 1 | the line on the side of the pointer, at its height, either side of the centre line | "the target line stands on the side of the pointer" |
| 2 | the pairs one above the other, one height, one pair of columns, the gap between | "the pouring pair and the target pair stand one above the other" |
| 3 | nothing pours with the pointer in the gap, a pour from the foot of the pair does | "nothing pours with the pointer in the gap" |
| 4 | a running pour's marks a quarter of their alpha, the target's line solid | "a running pour's bars are a quarter opaque" |
| 5 | a wedge only where the line can lock | "a wedge is drawn only where the line can lock" |

The 1678 and 1665 tests are moved to the new geometry (`Pouring`: the columns at x 799 and 835, the pouring pair's foot at 750, the
pointer starting on the pouring pair): "a pour aimed at a boundary" no longer needs the layers to differ at the start.

## The review of e83ce49b6, mended (Judge's ruling, q1875)

- The side has play: the press starts on the side the pointer stands on to its pair's centre line (a pair shifted in from the screen's side leaves the press off the line: right of it by more than 5 px is the layers' side from the start; in the open the press is on the line, the mL side), a side is kept until the pointer is 5 px past the centre line the other way
  (`side_follow`), and `crossed` compares that kept side before and after a move. The seven shake cases are back at the press's x
  (`mx()` removed), the sideways shake sweeps 30 px as on main (`fx - k % 30`, left of the line: the mL side); two cases new: "a hand shaking by 3 px at the centre line going
  straight up stays on one side" (passes on base: no, it fails there), and the layers' side kept while it shakes.
- The words of each pair stand on the pointer's side whatever its height (own ease per pair; `words_side` removed, so a tap's fill bar never
  reads a stale one); a case on the lower pair: "the target pair's words stand right of the layers' column when the pointer is there".
- The stack's right clamp leaves room for "100% of the layer".
- Wedges on the pouring pair's mL column only at the boundaries between its layers and its surface (what `bar_target` locks); its layers'
  column at every slot edge.
- GAME_SPEC's clause says a press held still pours all of it after the bar's wait; `bar_anchor` and its members (dead) removed.
- One case weaker, named: "a pointer coming late": the surface line has come down onto the boundary by then, so the case asks for a line, not two.

## The user's words beside the changed old cases

Every moved case keeps its assertion and changes only where it stands or reads, by the layout the user chose.
- The geometry cases (Stage 1678's columns, the target bar beside the vessel, the level lines, the overflow "between the bars"): the user,
  2026-12-27T23:53Z, "the bars of the pouring vessel and of the target vessel horizontally aligned, an equal small vertical margin from the
  pouring click, always the same height"; 2026-12-28T07:44Z, "Pouring bars: 2, Stacked".
- The cases that read the mL marks (BarPour, LayeredPour, puzzle 1232, the text player's `h >= 299`, Stage 1693's cases): the pointer reads
  the mL column left of the centre line and the layers' column right of it, 23:53Z: "the side of the cursor should dictate the side of
  the target line"; the pairs shift as one to stand whole, 07:46Z "Shifting away is fine".
- The held-still cases are unchanged: 2026-12-08T23:21Z, "if the cursor didn't move up or down after one second - the pour starts, with the
  goal of pouring the full vessel".

## Fail-first (Stage 1697)

passes on base: the held-still cases, the unshifted-stack case's mL half and the bench cases moved only in x: they state behaviour main already has.
The new cases (side, stacked pairs, gap, veil, lockable wedges, words' side) fail on base.

## Not done, named

- `at_rest`'s new clause (`bars_easing`) has no test of its own: the bars exist only while the hand is down, which `at_rest` already
  refuses; it covers a tap stand's hovered bar and the veil's tail after the pour's end. `passes on base: the wedge case: the test counts where the wedges stand and the base drew none more than the new rule does on this bench`.
- The pictures of the veil at 25 % and 40 % are the stage's ask.

## Passes on base

These old cases are moved to the stacked geometry and state behaviour main also has; the new layout is only where they stand (fail-first, Stage 1697):

- passes on base: puzzles: the oil poured off the water by a hand pointed near the line between them on the pour bar, held there: the bar's target is the line, and the oil goes over with no water (Stage 1232): the line is aimed by the mL column at the same marks on both layouts; only the x moved.
- passes on base: ui: the pour bar's target is a level line across the bar alone, on its liquid, wherever the pointer is: past the bar's sides, over its top, under its foot (Stage 345): the line's reading is the same on either layout; only the bar's place moved.
- passes on base: ui: the pour bar's target locks onto a mark of either bar within a few pixels of it, not further; a move across that leaves the target where it was does not start its second again (Stage 381): the lock is unchanged, only the pointer's column moved.
- passes on base: ui: a pour that would overflow what it pours into says so: the target bar's line at its brim in red, its outline red, a warning over it, "spills N mL"; driven under its brim, none; the pour is not refused (Stage 381): the warning is unchanged, only the aimed heights moved.
- passes on base: ui: a person pours to the flask's 100 mark by the target bar, brought there in half a second and shaking, then corrected mid-pour to its 150 mark: the flask ends at 150 by its marks; every invariant held (Stage 381): the pour's result is unchanged, only the column moved.
- passes on base: ui: the pour bar of a layered beaker says the volume at each boundary between its liquids and at its surface, and its target's volume (Stage 345): the words are unchanged, only the column moved.
- passes on base: ui: a person pours the top of a layered beaker to a mark by its bar: shaking hands keep the target, a correction mid-pour is followed, what is left ends at the mark and the layer under it stays; every invariant held (Stage 345): the pour's result is unchanged, only the column moved.
- Judge's mends (q1882, q1886): main's "a pointer coming late" case stands as it was (the pointer off the column for 120 frames, then over to the
  layers' column, two lines required, the boundary where it stood, half the bottom layer left), with only the stacked pair's places changed
  (x 760, `kLy`, `kFoot`); `bounds_at` counts the surface also where the target's line covers its 1 px line, by the top of the liquid's fill (the
  ease of the target onto the surface hides it; nothing had poured by frame 20: my earlier reason was wrong). Beside it, a new case of this
  stage: a part of the top layer has truly poured (8 mL, by what the vessel holds) and the pointer comes over late; both lines stand, the boundary
  where it stood, the surface's line come down, half the bottom layer left. The 1678 wedge case asks for both edges on the layers' column again,
  looking at the fixture's own reach (nothing poured, the surface is a stop); the other half is in "once part of the top layer has poured": part
  poured, the edge above the surface has no wedge. The Stage 1232 oil-off-the-water case (test_puzzles.cpp) points at the mL column by the bar's
  centre (a hand's wobble of the noisy reach in the case carried the pointer more than 5 px right of the line, a true change of side, so the case aims at the mL column by the bar's centre). A new case in test_ui_tap_held.cpp: a tap's fill bar words
  its target in mL after the fill, never as a share of a layer.
- passes on base: ui: the sideways shake in the 381 case ("locks onto a mark"): it sweeps 30 px at the press's x as main's does; the base draws no centre line to cross.
- passes on base: tap held: the fill bar's words stand on the mL side, its target told in mL after the fill, never as a share of a layer (Stage 1685: the pour bars' side is the pour pair's own): the base had no stale side to read at this bench; the case guards the removed `words_side`.
- q1877 (Judge): the pouring pair's layers' column locks only at slot edges still within what the vessel holds (`pour_most`), so once the top
  layer has poured away no wedge stands above the surface; a new case holds it, and 1678's wedge case asks for both edges on the layers' column again, as main's does (looking before anything has poured).
  The old requirement that the two layers differ (>0.5 mL) is back in the "100% of the layer" case (they differ by 0.73 mL there).
- The 345 level-line case asks for the line at its exact height again (the review's refusal, the inbox): on the mL column at the told target's
  height (`pourbar:target`) for every point, and on the layers' column at the pointer's height (within 1.5 px) where the pointer is on that side and on
  the pair. It looks 20 frames after each move, painting each frame: the line reaches its target in 16 frames (traced frame by frame at the point that failed: 690.0, 689.9, ... 684.67, 684.60 at frame 16, one ease, no second one). The earlier failure at 20 was the test painting once after the 20 frames, the ease stepping by the clock between paints at most 0.1 s; a screen paints every frame.

- A new case: a press at the screen's right edge (the pair shifted in, the pointer right of its line) and at the left edge, then straight up by a
  shaking hand: the words read one side from the pointer's entry into the pair to the last frame. It cannot see the press frame itself: the
  pointer stands under the pouring pair's foot there, both columns' target lines at what is held, and the frames drawn before its entry are the
  same with the press taking its side and without (checked frame by frame, ten of them); the press takes the side itself so that the first pixel
  of movement does not turn it over (`crossed`) with the pointer already where it should be. The case holds what the player sees.
- passes on base: puzzles: the oil poured off the water by a hand pointed near the line between them on the pour bar, held there: the bar's target is the line, and the oil goes over with no water (Stage 1232): the pointer's column only changed to the mL column the base always read; the case's checks are as before.
- The review of 95ff14c9d: the Stage 345 "numbers" case takes the pouring pair's outline by its height (the target pair is painted after it); the case "once part of the top layer has poured" is named for what it does; the veil lifts when the stream has stopped (the target reached, the button held): the bars are whole to read what is left; the spec's "To a mark" clause and the comment in `bar_target` say the gap about the press pours nothing.
- passes on base: ui: the pour bar's own marks and numbers are drawn over its other notes: nothing drawn after a number covers it, nor its "max" the 500 by it (Stage 345): on main there is one pair, so the outline it reads is the pouring pair's; the height filter only keeps that with the target pair beside it.
- The review of ecaca4d14 (minors, mended with Judge's ruling of 1891): the veil case looks again once the target is reached with the button held (the bars whole, the line the same); the veil's goal is one function (`veil_goal`) for the paint and `bars_easing`; the wedge case asks for the boundary's own wedges at `kFoot - 100` while the pour runs; the spec's stacked-bars clause, the target bar's and the pour bar's places, and the comment at the side's reading say where the press starts and where the pairs stand.
