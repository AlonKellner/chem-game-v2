# TDD 422: a body's tags leave out the long-wave rows nothing reads

GAME_SPEC §19 (the performance budget, R-GPU-5: 120 fps), §12.2 (a body's signature and its light's tag), §12.4 (the
long-wave range); the roadmap's T-GPU-5. TDD 412 §1 left ammine's waiting frame: some 12 ms, at its corrections'
budget, 4,098 pixels listed for the full pass a frame.

## 1. What ammine's waiting traces again

`chem_tool study retrace` (every 8th pixel; on the runners), the census play's waiting, a frame:

| | read | full pass | traced again: by rows | restarted |
|---|---|---|---|---|
| ammine | 234.5 | 64.5 | 64.3 | 23.3 |
| activity series | 37.8 | 0.4 | 0.3 | 3.6 |

Every pixel ammine's full pass steps is a kept beam traced again for its rows: a body whose light its legs bring as
light changed its light's tag (Stage 281, `guard_tag`). What moved at every one of its 3,784 waiting frames: bodies
14, 16 and 18's signatures and lights' tags, for their sets' long-wave rows (sets 10 to 12, by at most 6e-6 to 2e-4:
what the liquid holds, the water's share of it, moves at every step); body 5's, for its solid's and liquid's visible
rows (the flask the copper's ammine forms in; its solid's row by at most 0.0075).

A band past 7,000 nm, the long-wave's (`row_at`), is read in the debug infrared view (the room's range 1) and at a
sensor's display (a thermal camera's, Stage 46), nowhere else. In ammine's scene neither is.

## 2. The change

`optics_compose` notes whether anything reads the long wave (`long_wave_seen`: the room's range is the long-wave's, or
a sensor's display is among the bodies). Where nothing does, a thing's signature, a vessel's signature (`IDS` y) and
each body's light's tag (`BUBBLES_DRAWN` w) leave the long-wave rows out; where anything does, they are in, as before.
The rows themselves are as they were: only what a tag is made of. A tag is asked only to change where what it
stands for changes; the long-wave rows stand for nothing a pixel of the visible shows.

`chem_tool study retrace` counts the corrections every pass takes (`OpticsFrames::corrections`): it had summed the
full pass's pixels' alone, none since Stage 407 put them in the lean pass.

## 3. What it does

The retrace study, the waiting, a frame:

| | read | full pass | restarted |
|---|---|---|---|
| ammine | 234.5 → 123.7 | 64.5 → 64.5 | 23.3 → 23.3 |
| activity series | 37.8 → 20.8 | 0.4 → 0.4 | 3.6 → 3.6 |

Bodies 14, 16 and 18's tags no longer move; body 5's still do at every frame (its visible rows), and ammine's full pass
is its.

On the GPU (`make pass-times GOVERNED=1`, the census play, a player's frames; turn about against the tags as before, a
temporary `LAB_422_OLD=1` not kept, two turns each, 13:53 to 14:11), ms:

| | waiting: median | mean | acting: median | mean |
|---|---|---|---|---|
| ammine before | 10.79, 10.69 | 10.92, 10.79 | 2.65, 3.17 | 5.63, 5.94 |
| ammine after | 10.38, 10.25 | 10.81, 10.34 | 6.91, 2.68 | 8.41, 5.78 |
| activity series before | 8.04, 7.97 | 9.04, 8.96 | 2.61, 2.53 | 5.83, 5.80 |
| activity series after | 7.85, 7.92 | 8.63, 8.71 | 2.53, 2.95 | 5.79, 6.29 |

(Ammine's acting 6.91 in the first turn after is one turn's spread: its second 2.68; the acting mark's frames are the
person's carrying and pouring, which this does not touch.)

## 4. Tests

- `test_rekey.cpp`, "a body whose long-wave rows alone moved keeps its tags where nothing reads the long wave, and moves
  them in the infrared view" (Stage 422): ammine's census play to its waiting, 240 frames, played twice: where a body's
  block, its lie and its set's visible rows are as the frame before had them and its long-wave rows are not (236 of
  them), both its tags are kept; in the infrared view, neither is.
- The pass's frames against the commit before (`make pass-ab BASE=HEAD~1 WHOLE=1 PICTURE=1`, 228 marks of 13 plays):
  the nested play's marks from its settling on moved their bits (fewer restarts), no pixel over 1 on the eye metric;
  the bench's infrared mark in single precision, which is not the same from one run to the next of one build (TDD 412
  §7), 13 pixels over 1, none visible (the worst 4.4). Every other mark the same bits.

## 5. Records

No session's, experiment's or verification's record moves: what the lab does is as it was, and the scene's rows too.

## 6. Open

- Ammine's full pass, body 5's: its visible rows move at every step by little (its solid's by at most 0.0075). Is a
  tolerance worth it (a light's tag held while its rows stay within some share of those it was tagged at)? Its most:
  the light's tag with no visible rows in it at all (a temporary `LAB_422_NOROWS=1`, not kept; the picture wrong), turn
  about, two turns each (14:23 to 14:41): ammine's waiting 10.32, 10.25 → 10.11, 10.24 ms (median), 10.44, 10.56 →
  10.20, 10.71 (mean). Nothing: the governor spends what the full pass leaves on the corrections. Not taken.

## 7. Phases

| Phase | What | State |
|---|---|---|
| 422.1 | What ammine's waiting traces again | done (§1) |
| 422.2 | A body's tags leave out the long-wave rows nothing reads; the study's corrections | done (§2, §4) |
| 422.3 | On the GPU, turn about | done (§3) |
| 422.4 | The user's look | |
