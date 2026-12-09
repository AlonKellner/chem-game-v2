# TDD 374: main's sanitizers by reach between daily backstops (Stage 374)

The roadmap's T-DEV track; the dev-cycle KPI (Stage 361, `make kpi`): CI's runner-hours. The user, 2026-12-09:
"prioritize reducing CI resource usage waste and not just merge speed, both are important". CI alone: every digest,
record and session as it was.

## 1. What was found

- **Where CI's hours go.** `tools/ci.py usage` covered 2026-12-07 to 12-09: 60 lands, 906 runs, 651 runner-hours.
  `verify-main` was 141.7 of them (142 runner-minutes a land), beside `stage` (169.1), `preland` and the trains
  (159.9), `remote` (95.7) and `main` (70.5).
- **Verify-main's runs.**
  - 17 of its 32 runs ran the sanitizers; the rest only decided. Those 17 took 6.3 to 10.6 runner-hours each:
    | Job | Runner-hours |
    |---|---|
    | the asan shards | 113.5 |
    | the build | 5.7 |
    | macOS smoke | 7.3 |
    | Windows smoke and its Godot job | 8.5 |
    | determinism (Linux, wasm) | 4.8 |
    | Linux smoke | 1.8 |
- **Why the shards cost the same at every run.** Stage 305 kept this run keyed by binary (`impact: false`) as the
  backstop for what a map a day old misses. A land changes the binaries, so after one every entry runs again under the
  sanitizers, whatever the land touched.
  - Main's gate after a land, a pre-land and a train already key by reach (Stage 305).
  - The binary-keyed backstop needs to run once a map's age (`impact.yml`: nightly), not every two hours.

## 2. The design (`.github/workflows/verify-main.yml`)

- **Decide's `backstop` output** is true for:
  - the daily run (`11 1 * * 1-6`, before `impact.yml`'s map at 02:17);
  - Sunday's uncached run;
  - a dispatch with `backstop=true`.
- **The daily run goes only where main moved in the last day.** If main did not move, the day before's backstop (or
  Sunday's) already ran on what main is, so no run is needed. The daily run skips the quiet and "verified already"
  checks: a run by reach on the same commit does not stand in for it.
- **The asan job's key:**
  - `impact: ${{ backstop != 'true' }}`: by reach every two quiet hours;
  - by binary with the backstop, as before.
- **The smokes and the determinism probe run with the backstop alone**: macOS (the user's one macOS run, Stage 263),
  Windows, Linux, and Linux x64 and wasm32.
- **What a run by reach can miss:** an entry whose reach changed after the newest map, where the map still keys it by
  the old reach. The next day's backstop meets it. An entry the map does not know is keyed by binary in any run.
- **Unchanged:** the check's name (`asan (full) / verdict`), the concurrency group, the Sunday uncached run, and
  every reader (`tools/ci.py known`, `tools/verify_main.py`'s banner, `tools/dev_kpi.py`'s RED).

## 3. Phases

| Phase | What | State |
|---|---|---|
| 374.1 | `verify-main.yml`'s `backstop`, the daily cron, the asan job's `impact`, the smokes and the probe with the backstop | built |
| 374.2 | Live: after the land, a run by reach (its plan's runs, its runner-hours against the 6.7 above), and the daily backstop by binary | |
| 374.3 | The user's sign-off ("Approved, land and proceed", 2026-12-09) | done |

## 4. Tests

- The workflow parses (YAML). Its decide is shell. Each case's `go` and `backstop` follow from the schedule:
  - two-hourly: `backstop=false`, quiet and unverified as before;
  - daily: `backstop=true`, if main moved within 86,400 s;
  - Sunday: uncached, so `backstop=true`.
- Live (374.2): the first runs after the land, read with `tools/ci.py cost RUN`.

## 5. Open

- How much the runs by reach save is not yet known. It is measured at 374.2 and goes here.
