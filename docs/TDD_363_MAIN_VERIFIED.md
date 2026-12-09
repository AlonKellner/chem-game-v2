# TDD 363: main's verification of b2cfaaaf7 passed again (Stage 363)

Main's full verification at b2cfaaaf7 (2026-12-09, run 48281702767, after Stages 312, 346 and 265) failed in two jobs:

- the web's determinism build;
- the full sanitizer tree, where one entry of each of its ten shards timed out, and UBSan reported a cast out of range
  in alum's tests.

Stage 363 fixes all three. Their stages' sessions (FPS for 312, Dev for 346, Liquid for 265) agreed to the fix being
made here.

**Bit:** tooling, plus two casts that change nothing on this Mac. Every digest, record and session is as it was.

| Phase | What | Status |
|---|---|---|
| 363.1 | The three causes, each from the run's logs and the last passing run's | Done |
| 363.2 | The fixes, and a test of the limits' costs | Done |
| 363.3 | The user's sign-off; main's next verification | Signed off (2026-12-09) |

## 1. The causes

- **The sanitizers' time limits (Stage 346).**
  - What happened:
    - `tools/ci/gate_env.sh` turns each entry's own time limit on for both trees.
    - `gate_cache.limit_of` caps a limit at 900 s.
    - Under the full sanitizers, the long entries run far past that. In the last run that passed (48229226945),
      `lab_tests.alum_lab.4` took 3788 s, `verify_golden.alum.person` 2168 s, and `lab_tests.bent.15` 1869 s.
    - So each was cut at 900 s. These were eleven entries in all, one or two a shard.
  - A second fault, raised by Dev:
    - A limit is ten times an entry's cost.
    - Where an entry is neither measured nor seeded (`tools/ci/costs_seed.json` has no `verify_golden.*` for the
      sanitizers), the plan guessed its cost as the median of its binary's entries.
    - For `sh -c chem_tool verify ...` that binary is `sh`, mostly lints of seconds. Ten times their median would
      still cut a run of half an hour.
- **The web's build (Stage 312).**
  - `optics_scene.cpp`'s bucket hash multiplied a `size_t` by a 64-bit constant and returned the product as a
    `size_t`.
  - On the web, `size_t` is 32 bits, and the build refuses the narrowing (`-Wshorten-64-to-32`, an error).
  - FPS checked the rest of 312 and found no other narrowing.
- **A cast out of range (UBSan, `core/src/sim.cpp:524`).**
  - The transport limit of a surface reaction finds the carried species' concentration at equilibrium by Newton's
    steps. Each probe puts the carried species at an amount and its fellows by their share of the change.
  - The carried species is held under 9.0e18 quanta, but a fellow of a larger coefficient was not. In alum's runs
    one reached 9.5e18 to 1.3e19, past int64's range, and was cast to it.
  - arm64 (this Mac, where every record is made) converts such a value to int64's largest. On x86 the cast is
    undefined.
  - Liquid checked that Stage 265 changes none of alum's steps, so the probe could be reached before it. The run
    before had not printed it.

## 2. The fixes

- **Limits:**
  - `gate_env.sh` sets the sanitizers' tree's most to its job's two hours (`GATE_LIMIT_MAX_S=7200`). The release
    tree keeps 900 s.
  - Ten times an entry's own cost still stops one that hangs.
  - `plan_costs(..., known_only=True)` gives a limit only the measured and seeded costs. A guessed entry gets the
    most. The plan still balances its shards by the guess.
  - Test: `tools/test_gate_cache.py`. A guessed entry is planned at its binary's median, and left out of the limit's
    costs.
- **Web:** the hash's 64-bit part is cast to `size_t` as a whole. It is only a bucket's hash; equality reads the
  key's own fields.
- **Cast:** a fellow at or past 9.2e18 is held at int64's largest, as arm64 converts it. This Mac's results are the
  same bit for bit, so no record moves; x86's are now defined, and the same.

## Open

- Main's next full verification must show the sanitizer tree green, and the web's build.
