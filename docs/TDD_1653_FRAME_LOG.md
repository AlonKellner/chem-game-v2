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

Ask the user to press F3 at the slow moment (puzzle 35: carrying the balloon or the acid), then F3 again, and send the file.

- `stats.mean_ms` and `p95_ms` against 8.4 ms (the study's 1920x1080 figure): the same, and the slowness is not the pass.
- `window` and `scale`: the cost of a pass follows pixels. A window at scale 2 (a Retina 3024x1964) draws 3.2 times the
  pixels of 1920x1080: a frame near 27 ms there at the same per-pixel cost is the pass, and the answer is the window.
- `load_per_second` against the machine's cores: a load over the core count (others running) with the study's window
  size means the machine, not the game. Frames slow only where the load is high: load.
- p95 and max far over the mean, with the mean near 8 ms: a few hitches, not a slow pass (look at where in `samples`).
- Frames alternating near 16.7 ms pairs (`frame-rate-by-mean`) are a 60 Hz display's, not slowness.

So the three causes separate: the pass (frame time follows `window` and `scale` at low load), the window size, the load.

## Tests (Stage 1653, `test_frame_log.cpp`)

The ring's last 600 in order (fewer, exactly, wrapped), the statistics of a known sequence, the file's content and its
round trip (a folder of the test's own under the working directory), the corner's lines, off by default and drawing
nothing, F3 toggling and the drawn text matching the statistics, and a person-paced F3/F4 walk through `Ui::key`.

No behaviour moves: no golden or record changes. The GDScript budget is untouched (host C++ only).
