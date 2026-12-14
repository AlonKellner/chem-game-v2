# TDD 454: siphon's moving level drawn to a quarter of a pixel: built, measured, dropped

Stage 454 (GAME_SPEC §12.3, "A pixel's history"; the 8 ms frame, the user's goal of 2026-12-08). Stage 449 (TDD 449 §3)
found siphon's waiting held at 73 frames a second (governed) by its two falling levels: each crossing of a 64th of a
pixel drew the contents anew and traced again the beams of the pixels whose rays cross the changed rows. Drawn to a
quarter of a pixel, 87 a second. The user chose to build it and judge it by eye ("Build it, show me", 2026-12-14): a
change of the picture (class C).

**Outcome.** Built (§1), it drew siphon's levels anew in 116 of 599 waiting frames, not 299, and its pictures were as
near the truth as the 64th's (§3); but on this stage's base it gained siphon no frame on the GPU (§2). The user dropped
it (2026-12-14, "Drop the change, land findings"): the game is as it was, and this document keeps what was found,
the mercury pool's fault (§4) and O9's slope at a grazing ray (§5) among it.

## 1. The rule, as built (not kept)

What lies in a vessel (its level, vortex, sediment and pile, its surface's shape and a pool's foot; FORM z, the surface
row) is drawn to a **quarter of a pixel while it moves** and to a **sixty-fourth once it stands**, as before.

- **Moving**: an upright vessel whose contents as drawn at a 64th changed twice within `CONTENT_STILL` = 60 frames of
  the screen (half a second at 120 frames a second), the last of them within 60 frames of now. A siphon's level crossing
  a 64th at nearly every frame moves; a vortex growing moves.
- **Standing**: everything else. A liquid warming or losing vapour crosses a 64th now and then (Stage 171's steaming
  bath: some hundreds of frames between); a single change does not make it move, so its picture is as before.
  A vessel new to the scene stands. **A vessel turned** (poured) stands: its surface is drawn against its lip as it
  turns, and a quarter's steps against the lip's smooth rise went toward the lip and back (`over_brim`'s bottle, Stage
  265: 132 times in 541 frames, by up to 0.0135 cm).
- The frames are the screen's (`Ui::frame`'s count, `OpticsRoom::frame`); each vessel keeps the frame of its last change
  and of the change before (`OpticsScene::content_still`), so a scene composed again for its frame is the same scene
  (Stage 312's `compose` test), and a change composed again within its frame keeps the change before it (a threaded
  screen composes on the lab a frame late, then on its steps collected: Stage 164's `threaded` test). A scene of no
  screen (an instrument's reading, a demo's: `frame` -1) stands.
- A vessel is followed from scene to scene by its id (its body's name, else its item's id) and its place among the
  bodies of that id (a thermometer's parts share one) (`native/game/include/lab/optics_scene.hpp`, `CONTENT_MOVING`,
  `CONTENT_STOOD`, `CONTENT_STILL`).
- **A foot slid to the glass** (Stage 215's pool against the wall) is drawn to a 64th always: drawn short of the glass
  by an eighth of a pixel, mercury's pool was not drawn at all (§4).

Built in turns, each found wanting by a gate:

1. Everything to a quarter: static scenes moved (four gate cases: `reflection.9`'s strata, `surface_optics.1` and `.4`,
   `tubing.8`'s O9).
2. A quarter while the exact contents changed, counted in scenes composed: mercury's 1e-10 mL a step of vapour moved
   its signature at every scene and held every liquid in the study's plays at a quarter (and its pool vanished, §4);
   CI's gate found a scene composed again differing from the first (`play_person.1`, `threaded.3`) and the poured
   bottle's surface going to and fro (`over_brim.13`).
3. The rule above.

## 2. What it spares

Siphon's waiting (the census play with `experiment:siphon`, 600 frames of its waiting mark; lab_tests
`rekey: what lies in a vessel is drawn to a quarter*`): its vessels' surface rows drawn anew in **116 of 599 frames**,
from 299 at a 64th. Its beams traced a sampled frame on the CPU (TDD 449 §3): 53 at a 64th, 17.8 at a quarter.

GPU (a player's frames, `make pass-times`, this branch against its base 1932337b turn about, siphon's census play):

| siphon's waiting (2,100 frames) | the base, turns 1 / 2 | this branch (25f3f267), turns 1 / 2 |
|---|---|---|
| governor off: mean frame | 17.93 / 17.90 ms (56 a second); median 16.0 | 17.78 / 17.93 ms (56 a second); median 15.8 / 16.0 |
| governed: mean frame | 10.82 / 11.84 ms (92 / 84 a second); rays' budget median 30k / 59k | 10.75 / 11.31 ms (93 / 88 a second); 38k / 65k |

**No gain beyond the turns' noise.** On this base (1932337b, Stage 444's train) siphon's waiting is already where TDD
449 measured its quarter-pixel switch (governor off 17.9 ms; governed 84 to 92 a second, against TDD 449's 73 at a
64th). Governor off, 89 % of both versions' frames are over 8.33 ms: they pair at the display's 16.7 ms (TDD 449 §1),
and the beams the quarter spares (53 to 17.8 a sampled frame on the CPU) do not bring a frame under it. Governed, the
budget the governor gives rays is a third to a half of TDD 449's (134k at a 64th there), so what the levels cost is
already cut. TDD 449's 23.8 → 17.9 ms was measured on its own branch's base, whose siphon frame this base no longer has.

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
  where the two disagree was not found. The game draws a slid foot floored to a 64th of a pixel, as before this
  stage: a 64th of a small view (the cabinet's, w 27 px: 0.003 cm short at most) may meet it; not checked.

## 5. Tests (built with the rule, gone with it)

- lab_tests `rekey: what lies in a vessel is drawn to a quarter of a pixel*` (Stage 454): siphon's levels drawn anew in
  at most a third of the waiting's frames (299 of 599 at a 64th; 116 now).
- O9 (`check_O9`, `optics_reference.cpp`): a ray past the loose allowance has how fast its landing moves read again a
  thousandth of a pixel each way, the larger taken. `tubing.8`'s second scene drew the high beaker's moving level to a
  quarter, and its ray at (447, 542), 400 nm, grazed the water's surface: a ten-millionth of a pixel moved its landing
  0.07 px, and the two tracers landed 0.0097 px apart (where they start, some 3e-8 px apart), while its neighbours half
  a pixel off landed within a pixel of each other (the slope read 1). Moving the level 5 um sent it 264,000 px off.
  The allowance per unit of slope is unchanged; O9's self-test (a wrong glass) still fires. Not kept with the rule: a
  test that meets such a ray again has its reading here.
- The scene file (`tests/support/scene_file.hpp`) carries `content_still` (chem2sce9).

## 6. Phases

| phase | what | state |
|---|---|---|
| 454.1 | quarter while moving, 64th stood; the siphon test; O9's close slope | done |
| 454.2 | moving judged at a 64th, twice within 60 frames; a slid foot at a 64th (mercury) | done |
| 454.2b | frames, not scenes composed; upright only; a change composed again within its frame (CI: play_person, threaded, over_brim) | done |
| 454.3 | the truth comparison; GPU frames: no gain on this base | done |
| 454.4 | the user's decision (2026-12-14): the change dropped, these findings landed | done |
