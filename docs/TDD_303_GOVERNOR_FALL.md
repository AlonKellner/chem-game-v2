# TDD 303: a cut not credited with the load's own fall

GAME_SPEC §12.2 ("The budget is held to what a frame costs"), §18 `O34`; the roadmap's T-GPU-4. A change of the
governor alone (`native/game/include/lab/governor.hpp`, `native/game/src/governor.cpp`). The governor acts only on
the GPU's frames, so every digest, record, session and golden is as it was.

## 1. What was wrong

Stage 293 left this open (TDD 293 §6). When the room's view comes to rest, its pixels start again and a few frames
are heavy, then the load falls by itself. Under Stage 293's rules, on the GPU (`data/plays/viewer.json`, governed,
the frames as `LAB_PLAY_SERIES=1` gives them):

| Frame of the rest | 1 | 2 | 3 | 4 | 5 | 6 on |
|---|---|---|---|---|---|---|
| ms | 34 | 30 | 28 | 26 | 44 | 13 (whatever the budget) |
| budget (thousands) | 300 | 300 | 150 | 150 | 150 | 150, then 122, 150, 188, 234 |

The CPU's part was 10 ms throughout. Two misses halved the budget. The cut was judged by the frames after it,
13 ms, against the 30 before it, and credited with the fall, though the frames were their CPU's part and the host's
own at any budget. The budget then climbed back a quarter at a time and stayed under the ceiling for all 70 frames
of the mark; the pixels settled some 0.2 s later than under the rules before Stage 293.

## 2. The rule

A cut is judged by eight frames after it (Stage 293). Before this stage it was taken back only where it bought
too little (Stage 187, 216). Now, where it bought enough, two more things are asked of the judged frames:

- **Did they fall by all a frame of rays could fall by this cut?** The cut by `c` takes at most `1 - c` of a frame
  that is all rays: the frames before it times `1 - c`.
- **Are they down to their CPU's part?** The median of what each takes past its CPU's part is under a quarter
  (`QUIET`) of what the frames before the cut took past theirs.

Where both hold, the GPU now hides under the CPU, and these frames cannot tell whether the cut or the load's own fall
brought them there. **The budget before the cut is tried again at once**, as a probe (Stage 293's): judged by what
the eight frames after it take past their CPU's part, kept where that does not grow, taken back where it does. A
probe taken back doubles the wait before the next; one kept halves it.

Two things found on the way:

- **Medians, not means.** The rest's fifth frame, 44 ms, lies among the eight judged; its mean read as a GPU still
  busy. The median is the load.
- **A retry is not a raise.** The first build counted the retry as a raise, so the next cut found the raise "soon
  missed" and doubled the wait before kept frames raise again. On the GPU, after a few rests and readings, the room's
  view then stayed at 245,000 points through 150 frames that kept the target. Simulated: a real load's cut, then the
  load gone, back at the ceiling in 208 light frames; after six rests retried, 301 with the retry as a raise, 209
  without.

**Why not a bound alone.** The first cut of the stage took the cut back wherever the frames fell by more than it
could buy of what a frame takes past its CPU's part. The CPU and the GPU run side by side, so that part understates
what rays take: a real cut (32 ms to 17 at a CPU's 10) read as a load's fall, and four of O34's loads failed. Against
a frame that is all rays, the bound holds only where the load fell by more than the cut, and the rest's fall
exceeded it by 16 %: too near to tell from noise. A trial tells them apart.

## 3. Measured on the GPU

M3 Pro, governed, both rules on one build in turns (a temporary switch, `LAB_GOVERNOR_293`, never committed), main
at 67797def (Stages 290, 294, 270, 271 merged since Stage 293 measured):

| Play, mark | Stage 293's rules | Stage 303 |
|---|---|---|
| viewer, rest: back at the ceiling at frame | 30, 37, 46 | 12, 12, 12 |
| viewer, rest: frames under the ceiling (of 70) | 26, 34, 42 | 16, 10, 10 |
| viewer, tenth: frames under the ceiling (of 41) | 38, 38, 38 | 41, 10, 17 |
| viewer, rest: mean frame (ms) | 9.7, 9.8, 9.8 | 9.8, 9.7, 9.9 |
| bench (cost.json), stir: mean frame (ms) | 8.0 | 7.9 |
| bench, stir: frames under the ceiling (of 360) | 61 | 139, every one at 223,000 or more |
| tubing, settling: mean frame (ms) | 7.4 | 7.5 |
| tubes, close: mean frame (ms) | 82.0 | 85.0 |

- **The rest is fixed.** The budget is back at the ceiling a tenth of a second after the cut, every turn, where it
  took a quarter to nearly half a second.
- **Every frame is as it was.** The marks' mean frames are within their runs' spread.
- **Main changed the rest since Stage 293.** Its frames are light again by the fifth frame under both rules (7 to 8
  ms, 13 before Stages 290 and 294), so the settling Stage 293 saw 0.2 s late in the frames' times no longer shows
  there. What the budget's return buys is the pixels' rays: each frame of the rest traces with the whole budget,
  where it had a half to four fifths of it.
- **The stir:** its frames are the CPU's (6 to 10 ms by turns), and cuts of a tenth and their retries move nothing a
  player sees: the mean frame is the same. One run each.
- **The tubes seen close are not this stage's**, and §5 says why their frames are 85 ms.

## 4. Invariants and tests

`O34` gains (e): after a heavy spell, whatever the budget, that ends by itself, the mean budget over the next 60
frames is at least eight tenths of the most that keeps the load that follows (`check_governor`'s `heavy`,
`heavy_ms`).

`native/tests/game/test_governor.cpp`:

- "O34 after a heavy spell that ends by itself": five loads after five heavy frames hold O34: the view's rest, the
  same with its rays costing a little, a bench after a pour, a stir whose rays cost, the tubes seen close. The view's
  rest as measured is back at the ceiling by frame 12 (86 with the cut credited, ≤ 14 held). A steady load whose
  rays cost keeps its cut. Rests retried before a real load's cut slow its climb back by no more than a fifth.
- "O34's self-test": it fires on a governor that credits a cut with the frames' own fall (`Rules::falls` off: a mean
  budget of 176,575 in the 60 frames after the rest, where 300,000 keeps the target).
- Every earlier case of the file still holds (Stages 187, 216, 293).

## 5. Open

- **The stood tubes seen close regressed on main after Stage 293**, under both rules. Every other frame of the close
  mark now takes 135 to 165 ms whatever the budget (41,000 to 252,000 points), the frames between 14 to 30, the CPU's
  part 10 ms. The mark's mean frame was 36 to 37 ms on Stage 293's tree and is 82 to 90 now. Not the governor, and
  not the rays. Main's merges since: 290 (the fitted view), 270, 294 (the room's wall past the zoomed view), 296,
  298, 271; of these 290 and 294 touch the view and its walls. Their session has ended; not bisected. Put to the
  user. **Stage 304 (`docs/TDD_304_TUBES_FITTED.md`):** a closer view, not a slower pass: since Stage 290 every play
  opens fitted, and the play's zoom goes six times past the fit; at the views it played before, its frames are as
  they were.
- The stir's budget is under the ceiling more often (139 frames of 360 against 61, never under 223,000), its frames
  the same. One run each; not explained further.

## 6. Phases

| Phase | What | State |
|---|---|---|
| 303.1 | The cut's frames down to their CPU's part and fallen by all it could buy: the budget before it tried again (medians; a retry not a raise) | built |
| 303.2 | O34 (e) and its self-test; the tests of §4 | built |
| 303.3 | Measured on the GPU: the viewer three turns a rule, the tubes, the bench and the tubing one each | done (§3) |
| 303.4 | The user's look | signed off ("Sign off and land 303", 2026-12-08) |

## 7. For the user's look

`cd /Users/alonkellner/MyDir/Code/Personal/chem-game-v2/.claude/worktrees/stage-242 && make run`: zoom into the room's
view and let it come to rest; the picture settles as it did, the frames as they were. Nothing else should look or
feel different.
