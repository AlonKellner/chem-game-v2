# Stage 649: the GPU's `close` carry, and the stripe at a coloured liquid's surface

Since Stage 557, main's GPU carry records `carried_gpu` and `carried_over_gpu` have failed: the carried play's `close`
mark (the dichromate bottle taken up and carried, seen 1.25 times closer) fails O50 in two frames. Stage 612 (TDD 612
§5) found the failing frames are the first of the take-up, lagging on the GPU alone. The inbox gave this mark to this
lane (request 73). This stage finds the cause: it is not the carry. It is a ray limit of the game's picture (Stage 465),
which draws the liquid's surface as a bright yellow stripe that the truth does not have. In a rise of a pixel a frame,
the measure reads that stripe as the frame before.

GAME_SPEC §12.3 "What moves is shown where it is", §18 `O50` and `O4`; R-SMOOTH-1, R-GPU-5.

| Phase | What | Status |
|---|---|---|
| 649.1 | Does the GPU drop the carry in `close`? | No: every frame of the mark carries (§1) |
| 649.2 | Where the GPU's extra lagging pixels are | The liquid's surface, the foot, the shoulders: a body's level edges (§2) |
| 649.3 | What the GPU shows there | A 3 to 4 row saturated yellow stripe, at rest too; the truth: a yellow row and a pink one (§3) |
| 649.4 | Fast math, the GPU's uploads | Ruled out (§4) |
| 649.5 | The cause: the ray limit `LAB_TRACE_TURNS=0` | Found, by O4's print and runs with each limit (§5) |
| 649.6 | Question 89: A, B or C | C, time-boxed; B withdrawn (§6) |
| 649.7 | Question 90: what the stage does with the cause | Asked |

## 1. The carry is taken

`make carry-gpu` on main (8e1ac1688): `close` worst 30.67 % at frame 764 (11.98 recorded), O50 fails in frames 764
(23 lagging of 75 changed) and 766 (39 of 169). The host's uploads printed: in every frame of the mark the scene names
the bottle's carry and the GPU applies it (`carry_due`). The CPU's frames of the same play (`study carry --marks close
--step 6`, on the runners) have the same scenes and changed counts and a worst of 11.8 % (frame 766). Their lagging
differs most in the first frames (764: 5 against the GPU's 23; 765: 5 against 13; 766: 20 against 39). Those are the
take-up's first frames: the bottle rises from rest, a pixel a frame or less.

## 2. Where

Each lagging sample's place, CPU and GPU, frame by frame (a dump since taken out). In frame 764, 18 of the GPU's 23
lagging samples lie in one row of samples: rows 693 to 698, the liquid's surface. The rest of the GPU's own are rows
of level edges as the bottle rises (the foot, 759 to 764; the shoulders and stopper, 573 to 590). The CPU's lagging
samples are few and elsewhere.

## 3. What the GPU shows

The surface's column at x 1110, frame 764, top down, display RGB:

| Row | GPU | CPU frames |
|---|---|---|
| 694 | 212, 212, 165 | 220, 170, 131 |
| 695 | 221, 212, 102 | 223, 154, 134 |
| 696 | 230, 205, 35 | 225, 127, 109 |
| 697 | 238, 195, 6 | 229, 97, 48 |
| 698 | 235, 151, 0 | 222, 76, 35 |
| 699 | 220, 72, 30 (the liquid) | 223, 68, 29 |

The truth's own shot of the mark (`study carry --shots`) has one yellow row (229, 184, 87) and one pink one (227, 141,
126) over the liquid, as the CPU's frames. The GPU's stripe is in every frame of the mark and at rest after it (frames
100 to 119: 226, 206, 53; 234, 199, 53; 243, 173, 0). It moves with the bottle. A rise of one pixel puts the stripe's
rows where the truth was yellow the frame before, so the measure finds them nearer the frame before: lagging. Without
the surface's row, frame 764 is 5 lagging of 57, about 9 %.

## 4. Ruled out

- **Metal's fast math**: Godot's Vulkan driver (MoltenVK) with `MVK_CONFIG_FAST_MATH_ENABLED=0` draws the same frames
  bit for bit as the Metal driver.
- **The shapes' uploads**: the scene's `shapes_revision` moves with any change of a shape, and the GPU takes the
  shapes at every revision; the stripe is there at rest, long after any upload.
- **A measure that counts only stale pixels** (question 89's B): the stripe is 3 to 4 rows thick, so after a one-pixel
  rise its inner rows show the same yellow as the frame before. They would still count.

## 5. The cause: a ray that may not turn back

O4's comparison (`cg_ui_optics_compare`, `LAB_O4_PRINT=1`) on the GPU's own frame at rest prints, for each pixel off
the truth, the truth and the pixel's frames on the CPU in double and single precision. At (874, 512), linear RGB:

| | |
|---|---|
| the GPU's picture | 0.905, 0.423, 0.000 |
| the truth | 0.723, 0.072, 0.019 |
| the CPU's frames, double | 0.717, 0.072, 0.018 |
| the CPU's frames, single (the source as the GPU runs it) | 0.710, 0.068, 0.013 |

The source agrees with the truth; the GPU does not. The GPU alone runs the game's ray limits (Stage 465, the user's
choice of 2026-12-14: `LAB_LEGS=2`, `LAB_NODES=1`, `LAB_TRACE_TURNS=0`, `LAB_TRACE_MOST=4`, `LAB_ONE_WAY=0`); the CPU's
frames and the truth are the full picture. `make screenshots` (O4) always takes `FULL_LIMITS`, which is why O4 never
saw the stripe; `make carry-gpu` takes the game's limits and holds them to the full truth.

`make carry-gpu`, the `close` mark:

| Limits | Worst | Frame | O50 | The surface, x 1110 |
|---|---|---|---|---|
| the game's | 30.7 % | 764 | fails in 2 frames | the stripe |
| none (`FULL=1`) | 16.0 % | 766 | holds | yellow, then pink, as the truth |
| none but `LAB_TRACE_TURNS=0` | 30.7 % | 764 | fails | the stripe, two rows (239, 184, 0; 236, 152, 0) |
| none but `LAB_TRACE_MOST=4` | 16.6 % | 766 | holds | a paler yellow band |

With no limits the GPU's `close` is the CPU's: a mean lagging of 36.4 samples a frame against 37.4. Of the other marks,
only `pour` and `upright` fail, the turned marks the record lets be.

So the stripe is `LAB_TRACE_TURNS=0`. Seen from a little below, the liquid's surface turns the rays under it back
whole (total internal reflection). A ray turned back goes down through the liquid again and comes out the liquid's
orange, and its edge pink. With no turn allowed, the trace stops at the first one and the ray "goes on as it is"
(`optics_pixel.glsl`, both `turned > TRACE_TURNS` breaks): it keeps only the short path it has crossed, so it comes
out the colour of a thin layer of dichromate, a strong yellow. In a pale liquid that is not seen; in dichromate it is
a stripe.

## 6. The inbox's choices

Question 89 (before the cause was known): A, record the GPU's numbers as they are; B, a measure that counts only
stale pixels; C, find why the GPU draws the surface otherwise. Answered C, time-boxed to about 3 to 4 hours as 612
was, with A the fall-back. B was withdrawn (§4).

The study's code (the per-frame lines, each kind's places, the GPU's frames as pictures, O4 at a frame) is in the
branch's history before `Stage 649: the study's debugging taken out`.
