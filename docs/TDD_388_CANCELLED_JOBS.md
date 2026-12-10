# TDD 388: a cancelled run's waste is what of it was cancelled (Stage 388)

The roadmap's T-DEV track; the dev-cycle KPI (Stage 361, `make kpi`): its CI part, runner-hours that bought nothing.
This stage changes only the tools. Every digest, record and session is as it was.

## 1. What was found

- **The KPI over the 14 hours to 2026-12-10 08:30** counted 11.6 of main's 29.5 runner-hours as waste. All 11.6 came
  from four of main's gate runs that ended "cancelled" (48432097723, 48432128959, 48435040112, 48444940591).
- **Most of those runs was used.** `main.yml`'s two jobs each sit in a concurrency group (`main-full`, `main-asan`,
  `cancel-in-progress: false`), and such a group keeps one job waiting.
  - A land's gate ran its release gate to the end: built, four shards, Godot, a verdict that passed. Its gate state was
    the next run's start.
  - Meanwhile its sanitizers' job waited behind the previous land's. When a newer land came, that waiting job was
    cancelled, and with it the run's overall conclusion became "cancelled".
- **`classify` counted the run whole.** It judges a run by its conclusion, and `jobs_of` kept no job's conclusion, so
  the KPI counted all of the run's minutes as waste.

## 2. The design

- **`tools/ci.py`'s `jobs_of`** keeps each job's conclusion: (name, minutes, mac, conclusion). A cancelled run kept
  before (three fields) is read again once.
- **`wasted_of(kind, jobs)`** gives the minutes a run of that kind bought nothing with:
  - used or open: none;
  - cancelled: its cancelled jobs' minutes alone, or all of it where a job's conclusion is not known;
  - superseded, or a failed train: all of it.
- **`dev_kpi.py`'s `ci_waste`** takes the runs' jobs, and a cancelled run's minutes that were not cancelled count as
  used. `ci.py usage`'s table counts the same way.

## 3. Phases

| Phase | What | State |
|---|---|---|
| 388.1 | `jobs_of`'s conclusions, `wasted_of`, `ci_waste`, `usage`; tests | built |
| 388.2 | The real window: main's waste 11.6 runner-hours → 4.6 (the jobs cancelled mid-run alone); the KPI, 14 h to 08:50: 3.354 h a stage | done |
| 388.3 | The user's sign-off ("Approved, land and proceed", 2026-12-10) | done |

## 4. Tests

- `tools/dev_kpi.py --self-test` (ctest `dev_kpi_self_test`):
  - a cancelled run of a passed job (3 min) and a cancelled one (2 min) is 2 minutes of waste and 3 used;
  - the KPI follows;
  - a cancelled run kept without its jobs' conclusions is all waste, as before.
- `tools/ci.py --self-test` (ctest `ci_self_test`).
