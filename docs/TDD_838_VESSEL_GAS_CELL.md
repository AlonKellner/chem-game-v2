# TDD 838: a vessel's gas a cell of its own, its liquid evaporating at its surface (Stage 838)

Found by Stage 804 (separating_funnel's step 14, an SM1 row Stage 591 owned): the first 0.02 mL of cyclohexane at 19.7 C
into the empty flask_b flashed to saturate the whole flask's air in one step, cooled to -1.6 C, froze 0.22 mL (it melts
at 6.5 C) and melted again within 0.1 s: a white bed on the flask's floor for one frame. A vessel's liquid and its gas
were one kernel cell, settled at once (`lab_vessels.cpp`: "its evaporation is limited at its surface, which is not yet
rated", deferred since Stage 111). A real drop on glass at 20 C cools by hundredths of a kelvin; a flask's air takes
minutes to saturate. The inbox (2026-12-22, question 441 A, provisional, brought to the user): a kernel stage, general,
the gas a cell of its own over its liquid, the liquid to it an exchange rated at its surface.

**Status: in progress.**

| Phase | What | Status |
|---|---|---|
| 838.1 | A test that fails today: separating_funnel's first cyclohexane stays near the room's temperature, never freezes | Done (`test_headspace.cpp`: coldest 10.5 C on main) |
| 838.2 | Spec: GAME_SPEC §6 (a vessel's gas), §11 (its surface a face), §18 (HS1); DATA_SOURCES rows | |
| 838.3 | Kernel: every column's top its gas alone (Stage 112's split top for all), its first layer's surface a face rated h_m A | |
| 838.4 | Lab: the first layer built with the vessel; the surface's h and h_m; views, thermometer, bubbles from the layers | |
| 838.5 | The step's guide and the cost (`make pace-parts`) | |
| 838.6 | Records (land first, approve after); 804's row walked | |

## 1. The design (the plan, 2026-12-22)

- Every column's top is its headspace: `stratify`'s close-up starts at 2 and merges at 1 for every column (Stage 112's
  split top), and what lands in the top is shared down to its first layer (`share_out` generalised). A vessel is built
  with its first layer.
- The Column edge from the first layer to the top is a surface face: `deposit` h_m A (Chilton-Colburn from the plate's
  natural convection, `walls::mass_coefficient_in_air`; each vapour's `air_diffusion` in `data/species.json`), its
  conductance h A (Raithby-Hollands over the unstable plate, Kadambi-Drake's stable plate), A the cross-section at the
  level. It relaxes with the glass faces (`deposit_on_walls`), each face's balance at its condensed species' activity.
- The top's settle no longer holds a liquid; a layer boils by its own solve as before.
- Views: a vessel's temperature from its layers; bubbles and the thermometer from the floor's layer.
- Off (a knob): h_m A and h A without end, the one-cell equilibrium as before.

## 2. Tests

| Test | What it holds |
|---|---|
| `test_headspace.cpp` | separating_funnel: flask_b's first cyclohexane above 18 C, no solid |
