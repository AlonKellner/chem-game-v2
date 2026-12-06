# TDD 255: Each side-by-side screen's own optical pass (Stage 255)

The roadmap's T-COM-4, its last part (R-COM-4; `docs/roadmap/COMMUNITY.md`), GAME_SPEC §13.17, §18 O18. The plan
approved 2026-12-06: "two replays across the screen, one transport, ...; each its own optical pass at half the pixels".
Stage 250 drew both screens flat (Stage 244's OFF tier) until Stage 233 (cd) had changed the pass's per-instance images.

## 1. What was there

- **Side by side** (Stage 250): two replays' screens, each shown at half its size, the lab's own pass hidden and not
  run while they are shown; each screen flat.
- **The view** (Stage 42): the scene composed anew at a zoom (`at_view`, the room laid out at the view's scale), held
  by O18 (the view is a similarity) for zooms of 1x and more.
- **The optical pass on the GPU** (`OpticsCompute`): one instance, 1920 x 1080 as constants, its thirteen passes
  compiled on its own threads (Metal's cold compile measured 282 s on main for one instance, Stage 233).

## 2. What this stage adds

| Piece | Where |
|---|---|
| A screen's scene made at its pass's scale: the room, its bodies, the panels and the wall's shapes at `s` of every length of the screen; what is drawn, the pointer, the probes and a supply's picture the screen's own | `Ui::set_pass_scale`, `pass_scale`; `Impl::pass_scale`, `scene_scaled`; `room_now(s)` (`src/ui_compose.cpp`), `at_view(bodies, s)`, `clip_rectangles` (`src/ui_readout.cpp`); the picture's capture at 1 (`src/ui_notebook.cpp`) |
| Each side screen at half, a seek's new screen too | `SIDE_PASS_SCALE` (`side_by_side.hpp`), set in every replay's `prepare` (`SideBySide::open`) |
| O18 at a scale below 1 | `check_O18` (`src/optics_reference.cpp`) |
| The C API | `cg_ui_set_pass_scale`; `cg_ui_optics`' `view`, `view_now` and `room` at the pass's scale |
| A pass at a size of its own, its passes another's | `OpticsCompute::open(source, why, width, height)`, `open_beside(programs, width, height, why)`; `width_`, `height_`, `make_images`; `programs_`, `shader(pass)`, `pipeline(pass)`, `built` delegated; the wrapper's bounds by `imageSize` |
| The Godot host | `side_compute_` (two, 960 x 540, made as the screens show; freed on the render thread, `close_side_passes`), `side_optics_` (each picture, one to one), `side_over_` (`_paint_side_over`: what is drawn over it), `side_optics_frame` |
| A pack's replays compared (Stage 245's rows, `pack:<pack>/replays/<file>`) | `ChemLab::open_comparison_asked`: their text the pack's (`cg_ui_pack_journal`), as a replay of one opens |
| A probe of a pass at fewer pixels | `LAB_PASS_SCALE=s`: the lab's own pass at `s` each way, shown at the top left, its pictures held to the truth on its own pixels (`optics_parity`) |

## 3. Decisions

- **The scene at the pass's scale, not the pass at the screen's.** The per-pixel source's pixels are the screen's (its
  wall's rows, the corner lattice's stride, a kept record's pixel index): a pass at 960 x 540 needs a scene whose every
  length is half the screen's. The view already makes the room anew at a scale (Stage 42); the pass's scale is one
  more factor on it, after the view, so the source is untouched (`tools/shader_budget.json` as it was) and no constant
  in it changes. Only its wrapper's bounds read the pass's own size (`imageSize`).
- **What is drawn stays the screen's.** A side screen is drawn whole by its own draw list, scaled into its half by
  the host; the picture of its pass, made at half each way, sits between the list's two parts one to one. The pointer
  and the probes read the screen's own pixels (a probe's reading is what the room lays out, Stage 42).
- **One compile.** A side pass borrows the lab's compiled passes (their shader and pipeline), and makes its own uniform
  sets over its own images and buffers. A second compile would be minutes more on Metal (cd: 282 s cold a set); the
  passes take any size, their bounds in their parameters. Stage 233's guard holds: a pass not yet compiled is not
  bound (`built` reads the lab's).
- **Its own state.** Each side pass has its own pixels' histories, bubbles' pair (Stage 233), exposure, anchor (a
  replay that zooms resamples as the lab's does) and kept beams. Each side screen is its own `Ui`, so its bubbles'
  phase (`phase_was`) is its own too.
- **Its budget.** A side pass's rays' budget is the lab's governor's by its share of the pixels (a quarter each); the
  lab's own pass waits while the two are shown, so the frame's pixels are half of one full pass.
- **O18 at a scale below 1.** A pass pixel covers n x n of the screen's. Point by point the screen and the pass part
  at every edge finer than the pass's pixels: a ruling line a screen pixel wide lands in one of two pass pixels,
  whole (13 % of the samples apart, all of them beside a line or a rim). The claim held is the one that is true: where
  the n x n screen pixels under a pass pixel bring one light, the pass pixel brings it; and most of the pass's pixels
  are so whole (at least half: the check is not vacuous).
- **No new invariant id.** O18 is the claim "the view is a similarity"; a pass at fewer pixels is the same similarity
  at a scale below 1.
- **The probe, not a play of side by side.** A play cannot make the journals a comparison reads (the golden records in
  `bench/verify/` hold digests, not screens), and the Godot project's GDScript is at its budget (300 lines). The GPU's
  half-size pass is held to the truth through `LAB_PASS_SCALE=0.5` on any play with shots; the side screens' own
  passes are the same code (`open_beside` borrows; the size is the probe's).
- **A pack's replays compare as a folder's.** Stage 245 landed while this stage was built: the library lists a pack's
  replays by name, their text the pack's. The comparison (Stage 249) read a row's journal as a file; it now reads a
  pack's as a replay of one opens (0a asked that 249, 250 and 255 do so).
- **Its claim**, 255, was confirmed by 1f, 0a, 69, 55 and cd.

## 4. Invariants

O18 (Stage 42; Stage 255 at a scale below 1): a pass at half the pixels each way is the same room smaller.
`lab_tests.view` (the acid's bench at 0.5: through the acid and its glass, its rim, beside it on the wall); its
self-test, a pass whose wall stands as far behind as at the screen's own pixels, is found. D26 holds as it was: each
side screen's digest is its replay's at the screen's own pixels (`lab_tests.side_by_side`).

## 5. Measured

The GPU's half-size pass against the truth (O4: the largest difference on the eye metric; the pixels visibly off), on
this machine's Metal, `LAB_PASS_SCALE=0.5 LAB_SHOT_PARITY=1 make pass-cost PLAY=data/plays/viewer.json`, against the
same play at the screen's own pixels:

| Shot | Full pass: largest, visible | Half pass: largest, visible |
|---|---|---|
| viewer-bench | 14, 3 of 15 321 | 9, 1 of 3 987 |
| viewer-flame | 15, 19 of 16 135 | 15, 8 of 4 260 |
| viewer-screen-14x | 4, 0 of 1 768 545 | 3, 0 of 442 416 |
| viewer-screen-tenth | 3, 0 of 1 576 563 | 2, 0 of 394 946 |
| viewer-whole | 13, 15 of 16 135 | 16, 9 of 4 260 |
| viewer-moving-out | 161, all | 194, all |

The half pass is as near the truth as the full one, shot for shot. `viewer-moving-out` is taken while the view moves,
when the pass shows its pixels carried and traces nothing, at either size. The play's frames at half: 5.7 to 8.7 ms
(at full: 6.6 to 7.8 ms; both governed). (`Parameter "t" is null`, six times in each run's headless pass, is main's.)

## Phases

| Phase | What | Status |
|---|---|---|
| 1 | GAME_SPEC §13.17, O18's row | done |
| 2 | The scene at the pass's scale (`Ui::set_pass_scale`), O18 below 1 | done |
| 3 | Each side screen at half; the C API | done |
| 4 | The Godot host: `OpticsCompute` at a size, its passes borrowed; the side passes, their pictures | done |
| 5 | Tests: `lab_tests.view` (O18 at 0.5 and its self-test), `lab_tests.side_by_side` (each screen at half after a seek, D26); GUT `test_two_replays_of_a_level_pack_are_compared_and_watched_side_by_side` (a pack written stored, its two replays compared and watched side by side; it fails without the pack's reading); GPU: the probe's O4 | done |
| 6 | The user plays it | signed off 2026-12-06 ("Approved, land 255 and proceed") |

## Open

- The replays' screens have no supplies' pictures (Stage 250's Open).
