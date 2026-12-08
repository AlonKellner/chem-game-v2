# Stage 320: a flame meets a floor

T-LIQ-11, R-LIQ-12 (the user, 2026-12-08: "a flame spreading under a vessel's floor"). GAME_SPEC §12.5.

## 0. What was there

- A flame was drawn at its free height whatever stood over it. A beaker on a gauze over a Bunsen showed the flame's
  mantle passing behind the gauze and on up behind the beaker (`data/plays/floor.json`, wide open).
- The gauze stands 5.5 cm over a Bunsen's top (the vessel's foot 34 + 94 px over its footprint's floor, at the bench's
  5.875 px/cm). A Bunsen's free flame is 2.8 to 5.6 cm to its stoichiometric tip and 4 to 8.4 cm to its box's top
  (Stage 313's rungs), so from about half open on it meets the gauze. A crucible's floor is lower (its bottom a third of
  its height under the pipeclay triangle).
- **Found on the way: every bar was drawn at the bench's 1x places while zoomed** (since Stage 290). `at_view` chose
  whether a body follows the view by its rectangle's middle, and a bar's rectangle is none (its ends are its place).
  The tripod's legs, the retort stand's rod and clamp, and a probe's ring, handle and cable stayed where they were
  at 1x.

## 1. The design

### Solved ahead against a floor (`flame_field::solve`, `chem_flamegen`)

- The solver's domain ends at the floor: a wall across its top at the gap.
  - Its speeds: none through the wall; no slip along it.
  - Its pressure: no flux through the wall, so the transform up the domain is a cosine transform of the second kind
    (the open top's was the fourth); its first mode is held by the open side.
  - Its scalars: no flux through the wall.
  - The expansion's sponge moves from the top (now closed) to the side, where the gas leaves.
  - The domain is wider, so the gas spreads along the floor within it: `floor_across` bore radii.
- **A cold wall quenches**: no flame lives within its quenching distance of a cold surface (`quench_mm`, methane in air's;
  sourced). The mantle's and the soot's light fade to nothing across it; the hot gas does not.
- **The ladder**: each Bunsen rung solved again with its floor at `floors` shares of its free box's height (0.85, 0.65,
  0.45, 0.25). Under 0.25: the 0.25's, its box shrunk with the gap. The spirit burner's flame (1 to 3 cm) is short of
  any floor the bench puts over it, so its ladder has none (TDD Open).

### Read at the gap (`flame_field::at`)

- `at(kind, param, gap_m)`: bilinear in the parameter and in the gap's share of the free height, each rung's grid read
  at the same share of its own box, the boxes interpolated. At a share of 1 or more, the free field as it was, so
  nothing moves where no floor reaches the flame. Between the free field and the first floor rung, the morph runs
  from one to the other: a smooth change of the gap is a smooth change of the flame (R-LIQ-8).
- The floor rungs' cycles (their harmonics) as Stage 314's: a flame that puffs less against a floor flickers less.

### Drawn (`ui_compose.cpp`, `ui_geometry.cpp`)

- A burner's floor: the lowest bottom of what stands over its flame on the bench (`flame_open`'s rule: the vessel on
  its gauze, a crucible's bottom), or none. The flame's field is read at that gap, its box from it; the field is made
  again only where the parameter or the gap moved.
- The bar's view: a bar follows the view by its ends' middle.

## 2. Tests

- The floor's field: no light above the floor; the mantle's light spreads along it, wider as the gap closes; none
  within the quenching distance of it; the fuel that came in leaves at the side.
- The sweep (R-LIQ-8's row): the valve, and the gap from free to a quarter, each in small steps: no channel's light
  moves by more than 2 % of its most in a step.
- The bars at the view: zoomed, every bar's ends where the view puts its places.
- The pictures: `data/plays/floor.json` on the GPU; the truth at rest.

## Open

## What was done

| Phase | What | State |
|---|---|---|
| 1 | The solver's floor and quench; the floor ladder in `chem_flamegen` | |
| 2 | `at` at a gap; compose's floor; the flat tier's outline | |
| 3 | The bars at the view (O18 over a tripod at 3x: 844 rays apart before, none after) | done |
| 4 | Tests; docs (GAME_SPEC §12.5, §20, DATA_SOURCES, sources.json, ARCHITECTURE, roadmap) | |
| 5 | The commit gate; the GPU's pictures; the user's look | |
