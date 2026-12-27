# Stage 1653: the game reports its own frame times

The user (2026-12-27) found puzzle 35 slow. Our measurements (8.4 ms a frame at 1920x1080 on the study,
`docs/TDD_1651_P35_FRAME_TIME.md`) do not reproduce it, so the game reports its own frame times at the user's window size
and load.

## What it is

- **F3** shows or hides the corner overlay (off as opened). **F4** writes a file now. A file is also written when the
  overlay goes off, and when the game closes (only if the overlay was ever on and frames came since the last write: a game
  that never showed it leaves no file). Every write is a NEW file; none is written over (one the user has sent stays what it was).
  The corner says `saved: <path>` (the path's tail, its file's name whole) or `not saved: <why>` for 3 seconds after a write,
  the overlay on or off.
  No other key is bound to F3 or F4 (the screen takes Tab, arrows, Enter, Escape, Home, Ctrl+Z, text).
- The corner (bottom right) says: fps over the frames kept; ms mean, p95, max; the window in pixels and the display's scale;
  the machine's load average; this game's own CPU of the last second, as a share of one core. Drawn through the screen (`Ui::paint_frame_log`), found by `Ui::locate("frame_log")`, tested
  natively (`native/tests/game/test_frame_log.cpp`). Off, it adds nothing to the draw list.
- The ring (`lab/frame_log.hpp`, `FrameLog`) keeps the last 600 frames whether the overlay is on or not (a frame costs one
  struct copy), so the file holds what happened before the key was pressed. The host (`ChemLab::note_frame`) gives each
  frame: its delta in ms, `DisplayServer::window_get_size`, `screen_get_scale`, and `getloadavg` read once a second
  and the process's CPU seconds (`std::clock`; each negative where the platform has none). The lab calls no clock and no system: its functions take the numbers.

## The file

`<cache>/chem-game-v2/frame_log/<launch's date and time>_<n>.json` (n the launch's save: 1, 2, ...); on a Mac
`~/Library/Caches/chem-game-v2/frame_log/`. `chem-frame-log/1`:

```
{"format", "stamp" (the name), "frames": n, "launch_s", "stats": {"mean_ms", "p50_ms", "p95_ms", "max_ms", "fps"},
 "window": [w, h], "scale", "load_per_second": [...],
 "seconds": [{"frames", "ms", "load", "cpu_s"} ...],
 "samples": [{"ms", "w", "h", "scale", "load", "cpu_s"} ... oldest first]}
```

`launch_s` is the frames' time since the launch (what the file's place is in the session). `seconds` is a second of frame time
each: the frames in it, their ms, the load at its first frame, and `cpu_s`, the CPU seconds this process used in that second
(the sample's `cpu_s` is the process's counter, all threads, since it began). `FrameLog::parse` reads it back.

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
window's size does not scale the pass; it moves the stretch and the screen's painting.

What each number settles (all per second in `seconds`; `load` is a ONE-MINUTE average, which hardly moves in a file's few
seconds and lags a burst, so it is good for comparing whole files and for saying the machine was busy, not for placing a
burst; `cpu_s` is of this process and moves at once):

- A second whose `ms` per frame is long (`ms` / `frames`) and whose `cpu_s` is LOW (well under 1 of a core): the time is NOT
  in our CPU work. It can be the GPU running the optical pass, vsync pacing (a frame needing 9 ms of CPU shown at 16.7 ms
  reads about 0.54 of a core), or the machine starving the game. With `load` high as well: the machine is the likelier. The file
  alone only narrows it to these; which one it is needs the frame's own phases (the later split) and the GPU's pass ms
  (`make pass-times`).
- Long frames and `cpu_s` HIGH (near a core or more, over the study's): the work is ours (the lab's steps, the scene, the
  painting, the host's own), on this machine's CPU; the split by part is the later stage.
- `window` and `scale` differing between two files of the same play at the same load, the frame time moving with them: the
  window's cost (the stretch and the painting), not a re-traced pass.
- `mean_ms` and `p95_ms` of the user's file against the study's file of the same play (see the 8.4 ms above).
- p95 and max far over the mean: a few hitches, not a steady cost (look in `samples` for where).
- Frames in 16.7 ms pairs: a 60 Hz display's pacing, not slowness.

The user presses F3, plays the slow moment, presses F3 again (the corner says where the file went), and sends that file: a
later save, or the exit's, is another file.

## Tests (Stage 1653, `test_frame_log.cpp`)

The ring's last 600 in order (fewer, exactly, wrapped), the statistics of a known sequence, the file's content and its
round trip (a folder of the test's own under the working directory), the corner's lines, off by default and drawing
nothing, F3 toggling and the drawn text matching the statistics, and a person-paced F3/F4 walk through `Ui::key`: each write a new file, `saved: <path>` said for 3 s (a failure said as
`not saved`), the exit writing only what is new.

No behaviour moves: no golden or record changes. The GDScript budget is untouched (host C++ only).

## Known limits

- After a watched replay or a sleep, frames resume with no `ms` for the gap while the process's CPU counter ran on: the first
  second after it can report a CPU far over its share (the corner's "this game's cpu" too).
- The first second of a file leaves out its oldest frame's CPU (its counter is the reference), so it reads a little low.
- With the overlay on, the saved message does not expire (it expires after 3 s only with the overlay off).
- `load` is a one-minute average; `cpu_s` is `std::clock` (not known on Windows).
