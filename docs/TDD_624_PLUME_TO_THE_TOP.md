# Stage 624: a flame's plume under a vessel ends at its top (fix forward of Stage 616)

T-BURN; GAME_SPEC §12.5 "One plume over a heated vessel", "Heat shimmer". Asked of this session by the inbox
(2026-12-20, found by Ray on main's push run 50629739385, shard-linux 9).

| Phase | What | State |
|---|---|---|
| 624.1 | The failure, reproduced and its source found | done |
| 624.2 | The flame's plume to the vessel's top | done |
| 624.3 | Tests, docs, the gate, the sign-off | in progress |

## 1. What failed

`lab_tests.rest.8`, "the air bends no line of sight by the most it may (Stage 550)": in the `shimmer_vessel` play
(a beaker over a Bunsen), the most a line of sight bent was the pass's clamp itself, 3.53 px at 4x and 7.05 px at 8x.
The test asks for under three quarters of it (the clamp is no part of the picture).

It fails on the Mac as on Linux, with the same numbers. Nothing differs between the platforms: the Mac's runs (main's
smoke, a stage's gate on its own tree) had not run this entry since Stage 616's merge. Stage 616's own gate did not
reach it.

## 2. Why

Stage 616 merged a flame's plume into its vessel's: the vessel's plume carries their summed heat from its top, and
the flame's source was left with no plume at all (`plume_w` 0). So the flame's column of hot gas, about two thirds
under the room's density, ended at its drawn box's top, the vessel's floor, within a pixel. Across that edge the
column's gradient is as steep as a pixel allows, and the wall seen through it bent by the most the pass allows. The
largest bend was at (768, 599), the beaker's floor's corner over the flame. With the flame's source's refraction off,
the scene bent 0.28 px at the most; with the vessel's off, still 3.53.

## 3. The change

The flame's source keeps its plume, but only to the vessel's top (`Shape::reach`, half widths, at most the vessel's
height over the flame's half width), where their merged plume begins. Any plume eases out over its last fifth
(`shimmer_column`), so the flame's gas fades as it nears the vessel's top. It stands for the gas passing up the
vessel's sides, and the vessel's plume carries it on from there. Nothing is counted twice above the vessel.

## 4. Tested

- `test_rest.cpp` (Stage 550): the most bend is now 0.61 px at 4x (of 3.53) and 1.33 px at 8x (of 7.05). The beaker's
  play passes, and so does the flame's.
- `test_shimmer_walls.cpp` (Stages 616, 624): the flame's source has a plume (its excess and reach over nought), drawn
  to the beaker's top and no further; the beaker's is still the summed one.

## 5. Records

The lab is as it was: no digest, record or session moves. Only the shimmer of a flame under a warm vessel changes.
