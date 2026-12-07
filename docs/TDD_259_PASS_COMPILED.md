# TDD 259: every pass compiled off the GPU, and what the device takes to compile it

GAME_SPEC §12.3 (The pass's digest); the roadmap's T-REN-LEAN-0, fourth part (the GPU's half begun). No behaviour:
the per-pixel source is untouched, and the host gains one diagnostic line.

Until this stage the shading language's own compiler saw the optical shader only inside a Godot window: a fault it
alone finds (the CPU's builds compile the same source as C++) showed when a person opened the game. Nothing said
what each of the host's thirteen passes holds, and nothing said what a first opening takes to compile, or why.

## 1. What a pass is given, off the GPU

The Godot host gives its device one source a pass: a head, the pass's defines, the per-pixel source
(`native/game/shader/optics_pixel.glsl`) and a tail with the pass's `main`, put together in one statement of
`native/hosts/godot/optics_compute.cpp`. That file is another session's while Stage 253 is open, so the wrapper
stays where it is and `tools/pass_compile.py` reads it as text: the three raw strings, the `Pass` enum, the chain of
`pass == NAME ? "#define ..."`, the groups' sizes. What it does not recognise in the statement stops it (a piece
more, a pass the enum has not, a text gone: `Misread`, with the piece said), so a change of the host's assembly
cannot pass unread.

Two things hold the reading to the host, both on a GPU, both run for this stage:

- `LAB_DUMP_SOURCE=dir` (the one line added to the host, beside Stage 221's `LAB_DUMP_SPIRV`) leaves each pass's
  source as the device is given it; `pass_compile.py --against dir` compares. **All thirteen: the same text.**
- The host's own SPIR-V (Godot's glslang) read by the same counter: **the same functions and the same instructions
  in all thirteen** as Homebrew's glslang 16.7.0 gives (the files differ by 196 bytes, the generator's words).

Each pass is then compiled by `glslang -V --target-env vulkan1.2` (0.1 s a pass). A message's line is said in the
file a person edits (as `ERROR: pass1.comp:LINE (optics_pixel.glsl:LINE): ...`, or the host's file for the wrapper). ctest `shader_compiles` runs it at
every gate, on the Linux and Mac runners too (their setup actions install `glslang-tools` and `spirv-tools`; brew's
`glslang` brings both). With neither tool: skipped on a person's machine, a failure on a runner.

## 2. What a pass holds

`pass_compile.py` reads the SPIR-V itself (no dependency for that): each function, its instructions, its calls.

- **glslang already leaves out what a pass's `main` does not call.** The meter's pass holds 17 functions, the
  exposure's 3, the resample's 47, of the source's 280. The plan (L1) expected the split into modules to stop those
  passes compiling the tracer: they never did, beyond parsing it (0.1 s). **The split is for the people who read the
  source; it buys no compile time.**
- **Written out**: a pass's `main` with every call written out where it is made, which is how the device's compiler
  takes it (TDD 83, 136). Counted on the raw SPIR-V it misleads: the screen's pass came to 1.88 M instructions,
  more than the beams' (1.70 M), and compiles ten times faster. The screen's pass sets `by_beam = false` in a local
  and tests it later; glslang folds a `const`, not a local. So the count is taken after SPIRV-Tools' optimizer has
  carried constants through the locals and dropped the branches they decide (`spirv-opt`: local stores to values,
  `--ccp`, `--eliminate-dead-branches`; no inlining; 0.3 s a pass), and over the blocks a function's first can then
  reach (what follows a `return` is not reached: the lean pass's early returns).

Main at 5c4c0698a (Stages 233 and 248 in), glslang 16.7.0, spirv-opt v2026.4:

| Pass | SPIR-V bytes | Functions | Instructions | Functions `main` reaches | Written out |
|---|---|---|---|---|---|
| SCREEN | 807,832 | 247 | 43,602 | 208 | 466,994 |
| BEAMS | 810,852 | 246 | 43,762 | 246 | 1,563,088 |
| CORNERS | 515,724 | 155 | 28,191 | 155 | 171,902 |
| RESAMPLE | 109,604 | 47 | 5,385 | 47 | 9,733 |
| METER | 31,860 | 17 | 1,144 | 17 | 1,686 |
| EXPOSE | 13,888 | 3 | 212 | 3 | 200 |
| BEAMS_GROUPS | 907,932 | 264 | 49,224 | 264 | 2,030,149 |
| CORNERS_GROUPS | 612,944 | 173 | 33,653 | 173 | 288,667 |
| BEAMS_LEAN | 806,164 | 245 | 43,532 | 168 | 265,593 |
| BEAMS_GROUPS_LEAN | 903,244 | 263 | 48,994 | 168 | 265,596 |
| CORRECT | 602,912 | 178 | 32,631 | 178 | 397,033 |
| CORRECT_GROUPS | 699,992 | 196 | 38,093 | 196 | 513,798 |
| FINISH | 109,096 | 56 | 5,187 | 56 | 11,062 |

`tools/pass_budget.json` holds each pass's instructions and written out, with the tools' versions: over a number,
ctest `shader_compiles` fails and the stage that adds to a pass says so (`pass_compile.py --write`); with other
versions of the tools the counts are held within 2 % (the Linux runners' pass so). It stands beside Stage 242's
`tools/shader_budget.json`, which counts the source's lines for every branch of the preprocessor at once.

What the largest pass is made of (`make shader-profile PASS=BEAMS_GROUPS WITH=1`; "with" is a function's copies
with all they call, so the rows overlap):

| Function | Copies | With all it calls | Of the pass |
|---|---|---|---|
| `beam_read` | 2 | 1,321,334 | 65 % |
| `ray_met` | 4 | 1,121,144 | 55 % |
| `trace_body` | 8 | 830,336 | 41 % |
| `trace_group` | 8 | 814,712 | 40 % |
| `beam_correction` | 2 | 680,506 | 34 % |
| `beam_fan` | 4 | 520,876 | 26 % |
| `inside_medium` | 328 | 389,008 | 19 % |
| `relay_step` | 1 | 381,295 | 19 % |
| `bubbles_seen` | 120 | 232,200 | 11 % |

`pass_compile.py --callers ray_met` says where the four copies come from: `beam_correction` (two, one in each copy
of `beam_read`), `beam_trace`, and `relay_point` (the sensors' displays).

## 3. What the device takes to compile, cold

`make compile-cost` (`tools/compile_cost.py`) opens the game once in a window, time-limited and alone on the GPU,
with a source the device's cache has not (`LAB_COMPILE_COLD`), and reads the host's line a pass
(`LAB_COMPILE_TIMES`). M3 Pro, two compiler threads as the game has, the machine's load about 9 (other sessions'
builds), three runs of the unchanged source:

| Pass | Run 1 | Run 2 | Run 3 | Written out |
|---|---|---|---|---|
| BEAMS_GROUPS | 254.6 s | 207.4 s | 205.2 s | 2,030,149 |
| BEAMS | 172.1 s | 162.9 s | 152.2 s | 1,563,088 |
| CORRECT_GROUPS | 22.9 s | 16.7 s | 19.8 s | 513,798 |
| SCREEN | 18.5 s | 17.4 s | 17.6 s | 466,994 |
| CORRECT | 10.6 s | 10.7 s | 9.5 s | 397,033 |
| CORNERS_GROUPS | 6.0 s | 8.2 s | 6.2 s | 288,667 |
| BEAMS_GROUPS_LEAN | 4.2 s | 4.7 s | 4.2 s | 265,596 |
| BEAMS_LEAN | 3.9 s | 3.9 s | 3.9 s | 265,593 |
| CORNERS | 2.6 s | 2.5 s | 2.4 s | 171,902 |
| the other four | under 1 s | | | under 12,000 |
| **All thirteen, on the clock** | **294 s** | **249 s** | **243 s** | |

- **A first opening has its full beams passes after four to five minutes.** The screen's pass is there at 19 s, the
  lean beams' at 7 s; until BEAMS is built its pixels are drawn without it (Stages 197, 201). TDD 136 measured 2.5 minutes for the whole; the source has grown since (Stages 201, 221, 233, 248),
  and these runs shared the machine.
- **Two passes are 85 % of the compiling** (BEAMS and BEAMS_GROUPS: 427 of 496 s summed in run 1).
- The folded count orders the passes as their seconds do (the raw one did not). Run to run the seconds move by up
  to a fifth with the machine's load.

## 4. What the seconds follow

A count that orders the passes does not say what a change would bring. So the cold compile was run again with one
function at a time returning at once (`make compile-cost STUB=f`: `if (true) { T stub_; return stub_; }` first in
its body, which glslang folds; the picture is not the game's, the seconds are the device's), each beside a run of
the unchanged source:

| Stubbed | BEAMS | BEAMS_GROUPS | All, on the clock | BEAMS written out |
|---|---|---|---|---|
| nothing (three runs) | 152 to 172 s | 205 to 255 s | 243 to 294 s | 1,563,088 |
| `bubbles_seen` (Stage 233's drawn bubbles) | 170.7 s | 212.5 s | 261 s | 1,339,288 |
| `beam_correction` | 56.6 s | 59.3 s | 95 s | 1,116,274 |
| `trace_body` | 53.6 s | 51.2 s | 75 s | 1,198,488 |
| `ray_met` | 59.0 s | 42.9 s | 75 s | 910,660 |

- **The seconds do not follow the size.** A seventh of the beams' pass gone with the bubbles: no second gained. Two
  sevenths gone with `beam_correction`: two thirds of the seconds gone. No power of the count fits the five rows
  (the exponent comes out between 0 and 4). **The count ranks passes and holds growth; a change's gain is
  measured, with a stub, before it is built.**
- **The full passes' cold compile is mostly the corrections' tracing they carry for themselves**: about 100 s of
  BEAMS's 150 to 170 s, about 145 s of BEAMS_GROUPS's 205 to 255 s. Since Stage 221 the correction passes (CORRECT,
  CORRECT_GROUPS: 10 and 20 s to compile) trace a kept beam's corrections apart; the full passes still compile
  `beam_correction` in both copies of `beam_read` for three cases (`params.apart == 0`: the correction pass not yet
  built; a sensor's display; a pixel whose jobs found no room). Without it every pass is built at about a minute
  and a half.
- Stubbing `ray_met` or `trace_body` (all tracing, or all of it inside bodies) brings no more than stubbing the
  corrections alone: what is left of the tracer (`beam_trace`'s copy, the relay's) costs the device little.
- The screen's pass keeps its 17 s without `ray_met` (16.2 s) and loses a third without `trace_body` (12.0 s).

Said to the session that holds `beam_read`, the correction passes and Stage 253 (its design is open now): the
measurement, and that the choice is theirs.

## 5. What this changes in the plan

- **L1 (the source in modules) brings no compile time** (§2): each pass already holds only what its `main` calls.
  It stays worth doing for the reading, after Stage 253.
- **The first opening's minutes are a design question before they are a size question**: whether the full passes
  must be able to trace corrections themselves. That one change is worth more than any merging of call sites in
  L2; it belongs to Stage 253's session.
- **L2's rule changes**: a merge is chosen by a stub's measured seconds (`make compile-cost STUB=`), not by the
  copies' count. The most-copied bodies (`inside_medium` 328, `wall_at` 686, `face_span` 531) are not what the
  device's seconds follow; Stage 247 found the same of the CPU's time.
- Stage 233's bubbles: a seventh of the beams' pass's count and a third of the screen's, no compile seconds seen.

## 6. Phases

| Phase | What | State |
|---|---|---|
| 259.1 | `tools/pass_compile.py`: each pass's source as the host assembles it, compiled by glslang; `LAB_DUMP_SOURCE`, `--against`; ctest `shader_compiles`, `pass_compile_self_test`; the runners' setup | built |
| 259.2 | A pass's SPIR-V read and counted as its device meets it; `tools/pass_budget.json`; `make shader-profile` (`--table`, `--with`, `--callers`, `--stub`, `--define`) | built |
| 259.3 | `tools/compile_cost.py`, `make compile-cost` (`BASE=`, `STUB=`); the cold compile measured, five stubs | built |
| 259.4 | The user's look | signed off by the user on 2026-12-06 ("Sign off and land 259") |

## 7. Tests

- ctest `shader_compiles`: the thirteen passes compile, and each one's instructions and written out are within
  `tools/pass_budget.json`. Run on the Linux runners (`make remote-check`): passes with their versions.
- ctest `pass_compile_self_test`: a made-up SPIR-V module (a branch on a constant, a block after a `return`: neither
  one's call counted; copies multiplied down the calls; who calls whom); not SPIR-V refused; the budget (over,
  another version's slack, a pass more, a pass less); a made-up host read (the texts, the passes, each one's
  defines, a define with a value when not asked, the groups) and a source assembled from it, text for text; a
  compiler's line said in the file a person edits; a stub in a `void` function, in one that returns, in one that
  returns an array, and of a function the source has not; a piece more in the host's statement, a pass the enum
  has not, a text gone, `PASSES` not the count: each stops the reading; and the repository's host read (thirteen
  passes or more, each source with its defines, the per-pixel source and a `main`).
- ctest `compile_cost_self_test`: the host's lines read; the table of two runs (the most seconds first, a pass with
  no name, a run without a pass).
- On a GPU, by hand for this stage: `--against` (the same text, thirteen passes); the host's SPIR-V counted (the
  same counts, thirteen passes); the cold compile three times and five stubs (§3, §4).

## 8. Open

- **The rest of the GPU's half** (the plan's L0), for the next stage of the track: each pass's milliseconds by a
  play's mark (the host prints a line a frame under `LAB_PASS_TIMES`, by no mark), frames timed against a base with
  the shader swapped, O4 with a record, the work counted per function in the source.
- **Why the corrections' code costs the device so much** is not known: stubs say where the seconds are, not what
  the device's compiler does with them. Apple's offline compiler (`xcrun metal`) would say more; its toolchain is
  not installed on this machine (`xcodebuild -downloadComponent MetalToolchain`: a download, the user's to decide).
- The compile's seconds were taken on a shared machine with two compiler threads: a fifth of noise run to run. A
  quiet machine and one thread would rank small changes; these runs only show large ones.
- `tools/pass_compile.py` reads the host's C++ as text. It stops on what it does not recognise, and a GPU run
  holds its text to the host's; the wrapper in files of its own (the plan's L1) ends the need, after Stage 253.
- The counts depend on the tools' versions (2 % allowed between versions). A runner's image with much older
  SPIRV-Tools could fold less and fail the 2 %: the budget would then be re-recorded with a note, not widened.
- Seen in passing, not measured (the governor on, the machine shared): the cost play's `pour` and `rest` marks at
  14.8 and 13.8 ms a frame on main, over the 8.3 ms budget. For the next stage's per-pass timing.
