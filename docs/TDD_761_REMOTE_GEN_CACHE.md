# TDD 761: a remote run's build restores the generators' outputs

Tooling only: no behaviour of the lab and no record moves.

## Why (Dev's finding, relayed by the inbox, 2026-12-22)

`remote check --asan` run 51063197151:
- No `ccache-asan-linux` cache was found for its run ref. Its objects came from the shared object artifacts (Stage 543).
- After the glassware generator (12:59 to 13:04), ninja printed nothing for 85 minutes. Its next generator ran under the
  sanitizers, and the job was cancelled at 90 minutes.

The gate restores the generators' outputs before it builds (`gen-cache`, Stage 365) and saves those it added. `remote.yml`
did neither. Sep's ASan runs for 697 and 704, and every kernel stage's ASan before it lands (Torch's 721, 744), wait on
such builds.

| Phase | What | Test |
|---|---|---|
| 1 | `remote.yml` build-linux: `gen-cache` restore before the build and save after a successful one, for the run's tree (core or asan) | `workflow_imports` |
| 2 | `chem_unsanitized`: `chem_glassgen` and `chem_flamegen` are built without the sanitizers in a sanitizers' tree. Their outputs are kept by their inputs, the same bits anywhere (Stage 257). The lab's code they compile is sanitized where the tests run it. That run took the store's 300 rungs (none of its own), so chem_flamegen solved its missing rungs under ASan. Glassware alone took 5 min there | an ASan tree configured: neither generator compiles or links with `-fsanitize`, `chem_lab` and `chem_tests` do |
| 3 | `setup-linux`: the store's flame rungs are pulled always, not only with the compiler cache. Dev's remote command (run 51050875267) built on a shard with none, and chem_flamegen still ran after 3 hours | `workflow_imports`; an ASan `remote check` on this branch builds past the generators in minutes |
| 4 | `flame_fields.STORE_KEEP` 300 → 1500 (`FLAME_STORE_KEEP`). One solver version is 184 rungs: main's tree lacked 78 of its columns in the store at 16:00, the plume stages' versions having pushed them out. Dev's four remote builds (run 51092704048), release among them, solved for 40 min after a pull of the store's 300. Main's missing columns were solved and shared at once (`make flame-fields` on main) | `flame_fields --self-test`; `chem_flamegen --missing` on main's tree with the store pulled: none |
