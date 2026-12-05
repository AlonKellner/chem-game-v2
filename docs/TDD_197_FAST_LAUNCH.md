# TDD 197: The game opens at once, its optical pass compiled behind it (Stage 197)

The redesign's T-DEV-11 (`docs/roadmap/REDESIGN.md`). The user, 2026-12-04: "running `make run` takes long to open
the game ... much faster after the previous dev efficiency session". **A behaviour change of the Godot host's
launch only**: the lab, its digests, records and formats do not move.

## What was measured (an M3 Pro, Metal; a load of 41 to 50 throughout)

- **`make play-ready`** in a worktree with a warm compiler cache: 32 s; then `make run`'s check holds (0.04 s). The
  main checkout's stamp was never made (its `make run` builds first): what a user waits on is Godot's launch.
- **The launch waited for the optical pass's eight compiles, one after another, on the main thread** (`OpticsCompute::open`
  in `ChemLab::_ready`): the window showed nothing until all were done.

| Launch | The passes (each: the pipeline's compile, Metal's) | To the window's first frame |
|---|---|---|
| Warm (Metal's cache holds the source) | 0.0 s each; all in 1.3 s | 3 s |
| The same, a minute later | the screen's 4.9 s, the beams' 70.2 s, the beams' with groups 126.4 s | 210 s |
| Cold (`LAB_COMPILE_COLD`), one after another | the same | about 210 to 240 s |

- **Metal's cache does not keep a pass here.** The second launch above, a minute after a warm one with nothing
  changed, compiled every pass again. Metal's per-user cache (`$DARWIN_USER_CACHE_DIR/com.apple.metal`) was 2.1 GB:
  its files rotate as they fill (`functions.data` stopped at 750 MB at 15:57 and `functions1.data` began, between
  the two launches), and every worktree's per-pixel source differs a little, each version hundreds of MB of compiled
  passes. Godot 4.7's Metal driver keeps no pipeline cache of its own (`pipeline_cache_create` returns false, its
  binary archive a TODO). So warming the passes in `make play-ready`, as the plan proposed, would seldom reach the
  user's `make run`.
- **Godot compiles a pipeline outside its device's lock** (`RenderingDevice::compute_pipeline_create`: the driver's
  call between two `_THREAD_SAFE_METHOD_` sections; `shader_compile_spirv_from_source` takes none; the device's own
  shader, under the lock, is 0.5 s at most): the long part can run on another thread while the window draws.

## The design

- (Merged with Stage 201: ten passes, its lean beams' two among them, compiled in the order the screen's, the
  corners', the lean beams', the beams', then the groups' three; a rectangle waits for its lean beams' pass too; `plain`
  its own word of the push constant, padded to 128 bytes, as Stage 201 took the spare one for `listed`.)
- **The passes compile off the main thread** (`OpticsCompute::open` makes the sources, the images and the texture,
  and starts the compilers; `compile(pass)` on a compiler thread writes the pass's shader and pipeline, then its flag):
  two threads (`LAB_COMPILE_THREADS`), each taking the next pass in the order the screen's (the screen, a view's change,
  the meter, the exposure), the corners', the beams', the corners' with groups, the beams' with groups. Measured cold:
  all eight at once, the screen's pass came at 20 s instead of 5 and the whole took as long as one after another.
- **The window and the lab open at once.** `ready()`: the screen's passes compiled, so a frame runs; `complete()`:
  every pass. A frame any of whose rectangles' passes (corners and beams, with groups where its body stands in
  another) are still compiling leaves every rectangle to the screen's pass, which takes their pixels too (`plain`, the
  push constant's spare word: the pass compiled without the reading by a pixel's own rays). Each pass compiled, and
  each change of `plain`, starts every pixel's history again. Clear glass shows nothing until its beams' pass has
  compiled: without the reading by its own rays it passes what is behind it.
- **A card says how far on** (`Ui::set_preparing(ready, total)`, `cg_ui_set_preparing`; the host gives it each frame,
  `ChemLab::poll_optics`): "Preparing the optical pass for this GPU: n of 10 passes compiled", over the pass in the
  top bar's free stretch, until every pass is. The screen is the lab's as ever meanwhile.
- **A pass that does not compile** is said (`OpticsCompute::failed`, the host's error, the pass closed), as before.
- **A close while the pass compiles**: Metal's compile cannot be stopped and the device must outlive it. The window
  is minimized and the game quits once the pass has compiled (`ChemLab::quit_game`, after the journal's question and
  the resume point, as before); the passes not yet started are not started (`release`). Done, Metal's cache holds
  them for the next launch while it lasts.
- **The tools that time or picture the pass wait for all of it** (`LAB_COMPILE_WAIT`: `open` returns once every pass
  has compiled; `make screenshots`, `pass-cost`, `prism-shots`; their windowed run's limit 600 s). `optics_running()`
  is every pass compiled, `optics_preparing()` the passes still compiling (the scripts' GDScript budget is full: the
  wait is native).

## Measured after

| Launch (cold, `LAB_COMPILE_COLD`; load 41 to 44) | Time from the launch |
|---|---|
| The window, its frames (145 a second, the display's) | at once |
| The screen's passes but its own (a view's change, the meter, the exposure) | 0.9 s |
| The screen's pass: the picture | 11 to 18 s |
| The corners', the corners' with groups | 5 s, 30 s |
| The beams' (a body read by its own rays) | 160 to 181 s |
| The beams' with groups (a body standing in another) | 261 to 268 s |
| A frame rate under 60 | only for a few seconds after each pass came (every history restarting), never while compiling |
| A warm launch (Metal's cache holds the source) | every pass in 1.3 s, the launch 3 s, as before |
| A close at 3 to 5 s, cold | quit at 13 s (the two passes compiling finished; the rest not started) |

Pictures mid-compile (a flask on the bench, the demo's tutorial): the card at 3, 6 and 7 of 8; the flask invisible
until its beams' pass, then faint as it is. The tools' pictures before every pass is compiled fail O4 as they
should; with `LAB_COMPILE_WAIT` they are as before.

## Tests

- `lab_tests` (`test_ui.cpp`): while the host's pass compiles, a card over the pass says how far on, and the lab works
  meanwhile (a flask carried to the bench); none once every pass is, nor with none given.
- The Godot host's suite as before (headless: no optical pass, its reason given).

## Phases

| Phase | What | State |
|---|---|---|
| 1 | The launch measured: the stamp, the compiles, Metal's cache, Godot's locks | done |
| 2 | The passes off the main thread, two at a time; `ready`/`complete`; `plain`; the card; the close; `LAB_COMPILE_WAIT` | done |
| 3 | The user's launch, played | waiting for the user |

## Open

- The beams' passes compile in minutes cold (Stage 136: one call of the ray's walk where there were several); a pass
  that compiles less (fewer copies of the walk inlined) would bring the bodies sooner. The renderer's track.
- Godot's Metal driver's binary archive (a pipeline cache that would survive the system cache's rotation) is
  Godot's TODO; when it lands, a warm launch would hold across the sessions' churn.
