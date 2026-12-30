# TDD 1737: what turns is carried too (a pour's tilt, held and righted)

The user, 2026-12-29 (inbox/user_words.md, 08:17:27Z): "the artifact that Artifact used to work on happens on one
uncovered occasion: When pouring and a vessel tilts, the artifact is very jarring. I expect a similar solution to the
solutions for held and moved vessels, panning and zooming. It should be simple enough to cheaply reduce the vast
majority of the artifact while tilting."

The Judge's order (08:20Z): the same carry for a body that turns; the liquid's surface measured carried with the glass
against left to its own turn, the better taken; rounding that neither drifts nor smears, said how; general, no case for a
pour; no change at rest; no more pixels traced a frame. O50's limits on every judged frame of a turning body, none widened.

## What changes

- `optics_compose` (optics_scene.cpp): a body that bends the view and stands turned otherwise than it did, as wide and as
  high upright (`lie[10]`, `lie[11]` the same), is a carry like a straight one: `(body, dx, dy, CARRY_TURNED + sine)`,
  where `sine` is the turn from now back to the scene before and `(dx, dy)` the shift of its rectangle's middle `m`.
  A pixel `p` it bends takes the state of `m + R(p - m) + d`, the pixel it came from. Not carried: a turn of more than 30°
  in one carry (`TURN_CARRIED`, |sine| ≤ 0.5), one past a right angle (cos ≤ 0), a body that changes size.
- The shader (`carried_turned`, read by `carry_at`, `carried_over_another`, `carried_reshaped`): the slot's `w` is
  `CARRY_TURNED` (8) plus the sine, told apart from a reshaped slot (0.5 to 1.5) by `w > CARRY_TURNED - 1`
  (`static_assert`: the two ranges never meet). The first build read a negative sine (righting) as reshaped: the return
  was not carried; that was the sign mend.
- The CPU host carries at its own sample step as before (only where the source lands on a sample pixel), so the GPU is the
  faithful measure of a turned carry; the CPU study's numbers below are the runners'.

## Rounding (it never smears; near the pivot it lags until its turn)

The map is made each frame from the body's lie in the scene before and its lie now (`scene.lies` to `lies`,
`optics_scene.cpp`), and a pixel takes its source pixel's state whole (the nearest, never a blend of four), so carried many
times it never smears. It does not telescope as the straight carry does (that one shifts by its body's two rounded places,
so the shifts add up to the rounded whole): each frame rounds from the pixel's own centre, so where the turn moves a place
under half a pixel a frame, near the pivot, the pixel takes its own state and its picture stays while the body turns. The
lag is at most half a pixel for each frame the pixel has waited, at most seven by `O42`: about 3.5 px, gone at its tile's
turn. (The review's example: 0.4 px a frame over eight frames, 3.2 px.) Mapping from the lie each pixel was traced at would
need a lie per pixel the state does not hold; what lags is counted by O50's lagging pieces in every judged frame, and it is
within the frames held above. What nearest-rounding loses (a pixel taken twice, one left) is traced anew on its tile's
turn, as a straight carry's is.

## The liquid's surface: carried with the glass, against left to its own turn

Measured (CPU, the carried pour, step 6): carried with the glass, pour 6.1 % torn (worst 16.5), jumps 3.9 %; the liquid
moved by the shift alone (its surface left level), pour 6.8 % (worst 31.2), jumps 4.2 %; tilt far 7.5 % (worst 33.3)
against 4.7 % (18.5). With the glass is better: taken.

## The jumps: where they are (Judge, item 1)

The jump share (a pixel whose shown picture changed by visibly more than its truth did) rose with the carry: GPU pour
2.19 recorded, 3.01 main with 1673, 4.35 with 1737. Every changed pixel of the carried pour was classed by where it lies
(an optics ray through it: within 3 px of the liquid's surface, inside the liquid, the glass's side, glass, bare) and by
its tile's age when retraced (CPU, the runners):

| pour | outside | surface ±3 px | liquid | side | glass | bare |
|---|---|---|---|---|---|---|
| changed | 5247 | 3007 | 3224 | 370 | 5541 | 430 |
| jumped | 36 (0.7 %) | 323 (10.7 %) | 224 (6.9 %) | 27 (7.3 %) | 74 (1.3 %) | 4 |

The upright mark the same way: the surface 17.4 %, the liquid 7.6 %, glass 5.9 %. The surface and the liquid hold about
80 % of the jumps. The table is the same whether the liquid turns with the glass or keeps its own level: the turn of the
surface is not the cause, its height is (the liquid draining and the surface moving down the glass as it tilts). Retraced
tiles of 7 to 9 frames' age jump at about twice the rate of those of 2 to 3 (14.7 % against 7.6 %): a second, smaller
cause. The GPU's film of the return's failing frames (1231 to 1235: the bottle still near level, pouring) shows the lagging
pixels in a strip along the draining surface and in the stream at the mouth.

## The cheap try (Judge, item 2: one, not both; stopped)

(b), the surface's own rise: one more slot after a turned carry (`-1, rise, y_now, 32`), the rise worked out from both
lies' room's up and level (the surface's screen height at the body's middle now, against where the glass's map takes it
then); the shader moves a wet pixel (and a dry one in the band the surface left) by it. No more pixels traced.

| jump_share | glass map | + the surface's rise |
|---|---|---|
| GPU pour | 4.5 | 4.29 |
| GPU upright | 6.13 | 6.11 |
| CPU pour | 3.89 | 3.93 |
| CPU upright | 5.81 | 5.87 |

Not clearly lower: dropped, not in the stage (branch `probe-1737-level`). What it teaches of the liquid's surface: moving
the liquid's pixels as a whole by the surface's rise does not take the jumps away; the pixels that jump at the surface are
the ones whose picture changes there (the meniscus, the lines and glass seen through the liquid, the stream), which a
shift of the whole cannot give. A map of the liquid surface's own (its own pixels' source in the liquid as it drains) is
a stage of its own, agreed with the Judge.


## The stream as it narrows (`CARRY_FRESH`)

After the turned carry the frames still over O50's 20 % were the pour's stream: a thin body whose rectangle changes size
every frame as it narrows and falls, so neither the straight carry, the turn nor the reshape (made vessels only) takes
it, and its pixels waited their tiles' turns. A small body that bends the view, of the same form as before, whose
rectangle changed size, with an area of at most `FRESH_MOST_PX` (4096 px), and carried by nothing else, gets one slot
`(body, 0, 0, CARRY_FRESH)` (`CARRY_FRESH` = 2, between the reshape's 0.5 to 1.5 and `CARRY_TURNED - 1`): the shader
traces its pixels afresh that frame (`carry_at` returns z = 2, the history starts again), as it traces a pixel nothing
holds. General: any small body that changes size (the stream, a falling drop, a body clipped at the screen's edge), no
case for a stream. `FRESH_MOST_PX` caps the frame's fresh bodies together, the first come the first taken (the second
review: it capped each body, so two in one frame could trace twice as many); one past it waits its tiles' turns, as before.
What the stream leaves as it narrows is not traced afresh: a fresh slot carries no pixel (`carry_at` passes it by), so a
strip it stood on and stands on no more shows it until its tile's turn, 7 frames at most (O42), as on main. In the measures
it is the ghosts: at most 7 sampled pixels in a frame of the poured marks.

What it touched over the six carry plays (5068 frames, a probe on the lab): 343 frames have a fresh body, 411 slots, about
603 000 rectangle pixels in all, at most 3954 in one slot (carried 129 frames, carried_opaque 33, carried_over 33,
view_moves 0, poured 145, panel_pour 3). The bodies: the stream (pour, upright, held far, upright far); falling drops
(about 2 by 4 px); a body clipped at the screen's top in the near view; a vessel that grows as it is lifted at the start
of the carried plays (frames 41 to 50, 2473 to 3954 px). This breaks the Judge's first order, "no more pixels traced a
frame": up to about 4000 more in a frame, said in the ask.

- (a) The cap crossed: the lifted vessel's rectangle passes 4096 px at frame 51. That frame its lagging pixels rise from
  84 to 222 (with no carry at all: 319 to 345); no frame of the crossing is worse than without the carry. The stream itself
  never passes the cap (at most 3954).
- (b) The stream's noise (poured.json, its pixels in tilt, held and upright far, against the truth, eye metric): in the
  frames it is traced afresh, 4.72 % of its pixels visibly off against 4.96 % without the mend (the righting 5.62 against
  5.89), mean difference 1.45 against 1.52; in the frames it is not, 1.56 % against 2.05 %. A fresh trace is a single ray
  per pixel, as a pixel nothing holds is: no noisier than what it replaces.

| O50 frames over 20 %, CPU | 1737 without the mend | 1737 |
|---|---|---|
| carried upright | 6 | 4 |
| held far | 2 | 1 |
| upright far | 3 | 2 |

## The jumps, against the truth's own steps

The jump share rose again with the stream mend (GPU, carried.json, mean % (worst %), record | main now | 1737): pour 2.19
(14.8) | 2.98 (15.5) | 4.51 (23.9); upright 3.51 (12.3) | 4.20 (11.1) | 7.01 (44.4); all marks 4.20 (20.5) | 4.6 (24.1) |
5.20 (44.4). Main itself is past the record on pour and upright, before 1737. O50 frames over 20 % in the same runs, main |
1737: pour 10 | 0, upright 16 | 4.

Mostly the picture now turns each frame, rather than jumping more at the same motion. A jump is a pixel whose shown colour
stepped visibly more than its truth's did: main's shown picture lags, so it steps less than the truth does; 1737's steps
about as much as the truth. Visible steps in each worst frame's region (CIE76 above 8 as the eye metric's stand-in), main
| 1737 | truth: pour 1084: 304 | 653 | 1245; upright 1263: 433 | 1104 | 1013; upright 1269: 645 | 1250 | 999. The truth
steps as much as 1737 or more, and by the rule's definition its own jump count is 0: 1737 overshoots the truth's step on
part of the pixels where main undershoots it.

The exception: upright frame 1210, 4 of 9 changed pixels jump on 1737 against 1 of 9 on main, and the truth steps only 8
px there. That is the stream's thin tail traced afresh, and it alone makes the 44.4 % worst (without the stream mend that
frame's worst was 12.3 %).

## The user's word on the eight frames of the righting

Eight frames of poured.json's "upright far" stay over 20 % at a person's pace: 516 to 522 and 524, the bottle's
draining liquid lagging there on main too (main equal to 1737 in every count over frames 506 to 545; 518: main 35.4 %,
1737 before the stream mend 35.4 %, final 32.0 %). The user (inbox/user_words.md, 2026-12-29T15:16:28Z, "Yes to both."):
each of the eight is held to main's own share, written in the test; every other frame, tilt far included, to 20 %. On the
CPU at a person's pace tilt far has no frame over; on the GPU one frame reads 21.7 % (frame 386, main 43.6 %), told to the
user.

Those counts are every 2nd pixel's, the test's step here; on CI (LAB_SPARSE=3) it reads every 6th, where the gate on
48da054 found 522 and 523 over (9 of 25, 36.0 %, against the 26.6 % written for 522 and the 20 % for 523). Main reads the
same 9 of 25 on both at that step, with Stage 1742 merged as before it (the study's per-frame probe on each, runs
run_probe-1737-pf-main_120288dfd and run_probe-1737-pf-1737_83b942d78). So the test holds each frame to main's counts at
the step it samples: at every 6th pixel the drain's other frames over 20 % (510, 512, 513, 519 to 521, 524, 525) have no
more than O50's few torn (8), so only 522 and 523 are written. The case took 893 s of its 900 s on CI: "tilt far" and
"upright far" are now a case each (tear.6 and tear.7), no limit raised.

## O50 frames over 20 %, main against 1737

The CPU study at step 6 (the runners), every mark of carried.json and poured.json, frames over 20 % torn of what a move
changed. The near view is twice the scale (the second review found the play's zoom step at 16 times: `"zoom"` applies on
each of a step's frames, and the step had four; now one). The near marks are measured and printed (`make carry-check
CARRIED=data/plays/poured.json`: at twice the scale a near mark's box is under the study's 640 000 pixels), not recorded:
ctest `carry_record_poured` holds the three far marks, as before (the inbox for the user, q1984: recording them needs their
eleven frames marked known wrong, which is the user's word alone; the inbox answered B for this stage, so that 1737 does
not wait: the near marks are measured and printed, not recorded):

| marks | main | 1737 |
|---|---|---|
| carried: pour, upright | 5, 13 | 0, 4 |
| poured: tilt far, held far, upright far | 14, 7, 4 | 0, 1, 2 |
| outside the near marks | 43 | 7 |
| near (twice the scale): tilt, held, upright | 19, 9, 36 | 2, 0, 9 |
| the near marks | 64 | 11 |

(At the 16 times measured before the review: main 3, 19, 48, 1737 0, 3, 16.) The eleven near frames are the turned
glass's draining surface lagging, as the far marks' (0 ghosts, at most 1 hole a frame, the rest lagging), torn of changed
(`build/carry/cc_poured.json` `o50_frames`): tilt near 732 20.41 %, 733 20.95 %; upright near 866 22.5 %, 867 20.93 %,
868 23.91 %, 869 25.77 %, 870 25.71 %, 872 22.66 %, 873 22.46 %, 874 23.18 %, 877 20.57 %. No limit moves: the 20 %
stands. A look at them is owed by 2027-01-15, owner Artifact, whatever becomes of the rendering guard; after it the near
marks get a record and a ctest of their own (`carry_record_poured`'s marks then hold them too).

The seven frames left outside the near marks, torn of changed, main | 1737:

| frame | main | 1737 |
|---|---|---|
| carried upright 1231 | 13/57 (22.8 %) | 13/57 (22.8 %) |
| carried upright 1232 | 15/62 (24.2 %) | 14/62 (22.6 %) |
| carried upright 1233 | 17/63 (27.0 %) | 16/63 (25.4 %) |
| carried upright 1237 | 19/82 (23.2 %) | 18/82 (22.0 %) |
| poured held far 457 | 24/89 (27.0 %) | 22/89 (24.7 %) |
| poured upright far 522 | 9/25 (36 %) | 9/25 (36 %) |
| poured upright far 523 | 9/25 (36 %) | 9/25 (36 %) |

On the GPU (carried.json, four runs on the final code: the record run and three in one go) the same four frames of the
righting each time: 1231 13/57 (22.8 %), 1233 15/59 (25.4 %), 1234 17/65 (26.2 %; 16 in one run), 1235 19/72 (26.4 %;
18 in one run). Main's GPU in those frames: 24.6, 27.1, 27.7, 27.8 %, and 12 more frames of the upright mark over 20 %
(1250 to 1268). All are the draining surface lagging as the glass rights itself, where no carry follows it (above).

## Known wrong until the rendering guard

The seven CPU frames above and the GPU's four, one known-wrong row each (`tools/carry_record.py` KNOWN_WRONG, `native/tests/known_wrongs.json`, owner
Artifact): the share clause alone, at most the share measured (on the GPU the worst of the four runs, no grace), until the
rendering guard (the user, 2026-12-29T15:31:06Z: a fast frame shown where the settling one is far from it). The user's
word on them, and on the rows over another body below (inbox/user_words.md, 2026-12-29T16:48:13Z): "yes to both, and A". A mark may now
hold several rows, one a frame (a row's `mark`, its key otherwise); the self-test holds that a frame past its own most is
failed though within another frame's, and that a CPU row lets nothing be on the GPU.

## The records, made again

Worse than the record on the final code and recorded with the user's approval (the jump rows 15:16:28Z, "Yes to both."; the
rows over another body 16:48:13Z, "yes to both, and A"; record | main now | 1737; the GPU's mean of three runs):

| row | record | main | 1737 |
|---|---|---|---|
| GPU jump_share pour, upright, all | 2.19, 3.51, 4.20 | 3.0, 4.2, 4.6 | 4.4, 7.0, 5.2 |
| GPU over_share pour (over another body) | 13.0 | 17.1 | 14.5 |
| GPU over_share_worst pour | 23.53 | 43.8 | 50.0 (frame 1200) |
| GPU over_jump_share pour, upright, all | 0.92, 2.67, 2.65 | 1.5, 2.6, 2.9 | 1.9, 4.5, 3.7 |
| CPU jump_share pour, upright | 2.33, 3.98 | 3.35, 4.8 | 3.93, 6.66 |
| CPU over_share_worst pour | 27.78 | 43.75 | 43.75 |
| CPU over_jump_share pour, upright, all | 0.97, 2.39, 2.91 | 2.52, 3.5, 3.92 | 2.48, 4.79, 4.31 |

Only those rows were written: every other row of `carried.json` and `carried_gpu.json` is main's record as it was, and
`bench/carry/carried_over.json` holds main's rows unchanged (its note says O50 is held in any move; three GPU records' notes, carried_opaque_gpu, carried_over_gpu and view_moves_gpu, still say a straight move, untouched here). The rows that read worse than their records here (CPU
carried_over's rest_share, rest_over_share, hole_most, clean_most and past_both's over_share_worst and over_jump_share;
CPU across's jump_share_worst, share_worst and hole_most; to_pour's hole_most and share_worst; GPU pour's share_worst and
set_down's jump_share_worst; the small rises of lagging_most, off_most, close's and to_pour's shares) are main's, not
this stage's: `make carry-check` of `carried` and `carried_over` on main 52fac10ad (the runners, run 52632437174) gives
every one of them the same figure as on this branch (run 52632706371), and `make carry-gpu` on main gives set_down's
jump_share_worst 20.0 as here and pour's share_worst 34.8 (O50 failing in 9 frames; here 33.33, none). Each is held by
main's record within its slack (`tools/carry_record.py` SLACK), or is a row the check does not hold. Where the two
differ this stage is the better: the CPU pour torn 5.9 % in the mean against main's 9.0, 15.7 % at the worst against
33.3, O50 failing in no frame of it against 5, and the upright's in 4 frames against 13; main fails its own `carried`
record (pour's share 9.03 against 7.46, over_share_worst 43.75 against 27.78, and seven rows more), this branch passes it.

The GPU records of `carried_over` and `carried_opaque` (`bench/carry/carried_over_gpu.json`, `carried_opaque_gpu.json`,
held by hand, `make carry-gpu`) were run on this branch with the frame's cap (2026-12-29) and not made again.
`carried_opaque_gpu`: ok, torn 0.23 % in the mean. `carried_over_gpu`: one row past its record, past_both's over_jump_share
4.13 against 3.55, and main's own run gives 4.14 (the same play, `make carry-gpu` on main at dc94f1316, Stage 1742): main's, not
this stage's (three runs here 4.13, 4.13, 4.13). Named in the ask, not written: a worse row waits for
the user's word. Every other row of both plays within its record.

The GPU upright's over_share falls from main's 11.3 to 2.2. `bench/carry/poured.json` is new (ctest
`carry_record_poured`: tilt far, held far, upright far).

Frame 1200 (the pour, over another body, GPU): 19 changed pixels there, so one pixel more is 5 %; 50 % against main's
43.8 %. Left as it is (the Judge): the rendering guard is aimed at it.

## kept.1's shared corners (the user's "A")

Stage 1742 left `lab_tests` kept.1 failing on main by 3 of 1 564 800 samples: a pixel's second colour read exactly where its
beam is traced and by ratio where it is held, and Stage 518 lets a shared corner hold what a pixel's own traces again
(`docs/TDD_1742_KEPT_BEAMS_THROUGH_A_POUR.md`). The user (inbox/user_words.md, 2026-12-29T16:48:13Z, asked 16:00): "yes to
both, and A": a sample may differ by up to 0.08 on the eye metric, a number chosen after the results were seen (0.025 the
worst, 8 visible). Only that comparison changes: the estimates are compared bit for bit as before, and O12, the point counts
and every other check of the case are as they were. The metric is read on the colours themselves, as the 0.025 was: the
test's `eye_between` reads a display's 8-bit codes, where one code apart is 0.44 (the Mac's run: one sample, (947, 988), one
code apart there, 0.025 unshown). The case shows the allowance still finds a fault: that sample pushed to 1.01 times 0.08 is
counted, to 0.99 times it is not. On this Mac kept.1 passes (0 of 1 564 800 apart, 225 with other histories); it comes off
main's known failures when main's run passes it.

passes on base: kept: through the play, kept beams are the beams traced afresh (O12), the picture is the picture with none kept, and far fewer rays are followed (Stage 33): the user's "A" only loosens its shared-corner comparison (a colour may differ by 0.08), and adds a fault check of that allowance; a looser comparison passes wherever the exact one did, and on main's runners it passed (fail-first, run/stage-1737-fail-first/859d272de; `land/main_known.json` no longer lists it), so it is held to fail only on a fault past 0.08, which the case shows

## The pass's cost on the GPU

`make pass-cost` (data/plays/cost.json, this Mac, M3 Pro, Forward+), one run each, the pass's frame median (mean), main |
1737: settled 2.52 (2.61) | 2.42 (2.48); carry 3.77 (3.85) | 3.66 (3.77); pour 7.75 (7.35) | 6.66 (6.23); rest 4.24
(4.34) | 4.17 (4.25); stir 3.77 (3.89) | 3.67 (3.72); fast 4.25 (4.69) | 3.94 (4.49); infrared 4.36 (4.64) | 4.05
(4.41); restart 13.72 | 13.92 ms. No mark slower beyond 0.2 ms; the pour's 1.1 ms less is one run's, not claimed.

The shader's budgets are raised by what the stage adds (`tools/shader_budget.json`: code lines 11 073 to 11 100,
functions 502 to 503, the turned carry's `carried_turned`; `tools/pass_budget.json`: the resample pass 111 to 112 functions,
14 362 to 14 579 instructions; the lean beams' and the lean groups' passes 31 instructions and 40 bytes more each, the
carry's check in the shared source they compile).
