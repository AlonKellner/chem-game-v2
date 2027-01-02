# Workflow

## The target: landings per usage week (the user, 2026-12-23; Stage 1009)

What every session maximises is how many stages LAND on main in one usage week (Sat 01:00 UTC to Sat 01:00 UTC; extra
usage is off, so 100 % stops every session).

    weekly landings = min( by rate, by usage )
      by rate  = landed so far + (the recent landing rate) x (hours left to the reset)
      by usage = (landings so far per % of usage) x 100 %

- A fast day that burns the week's usage early does not count: if usage runs out three days early, the week is only what
  that usage bought.
- A frugal day that leaves usage unspent at the reset does not count either: unspent usage is lost.
- So: when the rate binds, land faster: unblock, queue, fix the train, don't wait. When usage binds, cut the cost of
  each landing (fewer calls, smaller context, cheaper subagents, no reruns).
- Only LANDED stages count: built, signed or queued ones count for nothing until they are on main. A stage held behind
  another, a record remade for nothing, a re-ask, a rework round, a fix forward of something that should not have
  landed: each costs usage and lands nothing.
- Judge a stage by how it raises that number, and report it the same way.
- `make trend`: landings per 1 % of usage by day, and each strategy begun with its figure before and since (Stage 1711); `make strategy WHAT='...'
  [BEGAN='2026-12-26 18:44'] [FIGURE='asks a landing'] [BY='the user'] [ENDED=1]` tells one begun or ended. The daily audit answers for both.
- `python3 -I tools/meter.py`: what 1 % of the week costs by family of models (Stage 1726): a list dollar of Sonnet or Fable takes more of it
  than one of Opus. `--rate`: the last 24 h's use an hour, by the meter itself and by the weights. The daily audit fits them anew weekly.
- `make efficiency`: the number now (`tools/efficiency.py`: the landings from main's merges, the land queue, the usage as
  the inbox last measured it; nothing written). The inbox measures it hourly (`--record --usage`: the log
  `~/Library/Caches/chem-game-v2/inbox/efficiency.log`).

## Commands (Stage 601: moved here from CLAUDE.md, verbatim)

Every make target with what it does, the stage that made it and its knobs. CLAUDE.md keeps the everyday ones.

```bash
make check                      # the engine-free build, then every ctest entry
make check AREA=core            # core | lab | all
make check TC="sweeps*"         # one doctest filter in chem_tests (CHEM_SWEEP_WORLDS=n scales the conservation sweep)
make check LTC="journal*"       # one in lab_tests (LSF="test_ui.cpp,test_a11y.cpp": those files); a filter builds its binary alone (Stage 190)
make lab-tests                  # one binary built (chem-tests, chem-tool, chemsim too), not the whole tree
make quick                      # between commits: only what a change can affect (result cache)
make gate                       # before every commit: core, ctest's fast tier (no entry over 10 s; GATE_FAST_S=0: all) within 30 s of the machine (GATE_TEST_BUDGET_S; 0: all), the extension, the Godot suite, goldens unchanged
SKIP_GODOT=1 make gate          # every engine-free gate
python3 -I tools/quick_checks.py --at HEAD # (Stage 1477) the gate's checks that need no build, on HEAD merged with main; a session's ask runs them first (QUICK_CHECKS=0: not)
python3 -I tools/ci.py left RUN # (Stage 1458) the tests a branch's gate (its run on GitHub) left out: over the limit, or by the cover; left out is not passed
#   (Stage 1543) a train leaves out no lesson at a person's pace (verify_golden.*.person) that its change reaches; alum's is main's
make gates                      # optional (the stage's close is the commit gate; main's verification runs everything after a land): every entry (the long tier too), plus ASan+UBSan on the short entries; the step's cost in instructions against main's (Stage 75); the truth's comparisons every third sample; its cache takes only what passed at a merge gate (GATE_CACHE=0: everything)
make gates-full                 # before a release: every sample, every entry under the sanitizers
make pre-land                   # optional (Stage 306): main merged into a scratch copy, its fast tier, then CI's full gate on it, before the sign-off (15-30 min); for a stage whose merge with main is in doubt
make land                       # at the user's sign-off: the branch queued (Stage 276); a conductor lands every queued branch together, merged on main, on one CI full gate, the stage's only one (Stage 306; none again where a pre-land's merge passed), halved on a failure; the sessions' records re-made on the train within resolution (Stage 277); LAND_TRAIN=0: one land alone, LAND_CI=0, GitHub down: the local fast tier alone
make land-status                # (Stage 277) the land queue, the train on its way, the last day's outcomes (every make says its branch's)
make claim TOPIC='...'          # (Stage 448) the next free stage number, claimed (N=: one asked; Stage 453: in a stage-N worktree, N; Stage 1554: where N is claimed, a new topic's is a new number); make claims lists them: no message needed
make news                       # (Stage 448) the lands of the last day and what to do after merging main (every make says those since its last)
make gpu-study RUN='./s.sh'     # (Stage 448) a study of many GPU runs holding the GPU once (MOST=7200 its limit, slots.py renew; QUIET=90); slots.py holder: who holds it
make land-check                 # what merging main would leave (every gate prints it as a line)
make conflicts B=stage-N ONTO='stage-M'  # any branch's conflicts with main and with others, leaving no mark (Stage 1479)
make flame-fields               # (Stage 481) the flame fields' rungs the cache lacks (a change to the solver or its data) solved on the runners and kept here: the build then solves none
python3 -I tools/written_puzzles.py show N   # (Stage 1750) a puzzle's written text beside its bench. A stage that changes either, or adds a puzzle, compares them and stamps it: stamp N same, or stamp N differs 'what' --allowed 'who, when' (or --owner WHO --until DATE); one not built: unbuilt N 'why' --owner WHO --until DATE
make kernel-check               # (Stage 1599) native/core changed: every puzzle's and experiment's test, and the boiling layers (Stage 1657), on the runners, before the ask
make remote-check AREA=lab      # (Stage 210) the same on GitHub's runners (LTC=, TC=, RE=, ASAN=1; Linux): what would take this machine past 5 min; (Stage 417) with no filter, the branch's own CI gate waited for (THOROUGH=1: every entry at every sample) (Stage 1481) each part of the filter must reach a test, or the check is refused (here) or fails (on the runners), naming it; a gate never asked exits 4, its last line `NOT ASKED:`
make core DEBUG_INFO=full       # (Stage 1355) this tree with every variable for a debugger (-g); without it functions, files and lines, a third of the bytes. Give it at each make: the next one without it builds the tree back
make remote CMD='...{item}' ITEMS=@experiments   # a command per item in shards on the runners; files back in wip/remote/
make local-waits                # every local run's wait and length (tools/slots.py report)
make native                     # the Godot extension, data copy, import
./run_tests_parallel.sh         # the Godot host's GUT suite
make run                        # the game (the Godot host; FLAT=1: drawn flat, as with no compute, Stage 244; FULL=1: the picture with no limit on a ray, the truth's, Stage 465)
make web-serve                  # (Stage 251) the branch's newest web page (release.yml's web job) served cross-origin isolated, opened
make screenshots                # pictures of the host through the demo -> build/screenshots (one with a vessel held over another), the GPU's settled optical pass against the truth on the eye metric (O4; `LAB_O4_PRINT=1`: each pixel off, with what its frames come to on the CPU in double and in single precision) and its cost (headless first, then a window for a few seconds, time-limited)
make pass-cost                  # the optical pass's cost on the GPU (Stage 33): a play (data/plays/cost.json: settled, a vessel carried, poured by hand, stirred) timed mark by mark, then every history starting again; headless first, then a window, time-limited
LAB_SHOTS=$PWD/build/screenshots make pass-cost PLAY=data/plays/viewer.json   # the spectral viewer and the room's view on the GPU, timed, with pictures (Stage 42)
make glare-check                # (Stage 1332) the eye's glare on the GPU: its veil read back and held to the CPU's reference within a tenth, the lit bench with nothing past white the same to the byte (data/plays/glare.json; pictures in build/glare)
make glare-zoom                 # (Stage 1751) the user's flame ghosts: a burner lit low, the view zoomed in at it and out, at rest no more light past the white than before (data/plays/flame_zoom.json; glare-check runs it too)
make pass-cpu-profile           # (Stage 247) where the pass's time goes on the CPU, by the per-pixel source's functions (a sampler on the study, a tree of its own; ONLY=viewer one play)
make pass-coverage              # (Stage 252) what of the per-pixel source the study's plays run (the coverage tree's chem_tool, one thread); TRY=data/plays/a.json: what a further play would add
make shader-profile             # (Stage 259) every pass of the optical shader compiled off the GPU (glslang, spirv-opt) as the Godot host assembles it: what each holds, its main written out as its device meets it; PASS=, WITH=1, STUB=f,g (ctest shader_compiles holds the counts: tools/pass_budget.json, `tools/pass_compile.py --write` where a stage adds to a pass)
make compile-cost               # (Stage 259) each pass's cold compile on the device (a window, time-limited, some five minutes a run; on a snapshot of the project, Stage 286: the tree builds on meanwhile); BASE=<commit>, STUB=f,g: without those functions
make pass-times                 # (Stage 272) each pass's milliseconds on the GPU by a play's mark (a window, time-limited; the governor off, each pass ended and waited for); PLAY=, BASE=<commit> turn about (TURNS=3), STUB=f,g, WHOLE=1 one wait a frame, PLAIN=1 the frame's own, GOVERNED=1 a player's, FPS=n the frames held to a rate; a waited mark's milliseconds compare versions and passes, a player's frame is the unwaited rows; on a snapshot of the project (Stage 286): the tree builds on meanwhile
make pass-ab BASE=main          # (Stage 242) the per-pixel source against BASE's, on the CPU: the same bits (PICTURE=1: or the same picture, no pixel over 1 on the eye metric); make pass-study prints each play's marks; the source's size is held by ctest shader_budget (tools/shader_budget.json)
make demo                       # the 3-stage demo, headless: the commands and what was measured
make demo-bench                 # its step cost
make verify-check               # each experiment's strict run against its golden record, by its readings (make verify-record re-records; Stage 597: a reading moved beyond its resolution is recorded and listed for the user, make approvals; ctest verify_golden.*, the long tier)
                                # (Stage 1066) free mode: ctest lab_verify_free.ID, every experiment with a tap (a burette or a separating funnel) and a report row the pupil answers, played with the clock not held as a step passes; lab_verify_free_fires: titration with its clock at 60x again fails it (chem_tool verify ID --modes free)
make times-check                # each experiment's person run's time against data/times.json (make times-record writes it again; verify_golden.* holds it too)
make sessions-check             # the sessions against their records, digest for digest (make sessions re-records: as it is where every reading is within its instrument's resolution of the record's; a reading beyond is a behaviour change: Stage 597, recorded and listed for the user, make approvals)
make estimates-record           # (Stage 519) each estimator's hold-out kept (bench/estimates/holdout.json; chem_tool estimate prints it); ctest estimates_holdout holds every method to a tenth over it, APPROVED=1 where one got worse
make smooth-check ID=a,b        # (Stage 545) SM1: what changes at once on the bench (experiments walked on the runners, some 5 runner-hours for all) against the record of what stands (bench/smooth/); smooth.yml does it daily on main; make smooth-record writes it (APPROVED=1 for a row new or worse, only after the user approved)
                                # (Stage 678; the user, 2026-12-21) one full walk a stage, on its final commit: "Smooth walks", below
make carry-check                # (Stage 578) O50: a bottle carried by hand (data/plays/carried.json), each frame of its moves held to the truth on the pass's own frames (some 4 min; ctest carry_record, the long tier), against the record of how torn each mark stands (bench/carry/; make carry-record writes it, APPROVED=1 for a row worse); make carry-study SHOTS=dir: each mark's worst frame as a picture (CARRY=0: as before the stage)
make carry-gpu                  # (Stage 578) the same measure of the GPU's own frames: the play in the game, each frame as the pass shows it read back and held to the truth (LAB_TEAR; a window, time-limited, some 3 min; Stage 649: under the full ray limits, as make screenshots), against bench/carry/<play>_gpu.json (make carry-gpu-record writes it; CARRY=0: without the carry); (Stage 708) held where a change moves the carry's picture (the pass, its host, the screen's composing, the carry's files); (Stage 776) on main after the land, by tools/main_holds.py (LAND_CARRY=1: at make land too); (Stage 1737) LAB_TEAR_FILM=DIR: each judged frame of a move written as shown | truth | kinds (a film at the game's pace; LAB_TEAR_FRAMES=1 prints each frame's counts)
make shares-record ID=a,b       # (Stage 332) each reason's share measured on the runners and merged into data/shares.json (none named: every experiment); ctest shares_drift holds it to the golden records: a record moved past a tenth of its gap wants it again
make smell-check                # (Stage 593) the smell pipeline's own tests (tools/smell/README.md: smell-env, smell-fetch, smell-e1, smell-remote; outside every gate)
make smell-page                 # (Stage 598) every candidate look of a smell on one page (smell-e0, smell-axes, smell-cost: tools/smell/README.md)
make smell-rank                 # (Stage 602) a smell's mappings by the looks, cross-validated (smell-tables on the GPU, smell-rendered, smell-report: tools/smell/README.md); (Stage 607) ON= BY=: the encoder trained against and the one that scores; smell-agree A= B=: two encoders' mappings compared
make smell-learned KIND=bands   # (Stage 619) a mapping trained through a look's own pictures, on the GPU (SPACE= LINEAR=1 WARM= ; SPEND= MOST=: in short holds, the same command goes on); smell-dream (pictures by gradient), smell-procedural and smell-speak (the bands), smell-told, smell-texts: tools/smell/README.md
make smell-found WIDE=1 NAME=wide  # (Stage 654) the wide table of looks (a look for each distinct words of the lab's rows and of every compound the sources describe), a part at a time on the GPU, kept after each part: the same command goes on where it stopped (SPEND=860 within a hold); smell-tell MODEL=table:wide its measures; smell-relatives TABLE=wide a compound with no row, on the rows' own numbers
make smell-review [CHECK=1] [BACKDROP=<a picture of the game's screen> BOX=l,t,r,b] [FILE=<saved answers> RECORD=1]  # (Stage 658) the review page, every look drawn live by the bands' shader (build/smell/review.html; CHECK=1: a headless Chrome has it check itself); FILE=: what its saved answers hold. make smell-store [MOST_GB=] [DRY=1]: the smell store's size by its parts, held to its most (12 GB of what it downloads and makes, SMELL_STORE_MOST_GB) after every smell command; make smell-tell SHARP=1: the measures on the looks with their edge a pixel wide
make smell-found EDGE=two [SIDE=224] [START=<kept table> RATE=0.02 STEPS=60] [PIN='name=value,...'] [L1=]  # (Stage 659) a table whose looks learn their edge's two softnesses (EDGE=sharp: found with a pixel's edge); START=: begun from a kept table's rows (a polish); PIN=: numbers held for every row; L1=: a price on the form's numbers by their distance from nothing. make smell-knobs TABLES='name=label;...' [CHECK=1]: the knobs' panel (build/smell/knobs.html), every number of a row a slider, drawn live
make smell-middle NAME=<kept as> OF=<start>,<start>,... [AGAINST=<table>] [OWN=<the lab's final table>]  # (Stage 659) one table of several starts': each row from its most central start (the L1 medoid; HOW=median: the plain middle). make smell-rest NAME=<table> [KEEP=<kept as>] [KEEP_LAB=] [SEEN=0.02,0.05] [KIND=1]: its numbers put at their nothing where under SEEN of a look's pixels change noticeably and the recognition holds. make smell-found WIDE=1 NAME=<kept as> START=<table> RATE=0.02 STEPS=60: a wide table polished a part at a time
make smell-tell MODEL=<name>    # (Stage 639) whether smells are told apart by a kept mapping's looks, or a found table's (smell-found: a table with no mapping, ADD=id a row added to it; smell-learned TELL=2: a mapping trained to; smell-relatives: a compound with no row): tools/smell/README.md
make smell-row ID=<species>     # (Stage 637) a compound's smell, the one procedure ("A compound's smell", below): what every source says of it and its row drafted; then make smell-table
make smell-gallery              # (Stage 603) the blind gallery of a smell's finalists (CHECK=1: walked by a headless browser); smell-verdict FILE= ranks its saved choices; smell-judge STEP=estimate|sheet|send YES=1|take (send is paid: the user's go first)
make ask SUMMARY='...'          # (Stage 599) a stage's sign-off asked of the inbox (LOOK=, QUESTION=, EVIDENCE=); make ask-wait COMMIT=1 && make land in the background: its verdict, signed its commit made (Stage 864; Stage 1018: the inbox's sign-off queues the tip asked itself, no worktree touched, the session's land then finding it queued); make inbox: the inbox session's
make ask KIND=question SUMMARY='...' QUESTION='...'   # (Stage 609) any other question for the user, asked of the inbox first; make ask-wait ID=n: 0 answered, 4 the user's (ask them now, with the inbox's opinion)
make approvals                  # (Stage 597) the readings recorded beyond their resolution, the stages gone on, for the user to look at (DONE=1,2 or DONE=all: taken; Stage 631: each list's mover and its ranked moves, the answer's first; FULL=1 every big move; BISECT=n|all a train's lists' mover found on the runners; Stage 1474: one entry a move of main's record, a branch's lists from its land on: ALL=1 says which wait; DROP=N WHY='...': a stage given up)
make known-wrongs               # (Stage 1475) every known-wrong test, its id, owner, the user's word and what ends it (CHECK=1: the lint)
make pace-hold [ONLY='a b']     # (Stage 676) the short experiments' cost in instructions held to data/pace.json's ceilings, a quarter over at most (one just over is played again, the least of three: Stage 1109; the Mac; about a minute; held where a change moved the game or its data; Stage 776: on main after the land, by tools/main_holds.py, an ALARM to the inbox on failure; LAND_PACE=1: at make land too)
make pace-work ONLY='a b' [WHY='Stage N: what it pays for (the user, DATE)'] [OWED='since Stage N; NAME owes the fix'] [PAID=RUN]  # (Stage 1539: a debt goes only on PAID=, a gate whose pace job says it is no longer dearer) (Stage 676) their ceilings made again: a lower cost written, one over a quarter dearer refused without WHY= (the ceiling raised, WHY kept: a slower pace is the user's alone to accept, asked of the inbox) or OWED= (the ceiling kept, the cost beside it a second one, said at every gate until it is fixed)
make records                    # (Stage 416) a behaviour stage's records in one chain: verify-record (APPROVED=1 as its), pace-parts, times-record, then shares-pending (a record moved past its shares: named in bench/verify/shares_pending.txt, measured on main after the land, written in by the next train) and shares-smoke (once over on the runners; SMOKE=0 not)
```

- Native tests: doctest `TEST_CASE`s in `native/tests/*.cpp` (`chem_tests`) and `native/tests/game/*.cpp` (`lab_tests`); names end with their stage, `(Stage N)`. Each test case of either is a ctest entry (since Stage 68 for `chem_tests`; Stage 1497 put it so here): `chem_tests.<file>.<n>`, `lab_tests.<file>.<n>`; a `// ctest: parts N` or `// ctest: threads N` line before a case splits its loop or gives it threads), run side by side; a test that holds many pixels to the brute-force truth leans on the reference's own threads (`LAB_THREADS`) and, under the sanitizers, samples sparsely (`sparse()`, `tests/support/sparse.hpp`): `docs/WORKFLOW.md`. A simulation several cases start from is played once, by a ctest fixture (`// ctest: fixture setup NAME` before the case that plays it, `// ctest: fixture NAME` before those that read it; `tests/support/fixtures.hpp`; the demo's: `test_demo_record.cpp`). The sanitizer build's labs check no invariant (`LAB_CHECK=0`: the release build checks every one on the same steps; `chem_tests` keeps them under the sanitizers). The result cache and the build cache are shared by every worktree (`~/Library/Caches/chem-game-v2/`; Stage 68).
- **One full gate at a time on the machine** (`tools/gate_queue.sh`, `docs/WORKFLOW.md`): `make gates` and `gates-full` take a ticket in a queue every worktree shares (`~/Library/Caches/chem-game-v2/gate_queue`) and run in the order they asked; `make gate`, `quick` and `check` run at once, niced (Stage 118). `GATE_QUEUE=0`: beside the others. ctest `gate_queue`.
- **Fetched data is documented and held to its source**: any data fetched from outside and used to change or fix the code (a measured or fitted value, a constant, a calibration) is documented in full (`docs/DATA_SOURCES.md`: the source, what was read, the fit, the confidence) and has a gate test that runs the model at the source's own conditions and checks what the source measured (the measured kinetics: `native/tests/test_measured.cpp`), so a change to the data or to the code that reads it fails the gate. Every number in `data/` has an entry in `data/sources.json` (measured with its tests and doc rows, calibrated with why, estimated with its method and error, or design; one entry a value; but for a design, the `licence` its source is used under, Stage 510); ctest `data_sources` fails on one without, so new data cannot enter undocumented or untested.
- **Works are cited by id** (Stage 1040): a new `data/sources.json` entry carries `"refs": [ids]` from the start, the
  works it names in `data/references.json` (`"refs": []` where it names none); `tools/references.py cite KEY IDS` adds
  them. Entries from stages made before 1040 warn, naming their stage, until 2026-12-26 01:00 UTC, and fail after it.

## The three build trees

| Tree | Built by | Contains | Used for |
|---|---|---|---|
| `native/build-core` | `make core` | the tests, `chem_tool`, the C API; no godot-cpp | the inner loop and every ctest gate |
| `native/build` | `make native` | the GDExtension Godot loads; no tests | running the game, the Godot suite |
| `native/build-asan` | `make native-asan` | the tests under ASan+UBSan, Debug at -O2; no godot-cpp | the merge gate |

The first `make native` compiles godot-cpp (about 1100 files) with 4 jobs; later builds use every core.

## The three gates

| Command | When | What |
|---|---|---|
| `make check` | while working | `make core`, then ctest (`AREA=core\|lab`, or `TC=<doctest filter>`) |
| `make gate` | before every commit | core, ctest's fast tier (Stage 118: no entry whose quietest recent run took over 10 s, `GATE_FAST_S`; `GATE_FAST_S=0` every entry), the extension, the Godot host's suite, goldens unchanged; through the result cache |
| `make gates` | optional (Stage 119: a stage closes on the commit gate and the pre-land; a land passes the fast tier, `make land`; main's verification runs every entry after): when a stage wants the long tier or the sanitizers before it lands | the same, its cache taking only what passed at a merge gate, and ctest under ASan+UBSan side by side with it from the start: of the sanitizers', the entries of 30 s or less in the release tree and 20 s or less under them; the truth's heaviest comparisons every third sample (`LAB_SPARSE=3`) |
| `make gates-full` | before a release, and when a change touches what only the long plays reach (Stage 68) | the merge gate with every sample (`LAB_SPARSE=1`) and every entry under the sanitizers |

`SKIP_GODOT=1 make gate` runs every engine-free gate. Every gate runs even after a failure; the
summary table gives each gate's seconds and result, the log directory, and each ctest run's summed
seconds and its slowest entries (Stage 68: a slow new test is seen at its first gate).

## One gate at a time

A gate fills every core, and several sessions work on this machine, each in a worktree of its own. Three gates
side by side took three times as long each (2026-11-28: a load of 60 to 77 on 12 cores; a commit gate of 9 minutes
took 29), and tests that hold a time budget failed for the load alone. So a heavy run waits its turn
(`tools/gate_queue.sh`): the full gates (`make gates`, `make gates-full`) and main's verification take a ticket in a
queue every worktree shares (`~/Library/Caches/chem-game-v2/gate_queue`) and run in the order they asked, one at a
time (Stage 118: a commit gate, `make quick` and `make check` run at once, niced; below). A waiting run names what it
waits behind and since when.

- A ticket is a file named by the second it was taken and its process. A ticket whose process is gone is swept by
  whoever looks next: a run that was killed holds nobody.
- The wait is bounded: after an hour (`GATE_QUEUE_WAIT_S`) a run goes on beside what is there, saying so.
- `GATE_QUEUE=0`: no queue, as before. A run started by a queued run (a gate's own ctest) asks no more
  (`GATE_QUEUE_HELD`).
- Not queued: builds (`make core`, `make native`; the build cache is shared), one doctest filter
  (`make check TC=`, `LTC=`, `LSF=`), a single binary run by hand, the game.
- It helps only once every worktree's branch has it: a branch without it runs beside the queue.
- ctest `gate_queue` (`tools/test_gate_queue.sh`) holds it to this: the order, no overlap for runs asked at once,
  a dead ticket, the command's status, the bound.
- (Stage 118) **Only the full gates queue.** `make gates`, `make gates-full` take a ticket; a commit gate, `make
  quick` and `make check` are a few minutes of short entries (the fast tier) and run at once, niced: a short run no
  longer waits out another worktree's full gate (a commit gate waited 594 s behind a `make quick`, 2026-11-29).
  (Stage 123) Main's verification takes a ticket like `make gates`'s, at the gates' priority.
- (Stage 118) **The gates run niced** (`GATE_NICE`, 10): a build the user waits on, the game, and a land run above
  them. A land (`make land`, `make pre-land`) takes no ticket.
- (Stage 189) **The long runs in the scheduler's utility class** (`tools/qos.sh CLASS COMMAND...`): on macOS `nice`
  keeps no run off the performance cores (2026-12-04: main's verification held 4-5 of them 9 hours of 24, at a load of
  42-48 on 12 cores). In the utility class a run yields to every build and run a person waits on, and takes every
  core when the machine is quiet; measured under that day's load, a spinning loop ran a sixth as fast as at the
  default class (background: a thirtieth, the efficiency cores alone). In it: the sanitizers' gate of `make gates` and
  of main's verification (`GATE_ASAN_QOS`: `utility`, `background` or `none`), `make impact-map`,
  `tools/converge_survey.py` (`CHEM_SURVEY_QOS`). Never what measures CPU time: the `verify_golden.*` entries
  (since Stage 399 they hold each experiment's pace) and `tools/pace_survey.py` (`data/pace.json`'s floors are the
  performance cores' seconds); the sanitizers' tree holds no pace check. A session's own long ad hoc run (pictures, a survey, an uncached check) goes the same way:
  `tools/qos.sh utility COMMAND`, a few processes, not one a core.
- (Stage 189) **Evidence that must outlive a reboot**: `~/Library/Caches/chem-game-v2/wip/<topic>/`, not a session's
  scratch under `/private/tmp` (a restart cleared a day's survey outputs, 2026-12-04).

## Merging main

(Stage 118.) Merging main into a branch was where a stage's landing went: 30 to 90 minutes a time, two to four times
a stage, nearly all of it bookkeeping. The files two stages both change now merge by themselves:

- **CHANGELOG.md** by git's union (`.gitattributes`): both entries kept. A branch heads its entry `## Unreleased
  (DATE, Stage N; ...)`; `make land` gives it its version. ctest `changelog_form` holds what a union cannot judge:
  the headings' form, no stage heading two entries, no markers, the newest version GAME_SPEC's. (Stage 358) Then
  settled by `tools/merge_changelog.py`, the train's own rule (`settle`): an Unreleased entry of a stage main
  released goes where nothing of it is new (the heading a union left alone above the released entry: 348's and 352's
  on 2026-12-09); the Unreleased entries of stages not released go first. What is still wrong, the lint says.
- **GAME_SPEC.md's Version line** is not edited on a branch: landing writes it (0.N.0 when N is past main's minor
  version, else main's next patch: the history's own rule, as 0.91.1 was Stage 89's after Stage 91).
- **The data's JSON** (`data/**/*.json`) by `tools/merge_tables.py`: a three-way merge of the values written as
  main's text with the branch's changes spliced in, the formatting kept. An object's members by key; an array's
  elements aligned by who they are (`id`, `symbol`, `name`, a Pitzer pair), an unnamed one edited in place as that
  one changed; a sources path's `{a,b}` list and a note's prose merged as lists of names and of words. What both
  added at one place: main's first (a table's order is its ids, and main's are given out already). What both sides
  changed unlike: git's markers, as before. On the merges of the last 30 stages it agreed with the hand resolution
  51 times in 51, 16 of them merges git's line merge could not make.
- **A session's record** (`bench/sessions/*.jsonl`, and since Stage 1098 its `*.results.txt`) by `tools/merge_golden.sh`: ours kept and marked
  (`.git/.../golden_rerecord`) for re-recording on the merged build; the goldens gate fails while the mark stands.
- (Stage 358) **The shader's budgets** (`tools/shader_budget.json`, `tools/pass_budget.json`) by
  `tools/merge_budget.sh`: ours kept and marked (`.git/.../budget_rewrite`). The train writes them again on the
  merged source (six seconds) and commits them; in a worktree, `make budgets` does, and the gate fails while the mark
  stands. Before, two stages that each grew the shader conflicted on the same numbers (three branches left out of a
  train, 12-07 to 12-09).
- (Stage 1097) **The credits** (`data/CREDITS.md`, written from `data/sources.json` and `data/references.json` by
  `tools/credits.py --write`) the same way: ours kept, marked, written again on the merged data by the train or
  `make budgets`; `credits_drift` holds the result. Before, a conflict in it alone held 693 and nine stages behind it.
- (Stage 1919) **The puzzles' places** (`docs/roadmap/PUZZLE_PLACES.md`, written from `data/puzzles.json` by
  `tools/puzzle_places.py --write`) the same way; `test_puzzle_numbers.cpp` holds the result.
- (Stage 1937) **What every puzzle stage edits**, a puzzle at a time: `docs/roadmap/PUZZLE_WALKTHROUGHS.md` and the tests' lists
  (`native/tests/data/puzzle_floors.txt`, `puzzle_goals.txt`, `puzzle_mysteries.txt`) by `tools/merge_sections.py`, `puzzles_written.json` by
  `merge_tables.py`. A paragraph or a row both sides changed stops. A new puzzle: its rows, then `python3 -I tools/puzzle_goals.py --write`. A goal or a
  puzzle taken out is named in the stage's `docs/TDD_*.md` as `puzzle.goal` or `puzzle` (`puzzle_goals.py gone`; `make ask` refuses without).
- (Stage 1937) In the data's JSON an entry one side moved stays moved; moved by both to two places, it stops.
- (Stage 359) **An experiment's records** (`bench/verify/ID*.jsonl`, `data/pace.json`, `data/times.json`,
  `data/shares.json`) by `tools/merge_records.py`: the data files by value, as `merge_tables.py` merges them; where
  both sides made the same experiment's, and not alike, one side's is kept (main's in a data file, ours in
  `bench/verify`) and the experiment marked (`.git/.../records_remake`). The train (and `make pre-land`) makes its
  golden record, time and pace floor again on the merged build (`tools/land.py`'s `records_remade`: the record within
  its readings' resolutions of the kept one, else left out for the user) and commits them; in a worktree, `make
  remake` does; (Stage 1008) the gate warns while the mark stands and does not fail: the train makes them once on its
  tip. A branch does not run `make records` after merging main unless its own code moved them: (Stage 1008) the train
  marks the branch's own records made before main's game files moved (at most ten; a larger set CI's runners judge,
  and those it finds moved are made after, Stage 618) and makes them on its tip before its CI. (Stage 503, `docs/TDD_503_RECORDS_CHECKED_FIRST.md`) First its
  files are taken whole from the side that moved it and checked on the merged build: there digest for digest, nothing
  is made again. Shares are not measured on a merge: `shares_drift` holds
  them. (Stage 416) An experiment whose record moved past its shares is named in `bench/verify/shares_pending.txt`
  (the train and `make remake` name those they made again), and `shares_drift` holds it to D34 alone. (Stage 456)
  The list merges by experiment (`tools/merge_lines.py`, the driver `pending`): an id either side took out stays out,
  one either side added or marked again is kept. git's union, before, brought back an id a train had taken out where
  a branch added another beside it, and its shares were measured again after the next land.
- (Stage 801; the user, 2026-12-22, inbox q371: "Recommendation approved") **The digest records are made on GitHub's
  runners.** `make verify-record` (and `make records`' first step) runs `tools/records_fan.py remote`: each experiment's
  `chem_tool verify ID --record bench/verify` on the runners (`tools/remote.py cmd`, the experiments over its shards),
  its digests and readings (`ID.jsonl`, `ID.readings.jsonl`) written back into `bench/verify` here, a reading beyond
  its resolution listed for the user here as before. The lab is Linux's bit for bit (Stage 257), proven byte for byte
  against the Mac's (runs 51155867679, 51158112445: 20 files of 20). A points file is placed by the machine's CPU share,
  a timing record: refused from a runner, made here by `make pace-parts` (`make records` runs it next). `LOCAL=only`
  (or `RECORDS_REMOTE=0`): on this Mac. The timing records (times, pace's parts and floors, points) and the sessions
  stay the Mac's.
- (Stage 416) **Shares are measured on main, after the land.** A behaviour stage makes its records with `make records`
  (`APPROVED=1` as `verify-record`'s): the golden records, pace's parts, the times (the Mac's, `LOCAL=only`; Stage 458:
  the experiments side by side, `RECORD_JOBS` at a time, `tools/records_fan.py`, some 15 minutes in all), then
  `make shares-pending` (each experiment whose golden record moved past its shares named in the list) and `make
  shares-smoke` (those measured once over on the runners, one player, nothing kept: a crash shows on the branch;
  `SMOKE=0` not). After the land the conductor measures main's pending experiments on the runners in the background
  (`tools/shares.py follow`, its log `shares_follow.log` in the land's cache), and the next train writes them in and
  takes them out of the list, each where its golden record is still the one measured. `make shares-record ID=...`
  still measures them on the branch, for a stage that wants them before it lands.
- **CLAUDE.md** is a map; what each directory holds, stage by stage, is `docs/ARCHITECTURE.md`, a clause a line, so
  two stages add different lines.
- (Stage 275) **`docs/ARCHITECTURE.md` and `docs/roadmap/REQUIREMENTS.md`** by `tools/merge_added.py`: git's own
  three-way merge, and where both sides added lines at one place (the base had none there), both kept, ours first,
  a line both added once. Where both changed a line the base had (two stages editing one requirement's row), git's
  markers, as before. On Stage 253's eight merges of main (2026-12-06/07) it made the hand resolution in all eight,
  the one git left with three conflicts among them (two stages' lines in another order).
- **No count of a table in a test**: a test that checks every species, vessel or entry was met compares with what
  the data holds (`test_sources.cpp`'s retired units, `test_lab.cpp`'s vessels), not a number two stages both edit.

The drivers are registered in the clone's git config by `tools/setup_git.sh` (every make runs it; it also checks out
a new worktree's godot-cpp) and run from a copy in the shared git directory (`.git/chem-drivers/`): a branch merging
main for the first time has no `tools/merge_tables.py` of its own yet. Such a branch merges with main's attributes,
`git --attr-source=main merge main` (what `make land` does). (Stage 359) The train, `make pre-land` and `make land`'s
probe merge by main's attributes always (the train's tip's), so a branch from before a new driver merges by it too. ctest `merge_drivers` holds them in a scratch
repository.

## The review gate (Stage 1591)

(Stage 1786, `docs/TDD_1786_REVIEWED_AFTER_LANDING.md`; the user, 2026-12-31) No stage needs a review before it lands. `make ask` lists each line of main's tests
that the stage changes or takes out (`tools/changed_tests.py`, no model), and it lands once the Judge has ruled on each: `make inbox-rule ID= PLACE= RULING=allowed WORDS=`,
`no_less WHY=`, `stricter WHY=` (made tighter: the old figure, the new, what fails now) or `refused WHY=`; (Stage 1788)
`reasonable WHY=` (made looser, where that is plain: the old, the new, what no longer fails and why it is plain; refused for a record, a known wrong, a skip, measured data and invariants).
(Stage 1871) A place that the program calls a skip, a test put aside or a way out is the user's own words alone, even where the word only stands in a new tool's own text: word a text without it.
(Stage 1915) A ruling is asked from the worktree that has the branch checked out.
(Stage 1924) A place ruled on already, letter for letter, takes that ruling where the branch holds the commit that was ruled on ("carried from request N"); a refusal is carried as a refusal. The user's own permission, a record and a ruling taken back (`review_rulings.WITHDRAWN`) are not carried, and the daily audit reads three carried ones again. The drawing code's two budgets (`tools/shader_budget.json`, `tools/pass_budget.json`) the Judge may raise (`reasonable`) where the drawing was measured no slower, both figures in WHY. A return that leaves only a lambda is no way out, and a new case put in under a changed line is not compared with it.

(Stage 1788, `docs/TDD_1788_THE_REVIEW_AFTER_LANDING.md`) `make review-landed`, hourly from the inbox's wake.sh and mostly nothing: once main's full run and verify-main have both finished on
a main with stages not yet read, Opus reads all that landed since the last round, each session's stages together, at most every 6 h. `SHOW=1` what is open (`ALL=1` every finding), `NUMBERS=1` what
the trial is judged by on 2027-01-09. `make claim REPAIR=F12 TOPIC=` claims a repair, whose landing closes the finding; `python3 -I tools/review_landed.py refute F12 'why'` is Watch's or the Judge's, and so are `mended F12 STAGE`, `own F12 NAME` and `again STAGE` (Stage 1871: one left unread, read once more).

What follows of who needs a review before landing is how it was until then; the rest holds where one is made.

(The user, 2026-12-26, `docs/TDD_1591_REVIEW_GATE.md`.) A stage written by a cheaper model is signed and landed only with a passing
review of its commit by Opus or Fable. `make review` (committed, its gate passed, the last findings
answered, in the background; `AGAIN=1` anew; `WITHOUT_GATE='why'`, Stage 1639), `make review-show [SHA=]`,
`make review-check [B=stage-N]`: whether a sign-off would be refused for it, and why. A place that judges less is no
blocker: the inbox rules on it once (Stage 1696, `make inbox-rule ID= PLACE= RULING=allowed WORDS=` the user's, as recorded, or
`RULING=refused WHY=`; a bare "approved" counts only where it was said of that request or stage, Stage 1700), and nothing lands before. One refused whose mend
stands elsewhere: `make review-again PLACE=n MEND=file:line COMMIT= WHY=` asks once more (Stage 1703). A test
only moved or reworded: `RULING=no_less WHY=`, refused where a number or a wait changed or a check went, told to the user weekly (Stage 1705). `make fail-first` (Stage 1697,
`docs/TDD_1697_FAIL_FIRST.md`), beside the gate: the test cases the stage adds or changes, run on the runners on main without the
stage; `make review` and `make ask` want it. A case that passes there is mended, or has its line in the TDD: `passes on base: <the
case's name>: <the reason>`. `make review-audit` (Stage 1632; Stage 1702,
`docs/TDD_1702_THE_WIDER_AUDIT.md`): the day's audit by Fable, of everything that makes landings, the reviews among it; a stage that builds
one of its decisions says so in its document's head ("audit 2026-12-29, decision 1"); `make review-card`: what the reviews cost and were worth. `make review-shadow [SHOW=1]` (Stage 1642): unreviewed
Opus stages read after they landed, blocking nothing: ended at 17 by Stage 1788, whose review reads every stage. `tools/review/`: `required.json` who needs one
(the user's file), `routing.json` who reviews what, `prompt_vN.md` what the reviewer is told. (Stage 1668) What judges is compared with main: a test the
stage added itself, never on main, may go where the reviewer says no cover is lost. The inbox goes past it with a reason
alone: `make inbox-decide ... REVIEW_OVERRIDE='why'`. (Stage 1734, `docs/TDD_1734_FABLE_READS_THE_FINAL_VERSION.md`; the user,
2026-12-29: "Fable: C.") A science stage (`routing.json`) is read each round by Opus, and once by Fable, whole, on its final version:
`make review` again after the rounds have passed. After Fable's pass only `docs/`, `CHANGELOG.md` and main merged may follow.
`make review-show FINAL=1`: that read; `make review-finals`: what it found that the rounds had passed, by stage.
(Stage 1767, `docs/TDD_1767_A_PASS_ENDS_THE_ROUNDS.md`) After two passes in a row `make review` buys no third, nor a second final after one that passed, but for
`WHY='...'`, kept for the audit; a block, or documents alone, need none. The majors left on a pass are named in the ask and kept in `inbox/left_majors.tsv`.
`make review-long`: the open branches past 8 reviews or 24 h since their first.

## Sign-off: the inbox (Stage 599)

(The user, 2026-12-19, `docs/TDD_599_INBOX.md`.) A stage's sign-off is asked of the inbox, not of the user in its
session: `make ask SUMMARY='what it does, what moved' [LOOK='cd <worktree> && make run'] [QUESTION='...']
[EVIDENCE='a.png,b.png']` (after `make play-ready` where a look is asked), then `make ask-wait` in the background.
The inbox session judges every request on the user's behalf: it signs it off (`Stage N: signed off by the inbox, on
the user's behalf (DATE; inbox request R)`, then `make land`), rejects it where the user plainly would (its why:
fix, ask again), or brings it to the user, whose verdict ends the wait. It keeps every verdict and its notes on what
the user cares about (`~/Library/Caches/chem-game-v2/inbox/`: `verdicts.jsonl`, `taste.md`).

(Stage 1627, `docs/TDD_1627_THE_GATE_LOOKED_FOR.md`.) `make ask` looks for the gate that passed on what is asked (`tools/ask_gate.py`):
none, and it is not asked, or INCOMPLETE; words that claim one that did not pass are refused.
(Stage 1947, `docs/TDD_1947_LEFT_OUT_TESTS_AT_THE_ASK.md`.) It then reads which tests that gate left out for their time, and names
those the stage is about (`tools/left_tests.py`): a test file the change touches or its document names, and a test of a stage that the
changed places of the code name. They run by name first: it prints the one command. (Stage 1969: its run is sampled as the gate is, and counts but for a file that
calls `sparse()`, where the command says `SPARSE=1`.) `python3 -I tools/left_tests.py` says it beforehand.
(Stage 864, `docs/TDD_864_SIGNOFF_BY_THE_TOOL.md`.) `make ask-wait ID=n COMMIT=1 && make land` in the background: the wait
makes the sign-off commit itself, only where the request is signed. Put no pipe after the wait: it hides a rejection.
`make land` looks every sign-off's request up, the user's too, and refuses one that names none.

(Stage 609, the user, 2026-12-20, `docs/TDD_609_QUESTIONS_TO_THE_INBOX.md`.) Every other question for the user is asked
of the inbox first as well: `make ask KIND=question SUMMARY='...' QUESTION='the options, your recommendation'
[LOOK='cd <worktree> && make ...']`, then `make ask-wait ID=n` in the background. Exit 0: the inbox answered it on the
user's behalf (its answer printed). (Stage 617) One the inbox brings to the user is waited for in the same way: the
user reads the inbox session alone and answers through it. A question is a request of its own: it neither replaces the branch's sign-off request
nor is replaced by it.

## Landing

(Stage 118; the user's goal: a land in well under 5 minutes, 5 minutes the bound.)

- (Stage 774, `docs/TDD_774_BIGGER_TRAINS.md`) **Bigger trains.** A train takes every boarded branch, the highest
  priority first, up to `LAND_TRAIN_MOST` (6). There is one lane a kind (`LAND_LANES=1`). `LAND_BATCH=0` and
  `LAND_LANES=2` restore the earlier behaviour: priority 1 apart, and second lanes.

- (Stage 771, `docs/TDD_771_LANDS_ALONE.md`; Flow's levers A and B, the inbox's yes for tooling, the user's for the
  game: "Recommendation approved", 2026-12-22) **A branch whose own gate passed lands alone.** Each round, the
  conductor takes one queued branch, of either kind, whose own gate (stage.yml, commit level) passed on its tip or
  below it through documents. Where that verdict holds on main as a train's holds over main's moves (`carried_over`: no
  file both change but documents, and no entry both reach; the scripts both reach run again here), it is made on main
  as a train is and pushed, with no train and no full gate. Main's verification is the backstop, and failures are
  fixed forward. Otherwise it waits for its lane's train, as before. `LAND_DIRECT=0` sends every branch by a train;
  `LAND_DIRECT_GAME=0` sends the game's.

- (Stage 726, the user, 2026-12-22: "a remote cleanup phase which deletes unused branches from remote") **The remote
  cleaned up.** Once a train lands a branch, the branch and its `land/` branch are deleted on origin where main holds
  their tips (one queued again, or pushed since, kept: each deletion has its lease); the worktree's local branch stays.
  `make branches` lists origin's branches main holds that nothing uses (a worktree here on it, the train's queue, an
  inbox request still open) and `DELETE=1` deletes them; a branch main does not hold is listed and never deleted (the
  user decides those). The tools' own refs are left to them (`run/`, `gate/`: `tools/remote.py prune`; `land/train*`,
  `smoke/`, `package/`, `smooth-blame/`).
- **`make pre-land`** (optional since Stage 306), in the background while the user tests: main merged into a scratch copy of the branch
  (`.claude/worktrees/<worktree>.land`, kept for its builds) and its **fast tier** run there: the commit gate with
  no entry measured over 10 s (`GATE_FAST_S`), at full priority and out of the queue. Its result is kept by the
  branch's and main's commits (`tools/land.py status`). (Stage 119) It is the stage's close with the commit gate:
  `make gates` is not asked for (every stage's full gate repeated main's verification, and loaded the machine for
  everyone's lands).
- **Kept current** (Stage 119; under the train, Stage 285: once, below): a pre-land that finds main moved while it ran runs again on the new tip; each land
  starts `tools/land.py refresh` in the background, which makes every other branch's pre-land again on the new main,
  one at a time and a little below a land (`LAND_NICE`, 5); one pre-land of a branch at a time (a lock: a land or an
  agent's `make pre-land` waits for a refresh's, then takes it). So a sign-off after another stage landed still finds
  its pre-land on main's tip (2026-11-30: a pre-land on a main that had just moved, 509 s).
  (Stage 451, `docs/TDD_451_REFRESH_READS_RECORDS.md`) **A refresh no longer makes pre-lands again** unless
  `LAND_REFRESH_PRE=1`: it forgets the land records of branches merged or gone, and that is all. From 2026-12-08 to
  13 every refresh failed before making one, reading the train's queue (a list) as a branch's record, with nothing
  missed; the train's gate is a land's. On its way it deleted the shares' follow-up (Stage 416), and each land's
  follow-up measured again what the last had measured. A refresh reads a file as a branch's record only where it is
  one (`land.a_state`: never the queue, `shares_follow.json` or the train's `train.*.json`, those pruned after a week).
- **On a budget** (Stage 120; the user's rule, 2026-11-30: a land needs enough confidence that nothing is broken for
  most cases, not all; the full check ten minutes after a land is for the rest): of the entries the merge changed,
  the cheapest first, as many as fit `GATE_TEST_BUDGET_S` (30) seconds of the machine's cores by their quietest
  measured cost; what is left is named (`left to main's verification`) and main's verification runs it with
  everything else. Where both sides changed what most entries reach (Stage 119 on Stage 116: 787 entries, 250 s
  under a load of 59), a land runs the 30 s of them that tell the most for their cost.
  (Stage 459, `docs/TDD_459_TOOLS_TESTED.md`) **A branch that changed the tooling runs its tool entries outside the
  budget**: every entry of a script of `tools/` (66, some 90 s of CPU), each up to `GATE_TOOL_MOST_S` (60 s), where
  the branch changed `tools/`, `.gitattributes`, the Makefile, `gates.sh`, `.github/` or `native/CMakeLists.txt`.
  Stage 456's own CI gate failed on an entry the budget had left to CI.
  (Stage 678, `docs/TDD_678_WHAT_THE_BUDGET_LEAVES.md`) **An entry this Mac never timed costs what the runners measured**
  (the newest passed full gate's, fetched once a day). **An entry whose own test file or data file the branch changed runs
  outside the budget**, up to one more budget of them. What is left is counted, every name in
  `native/build-core/Testing/left_out.txt`.
- (Stage 787; the user, 2026-12-22) **Before a land: the build and what the change reaches, briefly. The rest is main's**:
  the long entries and records (`main (full)`), the sanitizers (`verify-main`), every experiment's smooth walk (`smooth.yml`,
  every six hours). A failure there is fixed forward by the stage it names; nothing is accepted by moving.
- (Stage 1688, `docs/TDD_1688_A_CUT_WALK_SAYS_SO.md`) A walk out of time keeps what it found, says its step (`cut`) and is no pass; the
  last line names each. `chem_tool smooth ID@A-B` walks steps A to B; `PARTS` (`tools/smooth_record.py`) names those always cut so.
- (Stage 787; before, Stage 678: one a stage) **No full smooth walk before a land** (464 runner-minutes): refused without
  `AGAIN='why'`.
  - First walk the few experiments the change is most likely to touch (`make smooth-check ID=a,b`).
  - Where the full walk finds a row and the fix is narrow, walk again only what the fix reaches, and say so in the ask.
  - A merge of main alone asks for no new walk. Nor does a stage whose digests all hold and that changes no drawing.
  - (Stage 724, `docs/TDD_724_ONE_WALK.md`) A stage's second full walk is refused (`!! smooth: refused: ... had a full
    walk already`), naming what the stage changed since the last that a walk runs: the experiments its changed files
    name (walk those: `make smooth-check ID=a,b`), the code and data that may reach any, or that nothing a walk runs
    changed (documents, tests, tools, other hosts, main's files alone). `AGAIN='why'` walks every experiment again, the
    reason noted (say it in the ask). The same holds for a walk asked by hand (`make remote CMD='... smooth {item}'`
    over every experiment, `AGAIN=` there too).
- (Stage 678) **The long experiments' instructions, once a day** (`tools/pace_daily.py`, started by a `make` when no slot is
  held): main's tip held to `data/pace.json` where `make land`'s hold does not reach (`check_pace.py --hold TOOL long`); one
  dearer is an alarm to the inbox. By hand: `python3 -I tools/pace_daily.py run`; its log `~/Library/Caches/chem-game-v2/pace/daily.log`.
- (Stage 121) **The commit gate on the same budget** (the user, 2026-11-30: a stage from its start to main in about a
  minute, past the writing): what it leaves, the pre-land's budget takes next where the merge changed it, and main's
  verification runs everything. **A pre-land with nothing to merge takes the branch's own gate's pass**: a gate that
  passes on a clean tree writes its commit to `<git dir>/gate_passed`; a pre-land whose main has not moved, at that
  commit or one that changes only the stage's CHANGELOG entry and TDD doc (a sign-off), runs nothing.
- (Stage 193) **A land waits for CI** (`LAND_CI=1`, the default): after its fast tier, `make pre-land` pushes its merge to
  `land/<branch>` and waits for CI's full gate there (`gate (full)`: every release entry on Linux (Stage 257: the Mac's
  records' too, the lab's bits the same there), the Godot suite; 15 to 30 minutes since Stage 224), at most `LAND_CI_WAIT_S` (90 minutes; (Stage 632) a train's run still going then is waited for while its jobs
  keep finishing, `LAND_CI_STALL_S` 30 minutes, up to `LAND_CI_HARD_S` 4 h, and past them its branches are queued again
  as they were, never failed: a second within a day asks the inbox); the
  machine's slots are held for the local tier alone, never for the wait; a local tier that cannot have them within
  `LOCAL_MOST_S` is left to CI's full gate. `make land` lands only a merge CI passed, or
  one whose tree differs from such a merge by the stage's CHANGELOG entry and TDD doc alone (the sign-off commit: no
  second run). It waits for CI before the landing lock, so another stage lands meanwhile, and then this pre-land is
  made again on main's new tip (and CI asked again). A refresh pushes its merges (while CI's queue is short) and does
  not wait: the sign-off's land waits for that run if it is still going. A failed run: its log (`gh run view RUN
  --log-failed`); a runner's failure, not the code's: `gh run rerun RUN --failed`, then `make pre-land` again.
  `LAND_CI=shadow`: Stage 192's (CI beside, the local tier decides); `LAND_CI=0`: the local fast tier alone, nothing
  pushed (GitHub down; the user's call). Run `make pre-land` and `make land` in the background: each may wait half an
  hour.
- (Stage 371) **Priorities, the user's say** (2026-12-09: "some PRs are more important than other and should go
  first on the train queue"): `make land PRIORITY=n` queues a branch at priority n (0 where none; queued again, it
  keeps its priority unless it gives one), `make land-priority B=stage-N P=n` sets a queued one's. The conductor takes
  the highest priority queued alone, in the queue's order, as a train of their own, and the same for the train it
  stacks while one is gated; the rest wait for the train after. A train under way is never changed. Stages that make
  every other's land faster or main green again go first (priority 1); the user decides the rest.
- (Stage 375) **Two lanes: the game's and the tooling's** (the user, 2026-12-09: a change to the train "shouldn't run
  the full CI of shaders and invariants ... it's an orthogonal change"). A queued branch whose change from its merge
  base with main is the tooling's alone rides the tooling lane: every file under `tools/`, `.github/` or `docs/`, or
  `Makefile`, `gates.sh`, `CHANGELOG.md`, `GAME_SPEC.md`, `CLAUDE.md`, `README.md`, `.gitignore`, `.gitattributes`;
  in `native/CMakeLists.txt` only a tool's self-test registered (its `add_test` and `set_property` lines, comments).
  Everything else is the game's. `make land LANE=game` keeps a branch on the game lane; `LAND_LANE=game` in the
  conductor's environment, every branch (as before).
  - The conductor runs each lane's trains on a thread of its own, side by side: a tooling train (`land/train-tools`,
    stacked `land/train-tools2`, scratch `.claude/worktrees/train-tools`) is made and gated while a game train is,
    on CI alone (no local tier, no culprit search here: its scratch has no build), its entries those its change
    reaches (the impact map). Priorities (Stage 371) hold within a lane.
  - One push of main at a time. Where main moved while a train was gated (the other lane landed), its verdict
    holds and it lands, made again on the new main, where main moved by its versions alone, or, a game train, by the
    tooling lane's files alone and none of them the train's own, and its merges on the new main differ only by main's
    change and the versions (`carried_over`, `remade_on`); otherwise it is gated again, as before. A tooling train is
    gated again over any game change (its entries may read what the game's changed).
  - (Stage 656) **A tooling train's verdict over a game land.** Before, a tooling train was gated again whenever main
    moved: on 12-20 ten passed CI and were made again (1,133 runner-minutes), and 628/632/641/642 passed five times
    in seven hours. Now it holds, and the train lands made again on the new main, where:
    - no file main changed is the train's own. A file both made the same does not count, nor a document or
      `native/CMakeLists.txt` that both changed, since the tooling lane's lines there are self-tests alone; those are
      looked at as main's changes. `Makefile` changed by both gates it again: it drives every gate.
    - no entry the train's change reaches, as the gate keys entries, also reaches what main changed. That is read
      from the tip's ctest listing (its scratch configured in `native/build-listing` in about a second, nothing
      built) and the impact map. Each entry's reach:
      - its `reads:` labels, and its map's files read;
      - the paths its command names, with a tools/ script's imports at any depth;
      - an unlabelled shell script under tools/: all of tools/;
      - an entry that runs a binary of the tree: any file of the game's;
      - an unlabelled script that is no self-test: anything.
    - Scripts both changes reach, each measured at most `LAND_RECHECK_MOST_S` (300 s), are run again here, under the
      slots, on the new tip (`recheck_here`; a failure gates it again). An entry that runs a binary gates it again.
    - Where the entries cannot be listed (no scratch at the tip, the configure failed), it is gated again.
    - `LAND_TOOLS_CARRY=0` restores the rule before Stage 656. The shares measured after a land are written into the
      game's trains alone, so a tooling train's change stays the tooling's.
  - What it leaves to main's verification: a game train and a tooling train landed together were not gated as one
    (a tool's new rule over a game stage's new data, say): main's gate after a land runs it.
- (Stage 276) **Lands go by a queue and a train** (`LAND_TRAIN=1`, the default; the user, 2026-12-07: no session's
  time spent waiting its turn, and no CI spent on what is not used): `make land` checks the sign-off, pushes the
  branch, puts it in the land queue (`~/Library/Caches/chem-game-v2/land/queue.json`, every worktree's) and starts
  the conductor if none runs (`tools/train.py conduct`, one at a time, `conductor.lock`; its log `land/train.log`). The
  conductor takes every branch in the queue at once (Stage 371: those of the highest priority queued alone, below):
  on main's tip, in a scratch worktree (`.claude/worktrees/train`),
  each merged in turn (`Stage N: main merged`, its version, `Merge Stage N: ...`, as a land alone makes them); a branch
  that conflicts with main or with one before it is left out with its reason and hint. (Stage 277) Where its merge
  marks sessions' records for re-recording, they are played on the train's build and re-recorded there (`Stage N: the
  sessions re-recorded on the merged build`) if every reading is the train's or the branch's, or within its
  instrument's resolution of one; else the branch is left out (`records`, what moved: the user's approval, then
  `make pre-land APPROVED=1` on the branch). (Stage 597, the user) Since, a reading beyond is recorded and listed for
  the user (`make approvals`) and the branch goes on; one with nothing to hold it to is still left out. (Stage 310) **An experiment played in parts** (`bench/verify/parts.json`)
  has its points checked on the train's build where a merge put them in doubt (no side has both the merged points
  and the merged lab: `land.parts_in_doubt`): its parts side by side (about 100 s); where one does not hold, its
  golden record and points are made again and its pace parts, the record held within its readings' resolutions.
  (Stage 367) **Once, on the train's tip**: each merge's doubt is collected (git alone), and after the last merge one
  build checks them all (with the records Stage 359's driver marked) and one commit holds what was made again (`The
  train: alum's points and pace parts made again on the merged build ...`). Before, each merge had a build and a
  check: some three minutes a stage, 30 minutes for a train of eleven. Where one moves beyond its resolution on the
  tip (or the build fails), the train is made again with the check at each merge, which leaves out the branch whose
  merge moved it (`records`; `LAND_POINTS_ONCE=0`: at each merge always). (Stage 397) CI's run starts on the merged tip
  while the check runs (`push_early`; `LAND_EARLY=0`: after it): a tip that holds is gated by that run, one that moves is
  pushed again (the ref's run in progress cancelled); (Stage 1010) one its records alone moved is pushed at once to
  `land/train-moved*`, beside the early run left to its end, and its plan starts from what that run's shards have
  finished (`ci.py early-results`; `LAND_MOVED_AT_ONCE=0`: the early run waited for, Stage 630). (Stage 461) What a tip's check made (or that it held) is kept by what the records are
  made from (the tree but for the tooling lane's files; `land/train.records.json`): a train made again where main moved
  by tools alone takes it as it was, nothing run (`LAND_RECORDS_REUSE=0`: made again). A remake's record, person run
  and pace survey run side by side. A pre-land checks its one merge. The train's fast tier runs here (if the machine's slots are free within a minute,
  `LAND_TRAIN_SLOTS_WAIT_S`; else left to CI), then **one** CI full gate on `land/train` for them all
  (unless a passed run's tree differs from the train's only by the version lines: a train of one whose pre-land
  passed runs nothing again). Passed: main and every branch pushed at once
  (`--atomic`, `--force-with-lease` on main's tip and on each branch's remote tip), the primary checkout fast-forwarded,
  the verifier told, the others'
  records of branches gone forgotten (Stage 451; pre-lands refreshed only with `LAND_REFRESH_PRE=1`). Failed: **halved**, the first
  half gated alone next and the rest waiting for the train after it; a branch failing alone leaves the queue with its
  log's command (its shards ran each failed entry once more already, Stage 346). (Stage 415) A run that failed on its
  runners alone (no entry failed; every failed job failed making its runner ready: `tools/ci.py`'s `SETUP_STEPS`) is
  neither halved nor made again: its failed jobs run once more on the same run, waited for, and the train settles
  on that verdict (once a train; Stage 596: any job's setting up, the Godot job's download among them, and the jobs a
  failure cancelled counted against nothing). (Stage 499) A train whose build or Godot job failed is failed at once, its run
  cancelled (`LAND_BUILD_ENDS=0`: run to its end), and a failed train first leaves out the branches whose own gate is
  red by now, the rest made a train again, before anything is searched or halved. (Stage 355) A branch pushed or queued
  again while its train ran is left out of the push, and main lands with the rest. What the train took of it is in
  main. Queued again, its newer tip stays queued for the next train (`make land` says so); only pushed, it is
  "landed", with a note that its newer commits were not. `make land` waits for its branch's
  outcome and prints it (`LAND_WAIT=0`: returns at once; **`make land-status`** (Stage 277): the queue, the
  conductor's last lines, the last day's outcomes). (Stage 277) **Every make says a branch's outcome** in its
  worktree: a land once (`!! land: stage-N landed at ...`), a conflict, a records' move or a failure at every make
  until the branch moves on from the tip it was queued at. (Stage 284) **A pre-land ends with its verdict** (`PRE-LAND OK: ...` or
  `PRE-LAND FAILED: stage-N (<result>): <the failed entries, the run, the conflicts>`), never misread for another
  command's exit; a failed one is said at every make while the branch stands at the tip it tested. `LAND_TRAIN=0`: the land below, one at a time (a train's own tooling
  changes, or the conductor's trouble).
- (Stage 285) **CI spent once on what lands** (the user, 2026-12-07: "cut the waste"; measured: since the train, 32 %
  of CI's runner-hours went on pre-lands whose merge never landed):
  - **A pre-land under the train runs once.** One that finds main moved while it ran is not made again: the train
    gates the land on the main it lands on. It only says whether the branch still merges with the new main (`git
    merge-tree`, no worktree): "still merges cleanly", or the files in conflict.
  - **A train's CI gate starts from its branches' pre-lands.** On `land/train`, `tools/ci.py train-states` reads the
    train's stages from its merges since main, takes each one's last passed pre-land run on `land/stage-N`, and joins
    its gate state (the artifact `gate-state-<tree>-full`; a cache is its branch's alone) to the run's own
    (`tools/gate_cache.py union`). A pass is of the content an entry reaches, so the train runs only what the
    pre-lands did not pass on what it reaches. The verdict keeps them too, for main's gate after the land.
  - **The queue's every change is noted** in `land/queue.log` (who, from where, before and after; a week kept).
- (Stage 292) **A landed worktree is its branch, files and all.** The train moves each landed branch to its merge (main
  merged into it, its version) by a fast-forward in the branch's own worktree (`land.advance`), not by its ref alone:
  a ref moved alone left the tree's files at the sign-off, so `git status` showed main's changes as the session's own
  (40 files in some) and `git commit -a` there would have undone main's version lines. Where the move would overwrite
  the session's own changes, git refuses: the branch stays where it was, and the banner says how to bring it along.
  The landed branch's pre-land tree (`<worktree>.land`) is removed at the land (`land.drop_scratch`, not one a process
  works in). **`tools/worktrees.py prune`** removes every landed tree: one whose files are a commit of its own history
  (what a land before 292 left), and a pre-land tree whose stage landed (its state, else its tree's branch, else its
  name). It never touches the train's tree, the verifier's, one outside `.claude/worktrees/` (a session's scratch:
  "elsewhere"), or one made or moved in the last three hours that is not a landed stage's ("fresh": a session's new
  tree from main, a comparison's base); `list` says each. (Stage 1297) **`tools/worktrees.py clear`** says, and with `--yes`
  clears, the build output (`native/build*`, what git ignores there) of trees not landed that nobody has touched for a day; the
  tree, its branch and its work stay. **A worktree on old shared tools is told**: at every make on
  a branch, main's changes to the tools every worktree shares a state with (`slots.py`, `land.py`, `train.py`,
  `gate_queue.sh`, `gate_cache.py`, `verify_main.py`, `gpu_snapshot.py`, `worktrees.py`), an hour after the first:
  `!! the shared tools on main changed since this branch's (...): merge main`.
- (Stage 296) **`make land` returns once its branch lands.** A train's outcome is kept in the branch's record for a
  day (`land.recent_outcome`), even when its branch has merged or its tree is gone. Before this, the refresh after a
  land forgot that record before the land's waiter had read it, and the waiter slept for ever. The waiter also takes
  a queued tip that is already in main as landed. If the branch is out of the queue, no conductor runs and no outcome
  has been written, two polls running, it says the train was lost and returns 1: make land again.
- (Stage 334) **The conductor runs main's newest tools.** After each train it compares its own modules
  (`tools/train.py`, `tools/land.py`, `OWN_TOOLS`) in the main checkout with those it started on; where a land changed
  one, it lets its lock go and starts again on them in its own process (`os.execv`: its log and session kept). Before,
  it ran the tools it started with for as long as the queue held a branch. (Stage 506, `docs/TDD_506_HAND_OVER.md`)
  Where a lane's train is under way it hands over: a new conductor starts on them at once and takes the free lane, and
  this one ends with its train, its lane held until then (`lane-<lane>.lock`).
- (Stage 337) **A stage's failure stays its own.** An entry main's own verification fails (`tools/ci.py known`: the
  newest run of `main.yml` and of `verify-main.yml`, traced back to the run that last passed it, the stages landed
  between; (Stage 667) and what a `make remote-check` on main's own tip failed, its commit main's with `.remote/`
  alone added, until a newer such run passes it) does not fail a train: CI's gate (`tools/ci.py failures RUN`: entries alone, every shard's results there)
  and the local ones (`gates.sh`'s `GATE_RESULTS_OUT`) are let past it, said in the log and the branches' outcomes,
  for `LAND_KNOWN_MOST_H` (24) hours from main's first failing it; then the fix is owed and it counts again, unless
  a person says it again (`train.py known ENTRY MAINSHA WHO WHY`, Stages 932 and 1771), for as many hours each time. A train
  of two or more that fails on entries new to main is not halved: they run here on its merges, bisected (`probe`,
  `LOCAL=only`), the branch whose merge first fails them leaves the queue with them, and the rest are made a train at
  once; halved as before where they pass here, the search would pass `LAND_CULPRIT_MOST_S` (900), or more than
  entries failed. (Stage 366) A merge's build is asked which of them it has (`ctest -N`): one a later branch adds is
  not looked for there, as it cannot fail there (before, it stopped the search, and the train was halved). `LAND_KNOWN=0`, `LAND_CULPRIT=0`: off. The records' merged build waits for the slots (`LOCAL=only`),
  and its failure is the build's, never a move to approve.
- (Stage 346) **A flake does not fail a train; a stuck entry does not hold one.** `GATE_RETRY=1` (CI's release
  tree, the train's gates, (Stage 414) this Mac's `make gate` and `make gates` too, `GATE_RETRY=0` none; never the
  sanitizers'): the failed entries (20 at most) run once more, and one that passes
  then is a flake: the run passes, its pass is not cached, and the train says it against the stage that last changed
  its test (`land/flaky.jsonl`, `make land-status`). `GATE_LIMITS=1` (CI's gates, the train's): each entry's own time
  limit, `GATE_LIMIT_FACTOR` (10) times its planned seconds, `GATE_LIMIT_MIN_S` (300) to `GATE_LIMIT_MAX_S` (900),
  written at the end of the tree's `CTestTestfile.cmake` (a TIMEOUT of its own kept). A train's plan takes its stages'
  new entries' times from their branches' commit gates (`ci.py train-states`, `gate_cache.union_history`).
  (Stage 760) **A hang names itself**: an entry under such a limit still running near it (30 s before, a tenth of it
  where that is less) has its process's and its children's threads' stacks taken (gdb, installed on the runners by
  `setup-linux`; else eu-stack; through `sudo -n` where Yama lets only ancestors trace) before ctest kills it: printed
  in the job's log under `!! gate_cache: ENTRY still running at ...` and kept in the tree's `Testing/hangs/ENTRY.txt`.
  Linux alone (`/proc`); `GATE_STACKS=0` off, `GATE_STACKS_LEAD_S` the lead.
- (Stage 348) **What a train costs on CI is said with every train.** The conductor logs each train's run as CI's
  verdict comes in: its wall minutes, the minutes of them it waited for runners on its longest path, its
  runner-minutes by part, its shards' tests and setting up, the slowest (`land/train_costs.jsonl`); `make
  land-status` gives the last day's medians and what other shard counts would have come to (their phase and
  runner-minutes, waits aside). `tools/ci.py cost RUN`, `tools/ci.py costs [--since DATE]`: any run, every train's.
- (Stage 318) **No branch stops the train, and a stopped train is said.** A branch whose CHANGELOG the lint refuses
  once its version is given leaves the train with "version" (its waiter says so); the pre-land gives its merge that
  version first, so it fails there. The conductor tries an error once more, and ends the train's waits ("stopped")
  on its second. A waiter whose branch is queued with no conductor starts one (three at most); every make in every
  worktree says `!! the land train is stopped: ...` while the queue waits two minutes with none. **An Unreleased
  entry goes first in CHANGELOG.md**, above every version (`changelog_form`).
- (Stage 306) **One gate per stage, trusted.** The user looks once `make play-ready` is done and signs off; `make land`
  (in the background) queues the stage, and the train's CI full gate is the stage's one full gate. `make pre-land`
  is optional: for a stage whose merge with main is in doubt (a pre-land's CI gate, then the train's, was two full
  gates for one land). A train's failure is fixed on the branch and queued again, no new sign-off; a failure found
  on main after a land is fixed forward by a new stage, never reverted (the user, 2026-12-08). **The train settles
  CHANGELOG.md** before a stage's version (`land.settled_changelog`): an Unreleased entry word for word a versioned
  one of its stage dropped (a merged copy of another branch's entry), the stage's own moved first, a blank line after
  every entry, each said in `train.log`. **Its local tier runs beside CI's gate** (`train.gates`): a local failure
  ends CI's wait and cancels its run.
- (Stage 307) **A small train is gated here.** Its tree built (`make core`, warm), the train estimates what CI's full
  gate would run on it (`gate_cache.py ctest --estimate-out`, nothing run: by reach, `main_only`'s left with
  `GATE_LEAVE`) and runs it here, CI not asked, where its wait for slots and its makespan end within `LOCAL_MOST_S`
  and before CI's run would (`train.choose`: CI's build, its longest shard at three times this machine's pace, a
  minute's start and verdict, the runs queued). The run takes its slots with that bound (`slots.py run --estimate
  --most`): a wait that would pass CI's finish is refused, at once or as it grows, and the train goes to CI (the user:
  the local queue never longer than CI's run). Main's full gate runs after the land on CI, as for every land.
  `LAND_HERE=0`: CI always.
- (Stage 309) **A second train stacks on the first.** While a train is gated, the branches queued since are made a
  train on its tip (`.claude/worktrees/train2`, `land/train2`) and gated at once; it lands after the first, on its
  tip. Where the first does not land, the stacked train's wait ends, its CI run is cancelled and its branches are
  queued again (a hint in their records). One stacked train at most, gated on CI alone (never Stage 307's gate here beside the first's); `LAND_STACK=0` one at a time.
- (Stage 298) **Every land's full gate starts from the newest trains' passes**, a pre-land's too (`ci.train_states`:
  the two newest passed `land/train` runs' gate states, joined beside its stages' pre-lands'), so the gate right after
  a land does not run that land's work again before main's cache is saved. (Stage 467) Main's full gate too, where no
  run passed on what landed (a train's verdict carried over a tooling land): the newest six. **`tools/ci.py usage`** counts a train's
  run as used when its commit landed, and reports an open branch's newest pre-land apart ("open").
- (Stage 308) **CI's shape.** `main.yml`'s full gate and sanitizers' tier queue apart (`main-full`, `main-asan`): a
  land's full gate never waits for the sanitizers of the land before it (Stage 469: the tier is gone). Main's compiler caches are saved once in four
  hours a tree (the probe and the smoke restore only): a branch's gate state is no longer evicted within the hour. On
  CI a full gate takes a commit gate's pass (`GATE_ANY_LEVEL`: the same key), so a stage's pushes pay its land's gate
  ahead. CI's plan cuts by each entry's median seconds there (`GATE_PLAN_COST=median`), three cores a runner, up to
  twelve shards of 300 s.
- (Stage 299) **A long play in parts, the rest left to main.** An experiment in `bench/verify/parts.json` (alum: 4) has
  its strict run split at points its golden record's run stood at (`bench/verify/ID.points.jsonl`, taken in a step's
  wait where one step is most of the CPU), its parts run side by side: `verify_golden.ID.K`, `pace_ID.K`, the
  recorder's legs. **A record made again makes its points again** (`make verify-record`; Stage 462: the kept ones,
  taken in the record's own run where they still split its CPU evenly within 0.05, else a second run), and then pace's parts
  (`make pace-parts`, records: `LOCAL=only REASON='records'`); until then a part says `MOVED ... make verify-record,
  then make pace-parts`. **A land's gate leaves `tools/ci/main_only.txt`'s entries to main's full gate** (each with its
  reason), which runs them after the land: one failing there is `!! main's verification failed`. (Stage 472, the user)
  Main's full gate leaves them too: verify-main runs them every six hours beside the sanitizers (`long (full)`, the
  release tree, by reach), and a failure there makes main red as the sanitizers' does.
- **`make land`**, at the user's sign-off (a commit `Stage N: signed off by the user ...`): if neither the branch nor
  main has moved since the pre-land, the branch is fast-forwarded to its merge and main merges it, in seconds; else
  the pre-land is made again first (after the sign-off commit alone, the result cache runs only what reads it). Then the version (CHANGELOG's heading, GAME_SPEC's line), `Merge Stage N: ...`
  in the main checkout, a push, and the verifier told. Lands go one at a time (a lock).
- **`make conflicts B=stage-N [ONTO='stage-M ...']`** (Stage 1479): the files a merge of that branch would leave in
  conflict, with main and with each named branch merged into main before it; tried in no worktree, no mark left. Never a
  bare `git merge-tree`: the merge drivers write "make again" marks into the git directory it runs in. (Stage 1516) And
  the lines the merge with main would lose with no conflict (`merge: !! ...`, exit 1); ctest `merges_keep_lines`
  (`tools/land.py merges-lost`, among the quick checks) holds every merge on the branch since main to the same.
- **`make land-check`**: what merging main would leave (git's merge-tree with the drivers), and a hint where git
  merges silently wrong (the scene file's size assert when both sides grew `OpticsScene`). Every gate prints it.
  (Stage 357) It also merges the branch with each queued branch as the train would (onto main and the ones before it)
  and names any that would conflict. **`make land` does the same before it queues**: a branch that would conflict with
  main or with a branch queued ahead is not queued, and is told the files, the branch, and what to do (merge main; or
  wait for that branch to land, merge main, then make land again; the sign-off stands). About a second a branch;
  `LAND_CONFLICTS=0` queues it all the same.
  (Stage 870) **A branch's own gate runs the cover** (the tests that between them run every line; those the map does not
  hold, the golden records and the scripts all run; (Stage 1672) and every test case of 1 s or less, `GATE_COVER_QUICK_S`) and the Godot suite only where the branch changes what it tests: its
  train runs what is left.
  (Stage 447) **A branch whose own gate failed boards no train.** Its own gate is CI's commit gate on its tip (stage.yml,
  the branch merged with main), or on the nearest commit below it whose gate judged something, every commit since it
  documents alone (a sign-off). Failed, `make land` names the failures and the run and queues nothing: fix them, push,
  and make land again once the gate passes (`LAND_RED=1`: queued all the same, e.g. a failure the branch knows is not
  its own). A failure on main's known failures alone (Stage 337) is not the branch's. Still running, the branch is
  queued and the conductor holds it until it passes (45 minutes at most, `LAND_OWN_GATE_WAIT_S`; 90 since Stage 477), taking it out of
  the queue if it fails. Before, a train found the same failure again: the last four trains that failed (Stages 411,
  382, 426, 427) each carried a branch whose own gate had already failed. `LAND_OWN_GATE=0`: never asked.
  (Stage 736) **A lane with no train boards the oldest branch held for its own gate alone**, where every queued one is held.
  (Stage 743) **While a lane's train runs, a second lane of its kind takes the oldest boarding branch alone** (`land/train-2`,
  `land/train-tools-2`, 12 shards), gated beside it; `LAND_LANES=1`: one lane of each kind, as before.
  (Stage 1392, `docs/TDD_1392_ONE_GAME_LANE.md`) The tooling's alone: the game has one lane, its next train stacked on the
  one under way. `LAND_GAME_LANES=2`: a second game lane too.
  (Stage 687, `docs/TDD_687_STACKED_STAGES_WAIT.md`) **A stage made on another that has not landed waits for it**, or rides
  behind it in the same train: queue both and do nothing more. `LAND_BELOW=0`: never held so.
  (Stage 499, `docs/TDD_499_ONE_WAY_ABOARD.md`) A stacked train keeps the same rule. A gate is red once its build or
  its Godot job has failed, its shards still running. While GitHub does not answer, a branch that would share a train
  is held, an hour at most.
- **Main's verification** (`tools/verify_main.py`, a daemon `make land` starts): `LEVEL=full ./gates.sh` on main,
  every entry, in `.claude/worktrees/verify-main`, niced. It starts ten minutes (Stage 189: thirty) after the last
  merge; a merge while it runs neither stops it nor starts another; when it ends, the next starts at once if main has
  been quiet that long and moved, else that long after the last merge. Like a nightly: it catches what is subtle
  at some point, not at once. (Stage 122) It runs what changed: the result cache at the full level (an entry whose
  inputs passed a full verification is not run again), then the map made again for the entries that ran; once a week
  (`VERIFY_UNCACHED_DAYS`, 7) every entry with the cache off and the whole map; at the gates' priority (nice 10) on
  every core. (Stage 189) It waits for a quiet machine: it starts half an hour after the last merge
(`VERIFY_QUIET_S`, 1800), once the load is under the machine's cores (`VERIFY_LOAD_MAX`) or two hours have passed
waiting for it (`VERIFY_LOAD_WAIT_S`); its sanitizers run in the utility class, and leave the entries over 600 s there
(`VERIFY_ASAN_MOST_S`: eight, `column.2`, `controller.4`, `alum_lab.3` and `.4` among them, 13 to 33 minutes each) to
the week's uncached run; its time limit 6 hours (`VERIFY_TIME_LIMIT_S`). (Stage 123) In the gates' queue, a ticket like `make gates`'s; and under the sanitizers the cover alone
  (`GATE_ASAN_COVER=1`, `gate_cache.py ctest --cover`): of the entries to run, the cheapest that between them run every
  line and branch of the game's code the rest run (each entry's lines, by their text, in `cover.json` beside the impact
  map, made by `make impact-map`); the week's uncached run runs every entry. (Stage 126) Its daemon runs itself again when a land changed its code, and after each verification the map is made again for every entry whose map is old (`IMPACT_STALE=1`), not only those that ran. (Stage 131) Its verdict is written as soon as its gates end, the map made after it (`verify_main.py status` says so: `mapping what each entry reaches`; the map's own seconds beside the verdict's). A failure is not reverted: its status (`~/Library/Caches/chem-game-v2/verify/`), a
  notification, and a banner every make prints, `!! main's verification failed at ...`. An agent that sees it fixes
  it on a branch and lands the fix.

## The result cache

`tools/gate_cache.py`: a ctest entry whose binary, arguments, environment (`CHEM_*`, `LAB_*`) and
repo data (`data/`, `bench/`) hash the same as on a run where it passed is not run again. Lints
always run. `make gate-clear-cache` empties it.

- **A script entry that names what it reads** (Stage 119): CMake's `reads:PATH` labels (repo paths; a binary of the
  tree in its command by its content) key it, so it is not run again while they are unchanged (`pictures_store`,
  `data_sources` and its self-test: 70 s of every pre-land before, a land's sign-off commit or a refresh on the same
  tree running nothing else). Every file it reads must be named, or a stale pass is kept; one without labels runs at
  every gate. (Stage 668) A binary of the tree counts wherever the command names it, inside a string too (`sh -c
  "\"BUILD/chem_tool\" verify ..."`: every golden record and carry entry), with the libraries of the tree it links;
  by its reach where the impact map has the entry. Before, only a binary given as an argument of its own counted, and
  a change to the game's code alone left those entries' passes standing.

- **The data's key is its content's** (2026-11-28): each file's blob id as the working tree has it, the same
  edited, staged and committed (`fingerprint`; ctest `gate_cache_fingerprint`, `tools/test_gate_cache.py`). Before,
  the index's ids and the edited files' own hashes were two spellings of one tree: the gate before a commit that
  touched `data/` and the gate after it shared nothing, and the second ran all 1065 entries again.

- **Two levels** (Stage 68, `GATE_LEVEL`): a pass at a merge gate (`make gates`) is kept as one, and as
  a commit pass; `make gates` takes only a merge-level pass, `make gate` either. A failure forgets the
  entry's key at both. So `make gates` run again after one entry failed runs that entry and what
  changed, not the hour. `GATE_CACHE=0` runs everything (and records what passed).
- **Measured costs for every worktree** (Stage 70): each tree's measured costs (`CTestCostData.txt`) are folded into
  its kind's shared file (`~/Library/Caches/chem-game-v2/costs/`) after each run, and a tree is given what others
  measured that it has not before it runs: a new worktree's ctest starts the longest first, and the sanitizers'
  limits leave out the same entries at its first gate.
- **One cache for every worktree** (Stage 68): `~/Library/Caches/chem-game-v2/gate_cache.json`
  (`GATE_CACHE_FILE`), read and written under a lock. An entry is known by its tree's kind
  (`build-core`, `build-asan`) and name; the ASan tree's entries are cached the same way (`make asan-gate`).
- **The same binaries in every worktree, as the cache reads them** (Stage 68): the sources' paths are
  relative (ccache's `base_dir`), the debug info's directory is `.` (`-fdebug-compilation-dir`), and the
  repository's root is found at run time from where the binary is (`tests/support/repo_root.hpp`;
  `CHEM_REPO_ROOT` in the environment overrides it). The debug map still names each object by its whole
  path (relative ones, `-oso_prefix`, left a sanitizer's report and `atos` without a line), and the cache
  hashes a binary by its sections' names and contents (its code and data; not its header nor its link-edit
  data, where those paths, its UUID and its signature are). So two worktrees on one commit share their results,
  and main after a merge whose tree is the branch's runs only what the branch did not.
- **An entry by what it reached** (Stage 118, `tools/impact.py`): a binary changes with any change to the code, so
  by its binary a game change ran about 740 entries and an edit to `data/` all of them. The coverage tree
  (`native/build-cov`, `make cov-build`: clang's source-based coverage, each entry by `tools/cov_launcher.sh` with a
  profile of its own and a log of the files it opened, `tests/support/trace_reads.c`: dyld's interposing on macOS, `LD_PRELOAD` on Linux
  since Stage 274) maps each entry's reach:
  the sources with a line it ran and the repository's files it read (`make impact-map`; the map
  `~/Library/Caches/chem-game-v2/impact.json`, every worktree's). Its key then hashes, for each source it reached,
  that source and every header its object was compiled from (the gated tree's `ninja -t deps`) and its compile
  command; every generated source (the embedded tables are read as data); each file it read; the compiler; its
  arguments and environment. An edit to a source or a file no entry reached reruns none; after a merge of main,
  what reruns is what reached a file both sides changed. An entry whose test file changed since it was mapped (an
  entry is its case's place in the file), or with no map, is keyed by its binary as before. Main's verification
  maps everything again after its full run; `GATE_IMPACT=0`: by binary only. ctest `impact_keys`
  (`tools/test_impact.py`) holds the key to moving exactly when something reached moved.
  (Stage 305) **CI's gates key by reach too**: `gate.yml`'s plan fetches the newest map `impact.yml` made on main
  (the map alone, a few MB; `impact.py fetch --cover` the sanitizers' cover too). A pre-land, a train and main's
  gate after a land run what their change reaches; **`verify-main`'s full sanitizer run stays keyed by binary**
  (`impact: false`), the backstop for what a map a day old misses; (Stage 374) once a day (the backstop, before
  `impact.yml`'s new map) and Sundays uncached, every two quiet hours between by reach. `make quick`'s fetch, which timed out on the
  map and the cover together (64 MB in 20 s) from 2026-12-05 on, takes the map alone; a failure is said and tried
  again in ten minutes, a map over two days old said.
  (Stage 772) **An experiment's replay** (`verify_golden.ID`, `verify_keys.ID`) is in the map, and its key holds its own row
  of the files every experiment shares (`impact.py`'s `BY_EXPERIMENT`). The map is made whole at night and its stale
  entries (none mapped, or a test file changed) every three hours by day (`--only-stale`); a run's shards that ended
  well are joined to the map before it (`impact.py join`, the artifact `impact-whole`), so a late shard loses its own alone.

## Local runs and remote runs

(Stage 210, the redesign's T-DEV-12; `docs/TDD_210_LOCAL_WAITS.md`.) The user's rule (2026-12-05): **no session waits
more than five minutes for this machine's resources**, and better under one. Only what needs this machine runs here
past that: the GPU (the Godot host, `make screenshots`, `pass-cost`, `prism-shots`, `play-ready`, `run`, and the
extension and pictures they need) and what reads this machine itself (a profiler, `pace`'s CPU floors when they are
re-recorded). Everything else that is long goes to GitHub's runners.

- **Slots** (`tools/slots.py`): every build and test run of the Makefile takes this machine's slots first, a slot a
  core, `LOCAL_SLOTS` (the cores less two: the screen and the GPU's driver keep theirs) between every worktree and
  session, each run as many as its `-j` (`JOBS`, `CTEST_JOBS`: half the cores). They are admitted in the order they
  asked; a make inside a make takes none again. So the machine is never loaded past its cores, and a run's length is
  its own work, not the others'.
- (Stage 1586) **While a person plays** on this Mac (a Steam game, our own, or `touch ~/Library/Caches/chem-game-v2/playing`:
  `tools/playing.py`) no GPU run starts and the slots drop to 4 in all; what runs is let finish. `slots.py play-hold`,
  started by the conductor, holds the rest meanwhile, for the worktrees' older copies (Stage 1590). A build begun on the slots
  play left goes on wider once the person stops (Stage 1602). (Stage 1797) Our game asleep (`make run`'s, the window minimised or
  its screen asleep) is nobody playing: it says so in `~/Library/Caches/chem-game-v2/asleep`. Woken, no new run starts; a picture's
  run ends by itself, and one that times (`slots.py times`) is ended within seconds, its timings thrown away (exit 75). A script that waits for the Mac asks
  `python3 -I tools/slots.py free --wait` ("yes" or "no: why" without `--wait`), never play_hold's file or process: it lives on
  after a game. Under 20 % of the memory free
  nothing starts and what runs is paused until 25 % is. A job past 6 GB of memory in one
  process (a GPU job: 12) is ended, "memory cap", and the error ledger told (`tools/memory_cap.py`); `slots.py report` names
  the largest.
- **Refused past `LOCAL_MOST_S`** (300 s), exit 75, with the remote run to start instead: a test run whose past runs
  (the history) and its wait for slots say it would pass it, before it starts; any run whose wait alone passes it.
  A build is not refused on its estimate (ninja's dry run with each object's last real compile on the machine: the
  compiler cache's hits make it a guess), only on its wait. `LOCAL=gpu`: never refused (the Makefile's GPU targets
  set it); `LOCAL=only REASON='...'`: never refused, the reason logged (a profiler, a reading of this CPU).
- (Stage 283; the sessions, 2026-12-07: 39 refusals a day, most after the whole five minutes' wait) **Told at once**:
  the wait is estimated from every holder's and every queued run's length (its own estimate, else its name's past
  runs, else its kind's usual: `with_estimates`), and a run whose wait (with its own length, but for a build) would
  pass `LOCAL_MOST_S` is refused before it waits, naming the holders and their time left (`held_text`). A wait that
  runs past the rule anyway is kept while the slots are a minute off (`GRACE_S`), not thrown away. **A build takes no
  more slots than it has objects to compile** (one target's few objects do not wait for six). **A short run fills
  slots the runs ahead cannot use yet** where it ends before any of them could start (`backfills`): it delays none.
  The GPU's lock and `slots.py status` say each holder's time left by its past runs. **`make gate` with documents
  alone** changed since the gate last passed (`docs/`, `CHANGELOG.md`; `tools/docs_only.py`) takes no slots: nothing
  to gate; a gate refused for slots says to commit and push, CI's commit gate (`stage.yml`) gating the commit
  (Stage 477: asked, `make remote-check`).
- (Stage 723, `docs/TDD_723_GATES_AWAY.md`) **Slots full: to GitHub's runners, not a wait.** A run with an away
  command (`slots.py run --away`) whose slots would not be free within `SLOTS_AWAY_WAIT_S` (20 s), and which is a
  gate or expected to take over `SLOTS_AWAY_S` (60 s), runs that command at once instead; so does one that would have
  been refused past `LOCAL_MOST_S`. `make gate` goes to CI's commit gate on the worktree as it stands (`tools/remote.py
  gate`: HEAD's own where the tree is HEAD's, else a snapshot commit's; asked on the branch where its pushed tip is
  that commit, else on `gate/<branch>/<sha>`, a ref of its own deleted once the gate ends: the branch never moves),
  waited for, its failures said; `make check TC=|LTC=|LSF=` goes to `make remote-check` with the same filter. A
  quick check (a minute or less) stays here. `LOCAL=here`: wait here as before; `LOCAL=gpu|only` never go.
- (Stage 541, `docs/TDD_541_FREE_CORES.md`) **A build starts on the slots that are free**, three (`SLOTS_LEAST`) or
  more, its `-j` cut to what it got: two builds of six never fitted in ten. Gates, tests and records keep their width.
  **A build expected to take 15 seconds or less** (`SLOTS_QUICK_S`) that no slot would take now has two places beside
  them (`SLOTS_QUICK`; 0: none), closed while the GPU is held or a game's window is open.
- (Stage 432) **One build of a tree at a time.** A run with `--build DIR` (every build of the Makefile) holds DIR's
  lock while it builds, taken once it has its slots (a nested build's at once: its parent holds them), and a second
  build of the same tree (a gate's and a `play-ready`'s in one worktree) waits for it, said once. Two ninjas in one
  tree record objects with no headers at all, never built again when a header changes (a stale object, a crash).
  Before each build such objects are removed, so they are built again, and logged in
  `~/Library/Caches/chem-game-v2/stale_deps.jsonl`.
- **`make quick`** runs here what fits `LOCAL_MOST_S` (the cheapest first, `gate_cache.py --local`) and names the
  rest in `native/build-core/Testing/local_rest.txt` with the command that runs them remotely
  (`tools/remote.py check --entries ...`; `LOCAL_REST=remote` starts it at once).
- **`make local-waits`** (`tools/slots.py report [HOURS]`): every local run's wait and length by kind, those over the
  rule, the 90th percentile; `tools/slots.py status`: what holds the slots and what waits.
- **Remote runs** (`tools/remote.py`, `.github/workflows/remote.yml`): the worktree as it stands (its commits, its
  edits, its new files under the source directories; a file over 2 MB or named like a secret stays here) pushed as a
  commit of its own to `run/<branch>/<sha>` (the branch does not move; the repository is public, so the work in
  progress is too), the request in it. One build on Linux, the entries planned in shards (`gate_cache.py`'s plans, the
  result cache off), each shard a runner, the outcome and every shard's files gathered and fetched into
  `~/Library/Caches/chem-game-v2/wip/remote/<run>/`; the run deletes its ref. Waiting costs this machine nothing: wait
  in the background (`tools/remote.py wait`), or go on working. (Stage 284) A shard that fails has its log fetched as soon as it ends, into the
  run's `early/`, and its failed entries said, while the others run on. (Stage 378) While a land train's gate runs or
  waits when the build ends (`preland.yml` on `land/train*`), the shards run three at a time (`YIELD_PARALLEL`, the
  matrix's `max-parallel`), not all at once: the same work, longer, so the train meets free runners. (Stage 408)
  One share for every run but a train's (`tools/commit_gate.py share_now`): a run off `land/*` planned while a train
  runs or waits counts the Linux jobs every other run holds or waits for, and runs what they leave of the twenty
  runners less the train's fourteen, at least one shard (three at most here, the sanitizers' tree too). Branch gates,
  main's gate and its verification, dispatch and remote runs all ask it; its line in the plan's log says the count.
  (Stage 501, `docs/TDD_501_SHARE_BY_RUNNING.md`) Three shards, not one, while the jobs those others really run are
  eleven at most: the shards a run's own share holds back show as queued and were counted as runners taken.
  (Stage 524, `docs/TDD_524_SANITIZERS_THREE.md`) Main's sanitizers three whatever the others run: a run keeps what its
  plan was told to its end, and one at a time they took over seven hours.
  (Stage 642, `docs/TDD_642_SANITIZERS_DUE.md`) **Main's sanitizers finish at least every four hours**
  (`CI_SANITIZER_EVERY_S`): a run on main takes as many shards at once as end it within four hours of the last run
  that finished, by that run's own shards' mean length (`sanitizer_due`, `sanitizer_share`), three at least; every
  one where it is late already. Three at a time took 4.5 hours a run, and the run waiting behind it started only then.
- **Main's own checks are spaced until 2027-01-03 11:00Z** (Stage 1885, `docs/TDD_1885_MAIN_SPACED.md`, `tools/main_spacing.py`): none is dropped, a tip not run is covered
  by the next run. Main's full run begins 2 h after the last at the soonest, its walks 8 h, its verification 2 h as before; a land that touches `native/core/` or a shader has the full
  run and the verification at once. So a red of main's is told up to 2 h later than before and a walk's up to 8 h, and the alarm names every stage landed between the last run that
  passed and the one that failed. A run left out says `cancelled`. From 11:00Z to 21:00Z one of each on the newest main; then all is as it was.
- **Remote runs give way to the trains** (Stage 682, `docs/TDD_682_REMOTE_RUNS_GIVE_WAY.md`): a run of more than one
  job is held on this Mac while a train is at the runners and remote runs have six jobs already (`REMOTE_MOST`), and
  pushed in its turn, after 15 minutes at most (Stage 755; 3 hours before), at most 16 jobs a minute. The keeper that pushes it outlives the session. `remote.py wait` says
  what it waits for and when it starts; `python3 -I tools/remote_hold.py list` lists what is held. `REMOTE_PRIORITY=1`
  goes past, for a fix of main's red alone. A newer run of the same command on the branch cancels the older
  (`REMOTE_KEEP=1` keeps both, to compare two trees). `python3 -I tools/ci.py waits 2026-12-21T09:00Z [UNTIL]`: how
  long whose jobs waited.
- **A gate that waits goes before wide checks and commands** (Stage 1884, `docs/TDD_1884_GATES_BEFORE_WIDE_CHECKS.md`): while any branch's own gate waits for
  a runner with no job of its on one, a wide check (`AREA=`, `RE=`, no filter by file or case) and every `make remote CMD=` wait on this Mac, 15 minutes at
  most. A check by file (`LSF=`) or by case (`TC=`, `LTC=`) is pushed at once, so ask that way where the files are known.

| Command | What runs remotely |
|---|---|
| `make remote-check [AREA=core\|lab]` | (Stage 417) the branch's own commit gate on its pushed tip, waited for and said (its failures named; Stage 477: asked where none judges the tip): CI's gate runs the fast tier and the long entries the change reaches, merged with main; nothing more is run. An edit not committed, or a commit not pushed: said, nothing waited for |
| `make remote-check [AREA=core\|lab] [RE=...] [ASAN=1] [SPARSE=n]` | named entries (RE, ASAN, SPARSE; or `THOROUGH=1` with none): every entry of the area (long ones too, the cache off), at every sample unless `SPARSE` (the sanitizers' every third; (Stage 1113) over 1000 entries, every third too: `SPARSE=1` or `THOROUGH=1` takes all) |
| `make remote-check LTC='journal*' [LSF=test_ui.cpp] [ASAN=1]` / `TC=...` | one doctest filter in lab_tests / chem_tests. (Stage 789) Named entries or a filter on a clean, pushed tip run on its branch gate's tree (merged with the main it merged). They take its kit and do not build. An entries check runs at its sampling (3; `SPARSE=1` every sample) and only what the gate did not pass at the same key. Not with `THOROUGH=1`, `ASAN=1`, edits, or a tip not pushed. (Stage 1453) TC= with LTC= or LSF= is refused (one binary is run: two checks, or RE=); a filtered check whose shards together ran no case or entry fails, naming its filter |
| `tools/remote.py check --entries FILE` | the entries a file names (`make quick`'s rest) |
| `native/build-core/chem_tool skips [ID...] [--steps A-B] [--all]` | (Stage 689) an experiment played with each gesture that sets a thing aside, opens, shuts or lets go left out: the steps that pass without it, and where the play is then stuck. Run it on a tutorial you write or change (2 to 100 s each) |
| `make remote CMD='native/build-core/chem_tool verify {item}' ITEMS=@experiments` | a command for each item, the items dealt to the shards (`@experiments`, `@surveyed`, `@sessions`, or a list); `$OUT` a directory whose files come back; `BUILD=chem_tool,lab_tests\|all\|none` |
| `python3 -I tools/evaluate.py freeze CASE` / `check` / `score [--set S]` | (Stage 690, `docs/EVALUATION.md`) the engine's evaluation: a case's run frozen by its hash before its first run; every run well formed and frozen; the runs scored (no share for the development set; the test set its total alone) |
| `python3 -I tools/converge_survey.py --remote linux [ID ...]` | (Stage 194) the convergence survey, a group of experiments a shard, merged into `--out` and its table (13 min on Linux); `--compare A B` two surveys (Linux's against the Mac's: a step count or a reading a stage records is the Mac's, run here) |
| `make remote-wait [RUN=ref\|sha]`, `tools/remote.py list`, `prune` | a run's outcome and files; this machine's runs; refs left by runs that died |

- **Where**: Linux x64 (40 runners at once), alone. (Stage 263, the user, 2026-12-06: macOS's 5 runners are shared
  by every session and the gates waited behind full runs on them; macOS on CI is the smoke in main's verification
  and nothing more, anything more extensive by hand.) `OS=macos` is refused, and so is a command that writes a
  record (sessions, verify's golden records, pace's floors: a record holds the Mac's digests): run it here, under
  the slots (`LOCAL=only REASON='...'` where it passes `LOCAL_MOST_S`). A check leaves to this machine the entries
  `tools/ci/mac_only.txt` names, and says how many: none since Stage 257 (the lab off libm: the Mac's digests are
  Linux's, bit for bit). `OS=linux`: the same.
- **How long**: a command after an edit, 1.7 minutes from the push to its files here (2026-12-05: the Linux build
  from main's compiler cache, then the run).

## CI (GitHub Actions)

(Stages 191–192, the redesign's T-DEV-7 and T-DEV-8; `docs/TDD_191_CI_BRINGUP.md`, `docs/TDD_192_CI_SHADOW.md`.)
(Stage 729) **How many Linux runners GitHub gives at once is the repository variable `CI_RUNNERS`** (20 where unset; `gh variable set CI_RUNNERS --body 40` once GitHub runs 40): every share, the walk's shards and the remote runs held beside a train follow it.
Every gate but the GPU's runs on GitHub's runners. (Stage 193) **A land waits for CI's full gate** on its pre-land's
merge ("Landing" above); a branch's commit gate is CI's too (`make gate` before a commit stays: it is a minute here,
CI's twenty). (Stage 477, `docs/TDD_477_GATE_WHEN_ASKED.md`) **A branch's gate runs when asked, never on a push**: a
push is a backup. For a queued tip no gate judges (its own, or one below it through documents alone), the conductor
asks it and holds the branch while it runs (90 minutes at most) as for any gate under way. (Stage 489,
`docs/TDD_489_ALONE_BOARDS.md`) But a branch that would ride alone (the only entry of its lane whose gate has not
failed) boards at once, its gate asked, running or not: its train's full gate holds all a commit gate would. While a
lane's train runs, the gates of the unjudged branches queued behind it are asked, so they run beside it. `make play-ready` asks it
beside the user's look, `make remote-check` (no filter) asks it and waits, `tools/commit_gate.py ask` alone. On every
push, 2026-12-12 to 14 held 270 runs, 151 gates, 103 runner-hours; each branch's newest gate alone was 32 % of it. (Stage 406) A Linux runner's packages go through `tools/ci/apt_install.sh` (setup-linux, the
determinism probe, impact's llvm): where the runner's mirror leaves an empty index, every package is "Unable to
locate" and the job is lost, so the index is read afresh and the install tried again, three tries 15 s apart.
(Stage 415) setup-linux keeps the packages' files in GitHub's cache (`APT_DEBS`; keyed by the runner's image and the
packages): a job installs them with dpkg and asks no mirror; only a job on a new image (or a branch whose cache
has none yet, main's is every branch's) asks the mirror, and keeps them.
(Stage 410) A branch's commit gate runs first, in its build job, the entries its last gate failed on
(`tools/ci.py branch-failures`): one that fails again ends the gate there, red, before any shard; the summary names
them. Fix those and push: the next gate runs every shard. (Stage 762) An entry main's own verifications fail now
(`ci.py known`, on main's tip) is main's and left out of that first run, said in the step's log: its failure there
failed the branch in its build job, which the train cannot forgive as main's; a shard that runs it fails on an entry,
which the train does (main's verification runs it as ever).

| When | Workflow | The check | What |
|---|---|---|---|
| a branch's gate, asked (Stage 477: `make land`, the conductor, `make play-ready`, `make remote-check`; no push) | `stage.yml` | `gate (commit) / verdict` | the commit gate; (Stage 275) a newer push replaces a run still waiting, never one running (no 3-minute wait, no gate cancelled part way); none for documents alone (`docs/`, `CHANGELOG.md`) over a commit whose gate passed; (Stage 364, `tools/commit_gate.py`) none for documents alone or no change at all (a sign-off) over commits whose gate passed or still runs, a cancelled gate looked past; while a train's gate runs or waits, 4 shards at most (the train first on the runners); (Stage 372, `.github/actions/merge-main`) on the branch merged with main's tip as the train will merge it (main's merge drivers and attributes), or on the branch alone where the merge conflicts or a driver marks a record to make again (a warning says which); the long entries the change reaches (keyed by `reach:`, not passed at that key) run too, the cheapest first, 1200 s of their cost at most (`GATE_REACHED_MOST_S`); (Stage 396, `tools/train_shape.py`) where the branch changes the tooling (`tools/`, `.github/`, the Makefile, ctest's lists), every self-test again as a train's and main's gates check it out (one commit on `land/train`, no `main`, the full level; main's sanitizer settings), before a shard starts |
| `make pre-land` | `preland.yml` | `gate (full) / verdict` | the full release gate and the Godot suite on the pre-land's merge, pushed to `land/<branch>` |
| a merge to main | `main.yml` | `main (full) / verdict` | the full gate from the land's gate state (only what the version changed); (Stage 469, the user) no sanitizers' short tier after it: verify-main's runs are main's sanitizers; (Stage 472, the user) nor `tools/ci/main_only.txt`'s long entries: verify-main's `long (full)` |
| (Stage 469, the user) every 6 h where main is unverified, no wait for quiet (before: main quiet 30 min, checked every 2 h); (Stage 374) daily at 01:11 UTC where main moved that day; Sundays uncached | `verify-main.yml` | `asan (full) / verdict`, (Stage 472) `long (full) / verdict`, `macos smoke` | every entry under the sanitizers (Stage 235: on Linux, 10 shards); (Stage 374) every two hours (Stage 469: six) keyed by reach (what the lands reached), daily and Sundays by binary (the backstop: `backstop=true` by hand); (Stage 398) the two-hourly runs the cover alone (`--cover`: the cheapest entries that between them run every line and branch the others run), what it spares the backstop's; (Stage 263) the macOS smoke, CI's one macOS run, (Stage 374) with the backstop alone |
| by hand | `dispatch.yml` | `gate (<level>, <tree>) / verdict` | `tools/ci.py dispatch dispatch.yml [REF] level=full tree=asan shards=10` (Linux shards) |
| (Stage 997) a land on main that can move a count | `pace-arm.yml` | none (it reports only, green whatever it finds) | the short experiments' instructions on GitHub's ARM runner, over `tools/ci/pace_arm.json`'s ratios, held to `data/pace.json` |
| (Stages 1118, 1272) a branch's gate where it can move a count, the variable `CI_PACE_ARM` being 1 | `gate.yml`'s `pace` job | in `gate (commit) / verdict` | the same held to the record on ARM, main's own counted beside what is dearer (`tools/pace_arm.py`); then `LAND_PACE_BRANCH=0` |
| (Stage 893) every six hours where main moved, from `platforms.yml` (before: `verify-main.yml`'s daily backstop) | `determinism.yml` | (never a gate) | Linux x64 and wasm32 (Node): the sessions against their records (it ran after every land) |
| a push to `run/**` (`tools/remote.py`) | `remote.yml` | (never a gate) | (Stage 210) a session's remote run: "Local runs and remote runs" above |
| (Stage 995) daily at 05:52 UTC where main moved | `samples.yml` | `every sample` (in main's verification) | the entries of the test files that sample their comparisons (`sparse()`), every sample held (`LAB_SPARSE=1`), what main's lands reached since they last passed so; some 100 runner-minutes for all; no land waits for it. (Stage 1068) Then `free play`: every experiment with a bench and a tutorial played in free mode, its answer held (`tools/free_play.py`) |
| (Stage 545, the user) daily at 02:37 UTC where main moved | `smooth.yml` | `smooth` (in main's verification) | what changes at once on the bench (SM1): every experiment with a bench walked (`chem_tool smooth`, some 5 runner-hours, 4 shards at once; Stage 695: one with no tutorial watched left to itself, and those not walked named with why) and held to `bench/smooth/` (`tools/smooth_record.py`); red stands until the next walk; by hand `make smooth-check`, `make smooth-record` (APPROVED=1 for a row new or worse, only after the user approved; Stage 696: a record names the commit it was walked on, `walked_on`, and `make land` says when a branch's changed record was walked before the branch last merged main; Stage 776: queued all the same, main's walk holds it; LAND_SMOOTH_STALE=0 refuses it) (Stage 1896, `docs/TDD_1896_A_WALK_JUDGED_WHOLE.md`) Its shards only walk: `judged` holds them together to the record, `new-since-the-last-walks` is red only by what main's earlier walks had not |
| (Stage 657, the inbox's q97) after `smooth.yml` failed on main | `smooth-blame.yml` | none (it judges no commit) | each row the red walk found new or worse attributed to the land that made it: the walks before read back to where it was not (their artifacts), then each experiment's lands bisected, built and walked at each probe, judged against the failing commit's record (`tools/smooth_blame.py`, 4 jobs at once; runner time only on a red day). `blame.json` (30 days) is read by `tools/alarms.py`: each owner's rows put to the Inbox as an alarm (Stage 628) while main's newest walk is red. A push to `smooth-blame/<ids>` (or `smooth-blame/all`) attributes main's newest failed walk's rows of those experiments |
| (Stage 713) by hand, on main, the user approving (`sealed-test` environment) | `sealed-test.yml` | none (never a gate) | the engine's evaluation: the sealed test set scored, its total alone printed (`docs/EVALUATION.md` §7) |
| (Stage 893) every six hours where main moved, from `platforms.yml` (before: `verify-main.yml`'s daily backstop); a push to `smoke/**` | `smoke.yml` | `smoke` (in main's verification) | (Stage 212) the game on Windows and Linux: "The smoke" below (`os=macos\|all` by hand) |
| nightly, when main moved | `impact.yml` | (never a gate) | (Stage 210) the map of what each entry reaches (`tools/impact.py`); (Stage 274) on Linux in 8 shards, each shard's map checked whole (`impact.py check-map`: sources ran and files read traced); `tools/impact.py fetch` (every `make quick`) takes it where newer; `make impact-map` makes it here |
| (Stage 210) a merge to main | main's verification | | on GitHub's runners alone: `tools/verify_main.py` no longer runs here (`VERIFY_LOCAL=1`: as before); its banner reads the newest verdicts of `main.yml` and `verify-main.yml` (cached, refreshed in the background) |

- **The pre-land's run**: `make pre-land` pushes its merge to `land/<branch>` (Stage 193: `LAND_CI=1`, the default,
  waits for it; `LAND_CI=shadow` only logs it; `LAND_CI=0` pushes nothing; a refresh pushes only while CI's queue holds fewer than `LAND_CI_QUEUE_MOST`, 3, runs), and logs
  its local verdict; `make land` deletes `land/<branch>`. `make ci-compare` (`tools/ci.py compare`) puts each local
  verdict beside CI's on the same merge, and main's verification beside CI's (Stage 192's shadow: 37 pre-lands with both verdicts, 7
  apart, every one explained: `docs/TDD_193_LANDS_WAIT_FOR_CI.md`). `tools/ci.py result SHA [CHECK]`: one check's state on a commit.
- **Caches**: Actions' caches are a branch's own and main's. A branch's run starts from main's compiler caches and
  gate state, which only main's runs save; main's run takes the land's gate state from its run's artifact
  (`state-run`). The Godot host's suite runs only when git's trees of what it reads changed since it last passed (a
  marker in the cache, `godot-key`).

- (Stage 543, `docs/TDD_543_OBJECTS_SHARED.md`) **Builds share their objects as artifacts**, which any branch reads: each
  Linux build (a gate's, a remote run's, of either tree) leaves the objects it used (`objects-<tree>-<who>`, two days)
  and starts from main's cache with the two newest trains' over it, its branch's own two, and on a train each carried
  branch's newest (`tools/ci.py objects-take`, in `setup-linux`; `objects-pack`).
- **`gate (<level>)`** (`.github/workflows/gate.yml`): (Stage 224) the release tree on Linux x64, 40 runners at once
  against macOS's 5 (the user, 2026-12-05: most of CI on one OS, the one more abundant and faster, a smoke for
  macOS): one Linux build, its share of the entries (every one but the Mac's: `tools/remote.py share`, the closure of
  `tools/ci/mac_only.txt`'s and the fixtures they set up) planned in shards (`tools/gate_cache.py ctest BUILD --regex
  @SHARE --plan-out PLAN --shards N`: the result cache's skips, whole fixture groups, the longest first), each shard
  a runner on a kit of the build (`--plan PLAN --index I`: the kit checked against the plan first); the Godot host's
  suite on Linux; a verdict that merges the results (`merge-state --plan`) into the gate state the next run starts
  from. (Stage 263) No macOS job; (Stage 257) the Mac's share (`tools/ci/mac_only.txt`) empty, so every entry is
  Linux's: the records' digests are the same bits there. `commit`:
  the fast tier; `full`: every release entry. (Stage 235) The sanitizers' tree (main's) the same way: built and
  sharded on Linux (`ASAN_OPTIONS=detect_leaks=0`, as the Mac's find none; its own compiler cache, `ccache-asan-linux-`);
  every entry on Linux (Stage 257). (Stage 384) **A kit built once is taken again**: the build job keys its tree
  (`tools/ci.py kit-key`: git's trees of every path the build reads, all but tools/, docs/, the prose and the
  workflows other than gate.yml, setup-linux and gen-cache; and the runner's image) and marks its kit with that key
  (an artifact `kit-key-TREE-KEY`); a later run of the same key takes that kit (`kit-reuse`) and builds nothing: a
  train of the tooling lane, and a tooling branch's commit gate on its merge with main, whose tree is main's. Not where
  main's compiler cache is saved, nor without the result cache. The Godot job's key takes `.github/actions` and
  `gate.yml`, not every workflow.
- **The gate state** (the result cache, the measured costs and their history) lives in Actions' cache
  (`gate-state-*`), apart from this machine's; an entry's cost where a runner has measured none is
  `tools/ci/costs_seed.json`'s (this machine's quiet costs, by case). (Stage 662) The seed plans the shards and sets
  no time limit: an entry no run has measured gets the tree's most (`GATE_LIMIT_MAX_S`), until a run measures it (or
  cuts it, Stage 385's floor). The sanitizers' seed was 9 to 46 times short of a runner's for two entries.
  (Stage 1728) The sanitizers' seeds are the runners' own seconds, made by `tools/ci/seed_costs.py` from a run's results; the
  file's `from` holds the run, the commit, the date and the entries whose seconds are a floor (cut, never measured). A plan
  that reads seeds says so in one line, with their date, and names a shard or an entry past `GATE_SHARD_MOST_S` less a
  fifth. Each shard starts its longest entries first, by the plan's seconds.
- **What reads the machine**: `CHEM_PACE_CPU=off` (a pace entry's CPU floor, the Mac's, a note on a runner; since
  Stage 676 the Mac holds its instructions in its place, and a runner counts none);
  `CHEM_CI_IMAGE` (the runner's image) in every key.
- **The determinism probe** (`.github/workflows/determinism.yml`): Linux x64 with clang and libc++, every session
  against its record with one thread and four; never a gate. (Stage 257) Strict: a digest off the Mac's record is an
  error, as the lab is off libm (`chem::portable`). (Stage 254) Its `wasm` job does the same with `chem_tool`
  built for wasm32 as the page's extension is, run by Node. Each keeps every session's save as opened and its digests
  command by command (the artifact): `tools/save_diff.py MAC_SAVE CI_SAVE` names the fields that differ (a Mac save:
  `chem_tool run SESSION --save-at -1 FILE`).
- **The smoke** (`.github/workflows/smoke.yml`, Stage 212): the platforms the tests do not run on by default (the user,
  2026-12-05: Linux and macOS for the tests, a smaller smoke for each other). Windows x64 (LLVM's clang, the Mac's
  flags): the engine-free tree, `tools/ci/smoke.txt`'s entries (a few of each layer) and the demo against its record
  (within its instruments' resolution passes); the Godot extension built and the Godot suite headless. Linux x64: the
  extension on libstdc++ (Godot's own; libc++ beside it corrupted the heap) and the Godot suite. A change that builds
  only on the Mac shows here within six hours (Stage 893, `platforms.yml`; by hand `gh workflow run platforms.yml`); to try one before, push it to `smoke/<anything>`. (Stage 224) macOS
  arm64: the release tree, the smoke's entries, the demo digest for digest, the Godot extension and its suite; since
  Stage 263 only from main's verification (`verify-main.yml`'s `macos smoke`, `os: macos`), or by hand
  (`gh workflow run smoke.yml -f os=macos`), never after a land.
- **The GPU alone** (Stage 224, `tools/slots.py gpu -- COMMAND`): the windowed runs that time or picture the optical
  pass (`make pass-cost`, `screenshots`, `gpu-parity`, `prism-shots`) hold this machine's one GPU lock, one at a time
  across every worktree; a run waits for it (the GPU is the five-minute rule's exception), says who holds it, and says
  when a Godot outside the lock (`make run`) shares the GPU. `tools/slots.py status` names its holder.
  (Stage 373, `docs/TDD_373_GPU_SHORT_FIRST.md`) Its waiters take it from a **queue, short runs before long ones**: a
  ticket a waiter (`gpu_queue/` in the slots directory), the head taking the same exclusive lock (nothing runs beside a
  measurement, and a holder is never interrupted). Short: `screenshots`, `gpu-parity`, `prism-shots`; long:
  `pass-times` (census too), `pass-cost`, `compile-cost`; another name short when its past runs' median is under
  120 s; `--class` or `SLOTS_GPU_CLASS` over all. A long run is passed over at most 15 minutes
  (`SLOTS_GPU_STARVE_S`, 900) or by 3 runs that asked after it (`SLOTS_GPU_PASS_MOST`), then it goes next by the
  time it asked. One run alone takes it at once. `slots.py status` and `report` show the queue and the waits by class.
  `make pictures` (no GPU: six CPU slots) reads the store on two slots first and takes six only to capture.
  (Stage 286) Each plays from a **snapshot of the project** taken when it is asked (`tools/gpu_snapshot.py`: an APFS
  clone of `engines/godot`, its extension, data and shaders as built then, at `~/Library/Caches/chem-game-v2/gpu/`,
  removed after, any left a day pruned; `GPU_PROJECT` its path), with the tree's own `build/` for its outputs: the
  tree edits, builds and runs `make native` while a batch waits for the GPU and plays, and what plays is what was asked.
  `pass-times` and `compile-cost` put their versions' sources into the snapshot's copy, never the tree's. The snapshot
  keeps the project's name, so Godot's shader cache stays warm across it.
  (Stage 448, `docs/TDD_448_SESSIONS_TOLD.md`) **A study of many runs holds the GPU once**: `make gpu-study
  RUN='./study.sh' NAME=...` (`slots.py gpu --class long --most 7200 --quiet 90 -- ...`). Inside it `GPU_HELD` is set,
  and every GPU target the script runs (`make pass-times`, `screenshots`, ...) runs at once, no other session's run
  between two of its turns. Every hold has a hard limit (`--most`, `SLOTS_GPU_MOST_S`, two hours; the longest GPU run
  so far took 95 minutes): past it the run is ended. `slots.py renew --for S` from inside moves it. `--quiet S`
  starts the run once no Godot outside it (a headless one too) has run for S seconds, ten minutes at most.
  `slots.py holder` says who holds the GPU and until when, in one line. `make run` never waits for the GPU:
  `slots.py foreign` (exit 0 where a Godot outside the holder runs) lets a study decide for itself.
  (Stage 516, `docs/TDD_516_QUIET_WINDOWS.md`) **What holds the GPU shows no window and takes no focus**: its `godot` is
  `tools/quiet_godot.py`'s, the real one with its window never put on the screen, the pictures and timings as they were.
  `GPU_WINDOW=1` shows it, to watch a play. Never start a Godot with a window outside `slots.py gpu` (but `make run`):
  it takes the focus from whoever is at the machine.
  (Stage 1963, `docs/TDD_1963_NO_RUN_TAKES_THE_FOCUS.md`) `slots.py run`, of every kind, quiets its Godot too, and where the quiet
  one cannot be built a window is refused, never shown. A session's command that starts one by hand, or through `slots.py run`, is
  refused with how to run it (`tools/session_hooks.py`). One that came to the front all the same is told within the hour, by the run
  it was in: `python3 -I tools/fronts.py`, and `make errors` (`focus_taken`).
  (Stage 1211, `docs/TDD_1211_SHOWN_BEHIND.md`; the user, 2026-12-24: "I don't want routine tests which pop up windows
  into focus") **A shown window opens behind and out of focus**: `GPU_WINDOW=1` puts it on the screen behind every
  other window, never key, the game never bringing itself to the front (Godot's macOS host always does, whatever
  `no_focus` says; the library stops it). `GPU_WINDOW=front` is the window in front as before, only for a person
  watching at their asking. A test that needs a window in sight (a minimise, a hide), or drives System Events, is a
  one-off named in its ask, never a gate's or the train's.
  (Stage 641, `docs/TDD_641_GPU_BY_MINUTES.md`) **The queue ranks by expected minutes, not class**: each run's
  minutes are declared (`--minutes`, `SLOTS_GPU_MINUTES`, `make ... GPU_MINUTES=m`), else the median of its name's
  past runs (its worktree aside), else its class's (short 2, long 30). Waiters go shortest first, then by the time they
  asked; one passed over 15 minutes or by 3 runs still goes first. **A hold past its minutes gives way at its next
  turn**: inside a hold, each GPU run it makes (`GPU_HELD`) is a turn; past its minutes since it last took the GPU,
  with anyone waiting, the turn waits while the hold lets the GPU go, asks again after those waiting, and takes it
  back (its limit moved by the time without it; its minutes counted again from then). A single long run with no turns
  cannot give way: declare its minutes so that it waits its place.
- **Stage numbers and lands** (Stage 448, `tools/peers.py`):
  - **A stage's number** is claimed with `make claim TOPIC='...'` (`N=`: one asked), never by a message. A number is
    free where no claim, branch (local or origin's) or worktree `stage-N`, "Stage N" in main's history, or
    `docs/TDD_N_*` holds it. `make claims` lists the last 14 days' claims.
    (Stage 453) In a `stage-N` worktree, `make claim` claims N: its own branch and worktree do not hold it against it.
    (Stage 1554) Where N is claimed already, a claim of another topic there gets the next free number; and `make claim`
    says its number alone, with no news of the lands before it.
  - **Each land is news.** The train writes it down at the land, and every make in a worktree prints the lands since
    that worktree's last make (`!! news: ...`), with what to do after merging main: `make budgets` after a shader
    change, main's record files whole where they conflict, merge main soon after a tools change. `make news` lists
    the last day's. A peer is messaged only for what the news does not say.
- **Alarms** (Stage 628, `docs/TDD_628_ALARMS_WITH_OWNERS.md`): a known failure open on main past 3 h, and a branch
  left out of the queue past 3 h, are put to the Judge with their owner and said at every make in the owner's worktree
  (`!! alarm`). `make alarms` lists what holds.
- **Errors** (Stage 849, `docs/TDD_849_ERRORS_LEDGER.md`): `make errors` lists everything red, stuck or wasting (a failed
  gate or train, a run past its time, main red or unverified, a signed stage going nowhere, lands stalled), each with its
  owner, its age and what to do next. The session Watch keeps it: it tells the owner (`tools/errors.py told`, `ack`,
  `escalated`), and the Judge where nobody answers. `WAIT=1`, in the background, ends when something is due.
- Pushing a workflow needs `gh`'s `workflow` scope (`gh auth refresh -h github.com -s workflow`).
- **One reader asks GitHub for every session** (Stage 626, `docs/TDD_626_ONE_CI_READER.md`). GitHub limits the
  questions a minute across the account, and the conductor shares that limit with every session. So every tool here
  asks through `tools/ci.py`'s `gh()`:
  - **The cache.** A read (`gh api` GET, `run list`, `run view`) is answered from a cache all sessions share, for 20 s
    (`CI_READS_TTL_S`).
  - **The backoff.** A rate-limit refusal starts a backoff that every session keeps: 60 s, doubled up to 15 minutes.
  - **The order.** Near the limit (`CI_READS_SOFT`, 60 a minute; 30 before Stage 676) and during a backoff, everyone
    but the conductor (`CI_PRIORITY=1`) is answered from the cache or waits.
  - **How old an answer** (Stage 676): ten minutes at most near the limit (`CI_READS_OLD_S`), any age in a backoff; a
    read asked `fresh=True` is never answered from the cache. What a branch's head is, is asked of git (`ls-remote`).
  - **A session's own watch or loop** asks through `python3 -I tools/ci.py gh ARGS...`, never `gh` in a loop. (Stage 1385: ctest `gh_direct` holds the
    repository's scripts to it; a script of your own: `python3 -I tools/gh_direct.py check FILE...` before it runs.)
    `remote.py wait` asks once a minute, a run waited for longer once in up to three.
  - **Who asked how much:** `make ci-reads [MINUTES=]`. `CI_READS=0` turns the reader off, and it is off on the
    runners.
- **The plan's week, by session** (Stage 709): `make usage [TOP=] [SINCE=ISO]` reads the sessions' own transcripts
  (`~/.claude/projects`, subagents counted with their session), weighs each answer by the API's list prices (a
  relative measure, not a bill), and gives each session's share of the week since the reset (Saturday 01:00 UTC) and
  of the last 24 hours, the week by day, and the plan's percent (the client's cached figure, with its age) carried to
  the reset at the last day's pace. A session is named by its own name, else its worktree's status line.

## Packages

(Stage 239, `docs/TDD_239_PACKAGES.md`.) The game as a player installs it: `.github/workflows/release.yml`, run from
the Actions tab or by a push to `package/<anything>`. It builds the extension as Godot's release template, exports
`engines/godot` (`export_presets.cfg`), packages it with `tools/package.py`, starts the packaged game once headless
(`-- --smoke`: the host says the lab opened and quits) and keeps each package as the run's artifact (30 days):

| OS | Package |
|---|---|
| macOS (Apple silicon and Intel, 13.3 and after) | `chem-game-<version>-macos.dmg`, the app signed ad hoc |
| Windows x64 | `chem-game-<version>-windows-x86_64.zip` and `.msi` (WiX 5; the C++ runtime's DLLs beside the game) |
| Linux x64 | `chem-game-<version>-linux-x86_64.tar.gz` |
| The web (Stage 251, at OFF) | `chem-game-<version>-web.zip`: the page and its files, opened once in a headless Chromium |

- **One platform alone**: `gh workflow run release.yml --ref <branch> -f os=web` (or `macos`, `windows`, `linux`).
- **The web's page on this machine**: `make web-serve` fetches the branch's newest web page and serves it with the
  headers a threaded page needs (cross-origin isolated), and opens it; `WEB=<zip or folder>` serves another. A host
  that cannot set those headers has the page's own service worker set them (the preset's PWA option).
- **Nothing is published**: no GitHub Release and no Pages until the user chooses (2026-12-06).
- **Unsigned**: macOS asks to open the app by right-click, Open; Windows' SmartScreen asks "Run anyway". Signing turns
  on when the repository's secrets are set (`release.yml`'s header names them).
- A new file the host reads from `res://` must be in each preset's `include_filter` (ctest `package_self_test`).

### chemsim's tarball

(Stage 739, `docs/TDD_739_CHEMSIM_MANUAL.md`.) `make chemsim-dist` makes `build/chemsim/chemsim-<v>-<os>-<arch>.tar.gz`
from this build (`tools/chemsim_dist.py`: the binary stripped, `chemsim help --man` as `share/man/man1/chemsim.1`, the
three shells' completions, a README, the licences) and uses it unpacked in an empty folder (`--smoke`; ctest
`chemsim_dist` does the same). Linux x64's: `.github/workflows/chemsim.yml`, from the Actions tab alone (libstdc++
linked in statically), its artifact 14 days; (Stage 809) Windows x64's beside it (LLVM's clang, the runtime linked in).
Nothing is published: a release is the user's to ask.

## The shared build cache

Every tree compiles through the project's own ccache, `~/Library/Caches/chem-game-v2/ccache`
(`CHEM_CCACHE_DIR`, 40 GB, `CHEM_CCACHE_SIZE`; the user's own ccache is untouched; `-DCHEM_CCACHE_SHARED=OFF`
for the plain one): its paths relative to the worktree's root and the working directory left out of
its key, so a new worktree compiles from what another already compiled, godot-cpp's 1,100 files among
them. The compiler's version is in the key (`/usr/bin/c++` is a shim).

**What a generator makes is kept there too.** The flame fields (`chem_flamegen`: 4 minutes and 21 CPU-minutes here
for every rung, 12 minutes of a runner's 4 cores) are kept rung by rung in `chem-gen/flame-rungs/` in that directory
(Stage 481, `docs/TDD_481_FLAME_SOLVE_KEYS.md`; Stage 354 kept the whole output by the generator's objects). A rung's
key is what it is made of: the solver (Stage 635: its declared revision, `flame_field::SOLVER_REVISION`, in place of
its source text), every value of `data/flame.json` the solver read, its burner, its parameter and its floor; no
system, compiler or object. So:
- a change to the solver that keeps every rung's bits (a faster loop) solves nothing; one that moves them changes
  `SOLVER_REVISION`, and every rung is solved again. lab_tests' `flame_revision` cases (keyed by what they reach, so
  run again wherever the solver changes) solve a sample of every kind of rung again and fail where one is not the bits
  the build took: a solver changed and its revision not;
- a change the solver never reads (a flame's look, its metals' lines, the lab's reading of the fields) solves nothing;
- a rung added to a ladder is the only one solved;
- a rung solved on a runner serves this Mac (the same inputs solve to the same bits on both, Stage 257).

Where the solver or its data changes, **`make flame-fields`** solves the rungs the cache lacks on GitHub's runners (a
column a shard: a burner's parameter, its free rung and its floors) and keeps them here, so the build then solves
nothing (`WAIT=0`: started, `tools/flame_fields.py fetch RUN` later); a build that solves rungs itself says so.
`CHEM_GEN_CACHE=off`: always solved; `check`: always solved, and the build stops where a kept rung is not what was
solved (CI's weekly run without the result cache). ctest `flamegen_self_test` holds the rules on a small ladder.

**On GitHub the generators' directory is a cache of its own** (Stage 365, `.github/actions/gen-cache`): restored by
its prefix (`chem-gen-linux-`, the newest a run's branch or main holds) before the build and the Godot job's
extension, and saved after them where the build added an entry, keyed by what it holds (`tools/gen_cache.py`, some
8 MB). Main's compiler cache is saved once in four hours (Stage 308) and a branch's or a train's runs cannot save
into it: without this each of their builds solved the flame fields again until main's next save.

**A branch's rungs reach every build on GitHub through a store** (Stage 505, `docs/TDD_505_FLAMES_SHARED.md`): the ref
`refs/store/flame-rungs-2` (Stage 1002), which every build there reads (`setup-linux`, `setup-mac`). `make remote-check`,
`make remote` and `make land` put this tree's rungs in it themselves where the solver or its data changed, and
`make remote-check` has the runners solve first what nobody has. By hand: `make flame-share`. `FLAME_SHARE=0`: not shared.

## What keeps the gates quick

- **A ctest entry for each test case** (`lab_tests.<file>.<n>`, the n-th case of the file, by doctest's
  `--source-file` with `--first` and `--last`; Stage 40; the core's the same since Stage 68, `chem_tests.<file>.<n>`):
  ctest runs them side by side, the longest first once it has their
  times (`Testing/Temporary/CTestCostData.txt`), and the result cache keeps each apart. The cases are
  counted from the source's lines that start with `TEST_CASE(`; `lab_tests.<file>.count` fails if
  doctest counts another number (configure again: an edit to a test file does it), each entry fails if
  it ran no case, and `*.every_file_runs` fails if a test case is in a file no entry runs.
- **Marks before a test case** (`native/CMakeLists.txt`, `chem_add_cases`): `// ctest: parts N` makes it N
  entries (`lab_tests.<file>.<n>.<i>`), each run with `LAB_PART=i/N`, and the case does the i-th share of
  its heaviest loop (`native/tests/support/part.hpp`: `part().mine(k)`, by a hash of k, so the dear items
  that lie together are shared out). Only a loop whose every item is checked alone is parted: a statistic
  over the loop (a mean, a count of visible pixels) is not the same over a part. `// ctest: threads N` runs
  it on N threads (`LAB_THREADS`), and ctest counts it as N processors. Every other case keeps to one
  thread: side by side the cases fill the machine, and a thread more a case mostly waits.
- **The reference's heavy loops are dealt among threads** (`in_pieces`,
  `native/game/src/optics_reference.cpp`): the truth of a pixel's area (thousands of exact rays),
  the O8 check's scan, the renderer's frames. A piece is the same piece on every machine and
  results are joined in the pieces' order, so a result does not depend on the number of threads.
  `LAB_THREADS=n` sets it (default: half the machine's, six at most); ctest gives each case one, or
  what its mark says.
- **A load threshold, when asked** (Stage 68, `CTEST_LOAD=n`, `GATE_TEST_LOAD=n`: ctest's `--test-load`): no entry
  starts while the machine's load is over n. Four ctest runs of twelve, from three worktrees, were seen at a load
  of 106 on twelve cores. It is off by default: ctest starts none at all while the load stays up, its first among
  them, and a gate waited out another worktree's whole run (one without the threshold) doing nothing.
- **What a case needs that the build can make is made at build time** (Stage 68): the glassware's shapes
  (`chem_glassgen`, `data/glassware.json`: `glass::find` takes them; a test holds each to `glass::make` to the last
  bit). Making them was more than half of a short case's time, in every process.
- **The gates sample, a full gate takes all** (Stage 68): `make gates` runs the truth's heaviest comparisons at
  every third sample (`GATE_SPARSE`, `LAB_SPARSE=3`, as the sanitizer build always has; a bound on how many were
  compared scales with `sparse()`) and, under the sanitizers, the entries of 30 s or less in the release tree and
  20 s or less under the sanitizers (`ASAN_MOST_S`, `ASAN_OWN_MOST_S`, by ctest's own measured costs,
  `CTestCostData.txt`, `gate_cache.py --limit`; an entry not yet measured runs; one that needs a fixture whose
  setup is left out is left out with it), the rest named in the summary as left to `make gates-full`. A long play
  reaches the code's paths its short cases reach, and plays them longer. As the game grows the gates' sanitizer
  run grows with its short cases only; `make gates-full` runs everything.
- **A play waits a second at a time** (Stage 68): a tutorial followed, strictly or free, or played as a person,
  waits on the lab a second's frame at a time, the screen's view taken once a frame, not once a step (a wait ends
  at most a second later than in frames of 1/60 s; every experiment's and tutorial's results held so). The
  person's gestures keep their frames.
- **The budget** (Stage 68): the summary names every release entry over `GATE_BUDGET_S` (60 s). A new long one
  takes one of the ways here: a fixture, parts, `sparse()`, coarse frames where only its end is held.
  (Stage 132) The pace checks are the exception it names: each follows its experiment's tutorial at the scene's
  own cost, which is what it holds, so a slow scene's entry is long (alum's six minutes: two thirds of it the drying's
  own steps, a third its samples). They are the long tier's (the commit gate leaves them once measured; `make gates`
  and main's verification run them), and shorten as the redesign makes the scenes faster. Since Stage 399 an
  experiment's pace is held in its `verify_golden.ID` entry (`.K` a part): its strict run takes pace's samples as it
  plays (`chem_tool verify --pace-out`, then `tools/check_pace.py --from`), one play for both; `chem_tool pace` and
  `make pace-parts` are as they were.
- **The step's cost at every merge gate** (Stage 75): `make gates` plays the demo once unchecked beside ctest
  (`chem_tool bench`, about a minute of one core) and prints its instructions a step, against main's where the branch
  left it: `step cost: N instructions a step (demo), +X % against main's at <sha>`, and a `!!` line past
  `GATE_STEPCOST_WARN` percent (10). It never fails the gate. The counts are kept in
  `~/Library/Caches/chem-game-v2/step_costs.json` by the binary's content and the data, with the source tree when
  it was clean, so an unchanged binary is not played again and a branch's last merge gate gives main its count.
  `make gate` takes it with `GATE_STEPCOST=1`.
- **The Godot gate builds and runs only what needs the engine** (Stage 84): the extension (`make native PICTURES=0`),
  Godot's import and the GUT suite. The supplies' pictures are the native layer's (`chem_tool capture`, held by the
  native tests); the suite reads none. Capturing them was about 180 s of a new worktree's gate, now none.
  `make native` still captures them for the game. The rule for what goes where is the repo's: native first, a thin
  Godot host.
- **The supplies' pictures are shared by every worktree** (Stage 93): kept by their keys (each holds the renderer's) in
  `~/Library/Caches/chem-game-v2/pictures/RENDERER/KEY.json` (`PICTURES_STORE` over it), so a tree captures only what
  no tree has: a branch that changed the renderer leaves its pictures there for main after the merge, and one taken
  back finds the old ones. `make pictures` builds only `chem_tool`, lists every bench's supplies and their keys
  (`chem_tool capture --keys`), captures each missing picture alone, side by side (`--only`), and assembles the tree's
  file from the store (`tools/pictures.py`); a renderer unused for 30 days is removed. Cold: 68 s for 50 pictures at a
  load of about 30; warm: under a second (ctest `pictures_store`).
- **A cost is held by the work, not the clock** (Stage 74): a test that bounds what something costs compares the
  instructions the process retired (`proc_pid_rusage`, `ri_instructions`; `test_signals.cpp`'s `work_done`), as a
  share of the run it adds to. On a gate's crowded machine a thread moves between the performance cores and the
  efficiency cores, two to three times slower, so even its own CPU time swings by more than a small bound (signals.12
  failed three gates in five at a load of 20 to 50); the instructions moved by 0.1 % under the same load.
- **A check once a step**: a test that holds each step's trace to every invariant itself leaves the simulation's own
  checking off (`test_column.cpp`, Stage 70: each step was checked twice).
- **A simulation several cases start from is played once** (Stage 68): a ctest fixture. `// ctest: fixture setup
  NAME` before the case that plays it, `// ctest: fixture NAME` before each that reads it (`chem_add_cases`;
  FIXTURES_SETUP and FIXTURES_REQUIRED): ctest runs the setup first, and runs it whenever a case that needs it
  runs (the result cache's subsets too). Its files are in the tree's `fixtures/NAME` (`tests/support/fixtures.hpp`).
  The demo's (`test_demo_record.cpp`): the session played once, unchecked, its golden digests, results and notices
  held; after every command the lab's save and report, and the windows D2 plays from them (`windows.json`: a wait of
  more than 100,000 steps in two halves, a save between them; Stage 70), checked, together the gates' one checked
  play of the session, eight entries side by side; after every command the screen's scene (`tests/support/scene_file.hpp`, read back and held to what was
  written). The O2 scan's twelve parts read the scenes and play nothing (each part played the whole session before:
  207 to 395 s a part, 33 to 69 s now). A fixture is worth it where what it saves is most of the play: D2 read its
  saves once with each cut playing to the end, nine tenths of the steps after them, and waited a whole play for
  nothing; in windows from the saves, each cut to the next, it reads them again.
- **The sanitizer build's labs check no invariant** (Stage 68, `LAB_CHECK=0`, `ASAN_LAB_CHECK`): the release build
  checks every invariant at every step of the same trajectories (a lab's state is the same checked or not, D1),
  and `chem_tests` keeps every check under the sanitizers, its self-tests on corrupted traces and the four sweeps
  among them, so `check_all` itself still runs instrumented. The sanitizers want the code's paths; checking was
  60 % of their time.
- **The sanitizer build samples the heaviest comparisons sparsely**: `LAB_SPARSE=n` takes every
  n-th sample across in the tests that hold every pixel to 64 traced rays
  (`native/tests/support/sparse.hpp`; `ASAN_SPARSE`, default 3), as it runs fewer sweep worlds; and
  of a parted case only its first part, on four threads. The release ctest runs every sample.
- **The sanitizer build is optimized (-O2)**, still a Debug build whose assertions abort: the
  sanitizers instrument the same code. Its tests ran 237 s at -O1 and 102 s at -O2 (their summed
  work 1,649 s and 470 s; the machine was busier for the first).
- Measured (Stage 22, a machine busy with other work): the lab tests in one process, 368 s; as
  entries side by side with threads, 112 s. The closing gate (`make gates`): 37 min at the end of
  Stage 21; 8 min with the entries and threads; then the sanitizer build at -O2.
- **The GPU's cost is compared back to back**: the same machine reads a restarting pass from 1.6 to
  2.3 ms as its state drifts over an hour. A change's cost is the difference between it and the
  code before it, measured one after the other, three times each (`make pass-cost`).
- **The replays of the demo that hold digests run unchecked**: the lab's state is the same checked or not
  (D1), and `lab_tests.demo_record` checks every invariant at every step of the same session. So the cases that
  hold the record's digests (`demo: the session reproduces…`, `lab: a saved lab, loaded, continues…`)
  and the screen's O2 scan through the demo do not check each step again.
- Measured (Stage 40, M3 Pro, `docs/TDD_40_GATES.md`): `make gates` 614 s before (the release ctest 165 s,
  its last 100 s the one entry `lab_tests.optics` alone; then the sanitizers' 431 s, its last minutes the
  same entry); 320 s after, the release ctest and the sanitizers' together keeping the machine full; 284 s
  with O2 read at each nanometre (it read each half); 276 s with `kept` and the prism's slit sparse under
  the sanitizers.
- **Next, if it is needed**: the two runs end together (224 s and 274 s); what is left is their work. The
  sanitizers' longest entries are the prism's bands (140 to 180 s: a reference of 4,000 wavelengths a band).

## The conservation sweep

`sweeps: conservation holds on every step of every random world` (in `chem_tests`) builds random
species tables and worlds and drives them with random primitive calls, honest and dishonest.
`CHEM_SWEEP_WORLDS=n` sets the number of worlds (default 2000; the sanitizer build runs
`ASAN_SWEEP_WORLDS`, default 300). A failure names its seed.

`sweeps: heat flows downhill and entropy grows on every step of every random thermal world` does
the same for worlds with temperatures: random matter at 80–3000 K, reservoirs, conductances from
zero to 1e9 W/K, the topology changing between steps.

`sweeps: reactions run down their affinity and entropy grows on every step of every random
reacting world` adds reactions with random rates; random formation enthalpies and entropies make
them spontaneous in either direction.

`sweeps: rigid cells stay exactly full on every step of every random world with volumes` makes
about half the cells rigid, lets the edges pass gas, and gives every vessel a wall.

In the reacting sweeps one world in three has a reaction of the equilibrium law, and P1 is checked.
`CHEM_SWEEP_DUMP=1` prints the failing step's ledger, cells and edges.

## ctest entries

| Entry | Checks |
|---|---|
| `chem_tests.<file>.<n>`, `lab_tests.<file>.<n>` | the core's doctest cases and the lab layer's, an entry a test case (Stage 68 for the core's; `.<n>.<i>`: a part of one); `lab_tests.<file>.count`: the file's cases are those counted; `.every_file_runs`: no test case is left out |
| `capi_c_smoke` | a C11 host compiles against `chem_api.h` and links the shared library |
| `chem_tool_version`, `chem_tool_tables` | the headless host runs and prints the built-in tables |
| `lab_tests.demo_record.1` | the 3-stage demo reproduces its golden record digest for digest, its results and notices as measured, and keeps the screen's scenes for the O2 scan and the saves D2's windows start from (Stage 68; `demo_session` before) |
| `lab_tests.lab.13.<i>` | D2: the demo loaded at a cut plays on to the next, every invariant on every step, into the record's digests (together, every step of the session checked) |
| `pressure_session` | the pressure session through the C API (`chem_tool run`), every invariant on every step, against its own record (Stage 68) |
| `chem_tool_study_cooling`, `_decomposition`, `_balloon`, `_distillation`, `_dissolution`, `_crystals` | the studies run with every invariant checked on every step and end with the world's totals unchanged |
| `chem_tool_study_spectrum` | the band-count measurement runs, and the game's bands are within the colour threshold (GAME_SPEC §12.2) |
| `datagen_refuses_*` | `chem_datagen` refuses data that breaks a conservation law (an element or the charge out of balance, an unknown species, a malformed formula), so such data does not build |
| `*_no_engine` | core, lab, C API and headless host name no game engine |
| `core_no_libm` | the core calls no C-library transcendental function |
| `godot_adapter_includes` | the Godot adapter includes only `chem_api.h`, godot-cpp, the standard library, its own headers |
| `gdscript_budget` | at most 300 lines of GDScript outside tests and addons |
| `tool_scripts` | (Stage 1731) a script of `engines/godot/tools` that makes a lab turns off the player's own files (progress, pictures, authored benches, packs) before the lab opens; (Stage 1733) and a tool of `tools/` that opens the game itself does it in a folder of its own, `tools/own_user.py` (`tools/check_tool_scripts.py`) |
| `chem_tool_run_every_bench` | (Stage 1469) every bench in data/benches run 2 s by `chem_tool run` to its closing report, its totals unchanged; every failure named; fewer than 100 benches fails |
| `make_passes_words` | (Stage 1481) a person's words given to make (RE=, TC=, WHY=, RUN=, SUMMARY= ...) reach the tool as written, read from `make -n` |
| `data_source_changes_self_test` | (Stage 1450) the check that a branch's changes in data/ are said in data/sources.json fires on a row no entry speaks for (the check itself: the commit gate's verdict job, `make source-changes`) |
| `doc_test_names` | (Stage 1443) a test the living docs cite in backticks (GAME_SPEC.md, ARCHITECTURE, WORKFLOW, DATA_SOURCES, SESSIONS, REQUIREMENTS) is the start of a TEST_CASE's name; the map names every public header (`tools/check_doc_tests.py`) |
| `godot_api_matches_binary` | the installed Godot's API equals the file godot-cpp generates bindings from |

## Comparing numbers (Stage 128)

The tests' `doctest::Approx` is relative: `Approx(x).epsilon(e)` allows `e` times the larger of the two values, and a
value equals its own Approx at no tolerance (two lines of the vendored `native/extern/doctest/doctest.h`, held by
`native/tests/test_approx.cpp`; doctest's own allowed `e * (1 + |x|)`, nothing on a number far under 1). A failing check prints
both doubles exactly.
- A quantity whose truth is zero, or a count of whole quanta, says its absolute margin:
  `testing_support::within(x, share, margin)` (`native/tests/support/approx.hpp`), not a bare `.scale()`.
  (Stage 1440) A share is a part of the value, in (0, 1), and a margin is not negative: `within` fails the check that
  asks for anything else (a share of 1500 once held a heat to nothing).
- A tolerance is what the claim allows and says why (rounding, single precision, a quantum, the source's own
  uncertainty); a gap past it is the model's or the claim's to settle, never a wider epsilon without a reason.
- Expectations from the tables, not rounded constants (a molar mass, pi): a test's own 18.015 is good to 3e-5.

## The pass's digest

(Stage 242.) A change of the per-pixel source (`native/game/shader/`) says whether it moves the picture, and is held
to what it says on the CPU, with no GPU:

```bash
make pass-study [ONLY=bench]          # each play's marks: a digest of every sampled pixel's bits, and the frames' work
make pass-ab BASE=main                # this tree's source against BASE's: passes on the same bits alone
make pass-ab BASE=main PICTURE=1      # ... or on the same picture: no pixel over WITHIN=1 on the eye metric
make pass-ab BASE=<commit> WHOLE=1    # BASE built whole as its commit has it (Stage 242 on)
```

- `chem_tool study pass` plays thirteen plays of `data/plays` (Stage 252: five added by what the first eight left
  unrun) through `lab::OpticsFrames` in double and in single
  precision (every sixth frame of the play a frame of the pass, every eighth pixel across and down) and prints a line
  a mark: about half a minute on the clock for all of them on a quiet machine, 16 s of CPU for `--only bench`.
- `tools/pass_ab.py` keeps a worktree of its own for the base (`.claude/worktrees/pass-base`). Without `WHOLE=1` the
  base is this tree's HEAD with BASE's `native/game/shader` alone, so only the source differs; what is not committed
  outside that folder is on the new side only (it says so).
- `chem_tool study pass --fresh` begins each corner and pixel with the source's per-thread globals as they are
  declared, as a GPU's invocation begins: its lines are the lines without it, or the source reads what another pixel
  left (`lab_tests.pass_digest.2` holds the bench play to it at every commit).
- The plays run on a clock that counts their frames (`Ui::set_clock`), not the machine's: a run is the run before
  it, line for line, but for the last field.
- The last field of a line, `work`, is the instructions the mark's frames retired (`lab/work.hpp`; macOS: where a
  machine counts none, the field is not printed). Two runs of one source are within 0.2 % of each other a mark.
  `pass_ab.py` prints the new side's as a part of the base's (each build's whole; a play's where it is over 0.5 %
  apart): what a change costs or saves a pixel on the CPU. It decides no verdict, and a GPU's time is measured on
  the GPU (`make pass-cost`).
- **Where the time goes on the CPU** (Stage 247): `make pass-cpu-profile [ONLY=viewer] [TOP=25]` builds a tree of
  its own (`native/build-prof`: the single-precision build of the source with its functions kept as functions),
  plays the study through it on one thread under the system's sampler (`sample`, macOS; two seconds at a time) and
  prints, play by play, each function of the source's share of the frames: its **own** (its text and the helpers it
  calls) and **with** everything it calls (`tools/pass_profile.py`; tables in `build/profile/`). A corner's samples
  are weighed a quarter, as a whole screen has them (a sampled pixel has four corners to itself). The profiled
  build's instructions as a part of the ordinary build's are printed with each table (1.3 to 1.5: functions kept
  apart cost calls), so it is a ranking, not a count; and it is the CPU's: a pass's milliseconds are the GPU's
  (`make pass-cost`). About 2.5 minutes; two runs agree to about a point of the frames (1.6 at most in "with").
- The study's `work` (above) is not weighed so: a corner counts four times in it.
- **What of the source the plays run** (Stage 252): `make pass-coverage [TRY=data/plays/a.json,...] [TOP=30]`
  plays the study through the coverage tree's `chem_tool` (`native/build-cov`, one thread: with more the
  coverage's counters race and lines show as run that were not) and prints the source's lines held and run, the
  functions reached from the frames' entries that no play runs (what `make pass-ab` is blind to), the functions
  run in part, and with `TRY=` what each further play would add (`tools/pass_coverage.py`; `chem_tool study pass
  --play FILE` plays any play). Today: 95.3 % of the lines the frames reach; `chord_of_part`, `inside_between` and
  `tube_normal` run by no play. A stage that rewrites a function looks at its unrun lines first.
- `pass_ab.py WHOLE=1` with a base whose study has other plays holds the two on the plays both have and says the
  rest.
- **Every pass compiled off the GPU** (Stage 259): ctest `shader_compiles` (`tools/pass_compile.py`) assembles each
  of the host's passes' sources as `native/hosts/godot/optics_compute.cpp` does (it reads that file as text, and
  stops on a piece it does not recognise), compiles it with `glslang`, and holds two counts a pass to
  `tools/pass_budget.json`: its SPIR-V's instructions, and its `main` with every call written out where it is made,
  counted after `spirv-opt` has carried constants through the locals (what the device's compiler is left with). A
  stage that adds to a pass re-records them, in the open: `python3 -I tools/pass_compile.py --write`. Both tools
  come with `brew install glslang` (apt: `glslang-tools spirv-tools`; the runners' setup installs them); with
  neither the entry is skipped on a person's machine and fails on a Linux runner (Stage 272: the gates' runners; a
  macOS runner, the smoke's alone since Stage 263, installs neither). A pass may be up to 2 % over its record on
  every machine alike (Stage 279: the runners' tools are not the record's, and what lands is decided there; held
  to the instruction here alone, a few instructions landed and then failed every commit gate); the entry's line
  says when the counts are no longer the record's.
  (Stage 1695) An ask that changes the record and nothing the passes are made of is told to put main's back. (Stage 1726) One that
  changes what they are made of and leaves other counts than the record's is told to write it (`pass_compile.py --recorded` tells;
  `--write`). `make review` refuses both before it spends anything.
- `make shader-profile [PASS=BEAMS_GROUPS] [WITH=1] [TOP=30] [STUB=f,g]`: each pass's counts, and under one pass's
  `main` the functions that come to most (`WITH=1`: by a function with all it calls); `tools/pass_compile.py
  --callers F`: who holds each copy of F, in each pass. `LAB_DUMP_SOURCE=dir` on a GPU run leaves each pass's source
  as the device is given it, and `pass_compile.py --against dir` holds the tool's text to it.
- `make compile-cost [BASE=<commit>] [STUB=f,g]` (`LOCAL=gpu`; `tools/compile_cost.py`): the game opened once in a
  window with a source the device's cache has not, each pass's seconds read from the host's lines; a run more for a
  base's per-pixel source, and for the tree's with the named functions returning at once. Some five minutes a run;
  the sources are read, and the project taken as it stands, when it is asked (a snapshot, Stage 286): the tree edits
  and builds on while it runs. A pass's seconds do not follow its size (TDD 259 §4): a change's gain is measured with
  `STUB=` before it is built.
- `make pass-times [PLAY=data/plays/cost.json] [BASE=<commit>] [STUB=f,g] [TURNS=3] [WHOLE=1|PLAIN=1|GOVERNED=1] [RAYS=n] [FPS=n]` (Stage 272;
  `LOCAL=gpu`; `tools/pass_times.py`): a play in a window, the governor off, the host's list ended after each kind of
  pass and the device waited for (`LAB_PASS_TIMES`: a `PT` line a frame, a `PM` line where the play's mark changes; Stage 534:
  in the run's kept lines, `PK` the pool of kept beams made or grown, `PR` a view's change resampled, `PW` the pixels changed and moved);
  each mark's median frame by pass (the screen's, the corners', the lean pass, the full pass, the parts apart, the
  meter), the pixels the lean pass listed, the play's own frame. With `BASE=` or `STUB=` the versions are played turn
  about, and a mark is "apart" only where the turns' ranges do not meet and it is 0.1 ms or more. The waits cost (a frame so timed is longer
  than a player's): `WHOLE=1` waits once a frame (`LAB_PASS_TIMES=frame`: the list's own milliseconds, the passes
  together), `PLAIN=1` times the frame alone, nothing waited for (a mark's median, mean and worst), and `GOVERNED=1` that
  with the governor on, the frame a player has; `FPS=n` holds the frames to a rate (the engine's `--max-fps`).
  **A waited mark's milliseconds belong to its run's rate** (TDD 272 §5: the device took 7, 21 and 11 ms for one
  mark's same lists as its frames came): they compare versions played turn about and say which pass a mark's time
  is in; what a change brings a player is its unwaited frames beside the base's. Each run's lines are kept
  (`build/profile/pass_times/`, read again by `--read`). A version's first turn compiles its
  passes cold; on a snapshot taken when it is asked, as for `compile-cost`: every turn times what was asked. ctest `pass_times_self_test`
  holds the reading to the lines the host and `tools/play.gd` print.
- The digests are not kept in the repository: both sides are made on one machine, so a machine's own sine and a
  scene composed otherwise are on both sides alike. Nothing here says the GPU's picture stands: that is O4's
  (`make screenshots`), after any change of the source or of the Godot host. (Stage 442) Its shots wait for the pass
  to settle (`ChemLab.optics_settled`), and O4 is held to a record of the pixels that stand off
  (`bench/o4/screenshots.json`, `tools/o4_record.py`): a run fails only where a shot has more pixels off than its
  record. A shot's count varies from run to run; a run's counts go into the record with `O4_WRITE=1`, which keeps each
  shot's most. Look at the shot's `_optics_alone.png` first.
- Bits that moved are not a failure by themselves: `PICTURE=1` prints, mark by mark, how many pixels are not the
  same bits, how many are over the threshold and the worst, and passes when none is over. A change beyond that is a
  change of the picture: the evidence goes to the user.

### The source's size

(Stage 242.) ctest `shader_budget` counts the per-pixel source's lines of code, functions, per-thread globals, the
places each large function is called from, and each entry's lines with every call written out, and fails where one is
over its number in `tools/shader_budget.json`. A stage that adds to the source raises the number there and says so
in its TDD; one that takes away runs `python3 -I tools/check_shader_budget.py --write`. `--table [ENTRY]` prints what
an entry's size is made of: each function's copies and their lines.

## Goldens

Files under `bench/` are committed evidence of behaviour. `bench/sessions/<name>.jsonl` is a
session's record: one line per command with the step it ended on and the SHA-256 of the whole
state. `make sessions-check` replays every session against its record; the `goldens` gate fails
while a file under `bench/` differs from the index.

Any change to the physics, the data or a session's script changes its record's digests. What that change is, the
record's readings say (Stage 147, below): within each instrument's resolution, `make sessions` makes the record again
as it is; beyond it, re-recording is a behaviour change: show what changed (the readings' table, `make demo`) and
why, get the user's approval, then `make sessions APPROVED=1` and commit the record with the change. (Stage 597, the
user, 2026-12-19) Land first, approve after: `make sessions`, `make verify-record` (and `make records`), `make
pre-land`, `make remake` and the train record a reading beyond its resolution and list it for the user
(`tools/approvals.py`, `make approvals`; every make says how many wait on main; a branch's from its land on, Stage 1474), the stage going on; `APPROVED=1`: the
user approved it already, not listed; `APPROVED=0` or `APPROVE_LATER=0`: refused, as before. A stage shows its own
table at its sign-off; a reading the user does not take becomes a fix-forward stage. Smooth's, carry's and the
estimators' records still wait for `APPROVED=1`.

- (Stage 147) **Each record's readings beside it**, `bench/sessions/<name>.readings.jsonl` (`lab/record.hpp`,
  GAME_SPEC §13: what instruments read of each vessel after each command and when the lab warned, each with its
  resolution). `chem_tool bench SESSION --check RECORD` ends 0 where the session reproduces its digests, 3 where a
  digest differs and every reading is within its resolution of the record's, 1 where one is beyond it, the readings
  that moved printed with both values and the difference in resolutions. So:
  - **a stage that changes no behaviour** (a refactor, a cache, a layout) holds the digests: `make sessions-check`
    and the `goldens` gate, as before;
  - **a stage whose digests move within the readings** runs `make sessions` (no approval asked: nothing a player could
    read moved), and puts the table it prints in its TDD;
  - **a stage that moves a reading beyond its resolution** shows the table to the user, and re-records with
    `make sessions APPROVED=1` once they approved (Stage 597: `make sessions` records it and lists it for the user,
    shown at the stage's sign-off).
  A merge's re-record (`make pre-land`) holds the merged build's readings to main's and the branch's in the same way:
  each within its resolution of one side's (`tools/land.py`, `readings_moved`), where both sides keep their readings;
  a side from before Stage 147 is held line by line, as below.

- (Stage 118) **The state is digested by what each cell holds**: each species a cell holds by its name, its amount
  and its grains (`Lab::digest`), so a species added to the table, which no bench holds, moves no record. (Stage 1215)
  What each reaction did is digested by its cell and the reaction's id, so a reaction added, which no bench runs, moves none
  either (lab_tests `tables: a substance or a reaction added ...`).
- (Stage 118) **Each record's measured results beside it**, `bench/sessions/<name>.results.txt` (what
  `chem_tool run` prints from "measured after" on, without the rows of elements nought throughout; `make sessions`
  writes them). **After a merge of main** that changed a record on both sides (`tools/merge_golden.sh` marks it),
  `make pre-land` plays every session on the merged build (unchecked, `chem_tool bench`: the state is the same,
  D1; the gates' `demo_record` checks every step) and takes its records on its own only where every measured result
  is main's or the branch's (the user's rule, 2026-11-29); else it stops with what moved, and
  `make pre-land APPROVED=1` takes them once the user approved.

## Playing by text (Stage 686)

The game played with no window and no GPU, by the names of what is on the screen: to try a feature of yours as a player
meets it, at any point of an experiment, in a second or two a line. `chem_tool play` (GAME_SPEC §13.21) takes a line and
answers with what changed.

```bash
make core                                       # once: it plays this worktree's game
python3 -I tools/play.py open fizz              # an id of data/experiments.json: its screen, and the commands
python3 -I tools/play.py do 'click item:jar' 'right item:flask' 'click panel:tip:malachite'
python3 -I tools/play.py do look                # everything on the screen by name; `read`: what is written on it
python3 -I tools/play.py do 'wait 60'           # it ends early at a step passed or a notice
python3 -I tools/play.py do 'report confused: which of the two is the acid?'
python3 -I tools/play.py close                  # what was told, the report and the journal's replay command
```

- **What you see is a player's**: a name not on the screen is refused. A panel that is closed, a tab, a row of the cabinet
  or the list out of sight and a readout that follows the pointer have to be come to as a player does: `click` its
  button or tab, `wheel cabinet down 3`, `hover item:flask` and then `read`. Supplies, Storage and the details are shut
  behind their booknotes (Stage 679): `hover booknote:supplies` opens Supplies, and what is in it is on the screen
  while the pointer stays within its reach; `click` on a booknote pins its panel open.
- **`report stuck:`** says you could not do it, **`report confused:`** that you did not understand it. Say it in the words
  that confused you: those are what a tutorial's or a puzzle's author needs. `bug:` and `note:` for the rest.
- A play is kept between shell calls by a small process of its own, which ends by itself after half an hour with nothing
  asked. `--name` keeps two at once; `--actions N` ends it at N actions.
- By a script: `chem_tool play fizz --script FILE --journal OUT --report OUT`, a line an action, `#` a comment.
- It is no picture: a look, a colour or a motion is still judged on the screen (`make run`, the smooth walk).

**By hand** (Stage 1039): `python3 -I tools/play.py open fizz --hand`. The player has no names, only places: `screen` tells
each thing as a screen reader would, with its middle and its size; `move 640,512`, `click`, `press`, `move 700,300 in 2`,
`release`. Use it to find what the screen does not tell: what can be done by name and not by hand is a gap of the element
tree's.

**A gesture made or changed** (Stage 1438; GAME_SPEC §13.21, Every gesture). In the same stage, its row in `data/gestures.json`
(`since` your stage; a changed gesture's `since` is raised, and it is owed a beginner's play again) and its script
`data/gestures/<id>.txt`: lines of the player by hand, a place written `<item:flask>` or `<item:flask+10,-4>`, `given {...}` first for
what the lab must already be, `says WORDS` for what must be told. Try it: `chem_tool gestures ID --say`, or unlisted, `chem_tool gestures
--at fizz --script FILE --say`; the marks its hand left are told. A few seconds of the lab's time at most: every gate plays it.
`make gestures` tells what a beginner has still to play; Playtest plays it and records it (`make gestures PLAYED='a,b' RESULT=passed`).

**A landed change is played** (Stage 1706, `docs/TDD_1706_PLAYED.md`; the user, 2026-12-28). `make plays` tells which stages on main a player can
meet and nobody has played; past three days the error ledger names them. It holds no landing. Playtest keeps a play: `make plays STAGE=1685 PLAYER='haiku 2'
RESULT=passed` (`failed` or `unseen` with `NOTE=`), `make plays PUZZLE='a,b' HAND=1 ...` for puzzles played by hand gestures, `make plays RUN=1 ...` for the
run through all puzzles. Every puzzle by hand and one run to the end are due each week: over 8 days old is an alarm.

**A model as the beginner** (Stage 688, `docs/TDD_688_A_MODEL_AS_THE_BEGINNER.md`): `python3 -I tools/beginner.py fizz`. A run of
Claude Code apart from every session plays the tutorial by the same lines, given nothing but the screen, and tells what it
could not do and what it did not understand, apart. **It spends the user's plan: ask the inbox before each play by a
model** (`make ask KIND=question`); playing by text yourself needs no asking. Started by hand only, one at a time, never by a
make, a gate or a schedule. Its next use is on puzzles, once some can be played; tutorials are not played so any more (the
user, 2026-12-21).

## A compound's smell (Stage 637)

The game ships a table of smells, looked up (the user, 2026-12-20: `docs/roadmap/SMELL.md` §9). A compound's smell
is a row of `tools/smell/lab_smells.json`, settled by a person from what sources say. **Every species that can be
in the air (a gas or a vapour of `data/species.json`) has a settled row**, and the table the game reads is made from
them (Stage 684): the ctest `smell_rows` fails without one and names the command. A copy of the repository may leave
`data/smell/` out (its licence is its own, CC BY-NC 4.0): it passes, and nothing smells in it.

1. `make smell-row ID=<the species' id, or a compound's name>` (`SMILES='...'` for a compound the game does not
   hold, with its stereo marks where mirror images smell differently): what every source in the cache says of it,
   each statement with its reference; where else to look when they are silent; its row drafted.
2. Settle the row in `tools/smell/lab_smells.json` as **described** (its words, the statements they rest on, a
   threshold in air with its source, pleasantness with its basis, whether it irritates), **odourless** (the
   statement that says so, or what was searched), or **by its relatives** (no public description: what was
   searched, the rows it is like).
3. `make smell-table`: refused, with every reason, while a row is not settled.
4. `make smell-found NAME=<the kept table> ADD=<id>`: its look, found beside the table's others (none of them moves); then
   `make smell-bake NAME=<the kept table>`: `data/smell/table.json` made again. `python3 -I tools/smell_rows.py` (ctest
   `smell_rows`) then passes; `chem_tool smell <id>` shows the row as the game reads it.

In full, with what each part means and how a draft's numbers are made: `tools/smell/README.md`, "A compound's
smell". It needs the smell pipeline's interpreter and cache (`make smell-env`, `make smell-fetch`).
