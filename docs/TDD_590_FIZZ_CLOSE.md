# Stage 590: fizz seen close (T-REN-ZOOM-17)

Stage 573 left fizz at 6x slower than 120 frames a second, and named its bubbles drawn in the screen pass. **Findings
only** (the user, 2026-12-20): nothing in the game changes. The lattice of ratios (§6) was built and held to its beams,
and gained a player's frames nothing beyond the turns' spread (§7): by the track's rule it is reported and dropped. It
is kept in the branch's history at `1ea67e11b` (`optics_pixel.glsl`'s `ratio_*`, `test_ratio.cpp`, O51). Every time here
is on the M3 Pro, a mark's mean over 96 frames (TDD 449), on main after Stage 579's base (0b6a1a2cb and later), the play
`census_close_fizz` (Stage 537's census of close views, cut to 20 s steps).

| Phase | What | Status |
|---|---|---|
| 590.1 | Where fizz's frame goes at 6x | Done (§1) |
| 590.2 | The bubbles: what they cost, a cache by chord tried | Dropped (§2) |
| 590.3 | Why every 16th frame is slow | Done (§3) |
| 590.4 | A colour held to a looser step | Dropped (§4) |
| 590.5 | A colour's change by a lattice of ratios: the ceiling | Done (§5) |
| 590.6 | The lattice of single pixels, then of strips; O51 | Built, then dropped (§6, §7) |
| 590.7 | A player's frames | Done (§7): no gain beyond the turns' spread; findings only |

## 1. Where fizz's frame goes at 6x

Governed (a player's frame), held at 6x: a mean of 9.0 ms, 53 frames of 96 over 8.33. Its passes waited for: screen 2.26,
corners 0.85, lean 2.90, full 1.63, apart 0.62, meter 0.54 (8.79 ms). Stage 573's 5.4 ms screen pass is 2.26 since the
stages between. The frames come in a rhythm of sixteen: eight in pairs of some 13 and 11 ms, eight of some 8 and 4.

## 2. The bubbles

With `bubble_weight` returning at once (`--stub`, three turns each): held 6x 8.79 to 7.56 ms (-1.23: screen -0.70, full
-0.28), held 2.4x -0.66; the lean pass the same. So the bubbles are a seventh of the frame, not its slow half.

A pixel asks a vessel's bubbles at a place by up to three chords, and a cylinder's lattices read the section's chord,
not the one asked (only an electrode's plume reads that): kept by place alone, the same bits, one sum not three. Timed
turn about: 9.33 to 8.99 ms held 6x, within the turns' spread; the screen pass 2.26 as it was. Dropped.

## 3. Why every 16th frame is slow

At each lab step (every 16 frames) the host colours the flask's every pixel again: 408,196, then 257,025, 181,561,
109,023, 36,913 over five frames (Stage 537's turns), the lean pass 22, 12.5, 12, 11.4 and 6.8 ms. What the pixels ask of
the rays' budget jumps to 830,000 points and halves away until the next step.

Not the cause, each tried alone: the malachite's pile (drawn 8 times coarser, and held still: the same 394,000 a step);
the flask's temperature (held at the room's); the balloon over it (its size held to 4 pixels). The cause: the solution's
colour. The copper the malachite brings in deepens its blue at every step by more than a colour is held to
(`OPTICS_COLOUR_HELD`, a 200th of the cube root of the light: some 0.4 on the eye metric, where 8 is visible and under 1
the same picture, Stage 496), so its content's tag moves and every pixel of it is coloured again.

## 4. A colour held to a looser step

`OPTICS_COLOUR_HELD` at a 100th (twice as loose): the flask coloured again one step in two (every 29 frames, not 16), but
its frames read slower, 8.6 and 10.2 ms against 7.8 and 8.2 (an A/A against a main that had moved on meanwhile): a
bigger step held restarts more histories when it comes. Dropped; the user chose the lattice of ratios (2026-12-19).

## 5. The ceiling

Off a lattice of one pixel in 16, a pixel whose colours alone changed took the new key and kept its colour, nothing
read (`LAB_RATIO_PROBE`, scratch). The lean pass in the frames of a step at 6x: 12.4 to 16.6 ms on the mean, 33 at the
worst, came to 5.2 to 5.8 and 8.3; over the mark, 5.0 to 7.1 ms a frame to 3.1 to 3.4. Worth building.

## 6. The lattice

**Single pixels.** One pixel in 16 (every fourth row and column) coloured from its beam keeps its change, each colour's new
over its old; a pixel between waits a frame, then takes its four corners' changes, between them as it lies. On the CPU
the estimates came out as the beams' to 0.08 on the eye metric (a mean of 0.0002). On the GPU the step's frame went from
32 ms (408,000 changed, some 149,000 coloured by the turns' stride) to 46 ms for 51,000 coloured: a group of the GPU (2
by 32 pixels) runs as long as its slowest, and a lattice of single pixels put one or two to colour in every group of the
flask. Stage 495's lesson (turns by tile, not by pixel) again.

**Strips.** The pixels coloured from their beams are whole tiles: a strip two pixels wide down the screen in every eighth
column of tiles (`RATIO_PITCH` 16). A pixel between takes, along its row, the changes the strips either side kept
(`ratio_between`), where they keep this change (the bodies' tag, the signatures before and after) and lie within a
hundredth of each other in every colour (`RATIO_SPREAD`); else it is coloured from its beam. Each tile is also coloured
from its beam at one of its changes in 16, a sixteenth of the tiles at each (`ratio_own_turn`), so a pixel never takes
ratios at 16 changes on end (`O51`). A strip keeps its change with the frame it kept it, at both ends
of its two places (`ratio_keep`), and a pixel between reads only a change kept in an earlier frame and whole
(`ratio_kept`): no pixel reads what another writes in the same frame, on the GPU or in the CPU's threads. A pixel between
waits for its strips up to `RATIO_WAIT` (9) frames, the colouring's longest stride and one: governed, the rays' budget at
its floor leaves room to colour some 5,600 pixels a frame, the strips wait their tiles' turns as any pixel does, and a
first lattice that waited one frame found them uncoloured and coloured its pixels from their beams (390,000 a step, the
eight slow frames of §3 unchanged). The pixel that takes the ratio
is then stepped as one whose content is as it was (its batch if its turn): without that its history lost two frames of
batches at each change, and three in a hundred of its pixels showed a point apart from the beams' frames.

Held on the CPU (`test_ratio.cpp`, the CPU's frames stepping as the GPU's lean pass): a beaker of acid seen 2.4 times
closer, 129 by 128 pixels side by side, its colours changed every fourth frame forty times. With no lattice 569,920
pixels were coloured from their beams; with it 174,399, and 395,521 changes taken by ratios. The estimates the ratios gave
lie within 0.17 on the eye metric of the beams' (a mean of 0.0002), none over 1; what the pixels show, a mean of 0.10 and
176 pixels over 1 (1 %), a noisy pixel's history being another draw of its points. A tube 48 pixels wide (lab.json)
took half its changes by ratios: its walls and outline are much of its cells.

On the GPU (fizz held at 6x, each pass waited for, `LAB_RATIO=0` turn about): the step's frame of the lean pass 23 ms
(408,000 changed over five frames: 23, 11, 13, 12, 8) against 19 ms for 77,000 coloured and 8 ms the frame after (the
pixels between taking their ratios): the lean pass's work for a step 67 ms to 27. Over the mark, the lean pass 5.3 to 5.8
ms a frame to 3.7 to 4.5. At the fit view every pass read slower with the lattice, frames with nothing changed as well,
the same work counted (pixels listed, corrections, rectangles) and an A/A of the lattice against itself between the two:
a lighter GPU clocked down (each pass waited for times the GPU at the clock it chose). Judged by a player's frames, §7.

A lattice every 32 columns (a tile coloured from its beam at one change in 32) halves what a step colours, and on the CPU
took fewer changes by ratios in the beaker at 2.4x (331,042 to 395,521: across 32 pixels the strips differ by more than
a hundredth oftener). Not taken.

## 7. A player's frames

Governed, three turns about against `LAB_RATIO=0` (`fz_wait`), each mark's mean:

| Mark | Lattice | `LAB_RATIO=0` | |
|---|---|---|---|
| held fit | 5.70 (5.45..7.70) | 6.27 (5.71..6.89) | overlap |
| settle 2.4x | 7.26 (6.08..7.43) | 6.24 (6.14..6.54) | overlap |
| held 2.4x | 6.06 (5.93..7.04) | 6.20 (6.06..6.50) | overlap |
| settle 6x | 9.91 (9.85..11.72) | 9.47 (9.30..9.66) | apart |
| held 6x | 8.92 (8.73..10.93) | 8.75 (8.69..8.82) | overlap |

No mark gains a tenth of its mean, nor 1 ms over 8.33. Each pass waited for in governed frames (one turn,
`fz_govpass2`), held at 6x: the lean pass 5.86 ms a frame with the lattice, 5.57 without, though the pixels it lists as
changed are 90,000 a frame against 106,000; at 2.4x 4.02 against 4.19 (42,000 against 63,000). After a step the lean
pass reads 7 to 10 ms a frame for the seven or eight frames the colouring's stride spreads it over, with the lattice or
without (a step's lean pass 60 ms against 73). So a player's slow frames at a step are not the colouring the lattice
saves (as they are with every pass waited for and nothing governed, §6): the governor already spreads it, and what the
lean pass spends in those frames goes on with fewer pixels coloured.

**Open.** What the lean pass spends its 7 to 10 ms a frame on in a player's frames after a step, with fewer pixels
coloured: the pixels listed again at each frame of the stride (each of the flask's some 400,000 changed pixels is
listed, and its key and record read, at every frame until its tile's turn) are the next to measure.
