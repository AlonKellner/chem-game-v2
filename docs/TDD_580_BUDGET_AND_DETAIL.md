# TDD 580: the rays' budget and the level of detail held together

Stage 580 (GAME_SPEC §12.2 "Judged by the refreshes a display shows", §12.3 "A person at work holds the level", §18 O34 (h),
O40 (f); R-GPU-5, T-GPU-5). The picture is drawn as before: which rays a frame traces and at which level changes with the
frames, never what a ray finds. TDD 559 §5 built a rays' governor judged by the refreshes a 120 Hz display shows, and left it
out: a person waiting on the lab missed fewer refreshes, a person at work more, because the steadier budget let `lab::Detail`
sit at the picture with none through gestures. This stage lands that governor with the level held to a person's work.

| Phase | What | Status |
|---|---|---|
| 580.1 | Main timed, paced, eleven experiments (§1) | Done |
| 580.2 | Stage 559's governor, the level held while a person works, a miss then to level 0 (§2) | Built, timed: acting worse |
| 580.3 | The level held, and a lift's settling ended by a person's work, lowered a step at a time (§3) | Built, timed |
| 580.4 | Main merged (575, 567, 578), timed again (§4) | Done: acting 0.48 to 0.41 %, waiting 2.07 to 0.99 % |
| 580.5 | Tests: `test_governor.cpp` (O34 (h)), `test_detail.cpp` (O40 (f)), the C smoke | Done; the branch's CI gate ok on a0bc20234, on the merge 5a4e742a9 (§4) |
| 580.6 | The user's look and sign-off | Signed off (2026-12-19) |

## 1. Main, as it was

`tools/census.py --paced` (Stage 559): each experiment's play at a person's pace, its frames as the host measured them, the
refreshes a 120 Hz display missed (its time over 8.33 ms less its frames). Three turns, on main at b79977502:

| | Refreshes missed, acting | waiting on the lab | Half seconds that stutter, waiting |
|---|---|---|---|
| fizz | 0.84 % | 0.74 % | |
| molar_volume | 0.24 % | 0.99 % | |
| isopycnic | 0.28 % | 6.73 % (its lab's step, the CPU) | |
| mixtures | 0.48 % | 9.50 % (its boil) | |
| all eleven | 0.49 % of 142,639 frames | 1.93 % of 145,539 | 115 of 2,439 |

Where the waiting misses are, by the level each frame was drawn at: fizz's 921 of 1,136 lost refreshes at level 1 (89 % of its
frames), molar_volume's spread over 0 to 2, isopycnic's 218 of 241 at level 0 (its step, which no ray waits on).

## 2. The level held while a person works, a miss then to level 0

`Ui::working()`: a hand at work (as `Ui::hand_busy` has it, its steps not collected first) or the view moving, as the last
frame left it. `lab::Detail::frame(..., working)`: no lift while it holds (the wait for one begins when it ends), and a miss
then went to level 0 at once, its steps not marked as failed. Two turns each, the eleven, against main's two:

| | main | this |
|---|---|---|
| acting | 0.49 % | 0.71 % |
| waiting | 2.13 % | 0.92 % |

Waiting as TDD 559 §5 found it (mixtures 9.4 to 0.9 %, fizz and molar_volume 1.4 to 0.3), acting worse again in nine of eleven.
Two reasons, read frame by frame:

- **Straight to level 0 costs more than it saves.** Torricelli's gesture at level 3 went to 0; there the budget is "lowered" (89
  to 112 thousand points where the ceiling is more), so no lift follows, and its frames came 4.7, 8.7, 9.6, 9.6 ms in fours with
  a miss every ten. Main stepped 3 to 2 and held 46 thousand points at 8 to 9 ms with none.
- **A lift's settling held the level through a gesture.** Fizz, turn 1, frames 763 to 799: a gesture at level 4, 13 to 15 ms a
  frame, fifteen missed; the level stood, because a lift's frames while its pixels are traced are the rays' governor's (Stage
  521), and the governor's cuts (81 to 19 thousand points) did not bring them in.

And most of the "acting" phase is a person between gestures, no hand at work: fizz lifted 0 to 4 twelve frames into it.

## 3. The level held, and a lift's settling ended by a person's work

As main lowers a level (a step at a time, by what the frames missed by; the steps passed marked as failed; a lift's own misses
growing its wait), and while a person works: no lift, and a lift still settling is settled no longer, its frames judged as any.
Two turns against main's three:

| | Refreshes missed, main | this | Half seconds that stutter, main (three turns) | this (two) |
|---|---|---|---|---|
| acting | 0.49 % | 0.45 % | 6 of 2,391 | 1 of 1,594 |
| waiting | 1.93 % | 0.83 % | 115 of 2,439 | 13 of 1,626 |

| | acting, main | this | waiting, main | this |
|---|---|---|---|---|
| fizz | 0.84 % | 1.39 % | 0.74 % | 0.33 % |
| molar_volume | 0.24 % | 0.71 % | 0.99 % | 0.27 % |
| isopycnic | 0.28 % | 0.26 % | 6.73 % | 6.33 % |
| torricelli | 0.69 % | 0.73 % | 0.00 % (450 frames) | 1.59 % |
| mixtures | 0.48 % | 0.34 % | 9.50 % | 0.76 % |
| bell_jar | 1.37 % | 0.71 % | 1.26 % (1,353 frames) | 4.22 % |
| hardness | 0.51 % | 0.69 % | 0.30 % | 0.43 % |
| manometer | 0.55 % | 0.56 % | 0.18 % | 0.00 % |
| precipitate | 1.20 % | 0.92 % | 0.17 % | 0.43 % |
| prepare | 0.14 % | 0.13 % | | |
| standard | 0.45 % | 0.50 % | 1.07 % (450 frames) | 0.00 % |

Some 47 % fewer refreshes lost over the eleven. Fizz's, molar_volume's and hardness's acting are still a little worse: their
gestures meet a level lifted higher in the quiet before them (fizz 46 % of its acting frames at level 4, 21 of its 31 lost
refreshes there).

## 4. Main merged, timed again

Main at 0b6a1a2cb (Stage 578's carried vessel traced again in tiles, 575, 567) against this stage merged with it, two turns each,
turn about:

| | Refreshes missed, main | this | Half seconds that stutter, main | this |
|---|---|---|---|---|
| acting (95,094 frames) | 0.48 % | 0.41 % | 4 of 1,572 | 1 |
| waiting (97,027 frames) | 2.07 % | 0.99 % | 98 of 1,608 | 43 |

| | acting, main | this | waiting, main | this |
|---|---|---|---|---|
| fizz | 1.22 % | 0.99 % | 0.49 % | 0.26 % |
| molar_volume | 0.37 % | 0.63 % | 1.29 % | 0.36 % |
| isopycnic | 0.28 % | 0.32 % | 7.54 % | 8.55 % |
| torricelli | 0.49 % | 0.50 % | 0.00 % (300 frames) | 0.69 % |
| mixtures | 0.40 % | 0.38 % | 10.53 % | 0.81 % |
| bell_jar | 0.90 % | 0.63 % | 1.31 % | 1.14 % |
| hardness | 0.57 % | 0.46 % | 0.10 % | 0.52 % |
| manometer | 0.79 % | 0.64 % | 0.00 % (300 frames) | 0.02 % |
| precipitate | 1.29 % | 0.82 % | 0.22 % | 0.40 % |
| prepare | 0.15 % | 0.14 % | | |
| standard | 0.48 % | 0.40 % | 0.64 % (300 frames) | 0.45 % |

Acting better in eight of eleven, molar_volume's the one clearly worse (0.37 to 0.63 %). Waiting better where it was worst
(mixtures' boil 10.5 to 0.8 %, molar_volume 1.3 to 0.4), hardness's and precipitate's a little worse at under 0.6 %, isopycnic's
its lab's step either way.

The second turns ran overnight: eight runs hung until their limit (two hours) and were run again in the day, and three more
held frames of 300 to 450 ms and twice their processor's time (the machine's, not the frame's work: torricelli at 10 %, bell_jar
at 8 % under this stage, manometer at 11 % under main), and were run again too (their logs kept beside, `stalled/`).

## 5. Lessons

- **A governor is judged by acting and waiting both, paced.** TDD 559's modelled display showed the budget's gain; only the
  paced census showed what the level then did with it.
- **"Answer at level 0" is not free.** The level lowered leaves the budget to answer, and the budget at level 0 is no longer
  whole, so nothing lifts it again: a level a step down with a smaller budget kept torricelli's frames where level 0 with more
  rays did not.
- **An A/B run unattended is checked for the machine's stalls.** A run whose frames hold several of 300 ms or more, its
  processor's time twice the other turn's, is the machine's state, and is run again.
- **A Ui's clock is its frames'.** `view_moving` runs on the screen's clock; the C smoke drove the governor without framing the
  screen, so its view moved forever and nothing lifted (a quarter second's frame before it now).

## 6. Open

- **Fizz's and molar_volume's gestures** at the level the quiet before them lifted to (§3). A gesture could begin at the level
  the last one kept, lowered as it starts (a lowering traces nothing again), and lifted back once it ends, at a lift's cost
  each time.
- **isopycnic's waiting**, 6 to 7 % either way: its lab's step outlasts two frames (TDD 559 §6).
- **main's sanitizers at 5a8aeba29** (Stages 570 and 571): `verify_keys.hydrogen_volume` at its 900 s cap; a lab step's pace,
  not a renderer's.
