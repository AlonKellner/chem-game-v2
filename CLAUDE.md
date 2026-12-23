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

`docs/ARCHITECTURE.md`: "The map", each directory and its headers (a stage changes it only where it adds a directory or
a header), then each layer's clauses stage by stage (a stage adds its own lines). Read your layer's before changing it.

- `native/core/` — the simulation kernel, namespace `chem` (GAME_SPEC §3–§12); `native/tables/` the data's reader;
  `native/datagen/` the data embedded at build
- `native/game/` — the engine-free lab, namespace `lab` (GAME_SPEC §13): the bench, the screen, the optics, the tools
- `native/capi/` — `chem_api.h`, the game behind a plain C ABI; `native/hosts/headless/` `chem_tool`;
  `native/hosts/godot/` the Godot host (no game logic); `engines/godot/` the Godot project
- `data/` — source-of-truth data (every number in `data/sources.json`); `bench/` the records; `.github/` CI's gates
- `docs/` — `WORKFLOW.md` (gates, every command), `DATA_SOURCES.md`, `ARCHITECTURE.md`, a TDD per stage

## Testing

The protocol, and every command with its knobs: `docs/WORKFLOW.md` ("Commands").

```bash
make check TC="x*" | LTC="x*" | LSF=file.cpp    # one doctest filter (chem_tests / lab_tests), its binary built alone
make quick                      # between commits: only what a change can affect (result cache)
make gate                       # before every commit (SKIP_GODOT=1: the engine-free gates)
make remote-check AREA=lab      # what would take this machine past 5 min, on GitHub's runners (make remote CMD=...)
make records                    # a behaviour stage's records: verify-record, pace-parts, times-record, shares
make sessions                   # the sessions' records made again (sessions-check: held to them)
make approvals                  # readings recorded beyond their resolution, for the user (Stage 597)
make ask SUMMARY='...'          # the stage's sign-off asked of the inbox; make ask-wait in the background (Stage 599)
make ask KIND=question SUMMARY='...' QUESTION='...'  # any other question for the user, asked of the inbox first (Stage 609)
make land                       # at the sign-off: queued on the train (land-status, news); PRIORITY=1 a tooling stage
make claim TOPIC='...'          # the next free stage number
make play-ready                 # before a look: the game built and warmed; make run opens it
```

- Tests: doctest `TEST_CASE`s in `native/tests/*.cpp` (`chem_tests`) and `native/tests/game/*.cpp` (`lab_tests`),
  names ending `(Stage N)`; Godot's own (GUT) in `engines/godot/tests/`; the screen is tested natively
  (`test_ui.cpp`, `Ui::locate`). How they are split into ctest entries: `docs/WORKFLOW.md`.
- **No session waits more than five minutes for this machine** (Stage 210, `docs/WORKFLOW.md` "Local runs and remote
  runs"): every build and test run takes the machine's slots (`tools/slots.py`); one that would pass `LOCAL_MOST_S`
  (300 s) is refused with its remote run said: run it with `make remote-check` / `make remote` and wait in the
  background. Only the GPU's runs (`LOCAL=gpu`) and what must read this machine (`LOCAL=only REASON='...'`) run here
  longer. Records are written here, but `make verify-record`'s digest records (each experiment's `.jsonl` and
  `.readings.jsonl`) are made on GitHub's runners and written back (the user, 2026-12-22, inbox q371 and inbox items 4
  of 21:20; Stage 801, byte for byte the Mac's); timing records (times, pace, points) and the sessions' records stay the
  Mac's, and a stage's records touch only its own experiments (Stage 816). **macOS on CI is the smoke in
  main's verification and nothing more** (Stage 263, the user), anything more on macOS by hand; since Stage 257
  the lab calls `chem::portable`, never libm (ctest `lab_no_libm`), so Linux checks the Mac's digests bit for bit.
- **A script that runs on Godot's own thread never waits unbounded**: every loop in `engines/godot/tools/` has a limit, and a windowed Godot started from a shell is given a time limit (`perl -e 'alarm 90; exec @ARGV' godot …`). An unbounded wait froze the window once. (Stage 516) Such a Godot runs under `tools/slots.py gpu`, which shows no window and takes no focus (`GPU_WINDOW=1`: shown).
- **GitHub is asked through one reader** (Stage 626): a session's own watch or loop on CI runs `python3 -I tools/ci.py gh ARGS...` (cached for every session, backing off at GitHub's rate limit, the conductor first), never `gh` in a loop; `make ci-reads` shows who asks how much.
- **Invariants over examples**: a property goes in the catalogue (GAME_SPEC §18) as a named check with a self-test that proves it fires on a corrupted trace.
- **Fetched data is documented and held to its source**: `docs/DATA_SOURCES.md` in full, and a gate test at the
  source's own conditions; every number in `data/` has an entry in `data/sources.json` (ctest `data_sources`). In full:
  `docs/WORKFLOW.md` ("Commands").
- **Regression policy**: after Stage N, all tests from Stages 0 through N pass before proceeding.

## Stage Workflow

1. Spec first: the stage's section of `GAME_SPEC.md`, its invariants, its rows of `docs/DATA_SOURCES.md` verified
2. Tests, then the kernel green under `make check`; `make gate` before each commit (small green commits on a branch)
3. The lab layer, the C API, the hosts, as the stage needs
4. Records: a stage that says it changes no behaviour leaves every digest as it is. Where a digest moves, the record's readings judge it (`chem_tool bench SESSION --check RECORD`): every reading within its instrument's resolution, the record is made again and the readings that moved go in the stage's TDD; a reading beyond it is a behaviour change: (Stage 597, the user, 2026-12-19: land first, approve after) the record is made and its moved readings listed for the user (`make approvals`), the stage's own shown at its sign-off, and none waited for after it (a merge's or a train's re-record lands; one the user does not take becomes a fix-forward stage); any other golden changed (smooth, carry, estimates) waits for the user's approval as before
5. Docs: the stage's TDD doc (`docs/TDD_NN_<TOPIC>.md`, phase table), its CHANGELOG entry headed `## Unreleased
   (DATE, Stage N; ...)` (not GAME_SPEC's Version line: landing sets both), its lines in `docs/ARCHITECTURE.md`;
   the commit gate closes the stage (Stage 119; the user, 2026-12-22, inbox items 4 of 21:20: before its land a
   stage runs only its build, the tests its change reaches and its own experiments' records; the full smooth walk, ASan
   and the sanitizers, and the long tier run on main after the land, are attributed to their land, and are fixed forward
   by its owner at once; nothing is loosened; `make gates` or `AGAIN='why'` only when a stage wants them before it lands)
6. The sign-off is asked of the inbox (Stage 599, the user, 2026-12-19), not of the user in the session: `make ask
   SUMMARY='...'` (what the stage does, what moved, what to look at: `LOOK='cd <worktree> && make run'`, `QUESTION=`,
   `EVIDENCE=` pictures), then `make ask-wait` in the background. The inbox session signs it off on the user's behalf,
   rejects it (its why: fix and ask again), or brings it to the user, who tests interactively (or reviews the headless
   report). (Stage 737, the user, 2026-12-22: "Proceed with your recommendation about Flows proposals") One brought to
   the user with the inbox's provisional recommendation is gone on with at once: `make ask-wait` exits 0 and says
   PROVISIONALLY; commit the sign-off and land (an overrule after is a fix-forward stage); a question goes on with the
   option given. Where a look is asked, start `make play-ready` in the background first: the user never waits on a build.
   Every other question for the user goes to the inbox first too (Stage 609, below). At the sign-off,
   `make land` (in the background) queues the stage: the train's CI full gate is its one full gate (Stage 306; `make
   pre-land` is optional), or (Stage 771, the user's yes) none: a branch whose own gate passed lands alone where that verdict
   holds on main. Trust it and go on: a train's failure is fixed on the branch and queued again, no new
   sign-off; a failure found on main after a land is fixed forward by a new stage, never by a revert. The remote is
   cleaned up (Stage 726): a landed branch is deleted there by the train; `make branches` lists the rest
7. Failing interactive tests become automated tests; fix and re-run until all pass

**The user reads the inbox session alone** (Stage 617, the user, 2026-12-20: "by default I will no longer read sessions
except for the Inbox session"). Never assume the user reads your session: write nothing there for them to act on.
Everything for the user goes to the inbox, which decides on their behalf or relays it: sign-offs and questions by `make
ask`, anything else (a finding, a status, a warning, a problem) by SendMessage to "Inbox". Only when the inbox points
the user to your session do they talk to you there.

**Every question for the user is asked of the inbox first, and waited for** (Stage 609, the user, 2026-12-20: "everything
should first get your own opinion before it comes to me"). Not only sign-offs: a design choice, an option, a look, a
"proceed?", anything AskUserQuestion would ask. `make ask KIND=question SUMMARY='...' QUESTION='the options, your
recommendation' [LOOK='cd <worktree> && make ...']`, then `make ask-wait ID=n` in the background (Stage 747: everywhere here, the Bash tool's
run_in_background, never `&`, whose end wakes nobody; the hooks refuse it). Exit 0: answered (by
the inbox on the user's behalf, or by the user through it); go on. One the inbox brings to the user is still waited for,
unless it gave a provisional recommendation (Stage 737): then go on with it; the user answers through the inbox. (Stage 614) Once `make ask-wait` says signed, commit
the sign-off and `make land` at once: the land waits for the branch's gate itself. **Whenever you say you are
waiting, name on what**: the inbox's request N (open or brought to the user), a run's URL, or the user's answer to a
question the inbox gave them. Never "waiting" alone.
**Always be working** (the user, 2026-12-22, inbox items 4 of 21:20: "Sessions should always work on something"): waiting
is not work. While a stage waits on the inbox, a train or a run, build the next item of your backlog in another worktree
(from main; stack only where the code needs it), and check your branches' land state (`make land-status`) each time you
wake. An empty backlog is told to the inbox at once. (Stage 617, the user, 2026-12-20) **When your backlog is empty**
(nothing claimed and building: only waiting on the train, or a track ended), tell the inbox: `make ask KIND=question
SUMMARY='no active work: <what is queued or landed>' QUESTION='next? <your proposal, or that your track is done>'`, and
wait. The inbox gives you the next work or tells you to stop (the user then closes the session), or brings it to the
user. Start no new work of your own after a track ends.
**Keep your status line** (Stage 629): `make status DOING='...' WAITING='...' WHO=<your session's name>` in your
worktree whenever what you do or wait on changes (WAITING named as above); `make sessions-status` shows every
session's, with its branch's train and open inbox requests, so the inbox sees all of them without asking.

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
