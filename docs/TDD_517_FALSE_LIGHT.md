# Stage 517: no pixel shows light that is not there (T-REN-ZOOM-8)

The track's sixth stage (`docs/roadmap/ROADMAP.md`, T-REN-ZOOM). Black, cyan and orange pixels stood on the glass seams and
beside the liquids of a vessel seen close. Stage 511 (§6) took them for noise, a first batch of corrections shown at its
whole weight, and this stage was planned as *a correction shown for what it weighs*. They were two faults of arithmetic.
Both are mended, the first corrections are near the truth as they are, and no weighing is built.

## 1. What the pixels were

Le Chatelier's three tubes in their bath at 6x (`data/plays/zoom.json`), the GPU's picture: 900 pixels of a colour no light
has. Not noise: a pixel stayed wrong after 128 points, and its corrections were tens of times the wall's own light, up and
down.

**1. The wall's light over a strip far off the screen.** A seam's rays land thousands of pixels past the screen's edge, where
the wall is one cell. The light of a strip was the difference of two places in that cell, counted from its far end, over the
strip's width. Since Stage 465 the GPU traces a beam at one wavelength, so a band's strip is some 0.00002 px wide, and in
single precision two places out there differ by nothing or by a thousandth of a pixel. The strip read 0, 22.8 or 45.6 for
0.713.

The CPU's build of the same source shows it, stepped pixel by pixel: 45 pixels in a strip 450 by 64.

**2. The place of a kept beam.** The GPU's passes read a pixel's corrections apart (Stage 221), and each job carried where its
pixel's kept beam lies in the pool, as a float. A float holds every whole number to 16,777,216. The pool is 25,162,368 vec4s
long. Past record 254,200 every odd place became its neighbour: the pass read the beam from a record one vec4 out, and wrote
the rows it crossed one vec4 out as well. One pixel in two, in every view that fills two thirds of the pool.

No test could see it: the CPU's frames carry the place as a whole number, no gate has a GPU, and the screenshots' views are too
far off to fill the pool. It was found in a dump of the pool: a share of light of 702, which was a row of the screen.

## 2. The rules

- A strip within one cell of the wall is read as that cell's radiance; over one edge, by its share each side of it. The sweep
  of a footprint within one cell is read so too. (`wall_span`, `swept_wall`; GAME_SPEC §12.3, "The wall is a table".)
- A job carries its beam's place as two whole numbers, each under 4,097 by some 6,143. (`beam_place_put`, `beam_place`, in the
  per-pixel source, so the CPU tests the GPU's own text.)
- **O45: no pixel shows less than no light.** A pixel with 64 points or more has no part of its light under -0.05 of white.
  `lab::check_O45`; `cg_optics_light` for a host.

## 3. Measured

Pixels of an impossible colour in the GPU's picture (the tubes at 6x, a player's governed frame):

| Frames after the arrival | Before | The first mended | Both |
|---|---|---|---|
| 30 | not counted | 226 | 0 |
| 150 | 900 | 594 | 0 |
| 210 | not counted | 648 | 0 |

In the GPU's own history at 150 and 210 frames, over the whole screen: no settled pixel under no light, and none brighter than
1.5 of white. Records with a share out of its range: 1,412, then 0.

**First corrections are worth their whole weight.** The strip at a player's budget, against the same strip settled: in the
frames 1 to 1.5 s after the arrival, pixels visibly off went from 216 to 7–10, and a pixel with one or two batches was nearer
the truth than its estimate alone (a sum of distances of 486 for 906). Weighing them down would have made the picture worse.

**The frames.** TIMING

## 4. Left out

**A correction shown for what it weighs**, the stage's plan: see above.

## 5. Open

- The lone slow frames (T-REN-ZOOM-9): an arrival's first, and one in some 50 where what a vessel holds is drawn anew.

## 6. Tests

- `test_rekey.cpp`: **O45**'s self-test: it fires on a settled pixel of one of the dots' colours and on a value that is no
  number, and not on a saturated colour off the display's range nor on a pixel of 16 points.
- `tools/test_pass_limits.sh` (ctest `pass_limits`): the new play `data/plays/zoom_seams.json`, a strip over the seams stepped
  pixel by pixel (`chem_tool study pass --region X,Y,W,H --step 1`), held to O45. It fails on the source before §1's first.
- `study pass` holds every mark of every play it is given to O45.
- `test_kept_tiles.cpp`: every place in twice the pool comes back from a job as it was; a float alone loses a place in six; the
  host's passes put and take it so.
- The Godot host holds O45 to the GPU's own history at every picture a play takes (`LAB_SHOTS`): the play fails and says how
  many and where. With §1's second put back it fails, with 5 pixels at 150 frames and 92 at 210.
- `smoke.c`: `cg_optics_light`.

## 7. Phases

| Phase | What | State |
|---|---|---|
| 1 | The study steps a part of the screen alone and reads its pixels by their points | done |
| 2 | The wall over a strip within a cell, over an edge | done |
| 3 | O45, its self-test, the seams' play | done |
| 4 | The GPU's remainder: the place of a kept beam; its test; O45 on the GPU | done |
| 5 | Frames timed; the user's look | |
