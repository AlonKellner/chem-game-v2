# TDD 194: The CPU studies on CI (Stage 194)

The redesign's T-DEV-10 (`docs/roadmap/REDESIGN.md`), from the approved dev-cycle plan (2026-12-04): the
deterministic CPU studies (the convergence survey's 72 experiments, the truth's pictures, the recolour frames) on
GitHub's runners instead of this machine, their files into `wip/`.

**No behaviour of the game changes**: a tool alone.

## What Stage 210 already gave

Stage 210 (`tools/remote.py`, `remote.yml`, `make remote`) runs any command on the runners, once or for each item,
its files back in `~/Library/Caches/chem-game-v2/wip/remote/<run>/`. Since then the sessions have run their studies
that way (`chem_tool verify` at guide scales on Linux, golden records and sessions on macOS, `chem_tool study`), so
the truth's pictures and the recolour frames (`chem_tool study frames`, `chem_tool capture`) need nothing more:
`make remote CMD='native/build-core/chem_tool study frames > $OUT/frames.txt'`.

What was left: the convergence survey (`tools/converge_survey.py`), the longest study (45 to 60 minutes a run here
under load, two or three runs a stage), as one command whose result is the survey's own table, and whether Linux's
survey answers as the Mac's does.

## The design

- **`converge_survey.py --remote linux|macos [ID ...]`**: the experiments in groups of about the same wall, the
  longest first (by a survey kept: `--costs`, the last `--out` by default; an unmeasured one the median), one group a
  shard (8 on Linux, 3 on macOS: `remote.py`'s most), each group run on the runner by the survey itself with the
  runner's cores (`--jobs 4` on Linux, 3 on macOS); the shards' `rows.json` merged into `--out` and shown as the
  table. The machine waits at no cost of its own. Its own run's ref is read from `remote.py`'s output, so two surveys
  of one worktree (Linux and macOS) run side by side.
- **`--show`** takes several files or directories (every `rows.json` under one) as one survey.
- **`--compare A B`**: two surveys experiment by experiment, each scale's steps and the worst reading beyond the
  spread, where they differ, and how many are alike in every step and reading.
- **`remote.py`**: an item's directory past 100 characters is named by its start and a hash (`out_name`): a group of
  27 experiments as one item went past the file system's 255 characters and its shard died before it ran.
- **An experiment named that is not surveyed is refused** (exit 2): zsh's unquoted `$ids` passed 27 names as one
  word, which matched none, and the survey ran every experiment.

Not done (the plan's other parts):
- **A nightly `pace_survey.py` against a runner's record** (`data/pace.ci.json`): pace's floors are this Mac's
  performance cores' seconds (Stage 132); a runner's CPU time is another machine's, shared and noisier. Stage 210
  keeps pace's runs on this machine (`LOCAL=only`); a runner's floors would be a second set to keep, to no use yet.
- **`survey.yml`, `tools/ci.py survey`**: `remote.yml` is that workflow, for any command.

## Measured

| Run | Wall |
|---|---|
| The whole survey (73 experiments, scales 1, 3, 10) on Linux, from the push to the merged table here | 12.9 min (8 shards: the build 1 min, shards 3 to 9 min) |
| The same on macOS | 86 min with 3 shards, about 70 of them queued for a runner (one shard died on the long name); again, every experiment in one shard (`--jobs 3`), 40 min from the push, most of it queued |
| Here (Stage 178's, the day's load, `--jobs 6`) | 45 to 60 min; 111 min of experiments' walls summed |

**Linux against macOS** (`--compare`, the same game's code): of the 73 experiments, 67 alike in every step at every
scale and every reading; 6 a little apart, as Stage 210 found of the lab's readings (glibc's libm against Apple's).
At no experiment and no scale does one say a reading stands more than one resolution beyond its spread where the
other does not. The two macOS runs (3 shards; one) are alike in all 46 experiments both ran: a survey does not depend
on how it is sharded.

| experiment | scale | steps (macOS / Linux) | worst beyond the spread, resolutions (macOS / Linux) |
|---|---|---|---|
| alum | 1 | 10674 / 10410 | 2.39 / 2.39 |
| alum | 3 | 8068 / 7435 | 7.14 / 7.14 |
| alum | 10 | 4165 / 4118 | 18.43 / 17.74 |
| freezing_point | 1 | equal | 2.10 / 2.00 |
| ammine | 1, 3, 10 | equal | 23.71 / 23.70, 28.77 / 28.77, 29.50 / 29.50 |
| combustion | 3, 10 | 25441 / 25434, 22635 / 22629 | 0.10 / 0.10, 0.20 / 0.20 |
| quota | 1 | 1868 / 1870 | 0.47 / 0.36 |
| quota | 3 | equal | 6.21 / 6.18 |
| thermometer | 1 | equal | 2.22 / 3.40 |
| thermometer | 3, 10 | equal | 17.54 / 16.68, 24.05 / 24.79 |

So a Linux survey answers which experiments converge and where as the Mac's does; a number a stage records for the
user (a step count, a reading's distance) is the Mac's, run with `--remote macos` (or here).

## Tests

- `converge_survey_self_test` (`tools/converge_survey.py --self-test`): the groups (the longest first, each to the
  lightest, an unmeasured one the median, never an empty one), the shards' rows merged, two surveys compared (alike,
  and one step apart).
- `remote_self_test`: an item's directory name (short as it is; past 100 characters, its start and a hash).

## Phases

| Phase | What | State |
|---|---|---|
| 1 | `--remote`, `--show` over several, `--compare`; the self-test | done |
| 2 | The survey on Linux and on macOS, compared | done |
| 3 | `out_name` (the long item); unknown names refused | done |
| 4 | Docs | done |

## Open

- **The macOS runners' queue**: a survey there waited about 70 minutes for its three runners (the gates' and the
  other sessions' runs before it). A survey whose numbers must be the Mac's may be quicker here when the machine is
  quiet (`tools/qos.sh utility`), within Stage 210's five minutes only for a few experiments.
