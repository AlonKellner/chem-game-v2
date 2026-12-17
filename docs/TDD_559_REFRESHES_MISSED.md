# TDD 559: the refreshes a display misses, and a scene composed for less

Stage 559 (GAME_SPEC §12.1, §19; R-GPU-5, T-GPU-5). Ordinary play on a 120 Hz display: which refreshes are missed and by
what, counted with the display waited for; then what is composed every frame made cheaper, the same to the bit.

| Phase | What | Status |
|---|---|---|
| 559.1 | Every experiment played with the display waited for (§1) | Done |
| 559.2 | What misses: the GPU's bursts, two experiments' CPU (§2) | Done |
| 559.3 | A scene composed for less (§3) | Built |
| 559.4 | Timed in the game (§4) | In progress |
| 559.5 | The user's look and sign-off | |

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
