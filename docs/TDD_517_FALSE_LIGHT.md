# Stage 517: no pixel shows light that is not there (T-REN-ZOOM-8)

The track's sixth stage (`docs/roadmap/ROADMAP.md`, T-REN-ZOOM). Black, cyan and orange pixels stood on the glass seams and
beside the liquids of a vessel seen close. Stage 511 (§6) took them for noise, a first batch of corrections shown at its
whole weight, and this stage was planned as *a correction shown for what it weighs*. They were two faults of single precision.
Both are mended, the first corrections are near the truth as they are, and no weighing is built. Two more faults
of the same kind were found on the way: a pixel at rest was mostly not told that the limits on its rays were lifted, and the
infrared view sometimes stood on rays traced for the visible. They are mended too.

## 1. What the pixels were

Le Chatelier's three tubes in their bath at 6x (`data/plays/zoom.json`), the GPU's picture: 932 pixels of a colour no light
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

**3. The lifts' tag, lost in the key.** This one made no dots. When frames hold, the limits on the rays are lifted (Stage
484), and a pixel at rest learns it by a small number added to its key. The number was added to the key's last part, which is
a sum of hashed tags: ten million and more where a pixel looks through a few vessels. A float there steps by one, and the
0.08 was rounded away. So where vessels stand in vessels, a view at rest kept the picture of the lower level. Whether it did
changed from run to run, since the tags hold an address. The gate's `pass_limits` had been failing by it now and then: 4 runs
of 60 on main.

**4. The infrared, lost in the shape's tag.** What is kept of a pixel's rays is told which range it was traced in, for glass
turns the infrared back. It was told by 0.41 added to a sum of the tags of every body the pixel looks through, and past 8.4
million a float loses that. The tags change from run to run, so in some runs the demo's infrared view kept the visible's
rays, and settled wrong: 136 and 151 pixels off the truth in the screenshots' `4_infrared`, in 2 of 8 runs.
With every tag made 4 million it was wrong in each of three runs, by 1,048 to 1,068 pixels; mended, by 10 and 4 with the same
tags. It is the debug view's picture alone: no reading is taken from it.

## 2. The rules

- A strip within one cell of the wall is read as that cell's radiance; over one edge, by its share each side of it. The sweep
  of a footprint within one cell is read so too. (`wall_span`, `swept_wall`; GAME_SPEC §12.3, "The wall is a table".)
- A job carries its beam's place as two whole numbers: how many times 4,096 goes into it, and what is left. Each is far under
  what a float holds. (`beam_place_put`, `beam_place`, in the per-pixel source, so the CPU tests the GPU's own text.)
- The lifts' tag is added to the key's small part, which is a few units at most. (`path_of`; GAME_SPEC §12.3, "Lifted while the
  frame holds".) It moves only where a lift changes the limits the rays are given: under `make run FULL=1` and in the
  screenshots the environment sets them, and a lift of the level started every pixel again for nothing.
- What is kept of a pixel's rays is told of the infrared by the sign of its shape's tag. A tag is a whole number of 2^20 at
  the most, so the sign and a lift's 0.173 are both exact enough to tell. (`shape_told`.)
- **O45: no pixel shows less than no light.** A pixel with 64 points or more has no part of its light under -0.05 of white.
  `lab::check_O45`; `cg_optics_light` for a host.

## 3. Measured

Pixels of an impossible colour in the GPU's picture (the tubes at 6x, a player's governed frame):

| Frames after the arrival | Before | The first mended | Both |
|---|---|---|---|
| 30 | 324 | 226 | 0 |
| 150 | 932 | 594 | 0 |
| 210 | 951 | 648 | 0 |

In the GPU's own history at 150 and 210 frames, over the whole screen: no settled pixel under no light, and none brighter than
1.5 of white. Records with a share out of its range: 1,412, then 0.

**First corrections are worth their whole weight.** The strip at a player's budget, against the same strip settled: in the
frames 1 to 1.5 s after the arrival, pixels visibly off went from 216 to 7–10, and a pixel with one or two batches was nearer
the truth than its estimate alone (a sum of distances of 486 for 906). Weighing them down would have made the picture worse.

**A lift at rest.** The seams settled, then the limits lifted: 45,832 corrections asked, where five runs in six asked none.
`pass_limits`' bottle: 60 runs of 60 reach the picture with no limits, where 55 of 60 did.

**The frames.** A player's governed frame on the M3 Pro, `make pass-times GOVERNED=1`, Stage 511's tree and this one turn
about, three turns each: mean ms over the mark.

| Mark (`data/plays/zoom.json`) | Stage 511 | This stage |
|---|---|---|
| held at the fit | 6.0, 5.8, 4.9 | 4.2, 4.1, 4.4 |
| held at 1.6x | 4.7, 5.8, 6.1 | 4.6, 4.5, 4.8 |
| held at 2.4x | 5.0, 7.3, 5.3 | 5.1, 4.7, 5.0 |
| held at 3.8x | 6.0, 6.0, 6.0 | 5.6, 6.2, 5.7 |
| arriving at 6x | 9.5, 9.4, 9.3 | 9.7, 9.3, 9.5 |
| settling at 6x | 15.4, 13.3, 13.6 | 8.6, 7.9, 8.5 |
| held at 6x | 8.6, 9.8, 10.6 | 10.0, 8.8, 9.9 |

The settling at 6x is the gain (9.4, 9.4 and 13.2 in Stage 511's tree an hour before). At the fit to 2.4x the frames are
shorter because the limits stay on, which is no gain: see §5. The cost play's marks are within 0.3 ms of what they were
(poured 13.9, at rest after it 14.7, stirred 6.3).

## 4. Left out

**A correction shown for what it weighs**, the stage's plan: see above.

## 5. Open

- **A display seen through a bath** is told of a change in front of it by one number, a sum of its key's four parts
  (`relay_step`'s `front_tag`): a small change can be lost there as in §1's third. Nothing was seen of it.
- **A lift is judged by the frames that trace it** (T-REN-ZOOM-10). A lift now starts the pixels of nested vessels again, as
  Stage 484 meant. All of them trace again and ask for their corrections at once, and the frames that takes are read as the
  level's own: the level is lowered, and tried again ever more rarely. The tubes at the fit stay at level 0 (a mean of 0.1
  and less), where Stage 511's tree said 1 to 2 at under 6 ms; at 1.6x and 2.4x the same; the cost play's last marks
  stand at 3 for 4, at 4 ms a frame. A lift's slowest frame at the fit is 32 ms, from 19 to 25. A lift wants what an
  arrival has: its pixels traced in turns, and nothing judged until they have settled.
- The lone slow frames (T-REN-ZOOM-9): an arrival's first, and one in some 50 where what a vessel holds is drawn anew.

## 6. Tests

- `test_rekey.cpp`: **O45**'s self-test: it fires on a settled pixel of one of the dots' colours and on a value that is no
  number, and not on a saturated colour off the display's range nor on a pixel of 16 points.
- `tools/test_pass_limits.sh` (ctest `pass_limits`): the new play `data/plays/zoom_seams.json`, a strip over the seams stepped
  pixel by pixel (`chem_tool study pass --region X,Y,W,H --step 1`), held to O45. It fails on the source before §1's first.
  Then the limits are lifted over the settled strip, and it must ask for corrections again: §1's third.
- `study pass` holds every mark of every play it is given to O45.
- `test_kept_tiles.cpp`: every place in twice the pool comes back from a job as it was; a float alone loses a place in six; the
  host's passes put and take it so.
- `test_kept_tiles.cpp`: no tag to 2^20 loses the range it is read in or a lift; the sum that told of the range loses it at
  more than 10,000 of 150,000.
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
| 5 | The lifts' tag in the key's small part; a lift at rest held in the gate | done |
| 6 | Frames timed | done |
| 6b | The screenshots' infrared found off the truth in some runs; its cause, proved with tags made large | done |
| 7 | The user's look and the sign-off | signed off 2026-12-15 |
