# TDD 440: a settled pixel whose rays moved and whose estimate did not has its history halved, not started again

GAME_SPEC §12.3 (a pixel's history: when it is kept, Stages 33, 77, 377), §19 (the performance budget, R-GPU-5: 120
fps); the roadmap's T-GPU-4. After Stage 434, fizz's waiting was the slowest mark of the census: 9.1 and 10.0 ms a
player's frame, 41 and 57 % of its frames over 8.33 ms; its time the corrections' pass (TDD 431 §3).

## 1. What fizz's waiting spends points on

`chem_tool study retrace` (every 8th pixel), fizz's census play, 40 s of the screen, its waiting's 4,001 frames, with a
temporary census of the sampled pixels that spent points a frame (by their points before, and where on the screen):

| | spenders a frame | points spent | of them, settled (128 to 1,024 points) |
|---|---|---|---|
| fizz, waiting | 429 | 5,469 | 310 |

Where they are: the flask 62 %, the balloon 30 %, the stand's rod 5 %, the rest 3 %.

(A first count put half of them on the wall beside the flask. They were not: a pixel with nothing over it is not
stepped at all (`optics_pixel_host.inc`, `q.cover <= 0`), and keeps what it spent the last frame it was stepped; the
census read that as spent again. The census cleared it, temporarily, and the wall left the list.)

Two of them, followed frame by frame inside the pass (a temporary print):

- **A pixel of the balloon** (1100, 180): its key changes every other frame, its skin's `wall` by a ten-thousandth as
  the balloon fills (`optics_scene.cpp`: its rubber thins as it stretches, and its scale is drawn from its gas, not
  its drawn size). Its estimate moves by 0.008 of what an eye sees; its history is kept, its points halved by that
  (`0.5^moved`, Stage 33), and it reads its fixed estimate again (8 bands) and a batch in some sixteen frames. The
  balloon is no refractor: these are the screen pass's, the GPU's cheapest.
- **A pixel at the flask's foot** (1124, 540), by the heap: its history starts again every eight to ten frames, when
  the heap is drawn anew (it has moved a 64th of a pixel, Stage 431), and comes back to 128 points over the next five,
  its corrections asked afresh. At each start its beam had been traced again and its rays came out apart (`beam_same`
  false), its estimate as it was to 0 or 0.005 of what an eye sees, and its corrections had found some 30 beyond it
  (a rim, whose rays part).

The second is Stage 77's rule (a beam traced again starts its pixel's history again: its rays moved, and what its
corrections found was found along the old ones) and Stage 377's exception to it (not where the rays and the estimate
came out as they were and the corrections had found less than an eye sees). Fizz's rim pixels meet neither: their
rays moved by a hair, and their corrections matter.

Two other rules were tried first, by temporary switches, and did nothing: a drifting settled pixel asking only to its
settled points (fizz's points spent 5,469 to 5,469); Stage 377's estimate condition loosened to "moved under a quarter"
(restarted 27.0 to 22.6 a frame, points spent 1 % fewer: the rims' corrections reach far past an eye's 1).

## 2. The change

`optics_pixel.glsl`, `step_pixel`: a pixel whose rays moved (Stage 77's rule) is not started again where it has
settled (`SETTLED_POINTS`, 128) and its estimate came out within a quarter of what an eye sees of the frame before's.
It is kept as a pixel whose estimate moved is (Stage 33's drift rule), and its points are halved besides: what its
corrections found along its old rays weighs half against the fresh points it then asks, which take it over as they
come. A history started again weighs them nothing; one kept as Stage 377's first form had it weighs them all, for good
(TDD 377 §2: a tube's edge stood visibly apart from the truth).

## 3. What it does

On the CPU, the study (§1's play), fizz's waiting a sampled frame:

| | corrections | started again | points spent |
|---|---|---|---|
| before | 1,346 | 27.0 | 5,469 |
| halved | 990 | 18.7 | 5,108 |

The study's plays (`make pass-ab BASE=HEAD PICTURE=1`: 228 marks of 13 plays, double and single precision): the
corrections fewer in every play that moves (bench 2 %, free 6 %, layers 6 %, thermal 5 %, tubes 6 %, viewer 15 %), the
work 0.990 to 0.995 of the base's. The pictures moved in every play from some mark on; over 1 on the eye metric in
three marks: bench's 8th (3, none visible), tubes' 7th (86, 9 visible, the worst 24.4 at (468, 604)).

Which is nearer the truth (`chem_tool study pass --only tubes --against <base> --truth`, double; optics_truth at each
mark's scene): the halved run's, at every mark where they differ.

| tubes, mark | over 1 | nearer the halved run's / the base's | from the truth: halved, base (visible) |
|---|---|---|---|
| 1 to 4 | 16 to 17 | 12 to 14 / 3 to 4 | 21.5 to 22.1, 30.6 to 31.9 (none) |
| 7 | 86 | 66 / 20 | 100.2 (0), 288.6 (9) |
| 8 | 116 | 76 / 40 | 269.5 (1), 322.2 (3) |
| 9 | 117 | 81 / 36 | 245.2 (2), 297.1 (2) |
| 11 | 42 | 29 / 13 | 80.4 (0), 99.5 (0) |

The visible pixels of the 7th mark are the base's: histories started again, young, their noise in view.

On the GPU: §3.1.

### 3.1 On the GPU

Fizz's census play to 60 s of the screen (`make pass-times BASE=HEAD SECONDS=60`, Stage 429), the branch before the
change against it, turn about, two runs of two turns. Each pass ended and waited for, the governor off, the rays'
budget the host's; its waiting's 6,401 frames, the passes summed (ms a frame, the mark's median):

| | run 1, turn 1 | turn 2 | run 2, turn 1 | turn 2 | correction jobs a frame |
|---|---|---|---|---|---|
| before | 15.86 | 15.07 | 19.28 | 14.90 | 97,405 |
| halved | 21.04 | 13.59 | 13.44 | 13.52 | 85,533 |

In each run one turn of one side ran on a machine busy with something else (its meter pass, the same work in every
build, 0.53 to 0.55 ms against 0.45 to 0.48 in the others; its screen pass with it): run 1's first turn of the
change, run 2's first turn of the base. The other turns: 14.9 to 15.9 ms before, 13.4 to 13.6 with the change, some
1.5 ms (a tenth) shorter; the corrections' pass is where (7.3 ms against 10.5 in its quiet turns), its jobs 12 %
fewer. Opening and acting as they were (2.2 to 2.5 ms, 5.2 to 5.6).

Governed (a player's frames, `GOVERNED=1`, one run of two turns), the waiting's mean: 12.06 and 9.08 ms before, 9.84
and 9.38 with the change; its median frame 12.20 and 7.49, 8.31 and 7.80. The base's two turns 3 ms apart: not told
apart by this run. The governor spends what the passes spare (TDD 377 §4.1): fewer corrections asked a frame, more
rays given to the pixels that ask.

## 4. Tests

- `test_rekey.cpp`, new: through fizz's census play, 320 frames of its waiting, the histories started again are held
  under 125 % of the beams traced again, and O12 holds at every 20th frame. On this Mac: 146 % with the rule off
  (11,009 for 7,548), 108 % with it (8,132 for 7,549).
- Stage 77's ghost (`test_ghost.cpp`), the kept beams' cases (`test_kept.cpp`) and Stage 377's and 431's `rekey:`
  cases as they were.

## 5. Records

The lab is as it was: a pixel's history is the picture's, not the lab's state; every digest, record and session as
before.

## 6. Open

- **The balloon's skin**: its key changes every other frame as it fills, by less than an eye sees; its scale drawn
  from its gas, not its drawn size, so holding its drawn radius (a temporary switch) changed nothing. A balloon drawn
  to a grain (its size and skin together) would spare its estimate's reads; the screen pass's, not measured on the GPU.

## 7. Phases

| Phase | What | State |
|---|---|---|
| 440.1 | What fizz's waiting spends points on (the census, two pixels followed) | done (§1) |
| 440.2 | Three rules by temporary switches; the halved history kept | done (§1, §2) |
| 440.3 | The study's plays against the truth; the test | done (§3, §4) |
| 440.4 | The GPU turn about; the gate; the look | done: signed off by the user, 2026-12-13 |
