# TDD 201: A re-colouring's cost on the GPU: the wall kept under a beam, and a lean pass (Stage 201)

GAME_SPEC §12.3 (Beams are kept; The beams' pixels are stepped first by a lean pass), §18 (O35, O36). The roadmap's
T-GPU-4 (Le Chatelier's bath seen close, left by Stage 187) and T-REN-3; R-GPU-5. The user, 2026-12-05: "Governor,
then render scale"; on the approach, "Adaptive grid (Recommended)"; after the study (§1), "Stop; measure the floor
first"; after the floor (§2), "Wall kept as geometry (Recommended)"; after the kept walls (§3), "Add the lean pass to
201 (Recommended)".

## 1. The study: a zoomed view on an adaptive grid (not built)

The plan was a render scale for a zoomed view: trace a lattice of every k-th pixel, fill the blocks found smooth, trace
the rest. `native/tests/game/test_grid.cpp` (`LAB_GRID_STUDY`; it asserts nothing of the picture) holds the truth at
every pixel of a 256 × 256 window over the zoomed bath's densest part (62,000 pixels in bodies) against what a lattice
fills (bilinearly, in linear light, from its block's corners) under each rule for telling a block smooth before its
inner pixels are traced. The zoomed picture has real detail at a pixel's scale: steep colour across each tube, the
wall's ruling refracted through the water. The best rules that stay invisible on the eye metric fill **41%** of the
body pixels (every 4th row traced, none visible) or 53% (every 8th row, one visible): the close-up from some 64 ms to
perhaps 40, not 15 to 20, and on the GPU it needs a lattice pass, a decision pass and a packed pass for the rest. The
user stopped it there: measure what the close-up's cost is made of first.

## 2. The floor: what the close-up costs

On the GPU (M3 Pro, Metal; `make pass-cost PLAY=build/close.json`, `data/plays/tubes.json` up to its `close` mark,
the bath zoomed 1.25⁸). Metal gives Godot's RenderingDevice no timestamps (they read 0), so each pass was timed by
stalling on a small read back after it (`LAB_PASS_TIMES`, in the diagnostics patch
`~/Library/Caches/chem-game-v2/wip/stage-201/diag201.patch`):

| ms a frame, the close mark | screen and corners | beams | meter |
|---|---|---|---|
| a frame of the close-up, rays' budget 1 point | 0.5 to 1.1 | 6 to 8 at rest, ~52 at a lab step | 0.5 |

- **The corners cost about a millisecond.** An earlier reading of 30 ms was wrong: leaving the corners untraced made the
  beams' pass cheaper (stale corners, fewer pixels whose rays had moved), not the corners dear.
- **The beams' pass is the cost: some 120,000 kept beams re-coloured at every lab step.** The tubes' colours change at
  every other frame; their colour tags re-key the bath's pixels (the behind-signature, `SET` z), and each re-reads its
  kept beam's fixed estimate (n = 0: no ray is traced). What a pixel does is small; what the pass costs follows the
  size of its shader (Stage 21): registers, so how many pixels run at once. Of the 52 ms, the fixed estimate's walls
  (`beam_fan`, the wall under a step's footprint) were some 25.

## 3. The wall kept under a beam (O35)

A kept beam's fixed estimate reads the wall under its footprint at every step of every band (`beam_fan`). That wall is
the beam's geometry, the band's place and the wall's table, never a colour. So a kept beam keeps it:

- **Its record grows by a head and 16 vec4s** (`KEPT_WALLS`; `KEPT_GEOMETRY` 41, `KEPT_BEAM` 58, `KEPT_VECS` 59,
  `CG_OPTICS_KEPT_VECS`): its first fixed estimate writes each step's wall in the order read (64 at most; measured, they
  hold 99.7% of the bath's reads; the rest found as ever), and a later one reads them back (`wall_step`).
- **Which steps there are** follows the bands' edges (the light's energy table, the pixel's cuts, the range) and the
  wall's table. Their signature (`wall_signature`: float sums of the cuts, the shares at the band edges and cut points,
  the wall's tag, the range) heads the walls; walls kept for another signature are written again, not read
  (`walls_begin`, `walls_end`). `keep_beam` sets the head to none.
- **What a re-colouring reads is what it would have found**: the same arithmetic, stored. O35 holds it value for value.

On the GPU it bought little: the close-up 55 to 52 ms. The pixels re-colouring did less, but the pass still ran at the
occupancy of its tracer. Hence §4.

## 4. The lean pass (O36)

- **The beams' pixels are stepped first by the per-pixel source compiled with `OPTICS_LEAN_PASS`**: every function that
  traces a ray or reads the wall under a beam afresh (`ray_met`, `beam_trace`, `beam_cut`, `beam_correction`,
  `beam_fan`) is a stub that says the step missed (`lean_missed`) and gives a defined result (a ray that met nothing,
  a beam with every field set). A step that missed writes nothing: its record's writes are held back from the miss on
  (`kept_put`), its state is not stored, and the full pass steps the pixel again. Every choice in a step is the
  pixel's and the frame's, so that is the step the full pass alone would have made. A sensor's display's pixel is the
  full pass's.
- **The pixels left are packed** (`optics_compute.cpp`): the lean pass puts each pixel it leaves in a list (two: the
  passes without groups from the front, with them from the back; an entry a pixel, its record's slot and its
  rectangle; each list's dispatch arguments counted as it grows), and the full pass runs over the lists alone,
  dispatched indirectly (`Params::listed`). Spread over the rectangles, the pixels left put one in nearly every group
  of 64, and a group runs as long as its slowest: without the lists the full pass cost what it cost alone (the
  close-up 57 ms against 55). A rectangle past `RECTS_MOST` is the full pass's over all of it, as before.
- **On the CPU** the lean step is asked at run time (`OPTICS_LEAN_ASKED`, `OpticsFrames::split`): the frames step each
  pixel lean first, and in full where it missed. O36 holds split frames to whole ones, state and colour, value for
  value.
- `LAB_LEAN=0`: the full pass alone, over the rectangles.

**Measured** (M3 Pro, windowed, ms a frame, each pair back to back; the machine's load 10 to 40):

| | full pass alone | with the lean pass |
|---|---|---|
| close, rays' budget 1 point, ungoverned | 52.5 | 13.3 (not reproduced: Stage 221 measures 57 at this commit, `docs/TDD_221_CLOSE_UP_COST.md` §1) |
| settled, the same | 14.4 | 7.2 |
| restart (every history started again), the same | 55.0 | 29.8 |
| settled, governed | 11.6, 11.6 | 7.0, 7.0 |
| restart, governed | 50.5, 46.1 | 31.1, 28.5 |
| close, governed | 53.6, 54.3 | 54.9, 54.9, 28.9 |
| the lean pass alone (the full pass skipped, the picture wrong), close | | 4.5 |

In the close mark the lean pass steps some 125,000 pixels a frame and leaves 18,000 (counted on the GPU with
temporary counters): 9,700 at a wall not in the record (a step past the 64 kept, or a moving estimate's, n > 0), 5,200
at a correction, 3,400 at a beam traced again. Walls kept for another signature: under 1%.

**Found on the way, and gated**:
- *The guard on a missed step's writes was never compiled in on the GPU.* `kept_put` sits in the GPU source's head,
  which comes before a pass's defines, so `#ifdef OPTICS_LEAN_PASS` there was false in every pass: a step that missed
  wrote its record from the stubs' results (a beam of zeros, a walls head over zero walls), and the full pass read them.
  Whole vessels showed black in the demo's screenshots (O4: 7,924 pixels visible at `5_crystals`); the CPU's mirror,
  which defines its macro first, held O36 throughout, and the earlier timing (the close-up "55 to 15 ms") was this
  fault's. Now the guard is every pass's (`lean_missed` is never set in the full pass), and a test
  (`test_lean.cpp`, the heads) fails on any `#if` on an `OPTICS_` define in the heads; it found a second one at once
  (which list a pass's is).
- *A stub's result was a global left unset*: zero on the CPU, anything on the GPU, and a caller goes on with it until
  the step ends (an index among its fields). The stubs now return their functions' own initialised results.

## 5. Invariants and tests

- **O35** (`lab::check_O35`, `test_kept_walls.cpp`): at every pixel whose kept beam is held, the fixed estimate read
  with its walls kept is, value for value, the one with every wall found afresh. A change of colour alone finds no wall
  again (1,792 found settling, none at the change, 552 pixels read); a change of the bands' edges (the light's energy
  spread otherwise) writes them again. Self-tests: a wall changed in a record; walls kept for other steps taken for
  those read now (a signature blind to the light).
- **O36** (`lab::check_O36`, `test_lean.cpp`): frames stepped first by the lean pass are, pixel for pixel, state and
  colour, the frames stepped in full: settled, at a change of colour alone (223 of 552 pixels read stepped lean; the
  rest took corrections that frame), at the light spread otherwise, and every fourth frame of the cost play to its
  rest mark. Self-test: a lean pass whose stub for the wall under a beam does not say the step missed.
- **The heads** (`test_lean.cpp`): the GPU source's heads test no pass's define; self-test: one inserted.
- O4 (`make screenshots`), the GPU's settled picture against the truth: as with the full pass alone, mark for mark
  (the 1 to 8 visible pixels at some marks were there before this stage: the same at Stage 169).
- The grouped passes' list, on the GPU: the nested play (`data/plays/nested.json`, tubes standing in the bath; ungoverned,
  `LAB_SHOTS`), its pictures with the lean pass against two runs without it, beyond the panels: as near as the two
  without are to each other (the close mark's pixels over 8/255: 1,646 between the two without, 866 and 2,128 between
  each and the run with; carried and set down, none over 8 between the run with and the second without). The play's
  pictures follow the clock (a moving view's quiet time), not the pass.

## 6. Open

- **The governor and the close-up**: governed, the close mark varied from 29 to 55 ms between runs of the same code.
  Its frames alternate, a lab step's re-colouring (50 to 70 ms at 150,000 points) and one without (5 ms), and the
  governor lowers slowly (150,000 to 38,000 points over the mark), its cuts judged on frames that alternate. Ungoverned
  at the floor's budget the mark is 13 ms. Stage 187's rules, measured again on the new cost.
- **Pixels standing in another body** (the nested play, grouped passes): no gain there (close 95 against 94 ms).
  Its pixels are not yet counted.
- **What the lean pass leaves**: the walls of a moving estimate (n > 0) are not kept; a fixed estimate past 64 steps
  finds the rest. Either could be kept, at more of the pool.
- Every pass now holds the lists' buffer (33 MB, a pixel's entry for every pixel of the screen).

## 7. Phases

| Phase | What | State |
|---|---|---|
| 1 | The study: a zoomed view on an adaptive grid (`test_grid.cpp`, `LAB_GRID_STUDY`) | done, not built (§1) |
| 2 | The floor measured on the GPU, pass by pass | done (§2) |
| 3 | The wall kept under a beam (O35) | done |
| 4 | The lean pass, its lists (O36), the heads' test | done |
| 5 | The user's sign-off ("Approved, land 201", 2026-12-05) | done |
