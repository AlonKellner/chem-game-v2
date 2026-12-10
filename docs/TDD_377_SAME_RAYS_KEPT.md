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
met next; not what it brought as light, nor its rows). Its rays have not moved where every beam of the pixel is as it
was, its rays go one way (`beam_same`), the pixel's estimate came out as it was (the frame before's, channel for
channel), and what its corrections had found beyond that estimate is less than an eye sees (under 1 on the eye
metric). Then its history is kept, or started again by the drift rule, as a held beam's is at a change of colour. A
beam whose rays part is its middle ray alone in its record, its corrections' rays its own: it starts again as before
(Stage 248), and so does a beam held through a change (read, not traced).

The last two conditions came from the truth. Without them (the rule as first built: the beams' geometry alone), the
tubes' play kept four pixels at a tube's edge visibly off the truth for good (at (1084, 436), (1084, 508), (1084,
588), (1204, 548)). A thin line that the pixel's corrections had found stood apart from its estimate, and the history
held what was found along rays that the change had since crossed. The drift rule (`plain`) did not catch them, and
the same estimate alone did not either. The corrections' own reach does: a pixel whose corrections found something an
eye would see starts again.

The tracing is not spared (the beams traced again a frame are as many); what is spared is the history started
again, and the fresh points it asks.

## 3. What it spares

The census play, each experiment's person 40 s, every 8th pixel on the CPU (single precision, the lean pass first),
the rule off (a temporary switch, on this Mac) and the rule as it lands (on the runners, Linux: the lab's digests have
been the Mac's bit for bit since Stage 257), a frame:

| Experiment, mark | read | full pass | traced | pixels corrected | corrections | started again |
|---|---|---|---|---|---|---|
| thermometer, waiting | 227 → 186 | 104 → 82 | 29.5 → 29.5 | 74 → 52 | 1,719 → 1,757 | 48.0 → 32.1 |
| dumas, waiting | 242 → 218 | 45 → 27 | 3.8 → 3.1 | 40 → 23 | 610 → 482 | 7.7 → 4.8 |
| capillary, waiting | 336 → 333 | 90 → 89 | 13.8 → 13.8 | 77 → 75 | 1,283 → 1,281 | 41.9 → 40.3 |
| bell_jar, waiting | 1,007 → 964 | 125 → 96 | 68.2 → 61.6 | 56 → 34 | 508 → 443 | 41.3 → 23.3 |
| ammine, waiting | 215 → 186 | 54 → 37 | 17.0 → 17.3 | 37 → 20 | 709 → 642 | 19.1 → 7.8 |
| freezing_point, waiting | 185 → 174 | 59 → 58 | 5.1 → 7.9 | 54 → 50 | 248 → 233 | 1.7 → 1.4 |
| seed, waiting | 125 → 123 | 17 → 17 | 0.9 → 1.0 | 16 → 16 | 189 → 200 | 1.8 → 1.8 |
| charles, waiting | 359 → 252 | 177 → 133 | 85.1 → 85.1 | 92 → 48 | 1,274 → 1,392 | 59.0 → 34.7 |
| fizz, waiting | 672 → 594 | 171 → 128 | 82.7 → 64.3 | 88 → 64 | 1,403 → 1,629 | 94.4 → 66.9 |

(Alum_lab's shard died on the runner before it ran; with the rule's first form, its census was the same to the
digit.)

The rule's first form (§4.3) spared more, started again a frame: thermometer's 48.0 → 15.3, capillary's 41.9 →
10.4, charles' 59.0 → 23.1, fizz's 94.4 → 43.5. The conditions the truth asked for (§2) give back about half of
that. Capillary keeps almost nothing, probably for the same reason as the tubes' edge pixels (a thin line found by the
corrections: its tube's meniscus; not looked at pixel by pixel).

The corrections a frame do not fall where the pixels that take them do (thermometer, charles, fizz): fewer pixels
ask, each taking more rays. The frame's budget of points shares itself among the pixels that ask (OpticsFrames' 16 a
pixel, as the GPU's governor shares its rays): with fewer asking, each gets more of what it asks. The CPU's count is
held to that budget and does not say what the GPU spends. §4.2 times that.

## 4. On the GPU

### 4.1 A player's frames, the rule as it lands

The census's governed frames (a player's, `tools/census.py`), the rule off (a temporary define) and on, turn about,
twice. Mean ms a frame, and the share over 8.33 ms:

| Experiment, mark | off, 1 | on, 1 | off, 2 | on, 2 |
|---|---|---|---|---|
| fizz, acting | 8.88, 46 % | 7.97, 42 % | 8.96, 51 % | 7.93, 43 % |
| fizz, waiting | 12.97, 71 % | 13.33, 91 % | 14.72, 93 % | 13.29, 91 % |
| charles, acting | 5.68, 21 % | 5.55, 17 % | 5.86, 24 % | 5.59, 21 % |
| charles, waiting | 9.28, 66 % | 9.15, 66 % | 8.66, 57 % | 9.10, 66 % |
| thermometer, acting | 5.52, 27 % | 5.38, 23 % | 5.41, 22 % | 5.54, 28 % |
| thermometer, waiting | 10.84, 64 % | 11.77, 73 % | 10.41, 61 % | 11.42, 70 % |

Fizz's acting frames are about 1 ms shorter in both turns. The rest are not told apart: fizz's waiting frames with the
rule off read 12.97 and 14.72 ms in two turns of the same build, and the rule's 13.3 lies between them. Thermometer's
waiting frames read about 1 ms longer in both turns. A player's frame is governed (the governor gives the pass what
the frame has left), so it says what a player sees, not where the time goes. §4.2 times the passes themselves.

(This campaign looked for a person's game window by a pattern that missed one; a window seen later, during §4.2's
first try, was a person's game. Whether one was open during this campaign is not known: a reason more to read §4.2,
which watched for any Godot window, before these numbers.)

### 4.2 Thermometer's waiting, pass by pass

`make pass-times` on the census's thermometer play (`build/profile/plays347/census_thermometer.json`): each pass ended
and waited for, the governor off, the rays' budget the host's; origin/main against the branch, turn about, twice.
Every run watched for any Godot window that was not its own, and stopped if one opened. A mark's median ms a frame:

| Mark | main | the branch | |
|---|---|---|---|
| opening | 2.33 (2.30..2.33) | 2.37 (2.34..2.37) | overlap |
| acting | 5.99 (5.83..5.99) | 5.98 (5.97..5.98) | overlap |
| waiting | 18.96 (18.92..18.96) | 16.85 (16.79..16.85) | −2.11 ms (−11 %), apart |
| restart | 24.61 (23.97..24.61) | 26.18 (25.06..26.18) | +1.57 ms (+6 %), apart |

The waiting mark's passes (turn 1, waiting's 5,605 frames each):

| Pass | main | the branch |
|---|---|---|
| screen | 0.62 | 0.62 |
| corners | 0.37 | 0.37 |
| lean | 2.37 | 2.27 |
| full | 0.97 | 0.93 |
| apart (the corrections) | 12.99 | 10.29 |
| meter | 0.43 | 0.44 |
| pixels listed apart | 6,813 | 4,887 |
| jobs | 130,518 | 107,739 |

The corrections pass is where thermometer's waiting time goes (two thirds of it), and it is where the rule gains: a
fifth fewer jobs, 2.7 ms. The restart mark is a frame where every history starts again. Its full pass is shorter and
its parts pass longer; its 14 frames make a small sample.

Thermometer's governed frames (§4.1) do not show the gain. The likely reason, not measured here: the governor spends
what the passes spare, so with fewer corrections asked it gives the frame more rays.

### 4.3 The rule's first form (geometry alone)

The census as in §4.1, with the rule as first built (§2: the beams' geometry alone, no condition on the estimate or
the corrections). Its frames were shorter than those of the rule as it lands, but its picture was not (§2, §6):

| Experiment, mark | off, 1 | on, 1 | off, 2 | on, 2 |
|---|---|---|---|---|
| fizz, acting | 9.06, 56 % | 7.11, 37 % | 9.07, 56 % | 7.13, 38 % |
| fizz, waiting | 15.25, 95 % | 13.13, 95 % | 14.79, 92 % | 13.14, 95 % |
| charles, acting | 5.58, 19 % | 5.40, 15 % | 5.57, 17 % | 5.46, 22 % |
| charles, waiting | 9.15, 64 % | 8.47, 47 % | 9.70, 74 % | 8.12, 44 % |
| thermometer, acting | 5.53, 24 % | 5.48, 24 % | 5.65, 22 % | 5.50, 23 % |
| thermometer, waiting | 10.49, 61 % | 11.53, 73 % | 11.28, 69 % | 10.59, 66 % |

With this form, fizz's acting frames were 1.9 ms shorter and charles' waiting frames 0.7 to 1.6 ms shorter (the share
of frames over the budget fell from two thirds to under a half). The conditions the truth asked for (§2) gave back
charles' gain and half of fizz's.

An earlier campaign kept the histories of the beams Stage 248 holds through a change of what lies where they look, their
rays parting (their records read, not traced, and taken as traced): `beam_same` was left standing where nothing was
traced. Fizz's waiting frames read 11.25 to 11.87 ms with the rule off then, 13.14 to 13.51 on: the off runs of the two
campaigns differ by 3.5 ms, the on runs by 0.4. Those beams start again as before now (a beam whose rays part has its
middle ray alone in its record, and the change is judged by the rows its corrections passed; whether that is enough to
keep their histories too is §7's).

## 5. Tests

- `test_rekey.cpp`, "a beam traced again whose rays come out as its record had them keeps its pixel's history"
  (Stage 377): thermometer's waiting, 220 frames, O12 every 20th. The histories started again are held under 95 % of
  the beams traced again. On Linux, with the rule off it fails (12,434 for 11,198, 111 %); with the rule as it lands,
  9,346 (83 %); with its first form (§4.3), 4,044.
- Stage 77's ghost (`test_ghost.cpp`) as it was: none of the bath's 2,880 pixels visibly apart from the truth, the
  worst 4.3 (3.36 with the rule off). The `kept:` cases and Stage 347's `rekey:` cases pass, on the runners.

## 6. Records

No session's, experiment's or verification's record moves: the per-pixel source changes no simulation.

The picture, `make pass-ab PICTURE=1` against origin/main on the CPU (13 plays, 228 marks, double and single
precision): 683 pixels over 1 on the eye metric, and 1 visible (the tubes' play, mark 8, (1148, 564), 8.6). The
work: 0.989 to 1.006 of main's instructions, by play.

The truth judges where the two stand apart (`chem_tool study pass --against <main's dump> --truth`: the tubes' and the
bench's plays, double precision, every mark). Of the 79 pixels over 1, 57 are nearer the truth with the branch and
22 with main. The one visible pixel is main's: (1148, 564) is 27.2 from the truth on main (1 visible) and 18.9 on the
branch (none visible). On the tubes' play's last mark, the branch's pixels are 35.5 from the truth in all, main's
45.1.

## 7. Open

- **Thermometer's waiting frames.** Ungoverned, its waiting mark is 16.9 ms of passes (§4.2), 10.3 of them
  corrections. A player's frame is held near 11 ms by the governor and does not show the 2.1 ms spared. What is left
  is, by §1's census (not timed apart), mostly the fresh points of the histories still started again: the water's
  surface, whose beams part, and the pixels whose rays pass the column's end. Spreading
  one pixel's corrections over several frames' budgets, or over lanes, is a question for a stage of its own.
- **Why the restart mark is longer** (§4.2: +1.6 ms, 14 frames). Not looked into.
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
| 377.3 | The GPU's census turn about; thermometer's passes timed (`make pass-times`) | done (§4) |
| 377.4 | The picture held (`make pass-ab PICTURE=1`, the truth judging), tests, records | done (§5, §6) |
| 377.5 | The user's look | |
