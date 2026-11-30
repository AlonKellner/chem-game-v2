# TDD 120: The lab in units by area, and a land on a budget (Stage 120)

## The request

The user, 2026-11-30, after Stage 119: a land takes under five minutes end to end on the happy path, everything a
land needs included (the pre-land, the land, the gates), preferably under one. The happy path is a stage that
changed something that matters, and changed it correctly: most stages. A land needs enough confidence that nothing
is broken for most cases, not for all of them. The full check ten minutes after a land covers the rest. The lab's
split was agreed with the other sessions: they land or hold their lab work, and port it by hand once the split is on
main.

## What it was

- **Stage 119's land on Stage 116** (both had changed what most entries reach): the pre-land took 316 s under a load
  of 59 (the core build 66 s, ctest 250 s for 787 entries, every one reaching changes of both sides). The first
  pre-land, on a main Stage 96 had just moved, took 509 s (the build 118 s, 796 entries in 390 s under a load of 38).
- **The machine** is shared: other sessions' gates (niced), main's verification (niced, a third of the cores), and
  other projects' jobs at full priority (a `sudoku-variant-lab` run of 11 workers, 2026-11-30). A land at full
  priority shares the cores with them as an equal.
- **`lab.cpp`**: 9,390 lines, 83 to 92 s to compile; clang's time trace: 16 s in the front end, 66 s in the back end,
  spread over hundreds of functions (`Impl::run`, the largest, 3.7 s). `struct Lab::Impl` alone was lines 474 to
  4,712, its 163 members' bodies in the class.

## The design

- **A land on a budget** (`gate_cache.py --budget S`, `budget_select`; `GATE_LAND_BUDGET_S`, 30, set by
  `tools/land.py`): of the entries the merge changed (their keys not passed on either side), the cheapest first by
  their quietest measured cost, as many as fit S seconds of the machine's cores; none whose own cost is over S. What
  is left is named in the gate's output and main's verification runs it with everything else. The cheapest first
  checks the most entries, the most different parts of the game, for the time.
- **The lab's code by area** (`native/game/src/`): `lab_impl.hpp` (internal) holds the helpers (the anonymous
  namespaces made `inline namespace lab_impl`, their functions `inline`: one definition for every unit, the same
  lookup) and `struct Lab::Impl` with every member's declaration (default arguments and comments kept). A member
  longer than five lines is defined in its area's unit as `auto Lab::Impl::name(params) quals -> Ret { body }` (the
  trailing return type is looked up in Impl's scope, as in the class), its body as it was, one tab less deep. The
  rest of the file is cut at top-level boundaries. Made by a script from clang's syntax tree (`-ast-dump=json`; its
  offsets are bytes, the source UTF-8); checked line by line: every line of the old file is in the new ones but the
  133 definitions' first lines (now a declaration and a definition) and the helpers' 28 (now `inline`).

| Unit | What |
|---|---|
| `lab.cpp` | Lab: opening a bench, the small API (advance, stamps, steps and ticks), the view; build_name, levels |
| `lab_items.cpp` | supplies, taking, finding, readings, notes, loggers, goals |
| `lab_controls.cpp` | caps, controllers, trials, signals, links |
| `lab_trash.cpp` | the trash: binning, freezing, retiring, its JSON |
| `lab_pouring.cpp` | amounts, pours, stirring, swirls, landings, surfaces, flames, thermometers |
| `lab_vessels.cpp` | outlets, shapes, baths, heights, walls, facings, contacts, exchanges, drains, columns |
| `lab_step.cpp` | detection, notices, step_once, pressure, shattering, balloons, probes, balances |
| `lab_views.cpp` | spectro, holders, item_view, bubbles, pistons, layers, item, move |
| `lab_commands.cpp` | Lab::Impl::run (every command a bench takes), Lab::command |
| `lab_report.cpp` | Lab::debug, report, last_taken, digest |
| `lab_save.cpp` | Lab::Impl::save, Lab::save, Lab::load |

- **A merge's sessions re-recorded side by side** (`land.py rerecord`): each session is one core's.

## Measured

- The split: the goldens digest for digest (`make sessions-check`, checked; and recorded unchecked, `chem_tool bench
  --record`, byte for byte); the commit gate on the split: 353 entries, 90 s.
- Compile options (quiet, one unit, CPU): debug info is 10 to 28 % of a unit's (`-g` against `-g0`); left as it is.
- **A land end to end on a main that moved** (`LAND_MAIN`: a probe branch from main whose `Simulation` gained a member,
  the shape of Stage 119's change, its own commit gate passed first as a landed stage's has; then this branch's
  pre-land against it, from the merge to the gate's pass):

| Run | Load | Merge, build | ctest | Godot | Wall |
|---|---|---|---|---|---|
| no budget (the fast tier, every entry the merge changed: 354) | 36 | 21 s | 81 s (339 run, 15 over 10 s left) | 3 s | 104 s |
| the budget, 30 s of the machine, counting the cores its other work leaves (30 % at a load of 40) | 40 | 18 s | 32 s (274 run, 80 left to main's verification) | 2 s | about 53 s |

  Of the 1,033 entries of the fast tier, 679 were kept: the core's entries reach the probe's change alone, and passed
  at its gate. A land after the sign-off (one commit to the CHANGELOG) runs what reads it: seconds.

## Phases

| Phase | What | Status |
|---|---|---|
| 1 | lab.cpp split by area, checked (goldens, the commit gate) | done |
| 2 | a land on a budget; the sessions re-recorded side by side | done |
| 3 | a land measured end to end: about 53 s at a load of 40, a core change on main and the lab moved on the branch | done |

## Sign-off

Signed off by the user, 2026-11-30: "Approved, land and proceed".

## Open

- `ui.cpp` (9,431 lines, touched by 15 of the last 30 stages) split the same way, at a moment the user chooses.
