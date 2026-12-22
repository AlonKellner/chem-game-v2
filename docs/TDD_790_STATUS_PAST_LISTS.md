# TDD 790: land-status reads past a state file that is not a branch's

Tooling only: no behaviour of the lab and no record moves.

`make land-status` crashed with `AttributeError: 'list' object has no attribute 'get'` from 17:15 on 2026-12-22. That
was when the conductor first wrote `timeouts.json` (Stage 632, a list) beside the branches' states, and `show_queue`
read every `*.json` there as a branch's state.

| Phase | What | Test |
|---|---|---|
| 1 | `show_queue` passes over a state that is not a dict | `tools/train.py queue` on the live cache: it lists the day's outcomes again |
