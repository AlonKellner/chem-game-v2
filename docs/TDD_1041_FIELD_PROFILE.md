# TDD 1041: A field-ordered column is one cell with its sedimentation profile, not split; the cell-count invariant CC1

GAME_SPEC §6 "A front kept inside a layer" and "A solution's gradient", §18 CC1. Track T-SEP. Stacked on Stage 909, because the code needs it: 909's link ages and its removed step-splitting.

## Why (the user, 2026-12-23, through the inbox: request after 779, question 884)

The user saw seven cells between two liquids and restated the rule:

> nothing may create many cells to simulate the interaction of two; one cell with a profile, or two layers with a gradient on their link.

Stage 909 cured the fronts between layers. The field split remains (Stages 444 and 508): a layer that its field orders is halved, `SPLIT_ABOVE` on `field_contrast`, until a spun CsCl tube is the top cell plus 32 layers. The inbox answered question 884 with A: the profile of Stage 546, made general.

## What is there

**Stage 546's fronts** (`Simulation::Fronts`, `chem/lamm.hpp`) hold one solute's whole in a column as `lamm::PARTS` (512) shares of equal volume. They are carried by Lamm's equation (Scharfetter–Gummel flux, two implicit stages, L-stable), are saved, and are checked by FR1. The column's layers hold the whole numbers; a front only says where within them the solute lies. They are limited to neutral aqueous solutes under `DILUTE` (1 %) of the liquid's mass, ordered past `FRONT_ORDER`.

**The field split** has these parts:
- `strata.cpp` 3636–3680: the worst layer halved; `front_share = lower_halves`; their link `SETTLED`.
- `grow_columns` (1274, its test at 1323–1338).
- `ordered_as_one` (2292–2303) keeps the halves from merging by likeness.
- `drift_holds` (2304–2318) keeps them from merging by overturn.
- `CellMeta`'s `held_*` fields hold a field's state between steps.

## The design (A)

1. **Every dissolved species keeps a profile.** In a field-ordered column, every dissolved species takes a front, not only neutral dilute ones.
   - **A salt** drifts as its neutral pair. The cation's and the anion's fronts are carried as one, with the pair's buoyant mass, M₊ + M₋ − (v̄₊ + v̄₋)ρ, and the pair's diffusion coefficient, Nernst–Hartley's 2D₊D₋/(D₊ + D₋), so the zero current holds. The sedimentation potential is read from the two, as Stage 444's is.
   - **Liquids** that mix (ethanol in water) take a front the same way.
2. **Concentrated solutes.** Each part's density, activity and partial volume come from the profile:
   - each part's composition is the layer's whole, scaled by each species' share in that part;
   - its density comes from `liquid_density`, its rest exponent σ from `rest_exponents`.
   σ is taken per gap from the step's start (lagged one step, as the column's other fields are). This makes CsCl's gradient form itself (Ifft, Voet and Vinograd 1961), and a dilute solute stays as Stage 546's.
3. **No split.** The field split is removed (`SPLIT_ABOVE`'s field path, `lower_halves` as a split's, `ordered_as_one`, `drift_holds`, and the `held_*` state where nothing else reads it). A column's layers are made by pours, new phases and partings only, and a field-ordered layer stays one cell.
4. **What reads by height reads the profile:**
   - `draw_at` and `Simulation::profile`;
   - the scanner (`lab_centrifuge.cpp`);
   - `graded_of` (the bands drawn graded);
   - `held_by_height`;
   - a bead's isopycnic height, which is the local density's from the profile (T-SEP-11's banding).
5. **CC1 (§18).** A column's cell count changes only by a pour landing, a new phase, a parting or an overturn's merge, never by a front or a field.
   - The step trace gets `Layered{top, cells_before, cells_after, why}` for each change, and CC1 holds each column's count against the entries.
   - Self-test: a corrupted trace in which a count rises with no entry, or with the entry `why = field`.
   - Before 1041.4's removal, CC1 fires on today's field split; that run is the proof.

## The census (1041.0)

**The probe** (a scratch hook, not committed, as 909.0's): a counter at the field split in `stratify` (`strata.cpp`, the
`if (at < n)` block), and after its last `close_up` the most layer cells (the cells under the top that hold anything) any
column reached, printed at exit under `CHEM_CC_PROBE`. Every experiment's strict run (`chem_tool verify ID`), all 113, on
GitHub's runners (`run/stage-1041/7217e8601`, 112 runner-minutes; 2665 s the longest shard).

| Experiment | Most layer cells under the top | Field splits |
|---|---|---|
| isopycnic | 32 | 192 |
| spin_a_solution | 32 | 192 |
| ethanol_rises | 32 | 192 |
| soap | 5 | 0 |
| emulsion | 4 | 0 |
| separating_funnel | 4 | 0 |
| density_column | 3 | 0 |
| divider | 3 | 0 |
| extraction | 3 | 0 |
| oil_and_water | 3 | 0 |
| triiodide | 3 | 0 |
| battery | 2 | 0 |
| electroplating | 1 | 0 |
| iodide_electrolysis | 1 | 0 |
| sedimentation_velocity, sedimentation_equilibrium, settle_or_spin, spin_law and the 95 others | 0 | 0 |

- **Three experiments split by field, and all three run to the cap.** isopycnic, spin_a_solution and ethanol_rises each
  reach `MOST_LAYERS` (32) under the top, made by 192 field splits. Those are the records 1041.4 moves.
- **The other centrifuge experiments do not.** sedimentation_velocity, sedimentation_equilibrium, settle_or_spin and
  spin_law reach no layer cell under the top: each column stays one layer, in its top. They are not expected to
  move by the split's removal, only by 1041.2–1041.3's profiles where their column is field-ordered.
- **Every other column's cells come from pours and partings.** soap, emulsion and the funnels part liquids;
  density_column's are its pours. Their counts are their own, and they split none.
- titration's verify exited 1 in this run; it has no layer cell and no split, and the failure was not looked into here.

## Phases

| Phase | What | Test |
|---|---|---|
| 1041.0 | Census: the benches and experiments that split by field today, with their cell counts; the records expected to move | done ("The census" above) |
| 1041.1 | CC1: the trace's `Layered`, the check, its self-test | done: `test_sedimentation.cpp`, CC1 fires on a corrupted trace and is quiet on a parting; it fires on main's split (below) |
| 1041.2 | Fronts for every dissolved species of a field-ordered column; salts as neutral pairs | the pair's zero current; the Lamm limit at 4,000 g; Mason–Weaver's transient |
| 1041.3 | Per-part density and σ from the profile | CsCl's self-formed gradient against Ifft's (3 %, the source's own limit); a dilute solute as Stage 546's, bit for bit where nothing is concentrated |
| 1041.4 | The field split removed | CC1 green on every sweep; a spun CsCl tube stays one layer |
| 1041.5 | Readers by height read the profile | beads band at their isopycnic height (`test_isopycnic`); drops drawn at a height |
| 1041.6 | The layer-count tests (≥2, ≥16, ≥8 layers) become profile tests at the same sources' limits, written before the runs | as named |
| 1041.7 | Records, pace, docs (GAME_SPEC §6, §18 CC1, §20), CHANGELOG, ARCHITECTURE | `make records` |

## CC1 as built (1041.1)

- **The record.** `StepTrace::layered`, a `Layered{top, cells_before, cells_after, why}` for each change of a column's
  count of layer cells. `strata.cpp`'s `stratify` notes one at the end of each of its parts, and `split_vessel` notes
  one too. So does the lab's gentle pour (`push_surface`, through `Simulation::layers_changed`).
- **Kept between steps.** The record is cleared as a step's trace is taken, not as the next step begins. A command made
  between the steps (a pour laid on, a divider put in) is so in the next step's trace, as its ledger is.
- **A sixth cause, `Divided`.** A vessel split by a partition, each layer sharing with the one beside it (Stage 112).
  The first test run found it, and the lab's gentle pour (a `Pour`), firing CC1 unrecorded.
- **The diffusion part is noted as `Front`.** A layer that diffused away whole lowers the count, which CC1 allows; a
  layer made there would fire.
- **`check_all` passes over the field split until 1041.4.** It runs CC1 with a field's entries allowed
  (`FIELD_SPLIT_KEPT`), so every checked run stays green meanwhile. `check_CC1` itself fires on them.
- **The proof.** A salt column at 4,000 g: CC1 fired once in 200 steps, on the field's split, and on nothing else.

## Records expected to move

These move: isopycnic, spin_a_solution and ethanol_rises (1041.0: the three that split by field); sedimentation_velocity and sedimentation_equilibrium only where 1041.2–1041.3's profiles reach them. Readings beyond resolution go to the approvals list (land first, approve after; Stage 597).

## Shapes against the grid (measured)

The question: can a few-parameter shape of a known form replace the 512 shares of Stage 546's fronts, and with how many
parameters? The study is `tools/research/sedimentation_shapes.cpp`, research code only. It is built against
`libchem_core.a`, with its build line in its head, and runs in about 10 s.

**The reference.** The grid is the kernel's own `lamm::carry` on 512 parts. Each sample time is reached in 400 calls;
the grid's own time error (the same run in 100 calls) is under 1e-5 everywhere.

**The kernel's own calls.** Sucrose's σ and D, and caesium chloride's density, rest exponent, activity and ions' D, come
from the kernel (`rest_exponents`, `liquid_density`, `activity`, `diffusion`). BSA's constants are the brief's.

**The limits.** They were set before any run: the L1 of the 512 shares against the grid's under 0.01, and for CsCl
also under 0.03. Every share vector sums to one, so L1 is the fraction of the solute placed wrong. Also reported, with
no limit of its own: that L1 over the grid's own departure from uniform. Nothing is fitted. Every coefficient is a
closed-form projection or a closed form.

**The cases.**
- Sucrose: 4,000 g over 5 cm. σh = 0.103, h²/D = 4.8e6 s.
- BSA: 100,000 g over 1.2 cm. σh = 85.0, h²/D = 2.4e6 s.
- CsCl: a mean of 1.7 g/mL (7.60 mol/kg), 44,000 rpm, the column 5.9–7.1 cm from the axis in one cross-section, 25 °C.
  Here σh = 0.199 and h²/D = 7.0e4 s, with D = 2.05e-9 m²/s (Nernst–Hartley, the kernel's ions).

**The shapes.**
- Rest: Boltzmann's `e^{σz}`.
- Transient: Mason–Weaver's series. N parameters are the rest and N−1 modes `e^{σz/2}(cos kz + σ/2k sin kz)`.
- Early: the meniscus's and the floor's exact half-line solutions laid over one another. They are closed forms (Laplace)
  with no free parameter: `1 − ½erfc(Y₋) + (½ + ux/2D + u²t/2D)e^{ux/D}erfc(Y₊) − u√(t/πD)e^{−Y₋²}`.
- Stop: cosines, or the floor's exponential diffusing against its image, which takes 2 parameters (the amount and σ).
- CsCl transient: a Galerkin projection of the nonlinear Lamm equation onto N Mason–Weaver modes of σ_b, the σ at the
  mean concentration in mid-column.
  - Its test functions carry the weight `e^{−σ_b z}`. The ends' flux is held at nought weakly and the mass exactly.
  - σ(z, c) is read at the quadrature points each evaluation.
  - It is stepped by ETD2RK. Halving its steps moves L1 by at most 3e-11.
- The grid's σ in the CsCl runs: each gap's σ is updated every call from its own parts' concentration (lagged).

| Case | Shape | N | L1 against the grid, over t D/h² | Holds 1 % | Cost a step |
|---|---|---|---|---|---|
| sucrose rest | Boltzmann | 1 | 5e-14 | yes | – |
| sucrose transient | MW series | 1 | 0.026 (1e-4) … 0.0099 (0.1) … 0 | from 0.1 (3 % always) | 0.003 µs |
| sucrose transient | MW series | 2 | 0.0030 (1e-4), 0.0012 (0.01), 0 (0.05) | always | 0.003 µs |
| sucrose stop | cosines | 2 | 0.0030 (1e-4) … 0 | always | as above |
| BSA rest | Boltzmann | 1 | 3e-15 | yes | – |
| BSA transient | half-lines | 0 (σ, D, age) | 1e-4 to 0.007; 0.0104 (0.01); 0.70 (0.02) | to 0.007 | 512 erfc a read |
| BSA transient | MW series | 48 / 32 / 20 / 16 / 1 | 0.0016 (0.003), 1e-4 (0.005, 0.007, 0.01), 4e-5 (0.02) | from 0.003 | 0.005 µs at 32 |
| BSA transient | MW series, any N | – | 0.26 at 0.001, 4.1 at 1e-4 (double's cancellation) | **fails before 0.003** | – |
| BSA stop | floor's image | 2 | 7e-4 (1e-4) … 0.0016 (0.05); 0.025 (0.1); 0.48 (1) | to 0.05 | – |
| BSA stop | cosines | 64 / 24 / 8 / 4 / 2 | the least N within 1 % at 1e-4 / 1e-3 / 0.01 / 0.05 / 0.2 | yes, N falling | 0.6–29 µs to read 512 |
| CsCl rest | equilibrium ODE (the kernel's ρ, a) | 1 + the salt's table | 4.5e-10 | yes | – |
| CsCl rest | Boltzmann at σ_b | 1 | 5.8e-5 (0.1 % of its structure) | yes | – |
| CsCl rest | σ ∝ r, `e^{sω²r²/2}` | 1 | 1.2e-3 (2.5 % of its structure) | yes | – |
| CsCl transient | Galerkin | 1 | 0.049 (1e-3) … 0.0026 (0.3) … 1e-4 | from 0.3 | 0.26 µs (N 4) |
| CsCl transient | Galerkin | 2 | 0.0053 (1e-3), 0.0024 (0.01), 6e-4 (0.1), 1e-4 | always (3 %: N 2 too) | 0.26 µs |
| CsCl transient | Galerkin | 8 | 3e-4 (1e-3), 1e-4 (0.01), 0 | always | 0.69 µs |
| CsCl transient | linear MW at σ_b (no density read) | 8 | at most 7.3e-4 | always | 0.003 µs |
| CsCl stop | cosines | 2 / 4 | 0.0054 / 0.0017 (1e-3), falling | always | – |
| any | the grid, 512 parts | 512 | (the reference) | – | 12 µs a sub-step |

Where L1 is read against the profile's own structure (L1 over the grid's departure from uniform), the CsCl Galerkin
needs, by time:

| t D/h² | 1e-3 | 3e-3 | 0.01 | 0.03 | 0.1 | 0.3 | ≥ 1 |
|---|---|---|---|---|---|---|---|
| least N within 1 % of the structure | none ≤ 32 | 24 | 12 | 5 | 3 | 2 | 1 |
| least N within 3 % of the structure | 24 | 12 | 6 | 4 | 2 | 2 | 1 |

**Costs.**
- **The grid.** `lamm::carry` takes 12 µs a call of one sub-step (its setup's 1,022 exponentials included). A call takes
  1 + Dσ dt / (2 parts) sub-steps: a 2,000 s step is 2 for CsCl and 18 for BSA.
- **The grid's σ.** Reading it from a table costs 0.9 µs a column. Reading it the kernel's own way, part by part
  (`liquid_density`, `rest_exponents`, `activity`), costs 1.4–3.1 µs a part, so 0.7–1.6 ms a column a step.
- **The Galerkin.** It reads σ at 4N points a step: 46 µs at N 4 and 91 µs at N 8 through the kernel.
- **The dilute series.** It is exact in time, so a step costs N multiplications. Reading the 512 shares back costs 512N
  multiply-adds.

### What fails

1. **Mason–Weaver's series at large σh, early.**
   - For BSA (σh = 85) the series is a sum of terms as large as `e^{σh/2 − (σh)²τ/4}`. They cancel, so in double precision
     it fails before τ ≈ 0.003, at any N: L1 is 0.26 at τ = 0.001 and 4.1 at 1e-4.
   - Its partial sums below N ≈ 16 are wrong by 1e5–1e14 until τ = 0.01.
   - **The two half-lines hold it instead** (L1 ≤ 1e-4 to τ = 0.007). They fail once the meniscus's boundary reaches the
     floor's layer (0.0104 at 0.01, 0.70 at 0.02).
   - The switch to the series is at τ ≈ 0.005–0.007 (N = 32 or 20 there), and the rest alone holds from τ = 0.02.
2. **The floor's image after a stop** fails once diffusion reaches the top wall (τ ≈ 0.1); the cosines take over, at
   N ≤ 4 by then.
3. **Grid-matching at the first instants of a steep stop.** Cosines from the grid's own rest stall at L1 0.0013 at
   τ = 1e-4 for N ≥ 128. That is the grid's discrete diffusion against the continuous one, the grid's error and not the
   shape's.
4. **CsCl's structure at τ ≤ 0.001.** The profile departs from uniform by L1 0.0004 there. The brief's absolute limits
   hold at N = 2, but no N ≤ 32 holds 1 % of that early structure (N 32 is 1.5 % of it).
5. **The kernel's `rest_exponents` is not the rest exponent of a concentrated salt.** It is the buoyancy term alone,
   (M − v̄ρ)g/RT. With it as each gap's σ, the grid rests at 1.603–1.810 g/mL, a rise **1.51 times** the equilibrium
   ODE's (1.634–1.771). The ODE's rise, 0.137 g/mL over 1.2 cm, is Ifft's β at 1.7 g/mL (ω²r/β gives 0.139).
   - The σ that makes the right rest is `rest_exponents / (d ln a± / d ln c)` (16.6 against 25.0 1/m here).
   - 1041.3 must divide by that factor, or carry the activity's gradient in the flux as Stage 444's drift does with
     `ln_gamma`. Otherwise its CsCl gradient misses Ifft by 50 %, not 3 %.
6. **The CsCl nonlinearity is weak in this case.** Mason–Weaver's linear series at σ_b (no density read at all) is within
   7.3e-4 of the nonlinear grid, and a uniform Boltzmann is within 5.8e-5 at rest.
   - In this column, σ falling with density (the activity's factor rising) almost cancels σ rising with r. The r-only
     shape `e^{sω²r²/2}` is 20 times worse than the uniform one.
   - A column whose σ varies more (a steeper rotor, or a wider density range) would need the Galerkin's density read.
     This study does not measure that.

### Recommendation

- **Dilute (Mason–Weaver), any σh: the rest and N−1 modes, exact in time; nothing integrates.**
  - σh ≲ 1 (sucrose): N = 2 holds 1 % at every age; the rest alone holds 3 %.
  - σh ≫ 1 (BSA): until τ ≈ 0.005, the two half-lines (no parameters beyond σ, D, the age and the amount). After that,
    N ≈ σh/3 modes (N = 32 at τ = 0.005, 16 at 0.01), falling to the rest alone by τ ≈ 0.02.
  - A column's state is then (amount, σ, D, age), plus the start's projection where the start was not uniform: at most
    about 32 numbers, not 512.
- **Spin, then stop:** the floor's image (2 parameters) until τ ≈ 0.05, then cosines, N ≤ 4 after τ = 0.05. For a mild
  column (sucrose, CsCl), cosines with N = 2–4 throughout.
- **Concentrated (CsCl):**
  - At rest: the equilibrium ODE, `d ln c/dr = σ(c) ω²r` with σ from the kernel's density and activity (the corrected σ
    of point 5). One parameter, the mass, over a table of the salt built at build time.
  - The transient: the Galerkin projection on Mason–Weaver modes of σ_b with σ read from the profile, N = 2 for the
    brief's 1 % and 3 %, and N = 8 to stay within 3e-4. Reading σ at 4N points through the kernel is the step's whole
    cost (about 90 µs at N 8). A table of σ(c) built ahead makes it under 1 µs.

## The design built (the inbox, question 943, A, on the user's behalf, 2026-12-23)

This supersedes "The design (A)" above, where the two differ. It follows the one model: GAME_SPEC §6 "Cells and profiles", REDESIGN §3.

**No 512-part grid and no field split.** Stage 546's `Simulation::Fronts` and `lamm::carry`, and Stages 444's and 508's split, are removed. A field-ordered layer is one cell. Each dissolved species in it keeps a few-parameter shape, chosen per case as follows.

**Dilute** (Mason–Weaver):
- The rest is Boltzmann's exponential, the amount alone.
- On the way: the rest plus Mason–Weaver's own modes, N of them, with N following its own error bound each step (1 % L1, set first). The study had N falling from 16 to 1 for BSA at 100,000 g, and N = 2 for sucrose.
- Before τ = tD/h² of 0.005: the meniscus and floor closed forms, with no free parameter. The series cannot be summed that early.

**Concentrated** (CsCl):
- The rest is the equilibrium ODE, d ln a/dr = M(1 − v̄ρ)ω²r/RT, with the kernel's density and activity.
- On the way: a Galerkin on the same modes, N following its bound (8 at most in the study).
- σ is read from a table built ahead of time (GAME_SPEC's precompute rule).
- The fix: `rest_exponents` gains d ln a±/d ln c. Without it, CsCl's rest is 1.51× too steep. With it, the gradient is 0.137 g/mL over 1.2 cm, against Ifft's 0.139.

**Spin, then stop:** the floor's image, then up to 4 cosines.

**Beads:** a Gaussian band at the isopycnic height (Meselson–Stahl–Vinograd), with three parameters: centre, width and amount.

**Splits, and only these:**
- a new phase;
- a pellet or bed at random close packing (0.64 for spheres, sourced);
- a cream, by the emulsion stages' film law;
- a parting;
- a shape's own fit failing: two bead bands farther apart than 3 widths become two cells, merged again when one band fits within 1 %.

Never by steepness.

**Reactions** in a profiled layer are summed over 8 quadrature points that hold no state, through `parts(cell)`, the read Chem's 1045 takes: each point's share of the volume and its concentrations.

**Cost:** about 1 µs a step, against 12 µs a sub-step for the grid.

**Records:** isopycnic, spin_a_solution and ethanol_rises (the census); readings beyond resolution go to the approvals list. The TDD states the largest N used.

## As built (1041.2–1041.4)

**The kernel.** `chem/sediment.hpp` (`src/sediment.cpp`) holds the shapes, pure functions of a few numbers; `src/strata.cpp`
places them in each layer (`shapes_of`, memoised per tick) and steps the one kind with state (`carry_profiles`).

- **Dilute** (a species under a hundredth of its liquid's mass): `Series`, Mason and Weaver's rest and modes at the field of
  the layer's middle, N each step the least whose tail's L1 bound is under 1 % of the whole and of the profile's own
  structure (the rest's, or while it forms, what has moved: 2 |σ| D t / h). Before t D/h² = 0.005 (`EARLY`) the meniscus'
  and the floor's half-lines (Laplace's closed form, `erfc`/`erfcx` ported from fdlibm into `sediment.cpp`: the
  flames' and plumes' solvers key on `math.cpp`). The largest N the tests saw: **22** (BSA's σh 85 just past the
  half-lines); sucrose's 1 to 5.
- **A field changed** (spun, then stopped or slowed): the profile held (Stage 474's epoch) less uniform, `relax`ed in the
  field now: under t D/h² = 0.001 (`EARLY_RELAX`) the start itself, moved inside by D t (f'' + σ f') and at each end by the
  flux it held let into its wall (g 2√(Dt) ierfc); after, its projection on this field's modes (64 at most); a steep rest
  (σh over 10) let go at no field, the floor's image to t D/h² = 0.05. Checked against a 20,000-volume Crank–Nicolson
  (σh 0.009, 2 and 8; with and without a field after): at most 0.6 % of the structure.
- **Concentrated** (a hundredth of its liquid's mass and more): eight Galerkin modes (`Simulation::profiles()`, saved, not
  read by the step), ETD2RK, trimmed by their bound; at rest (a step moves them by under a tenth of the bound over the
  first mode's fade) the equilibrium by height, d ln p / dy = σ(y, p), RK4 on 64 steps, shot to mean 1. σ(y, p) is read
  from a table each layer's state makes at first use (65 rows of p from 1/64 to 4, at the room's pressure and at
  1e8 Pa), each row the liquid where the species stands at p of its mean, the solvent filling the same room.
- **The solvent** is what fills the room the others leave at each height (`fill_room`: Newton on the solution's own
  volume), not their mean partial volumes' complement.
- **`rest_exponents`**, the fix: each σ over d ln a / d ln c, c the amount over the solution's volume (a molality's
  slope read it 1/(1 − φ) too steep: NaCl 3 M 6.6 %), its activity read at whole quanta either side (a protein's
  2,000 quanta, read a part in a thousand either side, rounded to a slope 0.78), and at a pressure over the room
  the partial volume's rise (Hearst, Ifft and Vinograd's flattening, 2 % at the SW 55's foot). The same factor makes
  the diffusion faster (D d ln a / d ln c): the speed, D σ, is the ideal one.
- **Beads**: `Simulation::band`, a Gaussian at the height where the layer's density by its profile is the bead's, its
  width the beads' own diffusion against the gradient's pull (Meselson, Stahl and Vinograd), derived, never state. No
  cell is split for a band: one species has one isopycnic height, so its band never fails its own fit.
- **`parts(cell)`**: Gauss's eight points by height, each its volume's share and its concentrations, its whole quanta by
  largest remainders (they sum to the cell's exactly); no state. Reactions still read the cell's mean (§20
  `reactions_at_a_layers_mean`, Chem's Stage 1045).
- **Removed**: `chem/lamm.hpp` (the 512-part grid, FR1), the field's split and its helpers; CC1 never allows a field's
  split. A save's `profiles` replaces `fronts`, which an older save still carries and is read past.
- **Cost**: a series built 1.4 µs (sucrose) to 5.2 µs (σh 85, N 22), read 1 µs a height; a Galerkin step of 8 modes
  9 µs; an equilibrium by height 126 µs (made where a concentrated rest is read); Stage 546's grid was 12 µs a sub-step.

**Measured.** CsCl at 1.39 g/mL, 40,000 rpm, eleven days in the SW 55 Ti: one layer cell (it was 33), its density by height
within 1.8 % of Ifft, Voet and Vinograd's gradient under its pressure from 1.19 to 1.66 g/mL. NaCl 3 M at 4,000 g and
100,000 g, ethanol at 100,000 g: one cell, RT Δ ln a between foot and top within 2 % of the buoyant weight. A spun sugar
stopped: within 0.3 % of its structure of the equation solved apart, days 1, 5 and 30. NaCl's sinking against Mason and
Weaver's closed form at its activity's slope: within 0.6 %. Haemoglobin at rest (12,000 rpm): 64,850 g/mol against 64,610.

**A rotor's field and section.** Mason and Weaver's shapes are a uniform column's. In a rotor (the field rising with
depth, `top.field_gradient` not nought) the early half-lines are the field's own: the boundary leaves its end at that end's
speed and is carried as the field carries it (reach (e^(g t) - 1) / g, g = u w2 / a, the strain rate), stretched (its spread's
time (e^(2 g t) - 1) / 2 g), the plateau thinned by the flow's divergence, e^(-(g + u d ln A / d depth) t) (a sector:
(r_m / r_b)^2), the pile at the other end holding what the rest lost. A sector from 59.5 to 72 mm against those closed forms:
plateau within 0.1 %, boundary within 0.01 %, amount within 0.3 %. A rotor coming up to speed carries its young profile on
(the held epoch's drift counted in this one's time), not relaxed. Haemoglobin read off the scan: 4.04 S (Squire and
Himmel's 4.22), 6.04e-7 cm2/s (6.02e-7), 64,960 g/mol.

**Let go.** A young steep profile let go at no field (a stopped run) is its own closed form, the boundary spread on and the
pile the floor's image of an exponential holding what it held, until its spread is a sixth of the layer, then its cosines
projected from that. Haemoglobin stopped after 90 min at 60,000 rpm, against a 20,000-volume solve, 1 min to 5 days: within
0.65 % of its structure (the young form, D t f'', was 30 % wrong at the floor's pile).

**The lab reads the profile by the vessel's shape**: a draw maps its volume to the height in the layer by the glass's
level, a picture's slabs each hold the volume the glass holds between their heights (a round foot or a sector holds less
low down than an even section), and the solvent of each slab is the room its solutes leave. A single spun cell (no layer
cells under its top) is graded by its own profile (the beads' bands).

**A tube out of a rotor (the strict tutorials' dip).** The ultracentrifuge links its chamber (or its windage, from the
mains) to a tube's lowest layer cell; the link was cut at the next step's field pass. A spun tube is now one cell, so the
link sat on the tube's own cell, which the screen took for a coolant's (`ItemView::condenser`) and drew at a condenser's
44 by 120: 23.7 px/cm against 8.2. A strict tutorial holds its clock while a step waits for its gesture, so no step came
to cut it, and isopycnic's and ethanol_rises' dip at 40 mm missed the tube ("Not now"). `unload_centrifuge` cuts it at
once; test_isopycnic's last case (it failed first: 8.216 at the bench's opening, 23.667 out of the rotor, the dip refused)
holds it.

**The section and the field in the dynamics (the inbox, 2026-12-24: in this stage, one general model).** Stage 474's
draw test (a 50 mL conical tube of 1 mol/kg salt spun a day at 4000 rpm, 5 mL drawn at its foot and at its top) read the
foot at +2.4e-4 of the mean (it asks +5e-4). Against the radial Lamm equation solved by finite volumes (the tip at 15.1
cm, 9.5 cm of liquid over a 3 cm cone, D 1.47e-9 m^2/s), three things parted them:
- the draw took a profile whose mean is 1 by height as if by volume: the cone's whole read 2 to 3e-4 short of the layer's
  amount. Each of the modes' profiles (and their rests') is now read over its own mean by volume, in the core
  (`shapes_of`, where the section varies: Gauss and Legendre's eight points on sixteen panels), so every reader by height
  (a draw, a density, a band) holds the layer's amount. The closed forms are left as they are: the sector's own make
  holds its amount (its plateau thinned as (r_m/r)^2), and a steep one's pile at its foot is no few parts' rule's (a
  draw dividing by its layer's mean read haemoglobin's plateau 0.90 to 1.41 against 0.74 to 0.62);
- past D t/h^2 = 0.005 the series was the uniform field's (sigma at the middle): a rotor's rise with depth and its
  plateau's dilution were gone (the core read the foot +3.74 and the top -2.17 e-4 at an hour, +7.74 and -7.74 at six);
- the dynamics took an even section, where what falls through a cone's mouth gathers in a volume falling as the cube of
  the height (the cone solved: +1.3e-3 and -7.6e-4; an even column with the rise, read by the cone: +4.8e-4 and -5.4e-4).
As built: the closed forms (the series, the meniscus' and floor's half-lines, the rotor's early form, let_go) are kept
where they are exact, an even section in a uniform field, or a front too thin to see either (sigma h past 60: the
velocity experiment's protein). Where the section or the field varies past the bound over the layer, any species
departing past a hundredth of the bound keeps Galerkin modes of Lamm's weak form over the section, int A chi dp/dt =
-int A chi' D (p' - sigma(y, p) p), its tests 1 (what it holds, kept exactly) and w psi_m (where A is even, the diagonal
system the ETD2RK already steps), by Alexander's L-stable two-stage SDIRK on each part's frozen sigma (parts of half the
slowest e-fold); N by the bound both ways (`galerkin_fit`: the tail under it dropped, two modes more while the last is
past it, 32 at most). The core holds it to Lamm's equation by finite volumes in the test (the 474 tube, a day: within
0.8 % of its structure at every height, its N 32; an even column 42 % off at the foot) and to the even system where a
section is given even; the 474 draw reads +1.43e-3 and -8.1e-4 (its checks pass as the old grid's did, now by the
cone's own dynamics). A salt's ions, concentrated or not, are taken from a hundredth of the bound in a section or field
that varies (the 474 salt departs by sigma h / 4 = 0.004, under the bound).

**The velocity experiment's mass (the inbox: "if one stays further from the truth than main's, find why").** After the
extension haemoglobin read 65.51 kg/mol (main 64.37, the truth 64.64). Read exactly (the knob `reading.resolution` off,
179 scans), s 4.042 S against the kernel's own 4.024 (Squire and Himmel's D 6.02e-7 at 20 C times its thermodynamic
factor 1.0006, the kernel's water at 0.9971 g/mL), D 6.005 against 6.024. The front's law put its meniscus at 59.39 mm,
the scan's at 59.60: the rotor's early form took its field and exponent at the layer's middle by volume (`at.depth`),
which in a sector stands 0.25 mm under its middle by height, so the front ran from a meniscus 0.25 mm out (the kernel's
thickness and the glass's level agree to 1e-4 mm). The series now takes its middle by height (its exponent scaled with
the field there). The sector's Lamm equation by finite volumes (Crank and Nicolson, 4000 parts), read by the scan's own
rule at the kernel's s and D, reads M 64.90; the closed form 64.89: what is left from the truth is the tutorial's own
formula (the ideal s/D with the 20 C water's 0.99821 where the kernel's is 0.9971) and the 0.01 mm reading, which alone
moves M by 0.5 to 0.6. test_analytical's last case holds s to the kernel's own within 0.15 %: read exactly now, s 4.0251
S and D 6.0206e-7 cm2/s (its own 4.0243 and 6.0236), M by the tutorial's formula 64.83. The record reads s 4.0245, D
5.969, M 65.38: its spread, read to 0.01 mm, puts D 0.9 % low (main's read it 0.5 % high, 6.054, and M 64.37).

**A young front let go in a sector.** Stopping the rotor brings haemoglobin's sigma h under 60 in a section that varies,
which took it onto modes: 8 to 32 modes cannot hold a front 0.5 mm wide in 12 mm, and out of the rotor its cell read a
hump of 6.4 g/L at its foot where the plateau's 0.68 stood (test_analytical's "out of the rotor"). A front a steep field
left (its held sigma h past 60), while it is young (D t / h^2 under EARLY when let go, its spread under a sixth of the
layer since), stays its closed form's, as `let_go` keeps it: thin, it sees neither the section nor the field.
`carry_profiles` takes such a species onto modes only after.
- A save holds a profile's modes up to MOST_GALERKIN (32), not GALERKIN_MODES (8): a sector's air read more and every save
  of a spun cell was refused ("a number that is not one").

## Pace (the coordinator: back within the records' 1.25 margin, the physics as it is)

`make pace-hold` first put 45 of 88 experiments dearer; after this work 3 (main merged to Stage 1236, the hold playing
each three times on this Mac), each by its rotor: `spin_law`'s dearest sample 1.41 of its record (at 100x 1.39, its whole
run at 100x 1.27), `settle_or_spin` 1.30 (at 100x 1.39), `sedimentation_velocity` 1.39 (its whole run 1.32, at 100x
1.37); `magnesium_oxide` is Wall's known. Against main's own tip measured here (f7e9d9974), work_all and work_most in G
instructions: settle_or_spin 5.95 and 0.71 against 5.18 and 0.557; spin_law 11.30 and 0.50 against 9.64 and 0.375;
sedimentation_velocity 8.49 and 0.228 against 7.10 and 0.182 (main's own rose from 6.73 since the stage's base).
What was cut, none of it a different number but by rounding:

- the weak form's matrices (mass, K0, K1, K2 and its basis at its points) made once for a fixed sixteen-panel quadrature
  and the most modes a fit can reach, kept while the section and the basis stand; a linear species' K and its factored
  M + gamma tau K kept by their exact key (n, parts, sigma's two terms, D, tau), so a step reads the same numbers kept or
  made; the basis by one exponential and a rotation (`basis_row`, `Galerkin::at`, `at_fractions`);
- the section at the weak form's points read once a layer and height; a moded profile's mean by volume from its weak
  form's first row (`galerkin_held`: the integral its step holds), not 128 reads of the series;
- the ideal exponents kept in a field of one per layer, keyed on its amounts, temperature and room (a field scales them;
  no head moves them), their drift terms read once with them; the slopes d ln a / d ln c in two parts, at no pressure and
  per pascal (the potential is straight in its pressure), joined at the head: a rotor coming down no longer reads them
  at each head; a table's row reads its bare and pressed exponent from one call;
- a layer whose every profiled species is moded reads no exponent for its shapes; the ions' drift once a layer;
  `placed` and the floor's density memoised by what they read; a load's view makes no slabs.

**The residue** is each dearest sample's: the rotor's spin-up or spin-down, where the field moves every step. Each step
there carries some ten species' modes through the weak form (a linear one's K and factors made again as its sigma
moves), reads the layer's floor density for its solids (`graded_of`, twice a step: before the walls and after the
strata), and makes a new table at each whole kelvin the rotor's windage crosses (65 rows). Main had none of these: its
tube was 33 cells at their means. In that sample this work costs 13.8 % (`carry_profiles`), 5.6 % (`graded_of`) and 4 %
(tables) of the run, against main's equilibrium at 33 cells there, which it saves (`settle` 3 % less).

## Records (made on the runners at the stage's last kernel)

- **Beyond resolution, listed for the user (`make approvals`)**, main's record, then this stage's, then the truth:
  - spin_a_solution: sugar's molar mass 322.60, now 351.57 g/mol (sucrose 342.30); the most moved, a tube's
    conductivity, by 7.4 of its resolution.
  - ethanol_rises: the top stronger in ethanol than the foot by 4.5205, now 4.7945 (the report's truth, the bench's
    own, 4.4785, now 4.6290; within its tolerance 0.5 both); the most moved, a spun tube's conductivity, 36.4
    resolutions (the tube a cell with its profile, not 33 by field).
  - isopycnic: its report unchanged; the most moved, a draw's pH, 7.55 resolutions (the bands are Gaussians at their
    densities' heights).
  - sedimentation_velocity: haemoglobin 64.37, now 65.38 kg/mol (64.64; read exactly 64.83: the paragraph above); s
    4.0193, now 4.0245 S; D 6.054, now 5.969e-7 cm2/s. Its readings stayed within the recorder's resolution.
  - sedimentation_equilibrium: 64.86, unchanged (64.64); its digest alone moved.
- **Within resolution, made again** (the lab reads each profile by height through its vessel's shape, a round or
  conical foot holding less low down; no reading past its resolution): emulsion, extraction, glassware, job, ksp,
  peroxide, redox_titration, separating_funnel, settle_or_spin, soap, standard_addition, titration, titration_curve,
  triiodide.
- boyle's record is main's own stale one, left to main.
- **After the pace work and main merged (to Stage 1236)** the same twenty made again on the runners (run 51654280690):
  the bits moved by rounding (the weak form's quadrature and recurrence, the slopes joined at their head, a moded
  profile's mean by its weak form's row), no reading past its resolution against the records above.
- **Fixed on the way:** a moded profile's mean by volume first read its section over its own height, not the layer's
  stretched to it: a tube out of its rotor (its liquid standing 14.6 mm, its profile made over 20.0 mm) read sugar's
  modes 1.57 times over where the reading over the layer's own depths has 1.21, and the three drops weighed sugar at
  391 g/mol (test_spun_solution's Stage 558 case: 6 % of its apparent 332.8). It reads 349.8 again, as before the pace work.
