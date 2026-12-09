# TDD 330: no black while the view moves (Stage 330)

GAME_SPEC §12.3 ("A view's change resamples the settled pixels"), §13 ("The view of the room"). The user's report
(2026-12-08):

> When I pan the lab in the game, large portions of the screen turn black.
>
> The black pixels are beyond that, the supplies cabinet and the outbox both have large sections which immediately
> black out, it doesn't even matter in which direction I pan or how

**Bit:** no lab digest, save, session or golden reading moves: the change is the Godot host's resample pass and a
play's new step. The CPU's passes (`OpticsFrames::resample`) are as they were; at rest the GPU's pass is main's.

## Phases

| Phase | What | Status |
|---|---|---|
| 330.1 | The two causes, read from the host's resample pass | Done |
| 330.2 | A pixel past the view left as it is (its alpha too) | Done |
| 330.3 | The room's picture at 1x folded from every anchor; past it, the bare wall | Done |
| 330.4 | A play's `"pan"`; `data/plays/pan.json`; a moving picture no blacker than the last at rest (`play.gd`'s exit) | Done |
| 330.5 | The GPU's play, the user's look | Done: signed off by the user 2026-12-08 ("It works!") |

## 1. The causes

While the view moves (Stage 42) nothing is traced. As the view starts to move, the pass's pixels are kept as the anchor.
Each frame, `OPTICS_RESAMPLE_PASS` writes every pixel of the screen from it (`native/hosts/godot/optics_compute.cpp`).

- **The panels.** The optical image is a `TextureRect` over the screen's flat drawing. Where a panel (Supplies, the
  outbox) shows only its own drawing, the pass's pixel is clear: `wall_shown` gives `vec4(0)` there. Stage 290 had the
  resample carry a pixel past the view "from where it is", but it wrote what it carried as `vec4(rgb, 1.0)`. The
  carried colour is read without its alpha (`anchor_shown`), so a clear pixel came out opaque black. This happened
  on the first frame of any pan, whatever its direction or size. The panels' pictures (alpha 1) stayed, and the
  background around them went black. At rest the pixel's key (`-3`) drew the panel clear again.
- **The room past the anchor.** A pixel of the room the anchor does not hold read `whole_`, the room's picture at 1x.
  That picture was kept only while the view was exactly 1x (`optics.view == (1, 0, 0)`). Since Stage 290 a lab opens
  fitted (up to 4x) or at 2x, so unless "whole" had been pressed it was never kept, and it reads as its clear: black.
  The black grew with the pan, since all the anchor holds is the screen at the pan's start.

## 2. A pixel past the view left as it is

In modes 0 and 1 the pass no longer writes `shown_image` where `still` (past `params.room`). Nothing else writes it
while the view moves, so such a pixel keeps exactly what it showed, its alpha too. Mode 1's state handling for such
pixels is as it was (now = from = 1x: its own state).

## 3. The room's picture at 1x, from every view

- **Folded at each anchor.** `OpticsCompute::anchor(view, room)` copies the anchor as before, then runs the resample's
  mode 2. For each pixel of the room at 1x the anchor's view holds (`anchor_covers` at its place on the anchor's
  screen), the anchor's colour there (the mean over its span, `anchor_shown(…, 3)`) is written to `whole_` with alpha 1.
  At 1x this is Stage 42's copy. Zoomed in, a pixel at 1x is the mean of the anchor's pixels it spans. `keep_whole`,
  and the host's every-30th-frame keep at 1x, are gone: every view folds in as it starts to move. The side screens'
  passes (Stage 255, Stage 301's shadow pair) fold in the same way.
- **Read where seen.** Past the anchor, `whole_shown` reads `whole_` at the pixel's place at 1x. Where every pixel it
  reads was folded (alpha 1), that is what is shown.
- **Else the bare wall.** Where no view has shown the room, `wall_seen` gives the wall the scene draws at the
  pixel's place on the anchor's screen. Since Stage 294 the scene's wall past the view is the room's, continued from
  the room at 1x. Past the screen's edge it is the edge rows' and columns' wall. In the debug infrared view it is the
  room's temperature, as `wall_shown`. Bodies there are drawn once the view rests and the scene is made at it.

## 4. The check

- `play.hpp`: a step's `"pan": [dx, dy]`, the view moved by so many pixels each frame (`Ui::pan`, as two fingers drag
  it). `schema_tables.cpp` has the key.
- `ChemLab`'s play pictures (`LAB_SHOTS`, the optical pass running, drawn as a player sees it): each counts its pure
  black pixels (r = g = b = 0). A picture taken at rest sets the count. One taken while the view moves (`anchored_`)
  may show no more than that count plus a thousandth of the screen (2,073 pixels at 1920x1080: a resampled edge's).
  More is an error (`push_error`) and counts in `shots_black()`. `tools/play.gd` exits 1 when any did.
- `data/plays/pan.json`: a burner and the acid's bottle set on the empty bench, "fit" pressed (4x, as a lab with
  things placed opens), settled; panned left, then down, resting; panned back over what was seen and past it, resting. Run on the GPU:
  `LAB_SHOTS=$PWD/build/screenshots make pass-cost PLAY=data/plays/pan.json`.

## 5. Measured

On the M3 Pro, `LAB_SHOTS=$PWD/build/screenshots make pass-cost PLAY=data/plays/pan.json`. The bench is fitted at 4x on
a burner and the acid's bottle.

| Picture | Black pixels, the fix | The panels' write put back (`if (true)` for `if (!still)`) |
|---|---|---|
| pan-rest (at rest) | 0 | 0 |
| pan-moving-left | 0 | 526,361 (MORE) |
| pan-moving-down | 0 | 526,361 (MORE) |
| pan-rest-after (at rest) | 0 | 0 |
| pan-moving-back | 0 | 526,361 (MORE) |
| pan-moving-past | 0 | 526,361 (MORE) |
| pan-rest-end (at rest) | 1 | 1 |

With the panels' write put back, 25.4 % of the screen goes black at every moving picture. That is the panels'
background, the user's report, and `play.gd` exits 1. The play's frames are as before: the pan's 70 frames have a
median of 8.3 ms in the window.

- **The first try read `wall_from`'s table**, and where the room was never seen it showed the right panel's dark grey.
  Past the view that table is the screen's own (Stage 294). The room's table (base 0) is continued past the view.
- `tools/pass_compile.py`: the resample pass grew from 5,627 to 6,130 instructions (the wall's read). Its budget is
  written after main is merged.

## Open

- **Past the screen's edge the wall is plain.** The scene's wall table covers the anchor's screen. A place past its
  edge, as when the view is panned by more than the screen's room, reads the edge's column, so the wall's ruling stops
  there until the view rests. `pan-moving-past` shows it on the left. (Stage 333: zoomed, the room past the edge as
  the view lays it out, `docs/TDD_333_WALL_PAST_SCREEN.md`.)
- **The room's picture is 1x.** Zoomed in, what it shows is 1x upscaled, softer than the view. The wall's ruling,
  1 pixel at 1x, is faint in it.
- The room's picture at 1x is as each part was last seen. If the bench changes in a part out of view (a vessel moved by
  a pour or by a command), a pan over that part shows the old picture until the view rests. The same was true of
  Stage 42's 1x picture.
- Where no view has shown the room, the moving view shows the bare wall, its bodies only at rest. Tracing the
  uncovered strip while the view moves, within the ray budget, would show them as it moves. It was not attempted:
  while the view moves the scene stays as made at the anchor's view, and tracing past it would need the scene made
  again each frame, which Stage 42 rules out.
