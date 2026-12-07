# TDD 260: the simulation's rates read over the step that made them

Stage 233 found that a rate read from the last step's flows was divided by `Simulation::step_seconds()`, the length
the simulation is set to now. The lab sets its speed's length back after each step its guide takes (`guided_step`),
so that is not the length of the step that made the flows. Stage 233 gave the flows their own seconds
(`StepFlows::seconds`, `Simulation::flows_seconds()`) and fixed the readings (the bubbles, a cell's report's flows).
The two reads that act on the simulation were left Open; the user decided (2026-12-06) they are fixed in a later stage:
this one.

## 1. What changes

| Where | What it reads | Before | Now |
|---|---|---|---|
| `lab_spirit.cpp` `released_w` (in `set_spirits`, at a step's start) | the last step's burning, W, for its light's conductance | over the step being taken | over the step that burned |
| `lab_vessels.cpp` the mouth's buoyant exchange (`walls::exchange_left`) | the last step's net outflow through the mouth, m³/s | over the length set (1/60 s at 1x, whatever the guide took) | over the step that flowed |
| `lab_report.cpp` a reaction's `rate_mol_s` (the cell's report, `Lab::debug`) | the last step's extent, mol/s | over the length set | over the step that reacted (a reading) |

Every other `step_seconds()` in the lab is read inside a step for that step's own length (a pour's rate to drain
what stands over its brim, a swirl's decay, a lagging thermometer): right as it is.

## 2. What was found

- **The spirit burner's light**: set at a step's start from the step before's burning. Read over the step being taken,
  a short step after a long one radiated the long one's burning times their ratio. Steps of 1/60 and 1/120 s in turn:
  a step's light over its share (0.22) of the burning before it, 0.506 to 2.07 before, 1.007 to 1.035 now
  (`test_spirit.cpp`). A lit burner's steps are 1/60 s at most (Stage 124's `hand_longest`), so in play the two lengths
  differ only where a step ends a span early (an event, a wait's end) or the speed is changed.
- **Steps of different lengths in turn move the spirit burner itself**: a short step after a long one burns many times
  faster (1/60 and 1/600 s in turn: 1.3e-5 to 5e-4 mol/s, the zone falling from 900 to 550 °C), its burning released at
  the step's start (Stage 124). Not this stage's (its steps are held to 1/60 s); noted under Open.
- **The mouth's exchange**: the demo's flask just after its burner is turned off cools and draws the room's air in. A
  one-second step, its inflow read over 1/60 s, flooded the exchange of the step after it: +1.2e-5 g/s against
  −1.31e-3 a step later; now −1.314e-3 and −1.312e-3 (`test_step_rates.cpp`). The guide's steps in a `wait` are long
  when little changes, so it is in the long waits of cooling that it acted.
- In the demo the old reading moved nothing an instrument shows: the flask at command 8's end, 30.0 °C, its gas the
  same to six digits either way; the digests move by the conductances it set (a change over a thousandth is written).

## 3. What was measured

| Check | Result |
|---|---|
| `test_spirit.cpp` (steps of 1/60 and 1/120 s in turn) | 1.007 to 1.035 of its share; before 0.506 to 2.07 |
| `test_step_rates.cpp` (the demo's flask, a second's step then two of 1/60 s) | −1.3137e-3 and −1.3117e-3 g/s; before +1.16e-5 and −1.31e-3 |
| The demo's session (`bench/sessions/demo.jsonl`) | re-recorded: 645 readings moved, the most by 0.0006 of its resolution; the pressure session as it was |
| Golden records, on macOS (`chem_tool verify --check`) | 50 the same digest for digest; 20 within resolution (the most: thermometer 0.118 of one); **hydrate** and **alum** beyond (below) |
| hydrate: the dish over the flame, steps 7-8 | 511.780 °C recorded, 511.357 °C now (4.2 resolutions) |
| alum: the dish over the flame, steps 26-27 | 501.413 °C recorded, 500.271 °C now (11.4 resolutions) |
| The same two with the mouth's exchange as main's | the same, digest for digest: the move is the exchange's alone |
| On Linux's runners (before Stage 257) | quota and ammine beyond as well; within on macOS, where records are written: the platform's, not this stage's |

**Why the dishes are cooler.** An open dish over a flame trades its hot air with the room at its mouth. The strict
run's guided steps are long while nothing is done, and the exchange read a step's flows over the next step's
length: wrong by the ratio of the two wherever they differ (the demo's flask: +1.16e-5 g/s for −1.31e-3, above). Read
over the step that made them, a hot dish's air is exchanged at its true rate throughout, and it ends 0.4 to 1.1 °C
cooler at 500 °C. The user
approved the two re-recorded (2026-12-06); every record was made again on this Mac (`make verify-record APPROVED=1`,
the user's rule of the day: no records on CI).

**On main after Stage 257** (the lab off libm, landed first): every record made again on this Mac on the merge. 20
records moved within resolution, and the demo's and the pressure session's. **Alum** moved beyond: its dish over the
flame, steps 26-27, 500.271 °C to 506.510 °C (62 resolutions); the report's "alum heated" truth 1.0135 to 0.9625 g;
its bath's ice 31.44 to 31.61 g. 257 moved only the maths' last bits; alum's heating amplifies them to percents (as
on Linux before 257). The user approved its re-record (2026-12-07).

## Open

- A spirit burner's burning depends on its steps' lengths when they change from one step to the next (above): its
  burning is released at a step's start; held by its 1/60 s limit, not modelled across a change of length.

## What was done

| Phase | Work | State |
|-------|------|-------|
| 260.1 | The two reads and the report's rate over `flows_seconds()`; the tests, each failing on the old reads | done |
| 260.2 | Digests, sessions and golden records judged by their readings; re-recorded with the user's approval | done (hydrate, alum approved 2026-12-06) |
| 260.3 | Docs; the commit gate; the pre-land; the user's sign-off; the land (records re-made on main after 257; alum approved 2026-12-07) | done |
