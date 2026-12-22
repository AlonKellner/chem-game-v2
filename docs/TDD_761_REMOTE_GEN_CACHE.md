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
| 1 | `remote.yml` build-linux: `gen-cache` restore before the build and save after a successful one, for the run's tree (core or asan) | `workflow_imports`; the next `remote check --asan` builds past the generators in minutes |
