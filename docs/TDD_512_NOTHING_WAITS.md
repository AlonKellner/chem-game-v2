# TDD 512: a frame waits for none of the lab's steps

Stage 512 (GAME_SPEC §13.1 "The steps on a thread of their own"; R-GPU-5, the 8.33 ms frame; the user's goal of
2026-12-08, "120 fps if possible"). The marks the census still found over 8.33 ms after Stage 502: demo's waiting,
ammine's, bell_jar's, fizz's.

| Phase | What | Status |
|---|---|---|
| 512.1 | The census on Stage 502's build: what still misses (§1) | Done |
| 512.2 | The cause: the screen waiting for the steps, every frame (§2) | Done |
| 512.3 | Nothing the host asks every frame waits (§3) | Done |
| 512.4 | The lab's view made where its steps run; a supply's once (§4) | Done |
| 512.5 | The screen's list made once a frame (§5) | Done |
| 512.6 | The A/B (§6), the census again (§7) | @@ |
| 512.7 | The user's look | Open |

## 1. The census

`tools/census.py`, every tutorial's experiment for 40 s under the governor, on Stage 502's build (M3 Pro): 365,613
frames, mean 4.2 ms, 87 % within 8.33 ms. Of 137 marks 13 averaged over 8.4 ms, most of them at the display's own
8.33: demo's waiting 10.3 ms, ammine's 10.0, bell_jar's 9.9, fizz's 9.2.

## 2. The cause

demo's waiting, with Stage 496 merged: 9.1 ms a frame, of which the passes waited for came to 4.9 and the host's
counted CPU to 2.8. A stack sampler on the main thread (a second at a time, main's share of a frame):

| What | Share |
|---|---|
| `ChemLab::show_sides` → `Ui::side_screen` → `collect`: waiting for the stepping thread | 34 % |
| the same call's `finish_batch` → `refresh` → `Lab::view`: the lab's view made | 27 % |
| Composing and the passes sent | 12 % |
| The screen painted (twice a frame) and drawn | 14 % |

`show_sides` asks every frame, in every experiment, whether two replays stand side by side (Stage 250), and
`Ui::side_screen` collected the frame's steps before it answered "no". The host asks it right after `cg_ui_frame`, so
since 2026-12-06 no frame painted while its steps ran: Stage 164's thread was waited for at once, and the steps, which
have their 3 ms whoever waits, were the frame's again. The wait was in none of the host's CPU parts, so no census
showed it. Stage 502 took it out for a pair's halves alone.

## 3. Nothing the host asks every frame waits

`side_screen` collects nothing. Two replays are opened and closed on the screen's thread alone, each a screen with a
lab of its own; a pair's halves are faces of the view, which stands until they are done (Stage 502).

With nobody waiting, the steps go on to the thread's most (6.2 ms of a 120 Hz frame, not 3): a clock that a heavy
moment slowed keeps more of its speed.

## 4. The lab's view made where its steps run

Not waited for, the steps are collected as the next frame begins, and the view is made then, on the screen's thread:
demo's frame 4.3 ms of the game's (§6, "asked"). Two parts of it were not needed:

- **A tutorial's batch makes a view after each of its pieces** (Stage 164), for what the tutorial would make of it, and
  threw it away. The last is kept for the screen. Where none was made (no tutorial; a pair's ideal lab), the thread
  makes it once its steps end. The thread's most counts the views' time, as long as the last took, so the screen does
  not come to wait for one. The screen takes a view by its lab's stamp: a lab changed since has another, and its view
  is made as before.
- **A supply's view** (demo's cabinet) was made again in every view, from a template that never changes once built
  (Stage 188). It is kept with the template: a copy of it since.

The same bits: the view is the same function of the same lab.

## 5. The screen's list made once a frame

The host painted the whole screen twice a frame, for what lies under the pass and for what lies over it, and drew half
of each (Stage 502's Open). The list made for the first is read for the second, which is drawn next. Each of two
screens side by side has its own.

## 6. The A/B

Three builds turn about, two turns, 60 s a play, the governor on, other sessions at work (M3 Pro). Each waiting's mean
frame, ms, and each turn; the game's part of the CPU beside it:

@@TABLE

@@ONCE

## 7. The census again

@@CENSUS

## 8. Tests

- `test_threaded.cpp`: a host asking each frame whether two screens stand side by side waits for none of the frame's
  steps (`Ui::waits`); it waited once a frame before.
- `test_threaded.cpp`: none of a frame's views is made on the screen's thread (`Ui::views_made`), with a bench, a pair
  and a tutorial; the text and the optical scene are those of a screen with no thread.
- As they stood: the threaded screen's scene frame by frame against the unthreaded one's, the experiments followed to
  the same digest (Stage 164).

## 9. Open

@@OPEN
