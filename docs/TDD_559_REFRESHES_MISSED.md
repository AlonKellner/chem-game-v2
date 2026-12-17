# TDD 559: the refreshes a display misses, and a scene composed for less

Stage 559 (GAME_SPEC §19; R-GPU-5, T-GPU-5). Ordinary play on a 120 Hz display: which refreshes are missed and by
what, counted with the display waited for; then what is composed every frame made cheaper, the same to the bit.

| Phase | What | Status |
|---|---|---|
| 559.1 | Every experiment played with the display waited for (§1) | Done |
| 559.2 | What misses: the GPU's bursts, two experiments' CPU (§2) | Done |
| 559.3 | A scene composed for less (§3) | Built |
| 559.4 | Timed in the game (§4) | Done |
| 559.5 | The rays' budget held to the refreshes missed (§5) | Built, timed, left out |
| 559.6 | The user's look and sign-off | Signed off (2026-12-17) |

## 1. The refreshes missed

The census (Stage 311) counts the frames over 8.33 ms, run as fast as they come. That says too much: a frame of 9.6 ms with
one of 7.0 after it misses nothing, since a display keeps a frame or two in hand. `make census PACED=1` (`tools/census.py
--paced`) plays the same plays with the frames handed out 120 a second, as a 120 Hz display hands them, and counts the
refreshes missed: those the time held, less the frames drawn. A half second that misses a tenth of its refreshes is a stutter.

The pace is the window system's own. A window nobody sees is given 120 textures a second (TDD 516 found it, and drew to
textures of its own to be rid of it); `QUIET_GODOT_PACED=1` leaves it in.

All 84 experiments, 887,582 frames, on the M3 Pro at 1920x1080, with the stages to 550:

| | Frames a second | Missed | Half seconds that stutter |
|---|---|---|---|
| opening | 113.8 | 5.16 % | 21 of 252 |
| a person acting | 119.6 | 0.34 % | 13 of 8,021 |
| waiting on the lab | 119.5 | 0.42 % | 65 of 6,627 |
| all | 119.5 | 0.45 % | 99 of 14,900 |

71 of the 84 keep 119 or more, 80 keep 118; the least are fizz 116.4, isopycnic 117.0, torricelli 117.6, molar_volume 118.0.

**The governor's tenth over the target costs nothing.** It lets a frame take 9.2 ms before it lowers the rays' budget. Four
experiments where 5 to 17 % of the waiting frames lay between 8.33 and 9.2 ms kept 118 to 120 a second with the display waited
for.

## 2. What misses them

- **The GPU, in bursts**: fizz (31 stuttering half seconds of the 65 in waits), molar_volume, solubility. Pairs of frames of 14
  to 18 ms as the bubbles or a deposit change, the CPU at 1 to 2 ms of each.
- **The CPU, in mixtures**: 600 of its waiting frames composed a scene for over 5 ms, some 270 of them past a whole refresh.
  What was made again is the vapour's cloud over each tube, whenever what its mouth sends moved (§3).
- **The lab's step, in isopycnic**: one step takes longer than two frames, and the second frame waits for it (`Impl::collect`,
  sampled in the game: 138 of its samples there in `__psynch_cvwait`). Stage 512 left a frame waiting for a step only where a
  single one outlasts it; this is the one experiment where that is usual (§6).
- **An opening's frames**: 20 to 50 ms as the experiments' list and the bench first appear, 100 in flames and spectra.

## 3. A scene composed for less

Each of these gives the numbers it gave, to the bit (`native/tests/game/`, "(Stage 559)"):

- **A cloud's temperature** on its mixing line was halved to, 45 evaluations at each of 513 points, each the logarithm and
  exponential of every vapour. The root is found first by its slope, and the same halving then asked only within a tenth of a
  billionth of a kelvin of it: elsewhere its sign is known.
- **The plume's powers**: its width and share at a height were worked out again for each place across it; now once a height. Its
  two constants' powers are taken once, not four times (`plume::at`, `zeta_for_radius`).
- **A flame's box** was read off its whole field, seven grids blended and dropped, three times a frame for each flame
  (`flame_rect`). `flame_field::box_at` reads the box.
- **A screen's colours** (the spectrometer's plot) are looked up once a run of pixels, not once a pixel.
- **What is compared every frame**: the scene's rows against the last frame's as bytes, then as floats only where those differ; a
  set's rows hashed once, not twice; a body's signature for the squares (Stage 550) in words, not bytes; the rows' room kept
  from the last frame.

## 4. Timed in the game

The plays of §1, two turns of each, this stage against main at a0d2a198d:

| Waiting on the lab | Before | After |
|---|---|---|
| mixtures, refreshes missed | 5.66, 3.95 % | 2.51, 2.53 % |
| mixtures, stuttering half seconds of 73 | 17, 12 | 5, 5 |
| mixtures, frames whose CPU part alone is over 8.33 ms | 271, 267 | 0, 0 |
| mixtures, the scene composed | 2.66, 2.66 ms | 1.94, 1.90 |
| copper_cycle, the scene composed | 1.82, 1.82 ms | 1.20, 1.23 |
| flames, the scene composed | 4.18, 4.01 ms | 3.67, 3.69 |
| flames, frames composed in over 5 ms | 253, 43 | 2, 2 |

copper_cycle's frames composed in over 5 ms while a person acts: 108 and 106 to 20 and 22. flames, copper_cycle and isopycnic miss
what they missed: their composing was within the refresh, or the wait is the lab's (isopycnic).

Two runs of one build differ by a point or two in mixtures (0.9 % missed against 2.7 in one pair), so only the CPU's counts
and gains that hold over both turns are read here.

**Again on the main it lands on** (732e99b90, Stages 531 to 566 among what came between), two turns each:

| | Scene composed, main | With this stage | Frames whose CPU part is over 8.33 ms |
|---|---|---|---|
| mixtures, waiting | 5.23, 5.32 ms | 4.57, 4.54 | 539, 546 to 8, 5 (of 4,350) |
| copper_cycle, waiting | 2.46, 2.19 | 1.71, 1.76 | 16, 7 to 0, 0 |
| copper_cycle, acting | 1.45, 1.31 | 1.18, 1.15 | 54, 47 to 9, 9 |
| flames, waiting | 4.04, 4.04 | 3.60, 3.62 | 0 to 0 |
| demo, waiting | 2.46, 2.37 | 2.14, 2.14 | 1, 0 to 0, 0 |

**mixtures' waiting misses 30 % there, with this stage or without** (30.2 and 29.4 %, 30.5 and 30.4), from the 4 to 6 % of the
table above: its frames are 11 to 16 ms now at the least budget of rays, the CPU 5 of them, so the GPU holds them, and what this
stage saves the CPU there no longer shows. What made them so came to main between the two (§6).

## 5. The rays' budget, held to the refreshes missed: built, and left out

**The GPU keeps up with the bursts of §2; the governor asks too much of it.** The budget fixed, waiting on the lab:

| Half seconds that stutter | governed | 15,000 | 40,000 | 75,000 | 150,000 | 300,000 points |
|---|---|---|---|---|---|---|
| fizz, of 218 | 37 | 0 | 0 | 0 | 0 | 88 |
| molar_volume, of 210 | 21 | 0 | 0 | 0 | 73 | 92 |

In fizz's governed run 216 cuts were made and 70 of them taken back as having bought nothing. Four faults, each seen on a
modelled display (whole refreshes, two frames in hand, the host's clock 3 ms late one frame in five):

1. **A late frame counts, though the next makes it up.** With the display waited for, frames of 11 ms and 5 come in pairs at
   any budget.
2. **A cut is judged by how long a missed frame is.** On a display that is 16.7 ms whatever it lacked, so a cut that leaves one
   miss among eight frames has "bought nothing".
3. **A budget a little too high goes unseen.** It loses one refresh in ten frames, and seldom two.
4. **What has just failed is tried again** within a second.

A governor without them is on the branch `stage-559-governor` (b3f5db7a7), with its model of a display (`lab::paced`,
`check_paced`) and tests. In the game, eight experiments, two turns each, against the governor as it is:

| | Refreshes missed, as it is | Without the four faults | Half seconds that stutter |
|---|---|---|---|
| opening | 5.15 % | 4.76 % | 3 to 1 of 48 |
| a person acting | 0.71 % | 1.20 % | 4 to 14 of 738 |
| waiting on the lab | 1.01 % | 0.38 % | 32 to 4 of 1,420 |

fizz's waiting 0.18 and 0.19 % from 0.82 and 2.03; molar_volume's 0.29 and 0.32 from 1.76 and 1.34. But a person at work misses
more. **It is the level of detail's doing**: a steadier budget is whole
more often, so `lab::Detail` lifts the rays' limits more: 44 % of the acting frames at the full level, from 27, where a frame
costs the most when something happens and where the level, not the budget, answers a miss. The cuts made are the same in
number. So the two have to be held together, and this half alone is not landed (§6).

Two things tried on the way: counting how far the display is behind let a run of frames of 9 to 10 ms stand for fifteen; and the
second's count of refreshes lost, set off by one frame of 38 ms, made its small cut and held the next for ten frames. Neither is
in the branch's last state, and a budget nobody asks for rests there at 100,000 points.

## 6. Open

- **mixtures at 30 % of its refreshes missed while it boils** (§4), from 5: which of the stages landed on 2026-12-17 is not yet
  measured. Stage 441's condensation, new on the glass over a boil, is the first to try.
- **The budget and the level of detail held together** (the next stage): the branch's governor, with a level that falls by what
  the frames miss by (it comes down a level at a time, some 20 frames from the full level, each of 11 to 15 ms) and that is not
  lifted to the full while a person works.
- **isopycnic's step outlasts two frames**, and a frame waits for it (§2). A frame that finds the step still running could draw
  the lab as it was and owe its time (Stage 527's frame of no steps), so that only the picture's news is late.
- **An opening's frames**, 20 to 50 ms as the list and the bench first appear; 100 in flames and spectra.
