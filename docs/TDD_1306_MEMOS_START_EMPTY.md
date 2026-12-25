# TDD 1306: a copied simulation's memos start empty

A fix of Stage 1041's, at priority 1. Watch found it in main's sanitizers at 7d224e6a8 (run 51692177322, shard 7): `heap-use-after-free` at `strata.cpp:919` in `Simulation::placed`, in lab_tests.rest.2 and text_panels.4. The Inbox held user-play builds until it landed.

## The cause

Stage 1041 added memos to the simulation, each made again from the world wherever it is missing:
- `placed_memo_`, `shapes_`, `densities_`;
- `tables_`, `factors_`, `ideals_`.

`placed_memo_` keeps addresses into `columns_` (`PlacedMemo::col`, `Placed::column`), and `shapes_` keeps functions that may be bound to the simulation.

`Lab::Impl::copied()` copies the simulation member by member, so a copy's memos pointed into the original. Their revisions agreed, so the copy trusted them.

A refused command rolls the lab back to its copy (`lab_commands.cpp`: `impl_ = std::move(before->impl_)`) and frees the original. The next frame's view then read freed memory, or, while the original lived, another lab's column. A player meets this in ordinary play.

## The mend

`chem::Memo<T>` (sim.hpp): a holder whose copy starts empty and whose move keeps it, since what it points into moves with it. Each of the six memos is held in it. A copy makes its own from its own world, with the same bits, as the memos promise.

Other things checked:
- **1041's lab-side changes** keep no address but the glassware table's, which is static.
- **The Galerkin's shared `WeakForm`** is a pure function of its key, so a copy sharing it reads the same numbers.
- **The audit** (the Inbox's ask): every member of Simulation, World and Lab::Impl that holds a pointer, a function or a view into its own object. None lets a copy read its original. One was latent: `Lab::Impl::after_step`, a function bound to the original's command, which `copied()` left set. Today it is overwritten before its only call (`cmd_pour`), and it is now cleared in a copy as `journal` and `cost_clock` are. The shared `models` (insert-only, under a mutex) and `Supply::made` (read under `viewing`) are safe.

## Test

"spun solution: a command refused mid-spin rolls the lab back to its copy..." (test_spun_solution.cpp). Two labs spin alike for six hours, each viewed. One is refused a command and rolled back. Both go on alike, view for view, at once and an hour on.

Under the sanitizers it, rest.2's case and text_panels.4's case pass (the runners' ASan build).

No behaviour changes and no record moves.
