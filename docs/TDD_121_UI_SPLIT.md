# TDD 121: The screen in units by area (Stage 121)

## The request

Stage 120's follow-up (the user, 2026-11-30: "Approved, land and proceed"): `native/game/src/ui.cpp` split the way
the lab was. It is 9,436 lines; `struct Ui::Impl` alone runs from line 289 to 8,200 with its 383 members' bodies in
the class; it is the file stages touch most (15 of the last 30 stages), so the one most merges meet in. The peers
agreed (2026-11-30): chem-game-v2-44 holds Stage 117's frame block and ports it by hand; stage-89-98 holds Stage 97's
lines, and if 97 lands first, the split is made again on the new main by the same script, with no hand port.

## The design

As Stage 120's (`docs/TDD_120_LAB_SPLIT.md`): one script from clang's syntax tree for both files. `ui_impl.hpp`
(internal) holds the helpers (`inline namespace ui_impl`, their functions `inline`) and `struct Ui::Impl` with every
member's declaration; a member longer than five lines is defined in its area's unit as
`auto Ui::Impl::name(params) quals -> Ret { body }`, its body as it was, one tab less deep; `Ui`'s own functions,
from its constructor to the end (`Ui::open`, `pointer`, the keys, `frame`, the queries), stay in `ui.cpp`. Checked
line by line: every line of the old file is in the new ones but the 224 definitions' first lines (a declaration and a
definition now) and the helpers' 15 (now `inline`). Made on main with Stage 97 (its tubing gesture a unit of its own,
`ui_tubing.cpp`): stage-89-98 landed first, so its lines came with the split and nothing was ported by hand.

| Unit | What |
|---|---|
| `ui.cpp` | Ui: opening, the pointer, keys, the frame, the draw list and every query of the screen |
| `ui_aids.cpp` | search, notes, the calculator, the reference, the planner, the notebook's paint |
| `ui_compose.cpp` | compose (the room as bodies) |
| `ui_controls.cpp` | the cabinet, rectangles, buttons, choosing, circuits' panel, pouring's stop |
| `ui_editor.cpp` | parts, storage, goals, the editor |
| `ui_geometry.cpp` | squares, sizes, viewers, probes, flames, cameras, plungers, frames |
| `ui_input.cpp` | signals' drags, typing, the ring, slides, drawing's primitives |
| `ui_menu.cpp` | the experiments' menu, guidance |
| `ui_notebook.cpp` | the view, the circuit's press, notices, the notebook, pictures |
| `ui_paint.cpp` | painting: parts, circuits, signals, slots, items, the room's overlays, the tutorial, the guide |
| `ui_press.cpp` | drop, press |
| `ui_readout.cpp` | the view's mapping, probes' readings, the readout, the editor's and the panel's paint |
| `ui_reports.cpp` | predictions, reports, records, the debug panel, a step, lessons |
| `ui_tubing.cpp` | the tubing gesture (Stage 97): laying a tube, its menu, its paint |

## A stage from its start to main in about a minute (the user, 2026-11-30)

The time past the writing, measured: a new worktree and its build about 17 s (the shared compile cache), the commit
gate 90 to 170 s for a significant change (every fast-tier entry it changed), the pre-land 10 to 55 s, the land 11 to
14 s. So:
- **The commit gate within the land's budget** (`GATE_TEST_BUDGET_S`, 30 s of the cores the machine's other work
  leaves, the cheapest first; Stage 120's `budget_select`): the rest is the pre-land's and main's verification's.
- **A pre-land with nothing to merge takes the branch's own gate's pass** (`gates.sh` writes the commit of a pass on a
  clean tree to `<git dir>/gate_passed`; `land.py`'s `gated`: that commit, or one the tip changes only in the
  stage's CHANGELOG entry and TDD doc).

## Phases

| Phase | What | Status |
|---|---|---|
| 1 | ui.cpp split by area, on main with Stage 97 | done |
| 2 | the commit gate on the budget; a pre-land takes the branch's gate's pass | done |
| 3 | measured end to end (a load of 59): the commit gate 26 s (175 of 245 entries), the pre-land 0 s, `make play-ready` 3 s | done |

## Sign-off

Signed off by the user, 2026-11-30: "Approved, land and proceed".
