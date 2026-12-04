# TDD 189: The long runs yield to the people on the machine (Stage 189)

The redesign's T-DEV-5 (`docs/roadmap/REDESIGN.md`), the first of six stages (189-194) that end with every gate but
the GPU's on GitHub Actions. **No behaviour changes**: no game code, no digest moves.

## The request

The user, 2026-12-04: "the development cycle got slow again ... Why is the dev cycle so slow right now? How could we
make it faster? What can we do to depend less on host machine time?" Then the plan (approved the same day): relief on
the machine first, then the gates on GitHub Actions (stages 190-194).

## What the time was (2026-12-04, measured)

- The machine: a load of 42 to 48 on 12 cores (an M3 Pro: 6 performance, 6 efficiency) all evening; memory free,
  no swap. CPU alone is short.
- The gates held: a commit gate's median 49 s (54 s on 11-30, after Stages 118-131), a pre-land 40 to 130 s.
- The inner loop did not: the sessions' builds took 6.8 hours of their foreground time that day (1.0 to 3.2 on the
  four days before), the slowest tenth over 200 s and several cut at the tool's 600 s limit; 2.8 hours waiting on
  background runs. A whole `make check` took 35 to 60 minutes where it is about 10 on a quiet machine (the kernel's
  and the liquids' sessions).
- Main's verification ran 9 of the 24 hours, 4 to 5 cores at a time: 14 lands, each a full sanitizer run of about 50
  minutes (1,200 to 1,400 of about 1,560 entries again: the lab's refactor touches headers every entry reaches), its
  critical path the longest entries (`column.2`, `controller.4`, `alum_lab.3` and `.4`: 13 to 33 minutes each under
  the sanitizers). Niced 10, it still held performance cores: on macOS `nice` is a priority, not a place.
- The sessions' own long runs (pictures 12 processes at once, surveys, uncached checks) beside it; and the GPU's
  timings (`make pass-cost`, `make screenshots`) unreadable above a load of about 30, the renderer's session waiting up
  to 30 minutes for a quieter machine.

## The scheduler's classes, measured

A loop counting for 3 s (`python3`), at a load of 24, one after another:

| class | count |
|---|---|
| default | 9.7 M (10.7 M, 32.5 M in two other runs: the load moved) |
| `nice -n 10` | 11.0 M |
| `taskpolicy -c utility` | 1.55 M |
| `taskpolicy -b` (background) | 0.30 M |

`nice` changed nothing measurable; the utility class yields about five sixths of a core to the default class; the
background class confines a process to the efficiency cores and throttles its disk: a thirtieth, under that load.
`verify_main.py`'s own history has the warning: on 2026-11-30, at nice 15 on a third of the cores, a verification ran
9 of 2,384 entries in two hours. So background is too strong for the verifier (it would never end in a working day);
utility yields to every build and run a person waits on and takes every core, the performance ones too, when the
machine is quiet.

## The design

- `tools/qos.sh CLASS COMMAND...`: `utility`, `background` or `none`; on macOS through `taskpolicy` (`-c utility`,
  `-b`), inherited by everything the command starts; elsewhere, or without `taskpolicy`, as it is.
- In the utility class: the sanitizers' gate (`gates.sh`, `GATE_ASAN_QOS`, of `make gates` and of main's
  verification), `make impact-map`, `tools/converge_survey.py` (`CHEM_SURVEY_QOS`). Not what measures CPU time: the
  `pace_*` entries and `tools/pace_survey.py` (`data/pace.json`'s floors are the performance cores' seconds; the
  kernel's session, 2026-12-04); the sanitizers' tree builds no `pace_*` entry (`native/CMakeLists.txt`, `NOT
  CHEM_SANITIZE`).
- Main's verification (`tools/verify_main.py`):
  - starts `VERIFY_QUIET_S` (1800, 600 before) after the last merge, once the load is under `VERIFY_LOAD_MAX` (the
    machine's cores) or `VERIFY_LOAD_WAIT_S` (two hours) have passed waiting for it (`decide`'s `load`; `status` says
    what it waits for);
  - under the sanitizers leaves the entries over `VERIFY_ASAN_MOST_S` (600) seconds there to the week's uncached run,
    which runs every entry (`ASAN_OWN_MOST_S`, the limit `make gates` has at 20): at main's tip, 8 of 1,565
    (`GATE_DRY_RUN=1`);
  - a time limit of 6 hours (`VERIFY_TIME_LIMIT_S`, 4 before): yielding, it may take longer under a day's load.
- `docs/WORKFLOW.md`: the classes; `~/Library/Caches/chem-game-v2/wip/<topic>/` for evidence that must outlive a
  reboot (a restart cleared a day's survey outputs under `/private/tmp`, the kernel's session); and the queue's text
  made the code's again (it still said every level queued, and the verifier ran at nice 15 without a ticket).

## Tried in the plan and dropped

- **`JOBS` and `CTEST_JOBS` at half the cores, `ninja -l`**: a limit only the polite obey slows them alone. A build at
  `-l 12` under a load of 40 starts one compile at a time while another session's twelve run; halving every session's
  jobs halves a cold build on a quiet machine. The class does what the cap meant: the long runs give way, a person's
  build takes what is free. The sessions were asked (2026-12-04) to build one target at a time and to start their own
  long runs in the utility class with a few processes.
- **The sanitizers' build after `make core` at a merge gate, not beside it**: in the utility class it yields to the
  core build already, and starting it late lengthens a full gate by the core build.
- **Background for the verifier**: a thirtieth of a core under the day's load (above).

## Tests

- `verify_main.py --self-test` (ctest `verify_main_rule`): a busy machine waits, up to `LOAD_WAIT` past the quiet; a
  quiet one verifies at once; a verification never noted verifies whatever the load.
- `tools/qos.sh`: each class runs its command and returns its status; an unknown class is refused (status 2).

## Phases

| Phase | What | State |
|---|---|---|
| 1 | `tools/qos.sh`; the sanitizers' gate, the impact map, the convergence survey in the utility class | done |
| 2 | The verifier: waits for a quiet machine, its longest sanitizer entries weekly, 6 hours | done |
| 3 | `docs/WORKFLOW.md`, `CLAUDE.md`'s quiet, the roadmap's T-DEV-5..10 | done |
| 4 | After the land: the verifier's next run in the utility class, the interactive build beside it | to watch |

## Open

- The verifier runs the code of main as it was when its daemon started a verification: this stage's waiting and
  class take effect at the first verification after it lands (the daemon runs its own file again when a land changed
  it, Stage 126).
- Whether a day's load lets a yielding verification end within 6 hours is measured at its first runs (its status
  gives its wall). If it does not, the verification moves to CI sooner (Stage 193).
