# TDD 449: the waiting marks' frames, read by their rate

Stage 449 (the 8 ms frame, the user's goal of 2026-12-08: "under the 8 ms budget for the majority of cases, 120 fps if
possible"). After Stage 445, the census's heaviest waiting marks on the GPU (governed, by their median) were siphon's
(14.2 ms), ammine's (11.2), fizz's (10.0) and capillary's (8.8). This stage looked for what holds ammine's, siphon's
and fizz's. **It changes nothing in the game**: what it found is a measuring lesson, three causes, and one option
that would be seen, which is the user's to take or leave (§5).

## 1. A frame's median misreads a mark on this Mac

Ammine's waiting frames looked bimodal: some 600 frames at 3 to 6 ms and 1,100 at 10 to 11. The long ones looked like
the frames in which the lab's scene changed (on a player's frames, `make pass-times PLAIN=1`, the scene was sent in
1,122 of 1,769 frames, every long frame among them). They are not. They are a rhythm:

- **The frames alternate**, long, short, long, short (11.2, 5.6, 11.3, 5.7, ...), and **each pair takes 16.7 to 17
  ms**: two frames in a 60th of a second, some 118 a second.
- Sending the scene at only every third frame (a temporary switch in the host) leaves the rhythm as it was, and the
  frames' mean (9.00 against 8.97 ms). A frame with a send is long because the lab steps after a long frame (more of
  the clock has passed), not the other way round.
- The rhythm does not follow the rays' budget (150k, 300k and 600k rays a frame: medians 11.1, 10.9, 10.9 ms).
- In the waited timings (`make pass-times`, each pass ended and waited for), every pass of a long frame is slower, the
  screen's and the meter's too (the six passes 4.9 ms in a short frame, 11.3 in a long one).

So a mark's median (the long half of each pair) and its share of frames over 8.33 ms overstate what the player sees.
**Its rate is its mean** (or two frames' sum: the "pair" below). Why the frames pair, and why every pass slows in the
long half, was not found (§6).

The census's waiting marks (Stage 446's governed runs, after Stage 445; `LAB_PLAY_SERIES=1`), by their rate:

| play | median (ms) | **mean (ms)** | **frames a second** | two frames (ms) |
|---|---|---|---|---|
| heating_curve | 7.0 | 6.97 | 143 | 13.8 |
| molar_volume | 8.0 | 7.59 | 132 | 15.3 |
| manometer | 8.3 | 7.66 | 131 | 16.3 |
| titration_curve | 7.8 | 7.87 | 127 | 15.5 |
| dumas | 8.2 | 8.68 | 115 | 16.6 |
| ksp | 8.4 | 8.81 | 114 | 16.7 |
| ammine | 11.1 | 9.21 | 109 | 17.3 |
| capillary | 8.7 | 11.43 | 87 | 19.9 |
| fizz | 10.0 | 11.59 | 86 | 22.4 |
| siphon | 14.2 | 13.81 | 72 | 26.5 |

Four of the ten are at 120 frames a second or more, three within 10 % of it (dumas, ksp, ammine), three short of it:
**siphon, fizz and capillary**.

## 2. Ammine: a scene that changes, and nothing to spare

What changes while ammine waits (`chem_tool study retrace --experiment ammine --seconds 60`, and a temporary print of
the scene's fields frame by frame):

- its beaker (body 5): the solid dissolving (its pile's height to nothing; the liquid's spectrum moving, at most 0.33
  of optical depth a centimetre in a frame), the stirrer's vortex deepening (0.74 to 1.10 cm), the level rising, its
  temperature creeping (some 3e-05 K a step);
- the ice bath two places to its right (body 9): its ice melting, the solid's level falling and the liquid's rising,
  a 64th of a pixel each every few frames.

The CPU's corrections in the waiting fall mostly (three quarters, in a 40 s play) on nine sampled pixels: the glass
rod stood in the beaker (body 6, 11 by 38 pixels), its beams traced again each time the bath's content changed (211
times, through Stage 347's rows of what a reflection meets) and its histories started again each time the beaker's
did (its rays move; its estimate is the same, bit for bit; its corrections' reach is 3.7, so Stage 377 does not keep
it). On the GPU the rod is the 424 pixels the full pass lists in most frames.

Each of these tried on the GPU (temporary switches; the same play, a player's frames and the waited passes) left the
frames as they were:

| what was tried | waiting, a player's frames' mean (ms) |
|---|---|
| as main | 8.97 / 8.91 / 9.04 |
| what lies in a vessel drawn to a 16th of a pixel, not a 64th (the waited passes of a long frame: 11.3 → 10.4 ms) | 8.94 / 9.03 |
| the body's signature and guard tag over its spectra held to 7 bits | 9.00 |
| the scene's temperatures to a tenth of a kelvin | 8.81 (against 8.80) |
| the scene's buffers sent again at every frame though unchanged | 8.75 (against 8.78) |
| the scene sent at every third frame | 9.00 (against 8.97) |

The changes are real (a solid dissolving, a vortex, ice melting) and the pixels they reach are drawn again; ammine's
waiting runs at 109 to 112 frames a second.

## 3. Siphon: two levels falling

Siphon's waiting (2,100 frames) drains one beaker into another: their levels (bodies 0 and 3) fall about a 24th of a
pixel at every step of the lab, 44 pixels over the mark. Each crossing of a 64th of a pixel draws the content anew,
and the beams of the pixels whose rays cross the changed rows are traced again: 53 beams a sampled frame on the CPU.
The waited passes on the GPU: 24.9 ms (the full pass 6.85, the corrections' 9.5, the lean 3.05, the corners 2.16).

Most of its hot pixels keep a beam whose rays came out the same and whose estimate is the same, bit for bit, but
whose corrections' reach is about 2 (the tube's edge), so Stage 377 starts them again; a rule that kept them (rays
moved, the estimate within a quarter, the reach under 1) started 50 → 39 histories a frame again and spared no
correction (the CPU's budget held them). Not kept.

What lies in a vessel drawn coarser (a temporary switch, the levels' grain):

| the grain | beams traced a sampled frame (CPU) | a player's frames, governor off (GPU, two turns) | governed (GPU) |
|---|---|---|---|
| a 64th of a pixel (as main) | 53 | 23.78 / 23.82 ms (42 a second) | 13.68 ms (73 a second), the rays' budget 134k |
| a 16th | 49 | 23.88 | |
| a 4th | 17.8 | 17.86 / 17.79 ms (56 a second) | 11.44 ms (87 a second), the rays' budget 60k |
| a whole pixel | 4.7 | | |

A 16th spares nothing; a 4th spares a quarter of the frame and is a level that falls in steps of a quarter of a
pixel (its edge's coverage, an 8th of a pixel's error at most): a change of the picture (§5).

## 4. Fizz: a heap redrawn

Fizz's waiting corrections sit on the flask's surface row (y 532). Each time its heap is drawn anew (every ten frames
or so), Stage 440 halves those pixels' histories; they settle again and ask nothing until the next. What would spare
more is a rule already measured and rejected (Stage 440's variants) or a change of the picture.

## 5. For the user

1. **The measure.** The census and the stages after it are read by a mark's mean (its frames a second), not its median
   nor its share over 8.33 ms.
2. **Siphon's levels drawn to a quarter of a pixel** while they move: 73 → 87 frames a second (governed), a level that
   steps by a quarter of a pixel. Not built: a change of the picture is the user's. Even so, siphon stays short of
   120; its remaining frame is its corrections (the rods' and tubes' edges, §3).
3. **Capillary** (87 a second) was not looked into.

## 6. Open

- **Why a heavy mark's frames pair** (two in 16.7 ms, one long, one short) and why, waited, every pass of the long one
  is slower (the screen's and the meter's too). Candidates: the window server's composition at the display's 120 Hz
  sharing the GPU, the GPU's clock; Instruments' Metal System Trace attached to the play (Stage 221's way) would show
  it. Stage 272's "waited timings belong to their run's frame rate" may be the same thing.
- Ammine's rod restarts at every change of its beaker (§2): Stage 377's reach rule, conservative at a tube's edge.

## 7. Phases

| Phase | What | State |
|---|---|---|
| 449.1 | Ammine's waiting: the rhythm, the rays' budget, the CPU's parts, the passes | done (§1) |
| 449.2 | What changes in ammine's scene; where its work goes (a map by pixel; one pixel followed) | done (§2) |
| 449.3 | Ammine on the GPU: the grain, the tags, the temperatures, the sends | done (§2): nothing to spare |
| 449.4 | Siphon and fizz (Stage 445's branch, then this one): the levels' grain on the CPU and the GPU | done (§3, §4) |
| 449.5 | The census by its rate; the user's options | done (§1, §5) |
| 449.6 | The look (findings) | done: signed off by the user, 2026-12-14; siphon's quarter-pixel level to be built as its own stage (the user, §5.2) |
