# TDD 294: a ray bent past the zoomed view comes to the room's wall (Stage 294)

GAME_SPEC §13.1 ("The view of the room"), §18 O18. The user's report (2026-12-08, after Stage 290's sign-off):

> When I zoom in, it seems like the pixels outside the zoom bound become darker. It's visible when the rays are bent
> due to refraction, when zoomed in on a vessel with a liquid, sections of it will get darker. This is unexpected,
> because in any zoom scale - the refraction should bend the rays to the same background and have the same
> brightness, the background should not change color just because it's off screen at the moment.

**Bit:** no lab digest, save, session or golden reading moves: the view is the screen's. At 1x the pass is main's,
bit for bit (§4). What moves is the zoomed picture where a bench's ray lands past the view's part of the screen.

## Phases

| Phase | What | Status |
|---|---|---|
| 294.1 | The cause: since Stage 290 the scene's wall is the screen as painted, the panels at 1x beside the zoomed bench | Done |
| 294.2 | Two walls while zoomed: the room at the view continued past it (a ray from within the view), the screen's own (one from past it); shader, reference, scene | Done |
| 294.3 | O18 at the view's edge (2x, 4x), its self-test the Stage 290 reading | Done |
| 294.4 | Records, pass-ab, the GPU, the user's look | Done: signed off by the user 2026-12-08 |

## 1. The cause

The pass reads the wall behind a body from a table of what is drawn on the screen's wall (`optics_wall`,
GAME_SPEC §12.3). Under Stage 290 the screen as painted while zoomed is two things side by side: within `VIEWED` the
bench at the view (clipped to it), and outside it the cabinet, its trash, the outbox and the top bar at 1x. A ray
bent by a vessel near the view's edge lands past `VIEWED`, on the screen, and read the panels' paint at 1x there:
the cabinet's dark box, the outbox, whatever the screen has. Before Stage 290 the whole room was zoomed, so the
same ray found the room's wall, as it does at 1x.

The rule the user gives is the room's: a ray of the bench lands where the room's geometry sends it, and reads the
room there. At the view, the room is the same room larger (O18), so the place it lands is the layout's place, and
what is there is what is there at 1x.

## 2. Two walls while zoomed

`Impl::room_continued` (`src/ui_compose.cpp`), while zoomed:

- **The room's wall at the view** (the scene's first two tables, as drawn and behind glass): within `VIEWED` the
  shapes the screen paints there (the bench at the view); past it, the whole room's shapes at 1x (the probes' room,
  `whole`), each laid out by the view (its edges on the pixel the view puts them on, as the screen's own drawing
  places a shape), the part of each past `VIEWED`. Kept to the table's own screen: past the screen's edge the wall is
  the far wall's mean, as before (GAME_SPEC §20). Behind glass, the whole room's glass shapes laid out the same way.
- **The screen's own wall** (`OpticsRoom::screen`, the room at 1x at the pass's scale, its two tables after the
  room's in the scene's wall; `OpticsScene::screen_wall_base`, `screen_glass_base`, the header's eleventh vec4's z
  and w): what a ray from a panel's pixel reads, as at 1x (Stage 290's rule for the panels: lit as at 1x).

The per-pixel source picks the wall by the pixel a ray is from (`wall_from(p, glass)`, in `path_of` and
`wall_shown`), as Stage 290's `depths_at` picks the depths: past the view the screen's, within it the room's. The
reference's `wall_read` follows the table the shared source chose (`shader::wall_base`) for `drawn_at` and
`drawn_over`, with that wall's own bench rectangle. At 1x there is no screen's wall (z and w are 0), and every ray
reads the room's as before.

The test scene file (`tests/support/scene_file.hpp`) writes the new members; its magic moved to `chem2sce5`.

## 3. The test

`test_view.cpp`, "a ray bent past the view's part of the screen comes to the room's wall as at 1x" (Stage 294):
at 2x and at 4x, the acid is panned to the view's right edge, its left edge on a whole pixel of the layout (so its
glassware is laid out as at 1x). Of its rays through the liquid, more than 20 land past the view, on the screen.
O18 holds over the liquid at every pixel of the layout. Its self-test: the same scene with the rays within the view
reading the screen's wall behind glass (the header's sixth w set to the eleventh's w, as Stage 290 read) fails O18.

What the test was not built on, and why:

- **The left edge, by the cabinet.** There the cabinet's jars are live bodies until their pictures are captured, and
  at 4x the pass's grid square that straddles the view's left edge (160 px wide at the view) holds them with the
  acid: the acid fell off the list (`GRID_SLOTS` 15, the furthest dropped) and its left part was not drawn. With
  `capture_pictures()` first, O18 holds at the left edge too at 2x, 3x and 4x (seen while making this stage), but
  capturing every picture takes three minutes. That crowding is Stage 290's Open item (`TDD_290` §8), now seen to drop
  a body (§5 below).
- **The vessel's glass foot.** At its foot the glassware is laid out anew at the view, and rays there take other
  paths at 1x and at 4x (a horizontal bend at one, a vertical at the other). The region is the liquid (from 30 % to
  85 % of the body's height).
- **A view at a fraction of a layout pixel.** Panned by any amount, the view's left edge may fall between the layout's
  pixels, and a vessel is laid out with its axis on a whole pixel of the view: the same layout point is then a
  slightly different place in the vessel. O18's other cases zoom about the pointer and are not panned.

## 4. Measurements

- **pass-ab against main** (`make pass-ab BASE=main`, CPU, 13 plays, 228 marks, double and single): bits move from
  mark 0 in every play, as expected: since Stage 290 an experiment opens fitted, so every mark is zoomed and the new
  walls apply. The visible differences (over 1 on the eye metric, 4 marks of 228) are all in the cabinet's column (x
  36 to 68): the cabinet's live jars, whose rays now read the screen's own wall at 1x where they read the screen as
  painted (the bench zoomed beside them). The plays do not set a vessel at the view's edge, so the bench's own change
  is held by §3's test.
- **The cabinet's live jars against themselves at 1x** (a measurement made for this stage, not kept as a test:
  `set_up`'s bench, every third pixel of the cabinet where a body covers it at both, 553 nm):

  | | 2x: pixels apart over 0.002, mean | 4x: pixels apart over 0.002, mean |
  |---|---|---|
  | Stage 290 (main) | 580 of 2950, 0.0067 | 642 of 3027, 0.0077 |
  | Stage 294 | 549 of 2950, 0.0059 | 596 of 3027, 0.0068 |

  The worst (0.517 at 2x, 0.507 at 4x) is the same in both: not the wall, but Stage 290's Open item (the room's box
  and faces laid out at the view). What a person sees there is the jar's picture, captured at 1x.
- **The GPU** (`make screenshots`): O4 fails as on main, the same shots (3_pour_panel 8 visible, 6_monitor_editor 8,
  14_held 5, 5_crystals, 10_notices and 13_debug 4, 4_boiling 2, 4_infrared and 7_chosen 1). The demo's shots are
  at 1x, where this stage's scene is main's (no screen's wall, the eleventh vec4's z and w 0 as before): main's
  failure, as Stage 290 found it (its counts moved with Stages 281, 287, 256 and 293 since).
- **Gates**: `make gate` ok; the whole lab suite on the runners (`make remote-check AREA=lab`, 7 shards) ok;
  `test_view.cpp`, `test_supplies.cpp`, `test_walls.cpp` here ok.
- The shader's budget: 7 lines and one function more (`wall_from`); written out, corner_step +7, relay_step +14
  (`tools/shader_budget.json`, `tools/pass_budget.json` written again).

## 5. Open

- **The cabinet's live jars crowd the grid at the view's left edge.** Seen in §3: at 4x, before the supplies'
  pictures are captured, a grid square straddling the view's left edge lists the cabinet's jars with a bench vessel,
  and the vessel is dropped from it. In play the pictures replace the jars within the first frames; an item kept in
  the outbox or the trash stays a live body there. A fix: while zoomed, the panels' bodies in a grid of their own (the
  screen's, at 1x), read only by a pixel past the view, the bench's in the room's grid.
