# TDD 703: the walls' vapour step made cheaper (Stage 703, pace part 3)

Stage 680 won back most of the pace Stage 591 cost, in parts. This is the third part, the dew's empty knots
(`docs/TDD_680_WALL_PROFILE_PACE.md`), after Stage 692 put the walls' vapour into the heat solve and made a step dearer
(`docs/TDD_692_WALL_VAPOUR_HEAT.md` §7). The inbox's terms (2026-12-21, request 155):
- no digest moves;
- the 30 experiments owed since 591 have their ceilings made again;
- specific_heat's owed row stays until this stage has looked at it, and if the stage cannot win it back, the figures go
  to the inbox.

**Status: built.**

| Phase | What | Status |
|---|---|---|
| 703.1 | A dry knot above its gas's dew point is passed without its saturation read (kernel) | Done (§1) |
| 703.2 | A face visited once, not once for each of its knots (kernel) | Done (§1) |
| 703.3 | The cost, and what specific_heat's owed frame is | Done (§2) |
| 703.4 | The 29 owed ceilings made again (`make pace-work`); specific_heat's kept owed | Done (§3) |

## 1. What changed

Every change is exact. The branch's gate holds every digest, record and session as it was.

- **Dry knots over the dew point** (`Simulation::weigh_vapour`). A knot gives nothing and takes nothing if two things hold:
  - nothing lies on it to give back;
  - its wall holds its gas at more than the gas holds.
  The amount a wall holds its gas at rises with the wall's temperature. Its slope is held L / (R T^2), with L the heat
  of evaporation, positive for every condensed phase in the table; 692's heat solve takes the same slope. So the coldest
  dry knot of a gas's faces is read first. If it holds more than the gas has, by more than one part in 10^9 against
  rounding, every warmer dry knot does too, and is passed without its saturation read. Its `k` stays nought, so nothing
  read from it was ever used (every use of `held` and `stable` is behind `k > 0`). Wet knots are read as before.
- **A face once** (`Simulation::list_faces`). A face read along its height is one entry for each of its 32 knots. Two
  steps ran once per entry, and now run once per face:
  - the walls' contents read for the gas's vapours;
  - each wall's wet face chosen.
  A face seen again never changed either result (its vapours are made unique; it never wins over itself).
  `weigh_vapour` looks up the wet face only for a face read as one.

## 2. The cost, and specific_heat's frame

Instructions (Stage 676's count) as a share of the same before Stage 591; the dearest of the four counts (the whole play,
its dearest frame, both at 100x):

| Experiment | 680 | 692 | 703 |
|---|---|---|---|
| specific_heat | 1.42 | 1.78 | 1.62 |
| gravimetric | | 1.17 | 0.99 |
| activity_series | | 1.35 | 1.05 |

- **specific_heat's dearest frame at 100x: the cost of a step is back to 680's.** The rest is the number of steps.

  | Build | Steps in the frame | Instructions a step |
  |---|---|---|
  | Before 591 | 31 | 7.1 M |
  | 680 | 37 | 7.6 M |
  | 692 | 45 | 8.6 M |
  | 703 | 45 | 7.8 M |

  The guide cuts those steps for the measuring cylinder's water changing by more than its share in a step: 44 times
  under 692, 36 under 680. Under 692 that water changes faster per step. That is 692's physics, which this stage cannot
  change without moving digests.
- The inbox, on the user's behalf (2026-12-22, request 191), chose B: specific_heat stays owed. A short stage after this
  one finds out why the cylinder's water changes faster under 692. If the change is right, the slower pace goes to the
  user with that evidence. If it is wrong, it is fixed and the readings that move are listed.
- What is left in the step (specific_heat, sampled): saturations of wet knots, read in each pass of the heat solve and
  again in `deposit_on_walls` at the solve's means. Each is a different temperature, so none can be reused without
  moving a digest.

## 3. The owed ceilings

`make pace-work` on the 29 experiments owed since 591, with 703's build; specific_heat not among them. All 29 ceilings
were made again and none was refused: each is within a quarter of its ceiling, and none is owed now. `data/pace.json`'s
only owed row is specific_heat's ("since Stage 591; Wall owes the fix").

## 4. Open

- Why the measuring cylinder's water changes faster per step under 692 (specific_heat's owed frame): the next stage.
