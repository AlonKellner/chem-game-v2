# TDD 1759: what turns slowly is not left behind (tear.7)

Flow's Stage 1739 (the let-go ease) starts a righting already moving: its test `tear.7` ("bottle turned back upright")
broke O50 in the first frames of the turn, up to 35.4 % of the pixels a move changed showing an earlier frame (the soft
start, without this stage). The Judge's order (2026-12-30): a stage of its own, after 1753's ask; tear.7 on Flow's quick
start (0405353478) with every frame under 20 %, and on the soft-start probe; O50 and the carried shares no worse in any
play; GPU: the whole play's mean at most 1 % dearer, the dearest of a turn's first frames at most 5 %; a test that fails
without the mend, CPU and GPU by the same rule.

**Parked, then taken up again (2026-12-30).** No variant both mended tear.7 and kept the GPU's limits, so the stage was
parked (the Judge's option c). The user's word the same day (the inbox, 12:47Z): "Yes to A for the let-go: land it with
the two frames marked as known until the mend. And yes, the mend may cost the graphics card 1.4 %." So this stage lands
"own pixel only" (below): a carried pixel is marked slipped only where the state it takes is its own pixel's. The limits
for it, from the Judge with the user's yes: the whole play's mean at most +1.4 %, a turn's first frames at most +5 %.
Stage 1739 (Flow's) holds poured.json's frames 508 and 509 ("upright far") to their own shares as known wrong (owner
Artifact, until this stage). Neither that stage nor its rows are on this branch: whichever lands second takes them out (if
1739 lands first, this stage merges main and drops both rows; if this one does, Flow's 1739 drops them when it merges main).
`LAB_SLIP=0` (`OPTICS_SLIP`) turns the GPU's mark off for a
timing's comparison.

## Why it lagged

A turned carry (Stage 1737) gives each pixel the state of the pixel nearest where its part was, from the pixel's own
centre each frame. Where the turn moves a place less than half a pixel a frame (near the pivot, or anywhere while the
turn is slow), that is the pixel's own state: its picture stays while the body turns, slipping by up to half a pixel a
frame for each frame it waits (O42: up to seven), until its tile's turn. A start that is already moving makes many such
frames at once.

## What changes

- `carry_at` (the shader, `optics_pixel.glsl`; the CPU host includes it) keeps `carry_slip`, the distance from where the
  pixel's part was to the middle of the pixel it takes, where that pixel is its own (0 for any carry but a turned one, and
  for a turned one that takes a neighbour's state: "own pixel only", the variant the user's 1.4 % allows; a neighbour's
  state is a whole pixel's step its turn shows anyway, and marking those too cost some 7 %).
- `carry_slipped(waited)`: `(min(waited, carry_turning − 1) + 1) · carry_slip ≥ CARRY_SLIP_MOST` (a quarter of a pixel),
  `waited` the runs since the state it takes was stepped (the GPU's stamp, `aux.w`; the CPU's `waited_` of the pixel it
  came from), `carry_turning` the scenes in a row its body has turned, this one the first. Such a pixel is marked
  `CARRIED_BEHIND` (−6) by the carry and, at its step, is traced by its own count and stride (`slipped_stride`, below), in
  no other's.
- `carry_turning` (the review, 4d173fdeb's blocker): the GPU's stamp is not renewed on a settled, idle or rested pixel (the
  CPU's `waited_` is), so on the GPU a turn from rest found every own pixel long waited and marked nearly the whole vessel
  in its first frame. A pixel cannot have slipped over more frames than its body turned: before it, it showed where it
  stood. The scene says it: a turned carry's x is the body's index plus the scenes in a row it has turned, in 32nds
  (`TURNING_PARTS`; the scene before's count and one, 31 at most), and `carry_at` reads it. The CPU and the GPU read the
  same.
- In a row (the review of d4cc16e08, its blocker): a still scene says what the last said, its carries copied, and a pause in
  the hand made none, so a turn after a pause went on from the count before it, and on the GPU marked nearly every own pixel
  in its first frame. `OpticsScene::frame` is the screen's picture it was composed for (`Ui::Impl::optics_pictures`, one
  a frame that asks the optics for one, set before each compose, the pictures whose scene stood unmade, the view moving,
  counted too) and `carries_frame` the last that made carries: a body's count goes on only from the picture just before.
  A first count of the lab's frames (`frames_made`) was found by the review of 5326febc4: a replay at 2x, or a 120 Hz
  recording on a 60 Hz screen, runs two frames to a picture, so a steady turn never counted past one; the pictures are
  counted instead (`tear: a scene's frame is the screen's picture ...`). A first mend counted composes, and the gate's
  bit-for-bit case (`compose: the scene composed with every answer kept ...`, Stage 312) found a scene asked twice in one
  frame (a host's under and over, a thread's) counted as two: within a frame a scene composed again is no new one.
  A still scene, a pause or a frame whose scene stood unmade, so ends the row: the next turn counts from one.
- A slipped pixel has a count of its own (the review's unbounded work): the CPU's `slipped_of`, the GPU's ninth pair of
  totals (`AskBuffer` 18 words). `slipped_stride(before)` traces it at once while the frame's slipped ones are fewer than
  `MOVED_A_FRAME` (4096, some 2 ms), past it one in 8 by `colour_turn`, its tile's turn, never the urgent ones' `interleaved_turn`: a pixel slipped one frame and
  moved the next keeps one phase, so it waits no more than 8 (on the interleaved turn, past a bound of 512, O42 found 16). It is in no other count: counted among the urgent,
  it pushed their stride to 8 (O42's wait on the soft start, below, is not from it). `OpticsFrames::slipped()` reports
  the frame's.
- `OpticsFrames::slip(bool)` (on by default; `OpticsFrames::Frame::slip`): off, the corrupted trace the self-test holds.
  The GPU has no switch: it decides by the same `carry_slipped`.

## Measured

Threshold, on Flow's starts (remote, lab_tests "*bottle turned back upright*"):

| start | mend | frames over 20 % | worst |
|---|---|---|---|
| soft (probe-1759-ramp) | none | 3 (512 27.7 %, 513 35.4 %, 514 23.9 %) | 35.4 % |
| soft | half a pixel | 2 | 20.7 % |
| soft | a quarter | 0, but O42: one waited 8 frames | 16.8 % |
| soft | a quarter, uncounted | 0 (every shard passed) | 16.8 % |
| quick (0405353478) | a quarter, uncounted | 0 of 60 judged | under 20 % |

On main's own `poured.json` (local CPU, a quarter, uncounted; on / off), its first frames played faster to start it
moving:

| play | O50 broken | worst |
|---|---|---|
| upright far, as played | 5 / 8 | 30.5 / 34.5 % |
| upright far, first 5 frames at 4× | 1 / 4 | 26.8 / 31.5 % |
| upright far, first 2 at 8× | 3 / 5 | 23.1 / 27.2 % |
| tilt far, as played | 0 / 0 | 5.3 / 10.2 % |
| tilt far, first 4 at 4× | 0 / 0 | 4.1 / 8.3 % |

What remains on main's righting is not the slip: in its first frames the bottle turns by a sine of 1e-5 to 1e-3 a frame
(its lagging pixels moved under 0.25 px, most under 0.03), and about half the lagging pixels lie outside the bottle's
rectangle (the stream, a fresh carry). That is the liquid changing inside the glass and the stream, which no geometric
mend reaches; main holds those frames to its own shares (Stage 1737's records). Frame 508 of the 4× start (26.8 %) is
named here as that lag, out of this stage (the Judge's word).

A turn alone (a beaker of still water turned from rest, no lab) was tried within the half hour the Judge gave it, and
left: composed afresh each frame it holds no lie of the scene before, so nothing is carried (with and without the mend
alike, 4 to 7 of 39 frames broken), and each run takes 16 min on this machine.

## Tests

On the own-pixel variant (40d724de00) the local case reads the righting as the full slip did: O50 broken in 1 of 39
judged frames with the slip against 4 without, 26.8 % at worst against 31.5 % (frame 508). The tilt is untouched: its
pixels that slip take a neighbour's state, which own pixel only no longer marks, so it reads 8.3 % at worst both ways.
Its check was "lower than without", written for the full slip; it is now "none worse", as the case's name says. On Flow's
soft start (probe-1759-ramp, `PROBE_SLIP_OWN`) one pixel waited 8 frames for its step (O42's limit is 7; the start's own, as "tear.7 after the mend" shows): named here, as
the Judge asked; the quick start had none.


- `tear: a bottle turned from rest at once, ... (Stage 1759)` (test_tear.cpp): `poured.json`'s righting ("upright far")
  with its first five frames at four times the frame, rendered with the slip and without (`slip(false)`): fewer frames
  broken with (1 against 4: the self-test, it fails without the mend) and a lower worst; the tilt ("tilt far", first four
  at 4×): O50 holds in every judged frame with the slip, its worst no worse than without (8.3 % both ways). O42 holds on every frame.
  Since 1739's let-go (below, "tear.9 after 1739's let-go"): the slip's own promise, on both marks, none torn with the slip, and the slip's quarter pixel held.
- After the review of d4cc16e08: `tear: a body's turns are counted in a row over the screen's frames one after another ... (Stage
  1759)` (test_next_body.cpp): a beaker turned five frames in a row counts 1 to 5; composed two frames at its last angle
  (to the bit: `0.05f` is not `0.01f · 5`) and turned again it counts 1, then 2; composed again within that frame, still 2,
  and the next frame 3; after a frame whose scene stood unmade, 1 (without the mend: 6, 7 and so on). `tear: past their bound a frame, ... (Stage 1759)` (test_tear.cpp): the righting with
  the slipped ones' bound set to 512 (`OpticsFrames::slipped_a_frame`; the far righting does not reach 4096, at most 3,735 here; the close righting does, 8,630 slipped in a frame, and 14,864 marked at poured's frame 854): over 1024
  slipped in a frame, some waiting by their own count, O42 holds on every frame, and a frames object held to the bound only
  at its check finds O42's slipped clause firing. In play, the count after a pause starts at one (`turned_carries`, each
  judged scene).
- The same case, after the review (016e37a715): each scene's turned carry says one more scene in a row than the scene
  before said (one where it said none; a scene that moved nothing says what the last said), checked in all 40 scenes of
  each mark, up to 31 in a row; the frame's slipped count is at most 4096 (`OpticsFrames::slipped()`). Read: the
  righting as before (1 broken against 4, 26.8 % against 31.5 %), 79,813 slipped over its 40 frames, 3,513 in a frame at
  most; the tilt 8.3 % both ways, 13,894 slipped, 1,646 at most. The tilt half is a check of no harm, not of the slip (its
  name says so now): own pixel only marks none of the pixels that lag there.
- Flow's tear.7 is the binding limit: green on Flow's branch once this lands and is merged there.

## Budgets raised

`make budgets` against main: the shader source's ratchet 11,097 → 11,115 code lines, 503 → 505 functions
(`carry_slipped`, `slipped_stride`), 75 → 77 thread globals (`carry_slip`, `carry_turning`). The passes: RESAMPLE (the
carry) 14,579 → 14,694 instructions (+115: the slip, its own-pixel test and the turning read in `carry_at`), the lean
beams' passes 67,100 → 67,162 and 73,439 → 73,501 (+62: the slipped's count and stride, and their tile's turn; 59 at
first, 62 when the slipped took their tile's turn), every other pass +2 (the new constant and global's declarations),
`written_out` with them (the lean beams' 260,082 → 260,137 and 260,088 → 260,143). Their cost on the GPU is what the timing below measures.

## GPU cost and the variants (parked)

The limits were set before any number. GPU timing: `make pass-cost PLAY=data/plays/poured.json`, windowed, M3 Pro, with
the user's game closed, `LAB_SLIP=1` against `LAB_SLIP=0` in interleaved pairs. "Whole" is the frames-weighted mean of
the six marks; "near" is the three near marks. Each pair's difference is listed, with its range.

| variant | whole, each pair | whole: mean (range) | near: mean (range) |
|---|---|---|---|
| full slip (c661e7a96a) | +8.02 +10.15 +1.51 +8.28 | **+6.99 %** (+1.51..+10.15) | +10.48 % (+3.04..+13.60) |
| own pixel only | +1.39 +1.15 +1.47 +1.51 | **+1.38 %** (+1.15..+1.51) | +2.53 % (+2.32..+3.07) |

The limits are +1 % on the whole and +5 % on a turn's first frames. Under "own pixel only", every pair is over +1 %.

tear.7 (`bottle turned back upright`), O50 in each judged frame, run on the runners by the probe knobs
(`PROBE_SLIP_MOST`, `PROBE_SLIP_STRIDE`, `PROBE_SLIP_OWN` on probe-1759-tip / probe-1759-ramp, 5ace39aca1 / 672c61a6ce):

| variant | quick start (frames over 20 %) | soft start | the local case "turned from rest at once" |
|---|---|---|---|
| full slip (a quarter pixel, stride 1) | 0 | 0 | holds |
| half a pixel | 0 | 2 (20.3 %) | not run |
| stride 2 | 1 (23.9 %) | 1 (27.2 %), O42 waits of 8-13 frames | not run |
| half a pixel and stride 2 | 1 (21.7 %) | 1 (24.3 %), O42 waits up to 18 frames | not run |
| own pixel only | 0 | 0, one O42 wait of 8 frames | fails (tilt worst 0.0829, as without) |

So the full slip is the only one that holds everywhere, and it is about seven times over the whole play's limit.
"Own pixel only" is near the limit, but it does not hold the local case. An optimisation stage could try marking only on
the frames a turn moved, or making a slipped pixel's trace cheaper. Either has to be timed before it is told.

## GPU cost of what lands (own pixel only, 40d724de00)

The limits, set before any number (the Judge, with the user's 1.4 %): the whole play's mean at most +1.4 %, a turn's first
frames (the near marks) at most +5 %. `make pass-times PLAY=data/plays/poured.json WITH=LAB_SLIP=0 PLAIN=1`, the Mac's
GPU, the game closed, turn about; each pair's difference frames-weighted over the six marks ("whole") and the three near
marks ("near"). Three runs, all counted:

| run | whole, each pair | whole: mean | near, each pair | near: mean (most) |
|---|---|---|---|---|
| before the park (the variant on the probe) | +1.39 +1.15 +1.47 +1.51 | +1.38 % | | +2.53 % |
| the tip, 4 turns | +0.18 +0.68 +1.60 +8.20 | +2.66 % | +1.38 +2.53 +3.34 +9.68 | +4.23 % (+9.68) |
| the tip, 6 turns (the deciding run) | +0.47 +0.41 +0.58 +1.98 +1.06 +2.66 | **+1.19 %** | +1.72 +1.77 +1.08 +3.00 +1.97 +2.06 | +1.93 % (+3.00) |

The 4-turn run's fourth pair is the outlier: the slip-off version read low on most marks (held far 8.75 against 9.44 ms),
with no cause seen outside the figures. Its mean was over 1.4, so a 6-turn run decided, by the Judge's rule written before
it ran: its six pairs' mean, none left out, at most +1.4 % (it is +1.19 %), the near marks at most +5 % (+3.00 at most).

## GPU cost after the review's mend (3fe2167d55)

A new version, so a new run by the same rule, six turns, all counted (the limits unchanged: the whole at most +1.4 %, the
near marks at most +5 %). `make pass-times PLAY=data/plays/poured.json WITH=LAB_SLIP=0 PLAIN=1 TURNS=6`, the Mac's GPU,
the game closed:

| | each pair | mean (most) |
|---|---|---|
| whole | +0.81 +0.14 +0.94 +0.08 +0.85 −0.41 | **+0.40 %** |
| near | +0.20 +0.35 +1.16 +0.41 +1.14 +0.16 | **+0.57 %** (+1.16) |

Cheaper than before the mend (+1.19 % and +1.93 %): a scene that turned for only a few frames in a row marks fewer
pixels slipped, and no slipped pixel is traced past the 4,096 of a frame at once. The review asked for a turn's first
frames timed one by one; `pass-times` gives each mark's frames together, so the near marks stand for them, as the limit
was written. What bounds a single frame is the count: at most 4,096 slipped pixels are traced at once (the case reads
3,513 at most on main's righting, 3,499 on Flow's soft start), the rest in turns of eight.

## tear.7 after the mend, and the soft start's wait

On the runners, lab_tests "*bottle turned back upright*" (the probe branches, never landed):

| start | O50 broken with the carry (60 judged) | without | O42 |
|---|---|---|---|
| 1739's present tip (1b2e37ab5c) with 3fe2167d55 (probe-1759-letgo) | 0 | 17 | none: passes |
| Flow's quick start (0405353478) with the mend | 0 | 17 | none: passes |
| Flow's soft start (ramp) with the mend | 0 | 14 | one pixel waited 8 frames (frame 559) |
| Flow's soft start, the slip off (`slip(false)`) | 3 (28.2 % at worst) | 14 | 8 frames at 559 and at 560 |

The soft start's wait is its own: with the slip off it waits as long, in two frames rather than one. Its slipped count
was 3,499 in a frame at most (frames 509–565), so its stride never left 1 (the 4096 bound did not bind). It is named
here, as the Judge asked; the start that ships, 1739's present tip, has none.


## Frame 506 out of poured's worst (the user's, 2026-12-30 21:24Z)

On the merge with 1739, poured's upright far (and so all) has its worst share at 100 %: frame 506, one judged pixel of one
changed, traced 3 frames later with the slip than without and off its truth by more than the eye's least. O50 lets the
frame be (8 changed pixels or fewer); the worst share is the whole mark's, so writing 100 into the record would blind the
row to every later frame. A run now tells such a frame (`few_worst`: its frame, its changed pixels, its share and the worst
of the mark's other frames: `tear: a mark whose worst frame changed few pixels ...`), and carry_record's KNOWN_WRONG row
`upright_far_506` (clause `worst`) takes that frame alone out of the worst: frame 506, at most 1 changed pixel, poured's
upright far and all, every other frame held to 36 %; its self-test fails a second pixel in 506, 100 % in 507, the others'
worst past 36, another play or mark. The row's ledger entry (native/tests/known_wrongs.json, `carry_upright_far_506_worst`)
is written with the user's word: asked with 1739's let-go (19:28, 20:17), answered 2026-12-30 21:24:40Z "Yes to A: take
the let-go's 5.8 %, the one pixel in frame 506 and the close-up frame 854 as they are."

## Frame 854: the close-up's turn from rest (the user's, 2026-12-30 21:24Z; 1739's)

On the merge with 1739, poured's upright close-up fails O50 in one frame, 854: 47.4 % (27 lagging of 57 changed), the same
with the slip off, so the let-go's own. Its cause (a probe on the merge, CPU, step 6; branch `probe-1759-letgo`, never
landed): 854 is the second frame of the bottle's turn from rest (turning 2, its sine 0.0026 a frame, its middle 0.26 px
from where it was). Moved a quarter of a pixel, every pixel of the body slips past CARRY_SLIP_MOST at once: 14,864 marked,
past MOVED_A_FRAME (4,096), so the slipped take the long stride, and the edges, the only pixels whose truth changed, wait
their turns among them: 21 of the 27 lie on one row (y 867, one horizontal edge), showing the picture of two frames back.

A mend was tried (`slip_edge`, on the probe, 0759acbe34, taken back in efcb5c9b35): a slipped pixel marked only where its
picture differs from its neighbour's the way its part slipped. 854 went from 47.4 to 28.1 %, still past 20; tilt close-up's
732 from 22.2 to 24.1 %; poured's over-another share from 9.17 to 9.85 and a new 100 % frame (807) over another body in the
held close-up; two of this stage's own cases failed. Not taken (the Judge, 2026-12-30). The user took 854 as it is
(2026-12-30 21:24:40Z, "Yes to A: take the let-go's 5.8 %, the one pixel in frame 506 and the close-up frame 854 as they
are"): at 47.4 % and no more, in the close-up record written after 1739 and 1759 land. Until: a body slipped all at once
has its edges traced first (on the host, by the picture's own neighbour, not the next sample's six pixels).

## On 1739's final tip (5ea161cefd, 2026-12-31)
Merged with Flow's let-go at its final code (73ea7cd06) and the 506 mark. tear.7's frames 508 and 509 are out of its
known-wrong list (test and ledger) and held to 20 % again: the case passes on a runner every pixel (LAB_SPARSE=1, run
52863273924).

The GPU carry, the Mac's, the game closed: `carried_gpu` holds its record. `carried_over_gpu` fails one figure, past
both's jump share over another body 4.16 against 3.55 recorded; with `LAB_SLIP=0` the same tree reads 4.13, so the slip
does not move it: the record was stale before this stage (1737's owed GPU records), and it is left for that. `poured_gpu`
has no record; the GPU's close-up reads 732 at 28.6 % and 854 at 27.3 % (O50), figures the user has not seen, so none is
written here.

The cost, the same rule (six turns, all counted, limits +1.4 % whole and +5 % near), run twice with the machine's load at
9 to 12 (other sessions' work):

| run | whole, each pair | mean | near, each pair | mean (most) |
|---|---|---|---|---|
| 1 | +13.96 +10.95 −1.16 −0.73 +1.91 +2.09 | **+4.50 %** | +14.36 +12.08 −0.84 −0.62 +2.89 +2.21 | **+5.01 %** (+14.36) |
| 2 | −1.42 −2.31 +0.12 −3.53 +7.22 −12.35 | **−2.04 %** | +1.23 −2.01 +0.81 −2.51 +6.54 −12.44 | **−1.40 %** (+6.54) |

A pair swings by up to 12 % either way under that load, eight times the limit, so neither run decides: run 1 fails it,
run 2 passes it, and the earlier quiet run (above, 3fe2167d55) read +0.40 % and +0.57 %. Since then only 1739's let-go and
the 506 mark came in, neither of which touches the slipped path. A third run waits for a quiet machine (load under 3).

## tear.10's self-test corrupts the trace (2026-12-31)
On 1739's let-go the gate failed tear.10: its self-test (a trace at the screen's bound, O42 holding it to the case's 512)
was no longer fired at. That trace counted the play's own new slips, 913 a frame at most (3,513 before the softer
let-go), under what O42 allows at 512 (1.5 × (512 + (913 − 512) / 8) + 4 tiles of 64 = 1,099). The self-test now corrupts
the trace and not the play: `OpticsFrames::slip_every`, the CPU's alone, counts every carried pixel slipped and traces it
at once, so its count is the carried picture's size (4,755 a frame at most), however softly the body turns. Fired at in
39 of 39 frames. O42 is unchanged.

## The cost on 1739's final tip: the deciding runs (2026-12-31)
Limits unchanged (the user's 1.4 %): the whole play at most +1.4 %, the near marks at most +5 %. `pass-times` on poured,
six turns a run, the tree against `LAB_SLIP=0`, a pair's figure its marks' frame-weighted mean; all ten CPU slots and the
GPU lock held through each run, the load stamped at every turn. Terms set by the Judge before each run was read:

- Runs 1 and 2 (load 9 to 12, no slots held): void for their load (whole +4.50 % and −2.04 %).
- Run 3 (load 5.6 to 6.5): void, its load over the term then set (under 3), one the run's own Godot cannot meet (whole +1.08 %).
- Run 4 (load 5.1 to 6.1): void, its pairs 8.9 points apart against a term of 4 (whole +1.05 %). The Judge then dropped
  the spread term (pairs swing by about 4 on their own, so a close six is luck) and the load's own spread (it measured the
  1-minute average's climb after a quiet start, not a disturbance; a pair's two sides run one after the other), while no
  figure of the next runs had been read.
- Runs 5, 5 again, 6 and 7 count, all 24 pairs (load under 7.0 at every turn):

| run | load | whole, each pair | near, each pair |
|---|---|---|---|
| 5 | 5.55-6.93 | −1.06 −12.37 +1.94 +1.26 +4.34 −0.23 | −1.59 −11.77 +3.16 −0.44 +3.93 +0.39 |
| 5 again | 2.77-4.56 | +0.02 −1.81 +0.07 +1.09 +0.39 +1.08 | +0.19 −1.67 +1.50 +1.71 −0.94 +0.21 |
| 6 | 4.24-5.21 | +0.01 +2.64 −6.83 +5.99 −0.08 +0.37 | +1.32 +2.14 −5.62 +7.76 +0.69 +0.53 |
| 7 | 3.05-4.71 | +0.30 +0.82 +1.53 +0.17 +0.76 +2.53 | +0.97 +1.13 +1.46 +0.97 +0.39 +3.88 |

The mean of the 24: whole **+0.12 %** (standard error 0.72), near **+0.43 %** (0.73): both within their limits.

passes on base: ui: a let-go at the end of a pour to a mark, and one as the bar's wait dies away, keep the let-go's limits (Stage 1739): the case is Stage 1739's and judges its let-go, which main has had since 02:07Z (fae7b8c19); this stage only starts its loop at the let-go's own frame (the review's major), at the same limits, so main's let-go meets it too

## tear.9 after 1739's let-go: the slip's own promise (2026-12-31)

The train (42b83285a) failed on tear.9 alone: with 1739's let-go merged, the far righting at four times the frame broke
O50 in no frame with the slip and none without (12 % at worst both ways), so "fewer broken with the slip" had nothing to
see. The Judge set the course before any run: (a) the close righting ("upright near"), the same checks, run once; if it
too showed nothing, the slip's own promise, which no play has to be lucky for; no third variant.

(a), on a runner at every sample (run 52887581323; the train's LAB_SPARSE=3 was not passed on): the close righting broke O50 in no frame with the slip and none
without (11.9 % and 12.4 % at worst; 13.4 % and 13.8 % on the Mac); 8,630 slipped in a frame at most, past the 4096
bound. The case took 1016 s there, most of it the close box (a close mark's body reaches past the screen's edges: the
box is now held to the screen; unheld, the case crashed).

The same run found O42 firing on its frames: "a pixel has waited 17 (18) frames to be coloured again (the longest stride
is 8)". Counted on both frames of the same run: **18 frames with the slip, longest wait 18; 18 without, longest wait
18** (4× over five frames, on the Mac at LAB_SPARSE=3); at the play's own pace, 5 frames each, longest wait 9 each. The slip does not cause it:
main's, a finding dated 2027-01-05, Artifact's first that day. The lead, read and not run: every `colour_turn` stride is
a power of two on one tile phase, so their turns nest; `interleaved_turn`'s are not, its shear changing with the stride
(1, 2, 3 for 2, 4, 8), so an over-another pixel whose urgent stride changes from frame to frame, or that goes between
interleaved and tile turns, can miss its turn for more than eight frames (Stage 583's).

tear.9 now holds the slip's promise: without the slip, the carried pixels it marks (`carry_slipped`: a quarter pixel or
more behind their part) wait past the frame; with it, none waits in a frame whose slipped count is within the bound.
The CPU counts them whether the slip is on or off (`OpticsFrames::behind`, `behind_waiting`, a study's count: a pixel's
mark holds while it keeps the state its carry gave it, until it is traced; the GPU has no such count). The tears are
checks of no harm, far righting and tilt: with the slip none broken (the Judge's ruling on request 2089: "no worse" would
pass a start that breaks both ways; the tilt had held 0 before), its worst no more than without. The slip's threshold, the
quarter pixel, is held by its own check (`CARRY_SLIP_MOST`, read from the shader, equal to 0.25), since `behind_waiting`
counts by the slip's own mark and cannot see a wrong one. The close righting is left out for its time (1016 s) and for
its O42 wait (main's, above); its readings are above.

The slip's visible gain, fewer torn frames, is held nowhere on the CPU since the let-go: both ways tear 0 frames at the
4x start. Stage 1765's close-up record holds it (3 frames against 15, as the Judge's ruling gives them), and 1765 follows
at once, from this stage's landed tip.
