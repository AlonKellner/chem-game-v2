# TDD 516: the runs on the GPU open no window and take no focus (Stage 516)

The user, 2026-12-15: "When sessions perform GPU or Godot based tests or scripts or automations or whatever, an actual
godot window opens up and steals the focus, which could be maddening when I am looking at something else." T-DEV.
**In short:** no behaviour of the lab changes, and no record does. A Godot run by a tool on the GPU never shows its
window and never comes to the front; its pictures and its timings are what they were. `make run` is as it was.

## 1. What was found

- **347 runs held the GPU in the 24 hours to 12-15 16:00** (646 in 72), one every four minutes, most with a window.
  Watched (every application that comes to the front, every window of Godot's on the screen): each comes to the front
  0.1 s after it starts, again as its window opens some 3 s later, and keeps it until it ends.
- Godot draws with the GPU only with a window: `--headless` draws nothing. Godot 4.7 has no option for a window that
  does not come to the front as the application starts.
- A crash brought Problem Reporter to the front too.
- Every windowed run a session made in four days but `make run` goes through `tools/slots.py gpu` (the Makefile's
  targets, `gpu-study`, a script of a session's own).

## 2. The design

- **`tools/quiet_godot.m`**, a library loaded into the real Godot (its signature allows one): the application is none a
  person can switch to (no Dock icon, no menu bar), does not activate, and its window is made and never put on the
  screen. The process is kept from App Nap.
- **The window's picture is drawn to textures of the library's own** (`Unseen`), not the window system's. Without this
  the runs were wrong, and looked right: **macOS gives a window nobody sees its next texture 120 times a second and no
  more**, whatever vsync says, and every mark faster than that read 8.33 ms (below). It is so for a window left off the
  screen, clear, below the desktop's picture, or wholly behind another application's.
- **`tools/quiet_godot.py`** builds it once a version (`~/Library/Caches/chem-game-v2/quiet_godot/`, 1 s) beside a
  `godot` that runs the real one with it. `slots.py gpu` puts that `godot` first on PATH (and as GODOT_BIN where it is
  set, and in place of the real one where the command names it by its path), for all the run starts, a script's own
  `godot` too. A variable alone would not do: the system's `perl` and `sh` let no `DYLD_` variable through.
- The real one's path and name are kept, so its Metal cache is the game's; a headless run is the real one.
- **`GPU_WINDOW=1`** shows the window, to watch a play. Where the library cannot be built the run says so and shows it.

## 3. What was checked

`data/plays/cost.json`, ungoverned, on the M3 Pro, hidden and shown turn about, three turns each (the user away: an
ordinary window in front); the mean of a mark's frames in ms:

| mark | shown | hidden | hidden, the window system's textures |
|---|---|---|---|
| settled | 4.99, 5.17, 5.30 | 5.38, 4.97, 5.17 | **8.33, 8.33, 8.33** |
| carry | 6.33, 6.57, 6.64 | 6.77, 6.21, 6.46 | 8.57, 8.42, 8.44 |
| pour | 19.27, 19.18, 19.13 | 19.32, 19.02, 18.98 | 19.44, 19.04, 19.24 |
| rest | 21.24, 21.06, 21.07 | 21.14, 20.87, 21.12 | 20.93, 20.92, 20.76 |
| stir | 7.35, 7.13, 7.36 | 7.32, 6.75, 7.26 | 9.00, 8.78, 8.69 |
| fast | 7.15, 7.22, 7.47 | 7.42, 6.96, 7.38 | 8.75, 8.66, 8.63 |
| infrared | 8.42, 8.58, 8.82 | 8.70, 8.41, 8.84 | 9.92, 9.58, 9.60 |

- Hidden, every mark's turns overlap the shown ones'. In the same runs the front application changed at every shown
  turn and at no hidden one, and no window of a hidden one was on the screen.
- `make screenshots`, hidden: O4 held, 15 shots, 29 pixels visibly off (38 recorded).
- Flat (`--rendering-method gl_compatibility`): it draws, unpaced. Closed while its passes compile (Stage 197): it ends
  once they have, status 0. A crash on purpose: no Problem Reporter in front; its report is written as before.
- `quiet_godot_self_test` (ctest; on macOS): an application that asks for the Dock, the front and a window on the
  screen, run through a shell and the system's `perl` and by its path, gets none, and takes 240 textures in under a
  second.

## 4. Open

- **516.1** A `godot` with a window started outside `slots.py gpu` still comes to the front: the rule is to hold the GPU
  for one. A run that cannot: `$(python3 -I tools/quiet_godot.py path) --path ...`.
- **516.2** A branch has this once it merges main; until then its runs show their windows.
- **516.3** The timings of before were taken in a window that another could cover, and covered, a mark under 8.33 ms read
  8.33. A light mark's finding from a run someone worked beside is to be timed again before it is built on.
- **516.4** A newer Godot or macOS may ask a drawable something `Unseen` lacks: the run then ends at its first frame
  (`unrecognized selector`), and `GPU_WINDOW=1` goes on without it.
