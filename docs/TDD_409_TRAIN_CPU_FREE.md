# TDD 409: a train's gates here hold pace's steps, not this Mac's CPU (Stage 409)

The roadmap's T-DEV track; the dev-cycle KPI (Stage 361): what bought nothing, and the flakes a train notes (Stage
346). This stage changes only the environment of a land train's own gate runs on this Mac. Every digest, record and
session is as it was.

## 1. What was found

- **The flakes.** The train log noted five "flaky" entries on 12-09 and 12-10: `pace_heating_curve` and
  `pace_molar_volume` twice, `pace_galvanic_cell` once. Each passed on its only run in its train's CI run.
- **Where they came from.** CI's runs hold none (`ci.run_failures` on runs 48556870974, 48532931503, 48424638806:
  `flaky: []`). They came from the train's own fast tier on this Mac (`land/train.gate.<tip>.log`: "2 failed: run
  once more (pace_heating_curve, pace_molar_volume)"), which runs beside CI's gate and every session's work.
- **Why they failed.** Their CPU floor, never their steps. For example, train b3f5002dc:
  - "at 100x's cap: the worst sample 43.4 lab s a CPU second (step 5 (Until they are gone)), under 50.4 (a share 0.5
    of the record's 100.8)";
  - `check_pace`'s own second run (Stage 191) was under the floor too;
  - the gate's retry (Stage 346) passed.

  `data/pace.json`'s floors are the quiet M3 Pro's seconds, and a train's tier runs on a busy one.
- **Since Stage 399**, an experiment's pace is held in `verify_golden.ID`, and the short ones (`verify_golden.buffer`,
  `.seed`, `.freezing_point`, ...) are in the fast tier: a CPU miss there would re-run a whole golden record's play.

## 2. The design

- **`tools/train.py`'s `local_env(**kw)`** is the environment of a train's gates here (`fast_tier`, `full_here`): the
  caller's, with `CHEM_PACE_CPU=off`. A CPU miss becomes a note and the steps are held as before, as on CI's runners
  (Stage 191).
- **Untouched:**
  - a branch's `make gate`, `make gates` and `make check`, which still hold the CPU floor (Stage 132);
  - `make times-check` and the speed stages' surveys.

## 3. Tests

- `train.py --self-test` (`self_test_409`):
  - `local_env` sets `CHEM_PACE_CPU=off` over a caller's `on`, and keeps its own keys;
  - `fast_tier` and `full_here` build their environments with it, not from `os.environ` alone.

## 4. Open

- **A branch's `make gate` on a busy Mac.** This stage's own gate, at a load of 11 on 12 cores, failed twice on
  `verify_golden.heating_curve`'s CPU floor alone: 46.0 and 49.1 lab s a CPU second against 50.4; its digests and
  steps were exact.
  - Run alone, back to back, `chem_tool pace` and the folded play (Stage 399) both read 57 to 59, and both pass.
  - It is the gate's six ctest jobs beside the other sessions' work: the same miss as the trains' tier.

  Whether a branch's gate should hold the floor only on a quiet machine (by the load, as `slots` measures it), or run
  the pace entries alone, is the user's choice (Stage 132's floors are theirs).

## 5. Phases

| Phase | What | State |
|---|---|---|
| 409.1 | `local_env` in the train's gates here | done |
| 409.2 | after the land: no CPU-only flake in `land/flaky.jsonl` for a week | after the land |
