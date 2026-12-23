# Stage 909: a front between two layers held on their link, not in thin layers

GAME_SPEC §6 (a column's layers), §18, §20. The vertical part of T-CORE-11 (profiles on links). The user's
standing rule (2026-12-14, made general 2026-12-19): a gradient in layered cells is one cell with a profile, or
two cells with a gradient between them, never many cells. Inbox request 555 (Watch: battery three times dearer
since Stage 704), answered by request 570 (the inbox, on the user's behalf, 2026-12-23): D, a steep front held as
its two layers with a profile on the link between them.

## Why

- **The trickle.** Since Stage 704, what crosses a split vessel's porous divider lands at the height its density
  belongs at. In `battery`, the lighter right half-cell (1150 kg/m³) trickles into the denser left (1161 kg/m³) all
  the time.
- **The layers.** The left then holds a light zone about 2 mL deep over its 100 mL bulk.
  - Stage 47/63's step-splitting resolves that zone into about 4 thin layers (0.4–0.8 mL, 1158–1160.5 kg/m³).
  - It also halves the bulk beside it two or three times (24.6/24.6/49.2 mL, all of one density).
  - The left has 6–7 cells where it had 1, and the experiment costs 3.07× its recorded instructions (3.51× its
    dearest part).
- **Ruled out.**
  - With 704's landing off, battery holds its record.
  - Merging thin parcels into a neighbour left battery at 2.63× and made divider 10× dearer. It was withdrawn.
- **Measured on main's build (2026-12-23).**

  | Experiment | Whole run | Dearest part | Verdict |
  |---|---|---|---|
  | battery | 3.07× | 3.51× | dearer |
  | divider | 1.15× | 0.98× | held |
  | galvanic_cell | 1.01× | 1.00× | held |
  | sides | — | — | no pace record |

## Why the splitting existed (Stage 47, Stage 63)

Each layer reacts as its own cell. Two thick layers meeting exchange over the distance between their middles. For
a fresh front that is thousands of times too slow: at dt = 1/60 s and dz of about 2 cm it is about 3000×. Splitting
the thicker neighbour of a steep step resolved the front in cells.

## The design

### The state

- **The age.** `Edge::age` on a column's link between layers i and i + 1, the one Stage 112 keeps on side edges.
  Each species reads it with its own D. `World::set_age` now accepts column edges.
- **Ages ride with the layers.** `stratify` tracks each position's origin through every whole-layer shift: a merge's
  rising layers, `make_room`, a layer added under. A link ages by dt only where the same two layers stayed
  neighbours and neither changed identity.
- **Reset to 0:**
  - a layer made: a gentle pour, 704's own layer, a parting;
  - an overturn: both links of the merged layer;
  - stirring, or a Stage 697 blend across the link;
  - a stream's entrainment at the top link.
- **Kept:** an alike merge keeps the outer links' ages.
- **Settled:** Stage 444's field-split halves have no step between them. Their link is set to `SETTLED` (about
  1e12 s), which gives the middles law.

### The flux

- **One law, shared.** `front_path(D, age, dt, dz)`, lifted out of `diffusion_moves`' `as_at_dz`.
- **The closed form.** Two semi-infinite media meeting exchange D·Δc / (2√(πDt)) over the step:
  - the path is dt·√(πD) / grown;
  - grown = dt / (√(age + dt) + √age);
  - the path is capped at dz, so a long-aged front tends to today's middles law.
- **Where it is used:** Stage 452's implicit solve (`g_of`, the ions' `law.g`, `liquid_law`, and the field-start
  call, which passes the age).
- **The drift stays over dz.** Stage 444's resting state is then unchanged; only its rate moves.
- **Heat** takes the same law with κ = k / (ρ c_p), since a step of more than 1 K also split.

### The splitting

- **Removed** for steps between miscible layers:
  - the grow trigger;
  - the split of the thicker neighbour of a steep step;
  - `steep`, and its block in the merge.
- **Kept:**
  - the merge (contrast < `MERGE_BELOW`);
  - `MOST_LAYERS`;
  - `THINNEST`;
  - Stage 444's field split. That is a solution's own field-ordered state, not a diffusing front. Folding it into
    one cell with a profile is its own stage, proposed to the inbox.

### The landing (704) and the trickle

- **Never reset the age on a landing.** A front reset every step exchanges at √(D/(π dt)), and the end then depends
  on the step's length.
- **A parcel lighter than the light layer's top** lands on top. That is the light layer's far face, not the front,
  so the front's age stands.
- **A parcel whose density lies between two front-joined layers** merges into the nearer one, and the front
  thickens: the age grows by what a front of the parcel's thickness takes.
- **"Alike" is judged against the light layer's far-face composition** read through the profile, not against its
  mean. The left side then stays 2 cells.

### What reads by height

- `Simulation::profile` is read by the draw, the refractometer and the density meter. Each neighbouring link's erfc
  is multiplied in, keeping each layer's mean.
- `LayerView::front_mm` mirrors `across_mm`, for the bands' erfc in the pass and in the reference. Until it is
  drawn, a band is sharp, and that is declared in §20.
- Electrodes touch fewer layers, so the circuit solve is cheaper.
- A layer reacts only on what diffused into it, as across since Stage 112. That is declared in the §20 row.

### The invariant (FP1) and the save

- **FP1.** Per column gap, the trace records the age before and after, and a cause (aged, made, merged,
  overturned, stirred, carried, settled, thickened). The check:
  - every age is finite and ≥ 0;
  - "aged" is before + dt exactly;
  - "made", "overturned" and "stirred" are 0;
  - "settled" is `SETTLED`;
  - "thickened" grew;
  - no species moves past the pair's resting state by more than a quantum.

  It has a self-test on corrupted traces.
- **The save.** `age` is already saved (since 112) and its schema regenerates. A save from before 909 loads its
  column links as `SETTLED`, so it goes on as before.

## Phases

| Phase | What | State |
|---|---|---|
| 909.0 | A probe: each experiment's most layers and its step-splits; battery's baseline | |
| 909.1 | `test_front.cpp`, red: the closed form; the long-time limit; a thin layer over a deep one against a fine grid; the same end at 1/60, 1 and 60 s; a heat front; save and load mid-front; copper sulfate under water stays 2 layers for an hour; battery's left ≤ 2 cells | |
| 909.2 | The state: `set_age` on column edges, the origins, the resets, the old saves | |
| 909.3 | The flux: `front_path` in the solve and in heat | |
| 909.4 | The step-splitting removed; the pinned tests changed to the closed form | |
| 909.5 | The landing | |
| 909.6 | The readers: `profile`, `front_mm`, the optics | |
| 909.7 | FP1, GAME_SPEC §6/§18/§20 | |
| 909.8 | `make records`; pace (battery back to its record); times | |

## Records expected to move

Every layered column's digest moves, because the age is digested. 909.0 makes this list exact. The candidates:
- split vessels: battery, divider, sides;
- set-out layers: layers;
- gentle pours: density_column, carbonate_curve, entropy, heating_curve, solubility, vacuum;
- electrolysis fronts: electroplating, iodide_electrolysis, nernst, antacid;
- unstirred dissolving or cooling: ksp, alum, hydrate, freezing_point, freezing_ideal, cold_finger, calorimeter;
- the centrifuge benches, by their refining step-splits.

Readings beyond resolution go to the approvals list: land first, approve after (Stage 597).
