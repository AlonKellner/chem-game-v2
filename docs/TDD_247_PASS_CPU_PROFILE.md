# TDD 247: Where the pass's time goes on the CPU (Stage 247)

The roadmap's T-REN-LEAN-0, second part (the first: Stage 242, `docs/TDD_242_PASS_MEASURED.md`); GAME_SPEC §12.3
(The pass's digest). The user's words (2026-12-06), on what to do after Stage 242: "Go, start the fix stage and the
profile together". Two things, neither of which touches the per-pixel source:

1. **A fix of Stage 242's generator**: a per-thread global declared under a condition of the preprocessor is set
   under the same condition.
2. **A profile of the pass on the CPU by the source's functions**: which of them the time is in, play by play.

The third thing asked for when this stage was proposed, the Godot suite's test that failed main's verification at
2390bc2fb, is Stage 246's (another session's, already written when this stage began): not here.

**Every digest, record, session and picture as it was.** The renderer's key does not move (no file of it is changed).

## 1. The fresh globals under their conditions

Stage 242's `native/cmake/optics_globals.cmake` wrote a statement for every `OPTICS_THREAD` declaration of the
source, whatever `#ifdef` it stood under. Stage 221's session met it on merging: its counters were declared under
`#ifdef OPTICS_COUNT_ASKED`, the generated list named them in every build, and a build without them did not
compile. It declared them in every build to get by. (`lean_pass`, declared in an `#elif` since Stage 201, compiled
only because every CPU build happens to define that branch's name.)

Now the generator reads the source's conditional lines too (`#if`, `#ifdef`, `#ifndef`, `#elif`, `#else`,
`#endif`) and writes around each statement the conditionals its declaration stands in: the `#if` with every `#elif`
and `#else` before the declaring branch, nested ones nested. A conditional that holds no declaration is not
written. What it writes for the source today:

```
wall_base = 0;
#if defined(OPTICS_LEAN_PASS)
#elif defined(OPTICS_LEAN_ASKED)
lean_pass = false;
#else
#endif
lean_blind = false;
```

One limit, said in the generator: the statements are read after the source, so a condition must be a build's own
name (one the host defines), not one the source defines or takes away on its way. Every condition around a global
today is a build's own.

## 2. The profile

`make pass-cpu-profile [ONLY=viewer] [TOP=25]`:

- **A tree of its own** (`native/build-prof`, `-DCHEM_PASS_PROFILE=ON`): `optics_single.cpp` compiled with
  `-finline-hint-functions`, so only what is marked inline is put in line. The arithmetic's helpers (a float's
  operators, the vectors') are marked; the source's functions are not, and stay functions a sampler can name. No
  build that is played or tested is changed.
- **The study on one thread, one arithmetic**: `chem_tool study pass --only PLAY --build single` (`--build` is new:
  single precision alone, as the GPU's arithmetic), `LAB_THREADS=1`.
- **The system's sampler** (`sample`, macOS) two seconds at a time while the play runs. (Asked to sample until the
  play ends, it leaves no report at all: found by trying.) A play's last part, under two seconds, is not sampled.
- **`tools/pass_profile.py`** reads the call trees. A sample is given to the nearest function of the source above
  it: **own** is a function's own text and what it calls that is not the source's (the helpers, the system's sine);
  **with** is it and everything it calls. Shares are of the samples inside the frames; a thread waiting in the
  kernel is not counted. Each play's table goes to `build/profile/cpu_<play>.json`, the last report beside it.
- **The ordinary build beside it** (`--plain`): the same play's instructions in both builds, so the bend of
  keeping functions apart is said with every table.

### A corner's samples are weighed a quarter

The first run said the corners' pass (`corner_step`) was 43 % of the frames. It is not. The study's frames are a
sample of the screen, every eighth pixel across and down, and each sampled pixel has its four corners of the
lattice to itself, where a whole screen has one corner a pixel. The frames' ray counter already counts a corner's
rays a quarter for this (`optics_pixel_host.inc`); the profile now does the same with a corner's samples, and its
first line says both numbers. **Stage 242's instruction counts are not weighed so** (§4).

## 3. What was measured

M3 Pro, 2026-12-06, main at 1db47719f (Stage 221 landed: the parts read apart), every play, single precision,
18,052 samples inside the frames after weighing. The profiled build retires 1.27 to 1.51 times the ordinary
build's instructions, so small functions called often (`wall_of`, `row_at`) weigh more here than in the build that
is played: read the table as a ranking, and "with" as surer than "own". The whole run takes 148 s. Run twice, no
function's share moved by more than 0.9 of a point of the frames as its own or 1.6 with what it calls (`ray_met`
5.4 then 4.5 own, 36.9 then 37.5 with): differences under two points between functions are not to be read.

**The entries, play by play** (share of the frames, "with"):

| | bench | tubes | nested | mercury | thermal | viewer | layers | prism |
|---|---|---|---|---|---|---|---|---|
| A pixel's step (`step_pixel`) | 65 | 87 | 69 | 80 | 47 | 59 | 58 | 88 |
| The corners' pass (`corner_step`), weighed | 24 | 9 | 23 | 12 | 21 | 16 | 20 | 6 |
| ... as the samples were taken | 56 | 27 | 55 | 35 | 51 | 42 | 50 | 20 |
| A sensor's display (`relay_step`) | 0 | 0 | 0 | 0 | 19 | 0 | 0 | 0 |
| Following rays (`ray_met`) | 51 | 50 | 48 | 35 | 23 | 16 | 29 | 45 |
| ... through a group of bodies (`trace_group`) | 23 | 39 | 33 | 19 | 5 | 4 | 17 | 15 |
| ... through one body (`trace_one`) | 16 | 5 | 1 | 18 | 5 | 4 | 17 | 14 |
| Reading kept beams (`beam_read`) | 34 | 66 | 33 | 68 | 22 | 9 | 50 | 47 |
| ... their corrections' rays (`beam_correction`) | 14 | 32 | 2 | 25 | 10 | 4 | 27 | 22 |
| Tracing beams (`beam_trace`) | 27 | 18 | 33 | 11 | 3 | 1 | 4 | 37 |
| What lies at a pixel (`path_of`) | 9 | 4 | 6 | 5 | 27 | 18 | 14 | 5 |
| Shading without a beam (`shade_of`) | 1 | 0 | 0 | 0 | 16 | 35 | 1 | 1 |
| ... a layer at a wavelength (`shade_layer`) | 1 | 0 | 0 | 0 | 13 | 29 | 1 | 0 |

**Over every play** (own / with, %): `ray_met` 5.4 / 36.9; `trace_group` 5.3 / 19.9; `path_of` 4.9 / 11.4;
`wall_of` 4.2; `row_at` 4.2; `trace_one` 3.9 / 7.9; `corner_step` 3.7 / 16.1; `layer_at` 3.6 / 6.8; the frames' own
loop 3.0; `shade_layer` 2.9 / 8.9; `thing_at` 2.6; `torus_meet` 1.9 / 3.3; `beam_band` 1.8 / 19.2; `shade_of`
1.6 / 10.8.

What it says:

- **The time is spread thin.** No function holds more than 5.4 % as its own; the five largest hold 24 %, the
  thirty largest 68 %, and it takes a hundred to reach 95 %. There is no one hot function to rewrite.
- **Following rays is the largest part, about 37 %** over the plays and about half where bodies stand in each
  other (bench, tubes, nested). It is the tracer's work itself (`trace_group`, `trace_one`, the torus), not what is
  around it.
- **The room's view and the long-wave camera are another kind of frame.** In the viewer, rays are 16 % and shading
  without a beam is 35 % (`shade_of`, of which `shade_layer` 29 %), with `path_of` 18 % and `layer_at` 13 %; in
  the thermal play `path_of` is 27 %. This is the work Stage 242 could not account for ("425 million instructions
  a frame with no ray counted"): it is shading a layer at each wavelength, and asking what lies at a pixel.
- **The corners' pass is 6 to 24 % of a frame** once weighed (16 % over the plays), most where little else moves.
- **The most-copied functions are not where the time is.** Of the functions the device writes out most (Stage 242's
  table), `wall_at` is 5.0 % with everything it calls, `inside_medium` 0.3 %, `face_span` 0.5 %. `path_along`,
  `tube_medium`, `tube_along` and `inside_cone` had no sample at all. (**Corrected by Stage 252**,
  `docs/TDD_252_PASS_COVERAGE.md` §2: I read that as "no play has tubing or a cone"; the coverage shows the plays
  ran `path_along`, `tube_medium` and `inside_cone`, too briefly to be sampled. Only `tube_along` was not run.)

What follows for the track's later stages (my reading, to be confirmed on the GPU where a stage claims a frame):

| Stage | What this says of it |
|---|---|
| L1, the source in modules | Unchanged: its gain is the compile and what each pass holds, not a pixel's work |
| L2, one copy of each large body | A gain in code, not in work: the most-copied bodies are under 6 % of a pixel's time together. Not to be expected to move a frame unless code size itself costs (Stage 221: it did not, at the close-up) |
| L3, a pixel's state made small | Not seen by this profile (a copy of a struct is inside its caller's own time) |
| L4, work done once | The surest gain in work that is not tracing: `shade_of` 11 %, `path_of` 11 %, `layer_at` 7 %, `beam_band` 19 % with what it calls, and most of a frame in the room's view and the long-wave camera |
| Tracing itself | 37 %, and outside the plan's class A and B stages: fewer meetings a ray is a change of the picture (the plan's class C, the user's to open) |

## 4. A correction to Stage 242's instruction counts

TDD 242 §3 gives the instructions a frame of 32,400 sampled pixels (175 million over the plays) and reads from it
"some 1,400 instructions a pixel a frame for a pixel that only reads what it has". Those frames hold four corners
a pixel, where a whole screen holds one, and 43 % of the frames' samples as taken are a corner's (56 % in the bench
play, 50 % in layers). So:

- A whole screen's cost a pixel is lower than those numbers by about a third over the plays (175 million becomes
  about 119 million a frame's worth of pixels with their one corner each, about 3,700 instructions a pixel a frame;
  an estimate: it takes the samples' share for the instructions').
- The "1,400 a pixel" of a frame that traces almost nothing is, for a good part, its corners: not a pixel's own
  standing cost. Its true size is not measured here (the profile is a play's, not a mark's).
- `make pass-ab`'s work line weighs a corner four times too: as a part of the base's it is still a fair measure of
  a change, and a change to the corners' pass alone shows in it four times its size.

TDD 242 has a line pointing here.

## 5. Phases

| Phase | What | State |
|---|---|---|
| 247.1 | The generator carries the source's conditionals; ctest `optics_globals_self_test` | built |
| 247.2 | `CHEM_PASS_PROFILE`, `chem_tool study pass --build`, `tools/pass_profile.py`, `make pass-cpu-profile`; ctest `pass_profile_self_test` | built |
| 247.3 | The profile over the eight plays, written here; Stage 242's counts corrected | built |
| 247.4 | The user's look | signed off by the user on 2026-12-06 ("Sign off and land 247") |

## 6. Tests

- ctest `optics_globals_self_test` (`native/cmake/optics_globals_test.cmake`): a made-up source with a declaration
  in an `#elif`, two in the branches of a conditional inside another, a conditional with none and plain ones comes
  to exactly the statements under their conditionals; **it fires**: a global with no initialiser (plain, and under
  a conditional), a conditional left open, one closed that was not opened and a source with no global each stop
  the generator and leave no file; the same source mended is taken.
- ctest `pass_profile_self_test`: a made-up report in the sampler's own shape (a function's places as lines of its
  own name under it, a source line after the address, a waiting thread): own and with as worked out by hand, a
  helper's samples its caller's, a function inside itself counted once, a corner's samples a quarter, the waiting
  thread not counted.
- The CPU builds compile with the generated list as it now is (every gate's build), and
  `lab_tests.pass_digest.2` holds fresh frames to kept ones through it.

## 7. Open

- **Not sampled is not the same as not run.** 55 of the source's 255 functions had no sample in any play. Some are
  other passes' or the CPU's alone (`exposure_step`, `meter_luminance`, `truth`, `band_light`), some may be too
  brief to catch; but tubing (`tube_along`, `tube_crossing`, `tube_normal`, with `path_along` and `tube_medium`) is
  in no play, so `make pass-ab` does not hold a change there. Which functions the plays never reach is to be read
  from the coverage build, and a play with tubing added, before a stage rewrites them.
- A mark's profile (the profile is a play's): the close mark of the tubes, the viewer at rest.
- The corners' instructions counted apart in the study's lines, so §4's estimate becomes a count (it edits the
  frames' host, which is in the renderer's key).
- The GPU's side, as Stage 242 left it: every pass compiled off the GPU, the per-pass profile tools, O4's record.
  Stage 221 has landed, so they can begin; the counters inside the source still wait for Stage 233, which edits it.
