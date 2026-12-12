# TDD 434: a cut that buys a sixth of what it would buy a frame of rays is kept

GAME_SPEC §12.2 (the frame's ray budget, Stage 187's governor), §19 (the performance budget, R-GPU-5: 120 fps); the
roadmap's T-GPU-4. TDD 431 §6: with its heap held, fizz's frames follow the budget (6.7 ms at 30k points, 15.6 at
300k), and the governor still spent a fifth of its waiting at its ceiling.

## 1. Why fizz's budget went back to its ceiling

Fizz's census play to 60 s of the screen (`make pass-times GOVERNED=1 SECONDS=60`, `LAB_PLAY_SERIES=1`), its
waiting's 6,401 frames. Its budget, stretch by stretch: cut from 300k to some 150k, ten frames there, back to 300k
and 121 frames at it; again and again, through the first 2,500 frames and some of the rest.

That is Stage 216's judge, as Stage 293 left it: a cut is judged by the frames after it that still missed, against
those before it that did, and taken back and held (`HOLD`, 120 frames) where they are shorter by less than a quarter
(`FUTILE`) of what it would buy a frame that is all rays (`before × (1 − cut)`). Halving fizz's budget bought its
missed frames some 2 ms of 16.5: a quarter would be 2.06.

Why a half of the budget buys fizz's frames so little: the pass does not spend the budget a frame at a time. With
the asks' totals read back (a temporary readout, fizz's waiting at 300k): the rays a frame asks are some 110k in a
median frame, 300k in one in five or so (the heap drawn anew, its vessel's beams traced again, Stage 431's cycle). A
budget of 150k cuts only those frames; its frames between are as they were. The governor sees the frames, not the
asks: a cut from where the frames do not ask the budget buys a part of what it would buy a frame of rays.

Two things were tried:

- **The judge over more frames** (Stage 293's eight; 20 and 30 by a temporary switch). Fizz's waiting, one turn:
  11.63 ms (8 frames), 9.88 (20), 11.97 (30). A longer judge is a longer probe too (a raise judged over 30 frames
  spends them at the higher budget), and fizz's first phase was still cut and taken back. Not kept.
- **The bar lowered** (a temporary switch, `Rules::futile`). Kept: §2.

## 2. The change

`Governor::FUTILE` 0.25 to 0.15: a cut is taken back where it buys the frames that still miss less than 0.15 of what
it would buy a frame that is all rays. A probe's raise is judged as before (half of 0.25, its own constant now).

What it keeps: a load whose rays are a fifth of its frame (fizz's waiting, at the ceiling) keeps the cut its frames
pay for. What it leaves: a load whose rays are a tenth (O34's settled bath, 13 ms + 0.005 a thousand points; Stage
293's tubes' bench seen whole, whatever its budget) is taken back and held, as before: a cut that buys a frame a tenth
is not worth the rays a pixel settles by.

## 3. What it does

On the GPU, governed (a player's frames), fizz's census play to 60 s, two turns, each of the three bars in turn:

| the bar | mean ms | frames over 8.33 | the rays' budget: median, at the ceiling |
|---|---|---|---|
| 0.25 (as before) | 10.74 / 12.56 | 60 / 74 % | 77k / 188k, 19 / 36 % |
| 0.10 | 8.88 / 10.87 | 42 / 63 % | 34k / 91k, 6 / 15 % |
| 0.15 (kept) | 9.12 / 9.97 | 41 / 57 % | 50k / 73k, 6 / 6 % |

(The second turn's frames all longer: the machine's, the same for each bar.)

The other plays, governed, the two bars turn about play by play (`data/plays/viewer.json`, `tubes.json`,
`cost.json`, `nested.json`, and the census plays to 60 s of the GPU's group: dumas, molar volume, thermometer,
solubility, charles, activity series, ammine). Over the eleven, 56,015 frames: 8.65 ms against 8.55, 44 % over
against 43 %. Marks that moved by more than a millisecond in the first turn were played again, the other bar first:

| mark | 0.25, turn 1 / 2 | 0.15, turn 1 / 2 |
|---|---|---|
| thermometer, waiting | 12.36 / 11.92 ms | 10.82 / 10.17 ms |
| thermometer, acting | 5.59 / 4.97 | 8.91 / 4.84 |
| dumas, waiting | 8.55 / 9.00 | 9.18 / 8.82 |
| activity series, waiting | 8.43 / 5.96 | 6.73 / 5.89 |
| nested, set down | 5.12 / 6.16 | 6.42 / 5.13 |
| nested, whole | 6.16 / 7.96 | 6.08 / 5.98 |
| viewer, rest | 10.97 | 8.32 |

The thermometer's waiting is shorter in both turns (its budget 154k and 169k against 124k and 118k), as fizz's.
The rest change places from turn to turn: the first turn of the thermometer, solubility and charles ran beside a
land train's local checks. No mark is longer in both turns.

What the player sees: the same pictures; a pixel settles over more frames where the budget is lower.

## 4. Tests

- `test_governor.cpp`, new: a steady load whose rays are a fifth of its frame at the ceiling (13 ms + 0.012 a
  thousand points) keeps its cut (a mean budget of 193k, under 0.7 of the ceiling; under a quarter's bar, over 0.8);
  one whose rays are a tenth (13 ms + 0.005) is held at its ceiling. O34's loads as before. Such a load comes to
  where its rays are between an eighth of its frame (a probe's raise kept up to there, Stage 293's) and 0.15 (a cut
  kept down to there): 155k to 191k points.

## 5. Records

The lab is as it was: the governor is the host's frame's, not the lab's state; every digest, record and session as
before.

## 6. Open

- **What the frames ask** (§1): a governor that knew the rays a frame asked (the asks' totals, read back a frame or
  two late without a stall: Godot's `buffer_get_data_async`) could cut from what the frames spend, and judge a cut by
  what it takes from them. Not built: the bar is one constant, and fizz's frames are held by it.
- **Fizz's first seconds**: its frames 8 to 23 ms by turns, the judge's eight frames by chance; its first two cuts
  taken back in most runs.

## 7. Phases

| Phase | What | State |
|---|---|---|
| 434.1 | Why fizz's budget went back to its ceiling (the series, the asks read back) | done (§1) |
| 434.2 | The judge's frames and the bar, turn about on the GPU | done (§1, §3) |
| 434.3 | The bar at 0.15; the test; the other plays | done (§2, §3, §4) |
| 434.4 | The gate; main merged; the look | in progress |
