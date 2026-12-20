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
| 616.2 | The spirit burner's floors: its ladders, each fuel's, solved again under a floor (data only; 12 columns, 48 rungs, solved on the runners) | done |
| 616.3 | A flame's plume and its vessel's merged: one plume of their summed heat from the vessel's top (TDD 380's open item) | done |
| 616.4 | Tests, docs, the look, the sign-off | records none moved; signed off by the user after the look (inbox request 23) |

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

- **The solve**: 12 columns (a free rung and its four floors each), 48 rungs, on the runners in 33 min
  (run 50619773799), each column 72 to 89 s on one runner; none missing after.
- **The spirit floors** (`test_flame_floor.cpp`, Stage 616): each fuel's ladder solved at each floor, parameter for
  parameter; a floor past its free flame changes nothing; under it its box's top is the floor and it spreads (ethanol at
  its middle rung, 5.0 mm from its axis free, 11.0 mm at its widest under a floor; propan-2-ol's 5.5 and 16.0); a sweep
  of the gap and of its burning is a smooth change of each channel's light (each step under 2 % and 2.5 % of its most).
- **On the bench** (`test_view.cpp`, Stage 616): an ethanol lamp, its wick up, heating the combustion bench's flask on
  its tripod, burns as it settles at 1.37 of its wick's rate (alone, 1.41) and its flame, 42.5 px tall, only just
  reaches the flask: its box's top the flask's bottom, no floor engaged, no wider. One that burns harder spreads along
  it. That is the lamp's physics, not a fault (the inbox, on the user's behalf, question 21): the floors are kept,
  general and free at the frame, and 616b builds on them. Solved, each fuel's flame spreads under a floor
  (`chem_flamegen`'s preview, FLAMEGEN_PREVIEW: the sign-off's picture).
- **One plume** (`test_shimmer_walls.cpp`, Stage 616): a beaker of water over a Bunsen wide open, after two minutes:
  its flame's plume 549 W, the beaker's outside 11.6 W. Its plume's centreline excess where it begins, over the beaker's
  top, 0.79 of the room's temperature (the beaker's alone 0.038); the flame's source no plume of its own. Its heat read
  back at heights over its top: the two's summed.

A test of Stage 319's changed with it: `test_shimmer.cpp`'s "a flame's shimmer is in no tag a kept beam is held to"
proved its check held something by the flame's plume moving over two seconds; with the beaker warm that plume is the
beaker's (the next source), so it looks for either source moving.

## 4. Found

- A propan-2-ol lamp's burning jumps frame to frame (0.62 to 5.5 of its wick's rate), and its flame is drawn from the
  last step's burning (`Ui::Impl::flame_param`): its flame jumps in size. Stage 587's. The inbox, on the user's behalf
  (question 21): a fix-forward stage right after this one and before 616b, its burning made steady in the lab
  (methanol's measured too), with an SM1 test that fails on today's main; not the drawing smoothed alone.

## 5. Records

None moved: no bench's lab changes, and the merged plume is the picture's alone (neither state nor anything an
instrument reads).
