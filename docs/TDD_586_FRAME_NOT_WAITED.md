# TDD 586: a frame that finds the lab's steps still running waits for none of them

Stage 586 (GAME_SPEC §13.1 "A frame that finds the steps still running"; R-GPU-5, T-GPU-5). The picture and the lab are as
before: the same steps (D1), drawn when they end. TDD 559 §6 and TDD 580 §6 left Open isopycnic's waiting, 7 to 8 % of a 120 Hz
display's refreshes missed whatever the rays' budget: a step of its lab outlasts a frame, and a frame waited for it.

| Phase | What | Status |
|---|---|---|
| 586.1 | Where the frame waits (§1) | Done: the Godot host's files, kept before every frame |
| 586.2 | A frame that finds the steps running gives them its time (§2) | Done |
| 586.3 | The lab's pace kept: what a kept frame gives the steps running (§3) | Done |
| 586.4 | Tests: `test_threaded.cpp` | Done; the branch's CI gate ok on 4647d7db5 |
| 586.5 | The paced census against main (§4) | Done: waiting 1.12 to 0.33 %, stutters 73 to 4 |
| 586.6 | The user's look and sign-off | Signed off (2026-12-20); isopycnic's pace kept as §6's Open item |

## 1. Where the frame waits

isopycnic's waiting at a person's pace (Stage 580's build): the game's own part of a frame on the processor, frame after frame,
0.1 ms then 10.2, 0.1 then 9.5, and so on: every other frame waited some 10 ms. Its step outlasts a frame, so the frame after
the one that launched it finds it running.

The first try kept a frame's time in `Ui::frame` when the steps were still running: nothing changed. Counted inside the game:
by the time `Ui::frame` ran no batch was ever in flight. A tally of who collects the steps named one caller, `Ui::progress`:
before every frame the Godot host keeps its files (the progress, the supplies' pictures, the exports, the authored files),
and the first of them read the lab, so waited for its steps ("the first of these waits for them", Stage 164). That wait is
in every game, at every frame whose steps outlast it; the census showed it where they do.

## 2. A frame that finds the steps running

- **The host keeps its files once the steps have ended** (`cg_ui_steps_running`), or a quarter second late at most. Nothing
  in them is wanted on the very frame.
- **`Ui::frame` waits for none** (`Ui::set_unwaited`, `cg_ui_set_unwaited`; the Godot host asks it, `LAB_UNWAITED=0` off):
  threaded, a frame that finds the steps still running, while nothing on the screen moves by itself (no hand at work, no
  shake, the view still), gives them its time, a quarter second at most, and returns. The picture stands as the lab stood.

isopycnic once each, the rays' governor as main's: waiting 11.5 % of refreshes missed with the frames waiting
(`LAB_UNWAITED=0`), 0.21 % without.

## 3. The lab's pace kept

The first form kept a frame's time for the next frame. The lab then fell behind: at the screen's 50th second it had come to
132,529 of its seconds where it came to 181,862 with the frames waiting. A kept frame launches nothing, so a batch that
ended just after one left the thread idle until the next frame, some half a frame for each 26 ms step.

So a kept frame gives the batch running its time: its ticks (`more_ticks`) and a frame's share of the thread
(`more_frames`), which the thread reads as it goes, and the batch's frame is one of both when it ends (its seconds, what it
asked, its ticks: one frame in the journal). At the 50th second the lab had come to 170,362 seconds, and the experiment's
waits ended within the same tenth of a minute as with the frames waiting (the person's waiting 55 half seconds against 53).

## 4. The census against main

Main at 28317c381 (with Stage 580) against this stage merged with it, eleven experiments at a person's pace, two turns each,
turn about:

| | Refreshes missed, main | this | Half seconds that stutter, main | this |
|---|---|---|---|---|
| acting (95,397 frames) | 0.81 % | 0.71 % | 14 of 1,578 | 8 |
| waiting (97,030 frames) | 1.12 % | 0.33 % | 73 of 1,608 | 4 |

| | acting, main | this | waiting, main | this |
|---|---|---|---|---|
| fizz | 2.03 % | 1.15 % | 0.18 % | 0.16 % |
| molar_volume | 1.24 % | 0.96 % | 0.19 % | 0.25 % |
| isopycnic | 0.89 % | 0.81 % | 10.17 % | 0.17 % |
| torricelli | 0.50 % | 0.72 % | 0.89 % (300 frames) | 0.21 % |
| mixtures | 0.45 % | 0.50 % | 1.17 % | 0.52 % |
| bell_jar | 1.06 % | 0.75 % | 2.67 % | 2.51 % |
| hardness | 1.05 % | 0.95 % | 0.37 % | 0.54 % |
| manometer | 1.43 % | 0.95 % | 4.51 % (300 frames) | 0.67 % |
| precipitate | 1.77 % | 1.35 % | 0.80 % | 0.34 % |
| prepare | 0.28 % | 0.31 % | | |
| standard | 0.85 % | 0.71 % | 0.79 % (300 frames) | 0.06 % |

(Main's acting misses more here than in TDD 580 §4, 0.81 % against 0.48: the machine was busier; the turns alternate.)

**The lab's pace.** Each experiment's person spends the same frames acting and waiting as on main, to the frame, but
isopycnic's: its waits take 3,450 and 3,750 frames where main's take 3,150, its lab 10 to 19 % behind while it runs fast
through a wait (some 2.5 to 5 s of a person's 88). Its step, some 26 ms, outlasts the thread's share of the frames that gave it
their time; the batch then ends, and the thread waits for the next frame to collect it (a frame's views and the tutorial's
following are the screen's). Running on past it would draw the lab a quarter second at a time instead of a step at a time.

## 5. Lessons

- **Count where a wait is before moving it.** The census's frame times and the game's part of the CPU said a frame waited;
  only a count inside the game said which call it was, and it was not the frame.
- **A frame that keeps its time must not leave the lab's thread idle.** What it keeps goes to the steps running, or the
  lab runs slower by as much as the thread waits for the next frame.

## 6. Open

- **isopycnic's lab 10 to 19 % behind while it waits** (§4): the steps could run on while frames give them their time, at
  the cost of the picture drawn every quarter second while they do; or a step that outlasts a frame could be made cheaper
  (the pace sessions' ground).
