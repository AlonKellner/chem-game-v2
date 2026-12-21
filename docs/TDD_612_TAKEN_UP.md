# Stage 612: a vessel taken up, on the GPU (findings only)

Found by Stage 583 (TDD 583 §6a, 583.13): since Stage 557, main's GPU carry record fails. The carried play's `close`
carry (seen 2.4 times closer) fails O50 in 2 frames, and `carried_over`'s `past_both` is over its record. The cause was
taken to be Stage 557's: a vessel taken up eases nearer over 0.15 s (`DEPTH_LIE`). Its picture changes size and depth at
every pixel, so Stage 578's carry does not take it.

The inbox (question 24): A2, time-boxed to about four hours. The easing pixels take the over-another turns; the take-up
is a mark of the carried play, held to O50 on the CPU and the GPU; main's GPU carry record is made again if `close`
passes. Else B: findings here, the code taken out, and stop. Not C: Stage 557's easing is approved behaviour. O50's
limits stay as they are.

GAME_SPEC §12.3 "What moves is shown where it is", §18 `O50`; R-SMOOTH-1.

| Phase | What | Status |
|---|---|---|
| 612.1 | The cause: what tears as a vessel is taken up | Done (§1) |
| 612.2 | The carry scaled with a vessel that grows | Built, measured: changes nothing; taken out |
| 612.3 | An easing body's pixels take the over-another turns; the take-up a mark | Built: CPU better, O50 still fails (§2) |
| 612.4 | Main merged (Stages 589 to 631) | Done |
| 612.5 | An easing body's rim stepped at once | Built: the CPU's take-up holds O50; the GPU's does not (§3) |
| 612.6 | An easing body's waiting pixels take the fill (Stage 583's) | Built: the GPU's take-up better; `close` unchanged (§4) |
| 612.7 | What `close`'s failing frames are | Done (§5) |
| 612.8 | The time box spent without `close` passing: B | The code taken out (`c7b27cf6b`); the study kept in the branch's history (§6) |
| 612.9 | Sign-off | Signed by the inbox, on the user's behalf, 2026-12-20 (request 73): findings only; the GPU `close` mark is this lane's next after dumas's SM1 row 12 |

## 1. The cause

The take-up: as a vessel is taken up, it eases nearer over 0.15 s. Its depth goes from that of the bench's layer to the
hand's (`DEPTH_LIE`, 119 to 0 in the play's scene). Its rectangle grows by about half a pixel a frame in width and a
pixel in height, then it is carried. A carry scaled with it (612.2) left the take-up's tear the same to the digit, as did
every carry off. What tears is not where the picture goes; it is that the picture changes in place at every pixel:

- the pixels whose rays moved wait for their turns, up to eight frames apart (Stage 537);
- the rim's pixels, covered in part, are covered more at every frame. Waiting, they show what was there before: the wall.

## 2. Turns of their own (A2)

`easing_through(q)`: the scene's carry header names up to three bodies whose depth eases; their pixels whose rays moved
take the over-another turns (Stage 583's urgent stride). The take-up as a mark: `data/plays/carried.json` step 7.

| Take-up, CPU | torn, mean | worst | O50 |
|---|---|---|---|
| Main (before main's merge) | 16.4 % | | fails |
| Turns of their own | 12.4 % | 26.5 % (4 holes, 5 lagging of 34) | fails in 2 frames |
| Turns of their own, on main's merge | 8.7 % | 21.7 % | fails in 1 frame: 26 holes of 217 (8 % allowed) |

## 3. The rim stepped at once

The 26 holes of the worst frame were the bottle's right column and bottom row, showing the bare wall exactly, where the
truth shows the bottle's edge blended in. Traced pixel by pixel, such a pixel is stepped once as the bottle first touches
it (covered 0.003), then waits its turns while its cover grows to 0.4 and on. These had no effect on that frame, to the
digit: the rest of a tile off, the idle step off, the lean pass off, a history started again. What changed it: in
`record_waits`, a pixel of an easing body covered by it in part steps at once (its outline, a few hundred a frame).

| Take-up | torn, mean | worst | O50 |
|---|---|---|---|
| CPU, turns of their own | 8.7 % | 21.7 % | fails in 1 frame |
| CPU, and the rim at once | 7.8 % | 18.8 % | holds |
| GPU, and the rim at once | 10.2 % | 37.1 % | fails in 2 frames: 4 holes, 6 lagging of 34 |

Every other mark of the play on the CPU was the same with it as without it, but for `close`. There the mean went from
4.2 % to 4.1 %, the worst stayed 11.4 %, and the most holes in a frame went from 38 to 46 (the truth on every 2nd
pixel); O50 held in both.

## 4. The fill for what waits

Stage 583's fill (a waiting pixel shows its nearest neighbour traced this frame, pixelated rather than torn) taken to an
easing body's waiting pixels: marked in their key (`EASED_WAITING`), the easing bodies' rectangles in the carry box, and
the fill run over it where nothing is carried.

| | torn, mean | worst | O50 |
|---|---|---|---|
| CPU take-up | 6.2 % (from 7.8) | 14.7 % (from 18.8) | holds; off 52 a frame (from 34), jumps 16.3 % (from 10.9) |
| GPU take-up | 9.0 % (from 10.2) | 29.4 % | fails in 1 frame (from 2) |
| GPU `close` | 5.7 % | 30.7 % | fails in 2 frames: as main, to the digit |

## 5. `close`'s frames

`close` is the bottle carried across seen 2.4 times closer, after a take-up that is not marked. Its two failing frames
on the GPU are its first two of the carry: frame 733 (75 pixels a move changed, 23 lagging: 30.7 %) and frame 735 (39 of
169). Through the whole carry the GPU shows 15 to 40 lagging pixels a frame (the truth on every 6th pixel); at its start
few have changed, so the share is high. The CPU's frames of the same mark hold O50 (11.4 % at the worst). None of the
three rules above touched these frames: they are not an easing body's waiting pixels. Before Stage 557 the mark's worst
was 12.0 % (`9616dcbbe`); since, 30.7 % (`9bba4c5c5`). The rise Stage 557 added (a vessel rises on the bench's layer
until clear of where it stood, then goes to the hand) is the likeliest part, seen closer; not shown.

## 6. Taken out

Commits `72069425f` (turns of their own, the take-up mark), `7c2d3c756` (the rim) and `c6c75ad6d` (the fill) hold the
study; `c7b27cf6b` takes every file back to main's. Nothing in the game changes; no record moves.

## Open

- **The GPU's `close` carry**: lagging pixels from the zoomed carry's first frames, GPU only, since Stage 557. Main's
  `bench/carry/carried_gpu.json` and `carried_over_gpu.json` keep failing their records (`close` 30.67 against 11.98
  recorded; `past_both` 11.03 against 9.13) until it is found. The next step: the GPU's per-frame shots of frames 733 to
  736 against the CPU's, and whether the bottle is still rising on the bench's layer then.
- **The take-up's O50**: on main the CPU fails in 1 frame (26 holes of 217) and the GPU in 2. The rim stepped at once
  (§3) holds it on the CPU at a few hundred pixels a frame; with the fill (§4), the GPU fails in 1. Both are candidates
  for a stage that also finds `close`.
- Lifting a vessel out of another (dumas's SM1 row 12, the next stage of this lane) is the same family. A body whose
  depth or holder changes as it is taken up is not carried, so its pixels show the place it left until their turns.
