# TDD 863: records_fan, a runner folder with nothing to write

Tooling only: no behaviour of the lab and no record moves.

## Why (Pack, 2026-12-23 00:40)

`make records` on stage-731 ended in verify-record Error 1, so pace, times and shares were skipped.

12 experiments came back with code1 0 and "ok ... (opened; no tutorial to play)", but no files/ folder: complexes, mercury, iodine, cold_finger, cold_flask, dew, round_flask, layers, sides, prism, tubes and free_lab. remote_records found an experiment's folder only through its files/, so each was said "no files came back from the runners" (code 2), though its run had passed (run 51206023228).

| Phase | What | Test |
|---|---|---|
| 1 | An experiment's folder is found by its files/ or its code1 | records_fan self-test |
| 2 | (The inbox, request 477: no error unnoticed) a passed run that wrote nothing passes only where nothing was expected: no bench/verify/ID.jsonl here, and its run says "no tutorial to play". One with a record here that wrote none, or one that does not say why, is an error naming it. None of 731's 12 has a record. | self-test: iodine (nothing expected) 0; dew (a record here) 2; mercury (no why) 2 |
