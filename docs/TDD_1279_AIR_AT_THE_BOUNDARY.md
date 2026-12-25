# TDD 1279: an outlet's air cell after a command's transfers

Flow found it on puzzle 10 (Stage 1253's `data/puzzles/wrong_kept.json`): attach the funnel to the flask, stir the oil, tip the
salt and then the iodine from the first jar into the oil, wait 600 s. In the wait's first step `Lab::Impl::aired` makes the
funnel's air cell (`funnel~aloft`, GAME_SPEC §11 The air between) and the world refuses it: "the topology changes at a step
boundary only" (`lab_pouring.cpp`), then "no such cell" twice as its drains are joined to nothing. A release build reports it and
goes on; a debug build aborts. Not without the attach, nor with the attach and the wait alone.

Why: a command's transfers (here the two tips) are already the next step's, in its ledger (`World::mid_step()`), so the step
that follows a command is under way from its start. A vessel whose first leaving falls in that step has no boundary to make
its cell at. With the wait alone the ledger is empty when the step begins, and the cell is made.

The rule (GAME_SPEC §4.3, the world's topology changes at a step's boundary only): a vessel with something under it and no air
cell yet lets nothing leave in a step already under way. A stream's volume is owed (`Air::owed_m3`) and leaves with the next
step's; a drop keeps growing; a powder waits in its vessel. The next step, begun with an empty ledger, makes the cell and
joins its drains. Nothing else changes: a vessel that has its cell, or a step begun at a boundary, is as before.

| Check | Where |
|---|---|
| The puzzle's bench, Flow's five commands: nothing reported | `test_aloft_boundary.cpp` (`an outlet's air cell after a command's transfers ...`), an error sink counting reports |
| The pours, funnels, filters, drips and burettes as they were | `lab_tests -tc='*pour*,*funnel*,*filter*,*drip*,*burette*'`, 179 of 180 on the runners (the one a fixture's, made by ctest first) |

Records: none moves (`make records` on the runners: every golden record and session the same, no share pending). No experiment reached the refused step.
