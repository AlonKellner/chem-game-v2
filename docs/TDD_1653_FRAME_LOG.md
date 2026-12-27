# Stage 1653: the game reports its own frame times

The user (2026-12-27) found puzzle 35 slow. Our measurements (8.4 ms a frame at 1920x1080 on the study,
`docs/TDD_1651_P35_FRAME_TIME.md`) do not reproduce it, so the game reports its own frame times at the user's window size
and load.

## What it is

- **F3** shows or hides the corner overlay (off as opened). **F4** writes the file now. The file is also written when the
  overlay goes off and when the game closes (only if the overlay was ever on: a game that never showed it leaves no file).
  No other key is bound to F3 or F4 (the screen takes Tab, arrows, Enter, Escape, Home, Ctrl+Z, text).
- The corner (bottom right) says: fps over the frames kept; ms mean, p95, max; the window in pixels and the display's scale;
  the machine's load average. Drawn through the screen (`Ui::paint_frame_log`), found by `Ui::locate("frame_log")`, tested
  natively (`native/tests/game/test_frame_log.cpp`). Off, it adds nothing to the draw list.
- The ring (`lab/frame_log.hpp`, `FrameLog`) keeps the last 600 frames whether the overlay is on or not (a frame costs one
  struct copy), so the file holds what happened before the key was pressed. The host (`ChemLab::note_frame`) gives each
  frame: its delta in ms, `DisplayServer::window_get_size`, `screen_get_scale`, and `getloadavg` read once a second
  (negative where the platform has none). The lab calls no clock and no system: its functions take the numbers.

## The file

`<cache>/chem-game-v2/frame_log/<launch's date and time>.json`; on a Mac `~/Library/Caches/chem-game-v2/frame_log/`.
One file a launch, written over each time. `chem-frame-log/1`:

```
{"format", "stamp", "frames": n, "stats": {"mean_ms", "p50_ms", "p95_ms", "max_ms", "fps"},
 "window": [w, h], "scale", "load_per_second": [...], "samples": [{"ms", "w", "h", "scale", "load"} ... oldest first]}
```

`load_per_second` is the load at the first frame of each second of frame time. `FrameLog::parse` reads it back.

## How to read it, and what it settles

Ask the user to press F3 at the slow moment (puzzle 35: carrying the balloon or the acid), then F3 again, and send the file
(F4 says, in the corner, where it wrote it: `saved: <path>`, or why not).

What the file holds is whole-frame times (ms between frames), the window, the scale and the load: it does NOT say which part
of a frame was slow (the game's CPU work, the optical pass, the painting), and it cannot tell the pass from the game's own CPU
work. On a slow GPU the governor also cuts the rays to hold a frame near 8.33 ms, so a frame held there says little. It
settles what the file's numbers can: the user's frame time, at which window and scale, under which load. A split by part
(`ui_ms_`, `scene_ms_`, `pass_ms_`, `paint_ms_`, which the host has) is a later stage if this file shows slow frames at a low
load.

The study's 8.4 ms a frame at 1920x1080 (Stage 1651's note, on its own branch) is `make pass-times` on the study's GPU, nobody
playing, the governor off and each pass waited for. Such a frame is longer than a player's (tools/pass_times.py says so) and is
for comparing marks, so it is NOT a baseline for a governed, unwaited frame, which the governor aims at 8.33 ms. Compare the
user's file with a file made the same way here (F3 at the same moment of puzzle 35, on the study, then the same reading).

The optical pass is always traced at 1920x1080 (`OpticsCompute::WIDTH` x `HEIGHT`) and only stretched to the window: the
window's size does not scale the pass; it moves the stretch and the screen's painting. Read two files by:

- `load_per_second` over the core count while the frames are slow, and low where they are not: the machine's load, not the
  game. Frames slow only in the seconds the load is high: load.
- `mean_ms` and `p95_ms` of the user's file against the study's file of the same play: much higher at a low load means the
  user's machine or the game's work on it is slower than the study's (GPU, CPU, or the governor held at a lower level);
  which of these it is, this file does not say.
- `window` and `scale` differing between two files of the same play at the same load, the frame time moving with them: the
  window's cost (the stretch and the painting), not a re-traced pass.
- p95 and max far over the mean: a few hitches, not a steady cost (look in `samples` for where).
- Frames in 16.7 ms pairs: a 60 Hz display's pacing, not slowness.

F4's message (`saved: <path>`, the tail of a long path) is drawn in the corner while the overlay is on; the file's place is
`~/Library/Caches/chem-game-v2/frame_log/` on a Mac whichever way it was written.

## Tests (Stage 1653, `test_frame_log.cpp`)

The ring's last 600 in order (fewer, exactly, wrapped), the statistics of a known sequence, the file's content and its
round trip (a folder of the test's own under the working directory), the corner's lines, off by default and drawing
nothing, F3 toggling and the drawn text matching the statistics, and a person-paced F3/F4 walk through `Ui::key`.

No behaviour moves: no golden or record changes. The GDScript budget is untouched (host C++ only).
