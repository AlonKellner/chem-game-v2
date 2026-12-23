# TDD 830: water holds the air's oxygen

Oxygen dissolves in water by Henry's law, as carbon dioxide does (Stage 64). The first half of rusting: iron oxidised by it is the
next stage's.

| Phase | What | State |
|---|---|---|
| 1 | O2(aq): its row, its exchange, its diffusion, their sources | done |
| 2 | The gate: Benson and Krause, 0 to 40 °C | done |
| 3 | Reach and cost | demo measured; the experiments' records to do |

## 1. What it is

- `data/species.json` `oxygen_aq`; `data/reactions.json` `oxygen_dissolution` O2(g) -> O2(aq), a fast equilibrium with no constant of
  its own; `data/solutions.json` its diffusion coefficient. Sources: `docs/DATA_SOURCES.md`, "Dissolved oxygen (Stage 830)".
- The rows are OBIGT's as they stand. They give Benson and Krause's dissolved oxygen within 0.5 % from 0 to 40 °C; nothing was fitted.
- Left out (`dissolved_oxygen`, GAME_SPEC §20): salt's lowering of it, nitrogen, the hours still water takes to fill.

## 2. Reach

Every vessel with water under air now holds some 8 to 9 mg/L of it, so the state's digest moves wherever there is both.

- The demo session, before against after: 1,576 readings shared, none moved beyond its instrument's resolution; the new ones are the
  dissolved oxygen's own, at most 2.2 mg. Its waits end a little later (13,900 to 13,907 s simulated in all).
- Cost, one timing each on a busy machine: 575 to 598 µs a step.
- The other experiments: @@REC@@

## 3. Next

Iron oxidised at the lesser of oxygen's transport to it and the surface rate NISTIR 90-4266 measured in still aerated NaCl
solution at 23 °C (7.6 to 10 µA/cm², Fig. 15; inbox request 430). The report says that in solution the rate is not under oxygen's
diffusion control. It finds no speeding by salt from 0.0035 to 3.5 % NaCl.
