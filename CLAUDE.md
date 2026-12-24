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
- **Local runs**: no session waits more than 5 min for this machine (`tools/slots.py`; past 300 s a run is refused with
  its remote form: `make remote-check` / `make remote`). Digest records are made on GitHub's runners; timing records
  (times, pace, points) and sessions' records are the Mac's. macOS on CI is main's smoke only. In full: `docs/SESSIONS.md`.
- **Godot from a shell** is time-limited (`perl -e 'alarm 90; exec @ARGV' godot …`) under `tools/slots.py gpu`;
  every loop in `engines/godot/tools/` has a limit (Stage 516).
- **GitHub** is asked through `python3 -I tools/ci.py gh ARGS...`, never `gh` in a loop (Stage 626).
- **Invariants over examples**: a property goes in the catalogue (GAME_SPEC §18) as a named check with a self-test that proves it fires on a corrupted trace.
- **Fetched data is documented and held to its source**: `docs/DATA_SOURCES.md` in full, and a gate test at the
  source's own conditions; every number in `data/` has an entry in `data/sources.json` (ctest `data_sources`). In full:
  `docs/WORKFLOW.md` ("Commands").
- **Regression policy**: after Stage N, all tests from Stages 0 through N pass before proceeding.

## Stage Workflow

The rules in full, with the user's words and dates: `docs/SESSIONS.md` (read it before your first stage).

1. Spec first: the stage's section of `GAME_SPEC.md`, its invariants, its `docs/DATA_SOURCES.md` rows.
2. Tests, then the kernel green (`make check`); small green commits on a branch, from main (stack only where the code needs it).
3. The lab, the C API, the hosts, as the stage needs.
4. Records: a stage that changes no behaviour moves no digest. A moved reading within its resolution: the record is made
   again, listed in the TDD; beyond it: made and listed for the user (`make approvals`; land first, approve after). Any
   other golden waits for the user's approval.
5. Docs: `docs/TDD_NN_<TOPIC>.md`, a CHANGELOG `## Unreleased (DATE, Stage N; ...)` entry, its `docs/ARCHITECTURE.md`
   lines. Before its land a stage runs its build, the tests it reaches and its own experiments' records; walks, ASan
   and the long tier run on main after, and their failures are fixed forward by the land's owner.
6. Sign-off: `make ask SUMMARY='...'` (LOOK, QUESTION, EVIDENCE), then `make ask-wait` in the background; signed (or
   escalated with a provisional recommendation): commit the sign-off and `make land` at once, in the background.
   A train's failure is fixed on the branch and queued again; a failure on main is fixed forward, never reverted.
7. Failing interactive tests become automated tests.

**Sessions** (in full: `docs/SESSIONS.md`): the user reads only the Inbox session; everything for the user goes there
(`make ask`, `make ask KIND=question`, or SendMessage to "Inbox"), and every question is waited for. Name what you wait
on. Always be working: while waiting, build the next backlog item in another worktree and check `make land-status`; an
empty backlog is told to the inbox (`make ask KIND=question SUMMARY='no active work: ...'`). Keep `make status
DOING= WAITING= WHO=` current. No stage is complete without its sign-off.

Commits: `Stage N: <behaviour sentence>`; the sign-off `Stage N: signed off by ...`; `make land` merges as `Merge Stage
N: <summary> (GAME_SPEC x.y.z)`. When make prints `!! main's verification failed`, fix it on a branch and land the fix.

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
