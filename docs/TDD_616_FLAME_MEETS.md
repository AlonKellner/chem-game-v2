# Stage 616: a flame against what it meets, without the solver's change (T-BURN-11)

R-BURN-1, R-LIQ-12. GAME_SPEC §12.5 "Under a floor", "Heat shimmer". The user, 2026-12-20 (through the inbox: "proceed
with your recommendations"); its scope the inbox's, on the user's behalf (question 18, option A).

T-BURN-11 (docs/roadmap/BURNERS.md) has five parts. Three need new geometry in the flame's solver (a wall narrower than
its domain, a warm wall's thinner quench layer, a gauze's mesh), and any change to `flame_solve.cpp` re-keys every
rung: some 23 h of solving on the runners, every flame's picture made again. Those three are Stage 616b, one solver
change, asked of the inbox with its measured cost before it starts. This stage is the two that need none.

| Phase | What | State |
|---|---|---|
| 616.1 | The scope (inbox question 18: A) | done |
| 616.2 | The spirit burner's floors: its ladders, each fuel's, solved again under a floor (data only; 12 columns, 48 rungs, solved on the runners) | |
| 616.3 | A flame's plume and its vessel's merged: one plume of their summed heat from the vessel's top (TDD 380's open item) | |
| 616.4 | Tests, docs, the look, the sign-off | |

## 1. The spirit burner under a floor

Stage 320 gave the Bunsen's ladder floors (a cold wall across its top at 0.85, 0.65, 0.45 and 0.25 of its free box's
height) and left the spirit burner without: its flame, 1 to 3 cm then, was short of a tripod's gauze. Since Stage 587
its wick is raised and lowered and its fuels are three; with its wick up its flame reaches what stands over it. Its
three fuels' ladders (`spirit`, `spirit_methanol`, `spirit_isopropanol` in data/flame.json "field") take the Bunsen's
floors: the solver's floor takes any stream, `flame_field::at(kind, param, gap)` reads any kind's floors, and
`chem_flamegen` (keyed by its solver's sources and the values `data_of` reads, neither changed) keeps every rung it
had. The 48 new rungs were solved on the runners (`make flame-fields`).

## 2. One plume

Until now a flame under a vessel and the vessel's outside were two sources of shimmer, added: the flame's plume rising
from the vessel's floor as wide as it (Stage 319), the vessel's from its top with its outside's convective heat (Stage
380). The flame's gas does not rise through the vessel: it passes up its sides and leaves over its top, where it and
the vessel's own warm air are one plume. So where a flame stands under a vessel that is a source of its own and
warmer than the room, the vessel's plume carries their summed heat from its top, as wide as it (`plume::zeta_for_radius`
of the sum), and the flame's source keeps its field's hot gas to the vessel's floor with no plume of its own
(`ui_compose.cpp`: each flame's heat and the item over it gathered, each vessel's outside by its body, merged once
both are composed). Where the vessel is no source (no glass of its own, carried, tilted) or no warmer than the room
(its plume sinks), the flame's plume rises on its own as before. Its heat is the two's: read back from the plume at
heights over the beaker's top (`plume::check_heat`), the same.

## 3. Results

(to come)

## 4. Records

(to come)
