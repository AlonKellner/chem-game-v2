# TDD 532: a substance's other phases (Stage 532)

T-GEN-2 (`docs/roadmap/GENERAL_LAWS.md` §3.2, §3.3); R-GEN-1. **In progress: this is the scope, not yet the result.**

## 1. Why

Today a phase is there only if somebody listed it. Cyclohexane in an ice bath stays liquid below its freezing point of
6.5 °C, dodecane stays liquid in an ice and salt bath, ice never sublimes, and a liquid that a pack adds with no vapour never
evaporates.

## 2. What there is

| Substance | Solid | Liquid | Vapour | Missing within a bench's reach (some −20 °C to a burner's) |
|---|---|---|---|---|
| water | yes | yes | yes | ice to steam, directly |
| cyclohexane | | yes | yes | the solid, under 6.5 °C |
| dodecane | | yes | yes | the solid, under −9.6 °C |
| ethanol, acetone, mercury | | yes | yes | none: they freeze at −114, −95 and −39 °C |
| iodine | yes | | yes | the liquid, over 114 °C |
| lead, zinc, magnesium, aluminium | yes | | | the liquid, over 327, 420, 650 and 660 °C |

## 3. Pressure

A phase change is a reaction between two species, so pressure is in it already: a vapour's activity is its partial
pressure, and a condensed species' potential grows by its volume times the pressure over the room's (`potential_over`).
Every pair this stage makes boils, melts and sublimes by the pressure it stands at, with no rule of its own.

- Boiling by pressure is held by `test_pressure.cpp`, `test_give.cpp`, `test_room.cpp` and `test_head.cpp`. Melting was not:
  `test_ice.cpp` now holds ice to Clapeyron's slope, 0.0075 K colder an atmosphere, to 50 atmospheres. It passed as the
  kernel stood.
- **Not covered: a real gas.** Every gas is ideal, so there is no critical point. Glassware bursts at 1 to 3 bar, where that
  is sound. Liquid carbon dioxide (some 60 bar at room temperature) needs an equation of state of its own:
  T-GEN-13, put on the roadmap by the user (2026-12-16).

## 4. The scope

**This stage:**
- **Phase pairs as a family:** a substance's phases in the table give its reactions (vaporization, freezing, sublimation)
  where none is listed. A listed one overrides it.
- **A phase the table lacks,** made as the table is made: measured values first, else an estimate that says its method and
  error.
- **Two more estimated quantities,** each read at its source and scored on the measured rows: the entropy of vaporization
  (Trouton, Hildebrand and Everett) and of fusion (Walden).
- **Solids for the five liquids**, from measured melting points and heats of fusion. Cyclohexane and dodecane are the two
  that a bench can freeze.
- **Ice gives its vapour** to dry air, as iodine's crystals do.
- **The first crystal's rate counts the liquid's own mass.** It takes every liquid's molar mass for water's today.

**Not this stage:** molten iodine and molten metals. A table holds eight liquids (`MAX_LIQUIDS`) and has six. They want
T-FND-6, which sizes that in play. Molten salts are ions with no solvent, another model.

## 5. Tests

| Test | Holds |
|---|---|
| `ice: pressed, it melts colder` | a melting point by its pressure, Clapeyron's |

## 6. Phases

| Phase | What | State |
|---|---|---|
| 532.1 | What there is; pressure held for melting | Done |
| 532.2 | The measured values and the two estimators, read at their sources and scored | |
| 532.3 | The family and the phases made with the table | |
| 532.4 | The five solids, ice's vapour; their look, their texts | |
| 532.5 | The table of readings that move; the golden records; the gate | |
| 532.6 | The user's look and sign-off | |
