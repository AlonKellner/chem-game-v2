# TDD 876: an extension with nothing to rebuild is current

Tooling only: no behaviour of the lab and no record moves.

## Why (the Inbox, 2026-12-23)

Main's carry hold "failed" at 720eafcc8, and nothing had been played. `make carry-gpu` built the extension first, but only a
ctest line had changed in `native/CMakeLists.txt` (Stage 849), so ninja had nothing to rebuild and the extension kept its
old time. Stage 627's guard then refused it as older than its sources. Any worktree meets this, a look with `make run` too,
and building again does not help.

| Phase | What | Test |
|---|---|---|
| 1 | `make native` notes when its build starts, and once it has succeeded gives an extension it had nothing to rebuild for that time (`mark_built`). A source changed since the build started is still newer, and still refused | gpu_snapshot_self_test: nothing to rebuild, changed since, linked by the build |
| 2 | A hold that a tool refused to play (`gpu_snapshot: refused`, `!! slots:`) is "not played, a tool's error" in the alarm and in `holds.json`, and the fix asked for is the tool's. Main is not taken as held by it | main_holds_self_test |
