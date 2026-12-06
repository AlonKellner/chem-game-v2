# TDD 252: What of the source the study's plays run (Stage 252)

The roadmap's T-REN-LEAN-0, third part (Stages 242 and 247 before it); GAME_SPEC §12.3 (The pass's digest). The
user's words (2026-12-06): "Go, start with the coverage and the tubing play".

`make pass-ab` holds a change of the per-pixel source to the plays `chem_tool study pass` steps. A line of the
source that no play runs is a line a change is not held on. This stage measures which lines those are, and adds
plays until the functions a frame can reach are nearly all run.

**Every digest, record, session and picture as it was.** The per-pixel source and the renderer's key are untouched.
The study's own output grows: five plays more.

## 1. The measure

`make pass-coverage [TRY=data/plays/a.json,...] [TOP=30]` (`tools/pass_coverage.py`):

- The coverage tree's `chem_tool` (`native/build-cov`, clang's source-based coverage: Stage 118's tree, its tool
  alone built here) plays each of the study's plays with a profile of its own.
- `llvm-cov show` of `native/game/shader/optics_pixel.glsl` gives each line a count, or none where the CPU's
  builds do not hold the line (the GPU's own branches of the preprocessor).
- The tool reads the source's functions and who calls whom (as `check_shader_budget.py` does), and says: the lines
  held and run; of them, those in functions the frames' entries reach (`step_pixel`, `corner_step`, `relay_step`);
  what each play adds to those before it; the functions reached from the entries that no play runs; the functions
  run in part, the most lines not run first.
- `TRY=` plays further plays of `data/plays` (`chem_tool study pass --play FILE`, new) and says what each would add:
  how a play is chosen for the study.

**One thread.** The first runs, on six threads, said more lines were run than were: the layers play 3,744 lines on
six threads and 3,630 on one, with the same digests and the same rays on both. The coverage's counters are not
atomic, and a branch's count is often one count less another: with threads counting at once the difference comes
out above nothing for a branch never taken. The tool runs every play with `LAB_THREADS=1`; two such runs agree to
the line.

## 2. What was measured

Main at 364b35ba2 (Stage 247 landed), M3 Pro, 2026-12-06. The source has 6,137 lines the CPU's builds hold (of
6,626 lines of code); 5,553 of them are in functions the frames' entries reach, 543 in functions they do not
(other passes' entries, the CPU's truth), 41 outside any function.

| The study's plays | Lines run | Of the 5,553 the frames reach | Reached and run by no play |
|---|---|---|---|
| The eight of Stage 242 | 5,107 (83.2 %) | 5,063 (91.2 %) | 10 functions |
| With the five added here | 5,338 (87.0 %) | 5,294 (95.3 %) | 3 functions |

What each play adds to those before it, in the study's order: bench 4,743; tubes 42; nested 18; mercury 42;
thermal 208; viewer 4; layers 17; prism 33; then tubing 120; lamps 38; free 14; iodide 37; barometer 22.

**The ten functions the eight plays never ran**, and the play that now runs each:

| Function | What it is | Run by |
|---|---|---|
| `tube_along`, `piece_at`, `interface_meet` | A tube's path, its pieces, a liquid's face in a tube | tubing |
| `add_cut`, `share_at` | A beam cut by an edge | lamps |
| `across_cm`, `erfc_of` | The profile across a vessel set out split | iodide |
| `chord_of_part`, `inside_between`, `tube_normal` | A pixel's own body shaded without a beam; a crossing between two tubes' bores; a tube's end's normal | no play yet |

Twenty-one further plays of `data/plays` were tried (`TRY=`), and two written to try (the barometer, kept; a
play of the split vessel, dropped: `iodide` runs all it ran and four lines more). Those not taken added nothing
over the eight (alum, beer, boiling, complexes, crucible, experiments, filter, ghost, rates, spirit, unknowns,
volumetric), or the lines of one taken (flames and exposure as lamps; battery as iodide; siphon and galvanic as
tubing, but for 3 and 2 lines). Measured again on one thread over the thirteen (`make pass-coverage TRY=...`,
seventeen plays): each adds no line, but siphon 3 and galvanic 2; with all seventeen, 5,343 lines (87.1 %), 5,299
of the 5,553 the frames reach (95.4 %), and the same three functions run by none.

**Corrected from Stage 247.** TDD 247 read from its sampler that `path_along`, `tube_medium` and `inside_cone`
"had no sample at all: no play has tubing or a cone", and I said from it that `make pass-ab` held no change to the
tubing functions. The coverage says otherwise: the eight plays ran `path_along`, `tube_medium` and `inside_cone`,
all but a line or two of each; they were too brief for the sampler. What the eight did not run was `tube_along`,
`piece_at`, `interface_meet` and `tube_normal`. TDD 247 has a line pointing here.

## 3. What is still not run

Of the lines the frames reach, 259 are run by no play (4.7 %): 27 in the three functions above, 232 in 39
functions run in part. The largest:

| Function | Lines not run | What they are |
|---|---|---|
| `beam_trace` | 53 of 220 | A beam's corners moved onto a wall's cut (four sides); a beam that falls to one ray |
| `trace_group` | 21 of 486 (38 before the barometer) | A mirror's member in a group; a ray ended inside; a metal's face at one of its two places |
| `ray_met` | 16 of 519 | |
| `shade_layer`, `shaded` | 15 of 39, 14 of 20 | A pixel's own body shaded without a beam |
| `trace_one` | 9 of 332 | |
| `inside_crossing`, `beam_means` | 8 each | |

A stage that rewrites one of these looks at its unrun lines first (`make pass-coverage` prints them by function;
`build/coverage/plays.json`), and adds a play, or holds the lines another way, before it changes them.

## 4. The study after this stage

Thirteen plays: the eight, then `tubing` (`data/plays/tubing.json`), `lamps`, `free` (`tubes_free.json`), `iodide`
and `barometer` (`data/plays/barometer.json`, new: Torricelli's tube chosen from the experiments' list and left
to stand; the one play written for this). 115 marks and 1,901 frames of the pass (80 and 1,339 before); a
quarter more instructions than the eight plays took (620 thousand million in the two arithmetics together); twelve
of them took 32 s on the clock on a quiet machine at six threads. Two runs of the thirteen print the same 230
lines, digest for digest and count for count.

`tools/pass_ab.py` now holds two commits whose studies have not the same plays (`WHOLE=1` with a base from before
this stage) on the plays both have, mark for mark, and says which it left out; before, it called them not
comparable. Without `WHOLE=1` both sides run this tree's study, as before. `tools/pass_profile.py` takes the
study's plays from the tool, not from a list of its own.

## 5. Phases

| Phase | What | State |
|---|---|---|
| 252.1 | `tools/pass_coverage.py`, `make pass-coverage`, `chem_tool study pass --play`; ctest `pass_coverage_self_test` | built |
| 252.2 | The eight plays measured; twenty-three plays tried | built |
| 252.3 | Five plays added to the study; `pass_ab.py` over studies with other plays | built |
| 252.4 | The user's look | signed off by the user on 2026-12-06 ("Sign off and land 252") |

## 6. Tests

- ctest `pass_coverage_self_test`: a made-up source and made-up coverage: the functions' spans and calls, what the
  entries reach, a line held and run, held and not run, not held; what a second play adds and the function it
  alone runs; a function reached and never run is named, one not reached is named apart, one the CPU's builds do
  not hold apart again; and the real source read (over 200 functions, `ray_met` reached from the entries).
- ctest `pass_ab_self_test`: a play one side has not: the verdict is on the others, and the play is said.
- The thirteen plays played twice: the same lines (run by hand here; `make pass-ab BASE=HEAD` says "same bits"
  over all of them).

## 7. Open

- **No gate holds the coverage.** It is measured when asked: the coverage tree is not built at a commit's gate. A
  number kept in the repository and checked on the runners' nightly coverage tree (Stage 118's `impact.yml`) would
  hold it; not built here.
- The three functions and 232 lines of §3: a play each where a stage is to change them (a beam cut on each side;
  a metal inside a group at its other places; a pixel's own body shaded without a beam).
- The GPU's own branches of the preprocessor (the ten `met_*` functions and what else the CPU's builds do not
  hold): no CPU play can run them. O4 and the host's own plays hold them, on a GPU.
- Five lines two plays not taken would add (siphon 3, galvanic 2: §2) are left: a play each for five lines was
  not worth its frames in every A/B.
