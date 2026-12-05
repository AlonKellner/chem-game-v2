# TDD 210: No session waits more than five minutes for this machine (Stage 210)

The redesign's T-DEV-12 (`docs/roadmap/REDESIGN.md`). The user, 2026-12-05: "a session which waits more than 5
minutes for local resources should be forbidden in most cases, with hopes of reaching less than 1 minute. The only
exceptions are GPU related tests, and tests which cannot be performed in any way other than local resource usage."
The user's decisions: a remote run pushes the work in progress to the (public) repository; Linux runners by default
for checks, macOS for what writes a record; a local run that would pass five minutes is refused, `LOCAL=only` with a
reason over it; and Linux and macOS the platforms the tests run on by default, a smaller smoke test for each other one
(Windows: Stage 212).

**No behaviour of the game changes**: every digest, record and session as it was; the tools and the workflows alone.

## What was measured

Every chem-game-v2 session's transcript since 2026-12-04 (six sessions, about a day and a half): each foreground
command's time from its call to its result, each background run's from its start to its notice.

| | Runs | Hours |
|---|---|---|
| every command | 4,370 | 66.4 |
| over five minutes | 192 | 51.3 |

The runs over five minutes, by what they needed:

| What | Runs | Hours | Longest | Needs this machine? |
|---|---|---|---|---|
| builds and test runs (`make check AREA=lab`, ctest subsets, a build after an edit) | 69 | 16.8 | 56 min | no |
| a session's waits on its own background runs (mostly the rows here) | 64 | 12.4 | 59 min | mostly not |
| verify and the surveys (`chem_tool verify`, `converge_survey`) | 16 | 9.2 | 97 min | no |
| the renderer's studies (the truth's pictures on the CPU; the GPU's timings) | 11 | 6.4 | 94 min | half |
| the sanitizers | 6 | 2.3 | 68 min | no |
| the GPU (Godot, `screenshots`, `pass-cost`) | 22 | 2.9 | 13 min | yes |
| a profiler (`sample`) | 2 | 0.5 | 21 min | yes |

- **The load made them long, not their work.** A load of 28 to 50 on 12 cores all day; the full release suite is 742 s
  quiet and took 35 to 60 minutes. A peer's lab_tests filter of 3 CPU minutes took 11 to 30 (20 % of a core).
- **Main's verification still ran here**: an 81-minute map of what each entry reaches at `--jobs 12`, beside every
  session's work, though GitHub's runners verify main since Stage 192.
- **The peers' worst waits** (asked 2026-12-05): verify's strict plays over the catalogue and its golden records
  (tens of minutes, serial); an uncached lab check before a pre-land (120 of 1,076 entries in 45 minutes); the
  sanitizers' build (35 minutes) for a few cases, and `chem_tests.column.2` alone 30 minutes under them;
  `converge_survey` over 72 experiments (45 to 60 minutes a run, two or three runs a stage); `make quick` after a
  data change (15 minutes, its pace entries 980 s); screen scenarios in lab_tests filters (11 to 30 minutes).
- **Linux's runners can take the checks**: the determinism probe on Linux x64 passes after every land, its readings
  within their instruments' resolution of the Mac's records (glibc's libm against Apple's); 20 Linux jobs at once
  against 5 macOS ones (the gates').

## The design

- **The machine's slots** (`tools/slots.py`, `docs/WORKFLOW.md` "Local runs and remote runs"). Every build and test
  run of the Makefile takes slots first: `LOCAL_SLOTS`, the cores less two (the screen and the GPU's driver), between
  every worktree and session, each run as many as its `-j` (`JOBS`, `CTEST_JOBS`: half the cores, 12 before). A lock
  file a slot, held by `flock`, so a run that dies frees its slots; a queue of tickets, so runs are admitted in the
  order they asked; a make inside a make takes none again (`SLOTS_HELD`). The machine is not loaded past its cores,
  and a run's length is its own work.
- **Refused past `LOCAL_MOST_S`** (300 s; exit 75, the remote run to start instead said): a test run when its history
  (the median of its last five passes) and its wait for slots (what holds them, and how long each is expected to
  take) say it would pass it, before it starts; any run whose wait for slots passes it, then. A build is never refused
  on its estimate (ninja's dry run from a copy of the manifest, so CMake's glob check does not stop it, with each
  object's last real compile on the machine: the compiler cache's hits make it a guess), only on its wait. `LOCAL=gpu`
  (set by the Makefile's GPU targets: the extension, the pictures) and `LOCAL=only REASON='...'` wait as long as they
  must, logged.
- **Remote runs** (`tools/remote.py`, `.github/workflows/remote.yml`). The worktree as it stands, its commits, edits
  and new files under the source directories (a file over 2 MB, or named like a secret, stays here; 20 MB of new files
  at most), as a commit of its own, HEAD its parent, the request in `.remote/request.json`, pushed to
  `run/<branch>/<sha>`; the branch and the index do not move. The workflow: `plan` (which OSes), a build an OS (from
  main's compiler cache; the entries planned in shards by `gate_cache.py`'s plans, the cache off, or the items dealt
  in turn), the shards on kits of the build, `collect` (every shard's outcome and files into the artifact `remote`,
  `summary.md`; the ref deleted). `tools/remote.py wait` fetches them into
  `~/Library/Caches/chem-game-v2/wip/remote/<run>/` (it costs this machine nothing; a session waits in the
  background).
- **Where**: what writes a record (sessions, verify's golden records, `pace`'s floors), on macOS (a record holds the
  Mac's digests: a peer's caution, 2026-12-05); the entries whose digests are the Mac's (`tools/ci/mac_only.txt`), on
  macOS; every other check, on Linux. A check over both splits: each OS's share a regex of the other's complement.
- **`make quick`** runs here what fits `LOCAL_MOST_S` on its cores, the cheapest first (`gate_cache.py --local`: the
  land's budget's selection), and names the rest in `native/build-core/Testing/local_rest.txt` with its remote run
  (`tools/remote.py check --entries FILE`; `LOCAL_REST=remote` starts it).
- **Main's verification on CI alone.** `tools/verify_main.py`'s loop does not run here unless `VERIFY_LOCAL=1`; a
  daemon started before stops when it next runs its own file again (it does at every land that changes it). `merged`
  notes the merge; the banner every make prints reads `main.yml`'s and `verify-main.yml`'s newest finished runs on
  main (a cancelled one says nothing), cached in `verify/ci_status.json` and refreshed in the background past 120 s
  (offline: nothing). The map of what each entry reaches (`tools/impact.py`, the result cache's keys by reach and the
  sanitizers' cover) is made nightly on macOS runners when main moved (`impact.yml`: the coverage tree built once, the
  entries in four shares by name, `--shard I/N`); `make quick` fetches the newest into this machine's map, an entry
  where it is newer (`tools/impact.py fetch`, at most once an hour, 20 s or not at all).

## Measured after

| What | Push to its files here |
|---|---|
| `make remote CMD='native/build-core/chem_tool study cooling > $OUT/cooling.txt' OS=linux` (an edit's build of chem_tool from main's cache, then the study) | 1.7 min |
| Every release entry on Linux (`tools/remote.py check --os linux --sparse 3`: 1,774 entries, the build, 8 shards of 150 to 655 entries, 270 to 527 s each) | 11.0 min (locally, under the day's load: 35 to 60 min) |

| Every release entry split over both (`tools/remote.py check --sparse 3`): 1,738 on Linux in 8 shards (235 to 499 s each), 36 on macOS (the Mac's and the demo's fixture's, 114 s) | 38.1 min, all passed: the Linux share done in about 10, then 25 queued for a macOS runner |

What failed on Linux, and why (`tools/ci/mac_only.txt` from it):

| Entries | Why |
|---|---|
| `demo_record`, `pressure_session`, `session_record`, `lab_tests.tables.1`, `lab_tests.record.1` | a digest or a record's readings pinned to the Mac's (the drift within resolution the probe reports) |
| `lab_tests.lab.14.*`, `lab_tests.optics.11.*` | not run: they need the demo's fixture, whose setup (`demo_record`) failed there; a Mac entry now takes every entry needing a fixture it sets up (`mac_closure`, from ctest's FIXTURES_SETUP and FIXTURES_REQUIRED on the runner's own tree) |
| `qos` | a bug off macOS: `tools/qos.sh` ran an unknown class as none instead of refusing it; it checks its class on every OS now |

## Tests

- `remote_self_test` (`tools/remote.py --self-test`): what runs where (a check's split, each OS selecting exactly its
  own; an area none of whose entries is the Mac's on Linux alone; a filter of a Mac file on macOS; what writes a record
  on macOS), items dealt to shards, `@experiments`/`@surveyed`/`@sessions`, entries named exactly, a run's ref, what
  stays here (secrets), a run's outcome (a shard with no outcome fails it; a failed entry named), `mac_only.txt` parses.
- `slots_self_test` (`tools/slots.py --self-test`): slots taken, counted and freed, two runs never holding more than
  there are; a build's estimate, the machine's compile times (real compiles only), a run's from its history, the wait
  until enough slots are free; the report.
- `verify_main_rule` (`tools/verify_main.py --self-test`): CI's verdicts read (each workflow's newest finished run, a
  cancelled one passed over; a failure said).
- `impact_keys` (`tools/test_impact.py`): the runners' map taken where newer, a cover where its test file differs.
- The workflow itself, on this branch (a push runs the pushed commit's workflow file): the run above; a check split
  over Linux and macOS.

## Phases

| Phase | What | State |
|---|---|---|
| 1 | The survey (transcripts, the peers' worst waits) | done |
| 2 | Remote runs: `tools/remote.py`, `remote.yml`, `setup-linux`, `make remote-check`/`remote`/`remote-wait` | done; tried |
| 3 | Main's verification on CI alone: the loop retired, the banner from CI, `impact.yml` and `fetch` | done |
| 4 | The machine's slots: `tools/slots.py`, the Makefile's runs through it, `make quick`'s local share, `make local-waits` | done |
| 5 | The Linux run of every entry: which are the Mac's (`mac_only.txt` from what fails there), the fixtures' closure; every entry again, split over both | done: every entry passes split over both |
| 6 | The peers moved to it; a day's `make local-waits` against the rule | after the land |

## Open

- **macOS's runners are the bottleneck.** A check of five entries split over both OSes (two of them the Mac's) took
  43.9 minutes from the push, almost all of it queued for a macOS runner behind the gates' (five macOS jobs at once
  for the account, 2026-12-05); its Linux share was done in two. So `OS=auto` sends to macOS only what must go there;
  the gates' own release entries could move to Linux the same way (their Mac share alone on macOS), which would free
  the macOS runners for what needs them: a stage of its own.

- The sanitizers' tree on Linux has no compiler cache of its own yet (the release tree's, `ccache-linux-`): a remote
  ASan run on Linux builds it cold (about 15 minutes); main's runs could save one.
- A run started without the Makefile (a binary of a build tree, `ctest` itself, a survey's script) takes no slots: the
  rule in CLAUDE.md asks for `make` or `tools/slots.py run`.
