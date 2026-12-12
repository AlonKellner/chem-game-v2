# TDD 414: the local gates run a failed entry once more, as CI's and the train's do (Stage 414)

The roadmap's T-DEV track; TDD 409's Open, the user's choice (2026-12-12: the recommendation taken). This stage
changes only how this Mac's `make gate` and `make gates` run the release tree's entries. Every digest, record and
session is as it was.

## 1. What was found

- **The miss.** Stage 409's commit gate, at a load of 11 on 12 cores, failed twice on `verify_golden.heating_curve`
  alone: pace's CPU floor at 100x's cap, 46.0 and 49.1 lab s a CPU second against 50.4 (a share 0.5 of the record's
  100.8). Its digests and steps were exact.
- **Its cause: the gate's own parallel jobs.** Back to back at the same machine load (10.8), alone, `chem_tool pace`
  and the play Stage 399 folded both read 57 to 59: they pass.
- **Every other gate already retries.** CI's release tree (gate.yml, `GATE_RETRY=1` from `tools/ci/gate_env.sh`) and
  the train's gates here (`tools/train.py`, since Stage 346) run a failed entry once more. The local `make gate` was
  the one that did not.

## 2. The design

- **`gates.sh`'s release ctest** runs with `GATE_RETRY="${GATE_RETRY:-1}"` (Stage 346's mechanism, `gate_cache.py`):
  - the failed entries are run once more, 20 at most (`GATE_RETRY_MOST`), together and so nearly alone;
  - one that passes then is said (`!! flaky: NAME failed, then passed`, now in the gate's summary lines too), does
    not fail the gate, and its pass is not cached;
  - more than 20 failed is a breakage, and none is run again.
- **A real slowdown still fails:** alone it misses its floor too, and `check_pace`'s own second run (Stage 191) is
  alone as well.
- **`GATE_RETRY=0`:** no retry. The sanitizers' tree (`make asan-gate`) never retries: a memory error that shows now
  and then is a bug (Stage 346).

## 3. Tests

- `tools/test_gate_cache.py` (ctest `gate_cache_fingerprint`):
  - Stage 346's retry cases, as before;
  - `gates.sh`'s release ctest is given `GATE_RETRY` by default, and its sanitizer gate is not.

  The check fails with the default taken out.
- **This stage's own commit gate** ran through the new `gates.sh`.

## 4. Phases

| Phase | What | State |
|---|---|---|
| 414.1 | the retry in `gates.sh`; its check | done |
| 414.2 | after the land: no commit gate failed on a CPU floor alone, and the flakes said | after the land |
