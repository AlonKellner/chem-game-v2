# TDD 863: records_fan, a runner folder with nothing to write

Tooling only: no behaviour of the lab and no record moves.

## Why (Pack, 2026-12-23 00:40)

`make records` on stage-731 ended in verify-record Error 1, so pace, times and shares were skipped.

12 experiments came back with code1 0 and "ok ... (opened; no tutorial to play)", but no files/ folder: complexes, mercury, iodine, cold_finger, cold_flask, dew, round_flask, layers, sides, prism, tubes and free_lab. remote_records found an experiment's folder only through its files/, so each was said "no files came back from the runners" (code 2), though its run had passed (run 51206023228).

| Phase | What | Test |
|---|---|---|
| 1 | An experiment's folder is found by its files/ or its code1: a run that wrote nothing is judged by its codes, nothing written | records_fan self-test: iodine with code1 0 and no files/ is 0 (2 before) |
