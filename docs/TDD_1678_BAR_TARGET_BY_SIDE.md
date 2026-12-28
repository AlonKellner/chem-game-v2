# Stage 1678: the bar's target by side (S2c of the screen-information design, q1792)

GAME_SPEC §13.26 "The target by side". The user, 2026-12-27: "the target line follows the pointer's side: mL on the left, a
percentage of the layer at that height on the right, on every bar"; "a pour aimed at a right-side boundary stops exactly at it";
"never a target smaller than one pourable drop"; play note 7: "a visible mark around any value where the target line will snap".

## After

- `pointer_on_layers(bar)`: the pointer's x within the layers' column and half the gap each side. `layers_ml_at(bar, y)`: the
  volume at height y by the layers' scale: slot t = (foot − y) / slot height, locked onto a boundary within
  min(`LAYER_SNAP_PX`, a third of a slot), else a whole-percent share of the slot. `layers_share` is its inverse (slot, share, kind).
- `bar_target` (the pour and its into-bar), `bar_line` (a tap's fill, a standing vessel's) and the `fill:<id>@<mark>` name read
  the layers' column that way; a target within `BAR_NEAR_ML` (one drop) of what is held, or of 0, is that. A press on the layers'
  column of a standing vessel's bar now fills (Stage 1665 swallowed it; its test is rewritten, `test_ui_tap_stand.cpp`).
- `paint_bar(..., driven)`: on a driven bar the words read by side ("50% of the layer" / "of the bed" / "of the air"), the
  target eased over 0.25 s when the side changes (`bar_cross`), the slots' edges eased over 0.4 s when the count changes
  (`slot_ease`; a layer poured away collapses into the brim in its own colour, when the bar is not held by a pour or a fill), and a wedge (edge, ink) each side of every
  boundary on both columns.
- `ui.cpp`: a pointer moving across columns at one height follows (it only followed a change of y).

| Phase | What | Test (`test_bar_boundaries.cpp`, at a person's pace) |
|---|---|---|
| 1 | the pointer on the layers' column locks the pour bar's line onto the lowest boundary; the mL line stands at the same volume | "puts the mL line at the same volume as the line it is on" |
| 2 | part way up a layer: the share's volume | "part way up a layer" |
| 3 | the words: mL left, "50% of the layer" right | "the target's words are a percentage…" |
| 4 | crossing sides, no frame moves the line 8 px | "the line is eased when the pointer crosses" (fails with the ease at 1 ms: 35 px) |
| 5 | a wedge pair each side of every boundary on both columns | "every boundary … has a wedge" |
| 6 | a layer poured away: the coloured height changes under 8 px a frame | "the layers' column's slot of a layer poured away drains" (a pour's bar is drawn by the held scale, so it drains, never eases or collapses; the ease and the ghost serve the standing bars and cards, watched by no test here: left, named in the ask) |
| 7 | a press on the layers' column fills | `test_ui_tap_stand.cpp` |

Fail first: the two volume tests fail with the right-side branch off (layers line 751.998 vs 785.6).
No record moves.

## Not done, named

- The bed's slot has no outline when hovered (the bed is not a layer the card names; the exception stands).
- With the volume hidden the left side gives no numbers: the hidden-facts stage that follows.
- The into-bar's target cannot lie on a boundary below its liquid top (it is clamped to what it holds): the tests use the held vessel's pour bar.

## Review round one (bc79d40cc, BLOCK; answers in the inbox's `reviews/answers/`)

- The layers' scale a pointer reads is frozen when a pour or a tap's fill begins (`scale_edges`), so a pour aimed at a boundary or part way up a layer keeps its volume while the layers pour away and a hand's pixel moves it; (round three) the column's slots, the line and the wedges are all drawn by that held scale (a layer poured away leaves its slot draining, the others where they were). Tests: `test_bar_boundaries.cpp` "stops exactly at it" (30 s, a shaking hand) and "part way up a layer leaves" (a nudge mid-pour); they fail with the freeze off.
- A part-way target moves with the hand by about 1 % of a slot a pixel (a whole share): a pour only runs when the line stays still for a second, so a shaking hand part way up a layer is as at any other height of the mL column; a boundary's lock (24 px at most) holds against a shake.
- A tap's fill measures from where what the vessel holds stands on the layers' column (`layers_y_of`), as the pointer's height reads it on the bar and, when the pointer is beside the bar but off its height, relative to it (round three); a test with a layered vessel under a tap is left out (the tap stand's bench has none).
- A press's name locks as the press does; the wedges are on driven bars only; the words are a share only when the pointer is at the bar's height (a tap's fill excepted).

## Review round two (7e4974c6e, BLOCK)

- The held scale is cleared where a pour or a tap's fill begins and ends (`begin_pour`, `stop_pouring`, the tap's start and end), so a second pour of a vessel reads the layers it then has.
- While it is held, the layers' column's target line and wedges are drawn by it (evenly spaced by its slots), so they stay where the pointer chose as the fills change; the slots' fills are placed through it too, each live layer by its own volumes (from and to) on the held scale, so a layer poured away drains and one filled into the air rises through it, agreeing with the line and the mL column (round four); the slot ease and its ghost apply to bars not held.
- A tap's fill reads the pointer's own height when it is on the layers' column at the bar's height (otherwise the offset from the press, as the mL column's); no test with a layered vessel under a tap (the tap stand's bench has none): left, named in the ask.
- Tests: the pour tests now use the bottom layer (the view's layers are from the top), check the two layers differ, nudge a pixel 3.8 s in (the top layer gone, the bottom pouring) and check the line stands under the pointer; both fail with the freeze off (159.5 mL left; 17.6 mL against 40.1 mL). A pour stops within 1.5 mL of its boundary (a pour's two frames, ~0.6 mL each).
- The user's 23:53Z "right of the bars' centre line" rule is Stage 1684's (the aligned pairs): in today's layout the pointer is beside the target vessel, and the rule would put every pour on the layers' side (it moved 14 existing checks when tried).

## Review round three (ad4419f6e, BLOCK)

- The slots of the layers' column are drawn by the held scale too, so the line, the wedges and the slots agree after a layer is poured away; a poured-away slot drains, the others stand full.
- `hand_frame`'s press and `chip_hold_frame` clear the held scale, so a second pour (a fresh press, or one before the vessel is back in hand) reads the layers it then has. Test: "a second pour of the same vessel" fails with the clear removed (60.0 mL left against 39.9).
- The tap's fallback (pointer beside the bar, off its height) reads by the layers' scale when on the layers' column (`layers_y_of`). Test: the tap stand's empty vessel pressed on either column, drawn up, fills within 6 mL (the mL column snaps to marks).
- The boundary pour: the target is exact (the words and the line); the pour's own run-on takes it up to ~1.1 mL under the boundary, never over: the test says so, and the words are checked beside it.

## Review round four (fbe7285e1, BLOCK)

- A held bar's fills are placed by each live layer's volumes on the held scale (`layer_y`), not by slot index: a vessel being filled shows its liquid rising through the air's slot, the line standing on its top. The dividers use the live layers' colours (no padding by black).
- `test_ui_tap_held.cpp` has the held tap's test: a part-filled beaker in hand, the pointer on the layers' column and the mL column at the bar's height and above it; (round five: that test drew no frame during the first fill, a state the game never has; it draws each frame now.)
- (Replaced in round five: the wedge limit is 0.6 px again.)
- The old tap-stand test is kept as the press's (not the held tap's) test.

## Review round five (b705d7368, BLOCK)

- The wedge limit is 0.6 px again, on both columns: the mL column's wedges against the live lines, the layers' column's against the held slots' edges (evenly spaced from the foot, which is where the lock points are; a liquid's top stands under them only by what has poured).
- The held tap's test draws every frame (the held scale is taken at the first painted frame), and a part-filled beaker's second fill starts after the first shut itself. It fails without the `layers_y_of` fallback (192 mL against 232 mL), and the layers' column's liquid rises past its first slot mid-fill.
- (Round six took this back: a clear while the button is down moved the unmoved pointer's meaning, and the bar jumped 75 px at the fill's end. A held tap keeps the scale it began on until let-go.)
- GAME_SPEC says what each bar does: a pour's and a tap's bars keep the held scale until the pour or fill ends (a pour's bar goes with it); a standing vessel's fill is not held, its column eased by the live slots.
- New test, `test_ui_tap_stand.cpp`: a standing vessel's bar eases from one slot to two as the liquid appears (no frame 12 px or more: 150 px over 0.4 s peaks at 9.4 px a frame; it moves over 15 frames at least). The 12 is this test's own; no earlier limit moved.
- Left, named in the ask: a pour into a part-filled vessel, and a denser liquid running in under a lighter one, have no test of their own (the held tap's test covers a part-filled vessel being filled).

## Review round six (e589fff82, BLOCK)

- The tap's two clears are gone: a held hand's pointer keeps its meaning (a pixel's shake moves nothing), and no slot jumps at a fill's end. What is left, said in the spec: an empty beaker taken to the tap reads its layers' column by one slot until let-go.
- The held tap's test begins from a beaker part-filled with 80 g of water (a hold takes its scale at the first painted frame), judges the end picture, and still fails without the `layers_y_of` fallback.
- The standing bar's ease test counts every frame from the press. It found a real jump: an appearing slot began at the brim, 0 to 300 px in one frame. It now begins with no height at the foot, the edges counted from the top, and the air's keeps the brim; the 12 px limit is the test's own (150 px over 0.4 s peaks at 9.4 px a frame).

## Review round seven (87c6ed423, BLOCK)

- A hand's sideways pixel within a column moves no line (as on main): `bar_follow` runs on a change of height, or when the pointer crosses between the mL column and the layers' column (any of the pour's, the target's or the tap's bars). New test (tap held): a pixel's shake to and fro fills the same as none (43 mL against 97 mL without the mend). The pour on the mL column is mended by the same line; its own shake test is left.
- The slot ease: the padding of a collapse that has ended is trimmed before the next appearance, and an appearing slot enters with no height where its layer lies among the old (the first colour that differs, else on top of the liquids), not always at the foot. Left: tests of a slot that appears twice and of one that appears on top.
