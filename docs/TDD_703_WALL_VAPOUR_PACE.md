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
| 703.3 | The cost; what specific_heat's frame is; its ceiling raised (the user, request 198) | Done (§2) |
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
- The inbox, on the user's behalf (2026-12-22, request 191), chose B: find why first. Found (a probe of each step's
  length, the guide's reason and the cylinder's water, not committed):
  - **The water is dew forming inside the empty measuring cylinder.** While the bath boils, the room's damp rises, and
    the cylinder's water grows from 0.2 micrograms to 0.5 mg over the 10 lab-seconds sampled.
  - **Stage 256's trace rule holds the steps.** A liquid under 1 % of its cell's matter is held to a share of that 1 %.
    The cylinder's cell is mostly its 0.08 g of air, so the dew may change by about 15 micrograms a step. The steps fall
    to 0.07 s at 100x, under 680 as well.
  - **692's faster dew is the more accurate one.** Each build was compared with itself at finer steps, its 10x sample,
    over the same 10 lab-seconds. The dew at the end:

    | Build | 100x | 10x |
    |---|---|---|
    | 680 | 0.471 mg | 0.725 mg |
    | 692 | 0.582 mg | 0.760 mg |

    The finer answers agree within 5 %. 692's 100x is 23 % short of its finer answer, 680's 35 %: 680 under-counted the
    dew at coarse steps.
- **The user, 2026-12-22 (request 198): "as recommended".** Two decisions:
  - specific_heat's pace record is raised to what this stage measures (its dearest frame at 100x 1.62 of before 591),
    by `make pace-work ONLY=specific_heat WHY=...`. Its owed row is gone.
  - A later stage (Wall's, after T-CORE-18, its design asked first) holds a liquid trace in a cell that is mostly gas
    against what a reading resolves, so that micrograms of dew stop holding the whole lab's step.
- What is left in the step (specific_heat, sampled): saturations of wet knots, read in each pass of the heat solve and
  again in `deposit_on_walls` at the solve's means. Each is a different temperature, so none can be reused without
  moving a digest.

## 3. The owed ceilings

`make pace-work` on the 29 experiments owed since 591, with 703's build; specific_heat not among them. All 29 ceilings
were made again and none was refused: each is within a quarter of its ceiling, and none is owed now. `data/pace.json`'s
only owed row was specific_heat's, and it is gone too: its ceiling raised, its reason kept beside it (§2).

## 4. Open

- A liquid trace in a mostly-gas cell held against what a reading resolves (the user, request 198): Wall's, after
  T-CORE-18, its design asked of the inbox first.

## Merged into 692

Stage 692 took the same two economies (a dry knot over its dew point unread; a face's wall read once) while its own pace was asked of the user (inbox q476, 2026-12-23), so on 692 merged this branch's code is 692's, line for line, and its pace records are 692's. What this stage adds is this document and its CHANGELOG entry.
