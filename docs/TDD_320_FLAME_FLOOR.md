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

## 3. Findings

- **The floor rungs** (`chem_flamegen`'s log). Under a floor the flame goes out along it: at 0.25 of its free height
  a Bunsen's box is 4 to 5.5 cm across (free: 2.2 to 3.3 cm), 1 to 2 cm high. Most floor rungs' stoichiometric height
  is the floor itself: the rich core reaches the wall and the mantle burns along it.
- **A floor stills the flame.** A lazy flame that puffs free (12.6 Hz in the solver) stands still under 0.85 of its
  height. Below 0.45 no rung puffs at all. Between a puffing rung and a still one the harmonics fade, as Stage 314's
  do between valve rungs.
- **The generator's time**: 44 rungs, 155 s wall, 669 s CPU on this machine (Stage 313's 12 rungs: 65 s wall). A
  floored domain is 16 radii wide (96 cells) where a free one is 5 (30), and shorter. It runs only where
  `flame_field.cpp`, `flamegen.cpp` or `data/flame.json` change.
- **Negative columns, clamped.** The scheme undershoots at a sharp edge. Stage 313's free rungs had soot columns down
  to −3.7 % of their most (the spirit burner's 0.65), and under a floor down to −12 % (the 0.45 rung at 0.25). A
  negative column draws as light taken away. Each rung's mean is now clamped at nought where its grid is written. Only
  the harmonics may swing under nought, about the mean. This moves the free flames by those undershoots alone, at their
  edges: under a twentieth of their most.
- **The quench layer is about one solver cell.** 0.95 mm against a cell of 0.83 mm (a sixth of the bore's radius).
  So the grid's top row, a 48th of the box, is faded, not dark: at most 0.21 of the brightest row's mantle (held at a
  quarter). At the screen's 5.875 px/cm the layer is 0.6 px at 1x: what it does on the screen is take the mantle's
  edge off the floor, not draw a gap.
- **The sweeps** (R-LIQ-8's row, a 400th of the range a step):
  - The gap, from 1.2 of the free height to 0.2: no step over 1 % of the channel's most.
  - The valve under a fixed floor: no step over 1.6 % (0.055 m) and 2.4 % (0.035 m) of its most, the latter at the
    0.30 rung. From 0.15 to 0.30 open the free flame grows from 45 to 74 mm, so a floor at 3.5 cm crosses from the 0.65
    floor to the 0.45 within that stretch, where the soot fades from its most to nothing. That is a steep stretch, not
    a seam (its mean over the soot's fall is 1 % a step), and it is held at 2.5 %.
- **On the screen** (`test_view.cpp`): a Bunsen wide open, alone, is 67.5 px high at 1x; under a beaker on its gauze
  it is 50 px (a share of 0.74, between the 0.85 and the 0.65 floors), its top at the beaker's bottom, and wider.

- **On the GPU** (`data/plays/floor.json`, `make pass-cost`; frames 7.8 ms at the mean, as before). Under a beaker on
  its gauze the flame stops at the gauze, where before it passed on behind the beaker. It spreads little there. The
  gauze stands at 0.74 of a wide-open flame's free box, and the flame's burning sheet (its stoichiometric height,
  50 mm against the gauze's 55) only just reaches it: what meets the floor is mostly hot products, which do not glow.
  At 0.3 open the yellow tip narrows to the gauze. The spread is plain only at floors under half the free flame (the
  generator's preview), lower than a tripod puts one. A crucible on its triangle (`data/plays/crucible.json`) is the
  same. A laboratory Bunsen commonly burns two to four times this one's 600 mL/min (roughly 1 to 1.5 kW, from general knowledge, not a sourced figure, against this burner's 0.4),
  and its taller flame spreads under a gauze. The burner's gas and its heat are Stage 313's and the kernel's, so they
  are left as they are (Open).

## Open

- **A narrow floor.** The floor is as wide as the flame spreads. A crucible's bottom is narrower than a floored
  flame's spread, and a real flame curls up its sides. A flame meeting a small floor would need the floor's width
  as a parameter of the ladder, or a body for the flame that wraps.
- **A warm floor.** The quench layer is a cold wall's. A floor at hundreds of degrees (a crucible being heated) quenches
  less. The floor's temperature is not a parameter.
- **A gauze passes some flame.** A real wire gauze is a mesh, and a strong flame shows a little above it. Here the
  gauze is solid.
- **A Bunsen as strong as a real one.** This one burns 600 mL/min of methane (Stage 313's design). A laboratory
  Bunsen burns about three times that, and its taller flame spreads under a gauze where this one only reaches it.
  The user asked for it at the look: Stage 336 (the flame drawn at a burner's rating; the lab's heat already a real
  burner's).
- **The spirit burner** has no floors. Its flame (1 to 3 cm) is short of a tripod's gauze. Something set low over it
  cuts its box as before (`flame_open`).

## What was done

| Phase | What | State |
|---|---|---|
| 1 | The solver's floor and quench; the floor ladder in `chem_flamegen` | done |
| 2 | `at` at a gap; compose's floor; the flat tier's outline (it reads the body's field, so the floor's own) | done |
| 3 | The bars at the view (O18 over a tripod at 3x: 844 rays apart before, none after) | done |
| 4 | Tests; docs (GAME_SPEC §12.5, §20, DATA_SOURCES, sources.json, ARCHITECTURE, roadmap) | done |
| 5 | The commit gate; the GPU's pictures; the user's look (with Stage 336's) | done: signed off 2026-12-08 |
