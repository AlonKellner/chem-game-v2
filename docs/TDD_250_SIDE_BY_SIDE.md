# TDD 250: Side by side (Stage 250)

The roadmap's T-COM-4 (R-COM-4, R-EXP-5; `docs/roadmap/COMMUNITY.md`), GAME_SPEC §13.17, §18 D26. The user's words
(2026-12-06): "side-by-side replays and comparisons". The plan approved that day: two replays across the screen, one
transport, synced by the lab's clock or by step (the procedures aligned); each its own optical pass at half the pixels.

## 1. What was there

- **The visual replay** (Stage 200), its seeking from saves (Stage 202, D2), its bar and hand.
- **Comparisons** (Stage 249): two runs read by playing them once; their steps aligned (`procedure_alignment`); each
  run's lab clock at moments kept (`RunReading::moments`).
- **The OFF tier** (Stage 244): a screen that composes its own room and draws it flat, with no optical pass.

## 2. What this stage adds

| Piece | Where |
|---|---|
| Two replays on one transport: in step by the steps both took (each stretch the longer's), or by their labs' clocks | `lab/side_by_side.hpp`, `src/side_by_side.cpp`: `SideBySide` (`seek`, `watch`, `set_sync`, `together`, `frame_at`, `ticks_at`, `step_now`) |
| D26 | `side_holds` |
| A replay's bar as the hand alone | `ScreenReplay::set_controls`, `ReplayBar::controls` |
| The frame around the two screens, its transport | `src/ui_side.cpp`; locate ids `side:play`, `side:speed`, `side:sync`, `side:track`, `side:back`; the comparison's `compare:side` |
| The screen in side-by-side: its draw the frame, its optics empty, every press and key its own and none recorded | `Ui::draw`, `Ui::optics`, `Ui::pointer`, `Ui::key`; `Ui::side_screen`, `side_place`, `side_by_side` |
| The C API | `cg_ui_side_screen`, `cg_ui_side_place` |
| The Godot host | `sides_` (two scaled `Node2D`s between the pass and the overlay), `show_sides`, `paint_side` |

## 3. Decisions

- **From the comparison.** Side by side needs what a comparison reads: each run's steps, aligned, and its lab's clock
  at moments kept. "watch side by side" is the comparison's; back returns to it.
- **In step by the steps both took.** Only the alignment's rows that are the same step are kept together; a step of
  one alone, or one for another, is inside a stretch. A stretch lasts as long as the longer run's did, on its screen's
  time; the shorter run plays its own at its pace and waits at the next step. Its frames are spread evenly over its
  stretch's seconds: a frame's length within a stretch is not read (the recorded frames are near 1/60 s).
- **By their labs' clocks**: each run at the first frame from its level's start where its clock reaches the
  transport's. Seeking back starts from the kept moment before the clock reached it (Stage 249's moments), from the
  checkpoint before that (exact, D2), and plays on. At 1x it lasts as long as the longer run's recording did. A run
  that rolled back is followed forward from where it stands; its first frame past the transport's clock from its
  level's start is what D26 holds a seek to.
- **Changing the way keeps the first run where it stands.** Its place is read the other way and the second run is
  brought to it.
- **Nothing of it is recorded.** The player's journal records presses for its replay; a replay of it has no
  comparison open (its library is empty), so presses there would land on the replaying screen. The screen in side by
  side takes every press and key before they are recorded; the comparison stays open under it, as it does in the
  replay.
- **Flat, for now.** Each screen is painted flat (Stage 244's OFF tier: the screen composes its room and draws what
  takes space flat), scaled into its half. Its own optical pass needs a second and third `OpticsCompute` beside the
  lab's, sized to half the pixels; Stage 233 (cd) is changing the pass's per-instance images. The lab's own pass is
  hidden and not run while the two are shown.
- **D26**, claimed with the stage (0a, 1f, 55, cd and 69 confirmed 250 and D26).

## 4. Invariant D26

Two runs side by side are where their transport says. In step by their steps, each is at the frame its stretch maps
the transport's time to: where they begin a step together, each at that step's frame. By their labs' clocks, each is at
the first frame from its level's start where its clock reaches the transport's, or where its level was left. Each
screen's lab is the one a replay of its journal sought there holds (their digests), however it got there: sought ahead
or back, played a frame at a time, or with the other way of keeping in step taken (`lab_tests.side_by_side`: the
comparison's two runs of the dilution, one with an extra step). Self-test: a run a frame off where the transport says,
in step and by clock, is found.

## Phases

| Phase | What | Status |
|---|---|---|
| 1 | GAME_SPEC §13.17, D26 | done |
| 2 | `lab/side_by_side.hpp` | done |
| 3 | The frame around the screens (`ui_side.cpp`), the comparison's "watch side by side", the C API | done |
| 4 | The Godot host: the two screens flat, scaled | done |
| 5 | Tests: `lab_tests.side_by_side` (4 cases: in step, by clock, D26's self-test, at a person's pace), GUT `test_two_replays_of_a_friends_folder_are_compared_and_watched_side_by_side` | done |
| 6 | The user plays it | signed off 2026-12-06 ("Approved, land 250 and proceed") |

## Open

- **Each screen's own optical pass**, at half the pixels, once 233 lands: two more `OpticsCompute` instances (each its
  images and `jobs_` buffer; no static state, as 0a confirmed), their textures placed as the screens are.
- The replays' screens have no supplies' pictures (the comparison's prepare gives the catalogue alone): the cabinet's
  boxes are drawn as the screen draws a box with no picture.
- Pointing at a screen does nothing: neither screen takes input, and the room's view (zoom) is each screen's own as
  recorded.
