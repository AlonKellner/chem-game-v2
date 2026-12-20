# Stage 583: a vessel moved in front of another

The user, 2026-12-18, at Stage 578's look: "It looks much better! Now the only left artifacts are when a vessel moves in
front of another vessel, then we have the same artifact on their overlapping sections."

GAME_SPEC §12.3 "What moves is shown where it is" (over another), §18 `O42`, `O50`; R-SMOOTH-1.

| Phase | What | Status |
|---|---|---|
| 583.1 | The measure counts what a move changes over another body apart; the rest after a move; a play before two others | Done (§2) |
| 583.2 | The cause on the overlap | Done (§1) |
| 583.3 | A picture composed over what stands behind: built on both hosts, measured, rejected | Done (§3) |
| 583.4 | The retrace budget measured: what more traces a frame would buy | Done (§4) |
| 583.5 | The pixels whose carried picture changed take turns of their own | Done (§5) |
| 583.6 | Records, gates | Done (§6) |
| 583.7 | Interleaved turns and the fill (the user's, 2026-12-19) | Done (§5) |
| 583.8 | The user's look | Passed 2026-12-19: "it looks much better"; of the four, interleaved and filled (as it is) and every carried pixel over another filled lead, tiles and interleaved alone better than before |
| 583.9 | The measure made to agree with the look: what jumps (§5a) | Done |
| 583.10 | Main merged (Stage 557's rise, 580's governor): the four records made again on the merge | Done (§6) |
| 583.11 | Sign-off | Signed by the inbox on the user's behalf, 2026-12-19 (request 4), on the user's look |
| 583.12 | The train failed (2026-12-20 01:39, ctest `carry_record`): the fill reached free moves; it is held to pixels over another body, and a record O50 fails is written by no approval (§6a) | Done |
| 583.13 | O50 over another body: the torn share held to the record there, not to 20 % (§6a) | The user's, 2026-12-20: "Proceed with your recommendation"; Done |
| 583.14 | Main's GPU record after Stage 557 | Stage 612 (claimed) |

## 1. The cause

Stage 578 carries a moving vessel's pixels with it: each pixel the vessel bends takes the state of the pixel it came from,
and is traced again on its tile's turn (2 by 32 pixels, up to eight frames apart: `moved_stride`). A pixel's state is one
estimate of all it shows. Over the bare wall that is nearly all the vessel's own: its glass, its liquid, its print, with the
wall's faint lines through it. Over another vessel the estimate holds the other vessel too, seen through the moving one:
its outline, its liquid, its print. The carry takes all of it along, so until a tile's turn the vessel behind is dragged
with the one in front, by strips: the artifact the user saw.

So the carry is right for what moves and wrong for what stands; over another body each pixel holds both.

## 2. The measure

`lab::Tear` (Stage 578) gains, per frame:

- **over another body**: of the pixels a move changed, those whose rays pass a moved body and one that stood
  (`TearFrame::over`, `over_changed`, `over_torn`, `over_off`); the mark's line "over another body: N frames: torn x % of
  what a move changed there", and the record's `over_frames`, `over_share`, `over_share_worst` (ratcheted:
  `tools/carry_record.py`, a tenth and half a point of slack; a key a recorded row lacks is skipped).
- **at rest**: frames twelve and more after a move's last (`TearMarks::REST`): what still shows an earlier picture there is
  not a move's tear but the pass's standing difference from the truth (the GPU's ray limits). The record's `rest_frames`,
  `rest_share`, `rest_over_share`, not held.
- `LAB_TEAR_FRAMES=1` (`cg_ui_tear`): a line for each frame judged, for a study.

A play, `data/plays/carried_over.json`: three bottles on the bench (cobalt chloride, chromate, dichromate) seen 2.4 times
closer; the dichromate's picked up and carried in front of the other two and held still ("over another"), then carried
past both ("past both").

Main (Stage 578) by it:

| | CPU's frames | GPU |
|---|---|---|
| all that moves changed, torn | 4.7 % (worst 10.8) | 5.7 % (14.1) |
| over another body, torn | 6.6 % (17.4) | 7.9 % (23.1) |
| over another body, without the carry | | 20.1 % |
| at rest, over another body | 0.0 % | 1.7 % |
| clean after a move | 2 frames | 17 frames |
| over another, with no turns at all (`--turns 0`) | 1.9 % (7.7) | |

## 3. Composed over what stands behind: rejected

The idea: a pixel over another body shows the carried vessel's picture *composed over* what stood behind, the one moving
with the vessel and the other staying. Each body's pixels were split in two plates (the vessel's own light and what shows
through it) and the carry took the first, the second left where it was.

Built on the CPU's frames and the GPU, then measured (over another body, torn):

| | CPU | GPU |
|---|---|---|
| main | 6.6 % | 7.9 % |
| composed everywhere | 9.3 % | 10.2 % |
| glass alone composed | 7.9 % | |
| the shown picture alone (the state untouched) | 7.9 % | |
| only where both are bodies | 8.0 % | |

Worse in every form. A pixel dump showed why: a vessel seen through another is not the vessel seen directly. Only the
nearest body bends the view (`Path.refractor`), so the one behind loses its dark edges and its own lens; a liquid is a lens
and moves what is behind by many pixels; even plain glass shifts the far wall. What a pixel showed before the move is
therefore not what will show through the moving vessel at its place. Retracing the overlap's pixels and comparing:
their estimates were 0.112 off the truth without composition (46 % visibly), 0.144 with it (55 %). The patch is kept
outside the tree; nothing of it is in the stage.

**Left where it was, where the glass is weak** (the user's question at the look, 2026-12-19: a reset with no bending,
where the carried vessel bends little). Where the carried body is clear glass alone (no liquid, solid, haze or glow; its
walls crossed straight, at most 2.5 reference thicknesses) and covered the pixel the frame before too, the pixel was left
as it was (what shows through the glass is where it was) and only the rest carried. On the GPU, over another body: 5.8 %
as without it, where it was asked only over another body; 6.0 % (worst 15.7) and all that moves changed 4.8 % to 5.6 %
where it was asked over the wall too. The bottle carried is full: almost none of it is clear glass, and a filled cylinder
is a strong lens; what clear glass there is (its shoulder and neck) carries glints, which then lag. Not built (the patch
is kept outside the tree).

**The kept beams carried** (a carried vessel's rays are the same in its own frame, and colouring from a kept beam costs
some 60 ns against a retrace's 450). Over the wall it would hold; over another body it cannot: a beam's record holds the
bodies its later branches met next (`bat`, `nhas`, `nat`: the vessel behind), which are not where they were relative to
the carried one. So in the overlap the picture is the two vessels' together, and only new rays find it.

## 4. The retrace budget

The overlap's pixels are traced again on their tile's turn, by the count of all whose rays moved. In this play that count
is 35,000 to 37,000 a frame, and those over another body 8,000 to 24,000 of them (most of the bottle, when it stands in
front of another): far past `MOVED_A_FRAME` (4,096), so every stride is eight. A pixel retraced costs some 0.45 µs.

The GPU with more traced a frame (`LAB_MOVED_A_FRAME`, a study's knob), over another body torn, the frame's ms (median and
mean of "over another"; mean of "past both"), one run each:

| a frame's budget | torn (worst) | median | mean | mean, past both |
|---|---|---|---|---|
| 4,096 (as it is) | 7.9 % (23.1) | 5.03 | 6.71 | 6.86 |
| 8,192 | 7.9 % | 4.96 | 6.58 | 7.01 |
| 16,384 | 7.1 % | 4.71 | 6.02 | 5.75 |
| 32,768 | 5.0 % (15.4) | 8.10 | 8.47 | 8.83 |

8,192 is the same: the strides only shorten past four budgets' worth. 32,768 takes the overlap's tear to two thirds at
some 2 ms a frame. Above the floor at rest the overlap's tear falls with what is traced: some 4,400 a frame, 5.4 points;
17,500, 1.7.

## 5. Turns of their own

A pixel whose rays moved and that looks through a carried vessel and another body that bends the view and stood
(`carried_over_another`) takes its tile's turn among its own, by their count (`urgent_stride`: as `moved_stride` but each
frame's share of them `MOVED_A_FRAME`; the GPU's totals' last pair and the count kept of them in the exposure's pass; the
CPU's frames `Frame::urgent`, `urgent_kept`). They are fewer than all that moved, so their strides are shorter; a frame traces
some `MOVED_A_FRAME` more of them (an eighth of them where they are past four budgets' worth, as the others).

First every such pixel: over another body 7.9 % to 6.9 % on the GPU (worst 23.1 to 15.8), 6.6 % to 5.9 % on the CPU's
frames. Too many are in the class (most of the bottle stands in front of another), so their strides stay long.

Then only those whose **carried picture is not the one that stood there**: the carry marks a pixel whose picture
from where it came differs from what its place showed the frame before by more than 6 of 255 in a channel
(`seen_apart`, `CARRIED_APART` in the key's last part; the GPU compares the shown pictures the anchor holds, the CPU's
frames the states' estimates, `seen_plain`). There an edge crossed the pixel: the carried vessel's own (the carry is right,
and a retrace changes little) or one of what shows through it (the carry dragged it). Where the two pictures are one,
neither's edge is near, and the pixel is as right as it was.

| over another body, torn (worst) | CPU's frames | GPU |
|---|---|---|
| Stage 578 | 6.6 % (17.4) | 7.9 % (23.1) |
| every such pixel | 5.9 % (18.1) | 6.9 % (15.8) |
| **those whose picture changed** | **5.1 % (17.6)** | **5.8 % (15.4)** |
| all that moves changed | 4.7 % to 4.1 % | 5.7 % to 4.8 % |

On the GPU the class is at most some 9,900 pixels a frame (kept count), against 8,000 to 24,000 before.

**The frame's cost.** `make pass-cost PLAY=data/plays/carried_over.json`, three turns about with `LAB_URGENT_TURNS=0`,
a frame's mean: over another 6.94, 7.28, 5.99 ms (6.74) against 5.74, 6.80, 6.33 (6.29); past both 7.43, 7.25, 5.71 (6.80)
against 5.04, 6.95, 6.97 (6.32). Some 0.45 ms a frame while a vessel moves in front of another, within the runs' spread
(their frames come in two modes, Stage 449): the retraces the class adds, at most `MOVED_A_FRAME` of them at 0.45 µs. A
frame with no carry over another pays nothing (the class is empty, its test one key's compare).

**Interleaved, and filled from a neighbour** (the user, 2026-12-19: "pixelated is preferable over fragmented"). The
class's turns are taken pixel by pixel on a lattice (`interleaved_turn`: one pixel in the stride at each frame, the cells'
x plus 1, 2 or 3 times their y), not by 2 by 32 tiles, so a pixel that waits has one traced this frame within two pixels;
and after the frame's tracing each that waits takes the estimate and picture of the nearest one traced this frame that
looks through the same bodies (its key's content part the same): the fill (the GPU's resample pass's mode 4, the CPU's
frames `fill`). The GPU traces what the lean pass leaves in packed lists, so scattered turns cost what tiles did.

| over another body, torn (worst) | GPU | CPU's frames |
|---|---|---|
| tiles (§5 above) | 5.8 % (15.4) | 5.0 % (17.6) |
| interleaved, no fill | 5.7 % (15.4) | |
| interleaved and filled | 5.5 % (16.9) | 5.0 % (13.1) |
| every carried pixel over another in the class, interleaved and filled (`LAB_URGENT_ALL=1`) | 5.9 % (17.4) | |

The count does not move: a pixel filled from a neighbour two pixels away shows another place's picture, and is off by
as much as one that waits. What moves is how it looks: in tiles the overlap is cut into vertical strips of the vessel's
earlier places; interleaved, a fine dither of them; filled, blocks of a pixel or two, each of now, the overlap's colours
even, its edges and the print stepped (with every carried pixel in the class, the print's lines dotted). Pictures of the
middle of a move, the three side by side: `build/over_gpu/zoom-over-a.png`, `zoom-past-a.png`, `zoom2-*.png`
(`LAB_SHOTS=... make pass-cost PLAY=data/plays/carried_over.json`). The frame's mean as before (over another 7.02 ms, past
both 6.65, with every carried pixel in the class).

Held to the GPU's record (written for the tiles), the fill's worst frames are worse: over another, the worst frame's
torn share 9.5 % to 13.0 %; the most holes in a frame 13 to 22 (past both). In the first play (`carried.json`, GPU) the
mean is as it was (all moves 5.6 % to 5.5 %, over another 6.4 % either way) and one mark's worst frame is worse: carried
before another, 9.8 % to 13.4 %. Both plays recorded again after the user's look (APPROVED, §6), the CPU's records too. Made again on main's merge (Stage
557: a vessel taken up comes nearer over 0.15 s): on the GPU, over another body, the second play 5.3 % torn (14.2 % at the
worst), 2.7 % jumping; the first play's all moves 5.5 % torn, 3.4 % jumping; on the CPU 4.9 % and 4.3 % over another.

`LAB_URGENT_TURNS` (the GPU): 0, the class among the others whose rays moved; 1, in tiles; 2, interleaved (as it is).
`LAB_URGENT_FILL=0`: no fill. `LAB_URGENT_ALL=1`: every carried pixel over another in the class.

## 5a. What the look saw and the count did not: jumps

The user, at the look (2026-12-19): "it looks much better ... Something about your metric must be incorrect." The torn
count is of each frame alone: how many places show an earlier frame. Two pictures with as many such places look unlike:
strips of earlier frames side by side, each tile catching up on a frame of its own, flicker as the vessel moves; blocks of
a pixel or two of now change with the truth at every frame.

- **At the eye's scale** (each place judged over a square of three pixels, the light's mean, its truth at all nine):
  measured and dropped. Over another, tiles 5.2 % and the fill 5.3 %: what the fill shows is of now and still off by its
  neighbour's offset, as much as a strip of a frame before. (A picture of now in blocks of three pixels: off at 60 places
  pixel by pixel, 18 at the eye's scale; the patch is kept outside the tree.)
- **Jumps** (`TearFrame::jumps`, `over_jumps`): of the places a move changed, those whose shown picture changed since the
  frame before by visibly more (`EYE_VISIBLE`) than their truth did. A tile that waits and then catches up jumps; a
  picture that follows the truth, even a pixel aside, does not. The mark's line "jumps", the record's `jump_share`,
  `jump_share_worst`, `over_jump_share` (ratcheted, a tenth and half a point).

On the GPU (`carried_over.json`), of what a move changed over another body, a frame:

| | jumps | torn |
|---|---|---|
| Stage 578 (the class off: `LAB_URGENT_TURNS=0`) | 6.7 % | 7.9 % |
| tiles (option 2 at the look) | 3.8 % | 5.8 % |
| every carried pixel over another, filled (option 4) | 4.2 % | 5.8 % |
| interleaved and filled (option 1, as it is) | **2.7 %** | 5.5 % |

So jumps order them as the look did, but for option 4, which the user ranked with option 1 and which jumps put behind
tiles; the user found the two "very small" apart, and option 1 is kept (the print stays whole). In all that moves: 4.8 %
(Stage 578), 3.5 % (tiles), 2.7 % (as it is).

## 6. Tests, gates, records

- `native/tests/game/test_tear.cpp`: the truth shown jumps nowhere; a picture two moves behind and the truth turn about
  jumps; the over-another counts, the rest rows and the jumps' keys (lines and record); `O42` with the class's
  clause (`check_O42(..., urgent_before)`: those of the class traced again within their room).
- ctest `carry_record_over` (the long tier): the new play on the pass's own frames against `bench/carry/carried_over.json`;
  `bench/carry/carried_over_gpu.json` its GPU's rows (`make carry-gpu CARRIED=data/plays/carried_over.json`).
- `bench/carry/carried.json` and `carried_gpu.json` written again under the rule, every row within the ratchet's slack
  (before another on the GPU 4.10 % to 3.99 %; the turned marks as they were), with the new keys.
- `tools/shader_budget.json`: 45 lines, 4 functions (`carried_over_another`, `urgent_stride`, `seen_apart`, `seen_plain`).
  `tools/pass_budget.json`: the lean passes 296 instructions more (66,370 to 66,666; 60,308 to 60,604), the resample pass
  59 (12,516 to 12,575), the exposure's 14 (326 to 340).
- `make gate` (no Godot) on the merge with main: 1,703 entries, all but the two budgets above, written since.

## 7. Open

- **The measure of how a move looks.** Jumps order the variants as the look did but for one (every carried pixel over
  another filled: put behind tiles, ranked with the kept one by the user). What the eye reads as broken is likely the
  seams between pieces of unlike age (long straight edges the truth has not); a measure of those is not built. Jumps are
  recorded and ratcheted, not held by `O50`.

- **The retrace budget.** The overlap's tear is set by how many pixels a frame traces again (§4). A budget governed by the
  frame's time (as the rays' budget is, Stage 293), or a retrace at half the resolution while a body moves, would take more
  where the frame has room.
- **After a move on the GPU** some 3 % of what it changed over another body stays off the truth (17 frames to "clean"):
  the GPU's standing difference under its ray limits, at rest (§2), not a move's.
- **What is seen through a moving vessel** could be found again from where its rays land (a lens-aware composition),
  were a pixel's landings kept by the body they pass: §3 shows that without them composition is worse than none.
- Knobs for studies: `LAB_MOVED_A_FRAME` (the GPU's budget of retraces a frame), `LAB_URGENT_TURNS`, `LAB_TEAR_FRAMES`.

## 6a. The train's failure (2026-12-20)

The train with Stages 579, 572 and 585 failed on ctest `carry_record`: in one frame of the set-down, 25.6 % of the 39
sampled pixels a move changed showed an earlier frame (O50 allows 20 %). The fill was meant for pixels over another body
(§12.3), but the mark it reads (`CARRIED_APART`) was set on every carried pixel whose picture changed, free moves too.
The mark now needs `carry_over` as well (both hosts). On the CPU O50 then holds in every straight move, and every row is
within main's record. The records had been written with `APPROVED=1`, which let the run through: `tools/carry_record.py`
now writes no run O50 does not hold in, approved or not (its self-test holds it).

Limited so, the fill no longer lowers what jumps in free moves (CPU, all moves 3.9 % to 4.6 %; the set-down 6.4 % to 8.3 %).

On the GPU, over another body (`carried_over.json`'s first mark), the fill still breaks O50's 20 % in 2 of 113 frames:
31.7 % lagging, no ghost, no hole. A filled pixel shows a neighbour 1 or 2 pixels away, and on a moving edge the measure
reads that as an earlier frame. Asked of the user (through the inbox, 2026-12-20): A, keep the fill and hold the torn
share over another body to the play's record rather than to 20 %, ghosts and holes hard over all of it; B, drop the fill;
C, a measure that tolerates a shift of a pixel or two (the truth traced at every neighbour: several times the study). The
user, 2026-12-20 10:13 UTC: "Proceed with your recommendation" (A; their typed answer in the inbox session, transcript
entry 6220af61-36a4-4f44-8f57-1891612b6e9a, read by this stage). `lab::check_O50` holds the share to 20 % of what a move
changed over no other body; over another, `over_share` and `over_share_worst` are the record's, ratcheted (their
`SLACK`). Its test: `O50 holds the torn share to its limit apart from what is over another body ...`.

Main's own GPU record (`bench/carry/carried_gpu.json`) is Stage 578's, from before Stage 557. With this stage's class and
fill off, the close carry fails O50 on the GPU in 2 frames (30.7 %): 557's (a picture that changes size is not carried).
It is restored to main's here and left to Stage 612, a fix-forward for main.

