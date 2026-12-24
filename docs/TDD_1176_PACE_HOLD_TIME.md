# TDD 1176: check_pace imports time: main's pace hold played again

Stage 1159 timed each experiment its hold plays (`played`, for the next hold's slots) with `time.time()`, but
`tools/check_pace.py` never imported `time`. From 1159's land (main a023798f0) every pace hold raised NameError in its
first experiment, so main had none. 1159's self-test tested `slots_for` and the kept times, but never called `played`
itself, which needs a `chem_tool`.

| Phase | What | Test |
|---|---|---|
| 1 | `import time`; `self_test_1176` calls `played` on a stand-in tool (a shell script printing a pace line), side by side (its seconds kept) and alone (none kept). Without the import it raises the same NameError. | `check_pace --self-test` |

Tooling only: no behaviour of the lab and no record moves.
