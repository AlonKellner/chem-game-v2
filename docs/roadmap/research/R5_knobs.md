> **Research notes, Stage 141 (2026-12-02).** Gathered by a research agent for the roadmap set (`../README.md`) and kept
> as written: not reviewed line by line. Claims marked [unverified] or (verify) were not confirmed at their source;
> nothing here enters `data/` until its row is verified (`docs/DATA_SOURCES.md`). File:line references are to main at
> e4a9352 (GAME_SPEC 0.137.1).

# R5: Feature knobs, a complete catalogue and a design

Research for the design document on feature knobs. Read-only survey of the worktree
`.claude/worktrees/stage-139` (main at e4a9352, GAME_SPEC 0.137.1). Every `file:line` is relative to that root.
Nothing was built or run. Lines marked **(verify)** are inferences I did not confirm in code.

The user's requirement (2026-12-02): "Configurable feature knobs, all on by default, but can be simulated in
isolation if configured to do so. Some knobs may be configurable to specific vessels or areas on screen, to allow
your suggested 'theory vs reality' view, and side-by-side runs."

---

## 0. Findings that shape the design

1. **Three kinds of knob, and they need different scopes.**
   - *Model knobs* change what a state *means*: the functions from a cell's state to its activities, entropy, volume
     and pressure (Pitzer, NRTL, Born, thermal expansion, compressibility, surface tension). They live in
     `native/core/src/thermo.cpp` and are read by the step, by the closure and by the invariants alike.
   - *Process knobs* change a *rate or a conductance*: heat lost to the room, the glass's coupling, transport to a
     grain, nucleation, gas exchange at a mouth, mixing in a column. They act through edges, through `CellMeta`
     rates, or through lab setters that run before each step.
   - *Observation knobs* change only what is *read*: instrument error, resolution, lag. No physics.
2. **Model knobs must be world-wide.** Entropy is evaluated cell by cell with each cell's own model
   (`check_T2`, `native/core/src/invariants.cpp:995`; `entropy_change` at :987). If two cells of one world used
   different activity models, matter poured from one to the other would change the world's entropy by the
   difference of the two models' partial molar entropies. For a typical salt (γ < 1, G^E < 0, S^E = −∂G^E/∂T > 0
   with T-independent parameters) a pour from a Pitzer vessel into an ideal one *lowers* the summed entropy, so T2
   fires on an honest step. So "theory vs reality" for a model knob is **two labs**, not two vessels. An "area on
   screen" with a model knob maps to a *shadow lab* drawn in that area (section 6).
3. **The data model already has a null for most model knobs.** `SolutionDef` (`native/core/include/chem/species.hpp:145-180`)
   reads "all zero" as none: density all zero means "nothing expands" (:157-158), compressibility all zero means "a
   sealed cell's liquids do not give" (:166-169), `water_dielectric` 0 means "salts are as in water" (:178-179), no
   `liquid_pairs` means ideal mixing of liquids (:172-175), and `a_phi` may be 0 (validated only as finite,
   `native/core/src/species.cpp:143`). So the cheapest correct implementation of a world-wide model knob is a
   **variant `SpeciesTable`** with those parts zeroed, every function unchanged. Water's surface tension and its
   contact angle are the exception: they are not in the table (`native/core/src/thermo.cpp:1745-1748`: water has
   no `LiquidDef`, so its `contact_cos` is 1; its tension is `chem/conduit.hpp`'s), so capillarity needs a code
   flag.
4. **Activity models can be switched mid-run without moving a temperature.** A cell's temperature reads only
   Σ n Hf and Σ n Cp (`matter_sums`, `native/core/src/thermo.cpp:448-464`; `thermal_state` at :470). Pitzer's and
   NRTL's parameters are held at 25 °C at every temperature (GAME_SPEC §20, rows "Activity coefficients are those
   of 25 °C at every temperature" and "τ held at every temperature"; `LiquidPairDef` comment at
   `species.hpp:128-131`: "the excess is entropic"). So H^E = 0, a switch changes no energy and no temperature,
   only affinities and entropy, and the next settle takes each cell to its new equilibria (P1 at the step's end).
   Thermal expansion and compressibility are different: they enter a *sealed* cell's energy
   (`thermo.hpp:18-28`: E gains −T V_c′(T)(P − P_atm)), so they may switch only at build, or while no vessel is
   sealed.
5. **Process knobs can be per vessel, per cell, or per area.** They act through edge conductances, rates and
   `CellMeta` fields that the lab already sets every step (`set_walls`, `set_exchanges`, `set_stirring`, ...), and
   every one of them has an "off" that is a legitimate physical limit (an adiabatic outside, infinite transport, no
   diffusion across a mouth). Conservation holds by construction: the primitives conserve whatever rate they are
   given.
6. **Precedent for a per-cell knob that invariants respect: `CellMeta::frozen`** (`native/core/include/chem/world.hpp:223-227`).
   P1 skips a frozen cell (`invariants.cpp:1251-1252`), `react` skips it (`sim.cpp:544-545`), and it is saved
   (`lab_save.cpp:75-78`). And a precedent for a world value copied into every cell's meta so that functions taking
   a `const CellMeta *` can read it: `CellMeta::room` (`world.hpp:176-178`). Knob bits in `CellMeta` are carried
   into `StepTrace::meta` (`world.hpp:398`), so the invariants see them with no new plumbing, and a meta change
   bumps the cell's revision (`world.cpp:614`, `:629`, `:647`, "its meta changed"), so caches keyed by revision
   invalidate themselves.
7. **The lab's memos would go stale on a knob change unless the knob is in their key.** `set_walls` skips a
   vessel whose rings' and column's revisions, suspension, volume and floor nucleation are unchanged
   (`lab_vessels.cpp:315-330`); each ring's outside conductance is kept while its two temperatures stand
   (`outside_read`, `lab_vessels.cpp:424-431`); each contact's conductance while its 16 readings stand
   (`contact_read`, `lab_vessels.cpp:470-475`). A knob that changes `outside_of` (radiation off, say) changes none
   of these keys. Every knob must enter the key of every memo downstream of it, or clear them (as
   `lab_impl.hpp:935-936` already clears two of them).
8. **The trial copy is the side-by-side mechanism, and it costs 0.7 ms to make.** A controller's tune copies the
   lab by `save()` then `Lab::load` (`lab_controls.cpp:206-210`), runs the copies beside the lab
   (`run_trials`, `lab_controls.cpp:262`), saves them inside the save (`lab_save.cpp:311`, `:792-797`) and digests
   their digests (`lab_report.cpp:786-804`). Measured in Stage 39: copying the lab 0.7 ms, a copy's step the cost
   of the lab's (`docs/TDD_39_TRIAL.md:20-23`).
9. **Lockstep has to be by the clock, not by step.** Each lab picks its own guided step (`follow_guide`,
   `lab_step.cpp:323-334`; GUIDE limits `sim.hpp:31-37`), and different knobs give different steps. Two labs agree
   on *time* (`World::ticks`), never on step counts.
10. **The world's `thermal` flag is not a knob.** It means "the world has temperatures" (`world.hpp:561-562`),
    and is set by building a reservoir or a temperature (`world.hpp:454`, `:504`). Off, the step runs no process
    (`sim.cpp:3158-3182`) and the thermal invariants return nothing (`world.hpp:400`). It is for the stage-1 worlds
    of the sweeps, not for isolation.

---

## 1. Ground truth: the step and what exists already

### 1.1 The core step (`Simulation::step`, `native/core/src/sim.cpp:3152-3205`)

All of these run only while `world_.thermal()` holds (`sim.cpp:3158`).

| Order | Call | Line | Defined at |
|---|---|---|---|
| 0 | `begin_step`: `grow_columns`, `configure_columns` (layer-to-layer conductances), `configure_tubes` | 3157 | sim.cpp:2838-2862; strata.cpp:357, :426; tube.cpp:110 |
| 1 | `size_vessels`; `move_open_pistons` | 3162-3163 | strata.cpp:1249; sim.cpp:1419 |
| 2 | `react` (rate laws, surface steps, nucleation, bubbling) | 3165 | sim.cpp:534 |
| 3 | `conduct_heat` (the network solved over the step) | 3167 | sim.cpp:800 |
| 4 | `do_work`; `pump_gases` | 3169-3170 | sim.cpp:1349; :1813 |
| 5 | `drain_liquids` | 3172 | sim.cpp:1458 |
| 6 | `exchange_gases` (diffusion and buoyancy at mouths) | 3174 | sim.cpp:1731 |
| 7 | `stratify` (columns; `sideways` for split vessels) | 3176 | strata.cpp:479 (`sideways` called at :493, defined :1894) |
| 8 | `tend_tubes` | 3177 | tube.cpp:142 |
| 9 | `settle`: the closure, then `settle_cells` (`project`, `fill`, `equalize`), each layer's `project`, sealed vessels sized | 3179 | sim.cpp:2430; closure.cpp:187; sim.cpp:2610, :1876, :2019 |
| 10 | `overflow` | 3181 | sim.cpp:1549 |
| 11 | `drop_carried`; `guide_after`; `close_step`; `add_ticks`; `close_joined` | 3183-3189 | sim.cpp:3084, :2889 |
| 12 | `check_all` when `checking_` | 3200-3203 | invariants.cpp:1933 |

### 1.2 The lab's step (`Lab::Impl::step_once`, `native/game/src/lab_step.cpp:348-406`)

Before the core step (lab_step.cpp:354-364): `set_heights` (lab_vessels.cpp:118), `set_stirring`
(lab_pouring.cpp:155: the stirrer's power, the swirl, Stokes settling of suspended grains), `set_holders`
(lab_views.cpp:62), `follow_columns` (lab_vessels.cpp:835), `set_pours` (lab_pouring.cpp:316, including
`set_landings` at :358/:361, the stream's landing speed), `set_outlets` (lab_vessels.cpp:6), `set_exchanges`
(lab_vessels.cpp:692), `set_spirits` (lab_spirit.cpp:36), `set_walls` (lab_vessels.cpp:282), `set_facings`
(lab_vessels.cpp:546), `set_stems` (lab_thermometer.cpp:253).

The step: `sim->advance()` unchecked (lab_step.cpp:368) or `sim->step(step_trace)` then `check_all` (:372-380).

After it (lab_step.cpp:382-404): `follow_tubings` (lab_tubing.cpp:89), `notice_spills`, `follow_thermometers`
(lab_pouring.cpp:456: the thermometer's first-order lag, only with instruments), `fade_flames`
(lab_pouring.cpp:446), `follow_loggers` (lab_items.cpp:304), `relieve_pressure` (lab_step.cpp:408: a stopper
pops or the glass bursts), `run_trials` (lab_controls.cpp:262), every quarter lab-second `detect` and
`watch_controllers` (:396-399), `signals_step`, `burst_balloons` (lab_step.cpp:517).

### 1.3 Switches that exist today

| Switch | Where | Scope | What it does | Saved / digested |
|---|---|---|---|---|
| `World::thermal()` | world.hpp:562, :766 | world | the world has temperatures (not a knob, finding 10) | implied by the cells |
| `CellMeta::frozen` | world.hpp:223-227; `World::freeze` world.cpp:1249 | cell | takes part in no process, its edges closed | lab_save.cpp:75-78 |
| `CellMeta::held` (a split vessel's sides) | world.hpp:247 | vessel | sides held apart; no lateral overturn | lab_save.cpp:65-66 |
| bench `readings`: `"truth"` or `"instruments"` | lab.cpp:103-110; `Impl::instruments` lab_impl.hpp:559 | world | instrument error, resolution and the thermometer's lag | lab_save.cpp:185-188 (only when set: "a bench of the truth and no seed saves as before") |
| bench `seed` | lab.cpp:111-117 | world | instruments' offsets, a hand's miss, a mark's tolerance (`mark_ml`, lab_impl.hpp:867-870) | lab_save.cpp:185-188; digest lab_report.cpp:561 |
| item `loss` (a wall with no conductivity or emittance) | lab.cpp:424-429 | vessel | a fixed loss to the room, W/K, shared by the rings' outsides | the edge's conductance |
| item `wall_g`, `wall` | lab.cpp:405-410 | vessel | the glass's mass: its heat capacity | the rings' amounts |
| burner `conductance`; spirit `radiant_fraction` | lab.cpp (j.value "conductance"); lab_spirit.cpp:67 | item | a heater's coupling; a flame's radiated share | edges |
| room `celsius`, `kpa`, `co2_ppm`, `air_mol` | lab.cpp:60-98 | world | the room | the cells; `room_pa` lab_save.cpp:169 |
| Piston `friction`, `drag`, `hand_speed` | world.hpp:154-168; glassware.cpp:766-767 | vessel | a plunger's losses | lab_save.cpp:90-93 |
| Edge `pump_efficiency` | world.hpp:123 | edge | a pump's losses | edges |
| GuideLimits | sim.hpp:291-300; `Lab::set_guide_limits` lab.hpp:409 | lab | the step's length: numerics, not physics | not state |
| `LAB_CHECK=0`, `set_checking` | lab_impl.hpp:66-74 | process / lab | invariant checks (not state: D1) | no |

Design constants that would back a knob are hard-coded in `native/game/src/lab_impl.hpp:76-122` (`STIRRED`,
`STIRRED_W_KG`, `STIR_WATTS`, `SWIRL_SECONDS`, `GENTLE_POUR`, `LIP_GAP`, `WATER_VISCOSITY`, `ORIFICE_CD`,
`GRAVITY`, ...) and in the core (`DETACHMENT` sim.cpp:155, `MIXING_EFFICIENCY` strata.cpp:45,
`MOST_IONIC_STRENGTH` thermo.hpp:335).

Note `CellMeta::mixing` (world.hpp:183-185) is vestigial: "since Stage 57 it changes no rate (kept in saves)"
(lab_impl.hpp:77). It is still saved (lab_save.cpp:62) and digested (lab_report.cpp:~600), and no core function
reads it (grep of `sim.cpp`). It must not be reused as a knob (it would change old saves' meaning).

---

## 2. What "off" may mean: the rules

1. **Off is an ideal limit, never a deletion.** It is a valid thermodynamic model (γ = 1), a valid boundary
   condition (an adiabatic wall, a thermostat), or a rate's limit (transport infinitely fast, diffusion nil). Never
   "the heat goes nowhere" or "no equilibrium at all" while P1 still demands one.
2. **The primitives carry it.** Every change of state stays `transfer` or `transform` (GAME_SPEC §4.3). A knob may
   change a rate, a conductance, a reaction's law or a derived property; it never writes a state.
3. **Each knob says when it may change.** Three classes:
   - *anytime* (between steps): the state means the same either side (process knobs; activity models, by H^E = 0);
   - *open only*: the state means the same for an open cell but not for a sealed one (expansion, compressibility);
   - *build only*: it changes what matter a cell holds (a balloon's rubber in its own cell).
4. **A knob is part of the state when it is not its default.** It is saved, it is digested, and a lab with every
   knob on saves and digests exactly as before (the house pattern: "a lab with none digests as before",
   lab_report.cpp:557-717 has eleven such clauses). So no golden or session record moves until a bench sets a knob.
5. **Its invariants are told.** An invariant that reads a model or a process reads the knob from the trace
   (`StepTrace::meta`, or the table the trace was made with), as P1 reads `frozen` today.

---

## 3. The catalogue

Columns of each entry: (a) where; (b) off, physically; (c) invariants; (d) shared state and dependencies;
(e) scope; (f) save, digest, goldens. "Toggle" is the class of rule 3.

### 3.S Solution thermodynamics (model knobs; world scope; variant table)

**S1. Pitzer activity coefficients (`activity.electrolyte`: pitzer | debye_huckel | ideal)**
- (a) `excess_of` thermo.cpp:1002-1077 (the Debye-Hückel term at :1019-1020, the pairs after); `complete`
  thermo.cpp:1208-1224; `mix_of` :1227; `log_activity` :1311 (a solute's ln(m γ), the solvent's
  −φ·dissolved/solvent + excess at :1331); `AffinityProbe::at` :2769 (works out the excess at each extent);
  `water_ions`/`ph` :2033-2078 (γ_H γ_OH); `rate_activity` :2295-2326 (Brønsted-Bjerrum, used by
  `solution_rate` sim.cpp:210). Data: `SolutionDef::a_phi`, `b`, `pairs` (species.hpp:145-150).
- (b) Off: γ = 1 for every particle and φ = 1 for the solvent: ln a_solute = Σ ν ln m, ln a_water =
  −(dissolved particles)/(solvent) (the ideal-dilute solution; Raoult's law with dissociation). The intermediate
  `debye_huckel` keeps the long-range term alone (`pairs` empty, `a_phi` kept): the limiting law's textbook.
  Variant table: `pairs = {}`, and `a_phi = 0` for ideal.
- (c) P1 consistent: `check_P1` builds its `AffinityProbe` from the same table (invariants.cpp:1262-1281), so it
  holds the ideal equilibria. T2 consistent within one world (finding 2: *not* across two models). T3 untouched.
  K1 (table values against literature: solubility within 2.6 %, the acid's activity within 1.1 %, §20) fails by
  design under the knob: the K1 tests run on the builtin table only. Q1 (conductivity) is Debye-Hückel-Onsager's
  own (thermo.cpp:2112), not Pitzer's: unaffected unless the knob also covers it (proposal: a separate S5).
- (d) Shared: every equilibrium among dissolved species (solubility, Ksp, pH, buffers, indicators' colour through
  their ionisation, Henry's dissolution of CO2 and NH3), boiling-point elevation and freezing-point depression
  (through the solvent's activity), the column's Fick exchange (no: it runs on concentrations, strata.cpp:980-985),
  `rate_activity` (follows S1 unless K8 says otherwise). The activity model's range guard
  (`MOST_IONIC_STRENGTH`, thermo.hpp:330-336; `within_range` :345-347; `stands` :337-338) is model-free and stays:
  it keeps P1's meaning identical (keep it under ideal too; an ideal solution never diverges, but lifting the
  guard would let a boiled-dry film reach states whose entropy the guard was written to avoid, Stage 85).
- (e) World (finding 2). Area: a shadow lab (section 6).
- (f) Toggle anytime (finding 4). Save: the variant's name in the save's header (beside `species`,
  lab_save.cpp:42); load builds the variant table and its reactions. Digest: the name, when not "pitzer".
  Goldens unchanged by default.

**S2. NRTL among liquids, and liquids that do not mix (`activity.liquids`: nrtl | ideal)**
- (a) `nrtl_at` thermo.cpp:611; `flash` :646 (the hull: which liquids split); `pairs_of` :909; `nrtl` :939;
  `liquids_of` :1258; in the column `two_liquids` strata.cpp:149, `apart` :167, `liquids_apart` :220 (Stage 99/127:
  layers that do not mix part, and meet at a boundary); the liquid species' crossing by activity
  strata.cpp:1065-1150. Data: `SolutionDef::liquid_pairs` (species.hpp:174-175; `splits` flag :132).
- (b) Off: ideal liquid mixing, γ_i = 1, every pair miscible: oil and water would make one liquid and stand in one
  layer. That is the textbook "ideal solution" (Raoult over every composition).
- (c) Invariant L1 (Stage 108, invariants.cpp:378: "a liquid among liquids is at its NRTL activity, or its hull's")
  reads the table's pairs written out "apart from the model's own sums": with an empty `liquid_pairs` it checks
  γ = 1, so it is knob-aware *through the table* (verify that the check reads `table.solution().liquid_pairs` and
  not a second copy). L2 (Gibbs-Duhem) trivially holds at γ = 1. O32 (strata each its own medium) holds: one
  stratum.
- (d) Shared: the column's parting of liquids (strata.cpp:986-1064), the optics of strata (Stage 127), a tube's
  slugs (`slugs_alike`, strata.cpp:2198), the Born term's mixture dielectric (S3), mixed-solvent salt solubility
  (Stage 130). Turning S2 off while two liquids stand in two layers: they become "alike" and merge over the next
  steps (conserving: `whole_move`, strata.cpp:1578).
- (e) World.
- (f) Toggle anytime (H^E = 0, `species.hpp:128-131`). As S1.

**S3. Born's term for salts in mixed solvents (`activity.born`)**
- (a) `mixed_solvent` thermo.cpp:1170, `mixture_dielectric` :1100, `born` :1185-1205, called from `complete`
  :1213-1222. Data: `SolutionDef::water_dielectric` (species.hpp:178-179).
- (b) Off: salts dissolve in ethanol-water as in water (`water_dielectric = 0`: "salts are as in water"). Off
  automatically when S1 is ideal (a variant table both zeroes `a_phi` and the dielectric).
- (c) P1, T2 as S1. (d) The alum and ammine benches (Stage 130) lean on it: their yields change. (e) World.
  (f) As S1. Toggle: the Born term depends on the mixture's dielectric at 20 °C only (species.hpp:130) (verify T
  dependence): if T-independent, anytime.

**S4. Gas non-ideality.** None modelled (an ideal gas everywhere, thermo.hpp:18-28): no knob; list it in the
"what theory assumes anyway" table of the preset UI.

**S5. Conductivity's relaxation and electrophoresis (`conductivity.onsager`)**
- (a) `conductivity` thermo.cpp:2112 (Kohlrausch's limit is computed beside it, `limit`), `onsager_constants`
  :2097. Read only by the lab's conductivity meter and Q1.
- (b) Off: Kohlrausch's limit, Σ c λ0 (no ionic atmosphere). An observation-level model: no state depends on it.
- (c) Q1 (invariants.cpp:351) holds at its upper bound exactly. (e) World or meter. (f) Toggle anytime; digest only
  the setting (nothing in the state changes).

### 3.V Volumes and surfaces (model knobs)

**V1. Thermal expansion of liquids and solutes (`volume.expansion`)**
- (a) `expansion` thermo.cpp:1519/:1523; `molar_volume_at` :1536; `fill_of` :1365; `liquid_density` :1848; the
  sealed cell's energy and entropy terms (thermo.hpp:18-28; `layer_state` thermo.cpp:397). Data:
  `SolutionDef::density` and each `LiquidDef::density` (species.hpp:108-110, :155-158).
- (b) Off: every liquid at its 25 °C molar volume at every temperature (density rows zeroed: "nothing expands").
  Consistent thermodynamics: V_c′ = 0, so the sealed terms −T V_c′ (P − P_atm) vanish together.
- (c) V1 (an open rigid cell exactly full) and V2 hold with the knob's volumes (check_V1 invariants.cpp:1102 calls
  the same `fill_of` through the table). L1 (column) holds. T2: for an *open* cell neither energy nor entropy
  involves V_c′ (P = P_room), so even a per-vessel scope would keep T2; for a sealed cell the terms differ.
- (d) **Forces**: a mercury thermometer reads by its thread's expansion (Stage 100, `set_stems`
  lab_thermometer.cpp:253; GAME_SPEC §20 "A thermometer of mercury in glass"): with V1 off it reads nothing
  useful, so V1 off forces `readings` on the truth for thermometers, or exempts mercury (a per-species exemption
  in the variant: keep mercury's `LiquidDef::density`). A column's buoyancy by temperature (`density_of`,
  strata.cpp:658-661) vanishes: no warm layer over a cold one (stratification by composition remains). The burette
  and pipette volumes read at 25 °C. The flask's overflow on warming disappears.
- (e) World (sealed vessels), or vessel (open vessels only) via a `CellMeta` bit read by `fill_of`'s meta.
- (f) Toggle: open-only. A switch with a sealed vessel present would move its temperature (E is fixed, its
  E(T) mapping changes): refuse the switch while any vessel is sealed, or apply it at the next build (a "reset to
  bench with knobs"). Save/digest as S1.

**V2. Liquids that give: compressibility (`volume.compressibility`)**
- (a) `compressibility` thermo.cpp:1506/:1511; `at_pressure` :2333/:2406; `volume_at` :2423; `size_vessel`
  strata.cpp:1264; the cushion (world.hpp:209-219). Data: `SolutionDef::compressibility`, `LiquidDef::compressibility`.
- (b) Off: incompressible liquids, the data model's own "all zero: a sealed cell's liquids do not give"
  (species.hpp:166-169; thermo.hpp:148-151). A liquid-full sealed vessel then stands on its cushion's 5/3 law
  (world.hpp:214-217), stiffer than any gas.
- (c) P2 (one pressure, invariants.cpp:1578), W2 (:1624) hold (less work). (d) Only sealed vessels with layers
  (pressed: world.hpp:218); the mercury barometer and manometers (Stage 102) shift slightly. (e) World. (f) Toggle:
  only while no vessel is pressed. As S1.

**V3. Surface tension and capillarity (`surface.capillarity`)**
- (a) `liquid_tension` thermo.cpp:1710, `cell_liquid_tension` :1728, `liquid_wetting` :1745,
  `cell_liquid_wetting` :1750; the closure's `liquid_wets` and `pull` (closure.cpp:40, :116-138, :545); `Slid::pull`,
  `Slid::surface` (world.hpp:367-371); the surface's reservoir (world.hpp:235-238). Display: a meniscus (contents).
  Bubbles' Laplace pressure in `bubbles.cpp` (verify whether `floor_nucleates`, bubbles.cpp:257, reads a tension).
- (b) Off: no pull at a liquid's end (cos θ treated as 0): no capillary rise, no depression of mercury, a thread in
  a fine tube stands where its heads put it. Water's wetting is not table data (thermo.cpp:1747: no `LiquidDef`
  for liquid 0, cos 1), so this knob is a **code flag**, read in `liquid_wetting`.
- (c) Y1 (invariants.cpp:1769) holds: work = pull × volume = 0. F1, Z1 unchanged. (d) The capillary bench, the
  thermometer's thread (the pull is part of its reading's balance). (e) World or tube (the flag in the slug cells'
  meta: the closure reads `CellMeta`). (f) Toggle anytime: no energy is stored in the surface's work account other
  than what crosses (Y1). Save/digest the flag.

**V4. Constant heat capacities; ideal gas; no heat of dilution.** Already the model (§20 "Constant heat
capacities"; curriculum principle 1). Not knobs; list in the UI as standing assumptions.

### 3.H Heat

**H1. Heat lost to the room (`loss.room`, with sub-knobs `loss.radiation`, `loss.convection`)**
- (a) Each ring's outside edge to the room, built at lab.cpp:419-431 (`outside_of` for a known wall, else the
  bench's `loss` shared by area); set each step by `set_walls` (lab_vessels.cpp:419-436) from `outside_of`
  (lab_impl.hpp:414-419: into air by Churchill and Chu up the whole wall plus radiation, the base as a disc facing
  down, through half the glass). Radiation `walls::radiation` walls.cpp:221 (emittance from data/walls.json,
  walls.hpp:72-78); convection `into_air` walls.cpp:164, `under_disc` (walls.hpp:89). Also: a vessel standing in
  another (`set_facings`, the share outside lab_vessels.cpp:650-657); a thermometer's stem to the room
  (lab_thermometer.cpp:354); the spirit burner's radiation (lab_spirit.cpp:67) and plume (lab.cpp:233).
- (b) Off: the vessel's outside is adiabatic (its outside edges' conductance 0). The room's own air cell stays at
  the room's temperature (its 1000 W/K edge, lab.cpp:101, is the room, not a loss). Sub-knobs drop one term of
  `outside_of`: radiation only, or convection only (a vacuum flask is the first off, a polished one the second).
- (c) C1-C4, T1, T2 hold (fewer flows). UX6 holds. (d) Gas carried out of the mouth still carries enthalpy (M6, M7,
  and bulk expansion in `fill`): "no losses" as a preset must also close those (section 5). A rigid cell that
  heats expels gas whatever the knob (V1 of the gas law). Memo: `outside_read` must key on the knob
  (finding 7).
- (e) Vessel (its rings' outside edges), so area-mappable in one lab.
- (f) Toggle anytime. The conductances are saved with the edges (lab_save.cpp:99) and digested
  (lab_report.cpp:~606), so the state records the effect; the knob itself is digested when set (else two labs that
  differ only in a knob set this frame digest alike until the next step).

**H2. The glass's heat capacity (`wall.capacity`)**
- (a) A vessel's wall is a column of ring cells holding the wall species (lab.cpp:411-437; `rings_of` walls.cpp);
  the wall species "holds heat, takes no room" (species.hpp:206-208); `matter_sums` counts its Cp
  (thermo.cpp:448-464). Each ring touches each cell of the column (contacts, lab.cpp:434-437; conductances set by
  `set_walls` lab_vessels.cpp:439-537), rings conduct to each other through the glass (lab.cpp:430-433). A vessel
  without glassware (a balloon, a bag) carries its wall species in its own cell (lab.cpp:438-440).
- (b) Off ("a massless wall"): the rings are frozen (`World::freeze`, world.cpp:1249: closed edges, no process;
  their state stands) and each column cell gets an edge straight to the room whose conductance is the series of
  what it was: inside film, the glass, the outside (a function `set_walls` can compute from what it already
  reads). A balloon's rubber, being in its own cell, can only be left out at build (`wall_g` 0 or a build-time
  flag that omits it): *build only*.
- (c) Frozen rings: P1 skips them (invariants.cpp:1251), C1-C4 count them unchanged, T1/T2 see no flow. T3 holds
  (they keep their temperature). (d) **Forces**: the loss path normally runs through the rings, so H2 off must add
  the direct edge or H1 is silently off too; the floor's boiling decision reads the ring's temperature
  (`bubbles::floor_through`, lab_vessels.cpp:500-514), and a burner heats the floor ring
  (`heats` edge, lab_spirit.cpp:70-75; `heat` command lab_commands.cpp:933): with frozen rings the burner's edge
  must move to the lowest cell of the column (a heater straight into the liquid). The floor-boiling model (H5) is
  bypassed. The thermal camera sees frozen glass at its last temperature (optics reads ring temperatures: verify in
  `optics_scene`).
- (e) Vessel. (f) Toggle anytime for ringed vessels (freeze and thaw are between steps; a thawed ring rejoins at
  its old temperature: say so in the UI). Frozen is saved (lab_save.cpp:75-78); the new direct edges are ordinary
  edges (saved, digested).

**H3. The glass's own conduction (`wall.conduction`)**
- (a) `half_glass` lab_impl.hpp:402-404 (half a ring's thickness over its conductivity, in series both sides);
  ring-to-ring conduction lab.cpp:430-433.
- (b) Off: glass of infinite conductivity (half = 0; ring-to-ring conductance large; the heat network is solved
  implicitly and is stable at any conductance, sim.cpp:793-799). (c) T1, T2 hold. (d) Only meaningful with H2 on.
  (e) Vessel. (f) Anytime; memos keyed.

**H4. The film between glass and contents (`wall.film`)**
- (a) `into_water` walls.cpp:151, `into_air` :164, `bed_conductivity` :253 (a powder bed on the floor), read in
  `set_walls` lab_vessels.cpp:479-528 and `set_facings` :620-640.
- (b) Off: the wall at its contents' temperature (a large conductance): GAME_SPEC §20's old row "A vessel's wall is
  at its contents' temperature". (c) as H3. (d) A powder bed's insulation disappears. (e) Vessel. (f) Anytime.

**H5. Nucleate boiling at the floor (`boil.floor`)**
- (a) `bubbles::floor_through` bubbles.cpp:176, `floor_nucleates` :257, used at lab_vessels.cpp:500-514
  (`x.floor_nucleating` in the memo key :330). B1 (bubbles lie in the liquid).
- (b) Off: the floor passes heat to a liquid by natural convection alone, whatever its superheat (no boiling
  enhancement). Not a textbook ideal; useful in isolation only. (c) B1 holds. (e) Vessel. (f) Anytime.

**H6. Heat of reaction (`reaction.heat`: on | isothermal)**
- (a) No code of its own: a `transform` keeps energy (world.hpp:600-604), so a reaction's heat appears as the
  temperature its formation enthalpies imply (`thermal_state`, thermo.cpp:470).
- (b) "Zero ΔH" cannot be off: it would change K's temperature dependence (van 't Hoff, through Hf in the
  affinity) and C3. The conserving off is **a thermostat**: an edge from each cell of the vessel's column to a
  bath reservoir at a set temperature, with a conductance large enough to hold it there over any step (the
  network's implicit solve, sim.cpp:793-799). A reservoir can be added between steps (`World::add_cell` with a
  reservoir meta, world.hpp:632; world.cpp:1144). The reaction's heat then crosses to the bath, booked.
- (c) T1: heat runs downhill to or from the bath. T2: the bath's entropy is Q/T_bath; the reaction's own
  production A ξ / T ≥ 0 keeps the sum non-decreasing. C3 counts the bath (a reservoir's energy is what it has
  received, world.hpp:135-137). D3: a cell at the bath's temperature moves under a quantum and carries nothing.
  M2 (doubling extensive quantities) holds: the bath is infinite.
- (d) Couples with H1/H2: an isothermal vessel loses nothing measurable to the room (the bath dominates). A
  reservoir's temperature is fixed at build (`reservoir_temperature`, world.hpp:180; no setter), so a new
  set point is a new bath cell. Instruments read the bath's temperature.
- (e) Vessel. (f) Toggle anytime. The bath cell and edge are state (saved, digested as any reservoir).

**H7. A stirrer's heat (`stir.heat`)**
- (a) The stirrer's work: an edge from the mains with `power = STIR_WATTS` (lab_pouring.cpp:164-166;
  lab_impl.hpp:81), delivered by `do_work` (sim.cpp:1349-1380) as energy into the liquid; the mixing it pays for
  reads `CellMeta::stirring` (world.hpp:186-189) set separately (`World::set_stirring`), and the surface transport
  reads `dissipation_per_kg` of it (sim.cpp:614; thermo.hpp:221-222).
- (b) Off: the stirrer's edge power 0 while `meta.stirring` stays at its watts: the liquid is mixed and grains
  are fed as if stirred, with no heat booked. Conserving: `meta.stirring` is a rate the column reads, not energy
  (the potential energy of mixing is outside the ledger already: §20 "No gravitational energy in the ledger";
  `MIXING_EFFICIENCY` strata.cpp:45, :828-833). (c) T1/T2 hold (less work). (d) Only the calorimetry benches
  feel 0.01 W. (e) Vessel. (f) Anytime; the edge's power is digested (lab_report.cpp:~614).

**H8. A thermometer's own heat (`probe.capacity`)**
- (a) Stage 100: a thermometer's glass and mercury are cells joined to what it stands in and to the room
  (`set_stems` lab_thermometer.cpp:253-354; `p.friction = 0.0` at :231 is its own thread's).
- (b) Off: its cells frozen and its reading taken from what it stands in (a massless probe). (c) As H2. (d) A
  mercury thermometer's reading *is* its thread: with this knob off its reading must come from the truth (couples
  with I1). (e) Item. (f) Anytime.

**H9. A burner's losses (`burner.losses`)**
- (a) Spirit burner: plume to the air (lab.cpp:233), radiation (lab_spirit.cpp:67), the flame to the floor by
  Sibulkin's law (:70-75). Bunsen/hotplate: a reservoir with `conductance` (lab.cpp; `heat` lab_commands.cpp:933).
- (b) Off: the whole of the burner's released heat goes to the vessel: the plume's and radiation's edges joined to
  the vessel's floor instead of the air (verify that `released_w` is the burning's own rate). Textbook bomb-less
  calorimetry of a fuel. (c) T1: the flame zone is hotter than the floor. (e) Item. (f) Anytime.

**H10. Conduction between layers and along tubes.** `configure_columns` strata.cpp:426-445, `configure_tubes`
tube.cpp:110. Not a textbook non-ideality (its ideal is "well mixed": M1). No separate knob.

### 3.K Kinetics (in `react`, sim.cpp:534-773)

**K1. A rated reaction made instant (`reaction.<id>.law`: rated | instant | inert), the "instant equilibrium" knob**
- (a) The partition into `reactions_` and `equilibria_` by law in the constructor (sim.cpp:20-43); the rated
  loop in `react` (:534-700); `project` (:1876) and `solve_together` (:2019) for the instant ones; P1 is given
  `sim->equilibria()` (lab_step.cpp:374; sim.cpp:3201).
- (b) `instant`: the reaction is taken to its affinity's zero every step, as a fast equilibrium (no rate, no
  nucleation barrier, no transport limit). A solid made where it is absent appears as one lump
  (`World::tend_particles`, world.hpp:752; X1 holds). `inert`: the reaction does not run (kinetically frozen:
  "isolation"). Both conserving.
- (c) P1 automatically checks the instant ones (it is given the list). For an equilibrium-law reaction set `inert`
  (Henry's dissolution of CO2, water's vaporisation), P1 must *not* check it: same mechanism, the list. T1/T2 hold.
  M4 (converge scenarios) must be rerun under the preset.
- (d) Shared state indexed by the reaction lists: `reaction_remainder_`, `nucleation_remainder_` (cells ×
  rated, sim.cpp:538), `tally_`, `StepFlows::extent` (`restore_flows` drops flows whose counts differ,
  sim.cpp:3134-3144), the save's remainders (lab_save.cpp:140-153), the guide's `held_` (sim.hpp:332-338). A
  change of partition rebuilds them (remainders under a quantum dropped: a behaviour change only when set).
  **Forces**: a crystal growing by K1-instant from a supersaturated solution makes K5, K6 and K3 moot for it.
  `inert` on water's vaporisation stops boiling and evaporation entirely, P1 or not: offer it as isolation, not as
  a preset.
- (e) World (the Simulation's lists), per reaction. A per-cell law would need per-cell lists in P1: not proposed.
- (f) Toggle anytime (between steps). Save: the set of reactions not at their table law, by id. Digest: the same.
  The Simulation is rebuilt with the new lists (`Lab::load` already builds one from `builtin_reactions`,
  lab_save.cpp:860).

**K2. Transport to and from a grain: the Sherwood limit (`kinetics.transport`)**
- (a) `surface_steps` sim.cpp:308-530: the default `steps.transport = HUGE_VAL` (:355); a gas to a burning solid,
  Sh = 2 (:381-394); a pure substance's phase change limited by its heat, Nusselt (:396-418); a solute, Sano,
  Yamaguchi and Adachi's Sherwood (:519-528); `DETACHMENT` 1000 for dissolving (:155, :349-352).
- (b) Off: transport infinitely fast, `both = surface` (reaction-controlled). The code's own convention for "no
  limit" (HUGE_VAL) makes this one branch. (c) No invariant reads a rate; `reach` still stops each application at
  its affinity's zero (sim.cpp:57; :682-686), so T1, T2, D3 hold. (d) Stirring then changes no rate (only mixing).
  Dissolution becomes surface-limited with the `DETACHMENT` factor (a fast surface). (e) Cell, so vessel (read
  from `world_.meta(cell)` at sim.cpp:614-616). (f) Anytime; a `CellMeta` bit is saved with the cell and its
  change touches the revision.

**K3. Primary nucleation's barrier (`kinetics.nucleation`: on | no_barrier | none)**
- (a) `primary_nucleation` sim.cpp:157-167 ((S − 1)^order, or Stage 71's e^(−B / ln² S) for ice); used at
  :627-645 (per kg of solvent per second; `nucleation_remainder_`). Data: `nucleation`, `nucleation_order`,
  `nucleation_barrier` (data/reactions.json).
- (b) `no_barrier`: a supersaturated solution nucleates at once, a nucleus whenever S > 1 and the solid is absent
  (no supercooling, no supersaturation: the textbook). `none`: no primary nucleation, only seeded growth (sodium
  acetate stays supersaturated until seeded: an isolation knob). (c) X1 holds (`first` nucleus is the solid's
  first quantum, :658-662). (d) `no_barrier` ≈ K1 `instant` for the crystallisation, but keeps growth kinetics.
  Ice (Stage 71) supercools no more. (e) Cell/vessel. (f) Anytime.

**K4. Secondary nucleation (`kinetics.secondary`)**
- (a) sim.cpp:638-640 (`kinetics.secondary × dissipation × ...`). Data: `secondary`, `secondary_order`.
- (b) Off: bred = 0 (stirring breeds no crystals; fewer, larger crystals). (c) None. (d) Stirring's effect on a
  crystal's size distribution. (e) Vessel. (f) Anytime.

**K5. Bubbles stirring the liquid (`kinetics.bubbling`)**
- (a) sim.cpp:745-773 (`bubbling_`, the gas a cell's reactions made rising at g u W/kg; read at :614).
- (b) Off: a cell's own gas stirs nothing. (c) None. (d) The fizz and antacid benches' dissolution slows.
  (e) Vessel. (f) Anytime. `bubbling_` is not saved (state? verify: it is the last step's, like flows); a save
  mid-run restores it from flows or not at all (check D2 under this knob).

**K6. The primary salt effect on rates (`kinetics.salt_effect`)**
- (a) `rate_activity` thermo.cpp:2295-2326, from `solution_rate` sim.cpp:210-219.
- (b) Off: the activity factor 1 (rates in concentrations). Follows S1 (an ideal table gives 0 for ln γ) unless set
  apart. (c) None. (e) World (it reads the table) or cell. (f) Anytime.

**K7. Arrhenius temperature dependence.** Not proposed as a knob: "off" (k at 25 °C everywhere) is not a physical
limit and would make every heated reaction wrong. Listed so the design says why.

### 3.M Mass transport and mixing

**M1. A vessel's column: stratification (`mixing.column`: layered | well_mixed)**
- (a) `stratify` strata.cpp:479-494 and :645-1233 (gas up :761, solids down :779, layers merge or split :790-827,
  :1168-1195), `grow_columns` :357, `whole_move` :1578.
- (b) `well_mixed`: every layer of miscible liquid merges into the one over it each step (the old "one temperature
  per vessel", §20). Liquids that do not mix still part (two phases: S2 decides which).
- (c) L1 (column, invariants.cpp:1354) holds. T2: merging is irreversible (entropy grows). (d) Makes M2, M3 and
  H10 moot for that vessel; the column's thermal stratification and a pour's layer vanish (the layers bench, the
  density benches). (e) Vessel. (f) Anytime.

**M2. Molecular diffusion between layers (`mixing.diffusion`)**
- (a) strata.cpp:980-985 (Fick, Nernst-Planck at no current), :1065-1150 (liquid species by activity), a split
  vessel's across its sides (`sideways` strata.cpp:1894).
- (b) Off: layers exchange nothing dissolved by diffusion (they still merge by work). (c) T2 holds. (e) Vessel.
  (f) Anytime.

**M3. A pour's stream (`mixing.jet`)**
- (a) `jet_entrains` strata.cpp:262, `fountain_reach` :266, the column's use at :903-979; landing speed set by
  `set_landings` lab_pouring.cpp:361-386 (`World::set_landing`).
- (b) Off: landing speed 0: a pour lands as a layer on the surface, entraining nothing. (e) Vessel (the receiving
  one). (f) Anytime.

**M4. Gas exchange at a mouth by diffusion (`exchange.diffusion`): the "evaporation to the room" knob**
- (a) `Edge::exchange` (world.hpp:88-91); set each step by `set_exchanges` lab_vessels.cpp:692-719 (the mouth's
  path from glassware, a stopper's bore in series); moved by `exchange_gases` sim.cpp:1731.
- (b) Off: exchange 0. The vessel still breathes by bulk flow (it stays exactly full at the room's pressure:
  `fill` in `settle_cells`, sim.cpp:2610-2635) but no vapour diffuses out and no room gas diffuses in: no
  evaporative loss at room temperature, no CO2 uptake by limewater, no oxygen into a reaction.
- (c) E1 (invariants.cpp:1474) holds trivially. (d) The vapour-liquid equilibrium inside the vessel is a fast
  equilibrium (P1) and stays: "evaporation off" means *to the room* (M4 + M5), never the in-vessel equilibrium
  (that would be K1 `inert`, which also stops boiling). (e) Vessel. (f) Anytime.

**M5. Gas exchange at a mouth by buoyancy (`exchange.buoyancy`)**
- (a) `Edge::convection` (world.hpp:92-94); set by `set_exchanges` lab_vessels.cpp:720-761 (Epstein's exchange,
  Cooper's reduction under a net flow: walls.hpp:80-94).
- (b) Off: 0 (a hot vessel's light gas does not trade with the room's air). (c) E1. (e) Vessel. (f) Anytime.

**M6. Henry's dissolution of gases.** Within a cell it is a fast equilibrium (§20: "Ammonia and carbon dioxide at
Henry's equilibrium with the gas in their cell (Stage 64)"); with the room it is M4/M5 through the headspace.
"Off" is K1 `inert` on the dissolution reactions (the gas insoluble), an isolation knob; or M4/M5 (a closed
system). Say both in the UI.

**M7. Grains settling (`mixing.settling`)**
- (a) `set_stirring` lab_pouring.cpp:198-240 (Stokes' speed through water at 20 °C, `WATER_VISCOSITY`
  lab_impl.hpp:91; `x.suspended`), read by the floor's bed conduction (lab_vessels.cpp:483-496) and the optics'
  haze.
- (b) Off: what is not held up settles at once (suspended 0 when not stirred). Lab state only; no core flow.
  (c) H1/H2 (contents invariants) hold. (e) Vessel. (f) Anytime. `suspended` is in the walls memo key
  (lab_vessels.cpp:327).

**M8. Sides of a split vessel overturning (`mixing.sides`)**
- Already a knob: `CellMeta::held` (world.hpp:247; `hold_sides` sim.hpp:149). Fold it into the catalogue's
  vocabulary rather than duplicating it.

**M9. Flow through conduits and tubes.** The closure (closure.cpp:187) and F1. An "infinitely conductive conduit"
changes what is a gas path and what is sealed (world.hpp:95-98): not a knob. Tubes' slugs (`tend_tubes`
tube.cpp:142): structural.

### 3.W Mechanics

**W1. A plunger's friction and drag (`piston.losses`)**
- (a) `Piston` world.hpp:154-168; `piston_move` sim.cpp:1384; glassware's friction and drag
  (glassware.cpp:766-767). (b) Off: friction 0 and drag at the least `set_piston` accepts (it refuses drag ≤ 0,
  world.hpp:719-722), with the hand's speed limited (`hand_speed`) so a compression is near-reversible: Boyle's
  textbook. (c) W1 (invariants.cpp:1898) holds; T2 holds (less heat from friction). (e) Vessel. (f) Anytime;
  saved with the piston.

**W2. A pump's efficiency (`pump.efficiency`)**
- (a) `Edge::pump_efficiency` world.hpp:123; `pump_gases` sim.cpp:1813. (b) Off: 1 (an ideal isothermal
  compressor). (c) U1 (invariants.cpp:1500) holds. (e) Item. (f) Anytime.

**W3. Glass that bursts, a stopper that pops (`safety.burst`)**
- (a) `relieve_pressure` lab_step.cpp:408-516; `glass_burst`, `stopper_pops` lab_impl.hpp:1127-1136;
  `burst_balloons` lab_step.cpp:517. (b) Off: nothing gives way (unbreakable glass). Not an ideal of chemistry; a
  convenience for a pressure lesson. (c) None (a burst only takes edges off). (e) Vessel. (f) Anytime.

**W4. Gravity's heads (Z1).** Structural (Stage 94): not a knob.

### 3.I Instruments (observation knobs)

**I1. Readings: truth or instruments (`readings`)**
- (a) lab.cpp:103-110; lab_impl.hpp:557-559; `instruments::share(seed, key)` (instruments.hpp); I1's check
  `check_I1` instruments.cpp:161. (b) Off: the truth. Exists today, world-wide. (e) Proposed: per instrument (a
  thermometer of the truth beside one of instruments, a calibrated balance).
- Sub-knobs: **I1a error** (offsets drawn from the seed), **I1b resolution** (rounding), **I1c lag** (the
  thermometer's time constant, `follow_thermometers` lab_pouring.cpp:456-467, `Meter::time_constant_s`),
  **I1d glassware tolerance** (`mark_ml` lab_impl.hpp:867-870), **I1e wavelength error** (the spectrophotometer,
  lab_impl.hpp:1075), **I1f a hand's miss** (`instruments::hand() * share(seed, key)`, lab_views.cpp:59); and a bench's unknown amounts drawn from the seed (`amount_of`, lab_impl.hpp:425-431), which is not an instrument and stays.
- (c) I1 holds by construction (truth within any error). (f) Saved and digested as today
  (`bench["readings"]`, lab_save.cpp:185-188); the sub-knobs join it.

### 3.E Environment (existing bench values, listed for presets)

Room temperature (`celsius`), pressure (`kpa`, Stage 101), CO2 (`co2_ppm`, lab.cpp:71-77), air amount
(`air_mol`). Build-time values: a preset may set them ("STP": 0 °C, 100 kPa; "no CO2").

### 3.N Numerics (kept apart from physics)

Guided steps and their limits (sim.hpp:280-300; lab_impl.hpp:110-113), the step's length
(`set_step_ticks`, lab.hpp:414). These are not physics: a knob panel shows them apart, and M4 is their contract.

### 3.X Summary table

| ID | Knob | Kind | Off | Toggle | Scope | Invariant work |
|---|---|---|---|---|---|---|
| S1 | activity.electrolyte | model | γ = 1 (or DH only) | anytime | world | none (table-driven); K1 runs on builtin only |
| S2 | activity.liquids | model | ideal mixing | anytime | world | L1 reads table pairs (verify) |
| S3 | activity.born | model | salts as in water | anytime (verify) | world | none |
| S5 | conductivity.onsager | observation | Kohlrausch | anytime | world/meter | Q1 at its bound |
| V1 | volume.expansion | model | 25 °C volumes | open-only | world (vessel if open) | none; thermometer forced to truth |
| V2 | volume.compressibility | model | incompressible | while none pressed | world | none |
| V3 | surface.capillarity | model (flag) | no pull | anytime | world/tube | Y1 trivial |
| H1 | loss.room (+radiation, convection) | process | adiabatic outside | anytime | vessel/area | none |
| H2 | wall.capacity | process | massless wall (rings frozen, direct edges) | anytime (ringed) / build | vessel/area | frozen semantics |
| H3 | wall.conduction | process | perfect glass | anytime | vessel | none |
| H4 | wall.film | process | wall at contents' T | anytime | vessel | none |
| H5 | boil.floor | process | convection only | anytime | vessel | B1 |
| H6 | reaction.heat | process | thermostat bath | anytime | vessel/area | none (bath is a reservoir) |
| H7 | stir.heat | process | mixing without heat | anytime | vessel | none |
| H8 | probe.capacity | process | massless probe | anytime | item | frozen semantics |
| H9 | burner.losses | process | all heat to the vessel | anytime | item | T1 |
| K1 | reaction.<id>.law | process | instant / inert | anytime | world, per reaction | P1 list |
| K2 | kinetics.transport | process | infinite transport | anytime | vessel | none |
| K3 | kinetics.nucleation | process | no barrier / none | anytime | vessel | X1 |
| K4 | kinetics.secondary | process | no breeding | anytime | vessel | none |
| K5 | kinetics.bubbling | process | bubbles stir nothing | anytime | vessel | D2 check |
| K6 | kinetics.salt_effect | process | factor 1 | anytime | world/vessel | none |
| M1 | mixing.column | process | well mixed | anytime | vessel | L1 (column) |
| M2 | mixing.diffusion | process | no Fick | anytime | vessel | none |
| M3 | mixing.jet | process | no entrainment | anytime | vessel | none |
| M4 | exchange.diffusion | process | no diffusion at mouth | anytime | vessel/area | E1 trivial |
| M5 | exchange.buoyancy | process | no buoyant exchange | anytime | vessel/area | E1 trivial |
| M7 | mixing.settling | process | instant settling | anytime | vessel | H1/H2 (contents) |
| M8 | mixing.sides | process | (exists: held) | anytime | vessel | L2 |
| W1 | piston.losses | process | frictionless, slow | anytime | vessel | W1 |
| W2 | pump.efficiency | process | ideal pump | anytime | item | U1 |
| W3 | safety.burst | process | unbreakable | anytime | vessel | none |
| I1 | readings (+a-f) | observation | truth | anytime | world → instrument | I1 |

---

## 4. Where a knob lives (representation)

### 4.1 Model knobs: a variant table

- `chem::Models` (a small struct: electrolyte {pitzer, debye_huckel, ideal}, liquids {nrtl, ideal}, born,
  expansion, compressibility, capillarity) and `const SpeciesTable &model_table(const SpeciesTable &base, Models)`,
  a process-wide cache of variants (precomputed lazily once per variant, as `builtin_species` is: memory
  "precompute before runtime"), each with its own `builtin_reactions` made against it (a `Reaction` belongs to one
  table: sim.cpp:23).
- The variant zeroes the `SolutionDef` parts the data model already reads as none (finding 3). Species ids are
  unchanged (the builtin ids, `chem/builtin_ids.hpp`, stay valid). Capillarity is a code flag read by
  `liquid_wetting` (thermo.cpp:1745), carried as a field of the variant table (so it is still "the table").
- The world holds the table pointer (world.hpp: `table_`); a `World::set_models(const SpeciesTable &)` between
  steps swaps it and touches every cell (the revision rule, world.cpp:2033-2045), refused (with a reason) for
  open-only and build-only parts when a sealed vessel exists. The `Simulation` rebuilds its reaction lists.
- Every lab call site that names `builtin_species()` or `builtin_reactions()` must read the lab's table instead:
  lab.cpp:49, :601; lab_save.cpp:374, :860; lab_report.cpp:277; the study aids in conditions.cpp (:23, :60, :74,
  :113, :252, :307, :651, :660, :962) and calculator.cpp:83 (they should answer in the lab's model: the "ideal"
  a calculator gives *is* the theory lab's); bubbles.cpp:50-78 (water's and steam's properties: unaffected by
  model knobs, keep builtin).
- Why not a `CellMeta` flag for model knobs: it would allow per-cell models, which T2 forbids (finding 2), and it
  would thread a meta through `mix_of`, `cell_mixtures`, `molality`, `ph`, `liquids_of`, `conductivity`
  (thermo.cpp:1227, :2182, :2328, :2065, :1258, :2112), which take none today.

### 4.2 Process knobs: a bit set per cell, set by the lab per item

- `CellMeta::knobs` (a `uint32_t` of "off" bits; 0 = everything on, so every existing world is unchanged and
  `CellMeta::operator==` stays defaulted, world.hpp:261). Set by `World::set_knobs(cell, bits)` between steps
  (a meta change: touch). The core reads the bits where it reads its rates: `react` (K2-K5; sim.cpp:614-640),
  `stratify` (M1-M3), `exchange_gases` (M4, M5 as a guard on the edge's ends), `sideways` (M2).
- The lab resolves each item's knobs every step in a new setter at the head of `step_once` (before
  `set_stirring`, lab_step.cpp:354-355): `knobs(item) = item override ∧ area ∧ bench ∧ default`, and pushes them
  to the item's cells (its column, rings, stopper, thermometer cells). The lab-only knobs (H1-H5, H7-H9, M7, W3,
  I1) are read by their setters (`set_walls`, `set_exchanges`, `set_stirring`, `set_spirits`, `set_stems`,
  `relieve_pressure`, `follow_thermometers`) from the item.
- Each memo downstream gets the knob in its key: `walls_were` (lab_vessels.cpp:315-330), `outside_read`
  (:424-431), `contact_read` (:470-475), `swirl_for` (lab_pouring.cpp:186-188), the facing reads
  (lab_vessels.cpp:546-690).
- Precedence: an item's own setting, then the area it stands in (by its square: `col`, `row`, `w`, `h` saved per
  item, lab_save.cpp:192-195), then the bench's, then on.

### 4.3 Area scope

An area is a rectangle of bench squares (the bench is 56 × 30 squares since Stage 134). It maps to the items
whose square lies in it, and through them to cells. A vessel carried across an area's edge changes knobs at the
next step (process knobs are all *anytime*). Model knobs in an area mean a shadow lab drawn there (section 6).

### 4.4 Save, digest, goldens

- Save: bench-level `"knobs"` and `"areas"`, each item's `"knobs"` override, the `CellMeta::knobs` bits per cell
  (only when nonzero), the model variant in the header, K1's laws by reaction id. Each written only when not the
  default (the pattern at lab_save.cpp:164-188).
- Digest: the same fields under the same "only when set" rule (lab_report.cpp:552-717). The edges' conductances
  are digested already (lab_report.cpp:~606), but the knob must be too: two labs that differ in a knob just set
  must not digest alike.
- Goldens (`bench/sessions/*.jsonl`, `make sessions-check`): unchanged while no bench sets a knob. A bench or
  tutorial that sets one is new, with new records (no re-recording of old ones).
- `data/`: a presets file (`data/knobs.json`) holds names and booleans; any number in it (a thermostat's set
  point) needs a `data/sources.json` entry, "design" (ctest `data_sources`).

---

## 5. Presets

| Preset | Knobs off | What it is for | Notes |
|---|---|---|---|
| **textbook ideal** | S1 ideal, S2 ideal, S3, V1, V2, V3, H1, H2, H5, H7, H8, H9, K2, K3 no_barrier, K4, K5, K6, M1 well_mixed, M4, M5, M7, W1, I1 truth; K1 instant for dissolution and precipitation (the surface laws with `dissolution: transport` or `nucleation`) | the number a textbook gives | V1 off forces thermometers to the truth (I1); keep Arrhenius (K7) and every equilibrium |
| **no losses** (an ideal calorimeter) | H1, H2, H7, H8, H9, M4, M5 | q = m c ΔT holds | the gas a heated vessel expels still leaves (bulk flow): say so; a sealed calorimeter avoids it |
| **ideal solution** | S1 ideal, S2 ideal, S3, K6 | Raoult, Henry, Ksp in concentrations | model knobs: world scope, so a shadow lab for side-by-side |
| **instant equilibrium** | K1 instant for every rated reaction that has a reverse (surface, solution, gas laws); K2, K3 no_barrier, M1 well_mixed | the thermodynamic end state at once | first-order decompositions made instant decompose the moment their affinity is positive (malachite at its Ellingham temperature) |
| **closed system** | M4, M5 | no exchange with the room's air | — |
| **perfect instruments** | I1 (all sub-knobs) | the truth on every dial | exists today as `readings: "truth"` |
| **reversible mechanics** | W1, W2 | Boyle, isothermal work | — |
| **isothermal** | H6 thermostat at the room's temperature | equilibria at fixed T | — |

Presets are data; the UI shows each preset's members and lets a student switch one member back on (the "why they
differ" attribution of section 6.5).

---

## 6. Side-by-side runs

### 6.1 Mechanism: a shadow lab

- Made as a controller's trial makes its copies: `save()` then `Lab::load` (lab_controls.cpp:206-210), then the
  knobs applied by command to the copy. A `Shadow { name, knobs, unique_ptr<Lab> lab, diverged_at }` beside
  `Lab::Impl::trials` (lab_impl.hpp:695-704), saved inside the save (as lab_save.cpp:311) and digested (as
  lab_report.cpp:786-804: name, knobs, the shadow's digest). A lab with no shadow saves and digests as before.
- Every command the main lab takes is mirrored: the screen's commands all pass through `Ui::Impl::act`
  (ui_controls.cpp:350-356), the C API's through `cg_lab_command` (chem_api.h:104) into `Lab::command`. Mirroring
  belongs in `Lab::command` (so the C API and the Ui both get it), after the main lab accepts the command.
- A command the shadow refuses (its vessel burst in one and not the other, its liquid evaporated less) marks it
  `diverged_at` (the step and the reason) and the report says so; it keeps running.
- Controllers in a shadow tune as in the main lab; their trials are copies of the shadow (a trial's copy does not
  tune again: `trial = true`, lab_controls.cpp:224), so the nesting stops at two.

### 6.2 Lockstep by the clock

- Each lab chooses its own guided steps (lab_step.cpp:290-334), so the pair agrees on `ticks()`, not `step()`.
- On the screen each lab runs `run(ticks, {whole: true})` (lab.hpp:393-405): each takes its own steps whole, so
  each is grouping-invariant (D1) on its own. The pair is then read at the main lab's frame time from the shadow's
  last step, which may lag by up to one of its guided steps (small while things change, by the guide's own rule).
- For comparisons that must be exact (a tutorial check, a report's ideal), both run to the same command boundary:
  a `wait` command is exact in ticks (lab_commands.cpp:22), and every command takes each lab to a step boundary.
- Never cut the shadow's steps at the main lab's frame boundaries: the shadow's state would then depend on frame
  timing, and D1 would fail for the pair.

### 6.3 Determinism

- Each lab is deterministic (D1-D4) and owns all its state. What is shared across labs in one process: the
  revision counter (an atomic, world.cpp:2033; values used only for equality, "not saved, not digested",
  world.hpp:577-583), the glassware cache (mutex, glassware.cpp:517-518), the thermometer marks (mutex,
  lab_thermometer.cpp:58-59), the stamp counter (atomic, lab_impl.hpp:60-64), thread-local shape caches
  (lab_vessels.cpp:49; strata.cpp:1520), the error sink (mutex, error.cpp:13-18). None feeds a result, so a shadow
  stepped on another thread gives the same digests (verify with a test: section 7.5).
- A shadow with *no* knob changed is the main lab, digest for digest, at every common command boundary: the
  identity test of the mechanism.

### 6.4 Cost

- Copy: 0.7 ms (TDD_39). Steps: a shadow costs what the main lab costs (9 µs a step for that scene; the frame's
  budget is 3 ms of steps, GAME_SPEC §19 :4879). The theory lab is often cheaper (no rings with H2 off, one layer
  with M1 well mixed, fewer rated reactions with K1 instant) but can be dearer (instant equilibria are projected
  every step). On one thread the pair halves the speed headroom (the user wants 10× in every scene, Stage 132);
  on a second thread it costs no frame time.
- Picture: the shadow needs no optical pass when shown as readouts beside the real ones ("ideal: 24.1 °C") and as
  a second curve in the notebook's plot. Drawn as a second bench (an area of the screen), it doubles the GPU pass
  for that area.
- Attribution runs (6.5): N + 1 labs for N knobs; run headless, at the end of an experiment, not per frame.

### 6.5 "Why they differ" (the report's reasons)

Curriculum principle 2 asks every lesson's report to name each reason the student's number differs from the
textbook's (docs/CURRICULUM.md:48-49; the tutorial's `ideal` and `why`, GAME_SPEC §13 :3931). With knobs the game
can measure each reason: run the experiment's commands in the real lab, in the ideal lab, and in the real lab with
one preset member off at a time; the differences are each reason's share, and their sum against the whole
difference is the interaction term. Deterministic, headless, from the save at the experiment's start.

---

## 7. How a knob is set

- **Bench JSON**: `"knobs": {"loss.room": false, "activity.electrolyte": "ideal", ...}` at the bench level; an
  item's `"knobs"` override; `"areas": [{"at": [c, r], "size": [w, h], "knobs": {...}}]`; `"shadows":
  [{"name": "textbook", "preset": "textbook ideal"}]`. Refused with a reason for an unknown knob or a model knob in
  an item or area (UX5).
- **Command** (the one interface for everything else): `{"do": "knob", "item"|"area"|"bench": ..., "set": {...}}`
  and `{"do": "shadow", "name": ..., "preset"|"knobs": ...}`, `{"do": "unshadow", "name": ...}`. Refusals: a
  model knob switched while a vessel is sealed (open-only class), a build-only knob after build.
- **Tutorial**: its bench carries the knobs; a step may issue the commands (the tutorial's `play`); the report's
  `ideal` may name a shadow and an expression (`"ideal": {"shadow": "textbook", "expr": "cal.temperature_c"}`)
  in place of a typed number.
- **Screen**: a "theory" panel (an overlay: memory "everything physical is spectral; only overlays are flat;
  controls off the grid") listing presets and knobs, an area brush over the bench's squares, and in the readout
  each reading's shadow value beside it.
- **C API**: no new function is needed for knobs (they are commands, `cg_lab_command`, chem_api.h:104) nor for
  side-by-side state (the report and the view carry the shadow's readings). A host that draws a shadow's bench
  needs its view: a `cg_ui` concern (the Ui owns its one lab today, ui_impl.hpp:295), through the existing
  `cg_ui_frame` and draw list. The Godot host stays a thin painter.

---

## 8. Tests

### 8.1 Each knob alone (lab_tests, one case per knob, at its source's conditions)

Each test sets one knob, runs a small bench, and checks the closed form the knob makes exact:

| Knob | Test |
|---|---|
| S1 ideal | copper sulfate's solubility equals its ideal Ksp's closed form; the solvent's activity is 1 − Σm/55.51 to rounding |
| S2 ideal | oil and water stand as one layer; each activity equals its mole fraction |
| V1 off | a flask of water heated 20 → 80 °C expels no water vapour beyond its gas law; its liquid volume is constant |
| V2 off | a sealed liquid vessel's layers take their 25 °C volume at any pressure |
| V3 off | a capillary's rise is 0; Y1's books are empty |
| H1 off | a hot beaker's column + rings energy is constant to a quantum over an hour |
| H2 off | a beaker's warming by a burner equals q / (m c) of its contents alone |
| H6 isothermal | an exothermic dissolution stays at the bath's T to the network's tolerance; the bath's energy equals −ΔH ξ |
| K1 instant | the formerly rated reaction holds P1 every step |
| K2 off | the dissolution rate equals the surface law's, stirred or not |
| K3 no_barrier | sodium acetate does not supersaturate; ice does not supercool |
| M1 well_mixed | the column never holds more than one miscible layer |
| M4, M5 off | an open beaker's water is constant over an hour at room temperature |
| I1 truth | each reading equals the truth bit for bit |

Each also checks **its default is unchanged**: the bench's digest with the knob explicitly set "on" equals the
digest without it (and the session goldens, `make sessions-check`, pass untouched).

### 8.2 Knob-aware invariants and their self-tests

Each invariant whose meaning a knob changes gets a self-test that fires on a corrupted trace *under the knob*
(the catalogue rule, CLAUDE.md "Invariants over examples"): L1 (NRTL) fires on γ ≠ 1 under ideal liquids and on
γ = 1 under NRTL; P1 fires on a K1-instant reaction left off its equilibrium and does not fire on an inert one; E1
fires on any exchange along a mouth whose cell says M4 off; a new **K0** ("an off process moves nothing"): no
ledger entry of a process that a cell's knobs turned off (the trace knows each entry's process? verify: the ledger
has `kind`, `work`, `crossing`, `conducted` flags, world.hpp:284-310, not a process id; `StepFlows` has per-process
sums, sim.hpp:40-47, which K0 can read instead).

### 8.3 Invariants under every combination: a sampled sweep

- Core: extend `run_thermal_world` (native/tests/test_sweeps.cpp:264) with a random knob mask per world (and
  per cell for the process bits), drawn from the seed, so each of the sweeps (:505, :516, :528; scaled by
  `CHEM_SWEEP_WORLDS`, default 2000) runs every invariant under random knobs. A seed's knobs are in its failure
  message, as the seed is (:491-492).
- Model knobs: the same sweeps once per variant table (4 variants: builtin, DH only, ideal, ideal with no
  expansion), the table chosen by the seed.
- Lab: a sweep over benches × knob sets: a covering array of strength 2 over the 30-odd knobs (every pair of
  knob settings at least once: about 20-30 rows by the usual greedy construction, against 2^30), each row run on a
  bench chosen by the seed through a short play (a pour, a heat, a stir, a wait) with every invariant checked.
  Split into ctest parts (`// ctest: parts N`, CLAUDE.md "Testing") to keep each entry under the fast tier's 10 s.
- Mid-run toggles: the same rows with each knob switched at a random command boundary (catches stale memos,
  finding 7), and saved and loaded across the switch (D2).

### 8.4 Determinism

- D1 with knobs: the same commands, steps grouped differently, checked and unchecked, under each preset: the
  same digests (the existing D1 test, run per preset).
- D2: a lab with knobs, areas and a shadow, saved after every command (as the demo's D2 test does), continues
  digest for digest.
- D4: a session per preset, recorded once its stage lands (new records, not re-recorded old ones).

### 8.5 Side-by-side

- Identity: a shadow with no knobs changed equals the main lab's digest at every command boundary, on one thread
  and on two.
- Divergence: a command refused in the shadow marks it and changes nothing in it (L1, lab).
- Cost: `chem_tool study speed` with a shadow, against the budget (GAME_SPEC §19).

### 8.6 Metamorphic

A knob's off is the limit of its parameter: H1 off equals `loss` × 1e-9 within the network's rounding; K2 off
equals stirring at a huge dissipation; M4 off equals the mouth's path made 1e9 times longer. Each such pair is a
test that the off branch is the limit and not a different model.

---

## 9. Open questions and risks

1. **Per-vessel model knobs** (one ideal beaker beside a real one in one world) need T2 to book a model change on
   matter that crosses (a "relabelling" entropy at the crossing). Entropy is not additive per parcel in a
   non-ideal mixture, so the booking has no clean form. Proposal: not offered; a shadow lab instead.
2. **H2 off and the burner**: the burner's edge to the floor ring must move to the column. Every heater (spirit,
   Bunsen, hotplate, mantle) must follow the same rule.
3. **V1 off and mercury**: either exempt mercury from the variant (keep its density rows) or force the
   thermometer to the truth. The first keeps a thermometer meaningful in the theory lab.
4. **K1 instant for first-order decompositions** (malachite, the hydrates' dehydration): an instant
   decomposition at its Ellingham temperature is the thermodynamic textbook, but the student may expect the
   kinetic "it takes minutes". The preset should name which reactions it makes instant.
5. **The guide under knobs**: instant equilibria and well-mixed columns change what limits the step; M4's
   converge scenarios (data/converge/) need a run under each preset before a preset is offered.
6. **`bubbling_` and other per-step derived state** (sim.cpp:539-540, :773) are not in the save (lab_save.cpp has no `bubbling`: grep): a knob
   that reads them (K5) needs D2 checked.
7. **A shadow's picture** doubles the GPU pass for its area; a first version shows readouts and plots only.
8. **The study aids** (calculator, planner, conditions) should answer in the lab's model when a shadow or a model
   knob is active (the "ideal" they show is the theory lab's): they read `builtin_species()` today
   (conditions.cpp, calculator.cpp:83).
