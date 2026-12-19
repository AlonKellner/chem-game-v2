# Chem Game v2

A chemistry lab where simulated materials follow mechanical, physical and chemical laws, with
conservation laws enforced as invariants. Design: `GAME_SPEC.md`.

## Stack

- **Game**: engine-free native C++20 (`native/core`, `native/game`) behind a C API (`native/capi/include/chem_api.h`)
- **Engine host**: Godot 4.7 (`engines/godot`; the host is one GDExtension node, `native/hosts/godot`)
- **Testing**: doctest/ctest (`chem_tests`, `lab_tests`, a ctest entry a source file); GUT 9.6.0 for the Godot host only
- **IDE**: VSCode

## Architecture

Layers with a strict dependency direction: core -> lab -> C API -> hosts. Everything but `native/hosts/godot` and
`engines/godot` is engine-free (ctest `*_no_engine`); the Godot host includes only `chem_api.h` (ctest
`godot_adapter_includes`) and the Godot project holds at most 300 lines of GDScript outside tests (ctest `gdscript_budget`).

Each directory's contents, stage by stage, are in `docs/ARCHITECTURE.md` (a clause a line: a stage adds its own
lines there, and leaves this map alone unless it adds a directory or a header). Read the section of the layer you
work in before changing it.

- `native/core/include/chem/` — the simulation kernel, namespace `chem` (GAME_SPEC §3–§12): `quantity.hpp` (integer
  amounts and energy), `species.hpp` (tables, balanced `Reaction`s, half-reactions, ions), `sparse_counts.hpp` (what a cell holds, stored and walked as what is held), `reaction_index.hpp` (reactions looked up by it), `components.hpp` (what a set of reactions conserves, in whole numbers), `sized.hpp` (an array as long as a table's particles or liquids: today's in place, more on the heap), `equilibrium.hpp` (a cell's fast equilibrium as one solve), `world.hpp` (cells, edges,
  `transfer`, `transform` and `conduct`, pistons, conduits, tubes, circuits, the ledger), `thermo.hpp` (what state
  implies), `conduit.hpp` and `path.hpp` (flow and a tube's path), `circuit.hpp` (electrodes' materials and their
  kinetics), `optics.hpp` (spectra), `sim.hpp` (the step and its processes, settling, the closure, a circuit's
  current), `invariants.hpp` (the checks, GAME_SPEC §18), `math.hpp` (no libm: ctest `core_no_libm`; `chem::portable`, the C library's functions for the lab: ctest `lab_no_libm`), `formula.hpp` and `smiles.hpp` (namespace `chemdata`: formulas, equations, a species' names and its structure as the data spells them; read at build).
- `native/tables/include/chemdata/` — `chem_tables` (Stage 478): the data's reader, at build and in play (`tables.hpp`: `load_tables`, a `TableSet`: the species table with its media and electrodes, the reactions with their texts; no libm: ctest `tables_no_libm`; `provenance.hpp`: where each value comes from, `data/sources.json` in play; `estimate.hpp`: a value the data lacks, estimated from what a species is made of, each method scored on the data's own rows; none read in play yet; `padded.hpp`: a table many times the size, to measure by).
- `native/datagen/` — `chem_datagen`: the data's JSON read by `chem_tables` and embedded in the core at build time, an unbalanced reaction
  refused (ctest `datagen_refuses_*`); generates `chem/builtin_ids.hpp`.
- `native/game/include/lab/` — the engine-free lab, namespace `lab` (GAME_SPEC §13): `lab.hpp` (`Lab`: a bench
  driven by JSON commands, reports, a digest, save and load), `schema.hpp` (every format the game reads, declared once:
  the strict check and its JSON Schema, `chem_tool schema`), `declared.hpp` (the lab's state as declared: every field
  saved or derived, whether the digest reads it; `chem_tool state`, D6), `reasons.hpp` (a refusal as a reason: an
  id, its values, its English), `record.hpp` (what a session's record holds of what was measured), `tables.hpp` (the species table and reactions a lab is opened on), `palette.hpp` (the author mode's palette: every kind, glassware size and species' jar as a bench's supplies; `src/ui_author.cpp` the author mode, `src/ui_inspector.cpp` its inspector), `about.hpp` (what each thing the cabinet holds is and how it is used: `data/about.json`, the right button), `unknowns.hpp` (a range's and an alternative's roll for a seed, the next seed), `recorder.hpp` (a tutorial recorded from a person's gestures: its checks proposed, its text drafted; `src/ui_recorder.cpp` on the screen; `src/ui_tutor_panel.cpp` its texts written and "test", its report and results), `quantity_pick.hpp` (a quantity's name picked in steps from a bench: the report's truths and results), `export.hpp` (the notebook, plot, report and spectra as
  files), `report_doc.hpp` and `procedure.hpp` (the lab report as one document, its writers a format (Word's: `src/report_docx.cpp`), its procedure from the journal, as steps and two runs' edit distance), `zip.hpp` (a zip of stored entries: Word's file), `pack.hpp` (a level pack: a zip of levels, read and made; `src/ui_packs.cpp` the list's packs panel), `trust.hpp` (each experiment's "how far to trust it" page, from `data/simplifications.json`), `shares.hpp` (each reason's share of an experiment's result: its knobs off in every combination, Shapley; `data/shares.json`, `make shares-record` on the runners), `times.hpp` (each experiment's time at a person's pace, `data/times.json`), `ui.hpp` (`Ui`: the screen, every gesture), `a11y.hpp` (the screen's element tree for a screen reader and the keyboard; `src/ui_a11y.cpp` the keys, the focus, what is said), `colour_names.hpp` (a colour's ISCC–NBS name and lightness: `data/colour_names.json`, `tools/colour_names.py`), the
  optics (`optics_scene.hpp`, `optics_trace.hpp`, `coat.hpp` (a vessel's dew, steam and frost drawn as a texture the pass makes), `native/game/shader/optics_pixel.glsl`: one per-pixel source for
  the GPU and the CPU), `tutorial.hpp`, `limits.hpp` (a level's rules: what a file keeps from view while it is open), `knobs.hpp` (the physics knobs: `data/knobs.json`, each phenomenon on or off as its ideal limit), `shadow.hpp` (a lab's ideal lab: one input, one clock, D32), `level.hpp` (a level's identity: SHA-256 over its files; what a replay's level is to its viewer), `conditions.hpp`, `signals.hpp`, `control.hpp`, instruments and glassware
  (`instruments.hpp`, `glassware.hpp`, `spectro.hpp`, `spectrometer.hpp`, `thermal.hpp`, `lamps.hpp`, `flame.hpp`; `flame_field.hpp`, a flame's shape solved at build time by `chem_flamegen` (`flame_solve.hpp`, the solver alone, Stage 481); `shimmer.hpp`, what its hot gas bends; `plume.hpp`, a plume whose heat is kept at every height),
  what lies in a vessel and what leaves it (`contents.hpp`, `surface.hpp`, `drops.hpp`, `stream.hpp`, `rivulet.hpp`, `walls.hpp`, `bubbles.hpp`), study aids (`notebook.hpp`, `calculator.hpp`,
  `planner.hpp`), the journal and its replays (`journal.hpp`, `screen_replay.hpp`; `library.hpp`, the replay library's reading of a journal; `compare.hpp`, two runs read by replay and compared; `side_by_side.hpp`, two replays on one transport), `verify.hpp` (an experiment verified by playing it), `colour.hpp`, `mie.hpp` (a sphere's scattering by Mie's series; a powder's colour under a liquid), `view.hpp`, `search.hpp`, `play.hpp`, `governor.hpp` (the frame's ray budget held to its cost), `pass_digest.hpp` (the optical pass's frames as a digest: what a change of the per-pixel source is held to), `smooth.hpp` and `smooth_screen.hpp` (nothing on the bench changes at once, SM1: a play walked frame by frame, a frame that moves the picture by much halved to a tick of the lab's clock; `chem_tool smooth`, `data/smooth.json` the declared exceptions), `tear.hpp` (what moves is shown where it is, O50: each frame of a move held to the truth of its scene, the pixels that show an earlier frame; `chem_tool study carry`, `bench/carry/` the record).
- `native/capi/` — `chem_api.h`: the game behind a plain C ABI (size-prefixed structs, borrowed views, statuses).
- `native/hosts/headless/` — `chem_tool`: the game without an engine (`run`, `bench`, `capture`, `study <name>`, `verify`, `trust`, `levels`, `pack`).
- `native/hosts/godot/` — the Godot host: `ChemLab`, one `Node2D` that forwards input, calls a frame and paints (the
  optical pass in compute shaders). No game logic.
- `engines/godot/` — the Godot project (`make native` builds the extension and copies `data/` and the shader in).
- `data/` — source-of-truth data: the tables embedded at build, benches, sessions, tutorials, experiments;
  `bench/sessions/` the sessions' records (digests, and what instruments read); `bench/verify/` each experiment's
  golden record (Stage 204). `simplifications.json` is GAME_SPEC §20 (§20 written from it: `tools/simplifications.py --write`). Every number has an entry in `data/sources.json`.
- `tools/smell/` — (Stage 593) the smell track's research pipeline (`docs/roadmap/SMELL.md`, T-SMELL): an interpreter of
  its own (`make smell-env`, `smell-fetch`, `smell-check`, `smell-e1`, `smell-remote`), outside every gate; nothing fetched is
  committed (`sources.json`: each source's terms and hash); its records in `bench/smell/`. The game reads nothing of it.
  (Stage 598) `viz/`: the candidate looks' GLSL (`make smell-page`: all on one page; `smell-e0`, `smell-axes`, `smell-cost`).
  (Stage 602) the mappings ranked (`make smell-tables` on the GPU, `smell-rank`, `smell-rendered`, `smell-report`).
  (Stage 603) `make smell-gallery` (the blind gallery), `smell-verdict FILE=`, `smell-judge STEP=` (paid: the user's go first).
- `.github/` — the gates on GitHub's runners (Stage 191, `docs/WORKFLOW.md` "CI"): `gate.yml` (one build, its ctest
  entries in shards, the Godot suite, one verdict), the Linux determinism probe; since Stage 193 a land waits for CI's full gate (Stage 306: the train's, the one full gate a stage has).
- `docs/DATA_SOURCES.md` — every physical value with its source and confidence. A value is used only once its row is
  verified.

## Testing

The protocol: `docs/WORKFLOW.md`.

```bash
make check                      # the engine-free build, then every ctest entry
make check AREA=core            # core | lab | all
make check TC="sweeps*"         # one doctest filter in chem_tests (CHEM_SWEEP_WORLDS=n scales the conservation sweep)
make check LTC="journal*"       # one in lab_tests (LSF="test_ui.cpp": one file); a filter builds its binary alone (Stage 190)
make lab-tests                  # one binary built (chem-tests, chem-tool too), not the whole tree
make quick                      # between commits: only what a change can affect (result cache)
make gate                       # before every commit: core, ctest's fast tier (no entry over 10 s; GATE_FAST_S=0: all) within 30 s of the machine (GATE_TEST_BUDGET_S; 0: all), the extension, the Godot suite, goldens unchanged
SKIP_GODOT=1 make gate          # every engine-free gate
make gates                      # optional (the stage's close is the commit gate; main's verification runs everything after a land): every entry (the long tier too), plus ASan+UBSan on the short entries; the step's cost in instructions against main's (Stage 75); the truth's comparisons every third sample; its cache takes only what passed at a merge gate (GATE_CACHE=0: everything)
make gates-full                 # before a release: every sample, every entry under the sanitizers
make pre-land                   # optional (Stage 306): main merged into a scratch copy, its fast tier, then CI's full gate on it, before the sign-off (15-30 min); for a stage whose merge with main is in doubt
make land                       # at the user's sign-off: the branch queued (Stage 276); a conductor lands every queued branch together, merged on main, on one CI full gate, the stage's only one (Stage 306; none again where a pre-land's merge passed), halved on a failure; the sessions' records re-made on the train within resolution (Stage 277); LAND_TRAIN=0: one land alone, LAND_CI=0, GitHub down: the local fast tier alone
make land-status                # (Stage 277) the land queue, the train on its way, the last day's outcomes (every make says its branch's)
make claim TOPIC='...'          # (Stage 448) the next free stage number, claimed (N=: one asked; Stage 453: in a stage-N worktree, N); make claims lists them: no message needed
make news                       # (Stage 448) the lands of the last day and what to do after merging main (every make says those since its last)
make gpu-study RUN='./s.sh'     # (Stage 448) a study of many GPU runs holding the GPU once (MOST=7200 its limit, slots.py renew; QUIET=90); slots.py holder: who holds it
make land-check                 # what merging main would leave (every gate prints it as a line)
make flame-fields               # (Stage 481) the flame fields' rungs the cache lacks (a change to the solver or its data) solved on the runners and kept here: the build then solves none
make remote-check AREA=lab      # (Stage 210) the same on GitHub's runners (LTC=, TC=, RE=, ASAN=1; Linux): what would take this machine past 5 min; (Stage 417) with no filter, the branch's own CI gate waited for (THOROUGH=1: every entry at every sample)
make remote CMD='...{item}' ITEMS=@experiments   # a command per item in shards on the runners; files back in wip/remote/
make local-waits                # every local run's wait and length (tools/slots.py report)
make native                     # the Godot extension, data copy, import
./run_tests_parallel.sh         # the Godot host's GUT suite
make run                        # the game (the Godot host; FLAT=1: drawn flat, as with no compute, Stage 244; FULL=1: the picture with no limit on a ray, the truth's, Stage 465)
make web-serve                  # (Stage 251) the branch's newest web page (release.yml's web job) served cross-origin isolated, opened
make screenshots                # pictures of the host through the demo -> build/screenshots (one with a vessel held over another), the GPU's settled optical pass against the truth on the eye metric (O4; `LAB_O4_PRINT=1`: each pixel off, with what its frames come to on the CPU in double and in single precision) and its cost (headless first, then a window for a few seconds, time-limited)
make pass-cost                  # the optical pass's cost on the GPU (Stage 33): a play (data/plays/cost.json: settled, a vessel carried, poured by hand, stirred) timed mark by mark, then every history starting again; headless first, then a window, time-limited
LAB_SHOTS=$PWD/build/screenshots make pass-cost PLAY=data/plays/viewer.json   # the spectral viewer and the room's view on the GPU, timed, with pictures (Stage 42)
make pass-cpu-profile           # (Stage 247) where the pass's time goes on the CPU, by the per-pixel source's functions (a sampler on the study, a tree of its own; ONLY=viewer one play)
make pass-coverage              # (Stage 252) what of the per-pixel source the study's plays run (the coverage tree's chem_tool, one thread); TRY=data/plays/a.json: what a further play would add
make shader-profile             # (Stage 259) every pass of the optical shader compiled off the GPU (glslang, spirv-opt) as the Godot host assembles it: what each holds, its main written out as its device meets it; PASS=, WITH=1, STUB=f,g (ctest shader_compiles holds the counts: tools/pass_budget.json, `tools/pass_compile.py --write` where a stage adds to a pass)
make compile-cost               # (Stage 259) each pass's cold compile on the device (a window, time-limited, some five minutes a run; on a snapshot of the project, Stage 286: the tree builds on meanwhile); BASE=<commit>, STUB=f,g: without those functions
make pass-times                 # (Stage 272) each pass's milliseconds on the GPU by a play's mark (a window, time-limited; the governor off, each pass ended and waited for); PLAY=, BASE=<commit> turn about (TURNS=3), STUB=f,g, WHOLE=1 one wait a frame, PLAIN=1 the frame's own, GOVERNED=1 a player's, FPS=n the frames held to a rate; a waited mark's milliseconds compare versions and passes, a player's frame is the unwaited rows; on a snapshot of the project (Stage 286): the tree builds on meanwhile
make pass-ab BASE=main          # (Stage 242) the per-pixel source against BASE's, on the CPU: the same bits (PICTURE=1: or the same picture, no pixel over 1 on the eye metric); make pass-study prints each play's marks; the source's size is held by ctest shader_budget (tools/shader_budget.json)
make demo                       # the 3-stage demo, headless: the commands and what was measured
make demo-bench                 # its step cost
make verify-check               # each experiment's strict run against its golden record, by its readings (make verify-record re-records; Stage 597: a reading moved beyond its resolution is recorded and listed for the user, make approvals; ctest verify_golden.*, the long tier)
make times-check                # each experiment's person run's time against data/times.json (make times-record writes it again; verify_golden.* holds it too)
make sessions-check             # the sessions against their records, digest for digest (make sessions re-records: as it is where every reading is within its instrument's resolution of the record's; a reading beyond is a behaviour change: Stage 597, recorded and listed for the user, make approvals)
make estimates-record           # (Stage 519) each estimator's hold-out kept (bench/estimates/holdout.json; chem_tool estimate prints it); ctest estimates_holdout holds every method to a tenth over it, APPROVED=1 where one got worse
make smooth-check ID=a,b        # (Stage 545) SM1: what changes at once on the bench (experiments walked on the runners, some 5 runner-hours for all) against the record of what stands (bench/smooth/); smooth.yml does it daily on main; make smooth-record writes it (APPROVED=1 for a row new or worse, only after the user approved)
make carry-check                # (Stage 578) O50: a bottle carried by hand (data/plays/carried.json), each frame of its moves held to the truth on the pass's own frames (some 4 min; ctest carry_record, the long tier), against the record of how torn each mark stands (bench/carry/; make carry-record writes it, APPROVED=1 for a row worse); make carry-study SHOTS=dir: each mark's worst frame as a picture (CARRY=0: as before the stage)
make carry-gpu                  # (Stage 578) the same measure of the GPU's own frames: the play in the game, each frame as the pass shows it read back and held to the truth (LAB_TEAR; a window, time-limited, some 3 min), against bench/carry/<play>_gpu.json (make carry-gpu-record writes it; CARRY=0: without the carry)
make shares-record ID=a,b       # (Stage 332) each reason's share measured on the runners and merged into data/shares.json (none named: every experiment); ctest shares_drift holds it to the golden records: a record moved past a tenth of its gap wants it again
make ask SUMMARY='...'          # (Stage 599) a stage's sign-off asked of the inbox (LOOK=, QUESTION=, EVIDENCE=); make ask-wait in the background: its verdict; make inbox: the inbox session's
make approvals                  # (Stage 597) the readings recorded beyond their resolution, the stages gone on, for the user to look at (DONE=1,2 or DONE=all: taken)
make records                    # (Stage 416) a behaviour stage's records in one chain: verify-record (APPROVED=1 as its), pace-parts, times-record, then shares-pending (a record moved past its shares: named in bench/verify/shares_pending.txt, measured on main after the land, written in by the next train) and shares-smoke (once over on the runners; SMOKE=0 not)
```

- Native tests: doctest `TEST_CASE`s in `native/tests/*.cpp` (`chem_tests`) and `native/tests/game/*.cpp` (`lab_tests`); names end with their stage, `(Stage N)`. Each `chem_tests` source file is a ctest entry and each `lab_tests` test case one (`lab_tests.<file>.<n>`; a `// ctest: parts N` or `// ctest: threads N` line before a case splits its loop or gives it threads), run side by side; a test that holds many pixels to the brute-force truth leans on the reference's own threads (`LAB_THREADS`) and, under the sanitizers, samples sparsely (`sparse()`, `tests/support/sparse.hpp`): `docs/WORKFLOW.md`. A simulation several cases start from is played once, by a ctest fixture (`// ctest: fixture setup NAME` before the case that plays it, `// ctest: fixture NAME` before those that read it; `tests/support/fixtures.hpp`; the demo's: `test_demo_record.cpp`). The sanitizer build's labs check no invariant (`LAB_CHECK=0`: the release build checks every one on the same steps; `chem_tests` keeps them under the sanitizers). The result cache and the build cache are shared by every worktree (`~/Library/Caches/chem-game-v2/`; Stage 68).
- **No session waits more than five minutes for this machine** (Stage 210, `docs/WORKFLOW.md` "Local runs and remote
  runs"): every build and test run takes the machine's slots (`tools/slots.py`); one that would pass `LOCAL_MOST_S`
  (300 s) is refused with its remote run said: run it with `make remote-check` / `make remote` and wait in the
  background. Only the GPU's runs (`LOCAL=gpu`) and what must read this machine (`LOCAL=only REASON='...'`) run here
  longer. Records are the Mac's and are written here; runners (Linux alone) only check. **macOS on CI is the smoke in
  main's verification and nothing more** (Stage 263, the user), anything more on macOS by hand; since Stage 257
  the lab calls `chem::portable`, never libm (ctest `lab_no_libm`), so Linux checks the Mac's digests bit for bit.
- **One full gate at a time on the machine** (`tools/gate_queue.sh`, `docs/WORKFLOW.md`): `make gates` and `gates-full` take a ticket in a queue every worktree shares (`~/Library/Caches/chem-game-v2/gate_queue`) and run in the order they asked; `make gate`, `quick` and `check` run at once, niced (Stage 118). `GATE_QUEUE=0`: beside the others. ctest `gate_queue`.
- Godot host tests: `engines/godot/tests/test_*.gd`, extending `GutTest`. The screen itself is tested natively (`native/tests/game/test_ui.cpp`), through `Ui::locate`.
- **A script that runs on Godot's own thread never waits unbounded**: every loop in `engines/godot/tools/` has a limit, and a windowed Godot started from a shell is given a time limit (`perl -e 'alarm 90; exec @ARGV' godot …`). An unbounded wait froze the window once. (Stage 516) Such a Godot runs under `tools/slots.py gpu`, which shows no window and takes no focus (`GPU_WINDOW=1`: shown).
- **Invariants over examples**: a property goes in the catalogue (GAME_SPEC §18) as a named check with a self-test that proves it fires on a corrupted trace.
- **Fetched data is documented and held to its source**: any data fetched from outside and used to change or fix the code (a measured or fitted value, a constant, a calibration) is documented in full (`docs/DATA_SOURCES.md`: the source, what was read, the fit, the confidence) and has a gate test that runs the model at the source's own conditions and checks what the source measured (the measured kinetics: `native/tests/test_measured.cpp`), so a change to the data or to the code that reads it fails the gate. Every number in `data/` has an entry in `data/sources.json` (measured with its tests and doc rows, calibrated with why, estimated with its method and error, or design; one entry a value; but for a design, the `licence` its source is used under, Stage 510); ctest `data_sources` fails on one without, so new data cannot enter undocumented or untested.
- **Regression policy**: after Stage N, all tests from Stages 0 through N pass before proceeding.

## Stage Workflow

1. Spec first: the stage's section of `GAME_SPEC.md`, its invariants, its rows of `docs/DATA_SOURCES.md` verified
2. Tests, then the kernel green under `make check`; `make gate` before each commit (small green commits on a branch)
3. The lab layer, the C API, the hosts, as the stage needs
4. Records: a stage that says it changes no behaviour leaves every digest as it is. Where a digest moves, the record's readings judge it (`chem_tool bench SESSION --check RECORD`): every reading within its instrument's resolution, the record is made again and the readings that moved go in the stage's TDD; a reading beyond it is a behaviour change: (Stage 597, the user, 2026-12-19: land first, approve after) the record is made and its moved readings listed for the user (`make approvals`), the stage's own shown at its sign-off, and none waited for after it (a merge's or a train's re-record lands; one the user does not take becomes a fix-forward stage); any other golden changed (smooth, carry, estimates) waits for the user's approval as before
5. Docs: the stage's TDD doc (`docs/TDD_NN_<TOPIC>.md`, phase table), its CHANGELOG entry headed `## Unreleased
   (DATE, Stage N; ...)` (not GAME_SPEC's Version line: landing sets both), its lines in `docs/ARCHITECTURE.md`;
   the commit gate closes the stage (Stage 119: the full run is main's verification's, after the land;
   `make gates` only when the stage wants the long tier or the sanitizers before it lands)
6. The sign-off is asked of the inbox (Stage 599, the user, 2026-12-19), not of the user in the session: `make ask
   SUMMARY='...'` (what the stage does, what moved, what to look at: `LOOK='cd <worktree> && make run'`, `QUESTION=`,
   `EVIDENCE=` pictures), then `make ask-wait` in the background. The inbox session signs it off on the user's behalf,
   rejects it (its why: fix and ask again), or brings it to the user, who tests interactively (or reviews the headless
   report). Where a look is asked, start `make play-ready` in the background first: the user never waits on a build.
   A question that is not a sign-off is still asked of the user in the session. At the sign-off,
   `make land` (in the background) queues the stage: the train's CI full gate is its one full gate (Stage 306; `make
   pre-land` is optional). Trust it and go on: a train's failure is fixed on the branch and queued again, no new
   sign-off; a failure found on main after a land is fixed forward by a new stage, never by a revert
7. Failing interactive tests become automated tests; fix and re-run until all pass

**No stage is complete without its sign-off: the user's, or the inbox's on the user's behalf (`make ask-wait` says
which).**

Commits: `Stage N: <behaviour sentence>` on a branch; the sign-off a commit `Stage N: signed off by the user ...` (or `by
the inbox, on the user's behalf (DATE; inbox request R)`);
then `make land` (docs/WORKFLOW.md, "Landing") merges it to `main` as `Merge Stage N: <summary> (GAME_SPEC x.y.z)`.
A land passes the fast tier; main's full verification runs after, once merges stop for half an hour and the machine is quiet
(`tools/verify_main.py`). **When make prints `!! main's verification failed`, fix it on a branch and land the fix.**

## Code Style

- C++20, tabs, short comments naming the GAME_SPEC section
- Conserved quantities are integers (amounts in 1e-12 mol, energy in 1e-9 J); derived quantities are float64 in SI units
- Cell state changes only through `transfer`, `transform` and `conduct` (GAME_SPEC §4.3)
- Error handling: debug builds assert and abort on an invariant violation; release builds report and continue (`chem/error.hpp`; the C API returns statuses)

## Key References

- `GAME_SPEC.md` — the design: every system in full, each with the demo's subset; the invariant catalogue (§18)
- `docs/WORKFLOW.md` — gates and build trees
- `docs/DATA_SOURCES.md` — physical data and its sources
- `docs/CURRICULUM.md` — a first-year student's experiments, what each needs (tools, study aids, chemistry) and the order of work; `docs/EXPERIMENTS_ROADMAP.md` the property areas behind it
- `docs/roadmap/` — what is missing for the first to third years and a professor, the user's requirements with stable ids (`REQUIREMENTS.md`), and the proposed stages (`ROADMAP.md`); a stage that meets a requirement cites its id and updates its row; `REDESIGN.md` the redesign under it (tracks T-CORE, T-LAB, T-REN, T-DEV): read its §3, what every stage keeps, before changing the kernel or the lab
- `docs/TDD_00_BOOTSTRAP.md` onward — one document per stage
- Reference for conventions: the sibling repository `ricochet-game-v2`
