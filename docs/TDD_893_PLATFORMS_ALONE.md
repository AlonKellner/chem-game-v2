# TDD 893: Windows and the web built on a schedule of their own

Tooling only: no behaviour of the lab, no limit and no record moves. Asked by Watch (2026-12-23).

On 2026-12-23 main did not build for Windows (`chemsim.cpp`, since Stage 711, landed 12-22) nor for the web (`walls.cpp`,
since Stage 591, landed 12-21), and none had said so. The two are built by `verify-main.yml`'s daily backstop alone. The
backstop of 12-22 01:17 waited behind the sanitizers and was replaced at 01:39 by a newer request that was no backstop:
no run built them that day (they were skipped for that, not for a failed test). And a web build that failed left its run
passed: `determinism.yml`'s jobs continued on error.

| Phase | What | Test |
|---|---|---|
| 1 | `platforms.yml`: `smoke.yml` (Windows, Linux) and `determinism.yml` (Linux, the web) every six hours, on main's newest commit where they have not judged it, in a queue of its own; out of `verify-main.yml`, which keeps macOS (the user, Stage 263) | the workflows' faults (`ci.py --self-test`) |
| 2 | `determinism.yml` fails where a job of it fails | |
| 3 | A failure, or none finished for 14 hours, is in the errors' ledger and main's banner | `errors.py`, `verify_main.py --self-test` |
| 4 | `ci.py backstop-owed`: a run of `verify-main.yml` is the backstop where none that passed or failed began within 30 hours, whoever asked it, so one replaced while it waited is made up by the run that replaced it, or the next | `ci.py --self-test` (`self_test_893`) |

## Cost

The run of 2026-12-23 03:22 (51216756440): Windows 23 minutes, its Godot 14, Linux 6, the web 7 (it failed), Linux's
digests 13: about 65 runner-minutes, four times a day at most instead of once: some 3 runner-hours a day more.
