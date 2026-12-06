# TDD 242: The optical pass measured (Stage 242)

The roadmap's T-REN-LEAN-0; GAME_SPEC §12.3 (The pass's digest). The user's words (2026-12-06): "The spectral
rendering shader is becoming too heavy, both in code and execution. Please plan a refactor of the spectral rendering
code to make it more efficient, compact, optimized and lean. Include an extensive profiling of it, and any other type
of test you think might be necessary." The plan they approved the same day has six stages (T-REN-LEAN-0 to 5,
`docs/roadmap/ROADMAP.md`); this is the first: what the later ones are measured by and held to. It changes nothing
of the per-pixel source.

Signed off by the user on 2026-12-06 ("Sign off and land 242") as it stands: the phases that wait for Stages 221 and
233 to land (§4: 242.2, 242.6b, 242.7, 242.8) go to a stage after this one, its number claimed at its start.

## 1. What was there

- **The source**: `native/game/shader/optics_pixel.glsl`, 8,001 lines, 264 functions, compiled whole into each of
  the GPU's ten passes and three times for the CPU (double with groups, single, double without groups).
- **Nothing held a change of it to "no picture moved"** but the tests of its properties (O7, O9, O12, O15, O16,
  O35, O36 and the comparisons with the truth), which hold a picture to what it should be within a tolerance, not a
  build to the build before it. O4 holds the GPU to the same source in double, so a mistake both share passes it.
- **Its cost on the CPU was counted** (`OpticsFrames::rays`, `corrections`, `walls`, `lean`) but printed only under
  `LAB_RAY_STATS`, per test.
- **Stage 221** (another session's, in work) has the GPU's per-pass times, the passes' SPIR-V written out, and found
  that the zoomed bath's 57 ms is a few pixels' serial correction rays and not the size of the code (cutting the full
  pass's Metal code from 3.6/2.72 MB to 2.30/1.77 MB moved no time). It keeps those diagnostics and that fix.

## 2. What this stage adds

| Piece | Where |
|---|---|
| A sample's pixels as the frames left them, bit for bit (state and colour), in 32 hex digits; the colours given too | `lab/pass_digest.hpp`, `src/pass_digest.cpp`: `optics_frames_digest` |
| Eight plays through the pass's frames in double and single, the lean step first; a line a mark: digest, pixels read, rays, corrections, walls, lean | `chem_tool study pass` (`hosts/headless/pass.cpp`) |
| A run's colours kept, and held to another run's on the eye metric | `--dump DIR`, `--against DIR`, `--within X` |
| Two commits held to each other: same bits, same picture, or another | `tools/pass_ab.py`, `make pass-ab BASE=...` |
| The source's size held, and what it is made of | `tools/check_shader_budget.py`, `tools/shader_budget.json`; ctest `shader_budget` |
| The instructions a mark's frames retired on the CPU, in the study's lines; the new side's as a part of the base's, with the verdict | `lab/work.hpp` in `pass.cpp`; `pass_ab.py`'s work line |
| A pixel begun as a GPU's invocation begins: the source's per-thread globals as declared | `OpticsFrames::fresh`; `globals_fresh` in `optics_pixel_host.inc`, its statements from `native/cmake/optics_globals.cmake`; `--fresh` |

Choices:

- **No record in the repository.** A stored digest would bind only on a machine with the recording machine's sine
  and exponential (the lab layer uses the system's), and would move with every stage that composes a scene
  otherwise. Both sides are made on one machine at the time of asking.
- **The base's shader in this tree** is the default base, so the host, the composer and the data are one and only
  the source differs. `--whole` builds the base as its commit has it, for a change that moves the host's side too
  (a kept record's size).
- **Outside the renderer's key.** The digest is in a header and a file of its own (not `optics_*`), so no supply's
  picture is captured again for it. Phase 242.5 does move the key (it is in the CPU's host of the source and the
  frames' face): every supply's picture is captured again once, each the picture it was.
- **A global is its initialiser, not garbage.** Every per-thread global of the source has an initialiser today, so a
  GPU's invocation begins with those values; what the CPU's builds do otherwise is keep the last pixel's. The mode
  resets to the initialisers, and a global declared without one is refused (the build's generator, and
  `shader_budget`): that is the case that is garbage on the GPU.
- **The frames, not the host's resampling.** A play's zoom changes every pixel's key and the frames start again; the
  carrying of a state across a view's change is O20's.

## 3. What was measured

`chem_tool study pass` on main's source (M3 Pro, 2026-12-06): 8 plays, 80 marks, 1,339 frames of the pass, about
70 s of CPU (some 85 s on the clock at 6 threads). Run twice: all 160 lines the same, line for line (but for the
instructions' count, added after: below).

| Play | Marks | Frames |
|---|---|---|
| bench (`cost.json`) | 10 | 344 |
| tubes | 12 | 225 |
| nested | 12 | 164 |
| mercury | 9 | 88 |
| thermal | 11 | 123 |
| viewer | 15 | 121 |
| layers | 6 | 187 |
| prism | 5 | 87 |

**A run was not the run before it at first**, in seven of the eight plays (all but the bench): a view rests
`Ui::VIEW_QUIET_MS` of the machine's clock after a zoom and a hand moves in screen time, so a play's marks took
other frames at each run (tubes' mark 4: 11 frames, then 8, then 10). I had checked the bench play alone. The
study's screen now has a clock of its own that counts the play's frames (`Ui::set_clock`, a 120 Hz display's), and
every play repeats. The trials below were on the bench play, which repeated before and after.

**The source reads nothing another pixel left** (`--fresh`, phase 242.5): with every corner and pixel begun with the
source's 31 per-thread globals as they are declared, as a GPU's invocation begins, all 160 lines are the lines
without it: the same bits in double and in single precision at every mark of every play.

`make pass-ab BASE=HEAD ONLY=bench PICTURE=1`, the gate tried on three sources (the bench play: 20 marks, 32,400
sampled pixels each):

| The source | Verdict | What it printed |
|---|---|---|
| As committed | same bits | every digest the base's |
| `row_at`'s interpolation written `a + (b - a) f` for `a (1 - f) + b f` (equal, other rounding) | same picture | bits moved from the first mark on; 300 to 368 pixels of a mark not the same bits, none over 1, the worst 0.52; six rays more of 584,349 in single precision |
| `row_at`'s value times 1.2 | another (it fails) | 7,901 pixels over 1, the worst 90.7, up to 27 of a mark visible |

So an equal rewrite of one line moves a moving frame's pixel by up to half a unit of the eye metric: the threshold of
1 has room for it, not much more. A stage that rewrites much arithmetic at once will want its changes held one at a
time.

**The work on the CPU** (phase 242.6's first half): the instructions each mark's frames retired, counted around the
frames alone (`lab/work.hpp`; a frame here is 32,400 sampled pixels, every eighth across and down). Two runs of the
bench play differ by 0.2 % of a mark's count at most (0.19 % the worst of 20 lines), so a play's total says a
change of one part in a hundred or so. In single precision, as the GPU's arithmetic:

| Play | Frames | Instructions a frame (millions) | Double's over single's | Rays a frame | Corrections a frame | Its costliest mark (millions a frame) |
|---|---|---|---|---|---|---|
| bench | 344 | 132 | 1.084 | 1,699 | 373 | pour (214) |
| tubes | 225 | 186 | 1.093 | 1,592 | 802 | close (426) |
| nested | 164 | 170 | 1.078 | 3,473 | 89 | close (488) |
| mercury | 88 | 135 | 1.071 | 1,852 | 781 | its first frame (348) |
| thermal | 123 | 232 | 1.112 | 1,906 | 428 | rest (985) |
| viewer | 121 | 428 | 1.166 | 2,956 | 435 | rest (2,054) |
| layers | 187 | 61 | 1.076 | 373 | 252 | its first four frames (176) |
| prism | 87 | 182 | 1.360 | 13,331 | 2,912 | prism (280; the three frames after it 287) |
| all | 1,339 | 175 | 1.124 | | | |

(**Corrected by Stage 247**, `docs/TDD_247_PASS_CPU_PROFILE.md` §4: these frames hold four corners of the lattice a
sampled pixel where a whole screen holds one, and 43 % of the frames' time as taken is the corners'. A whole
screen's cost a pixel is about a third lower than the numbers here, and the "1,400 instructions a pixel" below is
for a good part the corners'. The work the counters did not account for is shading without a beam and `path_of`.)

What it says, and does not:

- **A frame that traces almost nothing still costs 45 to 57 million** (mercury settled and zoomed, the nested
  bodies settled, layers stirred: under 600 rays a frame): some 1,400 instructions a pixel a frame for a pixel that
  only reads what it has. The plays' mean is 175 million, 5,400 a pixel a frame.
- **The counters the frames keep do not account for it.** A straight line through rays, corrections and frames
  leaves half of the marks' variance unexplained, and the viewer's marks after its zoom retire 425 to 474 million a
  frame with no ray and no correction counted. Which functions that work is in is what the per-function counters
  (the rest of phase 242.6) are for.
- **The costliest frames are the room's view and the long-wave camera at rest** (2,054 and 985 million a frame, with
  some 20,000 pixels read a frame), four to ten times a bench frame.
- These are the CPU's instructions for the CPU's build of the source. They rank what a pixel does; a GPU's
  milliseconds are also latency and lanes (Stage 221's finding), and are measured there (phase 242.7).

`make pass-ab` prints the new side's work as a part of the base's with its verdict, and a play's where it is more
than 0.5 % from the base's: what a change of the source costs or saves a pixel, at every A/B, without a GPU.

The source's size, counted from its text (`tools/check_shader_budget.py --print`, `--table`): 6,540 lines of code,
264 functions, 31 per-thread globals. With every call written out where it is made, as the device's compiler writes
them (every branch of the preprocessor counted, so the most a pass could hold):

| Entry | Lines written out |
|---|---|
| `step_pixel` (a pixel's step) | 1,071,844 |
| `relay_step` (a sensor's display) | 39,964 |
| `corner_step` (a corner of the lattice) | 34,426 |

Stage 221 counted 1,095,480 in the device's own MSL for the beams pass with groups: the text's count is the same
size by another road, and needs no GPU. What the million is made of (copies, own lines, their product):

| Function | Copies | Lines | Comes to |
|---|---|---|---|
| `wall_at` | 4,072 | 26 | 105,872 |
| `inside_medium` | 2,196 | 29 | 63,684 |
| `face_span` | 3,164 | 20 | 63,280 |
| `path_along` | 2,412 | 26 | 62,712 |
| `wall_of` | 51,808 | 1 | 51,808 |
| `tube_medium` | 2,412 | 15 | 36,180 |
| `row_at` | 3,208 | 10 | 32,080 |
| `trace_one` | 72 | 330 | 23,760 |
| `torus_meet` | 216 | 103 | 22,248 |
| `trace_group` | 36 | 484 | 17,424 |

The large functions are called from few places each (`ray_met` 5, `trace_group` 3, `inside_medium` 9, `wall_at` 5):
the copies are those few multiplied down the calls above them. So the lever is the calls near the top (`ray_met`'s
five, `beam_means`' three, `beam_read`'s three), not the leaves. (The copies here count CPU-only callers and both
sides of every `#ifdef`, so they are above the device's: `inside_medium` 574 there.)

## 4. Phases

| Phase | What | State |
|---|---|---|
| 242.1 | The digest, `chem_tool study pass`, `tools/pass_ab.py`, their tests and docs | built |
| 242.2 | Every pass compiled off the GPU (`glslang`), on the runners too: ctest `shader_compiles` | a later stage (the wrapper's text is a C++ string Stage 221 edits) |
| 242.3 | A ratchet on the source's code lines, functions, per-thread globals, the large functions' call sites and each entry written out: ctest `shader_budget` (`tools/check_shader_budget.py`, `tools/shader_budget.json`) | built; each pass's SPIR-V size with 242.2, a later stage |
| 242.4 | The sizes: each function's copies under an entry, from the source (`check_shader_budget.py --table`) | built from the source; per pass from the device's SPIR-V and MSL, and the large structs' scalars, open (Stage 221's `LAB_DUMP_SPIRV`) |
| 242.5 | Frames whose corners and pixels each begin with the source's per-thread globals as declared, as a GPU's invocation does (`OpticsFrames::fresh`, `chem_tool study pass --fresh`; the statements written from the source at build time, `native/cmake/optics_globals.cmake`); a global with no initialiser stops the build and fails `shader_budget` | built |
| 242.6 | The pass's CPU instructions a mark in the study's lines, and as a part of the base's in the A/B's verdict | built |
| 242.6b | The work per function on the CPU (bands, `liquid_at`, `wall_at`, `inside_medium`, bodies scanned) in the study's lines: counters inside the source | a later stage (after Stages 221 and 233 land: it edits the source they edit) |
| 242.7 | On the GPU, after Stage 221 lands its per-pass times: `make pass-profile` (A/B a base, turn about), `make pass-ablate` (a feature compiled out at a time), `make compile-cost`; O4 with a record a shot | a later stage |
| 242.8 | The GPU's profile written; the later stages ranked by it | a later stage; what was measured without a GPU is §3, and the user looked and signed off on it |

## 5. Tests

- `lab_tests.pass_digest.1`: the same frames made twice and read twice are one digest; single precision is another;
  **it fires** on a scene whose bodies' light is changed in its last place (one float up); two sets of frames agree
  through a vessel carried.
- `lab_tests.pass_digest.2`: frames with the globals fresh are the frames that keep them, digest for digest, in
  double and in single precision, from the bench settled through its carry, pour and stir, with the same rays and
  lean steps; **it fires**: frames whose pixels each begin with the range fixed on the long waves (as a sensor's
  display leaves it for a while) are another picture, and are the same picture again once the globals are fresh.
- ctest `shader_budget`: no count over its number in `tools/shader_budget.json`; `shader_budget_self_test`: **it
  fires** on a copy with a function and a call of `ray_met` more (lines, functions, the call's count), a comment or a
  blank line is no code, a count with no number is said.
- ctest `pass_ab_self_test`: the verdict's rules on made-up runs (same bits; bits moved within and beyond the
  threshold; runs with other marks, or no colours compared, are not comparable; the work said as a part of the
  base's, a play's only where it is over 0.5 % apart, and not at all where a side counted none).

## 6. Open

- The plain build (no `OPTICS_GROUPS`) has no frames of its own, so it has no digest; its walk is held ray by ray
  to the reference's by `test_walks.cpp`.
- The GPU's own bits are not in this: a change is held on the CPU's two arithmetics, and O4 holds the GPU after it.
