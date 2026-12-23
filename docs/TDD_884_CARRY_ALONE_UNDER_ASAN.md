# Stage 884: carry_record runs alone under ASan

`carry_record` (Stage 578, GAME_SPEC §18 O50) timed out on main's ASan runs. Run alone on GitHub's runners under ASan
(run 51158599773) it passed, so the time-out came from other entries' load beside it, not from the test. The Inbox
(2026-12-23) approved running it alone under ASan: this loosens nothing. Lifting its time limit would be a loosened test
limit and needs the user's own word, so the limit is not lifted.

Tooling only: no behaviour of the lab and no record moves.

## What

- `native/CMakeLists.txt`: in a sanitized tree (`CHEM_SANITIZE`), `carry_record` is `RUN_SERIAL`. The release tree is
  unchanged.
- The gate cache runs its entries in one `ctest -j` call (`tools/gate_cache.py`), so ctest holds the others back while
  it runs.

## Checks

- An ASan tree configured as `make asan-build` does it lists `carry_record` with `RUN_SERIAL` and `PROCESSORS`;
  `carry_record_over` and the self-test are unchanged.
- The proof is main's next ASan run: `carry_record` passes there, within its limit.

## Phases

| Phase | What | State |
|---|---|---|
| 1 | `RUN_SERIAL` under sanitizers | done |
| 2 | Sign-off (the inbox), land PRIORITY=1 | |
| 3 | Main's next ASan run: `carry_record` passes | |
