# TDD 559: the refreshes a display misses, and a scene composed for less

Stage 559 (GAME_SPEC §19; R-GPU-5, T-GPU-5). Ordinary play on a 120 Hz display: which refreshes are missed and by
what, counted with the display waited for; then what is composed every frame made cheaper, the same to the bit.

| Phase | What | Status |
|---|---|---|
| 559.1 | Every experiment played with the display waited for (§1) | Done |
| 559.2 | What misses: the GPU's bursts, two experiments' CPU (§2) | Done |
| 559.3 | A scene composed for less (§3) | Built |
| 559.4 | Timed in the game (§4) | Done |
| 559.5 | The rays' budget held to the refreshes missed (§5) | Done |
| 559.6 | The user's look and sign-off | |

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

## 5. The rays' budget, held to the refreshes missed

**The GPU keeps up with the bursts of §2; the governor asked too much of it.** The budget fixed, waiting on the lab:

| Half seconds that stutter | governed | 15,000 | 40,000 | 75,000 | 150,000 | 300,000 points |
|---|---|---|---|---|---|---|
| fizz, of 218 | 37 | 0 | 0 | 0 | 0 | 88 |
| molar_volume, of 210 | 21 | 0 | 0 | 0 | 73 | 92 |

In fizz's governed run 216 cuts were made and 70 of them taken back as having bought nothing. Four faults, each seen on a
modelled display (`lab::paced`: whole refreshes, two frames in hand, the host's clock 3 ms late one frame in five):

1. **A late frame counted, though the next made it up.** With the display waited for, frames of 11 ms and 5 come in pairs at
   any budget. A frame less than half a refresh late is now a miss only where neither neighbour makes it up.
2. **A cut judged by how long a missed frame is.** On a display it is 16.7 ms whatever it lacked, so a cut that left one miss
   among eight frames had "bought nothing". The mean frame counts too.
3. **A budget a little too high went unseen.** It loses one refresh in ten frames, never two in ten. The refreshes lost over a
   second are counted: 2.5 lower the budget by a tenth. Where three such cuts do not halve the loss they are taken back.
4. **What had just failed was tried again** within a second. The budget before a failed raise returns, and what failed waits
   16 frames, then twice as long at each failure, to 1,024.

On the modelled display, against a governor without the four (`test_governor.cpp`, 6,000 frames):

| Load | Refreshes missed, before | After | Mean budget, before | After |
|---|---|---|---|---|
| fizz's waiting, 4.5 ms + 0.020 a thousand points | 10.7 % | 0.17 % | 234,000 | 191,000 |
| a steady stir, 4 ms + 0.030 | 7.6 % | 0.28 % | 159,000 | 143,000 |
| two heavy frames in seven | 2.8 % | 0.20 % | 194,000 | 184,000 |
| two in five | 5.6 % | 0.99 % | 184,000 | 166,000 |
| three in nine | 24.2 % | 0.15 % | 294,000 | 144,000 |

In the game, two turns each, the same build with the governor before and after:

| Refreshes missed (half seconds that stutter) | Before | After |
|---|---|---|
| fizz, waiting | 1.46, 0.99 % (1, 4) | 0.23, 0.17 % (0, 0) |
| molar_volume, waiting | 3.05, 2.74 % (20, 15) | 0.48, 0.53 % (0, 0) |
| solubility, waiting | 0.49, 0.87 % (0, 3) | 0.16, 0.20 % (0, 0) |
| hardness, waiting | 0.35, 0.30 % (1, 1) | 0.62, 0.34 % (1, 0) |
| fizz, a person acting | 1.87, 0.65 % (1, 0) | 2.21, 2.60 % (1, 1) |
| molar_volume, acting | 0.54, 0.41 % (0, 0) | 1.21, 1.63 % (1, 1) |
| solubility, acting | 0.24, 0.38 % (0, 0) | 0.81, 0.53 % (0, 0) |
| hardness, acting | 0.75, 0.59 % (1, 0) | 0.77, 0.96 % (1, 1) |

**A person's acts miss a little more**: some ten refreshes more in a play. In fizz and molar_volume most of them are one burst
each (the gas begins to come), and what it loses follows the level of the rays' limits it meets, not the budget: 9 to 13
refreshes where the picture was at the full level, none at level 0 or 2. The old governor lost 11 there too in the one of its
two fizz runs that met it at the full level (§6).

Run as fast as they come, the bench's plays (`cost`, `tubes`) and the close views (`zoom`, six turns each) keep their times:
frames over 12.5 ms as rare at every mark. Held at 6x the budget is let higher, a mean frame of 7.0 ms from 5.6, three
refreshes lost in the hold's 70 frames from one or two. At 1.6x and 2.4x a hold is 7 or 9 ms by the level of detail it
began at, under either governor.

A first form of rule 1 counted how far the display was behind and let a run of frames of 9 to 10 ms stand for fifteen; acting
missed 3 % in fizz and 1.3 in hardness by it. It is not kept.

## 6. Open

- **A burst met at the full level of detail.** `lab::Detail` comes down a level at a time, some 20 frames from the full level
  to the five limits, while each frame takes 11 to 15 ms. It could fall by what the frames miss by, as the budget does.
- **isopycnic's step outlasts two frames**, and a frame waits for it (§2). A frame that finds the step still running could draw
  the lab as it was and owe its time (Stage 527's frame of no steps), so that only the picture's news is late.
- **An opening's frames**, 20 to 50 ms as the list and the bench first appear; 100 in flames and spectra.
