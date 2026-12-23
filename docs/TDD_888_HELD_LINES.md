# Stage 888: short cases for the lines only long cases ran

Gate, 2026-12-23: no run of main's full verification had finished for 17.7 h. The work itself is about 11 runner-hours
a run. Main's sanitizers run a cover of the cases (Stages 398, 870; `impact.cover_select`): the case with the most new
lines and branches a second first, then the dearest dropped where every item it runs another chosen case runs too. So
a long case stays only for the items no other case runs.

## Findings

Tonight's cover map (`impact.yml` run 51196294195 at a53d4e500, 3,312 entries) against run 51138188137's ASan costs
(`costs/build-asan.txt`, 2,011 entries, 102,232 s summed). Case numbering was the same in both commits for these files.
For the 24 dearest entries, the items no other mapped entry runs:

- **None.** About 17,000 s will be left out by the new map alone, now that script tests are mapped: `column.2`,
  `experiments.61`, `solution.7`, `recorder.1.0`, `verify.9`, and every `verify_golden`/`verify_keys` in the list.
- **A handful.** Seven long cases are held by 32 items, 14,597 s:

| Case | ASan s | Only it reaches | Short case here |
|---|---|---|---|
| ghost.1 | 3,580 | `ui_compose.cpp` a closed powder stream's tail from a lip; `optics_scene.cpp` flocs not drawn yet | yes |
| walls.5 | 2,616 | `sim.cpp` an equilibrium's affinity probed at exactly 0 | no |
| cabinet_tabs.13 | 2,046 | `ui_readout.cpp` a controller's readout while it senses nothing | yes |
| controller.4 | 2,007 | `lab_controls.cpp` no trial while what it senses is poured; "cannot hold ... full on" | yes |
| resting_lab.6 | 1,616 | `ui_controls.cpp` glassware resting sunk in a mouth; `optics_trace.cpp` a slab's rays | no |
| knobs_rates.9 | 1,460 | `lab_knobs.cpp` a split vessel's sides held; `lab_circuit.cpp` the knob off | yes |
| verify.10 | 1,272 | `verify.cpp` an experiment's own `take_at_of` | yes |

- **Never mapped.** `carry_record` (2,116 s) and `carry_record_over` (3,117 s) never end under coverage, so they run
  every time their binary changes. Left for later.

## What

`native/tests/game/test_held_lines.cpp`, five cases. Each reaches its long case's items in seconds and checks what they
do (Gate's ask), not only that they run:

- the controller: no trial while either pour runs, its gains kept; held full on short of 150 C, it says "cannot hold"
  and "full on";
- the split beaker: its two sides kept with rejoining off, one again once on;
- the salt poured from the jar's lip (`data/plays/ghost.json` up to "poured"): the renderer's frames over a 16 px
  square of the bath within 8 of the area truth (at most 2 pixels apart);
- a controller fresh from the cabinet: its readout says "holds nothing yet: sense an item, then edit it";
- the `kc` experiment: with its own list empty no point is taken though the run's list names a place; with its own
  list naming it, one point is taken.

Not done: `walls.5`'s item needs an affinity of exactly zero, and `resting_lab.6`'s slab rays come only from its area
truth over a grown coat (a short case with the coat grown and 40 pixels traced did not reach them). Both stay in the
cover.

What leaves the six-hourly runs: ghost.1, cabinet_tabs.13, controller.4, knobs_rates.9 and verify.10, about
10,400 s (≈2.9 runner-hours) a run, beside the map's own 17,000 s. Under the sanitizers they then run only in the
backstop runs (daily, and Sundays' uncached run): the new cases reach the same lines, but not the long states those
cases build up. Every release gate still runs them. Nothing is dropped or loosened, and no line is left uncovered.

## Checks

On a local coverage tree (`-DCHEM_COVERAGE=ON`), the five cases alone, the records `llvm-cov export -format=lcov` gives
for each long case's items: every one taken (`lab_controls.cpp` 157 branches 1,2 and 2,4, 159, 160, 451;
`lab_knobs.cpp` 568 0,0, 569; `lab_circuit.cpp` 137 1,2; `ui_readout.cpp` the controller rows' unwatched sides;
`verify.cpp` `own_take` found; `ui_compose.cpp` the tail's sides; `optics_scene.cpp` 318 0,1). The five pass. The
next cover map shows each long case with no item of its own.

## Phases

| Phase | What | State |
|---|---|---|
| 1 | The findings | done |
| 2 | Five short cases, their coverage checked locally | done |
| 3 | Sign-off (the inbox), land PRIORITY=1 | |
| 4 | The next map: the five long cases hold no item of their own | |
