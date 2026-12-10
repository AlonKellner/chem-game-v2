# TDD 347: the GPU's fixed work, split by pass

GAME_SPEC §19 (the performance budget, R-GPU-5: 120 fps); the roadmap's T-GPU-5. Stage 311's census (TDD 311 §4 (b),
§5 (2)) found a second cause of frames over 8.33 ms: GPU work the governor's rays do not reach. Stage 312 took the
CPU's part out (TDD 312 §3: no frame of the eight experiments over by the CPU alone); what is left over the budget is
the GPU's. Over the census's 74 experiments (311's, the eight of 312 replaced), 32 % of frames are over and 1 % by
the CPU alone; 16 experiments have most of their frames over, every one of them by the GPU.

This stage times those experiments' census plays pass by pass (`make pass-times`, Stage 272) at the host's rays'
budget and at a quarter, so the work a pass does whatever the rays is told from the rays' own, and takes away what
one pass or feature holds across them.

## 1. Where the GPU's time goes

Each experiment's census play, the governor off, one turn, at 300,000 points (the host's) and 75,000, each pass ended
and waited for (`make pass-times TURNS=1 RAYS=`; a mark's median, ms). Mountain's and hydrogen_volume's are the census
plays whole; the rest were cut to the person's first 60 s (`build/profile/plays347/`), so a waited run (some 30 ms a
frame) fits its window's time limit: mixtures' 60 s end before its waiting. A run a person's game window overlapped
was set aside and run again (five were; thermometer's at 75,000 three times, so it has none). Fizz's is TDD 311 §4's.

| Experiment, mark | frames | points | screen | corners | lean | full | apart | meter | sum | listed | jobs |
|---|---|---|---|---|---|---|---|---|---|---|---|
| dumas, acting | 4204 | 300k | 0.53 | 0.21 | 0.86 | 0.45 | 1.85 | 0.43 | 5.40 | 5005 | 53264 |
| dumas, acting | 4204 | 75k | 0.56 | 0.23 | 1.26 | 0.63 | 5.39 | 0.46 | 8.80 | 4718 | 47430 |
| dumas, waiting | 2997 | 300k | 0.51 | 0.21 | 4.24 | 4.23 | 8.81 | 0.43 | 18.89 | 3617 | 66782 |
| dumas, waiting | 2997 | 75k | 0.59 | 0.25 | 5.01 | 4.15 | 11.89 | 0.49 | 22.47 | 3325 | 52625 |
| mountain, acting | 1596 | 300k | 0.69 | 0.23 | 0.61 | 0.36 | 0.24 | 0.71 | 3.13 | 3821 | 51695 |
| mountain, acting | 1596 | 75k | 0.61 | 0.24 | 1.23 | 0.63 | 5.54 | 0.49 | 9.01 | 3475 | 45441 |
| mountain, waiting | 2100 | 300k | 0.54 | 0.21 | 3.08 | 0.79 | 8.35 | 0.43 | 13.23 | 3821 | 96033 |
| mountain, waiting | 2100 | 75k | 0.60 | 0.24 | 2.05 | 0.67 | 5.52 | 0.48 | 10.89 | 3040 | 40649 |
| hydrogen_volume, acting | 1820 | 300k | 0.57 | 0.23 | 0.32 | 0.35 | 0.21 | 0.76 | 2.61 | 3497 | 32488 |
| hydrogen_volume, acting | 1820 | 75k | 0.52 | 0.21 | 0.74 | 0.46 | 0.34 | 0.45 | 5.09 | 3316 | 29356 |
| hydrogen_volume, waiting | 12580 | 300k | 0.54 | 1.11 | 2.28 | 8.19 | 7.29 | 0.43 | 19.45 | 9970 | 107650 |
| hydrogen_volume, waiting | 12580 | 75k | 0.71 | 1.11 | 2.13 | 4.69 | 1.18 | 0.55 | 10.93 | 5275 | 6085 |
| ammine, acting | 5432 | 300k | 0.59 | 0.31 | 0.67 | 0.52 | 0.27 | 0.79 | 4.47 | 4694 | 47427 |
| ammine, acting | 5432 | 75k | 0.57 | 0.29 | 1.04 | 0.64 | 4.99 | 0.50 | 8.23 | 4451 | 40523 |
| ammine, waiting | 1769 | 300k | 0.61 | 1.37 | 5.85 | 4.24 | 3.99 | 0.81 | 42.82 | 6727 | 62584 |
| ammine, waiting | 1769 | 75k | 0.61 | 1.46 | 2.21 | 4.61 | 2.58 | 0.82 | 10.78 | 5319 | 12130 |
| seed, acting | 2640 | 300k | 0.59 | 0.25 | 0.64 | 0.50 | 0.35 | 0.77 | 4.06 | 3547 | 39886 |
| seed, acting | 2640 | 75k | 0.54 | 0.24 | 1.05 | 0.62 | 4.45 | 0.49 | 7.67 | 3387 | 35579 |
| seed, waiting | 4350 | 300k | 0.56 | 0.98 | 3.64 | 18.99 | 10.45 | 0.56 | 31.40 | 2670 | 84223 |
| seed, waiting | 4350 | 75k | 0.60 | 1.92 | 4.11 | 24.38 | 11.99 | 0.80 | 42.64 | 2410 | 29605 |
| thermometer, acting | 1596 | 300k | 0.54 | 0.26 | 1.14 | 0.65 | 2.51 | 0.53 | 6.64 | 3243 | 39337 |
| thermometer, waiting | 5605 | 300k | 0.54 | 1.80 | 3.25 | 6.80 | 16.02 | 0.52 | 38.55 | 13206 | 101153 |
| bell_jar, acting | 2656 | 300k | 0.53 | 0.28 | 1.77 | 1.01 | 8.31 | 0.47 | 16.77 | 11058 | 141530 |
| bell_jar, acting | 2656 | 75k | 0.53 | 0.27 | 1.19 | 0.61 | 6.63 | 0.46 | 10.07 | 6258 | 63612 |
| bell_jar, waiting | 1500 | 300k | 0.53 | 0.38 | 5.60 | 6.84 | 6.80 | 0.46 | 24.81 | 9816 | 111231 |
| bell_jar, waiting | 1500 | 75k | 0.53 | 0.83 | 1.88 | 1.14 | 3.06 | 0.45 | 12.67 | 4738 | 31713 |
| mixtures, acting | 7201 | 300k | 0.76 | 0.28 | 0.42 | 0.36 | 0.19 | 0.77 | 3.45 | 3369 | 37964 |
| mixtures, acting | 7201 | 75k | 0.60 | 0.24 | 0.51 | 0.39 | 0.22 | 0.54 | 3.60 | 2945 | 30422 |

What they say:

- **The parts read apart and the full pass are where a waiting frame's time is** (apart 4 to 16 ms, full 4 to 19),
  not the screen's pass, the corners or the meter (under 2 ms together, whatever the rays).
- **In hydrogen_volume, bell_jar and mountain the rays' budget reaches it**: at a quarter, the full pass and the parts
  fall (hydrogen_volume's 8.2 and 7.3 ms to 4.7 and 1.2). The governor can hold these.
- **In seed and dumas it does not**: at a quarter of the rays seed's full pass is 24 ms (from 19) over 2,400 pixels,
  dumas' parts 11.9 (from 8.8). This is the fixed work: what a frame costs whatever the governor does.
- **Acting at a quarter of the rays costs more than at the host's** (mountain's parts 0.24 → 5.5 ms, ammine's,
  seed's, dumas' the same): with fewer rays a moving scene's pixels do not settle, and keep being read apart.
- Ammine's waiting frames alternate (a frame of 55 to 60 ms in the parts with 186,000 jobs, then one of 25 ms in the
  full pass with under a thousand), as fizz's did (TDD 311 §4).

**Seed's full pass, frame by frame** (its run's own lines, 300,000 points, waiting): 2,600 to 3,500 pixels listed, no
group, 150,000 to 165,000 jobs (50 parts a pixel), the full pass 22 to 28 ms and the parts 22 to 25. On the CPU (the
same source, `test_listed.cpp` with `LAB_LISTED_PLAY` and `LAB_LISTED_MARK`, new: Stage 221's study on any play), those
pixels trace no beam: every one reads a kept beam, 50 parts each, each with its correction's ray; and at a quarter of
the rays the CPU's work is a quarter (723,000 µs over 3,211 pixels to 150,000 to 200,000), where the GPU's full pass
is not shorter. So the full pass on the GPU is not its arithmetic.

**Not the list's count.** The full pass puts each part in the parts' list with an `atomicAdd` on the list's one count
(155,000 a frame from 3,000 threads). A diagnostic knob took a thread's places sixteen at a time (one atomic in
sixteen); seed's play, turn about, two turns each (ms, the waiting mark's median):

| places taken | full | apart | lean | sum |
|---|---|---|---|---|
| one at a time, turn 1 | 2.97 | 10.09 | 5.14 | 29.15 |
| sixteen, turn 1 | 3.05 | 8.25 | 5.76 | 32.66 |
| one at a time, turn 2 | 3.06 | 9.36 | 1.82 | 12.91 |
| sixteen, turn 2 | 3.05 | 8.33 | 5.65 | 32.63 |

The full pass the same either way: not the atomics (the knob was not kept). But it is 3 ms here, not 19 to 28: these
runs were after main was merged (Stages 265, 349, 351 and others), and the scene changed under seed (Stage 265 draws
what lies in a vessel at the frame's time). In the morning's run every frame had one listed pixel more than pending
(2,853 listed, 2,852 pending): one pixel whose parts were read in place, by its own lane, one after another, 50 of
them with their correction rays; after the merge, none. One such pixel is the full pass's 20 ms (Stage 221's latency,
§1 of its TDD: a pass so small runs as long as its slowest pixel). Which pixels are read in place, and why, is
§2's first question.

**A waited run is noisy.** The same pass over the same frames, one version, read 1.8 ms in one turn and 5.1 in the
next (the lean pass above). One turn says where the time is, not by how much a change moves it: a change is judged by
turns about, and by the census (a player's frames, governed).

**The census again, on the tree with main merged** (Stages 265, 312, 346, 348, 349, 351; `tools/census.py --only`,
an experiment a run, a person's window waited out; governed, a player's frames). Against the census before (311's for
these sixteen, which 312's eight did not include):

| Experiment | Frames | Mean ms | Over 8.33 | CPU alone over | Composed, mean ms | Waiting frames, mean ms |
|---|---|---|---|---|---|---|
| dumas | 14550 | 12.2 → 12.5 | 74 → 76 % | 0 → 0 % | 1.5 → 1.6 | 14.5 → 14.9 |
| fizz | 13850 / 14150 | 12.6 → 11.5 | 73 → 59 % | 0 → 0 % | 1.0 → 0.6 | 12.8 → 11.6 |
| mountain | 3846 | 10.2 → 9.1 | 69 → 63 % | 0 → 0 % | 1.4 → 1.0 | 11.4 → 11.7 |
| hydrogen_volume | 14550 | 11.8 → 8.9 | 67 → 53 % | 0 → 0 % | 2.3 → 1.2 | 12.4 → 9.5 |
| ammine | 14550 | 11.3 → 9.3 | 67 → 62 % | 9 → 0 % | 5.5 → 2.2 | 13.5 → 12.1 |
| seed | 7140 | 10.0 → 8.0 | 65 → 52 % | 0 → 0 % | 1.9 → 1.1 | 12.1 → 9.8 |
| activity_series | 14550 | 9.1 → 9.1 | 63 → 63 % | 0 → 0 % | 2.3 → 2.3 | 10.5 → 10.5 |
| thermometer | 14550 | 11.5 → 11.5 | 63 → 69 % | 0 → 0 % | 2.7 → 1.7 | 12.3 → 12.8 |
| molar_volume | 14550 | 10.1 → 9.1 | 63 → 57 % | 0 → 0 % | 2.2 → 1.5 | 10.5 → 9.7 |
| bell_jar | 4306 | 11.3 → 10.8 | 60 → 53 % | 0 → 0 % | 2.0 → 0.8 | 14.2 → 14.6 |
| torricelli | 2156 | 9.9 → 6.1 | 57 → 24 % | 0 → 0 % | 2.9 → 1.1 | 13.2 → 13.1 |
| siphon | 4390 | 10.7 → 10.2 | 56 → 50 % | 0 → 0 % | 2.1 → 0.6 | 13.6 → 12.8 |
| standard | 5308 | 9.5 → 6.1 | 54 → 29 % | 1 → 0 % | 3.0 → 0.8 | 14.3 → 12.5 |
| charles | 13312 | 8.6 → 8.7 | 54 → 59 % | 0 → 0 % | 2.3 → 1.3 | 9.6 → 9.9 |
| manometer | 1778 | 8.9 → 7.1 | 54 → 40 % | 0 → 0 % | 1.1 → 0.5 | 8.8 → 8.3 |
| capillary | 1168 | 10.6 → 8.7 | 51 → 31 % | 0 → 0 % | 1.5 → 0.7 | 10.6 → 8.5 |
| the sixteen | 144554 / 144854 | 10.8 → 9.7 | 64 → 59 % | 1 → 0 % | 2.4 → 1.4 | |

Most of it is Stage 312's composing, which these sixteen had not been counted with. Over all 74 experiments: 31 % of
frames over 8.33 ms (32 % before), the mean frame 7.5 ms, 11 experiments with most of their frames over (16 before):
dumas 76 %, thermometer 69, activity_series 63, mountain 63, ammine 62, fizz 59, charles 59, molar_volume 57,
hydrogen_volume 53, bell_jar 53, seed 52.

**Why beams are traced again in a waiting frame.** The CPU's study (`LAB_LISTED_STUDY`) now prints, a frame, why each
pixel's kept record was or was not held (Stage 248's reasons, `OpticsPixelWork::keep`), and with `LAB_LISTED_LIES`
which of each body's drawn values moved since the frame before:

- **Ammine**: at the waiting mark's start 5,500 pixels a frame are traced again, every one for a change on rows its
  rays pass. A beaker's vortex (`lie[16]`) deepens by 0.0027 cm a step (three of its drawn grains, a 64th of a pixel)
  and its sediment's pile falls, for some 300 frames after the stirring stops; then nothing moves and nothing is traced
  again. A transient: what moves is the picture.
- **Seed**: every other frame (the lab's step is every second frame of 120), 1,510 pixels are traced again for rows,
  with no drawn value of `lies` moving: the crystal is a heap (a solid at rest, Stage 174), whose height and base are
  put in the table in pixels as they are (`FORM` w, `MORE` z), not drawn to a 64th of a pixel as everything else a
  vessel holds is (Stage 33). It grows by a hair at every step, and every pixel whose rays pass the rows from the
  vessel's floor to its top is traced again at every step, as long as the experiment waits.
- **Dumas**: no rows; 84 pixels a frame for a branch's colour (reason 4), and some 1,700 held pixels a frame still
  correcting (what the flask holds warms: their histories start again; the lean pass re-reads 20,000).

**Over every experiment, on the CPU** (`chem_tool study retrace --experiment ID`, new: the census's play through the
CPU's copy of the pass in single precision, every eighth pixel across and down, a pixel in 64; each mark's pixels
traced again a frame and why, Stage 248's reasons; the drawn values that moved; on the runners, `make remote`, 85
experiments, 805,512 frames). Over all frames, 20.6 sampled pixels a frame are traced again: 11.7 for their shape, 6.4
for rows that changed under their rays, 0.3 none kept for them, 0.2 a branch's colour; and 383 corrections. In the
waiting frames (359,024 of them, 66 experiments) 25.8: rows 13.7, shape 7.4. The most, waiting (a frame, sampled):

| Experiment | traced | rows | shape | what moved most |
|---|---|---|---|---|
| freezing_point | 259 | 258 | 0 | a sediment's level and pile (b2 [22], [27]), a level (b1 [15]) |
| charles | 117 | 55 | 62 | a sediment's pile (b4); a syringe's plunger (§2) |
| peroxide | 82 | 0 | 82 | |
| fizz | 81 | 10 | 0 | a body's place (b2 [8] to [11], in 6,611 frames) |
| mixtures | 78 | 43 | 5 | levels (b1, b2 [15]); a branch's colour 24 |
| molar_volume | 73 | 0 | 41 | |
| bell_jar | 69 | 69 | 0 | its surface's shape (b0 [52] to [57]) |
| ammine | 65 | 65 | 0 | a sediment (b6), a level (b7) |
| hydrogen_volume | 63 | 0 | 51 | |
| thermometer | 50 | 49 | 0 | (§2: the reflection's rows) |

Two of these were not what moved in the picture:

- **A change behind a clear vessel, on every row.** Thermometer's waiting traced 33 % of the pixels it read again, a
  step: a thermometer stands in a beaker of water, and a change of what lies in a body on another layer than a clear
  vessel's (its column, at every step) was said to be on every row of that vessel (Stage 109: its first reflection may
  meet it). With every pixel of the beaker traced again a step.
- **A plunger that creeps.** In charles' waiting, a body's shape tag changed in 214 of 599 frames: the gas syringe's
  plunger and handle ride its gas as the bath warms it, 1/400 of a pixel a step, and are drawn where the gas is (not
  to a grain, as what lies in a vessel is).

The rest of the rows are drawn values moving by their grain, the picture's own: a sediment's level and its pile
rising (the rows changed are from its foot to its pile's top: the pile's slope crosses them all), a vortex deepening,
a level falling. A change of the rows' kind in columns too (a zone in two dimensions) spares nothing here: what moves
is a level, a sediment or a surface across its vessel, and a pixel's zone is already its own bodies' (and its
refractor's behind it).

## 2. What changed

- **A heap drawn to a 1,024th of a pixel** (`optics_scene.cpp`, its `FORM` w and `MORE` z), as Stage 33 draws a
  vessel's level, vortex, sediment and surface to a grain. Seed's waiting frames on the CPU, 40 in a row: no pixel
  traced again (from 1,510 every other frame). The vessel's own grain, a 64th, was tried first: seed's frames a little
  shorter still (§3), but the study's plays' pictures moved (`make pass-ab BASE=HEAD WHOLE=1 PICTURE=1`: in `nested`
  and `bench`, 653 pixels over 1 on the eye metric, 5 visible, the worst 13.9). At a 1,024th they do not: **the same
  bits in all 228 marks of the 13 plays**, in double and in single precision. So the change moves no picture the
  study holds, and only spares tracing.

- **Each body found as it was by its id and its place among those sharing it** (`optics_scene.cpp`, `before`).
  Thermometer's waiting frames traced every one of their 21,152 listed pixels again at every step of the lab, for
  what lies there (reason 2: the record's content tag was neither the tag now nor the one before). Bodies of one
  thing share its id (the thermometer's five: 2, 3, 27, 28, 29), and the scene found each body's place in the scene
  before by its id alone, the first with it: bodies 3, 27, 28 and 29 took body 2's tag as their own before, and their
  rows changed were reckoned against body 2's. Now the n-th body with an id is the n-th with it before. On the CPU,
  thermometer's waiting frames trace 11,100 pixels again a step (from 21,152), each for rows (§6: the rest). The
  study's plays: the same bits in all 228 marks (none has bodies sharing an id whose contents move).

- **What a clear vessel's reflection meets changed on its own rows** (`optics_scene.cpp`, the signature of what
  stands behind). Since Stage 133 a beam's rows are its reflections' too (`main_r.span`: the rows they crossed in
  bodies), so a change of a body its reflection may meet is on that body's rows, as a body behind it on its rows is;
  Stage 109 took every row. Thermometer's waiting (`test_rekey.cpp`, new): 10,940 beams traced again of 32,898 pixels
  read (33 %) before, 4,590 of 32,766 (14 %) now, O12 at every frame. The study's plays (`make pass-ab`): `nested` and
  `tubes` moved at their last mark (26 and 22 pixels not the same bits, 18 over 1 on the eye metric, none visible, the
  worst 2.9). Against the picture with no beam kept (`chem_tool study pass --unkept`, new), which a kept beam is held
  to (O12), the new is nearer at that mark than the old: nested 18 pixels over 1 (23 before), tubes 637 (647).
- **A syringe's plunger drawn where its scale reads to a 64th of a pixel's move** (`ui_compose.cpp`), as what lies
  in a vessel is drawn to its grain (Stage 33). Charles' waiting: a body's shape tag changes in 17 of 599 frames (214
  before; `test_rekey.cpp`, new), its shape's re-traces a frame 59 to 7 (the study, 40 s). A 64th of a pixel for every
  body's place was tried first and set aside: every play's bits moved, and the bench's at 12 pixels visibly (the worst
  200 at (20, 876); not studied further).

## 3. The gain

Seed's census (governed: a player's frames), turn about, the merged tree with and without the change:

| seed | mean ms | frames over 8.33 | waiting frames: mean, over |
|---|---|---|---|
| the heap as it was (three turns) | 6.9 / 6.9 / 7.1 | 41 / 40 / 41 % | 7.9 to 8.4 ms, 53 to 55 % |
| drawn to a 64th (three turns; not kept) | 5.2 / 5.3 / 5.4 | 12 / 11 / 13 % | 5.2 to 5.3 ms, 4 to 5 % |
| drawn to a 1,024th (two turns; kept) | 5.8 / 5.7 | 16 / 16 % | 6.0 ms, 11 to 12 % |

Thermometer's census, turn about, the bodies found by their id's first (as before) and by their place (the fix):
60 and 48 % of frames over before, 45 and 61 % after. Within the census's own spread between runs (some 15 points
here): no gain shown on the GPU, though the CPU's traces a step are halved. Kept for what it is, an error.

The reflection's rows and the plunger's grain, the census turn about (a temporary switch to the old of both, one
build; a person's window waited out, none overlapped):

| Census | old, turn 1 | new, turn 1 | old, turn 2 | new, turn 2 |
|---|---|---|---|---|
| charles: mean ms, frames over | 8.6, 57 % | 8.1, 53 % | 8.8, 58 % | 8.1, 52 % |
| charles, waiting: mean ms, over | 9.8, 67 % | 9.1, 64 % | 10.1, 71 % | 9.0, 63 % |
| thermometer: mean ms, frames over | 9.4, 53 % | 10.0, 61 % | 9.7, 56 % | 9.7, 55 % |
| thermometer, waiting: mean ms, over | 10.2, 59 % | 11.0, 68 % | 10.6, 63 % | 10.6, 61 % |

Charles' frames are shorter in both turns (0.5 to 0.7 ms; its waiting 0.7 to 1.1). Thermometer's are not, though its
beams traced again on the CPU are less than half: what its waiting frames spend on the GPU is not those (§6).

## 4. Tests

- `test_rekey.cpp`, new: through thermometer's census play to 240 frames of its waiting, each body's content tag
  before is its own as the scene before had it (or the scene stood), and over a thousand comparisons are of bodies
  sharing an id. With the fix undone it fails 548 checks. Some 4 s.
- `test_rekey.cpp`, new: through thermometer's waiting, O12 at every frame and the beams traced again under a fifth
  of the pixels read (33 % with the reflection's every row, 14 % now).
- `test_rekey.cpp`, new: through charles' waiting, a body's shape tag changes in under a tenth of the frames (214 of
  599 with the plunger where its gas is, 17 now).
- `chem_tool study retrace` (not a test): each mark's pixels traced again, by reason and by the reason their record
  gave (a record held and traced all the same: a guard's), the rows changed, and what moved: the drawn values, each
  body's place in the table and its light's tag, its sets' rows.
- `test_listed.cpp`: the study takes any play and mark, and prints the keep reasons and the moved drawn values (§1).

## 5. Records

None moved: every digest, record and session as it was (`make gate`'s goldens). The study's plays (`make pass-ab`):
the same bits but at the last mark of `nested` and `tubes` (§2).

## 6. Open

- **Proposed, for the user's decision: the beams traced again a frame held to a budget** (the governor's, Stage 293).
  What is left of the waiting frames' work is the picture's own: a level, a sediment, a surface moving by its grain,
  each change tracing again every beam whose rays pass its rows (freezing_point 259 sampled pixels a frame, bell_jar
  69, ammine 65), and the corrections those beams take after (some 1,000 a frame sampled). The governor holds the
  rays a pixel spends settling, not these. A budget of beams traced again a frame (and of their corrections), the rest
  read from their kept records one frame or more late, would hold a frame's cost wherever what moves is slow; what it
  costs is the picture: a level that moves shows its move over a few frames, not at once (a 64th of a pixel a change,
  under a frame's worth at 120 fps). Not built: it changes what the player sees, and is the user's call.
- **The next stage's question: corrections at a change of colour.** Thermometer's and dumas' waiting frames are over
  with few beams traced again: thermometer's take the most corrections of every experiment (1,361 sampled a frame,
  the study), dumas' some 1,700 held pixels a frame (§1). What lies in their vessels warms, a pixel's colour key moves,
  its history starts again, and its kept beam's 50 parts are read again, each with its correction's ray: the parts
  pass (4 to 16 ms in their waiting, §1's table). Whether a change of colour that moves no ray can re-colour the
  parts' kept light without their corrections' rays is not studied.
- **Fizz: a colour that deepens, and the beams whose later legs met it.** Its waiting traces 82 sampled pixels a
  frame again, 72 of them with their record held for what they look through: Stage 281's guard, a later leg's body's
  light changed. The flask's light tag changes in 1,706 of 4,001 frames: its solution turns blue as the malachite
  dissolves (its liquid's row, in 1,057 frames, by 0.0125 at most), and with what else the tag hashes (its long-wave
  rows, not tallied). The picture's own change, at the exactness O12 holds. Drawing a solution's rows to a grain
  coarse enough to spare these steps its colour visibly: the user's call, as the budget above is. (The balloon's
  size and scale drawn to a grain were tried: no pixel fewer traced; not kept.)
- Tubes' kept picture stands apart from its picture with no beam kept (`study pass --unkept`): at every mark from the
  fifth, some 600 pixels over 1 on the eye metric and 27 to 34 visible, the worst 38.5 at (1036, 604), before this
  stage as after. O12 (`test_kept.cpp`, Le Chatelier's tubes) holds; what keeps them apart is not known.

## 7. Phases

| Phase | What | State |
|---|---|---|
| 347.1 | The GPU-bound experiments timed pass by pass, at the host's rays and a quarter | done (§1) |
| 347.2 | Why beams are traced again, every experiment on the CPU (`study retrace`); what was not the picture's own changed: the heap's grain, the id match, the reflection's rows, the plunger's grain; zones in two dimensions measured futile | done (§1, §2) |
| 347.3 | The picture held: the same bits, but the reflection's rows at two plays' last mark (none visible, nearer the unkept) | done (§2) |
| 347.4 | The gain: seed's census turn about (§3), charles' and thermometer's; the budget and fizz's colour proposed (§6) | done (§3, §6) |
| 347.5 | The user's look | signed off (2026-12-09) |
