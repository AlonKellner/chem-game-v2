# Feature knobs: every phenomenon on, off or alone

**Requirements:** R-KNOB-1 to R-KNOB-6 (`REQUIREMENTS.md`).
**Status:** built (T-KNOB-1 to T-KNOB-4: Stages 269 to 271, 300 to 302, 332, 344, 360, 362, 370, 386, 402, 405, 413),
but repeatability (I1g), which waits for T-TOOL-1, and what §4 and §10 leave open. `data/knobs.json` is the catalogue in play.
**Stage:** 141 (2026-12-02).
**Full catalogue,** with each knob's file:line, invariants and dependencies: `research/R5_knobs.md`.

The user, 2026-12-02:
> "Configurable feature knobs, all on by default, but can be simulated in isolation if configured to do so. Some
> knobs may be configurable to specific vessels or areas on screen, to allow your suggested "theory vs reality" view,
> and side-by-side runs."

The theory-against-reality view comes from an earlier answer in the same conversation: switch off the
non-idealities (activity coefficients, heat lost to the room, the glass's heat capacity) and show the textbook's
result beside the real one. It is curriculum principle 2 made measurable: every report names each reason the
student's number differs from the textbook's (`docs/CURRICULUM.md`, Principles, 2).

## 1. What exists today

The step's processes run in a fixed order:
- **The core's step** (`Simulation::step`, `native/core/src/sim.cpp:3152-3205`), in order:
  - size_vessels and pistons;
  - react;
  - conduct_heat;
  - do_work and pump_gases;
  - drain_liquids;
  - exchange_gases;
  - stratify and sideways;
  - tend_tubes;
  - settle (the closure, then the fast equilibria);
  - overflow.
- **The lab's processes around it** (`lab_step.cpp:354-404`): walls, stirring, pours, exchanges at mouths,
  burners, thermometers, pressure relief and trials.

The switches that exist (R5 §1.3):

| Switch | Where | Scope |
|---|---|---|
| `World::thermal` | `world.hpp:562` | World. **Not a knob:** it means "the world has temperatures" |
| `CellMeta::frozen` | `world.hpp:223-227` | Cell. P1 and `react` skip it; it is saved. The precedent for a per-cell knob the invariants respect |
| `CellMeta::held` | `world.hpp:247` | Vessel: the sides of a split vessel held apart |
| Bench `readings`: truth or instruments | `lab.cpp:103-110` | World: instrument error, resolution and lag |
| Bench and item values: `loss`, `wall_g`, a burner's `conductance`, the room's values | `lab.cpp` | Item or world |

The design constants that would back a knob are hard-coded (`lab_impl.hpp:76-122`; `DETACHMENT` `sim.cpp:155`;
`MIXING_EFFICIENCY` `strata.cpp:45`). `CellMeta::mixing` is vestigial ("since Stage 57 it changes no rate") and must
not be reused.

## 2. The rules

1. **Off is an ideal limit, never a deletion.** It is one of:
   - a valid model (γ = 1);
   - a valid boundary (an adiabatic wall, a thermostat bath);
   - a rate's limit (infinite transport, no diffusion).

   It is never "the heat goes nowhere", and never "no equilibrium" while P1 still demands one.
2. **The primitives carry it.** Every change of state stays `transfer` or `transform` (GAME_SPEC §4.3). A knob may
   change a rate, a conductance, a reaction's law or a derived property. It never writes state.
3. **Each knob states when it may change:**
   - *Anytime*: the state means the same either side.
   - *Open only*: true for an open cell but not a sealed one (thermal expansion, compressibility).
   - *Build only*: it changes what matter a cell holds.
4. **A knob is part of the state when it is not its default.** It is saved and digested. With every knob on, a lab
   saves and digests exactly as before, so no golden or session record moves until a bench sets a knob. This is the
   house pattern: eleven "a lab with none digests as before" clauses in `lab_report.cpp:557-717`.
5. **The invariants are told.** An invariant that reads a model or a process reads the knob from the trace, as P1
   reads `frozen` today.
6. **Every lab memo downstream of a knob keys on it.** The wall memos (`lab_vessels.cpp:315-330`, `:424-431`,
   `:470-475`) are keyed on revisions and readings that a knob does not change; without the knob in their keys they
   would go stale.

## 3. Three kinds of knob, and why model knobs are world-wide

| Kind | What it changes | Examples | Scope |
|---|---|---|---|
| **Model** | What a state *means*: activities, entropy, volume, pressure (`native/core/src/thermo.cpp`) | Pitzer, NRTL, Born, thermal expansion, compressibility, capillarity | **World only** |
| **Process** | A rate or a conductance | Heat lost to the room, the glass, transport to a grain, nucleation, exchange at a mouth, mixing in a column | World, vessel, cell, or a screen area |
| **Observation** | Only what is read | Instrument error, resolution, lag | World or instrument |

**Why a model knob cannot be per vessel.**
- Entropy is checked cell by cell, each with its own model (`check_T2`, `invariants.cpp:995`).
- A salt solution's excess entropy under Pitzer (γ < 1, S^E > 0) is not the ideal's. So matter poured from a Pitzer
  vessel into an ideal one would lower the summed entropy on an honest step, and T2 would fire.
- So theory-against-reality for a model is **two labs**, not two vessels. An "area" with a model knob is a second
  lab, a **shadow lab**, shown in that area (§6: readouts and plots first; drawing it is an open question, §10).

**What makes model knobs cheap.**
- The data model already reads zero as "none":
  - an all-zero density means nothing expands;
  - an all-zero compressibility means liquids do not give;
  - `water_dielectric` 0 means salts behave as in water;
  - no `liquid_pairs` means ideal mixing;
  - `a_phi` may be 0 (`species.hpp:145-180`).
- So a model knob is a **variant `SpeciesTable`** with those parts zeroed, every function unchanged. The variant is
  built once and cached (memory: precompute before runtime).
- The exception is capillarity: water's wetting is not in the table (`thermo.cpp:1745-1748`), so it is a code flag.

**When a model knob may switch.**
- Activity models may switch mid-run. Their parameters are held at 25 °C, so they carry no heat of mixing, and a
  temperature reads only Σ n Hf and Σ n Cp (`thermo.cpp:448-470`).
- Expansion and compressibility enter a sealed cell's energy (`thermo.hpp:18-28`), so they switch only while no
  vessel is sealed.

## 4. The catalogue (summary)

Each row is one knob. R5 §3 has each knob's code, what off means physically, the invariants, the dependencies, and
the save and digest effect.

| Id | Knob | Kind | Off means | When it may change | Scope | Status |
|---|---|---|---|---|---|---|
| S1 | `activity.electrolyte` | model | γ = 1, or Debye–Hückel only | anytime | world | **Done: Stage 362** |
| S2 | `activity.liquids` | model | ideal mixing; every pair miscible | anytime | world | **Done: Stage 362** |
| S3 | `activity.born` | model | salts as in water | anytime (verify T dependence) | world | **Done: Stage 362** |
| S5 | `conductivity.onsager` | process (Stage 402: a circuit's current reads it too, Stage 110) | Kohlrausch's limit | anytime | vessel | **Done: Stage 402** |
| V1 | `volume.expansion` | model | 25 °C volumes | anytime, warned of while a vessel is sealed (Stage 370) | world | **Done: Stage 370** |
| V2 | `volume.compressibility` | model | incompressible, of constant density (Stage 413: a thousandth of each compressibility, V1's densities with it) | anytime, warned (Stage 413) | world | **Done: Stage 413** |
| V4 | `volume.mixing` | model | volumes add: no excess volume, each solute at its infinite-dilution volume (Stage 427) | anytime, warned (Stage 427) | world | **Done: Stage 427** |
| V3 | `surface.capillarity` | model (flag) | no pull at a meniscus | anytime | world or tube | **Done: Stage 370 (the world's)** |
| H1 | `loss.room` (plus radiation and convection) | process | adiabatic outside | anytime | vessel or area | **Done: Stage 269** |
| H2 | `wall.capacity` | process | massless wall: rings frozen, a direct edge to the room | anytime (ringed vessels) | vessel or area | **Done: Stage 271** |
| H3 | `wall.conduction` | process | perfectly conducting glass | anytime | vessel | **Done: Stage 271** |
| H4 | `wall.film` | process | wall at its contents' temperature | anytime | vessel | **Done: Stage 271** |
| H5 | `boil.floor` | process | convection only | anytime | vessel | **Done: Stage 271** |
| H6 | `reaction.heat` | process | a thermostat bath (isothermal) | anytime | vessel or area | **Done: Stage 271 (a bath at the room's temperature only)** |
| H7 | `stir.heat` | process | mixing without heat | anytime | vessel | **Done: Stage 269** |
| H8 | `probe.capacity` | process | massless thermometer | anytime | item | **Done: Stage 271** |
| H9 | `burner.losses` | process | all the heat to the vessel | anytime | item | **Done: Stage 271** |
| K1 | `kinetics.instant` and `reaction.<id>.law` | process | instant (a fast equilibrium) or inert (Stage 386: one knob, the bench's, for every crystallization and dissolution; each reaction's law over it, the `law` command) | anytime | world, per reaction | **Done: Stage 386** |
| K2 | `kinetics.transport` | process | infinite transport (reaction-controlled) | anytime | vessel | **Done: Stage 270** |
| K3 | `kinetics.nucleation` | process | no barrier, or none (seeded growth only) | anytime | vessel | **Done: Stage 270 (no barrier; "none" not offered)** |
| K4 | `kinetics.secondary` | process | stirring breeds no crystals | anytime | vessel | **Done: Stage 270** |
| K5 | `kinetics.bubbling` | process | a cell's own gas stirs nothing | anytime | vessel | **Done: Stage 270** |
| K6 | `kinetics.salt_effect` | process | rate activity factor 1 (Stage 386: a vessel's, as H1-M8 are) | anytime | world or vessel | **Done: Stage 386** |
| M1 | `mixing.column` | process | well mixed (one miscible layer) | anytime | vessel | **Done: Stage 270** |
| M2 | `mixing.diffusion` | process | no Fick exchange between layers | anytime | vessel | **Done: Stage 270** |
| M3 | `mixing.jet` | process | a pour lands as a layer | anytime | vessel | **Done: Stage 270** |
| M4 | `exchange.diffusion` | process | no diffusion at the mouth (no evaporation to the room) | anytime | vessel or area | **Done: Stage 269** |
| M5 | `exchange.buoyancy` | process | no buoyant exchange at the mouth | anytime | vessel or area | **Done: Stage 269** |
| M7 | `mixing.settling` | process | grains settle at once | anytime | vessel | **Done: Stage 270** |
| M8 | `mixing.sides` | process | exists today as `held` | anytime | vessel | **Done: Stage 270** |
| W1 | `piston.losses` | process | frictionless (Stage 402: its drag a thousandth; isothermal with H6, not by a slower hand) | anytime | vessel | **Done: Stage 402** |
| W2 | `pump.efficiency` | process | an ideal pump | anytime | item | **Done: Stage 269** |
| W3 | `safety.burst` | process | unbreakable glass | anytime | vessel | **Done: Stage 269** |
| I1 | `readings` (a–g: error, resolution, lag, glass tolerance, wavelength, a hand's miss, and repeatability noise once T-TOOL-1 adds it). Stage 405: a–f, `reading.error`, `.resolution`, `.lag`, `.tolerance`, `.wavelength`, `.hand`, each an item's (an instrument, a vessel), an area's or the bench's | observation | the truth | anytime | world → per instrument | **Partly: Stage 405 (a–f); left: g, repeatability, with T-TOOL-1** |

Areas as a scope: **Done: Stage 360** (process knobs; a model knob in an area is open).

**Deliberately not knobs.** Each is stated in the panel as a standing assumption:
- Arrhenius (K7): "k at 25 °C everywhere" is no physical limit.
- Conduction between layers (H10).
- Gravity's heads.
- Conduits.
- Non-ideal gases, which are never modelled.
- Constant heat capacities.
- The numerics (guided steps), which are shown apart from the physics.

**Dependencies to honour:**
- H2 off must add the direct edge to the room, or H1 is silently off too. Every heater's edge moves from the floor
  ring to the column's lowest cell.
- V1 off breaks the mercury thermometer: exempt mercury from the variant, or force the thermometer to the truth.
  R5 recommends the first. (Stage 370, the user: neither. No exception: its thread stands at its 25 C mark.)
- K1 inert on water's vaporisation stops boiling and evaporation entirely. It is offered for isolation, never in a
  preset.
- H6 is a reservoir added between steps, and a new set point is a new bath cell (`reservoir_temperature` has no
  setter, `world.hpp:180`).

## 5. Where a knob lives

- **Model knobs:**
  - `chem::Models` and a cached `model_table(base, models)`. The world holds the table and swaps it between steps,
    touching every cell (the revision rule, `world.cpp:2033-2045`). The `Simulation` rebuilds its lists.
  - Every lab call site that names `builtin_species()` or `builtin_reactions()` reads the lab's table instead. There
    are 49 across 12 files: among them `lab.cpp`, `lab_save.cpp`, `lab_report.cpp`, `conditions.cpp`,
    `conditions_json.cpp`, `calculator.cpp`, `planner.cpp`, `search.cpp` and `ui_aids.cpp`. Those that read water's
    and steam's own properties (`bubbles.cpp`, `walls.cpp`) or the optics' tables (`optics_scene.cpp`) keep the
    builtin. The
    calculator and the planner then answer in the lab's model, so the "ideal" they give is the theory lab's.
- **Process knobs:**
  - `CellMeta::knobs`, a `uint32_t` of "off" bits. 0 is everything on, so every existing world is unchanged.
  - The core reads the bits where it reads its rates: `react`, `stratify`, `exchange_gases` and `sideways`.
  - The lab resolves each item's knobs at the head of `step_once`: the item's own setting, then the area it stands
    in, then the bench's, then on. It pushes them to the item's cells.
  - Knob bits reach `StepTrace::meta`, so the invariants see them with no new plumbing (`world.hpp:398`).
- **Area scope:**
  - An area is a rectangle of bench squares (56 × 30 since Stage 134). It maps to the items whose square lies in it.
  - A vessel carried across an area's edge takes its new knobs at the next step.
- **Save, digest and goldens:**
  - Saved and digested: the bench's `knobs` and `areas`, item overrides, per-cell bits (only when nonzero), the model
    variant in the header, and K1's laws by reaction id. All follow the "only when set" pattern.
  - The goldens stay unchanged.
  - Presets live in `data/knobs.json`; any number in them (a bath's set point) gets a `design` entry in
    `data/sources.json`.

## 6. Side-by-side runs: the shadow lab

**What a shadow is.** A copy made the way a controller's trial makes its copies: `save()` then `Lab::load`
(`lab_controls.cpp:206-210`), 0.7 ms (TDD_39). The knobs are then applied by command.
- `Shadow { name, knobs, lab, diverged_at }` sits beside `Lab::Impl::trials`.
- It is saved inside the save and digested like the trials (`lab_report.cpp:786-804`).

**Mirroring.**
- Every command the main lab accepts is mirrored in `Lab::command`, so both the C API and the screen get it.
- A command the shadow refuses marks `diverged_at` (the step and the reason), and the report says so.

**Lockstep.**
- It is by **the clock, not by step**: each lab picks its own guided steps (`lab_step.cpp:323-334`), so the pair
  agrees on `ticks()`.
- Each lab runs `run(ticks, {whole: true})`. On screen the shadow may lag by up to one of its own steps.
- Exact comparisons (a tutorial check, a report's ideal) take both labs to a command boundary.

**Identity.** A shadow with no knob changed equals the main lab digest for digest at every command boundary, on one
thread and on two. That is the mechanism's test.

**Cost.** A shadow's step costs what the lab's costs. On one thread it halves the speed headroom (Stage 132's 10×
goal); on a second thread it costs no frame time. A first version shows the shadow as readouts ("ideal: 24.1 °C")
and as a second curve in the notebook's plot, with no optical pass. Drawing a second bench doubles the pass for its
area.

**Why the numbers differ, measured.**
- At an experiment's end, headless, the game runs its commands from the starting save in:
  - the real lab;
  - the ideal lab;
  - the real lab with one preset member off at a time.
- The differences are each reason's share; what is left is the interaction. The report then names each reason with
  its size.

## 7. Presets

| Preset | Knobs off | For |
|---|---|---|
| Textbook ideal | S1–S3 ideal, V1–V3, H1, H2, H5, H7–H9, K2, K3 no barrier, K4–K6, M1 well mixed, M4, M5, M7, W1, I1 truth; K1 instant for dissolution and precipitation | the textbook's number |
| No losses | H1, H2, H7, H8, H9, M4, M5 | q = m c ΔT holds (the gas a heated vessel expels still leaves: say so) |
| Ideal solution | S1, S2, S3, K6 | Raoult, Henry, Ksp in concentrations (a shadow lab for side by side) |
| Instant equilibrium | K1 instant for every reversible rated reaction, K2, K3 no barrier, M1 | the thermodynamic end state at once |
| Closed system | M4, M5 | no exchange with the room's air |
| Perfect instruments | I1 | the truth on every dial (Stage 405: `perfect_instruments`, I1a–f) |
| Reversible mechanics | W1, W2 | Boyle; isothermal work |
| Isothermal | H6 at the room's temperature | equilibria at a fixed temperature |

The panel lists a preset's members and lets the student switch one back on.

## 8. How a knob is set

- **Bench JSON:**
  - `"knobs": {...}` at the bench level, and an item's `"knobs"` override;
  - `"areas": [{"at", "size", "knobs"}]`;
  - `"shadows": [{"name", "preset"}]`.
  - Refused with a reason: an unknown knob, or a model knob on an item or area.
- **Commands:** `knob` (item, area or bench), `shadow`, `unshadow`. Refused with a reason for an open-only knob while
  a vessel is sealed, or a build-only knob after build.
- **Tutorial:** its bench carries the knobs. A report's `ideal` may name a shadow and an expression in place of a
  typed number.
- **Screen:** a "theory" panel, an overlay off the grid (memory: only overlays are flat). It lists presets and knobs,
  has an area brush over the bench's squares, and shows each reading's shadow value beside it.
- **C API:** nothing new for knobs, which are commands. Drawing a shadow's bench goes through the existing
  `cg_ui_frame` and draw list.

## 9. Tests

- **Each knob alone.** One lab case per knob, checking the closed form the knob makes exact:
  - S1 ideal: the solvent's activity is 1 − Σm/55.51.
  - H1 off: the column's energy is constant to a quantum over an hour.
  - H6: the bath's energy equals −ΔH ξ.
  - M4 and M5 off: an open beaker's water is constant.

  Each case also checks that the knob set explicitly "on" digests as no knob at all.
- **Knob-aware invariants with self-tests.**
  - L1 fires on γ ≠ 1 under ideal liquids. P1 fires on an instant reaction left off its equilibrium and not on an
    inert one. E1 fires on exchange at a mouth whose cell says M4 is off.
  - A new **K0**: an off process moves nothing. It reads `StepFlows`' per-process sums, `sim.hpp:40-47`.
- **Sampled combinations.**
  - The core's sweeps (`native/tests/test_sweeps.cpp:264`, `CHEM_SWEEP_WORLDS`) get a random knob mask per world and
    per cell, and a random variant table.
  - The lab gets a strength-2 covering array over the 30-odd knobs (about 25 rows), each row a short play on a bench
    chosen by the seed. It is split into ctest parts to keep the fast tier.
  - The same rows with each knob switched mid-run, saved and loaded across the switch. This catches stale memos and
    D2.
- **Determinism.** D1 per preset; D2 with knobs, areas and a shadow; new session records per preset. Old records are
  not re-recorded.
- **Metamorphic.** Each "off" equals the limit of its parameter (H1 off ≈ `loss` × 1e-9; K2 off ≈ a huge
  dissipation). This proves the off branch is the limit and not a different model.

## 10. Open

1. **Per-vessel model knobs.** They would need T2 to book a "relabelling" entropy at a crossing, which has no clean
   form. They are not offered; a shadow lab replaces them. Confirm with the user.
2. **H2 off moves every heater's edge.** Spirit, Bunsen, hotplate and mantle must all follow one rule.
3. **V1 off and mercury:** exempt mercury (recommended), or force the thermometer to the truth. (Settled, Stage 370: neither.)
4. **K1 instant on decompositions.** Malachite would decompose at once at its Ellingham temperature. The preset must
   name which reactions it makes instant.
5. **The step's guide under presets.** The converge scenarios (`data/converge/`) need a run under each preset before
   that preset ships.
6. **Per-step derived state.** `bubbling_` (`sim.cpp:539,773`) is not saved. D2 must be checked under K5.
7. **Questions for the user:**
   - Should a shadow lab be drawn as a second bench, at twice the GPU cost for its area, or shown only as readouts
     and plots?
   - Should presets be fixed, or may an editor-made bench define its own?
