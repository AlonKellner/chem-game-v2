# TDD 454: what lies in a vessel drawn to a quarter of a pixel while it moves

Stage 454 (GAME_SPEC §12.3, "A pixel's history"; the 8 ms frame, the user's goal of 2026-12-08). Stage 449 (TDD 449 §3)
found siphon's waiting held at 73 frames a second (governed) by its two falling levels: each crossing of a 64th of a
pixel drew the contents anew and traced again the beams of the pixels whose rays cross the changed rows. Drawn to a
quarter of a pixel, 87 a second. The user chose to build it and judge it by eye ("Build it, show me", 2026-12-14): a
change of the picture (class C).

## 1. The rule

What lies in a vessel (its level, vortex, sediment and pile, its surface's shape and a pool's foot; FORM z, the surface
row) is drawn to a **quarter of a pixel while it moves** and to a **sixty-fourth once it stands**, as before.

- **Moving**: its contents as drawn at a 64th changed twice within `CONTENT_STILL` = 60 scenes (half a second at 120
  frames a second), and it has not yet stood 60 scenes since. A siphon's level crossing a 64th at nearly every frame
  moves; a vortex growing moves.
- **Standing**: everything else. A liquid warming or losing vapour crosses a 64th now and then (Stage 171's steaming
  bath: some hundreds of frames between); a single change does not make it move, so its picture is as before.
  A vessel new to the scene stands.
- A vessel is followed from scene to scene by its id (its body's name, else its item's id) and its place among the
  bodies of that id (a thermometer's parts share one), in `OpticsScene::content_still`
  (`native/game/include/lab/optics_scene.hpp`, `CONTENT_MOVING`, `CONTENT_STOOD`, `CONTENT_STILL`).
- **A foot slid to the glass** (Stage 215's pool against the wall) is drawn to a 64th always: drawn short of the glass
  by an eighth of a pixel, mercury's pool was not drawn at all (§4).

The first build drew everything to a quarter: static scenes moved (four gate cases: `reflection.9`'s strata,
`surface_optics.1` and `.4`, `tubing.8`'s O9), so the quarter was kept to what moves. The second judged "moving" by the
exact contents: mercury's 1e-10 mL a step of vapour moved its signature at every scene, and every liquid in the study's
plays was held at a quarter. Neither kept.

## 2. What it spares

Siphon's waiting (the census play with `experiment:siphon`, 600 frames of its waiting mark; lab_tests
`rekey: what lies in a vessel is drawn to a quarter*`): its vessels' surface rows drawn anew in **116 of 599 frames**,
from 299 at a 64th. Its beams traced a sampled frame on the CPU (TDD 449 §3): 53 at a 64th, 17.8 at a quarter.

GPU (a player's frames, `make pass-times`, this branch against its base 1932337b turn about, siphon's census play):

GPU_TABLE

## 3. The picture

`chem_tool study pass --build single --against` the same plays dumped with every vessel at a 64th, `--truth` judging
the pixels that differ (the truth traced on this run's scene):

| play | marks that differ | from the truth: this run | the 64th's |
|---|---|---|---|
| siphon (census, waiting cut to 30 s) | 2 of 3 | 129 (2 visible) | 184 (6 visible) |
| fizz | 1 of 3 | 100 (3 visible) | 139 (3 visible) |
| ammine | 0 of 2 | 0 | 0 |
| the study's 13 plays | 49 of 114 | 159,137 (2,957 visible) | 157,224 (2,896 visible) |

Of the study's, tubes' is nearly all (152,638 and 150,580: its pass settling, as far from the truth either way); mercury
24 and 31, none visible. Where it differs, this run's picture is as near the truth as the 64th's, or nearer: a
quarter's level is drawn where the scene has it, its edge's coverage within an eighth of a pixel.

## 4. Open

- **A pool short of the glass is not drawn.** Mercury's pool (Stage 215, slid to the beaker's wall: its foot 2.0200 cm
  across, the glass's inside) floored to an 8th or a quarter of a pixel in the zoomed view (`study pass --only mercury`,
  mark 5, w 423 px) lay 0.0007 cm short of the glass, and the beaker below its surface line was traced as air: the
  pass and the truth alike, so the model's, not a tracer's. At a 16th or a 64th (0.0001 cm short or less) it is drawn.
  The foot is checked by `inside()` and its end added as a crossing (`optics_trace.cpp`, `inside_crossings`, which 8);
  where the two disagree was not found. Stage 454 keeps a slid foot at a 64th; a 64th of a small view (the cabinet's,
  w 27 px: 0.003 cm) was not checked.

## 5. Tests

- lab_tests `rekey: what lies in a vessel is drawn to a quarter of a pixel*` (Stage 454): siphon's levels drawn anew in
  at most a third of the waiting's frames (299 of 599 at a 64th; 116 now).
- O9 (`check_O9`, `optics_reference.cpp`): a ray past the loose allowance has how fast its landing moves read again a
  thousandth of a pixel each way, the larger taken. `tubing.8`'s second scene drew the high beaker's moving level to a
  quarter, and its ray at (447, 542), 400 nm, grazed the water's surface: a ten-millionth of a pixel moved its landing
  0.07 px, and the two tracers landed 0.0097 px apart (where they start, some 3e-8 px apart), while its neighbours half
  a pixel off landed within a pixel of each other (the slope read 1). Moving the level 5 um sent it 264,000 px off.
  The allowance per unit of slope is unchanged; O9's self-test (a wrong glass) still fires.
- The scene file (`tests/support/scene_file.hpp`) carries `content_still` (chem2sce9).

## 6. Phases

| phase | what | state |
|---|---|---|
| 454.1 | quarter while moving, 64th stood; the siphon test; O9's close slope | done |
| 454.2 | moving judged at a 64th, twice within 60 scenes; a slid foot at a 64th (mercury) | done |
| 454.3 | the truth comparison; GPU frames | GPU_STATE |
| 454.4 | the user's look | pending |
