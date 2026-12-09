# TDD 368: the dev KPI counts the time main is red (Stage 368)

Stage 361's KPI (`docs/TDD_361_DEV_KPI.md`) left out "main red after a land (its verification)". This stage adds it
as a fourth part.

**In short:** tooling only. Every digest, record and session stays as it was.

## 1. What was found

- **Main red costs every session.** Main is verified after each land by two workflows on main:
  - `main` (`.github/workflows/main.yml`): the land's full gate, then the sanitizers' short tier;
  - `verify-main` (`.github/workflows/verify-main.yml`): every entry under the sanitizers once main is quiet, nightly,
    and weekly with the cache off.

  While either is red, every session's `make` prints "!! main's verification failed at SHA ... fix it on a branch and
  land the fix". Someone stops to write a fix stage, and trains let main's known failures past for 24 h only (Stage
  337). None of this was in the KPI.
- **A pass of `verify-main` is not always a verdict.** Its `decide` job runs the rest only when main has been quiet for
  half an hour and its commit is not verified yet. Otherwise the run passes in about ten seconds and has judged nothing.
  - 16 such passes fall in the window.
  - Run 48324521698 (7a837ee94, 14:29) is one of them. It waited for the run before it and then decided "verified
    already (failed)". It is not the pass it looked like: the real verification of 7a837ee94 (run 48303353099) failed
    at 14:42.
  - Counting such passes as verdicts gives 11.8 h red instead of 18.8 h.
- **A failure is sometimes the runner's.** c1125df17's `main` run (48292300360) failed in `setup-linux`, at the apt
  step ("Unable to locate package libc++abi-21-dev"), before any build or test step ran. It is 1 of the 19 failed
  runs in the window and the day before it. Its hours fell where `verify-main` was red anyway, for the code's sake.
- **Main is red as this is written** (12-09 15:37):
  - `verify-main` has been red since b2cfaaaf7's failure (12:54). The run on 7a837ee94 failed too (14:42).
  - `main` has been red since c1125df17's runner failure (14:11). Then 7a837ee94's own run failed on tests (15:34): one
    shard of `main (full)` and all four of `main (asan)`, at the step "run".

## 2. Design

    KPI = (DELAY + CI + LOCAL + RED) / the stages landed in the window      hours; lower is better

**RED:** the hours main was red in the window, by wall time.

- **Each workflow on its own** (`red_spans`):
  - It is red from a failed run's completion until a later run of the same workflow, on any commit, completes passed.
  - At any moment its verdict is the newest-created of its runs completed by then. This is what `make` and
    `tools/ci.py known` read.
  - An older run that finishes after a newer one does not change the verdict.
  - A failure of `main` is closed only by a later pass of `main`, never by one of `verify-main`.
- **The two merged:** overlapping spans are counted once, as wall time. A merged span keeps each workflow's part:
  what opened it (commit, workflow, run's address), the failed runs in it, and what closed it.
- **What judges nothing** (`main_runs`):
  - a cancelled or skipped run (any conclusion other than success, failure, timed_out or startup_failure);
  - a run that is not finished;
  - a run on a branch other than main;
  - a pass in which no job beyond `decide` ran (`judged_of`: `ci.jobs_of`'s minutes, where a skipped job counts 0).
- **Completion** is the run's `updated_at` (the API gives a workflow run no `completed_at`).
- **The window:** spans are clipped to it. Runs are read from a day before it, so a red that opened before the window
  is still seen. Its line says "(before the window)".
- **Infrastructure** (`infra_failure`, `infra_of`): a failed run is the runner's when every job that failed failed in
  a setup step or before any step ran. The verdict job is set aside, since it fails because the others did.
  - Setup steps: GitHub's frame ("Set up job", "Post ...", "Complete job"), checkout, cache restore, artifact download
    and `./.github/actions/setup-*`.
  - Each failed run's jobs are read once and kept in `ci_usage/infra-<id>.json`.
  - A workflow's span is the runner's when all its failures were. A merged span's infrastructure hours are those in
    which no workflow was red for the code's sake.
  - These hours are counted in RED like any other (main was red all the same) and said apart.
- **Offline** (`--offline`): RED is unknown. `red_h` is null, and the KPI sums only the parts it knows. The line says
  so.
- **The record:**
  - `--json` and `--record` carry `red_s`, `red_infra_s` and the spans (the JSON) or their count (the history), and
    `kpi`'s `red_h` and `red_per_stage_h`.
  - `--trend` prints a red column. A record from before this stage says `?` there: unknown, not 0, and its KPI is
    without RED.

## 3. The baseline (2026-12-09 15:37)

Over the 47 hours the logs cover (12-07 16:27 to 12-09 15:37): **2.98 hours wasted per landed stage** (51 landed).

- That is delay 1.51 + CI 0.61 + local 0.50 + **main red 0.37**.
- The same window without RED would be 2.61. Stage 361 measured 2.42 over 44 h; the CI waste of the three hours since
  (31.0 runner-h now, 21.6 then) is most of the difference.

| Part | Hours | A stage |
|---|---|---|
| Delay above the floor | 76.8 | 1.51 |
| CI that bought nothing (of 514.4 runner-h): superseded 12.5, cancelled 10.5, failed trains 7.9 | 31.0 | 0.61 |
| Local: waits for this machine's slots | 25.6 | 0.50 |
| **Main red** (wall time, 3 spans) | **18.8** | **0.37** |
| of it the runner's alone (infrastructure) | 0.0 | |

The spans (local time):

| From | To | Hours | Opened by | Closed by |
|---|---|---|---|---|
| 12-07 16:27 (the window's start; red since 13:22) | 12-08 02:27 | 10.0 | `verify-main` on 285d0e479 ([47820979480](https://github.com/AlonKellner/chem-game-v2/actions/runs/47820979480): `smoke / windows`), 3 failed runs | `verify-main` on 343ca3391 ([47956171033](https://github.com/AlonKellner/chem-game-v2/actions/runs/47956171033)) |
| 12-08 20:04 | 12-09 02:07 | 6.1 | `verify-main` on 1efd910b1 ([48130621444](https://github.com/AlonKellner/chem-game-v2/actions/runs/48130621444): asan shards), 3 failed runs; inside it, `main` on 1efd910b1 ([48122591072](https://github.com/AlonKellner/chem-game-v2/actions/runs/48122591072), 20:27 to 23:27, 4 failed runs) | `verify-main` on 38c51b2fc ([48198665830](https://github.com/AlonKellner/chem-game-v2/actions/runs/48198665830)); `main` on 272e58deb ([48176917726](https://github.com/AlonKellner/chem-game-v2/actions/runs/48176917726)) |
| 12-09 12:54 | still red | 2.7 | `verify-main` on b2cfaaaf7 ([48281702767](https://github.com/AlonKellner/chem-game-v2/actions/runs/48281702767): asan shards, wasm build), 2 failed runs; inside it, `main` on c1125df17 ([48292300360](https://github.com/AlonKellner/chem-game-v2/actions/runs/48292300360), the runner's: apt in `setup-linux`), then 7a837ee94 failed on tests | not yet |

Of the first span, 3.1 h (13:22 to 16:27) lie before the window and are not counted. All 19 failed runs of the
window and the day before it are the code's, except c1125df17's `main` run. Its 1.4 h of red ran while `verify-main`
was already red for the code's sake, so the runner's share is 0.0 h.

## 4. Phases

| Phase | What | State |
|---|---|---|
| 368.1 | `red_spans`, `main_runs`, `infra_failure`; `judged_of`, `infra_of` (GitHub, kept); RED in `kpi`, `said`, `--json`, `--record`, `--trend` | built |
| 368.2 | The baseline measured (§3); no history written | built |
| 368.3 | The user's sign-off ("Approved": 365-368 signed off together, 2026-12-09) | done |

## 5. Tests

ctest `dev_kpi_self_test` (`self_test_368`), on synthetic runs (no `gh`: run with `GITHUB_REPOSITORY=o/r` and without
`gh` on PATH):

- a failure then a pass of the same workflow: one span, from the failure's completion to the pass's;
- a cancelled run after that pass: no verdict, so no new span;
- a failure of `main` that a pass of `verify-main` does not close, closed by the next pass of `main`;
- a `verify-main` failure overlapping it: the two merged into one span of wall time, its parts in order;
- still red at the window's end: the span is open and closed by nothing. A cancelled run, a pass with only `decide`,
  a pass on a branch and a run still going judge nothing;
- an older failure that finishes after a newer pass does not open a span, and a red from before the window is clipped
  at its start;
- infrastructure:
  - a job failed in `setup-linux` with the verdict after it: the runner's;
  - a shard failed at "run": the code's;
  - a job with no step run: the runner's;
  - a verdict alone failed: not the runner's;
- the runner's hours, while another workflow is red for the code's sake: not the runner's;
- the KPI with RED, and RED unknown: null, not 0;
- the trend: an old record without RED says `?`.

Each case was checked to fail on a mutation of the code it holds: cancelled runs taken as verdicts, decide-only passes
taken as verdicts, late older runs taken as the verdict, the verdict job counted, infrastructure hours not subtracted.

## 6. Open

- **What counts as setup** is decided from step names. An unnamed `run:` step (GitHub names it "Run <its first
  line>") counts as the code's, even when it only unpacks (`Run tar -xzf .ci/kit.tgz`, 7b91b015c's `main (full)`
  shard). An upload that fails after the tests counts as the code's too. Both are conservative: the runner's share is
  a lower bound.
- **Completion is `updated_at`.** A run re-run later (a new attempt) moves it. No re-run of main's verifications in
  the window was seen.
- **A red older than a day before the window** is not seen, if no run of its workflow finished in that day. `verify-main`
  runs every two hours and `main` with every land, so this has not happened.
- **What red costs is approximated by its wall time.** The sessions it stopped, the fix stages written and the trains
  held back by a known failure are not measured apart. Some of that is also in DELAY (a train failed on main's known
  failure) and in CI (failed trains).
