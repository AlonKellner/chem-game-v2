# TDD 272: each pass's milliseconds on the GPU, by a play's mark

GAME_SPEC §12.3 (The pass's digest); the roadmap's T-REN-LEAN-0, fifth part (the GPU's half: the frames). No
behaviour: the per-pixel source is untouched. The host gains a line where a play's mark changes and a way of waiting
once a frame (both under `LAB_PASS_TIMES` alone), and a play's rows gain each mark's mean frame.

Until this stage the host could say each pass's milliseconds a frame (`LAB_PASS_TIMES`, Stage 221), under no mark,
and `make pass-cost` a mark's frame, by no pass. Which pass a mark's milliseconds are in, whether a change of the
source moved them, and what a piece of the source costs a frame were each a session's scripts, lost with it. The
plan's premise for its later stages, "a pass costs by the size of its code, not by what a pixel does" (TDD 21, 172,
201), had never been tested mark by mark.

## 1. What is timed

`make pass-times` (`tools/pass_times.py`) plays a play in a window, time-limited and alone on the GPU
(`tools/slots.py gpu`), every pass compiled before the play's first frame (`LAB_COMPILE_WAIT`), and reads the host's
lines:

- `PT`, a line a frame: the host ends its compute list after each kind of pass and waits for the device (a four-byte
  read back: Metal's own timestamps read nothing through Godot's device), so a frame's milliseconds come by pass:
  the screen's, the corners', the lean beams', the full beams' (the pixels the lean pass listed, traced), the parts
  apart (the corrections' passes and the finishing pass), the meter with the exposure. And the pixels the lean pass
  listed and the corrections put apart.
- `PM`, new: the play's mark, where it changes (`ChemLab::_process`). A frame under no mark is no mark's; the frames
  after the play's rows are the restart's (every pixel's history starting again).
- The play's own rows (`tools/play.gd`): a mark's frames, its median frame, its worst, and (new) its mean.

Four ways of timing, because the waits are not free (§5):

| | The host | What a mark's number is |
|---|---|---|
| by pass (the default) | the list ended after each kind of pass, each waited for; the governor off | each pass's median milliseconds, and their sum |
| `WHOLE=1` | the list whole, waited for once at its end (`LAB_PASS_TIMES=frame`); the governor off | the list's milliseconds |
| `PLAIN=1` | nothing waited for; the governor off | the frame's own (from one `_process` to the next) |
| `GOVERNED=1` | nothing waited for; the governor on | the frame a player has |

The governor is off wherever a pass is timed (`LAB_GOVERNOR=0`): on, it answers a longer frame with fewer rays, and
the waits would be answered so. `RAYS=n` sets the rays' budget (`LAB_RAY_POINTS`; the host's 300,000).

**Two versions are played turn about** (`BASE=<commit>`: that commit's per-pixel source; `STUB=f,g`: the tree's with
those functions returning at once, Stage 259's stub; three turns each unless `TURNS=`). A version's source is put in
the project's copy and the tree's put back after, whatever happens. A mark's difference is **apart** only where the
two versions' turns do not meet (the least of one over the most of the other) and it is 0.1 ms or more; else
**overlap**: the machine's own spread hides it. A build in the same tree while a run waits writes the tree's source
over the copy: the run sees it and says to run again.

The tables go to `build/profile/pass_times_<play>[_whole|_plain|_governed].json`. `--read LOG` reads kept logs.

## 2. Where a mark's milliseconds are

M3 Pro, main at 2fc819217 (Stage 279), the governor off, 300,000 rays, each pass waited for; a mark's median frame.

`data/plays/cost.json` (the bench: settled, a vessel carried, poured by hand, at rest, stirred, the clock fast, the
long-wave camera):

| Mark | Screen | Corners | Lean | Full | Apart | Meter | Sum | Listed | Jobs |
|---|---|---|---|---|---|---|---|---|---|
| settled | 0.58 | 0.20 | 0.94 | 0.55 | 1.87 | 0.77 | 4.94 | 274 | 4,392 |
| carry | 0.48 | 1.40 | 0.33 | 4.65 | 0.21 | 0.41 | 7.48 | 7,808 | 0 |
| pour | 0.49 | 4.38 | 0.40 | 9.82 | 0.25 | 0.42 | 15.88 | 8,958 | 0 |
| rest | 0.57 | 13.09 | 0.81 | 27.50 | 0.26 | 0.81 | 43.54 | 8,975 | 0 |
| stir | 0.58 | 2.60 | 3.47 | 10.99 | 15.27 | 0.82 | 22.64 | 2,298 | 39,434 |
| fast | 0.58 | 0.26 | 1.81 | 0.88 | 6.34 | 0.82 | 11.57 | 914 | 15,428 |
| infrared | 0.56 | 0.26 | 0.69 | 0.60 | 0.93 | 0.81 | 3.82 | 876 | 14,664 |
| restart | 1.44 | 0.23 | 1.33 | 0.81 | 4.39 | 0.42 | 8.51 | 4,978 | 131,009 |

`data/plays/tubes.json` (stood tubes in a bath: groups):

| Mark | Screen | Corners | Lean | Full | Apart | Meter | Sum | Listed | Jobs |
|---|---|---|---|---|---|---|---|---|---|
| settled | 0.51 | 0.26 | 1.48 | 0.71 | 3.15 | 0.48 | 7.36 | 709 | 13,101 |
| close | 0.52 | 0.33 | 7.72 | 81.70 | 37.28 | 0.53 | 128.18 | 16,851 | 252,391 |
| whole | 0.49 | 0.25 | 1.87 | 0.99 | 5.62 | 0.43 | 9.52 | 3,879 | 67,312 |
| carried | 0.49 | 2.94 | 0.44 | 9.69 | 0.25 | 0.42 | 14.24 | 13,132 | 284 |
| set down | 0.49 | 0.24 | 1.88 | 0.95 | 5.49 | 0.42 | 9.77 | 3,291 | 56,465 |
| restart | 1.01 | 0.24 | 3.28 | 34.02 | 21.48 | 0.43 | 59.15 | 8,000 | 291,826 |

`data/plays/viewer.json` (the spectral viewer and the room's view) and `data/plays/tubing.json` (a tubing chosen
and laid):

| Play, mark | Screen | Corners | Lean | Full | Apart | Meter | Sum | Listed | Jobs |
|---|---|---|---|---|---|---|---|---|---|
| viewer, settled | 0.79 | 0.22 | 0.93 | 0.62 | 2.88 | 0.63 | 6.48 | 914 | 15,093 |
| viewer, carry | 1.60 | 1.60 | 0.31 | 4.31 | 0.25 | 0.52 | 8.54 | 4,658 | 0 |
| viewer, reading | 1.94 | 0.25 | 0.95 | 0.61 | 2.37 | 0.73 | 7.11 | 612 | 10,248 |
| viewer, rest (the room's view) | 5.21 | 0.22 | 0.15 | 0.28 | 0.16 | 1.29 | 7.46 | 0 | 0 |
| viewer, tenth | 2.56 | 0.19 | 0.14 | 0.25 | 0.15 | 1.21 | 4.54 | 0 | 0 |
| viewer, restart | 2.46 | 0.23 | 1.97 | 1.12 | 8.08 | 0.56 | 14.43 | 2,954 | 105,733 |
| tubing, settled | 0.50 | 0.15 | 0.14 | 0.29 | 0.16 | 0.41 | 1.71 | 0 | 0 |
| tubing, settling | 0.50 | 0.38 | 3.06 | 24.93 | 16.86 | 0.53 | 46.07 | 18,199 | 291,184 |
| tubing, tubing | 0.53 | 0.39 | 1.24 | 0.55 | 4.09 | 0.52 | 7.22 | 4,284 | 68,544 |
| tubing, restart | 0.99 | 0.43 | 10.58 | 55.91 | 19.84 | 0.54 | 88.84 | 24,392 | 393,553 |

- **A heavy mark is two passes**: the full beams' (the listed pixels traced: carry, pour, rest, the tubes close, a
  tubing settling) and the parts apart (the corrections: the stir, the clock fast, the tubes close, a tubing
  settling). With something moving in the hand the corners' pass adds a third as much again as the full pass.
- **The passes that step every pixel are small everywhere**: the screen's 0.5 to 0.8 ms (the room's view 5.2, the
  one mark where it is the frame), the lean beams' 0.3 to 3.4 ms on the bench (7.7 with the tubes close), the meter
  0.4 to 0.8 ms. A pass run over nothing takes about 0.15 ms, a wait's own cost (the tubing's settled mark: 0.14,
  0.16).
- A listed pixel costs the full pass about 1.1 µs where bodies stand apart (pour: 9.86 ms over 8,958) and 4.8 µs
  with the tubes close (81.7 ms over 16,851); a correction apart 0.39 µs on the bench (stir: 15.27 ms over 39,434
  jobs) and 0.15 µs with the tubes (37.28 ms over 252,391).
- **The rest mark does not repeat**: 15 to 53 ms across runs of the same source (three turns: 33.56 to 53.39), with
  the same pixels listed every time. Stage 280's session counted the work of two such runs and found it the same to
  the band step (9,997,193) at 41.96 and 36.10 ms: the spread is not the work's (§5). The mark's number is not to be
  compared between versions.
- With the rays' budget at its floor (`RAYS=30000`) the tubes' close mark falls to 30.15 ms (the full pass 1.10,
  the parts apart 9.94) and the carried mark rises to 50.44 (the corners' 11.06, the full pass 36.42): the budget
  moves work between marks, as the governor does.

## 3. Code a frame does not reach costs nothing

The plan stood on "a pass costs by the size of its code, not by what a pixel does": code a frame never reaches was
held to cost 1.5 to 3 ms a site (TDD 21, 172, 201). Tested here on the cost play, whose frames reach neither a
relay nor a tube (Stage 252's coverage: the bench's frames run 5,035 of the source's 6,495 lines), main at
98c64bc3a, three turns each, turn about:

| Stubbed | SCREEN written out | The lean passes | BEAMS | A mark moved |
|---|---|---|---|---|
| nothing | 466,994 | 265,593 | 1,563,088 | |
| `relay_step` | 202,554 | 164,205 | 1,298,648 | none (the screen's pass 0.61 → 0.62 ms, the lean 1.03 → 1.02) |
| `tube_along`, `inside_between`, `metal_reflectance`, `box_meet` | | | 1,450,520 | none |

Every mark of both: overlap (settled 5.56 → 5.18 and 5.33; pour 16.03 → 16.02 and 16.16; stir 22.78 → 22.87 and
22.08; the rest mark moved by its own spread, 15.55 to 35.56 in the unchanged source's three turns).

- **The screen's pass at less than half its written-out size, and the lean passes at two thirds, run in the same
  milliseconds.** On this device and this driver, code a frame does not reach is not paid for by the frame.
- So the plan's L1 and L2 are not frame gains by themselves: with Stage 259 (no compile time from the modules, a
  pass's compile seconds not its size's) **a smaller source is for the people who read it.** What the earlier stages
  measured (TDD 21, 172, 201) was on earlier sources and an earlier system; it is not re-found here.

## 4. What the code a frame reaches costs

The same play, the tree's source, three turns each, each pass waited for; a mark's passes summed:

| Mark | The tree | without `bubbles_seen` | without `beam_correction` | without `ray_met` |
|---|---|---|---|---|
| settled | 5.39 | 5.20 (overlap) | 4.80 (−0.59) | 2.25 (−3.14) |
| carry | 8.25 | 8.23 (overlap) | 8.18 (overlap) | 3.52 (−4.73) |
| pour | 16.19 | 15.77 (overlap) | 16.19 (overlap) | 4.12 (−12.07) |
| stir | 23.15 | 21.68 (−1.47) | 16.97 (−6.18) | 5.21 (−17.94) |
| fast | 11.86 | 11.05 (−0.81) | 8.04 (−3.82) | 2.24 (−9.62) |
| infrared | 3.96 | 4.47 (+0.51) | 2.80 (−1.16) | 2.20 (−1.76) |
| restart | 10.40 | 9.39 (overlap) | 6.01 (−4.39) | 7.49 (−2.91) |

(A stub's picture is not the game's: without the corrections fewer pixels are listed after, without the tracer
none. The numbers say what the device spends in a function and all it calls.)

- **Tracing is nearly all of a heavy mark's passes**: without `ray_met` every mark is 2.2 to 5.2 ms, the floor of
  thirteen passes begun, waited for and stepped over their pixels. Pour falls from 16.2 to 4.1, the stir from 23.2
  to 5.2.
- **The corrections are a quarter to a third of the moving marks**: the stir's parts apart fall from 15.3 to 3.7 ms
  without `beam_correction`, the fast clock's from 6.4 to 4.0.
- **Stage 233's drawn bubbles cost the stir 1.5 ms and the fast clock 0.8 ms** (the lean pass: 3.42 → 2.00 at the
  stir), where no bubble is drawn in this play: the lean pass steps through `bubbles_seen` for every beam's pixel.
  The long-wave camera is 0.5 ms slower without it (more pixels listed: 912 against
  876).

## 5. What a waited number is, and what a player's frame is

The waits are what makes a pass's milliseconds readable, and they change the frame they time. The same plays, the
same source, four ways (a mark's median; the unwaited frames with their mean after the stroke):

| Play, mark | Passes summed | The list, one wait | The frame with those waits | Unwaited frame | A player's (governed) |
|---|---|---|---|---|---|
| cost, settled | 4.94 | 3.84 | 12.2 to 13.5 | 6.55 / 6.07 | 6.55 / 6.05 |
| cost, carry | 7.48 | 6.34 | 15.2 to 16.0 | 6.60 / 6.52 | 6.71 / 6.59 |
| cost, pour | 15.88 | 14.63 | 36.8 to 38.3 | 19.65 / 19.26 | 19.69 / 19.42 |
| cost, rest | 43.54 | 25.21 | 47.7 to 62.8 | 20.13 / 19.43 | 19.95 / 19.70 |
| cost, stir | 22.64 | 21.33 | 29.4 to 30.6 | 7.62 / 6.88 | 7.75 / 7.04 |
| cost, fast | 11.57 | 10.31 | 19.0 to 20.3 | 6.84 / 6.45 | 7.05 / 6.68 |
| cost, infrared | 3.82 | 2.65 | 13.9 to 15.0 | 8.48 / 8.00 | 8.63 / 8.30 |
| tubes, settled | 7.36 | 5.36 | 17.8 to 19.3 | 10.89 / 10.43 | 10.49 / 10.22 |
| tubes, close | 128.18 | 126.29 | 139 to 142 | 125.76 / 117.37 | 94.42 / 98.44 |
| tubes, carried | 14.24 | 13.00 | 26.4 to 27.6 | 13.35 / 14.27 | 13.66 / 14.57 |
| tubing, settling | 46.07 | 50.58 | 48.8 to 54.4 | 45.26 / 48.70 | 9.65 / 11.17 |
| tubing, restart | 88.84 | 88.06 | 90.8 to 92.4 | 87.37 | 19.84 |
| viewer, settled | 6.48 | 5.17 | 16.9 to 17.8 | 8.31 / 8.32 | 8.24 / 8.31 |
| viewer, rest (the room's view) | 7.46 | 5.81 | 16.4 to 16.7 | 6.96 / 12.19 | 7.01 / 11.94 |

- **A wait costs about 0.25 ms of the list each, and the frame around the list far more**: with one wait a frame
  the frame outside the list is 8 to 9 ms at the settled, carry and stir marks, where the whole unwaited frame is
  6 to 8 (the device run dry, the frame's own drawing waited for at the next frame's start). A waited frame's own milliseconds are no player's.
- **Where the device is the frame's bound, all four agree**: the tubes close (117 to 128 ms; a player's 82 to 98
  with the governor's fewer rays), a tubing settling (45 to 51 ms; a player's 10 to 11), the restarts. There a
  pass's waited milliseconds are the frame's.
- **A mark's mean frame is its median** to within a tenth, the zooms, a view's first frames and a tubing's laying
  apart (the viewer's rest: 6.96 against 12.19, its worst 139 ms). The median hides no frame waiting for the device.
- **On the bench no unwaited frame is the pass's on the GPU.** With all tracing stubbed (`ray_met`: the passes
  summed fall by 44 to 92 %, §4) no mark's unwaited frame moves (two turns each: settled 6.50 → 6.65, pour
  19.60 → 19.99, stir 7.63 → 7.59, infrared 8.54 → 8.79). The frames of this play are the game's own on the CPU.
  **Pour and rest, at 19 to 20 ms the play's marks over the 8.3 ms budget, are not the optical pass.** The game's
  thread sampled through the pour (`sample`, 6 s): 40 % of it in `lab::contents::plain_pour` (the tilt of a vessel
  poured by hand, found for the hand's frame and again for the view), 25 % composing the scene for
  the pass (`Ui::optics`: `optics_compose`, and the probes' rays traced on the CPU), 10 % at the side screens, half of that
  waiting for the simulation's thread. For the liquids' track and T-GPU-5, not this one.

**The device's milliseconds for the same work move with how the frames come.** The stir's lists are the same
every run (2,298 pixels listed and 39,434 corrections a frame, to the pixel): while a play runs the host gives
its lab 1/120 s a frame whatever the frame took (`ChemLab::_process`), so a mark's scene is the same frame for
frame at every rate. (Even with the lab's seconds a frame changed, on the CPU's mirror the stir's work stays: the
study at 1/145, 1/33 and 1/15 s a frame, 6.55, 6.45 and 6.46 thousand million instructions.) On the device:

| The stir's frames | The list |
|---|---|
| unwaited, 6.9 ms a frame | inside the frame: 360 frames in 2.5 s, no backlog after |
| waited once, 29 ms a frame | 21.3 ms (the tenth of its frames at 17.7, nine tenths under 25.3) |
| waited once, held to 15 a second (`FPS=15`) | 11.2 ms (9.4, 13.9) |

By pass at 15 a second every pass after the screen's is two to three times shorter at the stir (the full pass
10.99 → 3.34, the parts apart 15.27 → 5.14), and the carry is longer (7.48 → 13.01). The marks where nothing moves
read the same at every rate (settled 4.94 and 5.72 by pass, 3.84 and 4.35 waited once; infrared 2.65 and 2.69; a
tubing settling 50.58 and, held to 10 a second, 49.18). Why is not found (§9). What follows for the tool:

- **A waited mark's milliseconds belong to its run's rate.** They compare two versions played turn about (the
  same rate on both sides) and they say which pass a mark's time is in. They are not what the pass takes of a
  player's frame: that is the unwaited rows, and a stub's or a base's unwaited frames beside them.
- **What of a host's play still reads the machine's clock** is the lab's step budget (3 ms of steps a frame): it
  binds with the clock fast (Stage 280's session: two runs ended a step apart), so the fast mark's scene can differ
  by a step between runs. Its lists were the same in every run here (914 listed; 15,428 to 15,430 corrections).

## 6. What this changes in the plan

- **A smaller source is not a faster frame** (§3). L1 (modules) and L2 (one copy of each large body) are for the
  people who read the source and for the device's first compile where a stub shows seconds (TDD 259); neither is
  owed a frame. L2's merges are kept only where `make pass-times BASE=` shows a mark apart or the source reads
  better at the same bits.
- **Where the pass binds a player's frame** is narrow and already known: bodies close together and nested (the
  tubes close: the full pass 4.8 µs a listed pixel against 1.1 on the bench, a quarter of a million corrections a
  frame), a scene settling after a change, a restart. Stages 221, 248 and 253 worked there; the governor carries
  the rest (a tubing settling: 46 ms ungoverned, 10 governed).
- **On the bench the frame is the CPU's.** The plan's "the plays' marks inside 8.3 ms where the pass is the cause"
  holds already for the cost play's and the viewer's marks; pour and rest are the lab's own frame.
- **Tracing is the pass's cost where it has one** (§4: `ray_met` and all it calls, 55 to 90 % of a heavy mark's
  passes), then the corrections. L4 (work done once a pixel) stays the stage with a frame to gain, measured by
  `STUB=` and `BASE=` before and after.
- **The drawn bubbles' test in the lean pass** (1.4 ms of the stir's lean pass with no bubble drawn, §4) is a
  small sure gain: a pass-wide "no bubble is drawn" before the per-pixel test. Said to the liquids' session.

## 7. Phases

| Phase | What | State |
|---|---|---|
| 272.1 | The host's `PM` line; `tools/pass_times.py`, `make pass-times`: a play's marks by pass, a base's or a stubbed source's turn about, apart or overlap; ctest `pass_times_self_test` | built |
| 272.2 | `WHOLE=1` (`LAB_PASS_TIMES=frame`), `PLAIN=1`, `GOVERNED=1`, `RAYS=`, `FPS=`; a play's rows with each mark's mean; each run's lines kept | built |
| 272.3 | Measured: four plays by pass and four ways; code no frame reaches stubbed; three functions the frames reach stubbed; the stir at three rates, the study at three; the pour sampled | done (§2 to §5) |
| 272.4 | Beside: `shader_compiles` without its tools fails on the gates' Linux runners alone; the Mac runners' `brew install glslang` gone (macOS on CI is main's smoke, Stage 263); `tools/slots.py` takes a Godot by its program, not by a path with "godot" in it | built |
| 272.5 | The user's look | signed off (2026-12-07) |

## 8. Tests

- ctest `pass_times_self_test`: a made-up run read (a frame under no mark is no mark's; a frame run again left out;
  a mark of two words; a mark no pass runs under keeps its place; the frames after the rows the restart's); the
  marks by pass, waited once, and from the rows alone; a row with and without its mean; two versions of three turns
  (apart where the turns do not meet, overlap where they do, or where they differ by hundredths; one turn says
  so); the tables' columns; and **the lines the host and the play's script print are the lines read**: the `PT`
  format in `optics_compute.cpp`, the `PM` format in `chem_lab.cpp` and both rows of `tools/play.gd` are taken from
  the sources and matched.
- ctest `slots_self_test`: a Godot is taken by its program (`godot`, `Godot.app/.../Godot`), not a tool whose
  line names Godot or `--project .../engines/godot`, not a headless one.
- On the GPU, by hand for this stage: every table of §2 to §5 (`make pass-times` with `PLAY=`, `WHOLE=1`, `PLAIN=1`,
  `GOVERNED=1`, `RAYS=30000`, `FPS=15`, `STUB=`), the unchanged source's turns as the measure of the machine's
  spread.
- Every digest, record and session as it was: the per-pixel source is untouched, and the host prints only under
  `LAB_PASS_TIMES`. `tools/play.gd`'s row has one value more (`make pass-cost`'s reading is by eye).

## 9. Open

- **Why the device takes 7, 21 or 11 ms for the stir's same lists** by how its frames come is not found. Not the
  scene (the lab's 1/120 s a frame at every rate, the same lists), not the waits alone (one wait a frame at both of the
  waited rates). The device's own performance states are a guess, untested: nothing here reads them. The I/O
  registry's "Device Utilization %" was sampled beside some runs (by hand, no tool kept): it reads 95 to 99 % through
  the unwaited stir and 60 % through a pour held to 15 a second whose waited list is 16.8 ms of 66.7, so it is not
  a busy time to reckon milliseconds from.
- **One unwaited run of the tubing play read 6.90 ms at three marks and the restart** (the settling's worst frame
  125 ms, the tubing's 1,069 ms) where every other run reads 45 to 50 and 87: not repeated, not explained. A run
  whose marks all read one number is to be run again.
- **The rest mark** of the cost play: 15 to 53 ms for the same lists (§2).
- **Pour and rest at 19 to 20 ms a frame are the game's CPU** (§5): `plain_pour` for the hand and for the view, the
  scene composed, the probes' rays. Said to the liquids' session; no stage of this track.
- **Not built, of the plan's L0**: the work counted per function in the source; O4 with a record (a shot's allowed
  visible pixels kept). The next stage of the track that changes the source owes the second.
- The coverage of Stage 252, read again on main at fb0fc3963 after Stages 233 and 248 changed the source (no doc
  held it): 6,495 lines held, 5,644 run (86.9 %); 5,576 of the 5,883 the frames reach (94.8 %); never run still
  `chord_of_part`, `inside_between`, `tube_normal`, and of the new lines 25 of `bubbles_seen`'s 102. A play with
  drawn bubbles is owed.
- Apple's offline compiler (TDD 259 §8) is still not installed: the user's to decide.
- Two-turn comparisons of unwaited frames come out "apart" by a few hundredths more often than three-turn ones
  would: the 0.1 ms floor is the guard; three turns where it matters.
