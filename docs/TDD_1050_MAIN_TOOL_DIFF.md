# TDD 1050: main_tool's diff no longer crashes pace-parts RECUT once main moved

Tooling only: no behaviour of the lab and no record moves.

## Why (Pack, 2026-12-23)

`make pace-parts RECUT=1` crashed on main (d240a6a80b) with TypeError: out() got an unexpected keyword argument 'check'. Stage 981's main_tool (train.py) called `L.out("diff", ..., check=False)`, but land.out takes no check. It fired whenever main's shared worktree was last built at another tip, which is whenever main had moved. 675's re-cut, which 692, 693, 701, 703 and 712 wait on, needs it. Stage 981's self-test faked L.out itself, so the wrong call passed.

| Phase | What | Test |
|---|---|---|
| 1 | main_tool reads the diff through L.git(..., check=False).stdout. The self-test now fakes git with land.git's own result and leaves out as it is, so a wrong signature fails it. | train self_test_981 |
