# TDD 830: water holds the air's oxygen

Oxygen dissolves in water by Henry's law, as carbon dioxide does (Stage 64). The first half of rusting: iron oxidised by it is the
next stage's.

| Phase | What | State |
|---|---|---|
| 1 | O2(aq): its row, its exchange, its diffusion, their sources | done |
| 2 | The gate: Benson and Krause, 0 to 40 °C | done |
| 3 | Reach and cost | done; `alum`'s pace record waits on the user |

## 1. What it is

- `data/species.json` `oxygen_aq`; `data/reactions.json` `oxygen_dissolution` O2(g) -> O2(aq), a fast equilibrium with no constant of
  its own; `data/solutions.json` its diffusion coefficient. Sources: `docs/DATA_SOURCES.md`, "Dissolved oxygen (Stage 830)".
- The rows are OBIGT's as they stand. They give Benson and Krause's dissolved oxygen within 0.5 % from 0 to 40 °C; nothing was fitted.
- Water that a bench sets out has stood in air: it begins with the oxygen the room's air gives it at its temperature, by the same two
  rows (inbox question 545). An item that says `boiled_out` begins with none; `salts_ph`, whose note says freshly boiled water, says so.
- Left out (`dissolved_oxygen`, GAME_SPEC §20): salt's lowering of it, nitrogen, the hours still water takes to fill.

## 2. Reach

Every vessel with water under air now holds some 8 to 9 mg/L of it, so the state's digest moves wherever there is both.

- The demo session, before against after: 1,576 readings shared, none moved beyond its instrument's resolution; the new ones are the
  dissolved oxygen's own, at most 2.2 mg. Its waits end a little later (13,900 to 13,907 s simulated in all).
- Cost, one timing each on a busy machine: 575 to 598 µs a step.
- The step's length: a dissolved gas may change by 1 % a step, a limit set by carbon dioxide's ions in a conductivity (Stage 256). On
  oxygen, which nothing else reads, it cost short plays 13 to 30 % more steps. A dissolved gas that no other reaction names is now held by its gas
  where that is beside it, and by the usual share elsewhere; `standard`, `boiling_point`, `separate` and `yield` take their old steps again. Once
  a reaction takes dissolved oxygen (rusting), the limit is back by itself.
- `alum`, whole: 19,876 to 19,978 steps, its work 3.7 % more (4 % at 100x).
- The other experiments (records made on GitHub's runners after the step's rule): 96, 100,793 readings shared, 80 experiments with
  none beyond its instrument's resolution. The other sixteen, each by its furthest reading; why each one moves was not traced:

| Experiment | Beyond | Furthest at | Before → after | Times its resolution |
|---|---|---|---|---|
| `siphon` | 4 | step 5: Until the tubing's end, high water l g | 39.7701 → 39.6295 | 14.1 |
| `dumas` | 10 | step 12: Out of the bath, bath uS/cm | 1.23988 → 1.15905 | 13.0 |
| `syringes` | 18 | step 5: Push one, water_a uS/cm | 0.0523625 → 0.0550997 | 9.9 |
| `separate` | 4 | step 9: The powder into the dish, flask water l g | 40.6937 → 40.6097 | 8.4 |
| `triiodide` | 2 | step 23: Shut it, beaker_b water l g | 48.5577 → 48.595 | 3.7 |
| `sedimentation_velocity` | 10 | step 5: Across the cell, cell_b uS/cm | 0.297422 → 0.302565 | 3.4 |
| `ethanol_rises` | 18 | step 9: Its index, tube_a uS/cm | 0.224291 → 0.228062 | 3.3 |
| `alum` | 2 | step 19: Dry on the suction, bath water l g | 429.985 → 430.013 | 2.8 |
| `thermometer` | 2 | step 2: Into the ice water, cold uS/cm | 0.371146 → 0.374074 | 1.6 |
| `charles` | 2 | step 2: Into the ice water, cold uS/cm | 0.371146 → 0.374074 | 1.6 |
| `freezing_point` | 6 | step 14: Frozen, bath water l g | 102.428 → 102.443 | 1.5 |
| `ksp` | 2 | step 25: Shut it, and read it, flask_b pH | 5.1611 → 5.14865 | 1.2 |
| `copper_cycle` | 3 | step 14: The copper into the dish, funnel celsius | 59.8051 → 59.6813 | 1.2 |
| `quota` | 5 | step 16: Hand them in, funnel celsius | 35.6714 → 35.5511 | 1.2 |
| `batch_settling` | 8 | step 2: Stir all three, thin uS/cm | 0.415475 → 0.417907 | 1.2 |
| `isopycnic` | 2 | step 3: The gradient makes itself, tube_b kPa | 101.721 → 101.829 | 1.1 |

- `syringes` runs one command more: its step 2, "It hardly moved", is now noticed.
- The session `pressure`: its bottle 104.589 to 104.463 °C (1.26 of the thermometer's resolution), 3,261 to 3,085 steps.

## 3. Next

Iron oxidised at the lesser of oxygen's transport to it and the surface rate NISTIR 90-4266 measured in still aerated NaCl
solution at 23 °C (7.6 to 10 µA/cm², Fig. 15; inbox request 430). The report says that in solution the rate is not under oxygen's
diffusion control. It finds no speeding by salt from 0.0035 to 3.5 % NaCl.
