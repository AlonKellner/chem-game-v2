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

- **FP1.** Every edge's age is finite and at least 0, and 0 but on a column, side, tube or aqueous edge. No step ages one
  past its seconds: a column link's from the oldest of its column's as the step began or a landing thickened
  (`StepTrace::ages_before`, `thickened`), another's from its own; an age of `SETTLED` or more is not held to this. Which link's age a link
  carried is not told apart (no cause per gap is recorded), nor the pair's resting state checked. It has a self-test on
  corrupted traces.
- **The save.** `age` is already saved (since 112) and its schema regenerates. A save from before 909 loads its
  column links as `SETTLED`, so it goes on as before.

## Phases

| Phase | What | State |
|---|---|---|
| 909.0 | A probe: each experiment's most layers and its step-splits; battery's baseline | done (scratch, not committed; "The probe" below) |
| 909.1 | `test_front.cpp`, red: the closed form; the long-time limit; a thin layer over a deep one against a fine grid; the same end at 1/60, 1 and 60 s; a heat front; save and load mid-front; copper sulfate under water stays 2 layers for an hour; battery's left ≤ 2 cells | done but save and load (909.6's); the thin layer at h²/D known wrong (below) |
| 909.2 | The state: `set_age` on column edges, the origins, the resets, the old saves | done |
| 909.3 | The flux: `front_path` in the solve and in heat | done |
| 909.4 | The step-splitting removed; the pinned tests changed to the closed form | done |
| 909.5 | The landing | done |
| 909.6 | The readers: `profile`, `front_mm`, the optics | |
| 909.7 | FP1, GAME_SPEC §6/§18/§20 | done |
| 909.8 | `make records`; pace (battery back to its record); times | |

## What was found (909.0 to 909.5)

**The probe** (909.0, a scratch hook: the most liquid layers in any column, and the step-splits; `pace` plays a
tutorial, `play` ten lab hours at 60x of a bench with none):

| Experiment | Most layers before | Step-splits before | Most layers after | Step-splits after |
|---|---|---|---|---|
| battery (pace) | 7 | 65003 | 2 | 0 |
| density_column (pace) | 9 | 1738 | 4 | 0 |
| electroplating (pace) | 1 | 0 | 1 | 0 |
| alum (pace) | 1 | 0 | 1 | 0 |
| solubility (pace) | 0 | 0 | not run again (the machine full) | |
| sides (play) | 5 | 72151 | 2 | 0 |
| layers (play) | 5 | 36041 | 2 | 0 |
| divider (play) | 0 | 0 | 0 | 0 |
| cold_finger (play) | 0 | 0 | 0 | 0 |

Stage 444's field splits: none in any of them, before or after. density_column's 4 are its four poured liquids.

**Tests changed** (each pinned the many-layer mechanism itself, or the middles' law where a front now stands):
- `test_column.cpp`, Fick's first step (Stage 47): the closed form of two media meeting, `A dc sqrt(D t / pi)`, in place of
  the middles' law; a steep step stays one layer under the top, its link ten minutes old (in place of ≥ 6 thin layers);
  the column grows by a block for a second liquid (dodecane over water), not for a steep step.
- `test_column.cpp`, the narrowing neck (Stage 51): its links set `SETTLED` first, the middles' law it measures (a fresh
  front crosses by the interface's area alone).
- `test_column_weight.cpp`, a solid's fall (Stage 426, 508): its links `SETTLED`, so what diffuses meanwhile stays a
  millionth of the weight (a fresh front moves a thousand times as much).
- `test_sides.cpp`, a split's share (Stage 112): the share of what the layers hold, the top's film apart (its first
  step's front carried some thousandths of the copper up into it).
- `test_column_lab.cpp`, the layered bench (Stage 47): two layers, the copper on top and the nickel at the bottom a few
  % of theirs, in place of `> 2` layers and `< 1e-4`; a gentle pour (three tests): the layers over the copper told by
  under a hundredth of it, the top's `< 1e-4` printed and not held (known wrong, below).
- `test_sides_lab.cpp`, the split bench (Stage 112): the water read as the first layer, not the second of the thin
  layers its boundary was resolved into.

**Kept apart from the design:** a stirred, shaken or streamed column solves its links at the middles' law (`SETTLED`)
and makes each front fresh as the step ends: a front made again each step exchanged at `sqrt(D / (pi dt))` and broke
Stage 420's stirred field test by tenfold. Two layers alike (contrast under `MERGE_BELOW`, a field's split halves, a
column's equal pours) are linked `SETTLED`: their drift over a fresh front's path ran as many times too fast (Stage 444's
Mason and Weaver test).

**A lab gap the front showed:** a knob's ideal limit (M2, diffusion off) was not in effect on the step a pour landed:
the lab set it after the pour had moved its liquid (a transfer in the step's ledger), and `World::set_ideal` refuses
then, unheard. The middles' law moved 4e-9 mol in that step, under `test_knobs_rates.cpp`'s 1e-7; a fresh front moves
6e-6. The lab now sets every vessel's ideal limits at the step's head too (`set_ideals`), before anything moves; the
test unchanged.

**Known wrong, the lab's** (the user's request 624: the old limits kept, the points that miss printed and not held;
`data/simplifications.json`): a gentle pour of 40 mL leaves 2.7e-4 mol of the copper on top, against 1e-4
("gentle_pour_copper_on_top": a front crosses it while the pour lands); the stirred layered bench is one layer at
16.25 s from the stir, against 15.25 s ("stirred_front_merge": Stage 697's blend, its tail under a merge's contrast,
where its thin layers took under 15). `battery`'s pace is recorded at 1.54x under the same request, its left side 2
layers where it held 1 before Stage 704; a later stage makes it cheaper (ROADMAP T-CORE-11b).

**A test's conditions moved after its first run:** the closed form's (a) first ran at 0.2 mol/L of sucrose and ammonia,
and sucrose crossed 2.1 % over the closed form (its activity: the solve drives by it, the closed form by concentration).
It now runs at 0.04 mol/L, the closed form's own ideal conditions, within the same 2 % (0.3 %); the limit unchanged.

**Known wrong** (`data/simplifications.json` "front_two_cells", printed by `test_front.cpp`, not held): a 1 mm layer
over 5 cm, its mean 16 % short of a fine grid's at h²/D (0.431 against 0.514), 8 % at 4 h²/D (0.669 against 0.729,
held at 10 %). The front's path is two deep media's, longer than a thin layer lets it be once its profile has crossed
it; the drive is the two layers' means. An ion's path is its own D's, not its salt's (some 6 % for HCl).

## Records expected to move

Every layered column's digest moves, because the age is digested. 909.0 makes this list exact. The candidates:
- split vessels: battery, divider, sides;
- set-out layers: layers;
- gentle pours: density_column, carbonate_curve, entropy, heating_curve, solubility, vacuum;
- electrolysis fronts: electroplating, iodide_electrolysis, nernst, antacid;
- unstirred dissolving or cooling: ksp, alum, hydrate, freezing_point, freezing_ideal, cold_finger, calorimeter;
- the centrifuge benches, by their refining step-splits.

Readings beyond resolution go to the approvals list: land first, approve after (Stage 597).

## The records (909.6, made 2026-12-23 at b9d03bb83)

The digests were made on the runners (run 51314709803), and every layered experiment's moved. All readings stayed within resolution, except in two experiments, which go to the approvals list (land first, approve after, Stage 597):

| Experiment | Readings moved | The most | What |
|---|---|---|---|
| extraction | 5750 | 41.1 resolutions | funnel_2's conductivity, 0.0255 → 0.0202 µS/cm: the trace of ions that reach a nearly pure layer by diffusion now crosses by the front's closed form, no longer by step-split cells |
| triiodide | 4368 | 3.65 resolutions | beaker_b's water, 48.558 → 48.594 g |

Pace:
- **battery:** 1.54× its record, written with the user's WHY (2026-12-23, inbox request 624).
- **alum:** its points were chosen again, so its parts were re-cut under the user's re-cut rule (inbox q529). Each part is held to main's build on the same cut, with steps [7184, 4020, 3480, 5181]. The whole run is +0.27 % (2.0318e12 against main's 2.0264e12, the same 100015 steps and end state).
- **The rest:** held.

Times: only those of the experiments whose digests moved are kept, made again; the rest (a busy Mac's re-picking) put back as main had them. The shares moved past none.

Divider takes more steps (all 349 -> 372, the most in a sample 151 -> 174, at 100x 103 -> 163) while its work halves (5.01e9 -> 2.54e9 instructions). The guide limits a species' share change in its receiving layer, so nickel arriving across the fresh front at the lift holds steps short for about 4 s; density_column the same at 100x (198 -> 267 steps, its work -18 %, -39 % at 1x). The inbox chose A (request 662; q867 for density_column): its pace recorded as it is; a later stage has the guide judge what a front carried against the two layers' difference, not the receiver's content.
