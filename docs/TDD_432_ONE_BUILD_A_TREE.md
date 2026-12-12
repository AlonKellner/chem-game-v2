# TDD 432: one build of a tree at a time (Stage 432)

FPS's report, 2026-12-12: in stage-242's `native/build-core`, `ninja -t deps` held three objects with no dependency at
all (`#deps 0 ... (VALID)`): `ui_tubing`, `ui_tutor_panel`, `ui_side`, their deps' times within a millisecond of each
other. A field added to `OpticsScene` (which `Ui::Impl` holds) did not build them again, and `chem_tool` crashed in
`paint_tubing` on a garbage `laying_points`. Around then that worktree ran a `make gate` and a `make play-ready`.

T-DEV (`docs/roadmap/REDESIGN.md`). No behaviour of the lab changes: every digest, record and session stays as it was.

## 1. What was found

- **Ninja takes no lock of its own**, and `tools/slots.py` only read a build tree for its estimate. Two makes of one
  worktree at once (a gate, and a `play-ready` in the background as the Stage Workflow asks) run two ninjas in the same
  `build-core` (the gate's `make core`, `play-ready`'s `chem_tool`).
- **Reproduced** on this stage's own tree: `ui_impl.hpp` touched, two `ninja -j4 lab_tests` started together, five
  rounds: 7, 13, 23, 26, 27 objects held with no headers. Then `ui_impl.hpp` touched once more: ninja would build none
  of them again; 26 of them include it.
- **The cause:** each ninja records the headers its compiles read (`deps = gcc`: the compiler's depfile, read and
  deleted). With two building the same object, one reads a depfile the other's compile has just begun (empty), or one
  the other deleted, and records the object with nothing.
- A C or C++ object compiled with `-MD` names at least its own source, so an object with no deps is never right.
- None was left in any worktree's tree on 12-12 (FPS's were removed by hand).

## 2. The design (`tools/slots.py`)

- **`tree_lock`.** A run with `--build DIR` holds DIR's lock (`slots/trees/<hash of its real path>.lock`, an flock: a
  run that dies frees it) while it builds. A second build of the tree waits, said once with the holder's name and pid.
- **Taken once the slots are held** (a nested run's at once: its parent holds them). So whoever holds a tree waits
  for nothing more, and no wait goes round: `make gate` holds slots while its nested `make core` waits for the tree,
  and the tree's holder is building, not waiting for slots. Taken before the slots, a `play-ready` holding the tree
  would wait for the gate's slots while the gate's build waited for the tree.
- **Re-entrant through `SLOTS_TREES`:** the trees a run's parents hold; a nested build of one of them does not wait
  for itself.
- **`heal_deps`:** before each build, `ninja -t deps` (under a second for the extension's 1,277 objects); every object
  held with no header is removed, so ninja builds it again and records its headers. Each heal is said and logged in
  `~/Library/Caches/chem-game-v2/stale_deps.jsonl` (the tree, who built, the objects, their deps' times), so a cause
  other than two ninjas would show.

## 3. What was measured

On this stage's tree, spoiled by the five rounds above (27 objects):

| Run | Objects with no headers after it |
|---|---|
| a build through `slots.py run --build` (healed: 27 removed and built again) | 0 |
| two such builds started together after `ui_impl.hpp` touched, three rounds | 0, 0, 0 (the second waited for the first each time) |

## 4. Phases

| Phase | What | State |
|---|---|---|
| 432.1 | Reproduced; `tree_lock`, `SLOTS_TREES`, `heal_deps`, the self-test | built |
| 432.2 | The user's look (2026-12-12: "Approved, land and proceed") | done |

## 5. Tests

- ctest `slots_self_test`: `no_deps` (an object's alone, VALID or STALE; not a generated header's); a tree's lock held
  against another process, free once let go; a nested run with its parent's tree does not wait; `tree_env`.

## 6. Open

- Builds outside `slots.py` (`make debug`'s `native/build-debug`, a hand's `ninja`) take no lock.
- A worktree that has not merged main builds as before; its spoiled objects heal at its first build after it does.
