# TDD 377: a beam traced again as it was keeps its pixel's history

GAME_SPEC §12.2 (a pixel's history), §19 (the performance budget, R-GPU-5: 120 fps); the roadmap's T-GPU-5. TDD 347
§6 left one question open: thermometer's and dumas' waiting frames trace few beams again and still take the most
corrections of any experiment's waiting (thermometer's 1,361 sampled a frame), and on the GPU the parts pass (where
a pixel's corrections are read) is 16 of thermometer's 38.5 ms a waiting frame (TDD 347 §1).

## 1. Where the corrections come from

`chem_tool study retrace` (Stage 347) now says, of the full pass's pixels that took corrections, whether their key
moved since the frame before, how many frames their history has, and how many points; and of every sampled pixel,
whether its history started again this frame. Thermometer's waiting, 3,205 frames, every 8th pixel:

| a frame | |
|---|---|
| pixels whose history started again | 48.0 (of the full pass's, 23.2; they take no corrections that frame) |
| pixels that took corrections | 74.0: 62.7 with their key as the frame before's, 65.4 with a history under 4 frames, 72.9 under 128 points |
| corrections' rays | 1,719 |

So the corrections are not a change of colour (the question as TDD 347 put it): they are the fresh points of
histories started again a frame or two before. Neither the signature of what stands behind a body (its `SET` z, in a
refractor's pixels' key) nor the geometry hashed into a body's content signature (its `IDS` y) is the cause: taken
out of the hash (a temporary switch), the corrections were the same to the ray.

What starts them: a kept beam whose rows a change crosses is traced again (Stage 33), and a beam traced again starts
its pixel's history again (Stage 77: its rays have moved, and what its corrections found was found along the old
ones). The change is the thermometer's column: a tube's section whose liquid's end is drawn to a 64th of a pixel
(Stage 96) and moves by one in 1,148 of the 3,205 frames, as the column rises. Its rows (the end's stretch and the
glass's radius about it, some 7 rows) are crossed by the rays of the beaker's pixels on those rows, and of the other
beaker's 200 pixels away (a clear vessel's reflections may meet any body of another layer, Stage 109). The rays of
nearly all of them do not reach the column, and come out of the tracer bit for bit as they were.

(A heap in the beaker, its flat read drawn to a 1,024th of a pixel (Stage 347), changes in 315 frames, on its
rows from its foot to its top: the same, for the pixels whose rays pass over it.)

## 2. The change

`optics_pixel.glsl`: a beam traced again is compared with its record before the record is written (`kept_as`: every
vec4 of its geometry as `keep_beam` writes it, its stretch, form, landings, middle ray, mirror, surfaces passed and
chords, what its glass took in, layers, route, its guard's bodies, its later branches as geometry and the bodies they
met next; not what it brought as light, nor its rows). Where every beam of the pixel is as it was, and its rays go one
way (`beam_same`), its rays have not moved: its history is kept or started again by the drift rule, as a held beam's
is at a change of colour. A beam whose rays part is its middle ray alone in its record, its corrections' rays its
own: it starts again as before (Stage 248).

The tracing is not spared (the beams traced again a frame are as many); what is spared is the history started
again, and the fresh points it asks.

## 3. What it spares

The census play, each experiment's person 40 s, every 8th pixel on the CPU (single precision, the lean pass first),
the same build with the rule off (a temporary switch) and on, a frame:

| Experiment, mark | read | full pass | traced | corrections | started again |
|---|---|---|---|---|---|
| thermometer, waiting | 227 → 164 | 104 → 60 | 29.5 → 29.4 | 1,719 → 1,103 | 48.0 → 15.3 |
| dumas, waiting | 242 → 207 | 45 → 13 | 3.8 → 3.0 | 610 → 210 | 7.7 → 2.0 |
| capillary, waiting | 336 → 254 | 90 → 60 | 13.8 → 13.9 | 1,283 → 534 | 41.9 → 10.4 |
| bell_jar, waiting | 1,007 → 919 | 125 → 61 | 68.2 → 56.5 | 508 → 159 | 41.3 → 2.0 |
| ammine, waiting | 215 → 182 | 54 → 35 | 17.0 → 17.0 | 709 → 552 | 19.1 → 6.2 |
| freezing_point, waiting | 185 → 79 | 59 → 27 | 5.1 → 5.1 | 248 → 118 | 1.7 → 0.8 |
| seed, waiting | 125 → 116 | 17 → 11 | 0.9 → 0.9 | 189 → 114 | 1.8 → 1.0 |
| charles, waiting | 359 → 237 | 177 → 124 | 85.1 → 85.1 | 1,274 → 1,287 | 59.0 → 23.1 |
| fizz, waiting | 672 → 559 | 171 → 103 | 82.7 → 58.8 | 1,403 → 1,702 | 94.4 → 43.5 |
| alum_lab, all | the same | | | | |

Charles' and fizz's corrections do not fall: the pixels that take them are half as many (charles' 92 to 39 a frame,
fizz's 88 to 44), each taking twice the rays. The frames' budget of points shares itself among the pixels that ask
(OpticsFrames' 16 a pixel, as the GPU's governor shares its rays): fewer asking, each has more of its ask. What a
frame costs on the GPU is held to its budget either way; §4 times it.

## 4. On the GPU

The census's governed frames (a player's, `tools/census.py`), the rule off (a temporary define) and on, turn about,
twice, a person's game window waited out before each run. Mean ms a frame, and the share over 8.33 ms:

| Experiment, mark | off, 1 | on, 1 | off, 2 | on, 2 |
|---|---|---|---|---|
| fizz, acting | 9.06, 56 % | 7.11, 37 % | 9.07, 56 % | 7.13, 38 % |
| fizz, waiting | 15.25, 95 % | 13.13, 95 % | 14.79, 92 % | 13.14, 95 % |
| charles, acting | 5.58, 19 % | 5.40, 15 % | 5.57, 17 % | 5.46, 22 % |
| charles, waiting | 9.15, 64 % | 8.47, 47 % | 9.70, 74 % | 8.12, 44 % |
| thermometer, acting | 5.53, 24 % | 5.48, 24 % | 5.65, 22 % | 5.50, 23 % |
| thermometer, waiting | 10.49, 61 % | 11.53, 73 % | 11.28, 69 % | 10.59, 66 % |

Fizz's acting frames are 1.9 ms shorter, charles' waiting frames 0.7 to 1.6 ms (the frames over the budget from two
thirds to under a half). Thermometer's, whose corrections began the question, are as they were: the histories its
column starts again are a third fewer, and its waiting frames' cost is elsewhere (§7).

A first campaign kept the histories of the beams Stage 248 holds through a change of what lies where they look, their
rays parting (their records read, not traced, and taken as traced): `beam_same` was left standing where nothing was
traced. Fizz's waiting frames read 11.25 to 11.87 ms with the rule off then, 13.14 to 13.51 on: the off runs of the two
campaigns differ by 3.5 ms, the on runs by 0.4. Those beams start again as before now (a beam whose rays part has its
middle ray alone in its record, and the change is judged by the rows its corrections passed; whether that is enough to
keep their histories too is §7's).

## 5. Tests

- `test_rekey.cpp`, "a beam traced again whose rays come out as its record had them keeps its pixel's history"
  (Stage 377): thermometer's waiting, 220 frames, O12 every 20th; the histories started again held under half the
  beams traced again (on Linux, with the rule off 12,434 for 11,198: it fails; with it 4,044).
- Stage 77's ghost (`test_ghost.cpp`) as it was, the rule off and on: none of the bath's 2,880 pixels visibly apart
  from the truth, the worst 3.36.

## 6. Records

(to come)

## 7. Open

- **Thermometer's waiting frames.** Its histories started again are a third fewer and its frames the same: what is
  left (31 sampled a frame started again: its water's surface, whose beams part, and the pixels whose rays pass the
  column's end) is not where its waiting frames' 10.5 to 11.5 ms go. The parts pass's share of them, timed by pass
  (`make pass-times`), is the next question.
- **A parted beam held through a change** (Stage 248) is taken as traced and starts again. Its corrections' rows are
  in its record, and a change off them leaves what they found as it was, as a beam traced again as it was does.
  Keeping those histories too moved charles' waiting frames further in the first campaign (to 7.66 and 8.45 ms) and
  fizz's waiting frames are not told apart (§4); not kept here.
- **Fizz's CPU corrections.** On the CPU (§3) fizz's and charles' corrections do not fall with the histories kept:
  the pixels that ask are fewer and each is given more of the frame's points. The CPU's census is not the GPU's cost:
  the census on the GPU judges such a change.

## 8. Phases

| Phase | What | State |
|---|---|---|
| 377.1 | Where thermometer's waiting corrections come from (`study retrace`: corrected pixels, their keys, ages and points; histories started again) | done (§1) |
| 377.2 | A beam traced again as it was keeps its history; the CPU's census turn about | done (§2, §3) |
| 377.3 | The GPU's census turn about | |
| 377.4 | The picture held (`make pass-ab PICTURE=1`), tests, records | |
| 377.5 | The user's look | |
