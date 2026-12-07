# TDD 290: the panels fixed under the zoom, an experiment opened fitted to its placed items (Stage 290)

GAME_SPEC §13.1 ("The view of the room"), §13 (the input table, the journal's inputs). The user's ask (2026-12-07):

> The zoom should not move the cabinet. Also, the default zoom should not be the full lab, but a centered view which
> includes all placed lab parts with some reasonable margin (25% or something?) Zooming out until the full lab is in
> view is fine, but by default, when an experiment starts it should fit to the placed lab items. If there are no
> placed lab items, the default should be the center of the lab, at 2x zoom.

The user's decisions (asked before the plan):
- **The outbox is fixed too.** The cabinet with its trash and the outbox stay where they are on the screen. Only the
  bench and the wall above it zoom.
- **Home is the fit.** Home and Ctrl/Cmd+0 go to the fit. A "whole" button goes to 1x, and a "fit" button shows
  whenever the view is not the fit.
- **The fit is capped at 4x.**

This changes Stage 42's decision (`TDD_42_VIEWER.md`: the cabinet was "a camera on the room", zoomed with it) and the
note in `TDD_241_CABINET_TABS.md`. Both now point here.

**Bit:** no lab digest, save, session or golden reading moves: the view is the screen's, not the lab's. What moves:
- the screen's first view;
- the screenshots' and the pass cost's starting frames (§7);
- the per-pixel source's header (a tenth and an eleventh vector) and the host's resample pass (§3).

## Phases

| Phase | What | Status |
|---|---|---|
| 290.1 | The view's rect is the bench's (`VIEWED`): a piecewise map, the panels at identity; draw list clipped to the view | Done |
| 290.2 | Names, `locate`, the accessibility tree, the wheel and the carry across the seam, each by its own region | Done |
| 290.3 | The optics: the panels' bodies at identity, the bench's clipped at the view's rect (shader, CPU reference, host resample) | Done |
| 290.4 | The first view: `view_fit` (25 % margin, at most 4x) of the placed items, or the centre at 2x; Home to it; "whole" and "fit" buttons; journal input `w` | Done |
| 290.5 | Plays and pupils press "whole" for a name of the bench past the view, as a person would | Done |
| 290.5b | What the whole lab suite found: clips, jacks and tubing the bench's names; the keys' focus always on the screen; press targets on the screen; the panels' depths for their rays | Done |
| 290.6 | Records, the GPU's pictures and cost, the user's look | Done: signed off by the user 2026-12-07 |

## 1. The view's rect: the bench's alone

`VIEWED = {240, 64, 1150, 696}` (`ui_impl.hpp`): from the cabinet's right edge to the room's, and from the room's top
to the outbox's. That covers the bench, its labels and the wall above it. `VIEW_ROOM` is that rect, so the `View`
maths of Stage 42 (`view_within`, `view_zoomed`, `view_panned`) are unchanged. At 1x it maps to itself, and a 1x screen
is drawn exactly as before.

The map is **piecewise**: a layout point inside `VIEWED` goes through the view; a point outside it (the cabinet,
x < 240, and the strip under the view, y ≥ 760, where the outbox stands) is drawn where it is. The rect is the same
in screen and layout coordinates, so one test picks the region either way. The helpers are `Impl::in_view`,
`to_screen`, `to_layout`, `scale_at`, `on_view` and `on_screen` (a rect by its centre).

**The draw list.** While zoomed, what the room's layer draws for the bench is clipped to the view's rect, so a zoomed
item never paints over a panel:
- rectangles are intersected;
- lines are clipped by Liang–Barsky;
- polygons are clipped by Sutherland–Hodgman;
- circles and text are dropped when their anchor is outside.

The wall's own fill is now drawn unzoomed (room_paint 0). The zoomed background fills of Stage 42 are gone: the wall
is the same at every scale.

## 2. Names, the wheel, the carry

- **Names.** `room_name` still says which names are the room's, but `locate` and `name_at` map each by its own
  region. The cabinet's names (`item:` in the cabinet, `drawer:`, `tab:`, `tubing:new`, the trash) and the outbox's
  locate at the same points at 1x and at 4x. A bench name whose point the view does not show is **not on the
  screen**: `locate` returns false, as for a list's row scrolled away.
- **The accessibility tree** places the room's elements by `on_screen`.
- **The wheel** over a panel scrolls it and never zooms. Stage 42's test of `CABINET.has` was in screen coordinates;
  under a zoom it scrolled the cabinet over a strip of the bench. That was a bug, and it is gone with the map.
- **The carry across the seam.** The pointer is converted by the region it is in. An item taken from the cabinet is
  set on a zoomed bench at the square under the pointer; a bench item is let go over the trash, the cabinet or the
  outbox, and taken back. A person-paced test carries a beaker and a flask across the seam at 1x and at 3x, and the
  lab's outcomes are the same (`test_view.cpp`, Stage 290).

## 3. The optics

- **The panels' bodies** (the cabinet's, the trash's, the outbox's) are composed at identity × the pixel scale. Only
  the bench's bodies go through `at_view`, each by where its middle is (`ui_readout.cpp`). The panels' cut-outs and
  the grid seen through their glass are at identity.
- **A tenth header vector** (`HEADER_VECS` 9 → 11 with the eleventh, below): the view's rect in pixels, zero at 1x. `beyond_view(p)` and
  `of_view(body)` (a body not in a panel, not a flat layer) make a bench body hidden past the view (`hidden_at`), and
  `ray_met` does not meet one there. The CPU reference (`optics_reference.cpp`) holds the same rule at its three
  sites. A ray from a cabinet jar no longer meets a zoomed beaker drawn over the cabinet's place.
- **The panels' depths** (Stage 290's eleventh header vector): a ray from a pixel past the view walks by the wall's
  depth and the layers' gap as at 1x (`depths_at`, in `ray_met` and the reference's `exact_ray`). Before it, a
  cabinet jar's rays met a wall twice as far behind it at 2x.
- **The panels' glassware axis snap** (`optics_scene.cpp`) uses the panel's own pixel (`panel_pixel`) and origin, so a
  jar's walls fall on the same pixels at every zoom.
- **The resample** (the host's `OPTICS_RESAMPLE_PASS` and its CPU twin in `optics_pixel_host.inc`): a pixel outside
  the view's rect is carried from where it is (an identity affine) and counts as covered. The panels keep their
  settled pixels through every zoom and pan.
- **Budgets.** `tools/shader_budget.json` (7080 code lines, 284 functions) and `tools/pass_budget.json` were written
  again. The resample pass grows about 3.4 %, by the rect's test. The per-pixel source grows by `beyond_view`,
  `of_view` and `depths_at`.

## 4. The first view

- **The fit.** `view_fit(room, box, margin = 0.25, most = 4)` (`view.hpp`) grows the box by a quarter of its width
  and height on each side. Its scale is the least of `most` and the room's width and height over the grown box's.
  The view is centred on the box, then held within the room (`view_within`): near the bench's edge the fit is not
  centred.
- **The empty bench.** `view_centred(room, 2)` shows the room's centre at 2x.
- **The placed items' box** (`placed_bounds`) is the union of the following, kept to the room (`VIEWED`):
  - each drawn item's rect: place bench, on, under, in or circuit, visible, not on a tray. An item counts by its
    place, not its middle: a tall thing may reach past the room's top;
  - its handles (sense, outlet, port) and a syringe's plunger handle;
  - each tubing's path.
- **Where it applies.** The first view is taken:
  - when a lab opens (`Ui::open`, unless a resume point is restored: screen work keeps its own view, held within
    the room);
  - at each experiment's start (`begin`: open, choose, reset, load);
  - in author mode and the recorder, an empty bench at 2x.

  It is a pure function of the lab's state, so a replay of a reset or an open reaches the same view.
- **Home and the buttons.** Home and Ctrl/Cmd+0 (`reset_view`, the journal's `o`) go to the first view. Two buttons
  sit in the view's top-right corner:
  - "whole", shown whenever the view is not 1x, goes to 1x (the new journal input `w`, `Ui::whole_view`, locate
    name `view:whole`);
  - "fit", shown whenever the view is not the first view (`view:fit`).

  The scale is written beside them ("2.5x").
- **Deviations from the plan.**
  - The buttons are in the view's corner, not the top bar: the author mode's top bar has no room for two more.
  - No `cg_ui_whole`: the host never presses "whole" itself. A person presses it as a button, through the pointer;
    Home goes through `cg_ui_key` as before.

## 5. What the whole lab suite found

The first run of every lab test on the fitted start failed some 80 cases. Each cause was fixed in general, not per
test:
- **Names drawn with the bench but not counted as the room's.** `clip:`, `jack:`, `tubing:` and `tubing-point:` were
  never mapped by the view. Since Stage 42 they were wrong under any zoom, unseen at 1x. While laying a tubing,
  `name_at`'s tubing point now reads the bench's point, not the screen's.
- **The keyboard's focus is always on the screen.** Moving it to a name of the bench past the view moves the view at
  its scale to show it (`reveal`), as a page scrolls to what the keys reach. The accessibility tree leaves out what
  the view does not show, as a list's rows scrolled away.
  - The bench grid's rectangle is the part the view shows.
  - The view's buttons are a group of their own ("view"), not the bench grid's one stop.
  - The order of the groups reads the bench's place as at 1x, so Tab's order is the same at every view.
- **Press targets on the screen.** `Ui::press_targets` and `press_takes` are the screen's points, through the view;
  a target past the view is not among them. A square's controls are found at the bench's point.
- **A play's arrows** go by where things lie as at 1x (`Ui::place_of`), and the view follows the focus.
- **"whole" pressed only for the bench's names.** `Ui::past_view` says when a name is the bench's and lies past the
  view. Pressing "whole" for a list's row closed the list.
- **A person's drag finds where it goes first**, then what it takes, then where it goes again. Finding the target
  may show the bench whole, which moves what is taken.
- **The recorder leaves the view's buttons out**, as it leaves the cabinet's tabs. A thing in hand stays in hand
  over them, as the screen keeps it.
- **A view jump before the first frame is not a movement.** Nothing is shown yet to carry, so `set_view` stamps no
  moving time.

## 6. Plays, pupils and the tests

- **Off-view targets.** A play's or a pupil's gesture whose target is a name of the bench past the view
  (`lab::scroll_to`, `play.cpp`) presses "whole" first, as a person who cannot see the square would. An item counts
  when it stands on the bench, not in the cabinet, the outbox or the trash. A drag locates where it goes before it
  takes anything. `lab_tests.limits.7` (the spectrophotometer set "at the left", past a titration's fit) found this.
- **The tests (`test_view.cpp`).** Stage 42's cases start whole (`Hand(true)`). The new cases:
  - `view_fit` and `view_centred` alone;
  - titration and boiling open fitted, an empty bench at 2x on the centre, and reset and Home back to the fit;
  - the panels' names, points and texts the same at 4x after a pan, the wheel over them never zooming, and no bench
    line drawn above or beside the view;
  - the optics clip: a flask carried to the outbox, the cabinet's cover at no zoom over its 1x, the strip under the
    view the same. The self-test zeroes the tenth vector, and the clip is gone;
  - the carry across the seam at a person's pace, at 1x and at 3x.
- **Tests that read the screen as at 1x.** These tests place their things by command on a bench opened empty (now at
  2x on its centre), then read squares, items or pixels by their 1x places. None of them is about the view, so each
  starts with the bench whole (`ui->whole_view()` before its first frame):
  - camera_ui, goals, viewer_ui, notices, pour, rekey, tubing, ui, flat;
  - stream, cabinet_tabs, clock, vortex, plume_optics, supplies, ghost, flame;
  - surface_optics, wall_pixels, syringe_lab.

  The C API's smoke presses "whole" through the API.
- **The Godot host's smoke** (`test_host_smoke.gd`) zooms from the first view, Home goes back to it, and the wheel
  over Supplies keeps the scale.

## 7. Measurements

**The optical pass on the CPU against main** (`make pass-ab BASE=main WHOLE=1`, 13 plays, 230 marks, double and
single precision). Two ways:
- **With the first view at 1x** (a run's own patch of `default_view`, not committed): every play has main's bits at
  every mark up to its first zoom. Every mark that differs follows a zoom, and it differs as it should: the panels
  stay at 1x and the bench's bodies are clipped at the view. The clip and the resample change nothing at 1x. The
  work after a zoom is lower or the same: the study as a whole 0.75–0.95 of main's (viewer 0.75, thermal 0.84,
  nested 0.85), mercury 1.07.
- **As the stage plays (fitted)**: the frames differ from the first mark, since every play opens fitted. The work is
  0.92 of main's for the whole study. By play it ranges from tubes at 0.53 and nested at 0.55 (fewer bench pixels
  under glass at the fit) to layers at 2.32 and lamps at 1.25 (their vessels fill more of the screen when fitted).
  The GPU's cost at the fit is measured by `make pass-cost` (below).

**Records and gates** (2026-12-07):
- `make sessions-check`: every session's digest as its record's.
- `make verify-check` on the runners: all 71 golden records the same, digest for digest.
- `make times-check` on the runners: every experiment's person-paced time within `data/times.json`.
- Every lab test (`make remote-check AREA=lab`, seven shards), `test_view.cpp` under ASan and UBSan, `make gate`
  (the Godot suite included), and the pre-land (main merged, CI's full gate): all pass.

**The GPU.**
- `make pass-cost` (the cost play, a window, the M3 Pro), by mark: settled 6.97 ms a frame, carry 7.00, pour 19.95,
  rest 20.44, stir 8.05, fast 7.38, infrared 8.96, restart 9.69.
- `make screenshots`: O4 finds the same visible pixels on this branch as on main. They were checked side by side on
  2026-12-07: main at 599d2360, built and shot in a scratch worktree, gives the same counts, the same largest
  differences and the same places (3_pour_panel 8, 14_held 5, 6_monitor_editor 3 to 4, 4_boiling 3, and five shots
  with 1 each). They are main's, not this stage's. The demo's shots are taken at 1x, as before.

## 8. Open

- **Panel bodies crowd the scene's grid at zoom.** The grid's squares are the pixel's size × `GRID_SQUARE`, and a
  panel's bodies stay at 1x. While the supplies' pictures are not yet captured, more bodies of a jar can fall into
  one square at zoom than at 1x (`GRID_SLOTS` = 15). Nothing was seen to drop, but the grid is the room's, not the
  view's.
- **A panel's live body at a zoom is not quite its 1x self.** The supplies' pictures test compares a cabinet
  beaker drawn live by the pass at 2x with its picture captured at 1x. The worst difference was 0.118 with the wall's
  depth at the view's scale, and is 0.042 with the panels' depths (§3); at 1x it is under 1.5/255. The rest is likely
  the room's box and faces (`cube_x`, `cube_y` at `qx(960)`, the faces' pitch) and the room's rectangle, laid out at
  the view. What a person sees is the picture: a supply's box shows its picture, captured at 1x, from its first
  frames. Only a body drawn live in a panel (before its picture, or an item kept there) can differ.
- **A line across the seam** (a lead, a tube's segment) is mapped by its midpoint's region: one from the bench into a
  panel is drawn either zoomed or not as a whole, then clipped.
