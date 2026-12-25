# Separation in a field: gravity, the centrifuge and entropy (T-SEP)

**Stage:** 418 (2026-12-12), docs only. The user asked for the track and approved it on 2026-12-12. Each stage's
scope is still the user's when it is taken. Requirements: `REQUIREMENTS.md`, R-SEP-1 to R-SEP-8 (source U7).
Stages: `ROADMAP.md`, T-SEP-0 to T-SEP-14.

## 1. The ask

The user, 2026-12-12:

> I want to add the effects of gravity and acceleration on liquid/gas separation and equilibrium with entropy. This
> will include allowing liquids in a layer to realistically separate into two layers of different densities given
> enough time (with a gradient between them, which might get smaller until it reaches stability/equilibrium), and
> those layers in turn may split again into more layers. This should also include a new type of equipment:
> centrifuge, which should help either accelerate the separation process or just allow separation which wouldn't
> have been possible otherwise. [...] first/second/third year density settling experiments (either under natural
> gravity or in a centrifuge) will be possible.

On the first draft, which said a true solution does not unmix at 1 g by any amount a bench instrument reads:

> But even true solutions like you mentioned (salt water, ethanol and water) can become slightly separated in density
> with a strong enough gravitational field, it's a continuous concentration gradient, but still a sort of density
> separation. That's what I'm talking about, and that should be simulated correctly.

**The user's decisions** (2026-12-12):
1. **The ultracentrifuge** is in the track, last among the liquid stages.
2. **Gas layers** are planned as the final stage, approved separately.
3. **One general law at every field**, no threshold. Records that move are re-made with their evidence.
4. **Order:** the bench centrifuge first, then the true solutions' gradient, then the dispersions (banding, size
   classes, emulsions).
5. **A continuous gradient is a profile inside a layer**, split into cells where it is strong.
6. **Volumes that mix** (excess and concentration-dependent volumes) is a stage of its own, before the gradient.

## 2. What the game holds (main at abf85c47)

- **A vessel is a column.** A top cell (its wall, all its gas, its uppermost liquid) sits over up to 32 layer cells
  (GAME_SPEC §6, "Vertical dimension"; `native/core/src/strata.cpp`, `Simulation::stratify`). The column has:
  - overturn by density;
  - Linden's stirred mixing;
  - a pour's entrainment;
  - Fick and Nernst–Planck exchange between layers (`diffusion_moves`);
  - liquid species crossing by activity (`liquids_cross`);
  - liquids that do not mix, which part in one step (Stage 99).
- **A uniform solution is one layer.** Layers merge below `MERGE_BELOW` (1e-4 of mass share) and split only on a step
  already there, so a drift between layers alone never acts on a uniform solution.
- **g is a constant** in each file that reads it (about 60 places). No vessel has an acceleration of its own.
- **Volumes mix ideally.** `liquid_density` and `cell_liquid_volume` (`native/core/src/thermo.cpp`) sum each species'
  own molar volume. A dissolved species keeps one apparent molar volume (§20, low confidence). Excess volume was an
  idea (T-AP-3).
- **Layers carry no head.** `potential_over` already puts a condensed species' v(p − kp²/2) into μ at a cell's
  pressure. V2, compressibility, is Stage 413.
- **No potential energy is booked inside a column** (§20 `no_gravitational_energy`). Gravity's reservoir and its
  booking of a fall (`Fell`, Stage 98) exist for tubes and conduits only, with invariant Z1.
- **Solids sink in one step on main.** Stage 316 (the flocs) brings a Kynch settling column:
  - `Simulation::settle` with Godunov's flux;
  - `CellMeta::settling`, a law the lab sets each step;
  - `lab/flocs.hpp`;
  - the haze drawn by height.
- **What is missing:**
  - a rack or a centrifuge, or any device holding more than one vessel;
  - drops of one liquid in another (an emulsion);
  - gas with any structure in a vessel.

## 3. The physics: one law

**Equilibrium.** In a field of potential ψ, each species i at rest has one total potential down the column:

    μ_i(T, P, x) + M_i ψ = constant,   dP = ρ a dz (the head)

- ψ is −g z under gravity, and −ω²r²/2 in a swing bucket.
- Taken with the head, a species' drift is set by its buoyant mass, M_i − v̄_i ρ, with v̄_i its real partial molar
  volume.
- This is gravity's order against the entropy of mixing. Its rest state is the sedimentation equilibrium. Its
  transient is Mason and Weaver's at 1 g, and Lamm's in a centrifuge.

**Transport.** Each species moves down the gradient of its own total potential, its activity included. Between two
layers:

    flux_i = D_i/dz [B(−Φ_i) c_upper − B(Φ_i) c_lower],   Φ_i = Δ ln γ_i + (M_i − v̄_i ρ) a dz / RT

- B is the Bernoulli function, as in Scharfetter and Gummel's fitting.
- The discrete rest state is then exactly the thermodynamic one, and it is stable at any step's length.
- B(0) = 1 exactly, so with no field the flux is today's.
- Ions keep Nernst–Planck's zero current. A salt sediments as a whole. The field that holds its ions together, the
  sedimentation (Tolman) potential, is real, and electrodes read it.
- Multicomponent diffusion's cross terms (Maxwell–Stefan's off-diagonal) are neglected, and declared.

**How large** (from the law; each figure is checked at its stage):

| Case | Size of the gradient at equilibrium |
|---|---|
| NaCl over 10 cm at 1 g | about 1e-5 |
| 1 M NaCl over 5 cm at 4,000 g | about 1.7 %, reached in about 19 days |
| Sucrose, same tube and field | about 10 %, in about 8 weeks |
| CsCl, same tube and field | stronger again |
| Ethanol in water | rises (its buoyant mass is negative) |

- Days and weeks are seconds at the clock's 1e6×.
- An ultracentrifuge, about 100,000 g over a 1 cm cell, reaches equilibrium in a day.
- An Abbe refractometer (1e-4 of index) reads the bench centrifuge's NaCl gradient, just.

**The same law at every size:**
- **Grains and flocs:** Stage 316's Kynch settling, a sharp front.
- **Drops of a second liquid:** an emulsion zone that shrinks to a boundary.
- **A sol's particles:** an atmosphere millimetres high at 1 g that never settles, and a pellet in a centrifuge.
  This is the separation that is "not possible otherwise".
- **Dissolved matter:** the continuous gradient above.

**Holding the gradient (decision 5).**
- **What a layer holds.** Each layer keeps its whole-number amounts and its chemistry on its mean, as today. It also
  carries, derived, each species' profile about that mean.
- **The profile.** It is the closed form of Mason and Weaver's first mode, from the layer's field, its height and its
  age since it was last mixed:
  - at rest its shape goes as exp(Φ z/h);
  - on the way there it relaxes at λ₁ = D(π²/h² + Φ²/4h²).
- **Who reads it.** Instruments, samples and the picture read the profile by height. The fluxes between layers read
  its ends, so cells and profiles agree.
- **Splitting.** Where a layer's contrast passes `SPLIT_ABOVE`, the layer splits along the profile's integral, every
  quantum kept. A resolved column in a field merges no layers by likeness.
- **Cost.** At 1 g this costs almost nothing and is exact. In a centrifuge it becomes real cells, at most 32.
- **What it relaxes.** GAME_SPEC Principle 8 ("a container is one well-mixed cell") is relaxed for readings only, and
  the relaxation is declared in §20. This is Stage 112's profile across a split vessel, taken down a column.

## 4. Reused, not rebuilt

- **The column:**
  - `stratify`, `find_columns`, overturn, split and merge;
  - `diffusion_moves` and `liquids_cross`, where the drift goes.
- **The thermodynamics:**
  - `potential_over` for the head;
  - NRTL (Stage 108) and Pitzer (Stage 321) for ln γ;
  - `entropy` and `affinity` (`thermo.hpp`) for T2.
- **Stage 316's settling:**
  - `Simulation::settle`, `CellMeta::settling`, `World::set_settling`, `lay_solids`;
  - `lab/flocs.hpp`;
  - `ItemView::held_by_height` and the shader's `held_at()`.
- **Gravity's reservoir and Stage 98's `Fell`** (`native/core/src/tube.cpp`), with Z1.
- **Kinds as table entries** (`native/game/src/kinds.cpp`, `KindDef::step` and `commands`; `ui_kinds.cpp`):
  - the spectrophotometer is the pattern for a device a vessel stands in;
  - the bell jar is the pattern for a closed chamber over several things;
  - `stands_in` and `Place::In` already relate several things to one.
- **The knob M7 `mixing.settling`** stays settling's off-limit.

## 5. Before the track, and the peers' notes (2026-12-12)

**Order of landing:**
- **Stage 316 lands first.** On main a centrifuge has nothing to do.
- **Stage 411 lands before T-SEP-1.** Both edit the Rayleigh number in `native/game/src/walls.cpp`. Chem's note:
  411's `layer_drive` reads the mixture's expansion through `cell_liquid_at`, so T-SEP-5's change to a mixture's
  density moves it too, and the walls' tests want a look there.
- **Stage 413 (V2) lands before T-SEP-6.** Knob's note: with V2 off, each liquid keeps a thousandth of its
  compressibility and its density at 25 °C, as V1 does. A density-driven knob of this track reads densities through
  that idealised table, never the raw rows.

**Knobs:**
- New knobs go at the end of `data/knobs.json` and the `Knob` enum (their indices are positional).
- A knob's group comes from its code's letter.
- A change to a preset means measuring shares again.

## 6. The stages

| Label | What | Size | Digests | Needs |
|---|---|---|---|---|
| T-SEP-0 | This document, the requirements, the roadmap's track. **Done: Stage 418** | S | Bit | — |
| T-SEP-1 | The field as a parameter. **Done: Stage 420** (the lab's readers with Stage 468) | S | Bit | 411 (the walls' reader) |
| T-SEP-2 | Holders: a rack, centrifuge tubes. **Done: Stage 423** | M | Bit | — |
| T-SEP-3 | The bench centrifuge. **Done: Stage 468** | L | Bit for old records | 316, T-SEP-1, T-SEP-2 |
| T-SEP-4 | A column read by height; the first experiment. **Partly: Stage 474 (a draw at a height, the refractometer, the density meter, `settle_or_spin`), Stage 522 (turbidity in a cuvette, a cloud's top on the marks); left: the fractionator, the pycnometer** | M | new records | T-SEP-3 |
| T-SEP-5 | Volumes that mix. **Done: Stage 427** | M | Δ, beyond resolution: approval | — |
| T-SEP-6 | The head in layers. **Done: Stage 428** | M–L | Δ, within resolution expected | 413 |
| T-SEP-7 | A column's potential energy in the ledger. **Done: Stage 426** | M | Δ, layered records, within resolution | T-SEP-1 |
| T-SEP-8 | The solution's gradient. **Done: Stages 444, 452, 508 (the measured CsCl gate), 558 (the experiments)**; `mixing.brownian` with T-SEP-11 | L | Δ, about 1e-5 everywhere; new records | T-SEP-5, 6, 7 |
| T-SEP-9 | The column drawn graded. **Partly: Stage 455 (the colour), Stage 460 (the view's rays bent); left: a laser through a graded column** | M | Bit (pictures move) | T-SEP-8 |
| T-SEP-10 | The ultracentrifuge. **Done: Stages 508, 546** (interference optics left out) | L | new records | T-SEP-8, 9 |
| T-SEP-11 | Floating and banding. **Partly: Stage 485; left: a sol's atmosphere (the Brownian counter-flux, `mixing.brownian`, `atmosphere`)** | S–M | Δ, light grains | 316, T-SEP-8 |
| T-SEP-12 | Size classes. **Done: Stages 509, 513, 522** | M–L | Δ, mixed suspensions | 316 |
| T-SEP-13 | Two liquids part in time: emulsions. **Done: Stages 560, 569, 572, 581, 605, 623** | L | Δ, immiscible records | 316, T-SEP-9 |
| T-SEP-14 | Gas layers (approved separately). **Open** | L–XL | Δ, every vessel with gas | T-SEP-7 |

**T-SEP-1, the field (Bit).**
- **The constant.** One `chem` constant for standard gravity; a ctest lint allows no `9.80665` elsewhere.
- **Where the field lives.** A column's top carries `a0` and `w2`, a field a(depth) = a0 + w2·depth.
  `World::set_field(top, a0, w2)` is set by the lab before each step and derived, as 316's `meta.settling` is. The
  default is `a0 = g`, `w2 = 0`.
- **Per-column readers take it:**
  - `strata.cpp`: the stirrer's and the jet's work, the sideways overturn;
  - `sim.cpp`: bubbles stirring;
  - `circuit.cpp`: Grashof at an electrode;
  - `walls.cpp`: Rayleigh;
  - 316's `lifting_w` and the floc laws.
- **World-level readers keep the standard:** `closure.cpp`, `tube.cpp`, `conduit.cpp`, streams, drops, rivulets,
  flames. A vessel in a holder takes no conduit or tube.
- **Bit.** Each expression keeps its shape (`-ffp-contract=off`).
- **Test.** At 2 g a stirrer's work per m³ doubles.

**T-SEP-2, holders (Bit).**
- **The relation "a device holds N vessels":** `Item::held_by`, `Item::held_at`, `KindDef::places`. A rack leaves its
  vessels on the bench (Stage 423); a closed device holds them in a new `Place::Held`, with the centrifuge (T-SEP-3).
- **The new things:** a `tube_rack`, and centrifuge tubes (15 and 50 mL conical, screw caps; sourced as `test_tube`).
- **Commands:** `load` and `unload`.
- **Everything a new kind touches:** declared state, the schema (`make schema`), the palette, `about.json`, the
  accessibility tree, the kinds lint.

**T-SEP-3, the bench centrifuge.**
- **The rotor.** A swing bucket from `data/centrifuges.json`: its radius, most rpm, places, ramps, windage and
  cooling, each from a maker's manual.
- **Its field.**
  - rpm(t) is a closed form: ramp, run, brake.
  - Its `step` sets each held column's field from the step's mean ω², computed with `chem::portable`:
    a0 = g cos θ + ω²R sin θ, w2 = ω² sin² θ.
  - The ramps' and the run's ends are step events.
- **Settling at any field.**
  - The floc laws take the acceleration, and `settle` scales each interface by its depth.
  - The flux is tabulated once a call. Where the fastest fall passes the depth within a step, the column goes to
    its end state (`lay_solids`).
  - A capped tube settles too: 316's `!pressed` is lifted.
- **What a person meets.**
  - The lid locks while it turns.
  - An unbalanced load warns, shakes and trips the cut-out (warn, never refuse).
  - Windage warms the tubes unless the rotor is cooled; the work comes from the mains.
- **On the screen.**
  - A spectral body.
  - rpm, ×g and the time left in its panel.
  - A rig word, `spin`.
  - Conditions `spinning` and `rpm`.
- **Declared.**
  - A swing bucket only.
  - No Coriolis stirring on the ramps.
  - `no_gravitational_energy` reworded until T-SEP-7.
- **Knob:** windage off.

**T-SEP-4, a column read by height.**
- **Sampling at a height.**
  - A pipette or syringe draws from a chosen depth.
  - A tube pierced at its foot drips fractions into a rack: a gradient fractionator.
- **Instruments:**
  - an Abbe refractometer, its index from the table's indices, resolution about 1e-4;
  - a density meter (an oscillating U-tube);
  - a pycnometer;
  - turbidity at the spectrophotometer's beam;
  - a boundary's level against the graduations.
- **The notebook** plots against time and height.
- **Experiment.** Year 1, `settle_or_spin`: a precipitate left to settle against the same tube spun; decanting; the
  supernatant tested.

**T-SEP-5, volumes that mix.**
- **Pairs of liquids.** Redlich–Kister excess volume per NRTL pair: ethanol and water contract by 3.5 %; acetone and
  water.
- **Solutes.** An apparent molar volume that varies with concentration: Masson's √c, or Pitzer's volumetric terms
  where they are measured.
- **One model.** Partial molar volumes are derived from it, so `liquid_density`, the drift's v̄ and `potential_over`
  agree.
- **Knob.** A V knob, off: ideal volumes, as today.
- **Gates at the sources' conditions** (candidates, read and verified at the stage): ethanol–water densities (the
  alcoholometric tables); NaCl, CsCl and sucrose solutions' densities.
- **Records move beyond resolution.** Densities and volumes move in every record with mixed liquids or strong
  solutions. The before-and-after table goes to the user first.
- **Experiment.** Year 2/3, `partial_molar_volume`: ethanol and water by pycnometer.

**T-SEP-6, the head in layers.**
- **A layer's pressure** is its head under the top's, with P2 restated for a column. μ reads it through
  `potential_over`, with V2's compressibility.
- **How large.** A tube's foot is at about 20 bar at 4,000 g; a cell's is at about 100 bar at 100,000 g. Gas
  solubility, boiling and equilibria at depth follow.
- **Knob.** Off: one pressure down a column.

**T-SEP-7, a column's potential energy.**
- **The bracket.** `stratify(col)` takes the column's potential energy on entry and before `size_vessel`. The
  difference is one `transfer` on gravity's edge (`Fell`'s pattern), shared by heat capacity among the layers that
  changed.
- **Every world** has the reservoir. Z1 is widened, with its self-test.
- **What it lifts:** `no_gravitational_energy` inside a column, and `stirring_column_mixing`'s unbooked energy.
- **Why it comes first.** T2 needs it once a field orders dissolved matter.

**T-SEP-8, the solution's gradient.**
- **The drift.**
  - Its form is §3's. It goes into `diffusion_moves` and `liquids_cross`.
  - The half-way cap becomes half-way to the rest state.
  - B is a series near 0, from the core's own `exp`.
- **Profiles inside layers.**
  - Each layer carries a profile and its age: declared state, saved.
  - Samples and instruments read the profile by height.
  - A layer splits where its contrast passes `SPLIT_ABOVE`.
- **The sedimentation potential** between electrodes at a column's top and foot.
- **New §18 invariants,** each with a self-test on a corrupted trace:
  - at rest, μ_i + M_i ψ is uniform down a column, within resolution;
  - a profile integrates to its layer's amounts exactly.
- **Knobs:**
  - `mixing.sedimentation`: off, no pull on dissolved matter;
  - `mixing.brownian`: off, everything settles.
- **Gates:**
  - Mason and Weaver's closed form;
  - Svedberg's and Lamm's limits;
  - a measured salt gradient at its source's conditions (CsCl's equilibrium gradients, Ifft, Voet and Vinograd 1961,
    a candidate).
- **Records.** Every column moves by about 1e-5. Re-made within resolution, with the table in the TDD.
- **Experiments:**
  - Year 2, `spin_a_solution`: sucrose or CsCl spun for simulated weeks, fractionated, each fraction on the
    refractometer, ln c against r².
  - Year 2, `ethanol_rises`: the same with ethanol in water.
  - Both are Stage 558 (`docs/TDD_558_SPUN_SOLUTIONS.md`): sucrose four days at 50,000 rpm, ethanol ten, drops drawn by
    height in place of fractions.

**T-SEP-9, the column drawn graded.**
- **Bands** blend by the layers' profiles. A boundary between liquids that do not mix stays a step.
- **The index gradient** bends rays: a laser through a spun tube deflects, and a mirage shows over a gradient.
- **Where:** `optics_pixel.glsl` (`band_in`), the truth tracer (`optics_reference.cpp`), the pass's budgets.
- **What moves.** Pictures move; digests do not.
- **What it lifts:** `picture_liquids_that`.

**T-SEP-10, the ultracentrifuge.** Part 1 is Stage 508 (`docs/TDD_508_ULTRACENTRIFUGE.md`): the rotor, caesium chloride,
`isopycnic`. Part 2 is Stage 546 (`docs/TDD_546_SCANNED_WHILE_IT_SPINS.md`): an analytical ultracentrifuge's absorbance
scan, haemoglobin (the user's choice, in place of serum albumin: it is seen), `sedimentation_velocity` and
`sedimentation_equilibrium`. Interference optics are left out.
- **The rotor.** A second row, about 100,000 g, in vacuum, refrigerated.
- **The scan.** Absorbance and interference against radius, read by the device.
- **Data:**
  - caesium (a new element) and CsCl;
  - a protein as a particle with its sourced s, D and v̄ (bovine serum albumin, a candidate).
- **A spreading boundary** rides the profile and the split rule. Aged edges between layers are T-CORE-11's.
- **Experiments, Year 3:**
  - `sedimentation_velocity`: s and D give M;
  - `sedimentation_equilibrium`: ln c against r²;
  - `isopycnic`: a self-forming CsCl gradient, beads banding.

**T-SEP-11, floating and banding.**
- **Lighter grains** rise by the law, not at once. Lumps such as ice stay whole, so the ice records stand.
- **The flux's direction** at each interface comes from the local density, so a bead stops at its isopycnic height.
- **A sol's atmosphere** comes from the Brownian counter-flux.
- **Experiments:**
  - Year 1, `density_column`: beads in layered salt solutions;
  - Year 3, `atmosphere`: Perrin's profile, and Boltzmann's constant from its scale height.

**T-SEP-12, size classes.**
- **Classes.** Several per solid per column, by donor-cell upwind per class, in a fixed order.
- **What it lifts:** "grains of two sizes settle as one".
- **Experiments, Year 2:**
  - `size_by_settling`: a size distribution from turbidity against time;
  - `batch_settling`: the settling curve at several loadings;
  - `spin_law`: clearing time against ω²r.
- **Built:** Stages 509, 513 and 522.

**T-SEP-13, two liquids part in time.**
- **The dispersed phase.** A two-liquid cell keeps it, and its drops cross interfaces by the Kynch flux, on 316's
  Godunov core as a template. The lab's drop law gives:
  - the size from the stirring power;
  - Hadamard and Rybczynski's fall;
  - hindered rise;
  - coalescence.
- **What is new:**
  - the zone drawn as a cloud by height;
  - shaking a stoppered vessel;
  - a separating funnel with a burette-like tap;
  - the pairs' interfacial tensions.
- **Knob.** `mixing.parting`, off: two liquids part at once, as today.
- **What it lifts:** `liquids_that_do`'s "never a cloudy emulsion".
- **Experiment.** Year 1, `emulsion`: shake it, time the clearing, spin it.
- **Built:** part 1, Stage 560 (shaken and parted by hand); part 2, Stage 569 (the separating funnel); part 3, Stage 572
  (extraction: iodine shared between water and cyclohexane); part 4, Stage 581 (one spun: `emulsion`'s capped tubes, one spun
  at 3000 rpm, clear before full speed); part 5, Stage 605 (soap: sodium dodecyl sulfate lowers the tension and holds
  its drops apart by DLVO's film, so a cream stands at 1 g; salt or a rotor breaks it: `soap`); part 6, Stage 623 (the
  triiodide's share: iodide holds iodine in the water, so less goes to the oil; `triiodide`, the distribution method).
- **Risk.** T-ORG-4 changes `liquids_of` under it.

**T-SEP-14, gas layers** (approved separately).
- **What it is.** The headspace as stacked gas cells, with overturn, diffusion and the barometric term, so a heavy
  gas pools.
- **The design check's caution.**
  - "Layers hold no gas" is structural: the closure's one gas node a vessel, P2, V3, E1 at the mouth.
  - Its size is L–XL.
  - The barometric term is small on a bench: CO2's scale height is kilometres at 1 g and about a metre at 4,000 g.
- **Why it is planned.** The user chose to plan it. Its scope is approved when taken. Stage 382's Open items (the
  headspace's profile, a plume that sinks) meet it.
- **Taken by Torch** (the inbox, 2026-12-22: gas layers joined the plumes track, as its P3 after P1 = Stage 706 and P2).
- **Built: Stage 753** (P3; the inbox's q286, on the user's behalf: one cell with a profile by height, not stacked
  cells): a vessel's own gases lie as a layer at their end, read at its mouth; a jar tipped over a beaker pours into it.
- **A finding for it** (Stage 706, 2026-12-22). A wet vessel's mouth has no buoyant exchange (`lab_vessels.cpp`'s
  `dry`: none while a liquid lies under its gas), so a gas over a liquid leaves by diffusion alone: a 250 mL beaker at
  36 % hydrogen over a gram of water sends 1 mL/s, where dry it sends 42 mL/s (Epstein's exchange) and empties in about
  two seconds, as it should. A gas made in a liquid (magnesium in acid, a carbonate in acid) is wet. P3 looks at it with
  the layers (a kernel change: records move, ASan before its land).
  **Done in Stage 721** (P2; the user, 2026-12-22: "narrow the wet vessel rule as recommended"): a wet vessel's other
  gases cross its mouth by buoyancy, its liquids' own vapours keep to diffusion (`Edge::damped`). P3 keeps the layers.

## 7. What every stage keeps

- **REDESIGN §3:**
  - whole-number conservation through the three primitives;
  - the same bits everywhere (`chem::portable`, the core's `exp`, fixed orders, a fixed most of rounds);
  - what each process moved;
  - every knob's off a limit;
  - ids kept;
  - `LabView` whole.
- **Every new process is a knob,** and every new law a §18 invariant with a self-test.
- **Every fetched number** has its `docs/DATA_SOURCES.md` row, its `data/sources.json` entry and a gate test at its
  source's conditions. The sources named here are candidates, read and verified at their stage.
- **Pictures** are closed forms of simulated time, smooth under a sweep (a time-series test before a look). What
  takes space is a spectral body.
- **100x.** A spinning rotor never holds steps short. Resolved columns are bounded at 32 layers. Each stage reports
  its experiments' pace.

## 8. Related ideas (not stages)

- **Rotors and tilted tubes:**
  - a fixed-angle rotor;
  - the Boycott effect, settling faster in a tilted tube.
- **Floating instruments:**
  - a hydrometer;
  - floats, a Cartesian diver.
- **Gradients that move on their own:**
  - an unstable interface overturning in plumes;
  - salt fingers;
  - the Soret effect, a gradient from heat. A thermal "field" rides T-SEP-8's law.
- **Bubbles and emulsions that last:**
  - bubbles as a dispersed phase: foam, degassing in a centrifuge;
  - a surfactant, so an emulsion lasts until it is spun (cream from milk): built for a soap, Stage 605; milk's proteins to come.
- **Optics of colloids:** Tyndall and Mie scattering for sols (T-Y1-5).
- **Separations that follow:**
  - partition and extraction across a boundary (T-ORG-5);
  - spin columns and ultrafiltration (T-Y1-3's membrane).
- **Tolman's experiment:** an electrolyte's EMF when a rotor stops suddenly.

## 9. Where the track stands (handover, 2026-12-22)

Stages 697 (the blend time's part 2) and 704 (a split vessel's levelling lands by density, the sides row of Stage 695's
walk); then part 3, Sep's again (the inbox, 2026-12-22). Landed: T-SEP-0 to 13 (with T-SEP-12's and
13's parts), T-SEP-15 parts 1 and 2. Left: T-SEP-14 (to Torch), T-SEP-15 part 3 (Sep), T-SEP-16 (unowned).

### 9.1 T-SEP-15 part 3: the fresh layer drawn in time (Sep, next)

- **What**: what comes into a vessel is drawn arriving and fading into the bulk over the time it really takes, not at
  once: a pour's or a burette's stream as a streak that fades as the stirred vessel blends (its law: Stage 697,
  `blend_seconds`, the trace's `Blended` rows give each step's time and share); the starch's blue coming and going in
  triiodide; an indicator's colour change at the drop. The look at its sign-off was asked by q115 (A).
- **What the kernel gives**: a layer that stands (a gentle pour's, Stage 47) blends by Stage 697's law and is a layer
  until it is one. What a burette's drop or a stream brings mixes at once by its own landing (Stage 51; Stage 697's TDD
  §3: a rule landing it as a layer was tried and changed nothing), so a streak for it is the screen's: a closed form of
  the step's arrival (Stage 666's `Flowing::arriving`) and the vessel's blend time, as SM1 asks (nothing at once).
- **Readings** stay the whole vessel's (q176 A); a probe in its own layer is T-SEP-16.

### 9.2 T-SEP-14: gas layers (to Torch)

Torch's five questions, answered from a read-only survey of the code at 4f4132f9a (line numbers of that commit). Torch
writes the outflow design (extending `lab::cloud::Source`); its review was Sep's, now the inbox's to place.

Source of Q2: a read-only survey of stage-666 at 4f4132f9a (2026-12-22). Line numbers are of that commit.

#### Q1. Layers: a profile or cells
- Recommendation: cells (a stack of gas cells over the top liquid, joined by column edges), overturn by density,
  diffusion between them, not T-SEP-8's in-layer profile.
- Why the profile was ruled out here: T-SEP-8's profile is the closed form of a *field-driven* gradient (Mason-Weaver).
  For a gas at 1 g that gradient is nothing (CO2's scale height is kilometres; about a metre at 4,000 g). What a bench
  shows is a *history*: a heavy gas poured or made under air pools and stays as a step, then diffuses. A step that
  came from a pour is not any closed form of the layer's field and age. It is the immiscible liquids' case with
  diffusion, which the column already holds as cells.
- Not known: how many cells; whether a "pooled" cell can be one cell with a moving boundary (as strata's layers).

#### Q2. Paths that assume one mixed headspace (survey)
1. Mouth exchange: lab_vessels.cpp set_exchanges 2095 (liquid rule 2133-2156, MOUTH_SPECK 2093; density of the whole
   cell 2157/2211; walls.cpp exchange_flow 539-546 returns 0 for a gas heavier than the room; exchange_left 548).
   sim.cpp exchange_gases 2797-2889 (whole-cell mole fractions). lab_views.cpp cloud_into 1289 max(out_g,0), 1375,
   1380 drop inward flow.
2. Liquid surface: sim.cpp project 3499 (fast equilibria with all the gas); boiled steam into the top cell
   (sim.cpp 4356-4363, strata.cpp 2106-2111); strata.cpp 3681 surface film; sim.cpp guide_after 5456-5470;
   deposit_on_walls 2910 (all wall faces on one gas cell).
3. Diffusion: Edge::exchange from glass::Vessel::mouth_path (glassware.cpp 500), Stefan's integral surface-to-brim:
   the headspace's length is already a diffusion path though its gas is mixed.
4. Tubing: closure.cpp parts[0] the one gas part (32-55); stands_at 422-523 offers gas at any port height; gas
   properties 1515-1560; conduit.cpp gas_rate 464 (fine if fed the right cell); lab_tubing.cpp 68; strata.cpp
   touch_ports ~4461 (liquid spans only).
5. Pours: lab_pouring.cpp 74, sim.cpp drain_liquids 2334 (no gas ever poured); 3557 an inverted vessel keeps its gas,
   set_exchanges does not read `inverted`; sim.cpp fill 4122 and equalize 4466 push gas at the mean composition.
   §20 "no air coming in against the liquid".
6. Invariants: P2 invariants.cpp 2059, V3 1310 (world.cpp sealed_cells 76), E1 1709, T1 ~1012 (column-edge gas
   exemption); strata.cpp size_vessel 3476 (parts[0] takes the free volume).
7. Column: world.hpp 333-343 (layers hold no gas), sim.hpp 719-721, strata.cpp find_columns 837, stratify 2106-2127
   (close_up excludes gas); lab.cpp 777 refuses a save with gas in a layer.
8. Readouts and the plume: cloud.hpp 47-79 (one x_mouth), lab_views.cpp cloud_into 1248-1400 and 1303-1308 (swap
   counts all the gas), cloud.cpp 503-514 (heavy gas faded, a sinking plume not drawn), lab_views.cpp 734, 760-765.
9. Optics: optics_scene.cpp GAS_ROW 1911-1921; optics_pixel.glsl gas_cm 1728, gas_depth 3064; ui_flat.cpp 399;
   §20 "headspace drawn uniform".
- Knobs: none for gas mixing (M1 is liquids; M4/M5 mouth diffusion and buoyancy). §20 lines that say it: iodine's
  "one mixture", gas colour, Henry "at once", buoyancy only for a gas lighter than the room. No barometric term,
  no gas weight in any head.

#### Q3. Benches and records that should move (not traced: to be measured at the stage)
- Every open vessel making or holding a gas heavier than air: CO2 (fizz, neutralisation of a carbonate, limewater),
  iodine vapour (iodine, cold_finger, cold_flask), bromine/NO2 if any. And every vessel with liquid once the liquid
  rule changes (its mouth exchange). Expect: evaporation records (heating_curve, boiling, specific_heat baths) move if
  a saturated bottom cell under drier top cells changes the rate; tubing benches move where a port is high.
- Not known: which records move beyond resolution. Method: the stage's walk with the knob off must be bit-identical.

#### Q4. The 2026-12-01 choice (a vessel holding liquid keeps to diffusion)
- Why it was made: one mixed cell held at saturation is humid and light, so buoyancy would pump vapour out as if the
  whole headspace were saturated to the brim.
- With layers: it no longer has to stand. The gas next to the liquid is saturated; the top cell at the mouth need
  not be. The mouth's buoyant exchange can read the top cell's density, and the liquid's evaporation goes by
  diffusion through the cells. So the rule becomes "the bottom cell is saturated", not "no buoyancy". Re-decide it
  at the stage with the evaporation records (Q3).

#### Q5. Sources (candidates, none read or verified for this; each needs a DATA_SOURCES row and a gate at its stage)
- Exchange through an opening: Epstein (1988), already used for the mouth.
- Filling and emptying boxes, entrainment: Baines & Turner (1969) "Turbulent buoyant convection from a source in a
  confined region"; Linden, Lane-Serff & Smeed (1990) "Emptying filling boxes".
- A heavy gas leaving a tilted or open container (lock-exchange gravity currents): Benjamin (1968); Shin, Dalziel &
  Linden (2004) "Gravity currents produced by lock exchange".
- Dense gas dispersion: Britter & McQuaid (1988) workbook.
- Not known: a source measured on bench glassware (a beaker of CO2 tipped); likely none, so a closed form held to a
  gravity-current law.
