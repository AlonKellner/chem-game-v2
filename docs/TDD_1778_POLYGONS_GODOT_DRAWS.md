# Stage 1778: every polygon drawn is one Godot can draw

The user's play, 2026-12-31 (user_words.md 11:24:44Z): "ERROR: Invalid polygon data, triangulation failed. at: canvas_item_add_polygon
(servers/rendering/renderer_canvas_cull.cpp:1770) Investigate".

## Cause

Since Stage 1749 a tilted vessel's outline is cut by the view's four sides (`Ui::Impl::paint_focus_outline`), each span of the ring a
turned quadrilateral. A cut can leave a sliver a fraction of a pixel large. Godot cuts a polygon into triangles after summing its area in
floats from the screen's coordinates; there x * y is about 2,000,000, so the sum is off by up to a fraction of a px², a sliver's area may
come out with the wrong sign, and no corner is then an ear: the error, and nothing drawn. `Ui::Impl::polygon` cuts by the view in the
same way and could do the same.

## Behaviour

- **The painters.** A cut piece is drawn from an eighth of a px² for each of its corners (`cut_is_drawn`, `lab/drawable.hpp`); under it
  it is not given to the host. The bound is the rounding's own (each corner adds two products, each off by at most 1/8 where x * y < 2^22),
  not a sampled one. The outline at rest looks the same: a whole span is not judged, only one the view's edge has cut.
- **The check, DL1** (GAME_SPEC §18). `Ui::draw` holds every polygon of every list it gives to Godot's own rule (`triangulates`). In
  lab_tests a fault fails the case that drew it, whichever it is; in the game the first of a screen is written to the log with its colour and
  points, so the log names the painter. Nothing is hidden in the host. `chem_tool smooth ID --dry` plays an experiment with every frame drawn
  and fails on one.

## Godot's rule, held to Godot

`core/math/triangulate.cpp` is the same file in 4.6, 4.7 and 4.7.1, and so is `CMP_EPSILON`. The installed 4.7 (5b4e0cb0f, Apple silicon,
headless) was given 300,000 turned spans cut by the view's foot (`Geometry2D.triangulate_polygon`):

| | refused | answered otherwise than Godot |
|---|---|---|
| Godot 4.7 | 12,041 | |
| `triangulates`, no fused products | 12,041 | 0 |
| the same, fused (clang's default on Apple silicon) | 5,548 | 7,069 |

So `drawable.cpp` is compiled with `-ffp-contract=off`. The largest area Godot refused was 0.185 px² of three corners and 0.262 px² of
four; none at or over the bound (0.375, 0.5).

## Cost

About 18 ns a polygon of four corners on the Mac (2,000,000 timed): 0.02 ms a frame for a thousand of them; the tested bench's lists hold
about 600 commands of every kind.

## Tests

`native/tests/game/test_drawable.cpp`: DL1's self-test, with pieces the play below drew before the mend; a beaker tilted over another at
twelve zooms, its outline cut by the view's foot, 120 frames each; a million random spans cut.

fails on base (its painters put back, DL1 kept): drawable: a beaker tilted over another, its outline cut by the view's edge at many places, is drawn of polygons Godot can draw (Stage 1778): 5 of 99,165 white pieces refused, the first (1100.9102, 1079.9012) (1102.0675, 1080.0000) (1100.9017, 1080.0000), and DL1 told of a piece, white or of the ring's dark edge, in nine of the twelve zooms

passes on base: drawable: DL1 fires on a polygon that crosses itself and on a sliver whose area rounds to the other sign, and passes over whole ones (Stage 1778): the check's self-test, about no painter

passes on base: drawable: of a turned span cut by the view at random places, every piece drawn can be cut into triangles, and what is not drawn is under an eighth of a pixel a corner (Stage 1778): it holds the bound, which base does not have

## Every experiment, every frame

`chem_tool smooth ID --dry` over the 109 experiments: 643,179 frames, 5,057,193 polygons, none refused (run 52959267603; three of the plays
draw no polygon). It ran with the first limit, 0.25 px² a piece; the final one draws fewer pieces and no others. No other painter makes
the fault there.

## Not claimed

The user's own frame was not caught: the log had no points. The error is the same, and this painter makes it in an ordinary pour near
the view's foot.
