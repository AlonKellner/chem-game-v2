# TDD 308: CI's shape (Stage 308)

The user asked on 2026-12-08 for a stage's whole path, done to landed, to be faster, and to "prioritize reducing CI
resource usage waste and not just merge speed, both are important". The fourth of Stages 305-310: how CI's gates are
cut, queued and cached.

**Bit:** tooling only. Every digest, record and session stays as it was.

## 1. What was found (2026-12-08)

- **A land's full gate on main waited for the land before it's sanitizers.** `main.yml` ran its full gate, then the
  sanitizers' short tier (their build alone some 24 min), under one queue (`concurrency: main`): the next land's full
  gate, what says a stage is done, waited behind it (299+318's 25 min; 305+306's longer). A newer land's run also
  replaces one still waiting: 288's land (7cdfc0302) was never gated on its own, the next land's run covering it.
- **Main saved its compiler caches at every land**, keyed by run: 1.4 GB (release), 1.4 GB (the extension, where
  its inputs changed), 1.9 GB (sanitizers) a land; the probe (`determinism.yml`) and the smoke (`smoke.yml`) saved the
  same trees again, keyed by commit, after each verification. On 2026-12-08 the caches held 8.4 GB of their 10 GB,
  two of each tree, and a branch's 120 KB gate state was evicted within the hour (TDD 305).
- **CI's plan underrated its shards 1.6-3.1 times, unevenly.** The 17:08 train (bea65f85c, 2,307 entries): every one
  of its 8 shards planned at 276 s, run in 429-853 s. The plan takes each entry's quietest recent run on CI, and a
  runner runs three entries at once (`CTEST_JOBS=3`), its plan cutting for four cores.
- **A full gate never took a commit gate's pass**, by the rule a merge run takes only a merge-level pass (Stage 118):
  locally the two levels sample differently, but on CI both sample alike (`LAB_SPARSE=3`) on the same image, so their
  keys are the same. A stage's pushes' gates (and Stage 305's pre-land from its stage's commit gates) paid nothing
  of its land's gate: that train ran 2,307 entries, 19 unchanged.
- **The slowest entries left in a land's gate** (that train, CI's seconds): `lab_tests.alum_lab.4` 442,
  `verify_golden.alum.person` 376, `verify_golden.solubility` 257, the recorder's legs 160-226; Stage 288's
  `verify_keys.*` at most 142 (not the 900 s of their limit).

## 2. The design

- **Two queues on main** (`main.yml`): the full gate's (`main-full`) and the sanitizers' (`main-asan`). A land's full
  gate waits only for the full gate before it; the sanitizers' tier still follows its own full gate.
- **Main's compiler caches saved once in four hours a tree** (`ccache-linux-YYYYMMDD-B`, B the four-hour bucket; the
  extension's and the sanitizers' alike): a save of a key already there does nothing (allowed to fail). The probe and
  the smoke restore only. A branch's run restores the newest by prefix, as before.
- **On CI a full gate takes a commit-level pass** (`GATE_ANY_LEVEL=1`, `gate_cache.passed`): the same key is the same
  run. A stage's pushes pay its land's gate ahead, while the user looks.
- **CI's plan by an entry's median recent seconds** (`GATE_PLAN_COST=median`, `gate_cache.median_costs`), for three
  cores a runner (its `CTEST_JOBS`), as many shards as hold 300 s each (`GATE_SHARD_S`), twelve at most (was eight,
  240 s each by the quietest).
- **Two more entries left to main's gate** (`tools/ci/main_only.txt`): `alum_lab.4` and `verify_golden.alum.person`.
- **Not done: skipping a push's gate where this machine's passed.** With a commit pass now a land's, a push's gate
  is the land's run paid early (the train runs only what it did not), not a second one.

## 3. Tests

- `tools/test_gate_cache.py`: a merge run takes a commit-level pass only with `GATE_ANY_LEVEL`, and never another
  key's; a commit run its own; the median of an entry's recent seconds; the plan by the quietest by default, by the
  median on CI.

## 4. Measured

- Before (the 17:08 train): 8 shards, planned 276 s each, run 429-853 s; the run 34 min. After: the next trains'.

## Open

- **Shards before the lab tests link** (the build job builds everything before any shard starts): not done here.
