# Stage 708: the land holds main's GPU carry record

**Stage:** 708 (2026-12-22; the inbox, question 186, item 1). Tooling only: no behaviour of the lab and no record moves.

## 1. Why

`make carry-gpu` (Stage 578; Stage 649: under the full ray limits) plays `data/plays/carried.json` in the game, reads
each frame back from the GPU and holds how torn a moved body is shown to `bench/carry/carried_gpu.json`. No gate runs
it: GitHub's runners have no GPU, and main's verification runs only `carry_record`, the CPU's measure. A change to how a
carried body is shown on the GPU could land unseen (the inbox's notes of 2026-12-21: `carried_gpu.json` failed on main,
found by hand).

## 2. What changes

`make land` runs `make carry-gpu` where the branch changes what can move that picture, as it runs the pace hold (Stage
676): the pass's shader, its host (`native/hosts/godot/`, `engines/godot/`), the C API's source, the screen's composing
(`optics*`, `ui_compose*`, `ui_impl.hpp`, `tear*`) and the carry's own files (`data/plays/carried*`, `bench/carry/`,
`tools/carry_record.py`): the files Stages 557, 578, 583, 612 and 649 changed. It runs under the GPU's slot, with no
window shown and no focus taken. A tree that held is not run again: its key is the movers' files at the tip. Where it
fails, nothing is queued: mend the carry, or, where the change is meant, a new record is the user's to approve through
the inbox. `LAND_CARRY=0`: not held, said.

## 3. Main today

`make carry-gpu` on main at 30519926e with Stage 699 (2026-12-22): the record holds ("ok: 7 marks, torn 4.76 % of what a
move changed in the mean"). O50 fails in 33 frames (39.4 % of 33 pixels lagging), which the record keeps as standing.

## Checks

- `land.py self-test` (`self_test_708`): what moves the carry and what does not; no Mac or no mover, nothing run; a
  failure queues nothing; a tree that held is not run again, and another tree is.

## Phases

| Phase | Status |
|---|---|
| The hold at the land | done |
