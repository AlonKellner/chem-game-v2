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

The 8.4 ms a frame at 1920x1080 is the study's figure: `make pass-times` on the study's GPU, nobody playing, the passes
waited for (Stage 1651's note, on its own branch). It is the study's cost of a frame at rest-to-moving marks, not a
display-limited frame (a 60 Hz display shows 16.7 ms whatever the cost).

The optical pass is always traced at 1920x1080 (`OpticsCompute::WIDTH` x `HEIGHT`) and only stretched to the window: so
the window's size does NOT scale the pass. What scales with the window is the stretch and the screen's own painting, which
are small beside the pass. Read the file by what it separates:

- `mean_ms` and `p95_ms` against 8.4 ms, with `load_per_second` low (well under the core count): the same as the study
  means the game is as we measured and the slowness the user sees is the display (see below) or a moment our marks miss
  (look in `samples` for where the slow frames are). Much higher with the load low: the user's GPU or settings are slower
  than the study's; the pass is the cost, whatever the window.
- `load_per_second` over the core count while the frames are slow, the same window and a low load elsewhere in the file:
  the machine, not the game. Frames slow only in the seconds the load is high: load.
- `window` and `scale` differing from 1920x1080 at 1: a window far larger or at scale 2 costs the stretch and the screen's
  painting more (a few ms), not a re-traced pass. A frame time that changes with the window between two files of the same
  play, at the same load, is that cost.
- p95 and max far over the mean, the mean near 8 ms: a few hitches, not a slow pass.
- Frames in 16.7 ms pairs: a 60 Hz display's pacing, not slowness.

So the file separates the pass (slow at a low load, whatever the window), the machine's load (slow where the load is
high), and the window (frame time moving with `window` and `scale` between files, the pass's own part unmoved).

## Tests (Stage 1653, `test_frame_log.cpp`)

The ring's last 600 in order (fewer, exactly, wrapped), the statistics of a known sequence, the file's content and its
round trip (a folder of the test's own under the working directory), the corner's lines, off by default and drawing
nothing, F3 toggling and the drawn text matching the statistics, and a person-paced F3/F4 walk through `Ui::key`.

No behaviour moves: no golden or record changes. The GDScript budget is untouched (host C++ only).
