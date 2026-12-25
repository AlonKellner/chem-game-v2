# TDD 1499: a tube's runs and ports as profiles on their links, solved over the step (Stage 1499)

T-CORE-11's open rest (`docs/roadmap/REDESIGN.md` §4, row T-CORE-11: "A column's interfaces, a tube's runs and its
ports each a profile on its link; the form a voltammogram and a chromatogram's band want. **Partly: Stage 452 ...; left:
heat across interfaces, a tube's runs, its ports.**"; `docs/roadmap/ROADMAP.md` row T-CORE-11: "left: tubes' runs and
ports"; R-CORE-1). Stage 452 left it in so many words (`docs/TDD_452_IMPLICIT_COLUMN.md` §1): "What is not a column's (a
split vessel's sides, a tube's slugs): two cells, Stage 112's aged profile: explicit as before."

The rule this design keeps (REDESIGN §3, the user, 2026-12-23; GAME_SPEC §6 "Cells and profiles"): one model, cells with
few-parameter profiles of a known shape and the gradient on the link between them; transport, readings and reactions
computed on the shape; no stored fine grid, no path special to a field or a device; a cell split only where its shape
cannot hold its state, by a test with a bound written first, merged where one shape fits both, never split by steepness
alone. **This design's profile family: a front on a link, two parameters per dissolved species (its variance and its
shear memory), its shape the bore's shear's ramp blurred by a Gaussian; a band is two fronts and the slug between them;
split by the tail's residual, merged where the middles' law already holds.**

Written as a design only (2026-12-25, for the build the next day): this document, and the failing cases in
`native/tests/test_tube_profiles.cpp` (§8). No code of the stage's yet.

| Phase | What | Status |
|---|---|---|
| 1499.1 | The front's law (`chem/profile.hpp`: `Front`, `front_after`, `front_crossed`, `spread_path`, `aris_time`, `taylor_dispersion`); its source and its gate (Aris's series, Taylor's limits) | Designed |
| 1499.2 | Stage 452's chain solve made one for columns and tubes (`linear_step`, `ions_step`, `neutral_moves` out of `strata.cpp`'s unnamed namespace into `src/chain.hpp`; `chain_step` public for the tests); the columns bit for bit | Designed |
| 1499.3 | `cross_tubes` as chains: each run of liquid slugs and its wet ports one system, solved over the step; the ports' law (the tube's front in series with the vessel's disc) | Designed |
| 1499.4 | The fronts as state: `Edge::fronts`, set between processes; saved (migrated from `age`); D6; the knob (Dispersion off: a limit) | Designed |
| 1499.5 | The ports' inflow: what differs in what is dissolved begins its own slug; split by the tail, merge where one shape fits (`tend_tube`) | Designed |
| 1499.6 | Invariants TF1 to TF3, their self-tests; FP1 kept | Designed |
| 1499.7 | Records: the digests that move (§6), judged by their readings | To measure (on the runners) |
| 1499.8 | The user's review | |

## 1. Today's tube model

**Representation.**

- A tube (`native/core/include/chem/world.hpp:556`, `struct Tube`): a path, a bore, a row of cells (`cells`) joined in
  order by run edges (`runs`, `runs[i]` cells i to i+1), an end edge at each end (`end_a`, `end_b`) to a vessel's cell at
  a port's height, a `gel` flag (Stage 110). The lab makes rows of 16 cells (`native/game/src/lab_tubing.cpp:333`, `:493`;
  a thermometer's stem `STEM_CELLS = 16`, `native/game/src/lab_thermometer.cpp:19`).
- A cell of the row (`CellMeta::tube`, `world.hpp:527`): rigid, its volume the span of the bore it fills. The cells that
  hold something are the slugs; each slug is uniform (one state, one temperature, no internal profile).
- An edge is a tube's (`Edge::tube`, `world.hpp` §Edge, "A tube's own: a run ... or the edge at one of its ends") and keeps
  one gradient number, its front's age (`Edge::age`, `world.hpp:212`; set by `World::set_age`, `world.hpp:1200`); saved
  since Stage 112 (`native/game/src/state_tables.cpp:1109`) and held by FP1.

**Flow.** Slugs are Lagrangian (TDD 95): an interface's move is a volume solved in the closure
(`native/core/src/closure.cpp`, the faces; applied at `:2214`, `World::resize_slug` and work along the runs). Nothing but
work crosses an interface. At an end, what leaves is the end slug's matter at the slug's **mean** composition, a share of
each species (`closure.cpp:2100`-`2125`, `x.share` of `part.liquid_amounts`), hopped down the row's empty cells and across
the end edge (`:2147`-`2170`). What comes in alike the end slug joins it (`closure.cpp:572`); unlike, it begins a slug of
its own in the row's free end cell (a ghost, `closure.cpp:67`). So a slug of liquid already travels a tube without many
cells: its front moves as its matter does.

**Order along the row** (`native/core/src/tube.cpp:195`, `tend_tube`, each step before it settles): alike neighbours are one
slug (`tube.cpp:281`, `slugs_alike`, `native/core/src/strata.cpp:6193`: the column's contrast under `MERGE_BELOW = 0.1`,
`strata.cpp:45`, in units of `FRACTION_UNIT = 1e-3` of mass fraction, `strata.cpp:49`, `contrast` at `strata.cpp:132`); a
slug shorter than half its bore rides in its neighbour (`tube.cpp:292`); packing, parting of gas from liquid, the
weight's split.

**Heat** along a tube: the run's conductance, k A over the middles' distance (`tube.cpp:117`, `configure_tubes`), in the
heat network, which is already solved over the step (Stage 116: backward Euler over the step and its halves,
`native/core/src/sim.cpp:1384`). Nothing for this stage.

**What is dissolved** (Stage 110; `strata.cpp:6318`, `cross_tubes`, the step's part `Cost::Ports`, `sim.cpp:6425`, after
`tend_tubes`, `sim.cpp:6424`):

- `touch_ports` (`strata.cpp:6259`) makes, once, an aqueous edge from each end slug to the vessel's layer its port lies in.
- Each port and each run between two liquid slugs exchanges **explicitly, edge by edge**: `diffusion_moves` (Stage 112's
  aged front: two uniform media met at a sharp step `age` ago carry dc sqrt(D/pi) (sqrt(age + dt) - sqrt(age)) through
  the bore's area, until the front is wider than the middles are apart; `front_path`, `strata.cpp:69`), its quanta carried
  by `carry_over` keyed by the edge and species, applied at once (`strata.cpp:6345`-`6360`), runs in index order
  (`:6375`-`6382`), then each edge's age a step older (`:6389`-`6411`).
- A port's "middles" are half the end slug's length plus half the bore (`strata.cpp:6369`): the vessel's side is treated as
  a medium like the tube's.

**Stage 452's implicit column** (`strata.cpp:2544` `thomas`, `:2572` `linear_step`, `:2653` `ions_step`, `:2596`
`dense_solve`, `:2350` `neutral_moves`; used at `:4378`, `:4424`, `:4453`, `:4534`): each gap's law linear in the step's
end amounts, a tridiagonal (neutral) or block-tridiagonal (ions, no current) system, an M-matrix whose columns sum to one.
All of it in `strata.cpp`'s unnamed namespace, reached by the column alone.

## 2. What fails

1. **A dilute solution joins the tube's water whole.** Fed water holding 1e-4 M sucrose (a mass fraction of 3.4e-5,
   a contrast of 0.034 < 0.1) is "alike" the water in a full tube: it joins the end slug, which is the whole tube, and the
   first step's outflow at the far end carries it (`closure.cpp:2100`: the mean). A dye reaches the far end at once
   (case "a little sugar fed into a tube ...").
2. **A strong solution runs as a plug.** Fed 0.1 M (contrast 34) is unlike: its own slug, a sharp front carried with the
   mean flow, nothing of it out until a whole tube's volume has left. In a laminar bore the front spreads from the wall
   (still) to the axis (twice the mean): the outlet's mixing cup carries 1 - (V/2v)² of the feed once v > V/2 (Poiseuille's
   profile, no diffusion: Taylor 1953's convective limit), so the feed first leaves when half a tube's volume has, and a
   quarter of a tube's worth of it has left when one tube's volume has. The game shows a plug: nought, then all.
3. **A band smears into a whole neighbour, or never spreads.** A band (a slug of solution between two of water) exchanges
   by its runs' aged fronts with the molecular D alone (no shear: Taylor's dispersion is 10^4 times D and more in the
   lab's bores at a millimetre a second, §3.2), and once its contrast falls under 0.1 it merges whole into a neighbour: its matter
   moves half that neighbour's length in a step (also an SM1 jump).
4. **The runs are explicit.** Each run moves its own edge's flux at the step's start, in index order: at the long steps
   T-SEP-3 and a shadow lab take (dt far past dz^2/D) the edges' moves are bounded only by what each cell holds then, and a
   row of n slugs comes to rest at the explicit's pace, not diffusion's. The column had the same fault (TDD 452's
   opening) and Stage 452 cured it there.
5. **A port is reckoned as a tube on both sides.** The vessel's side of a port is a well-mixed layer reached through a
   disc of the bore's radius a: its access is 4 D a (a disc on a half-space, steady; Crank, *The Mathematics of
   Diffusion*, §3 / Berg and Purcell 1977), in series with the tube's own front, whose flux into a fixed concentration
   is dc sqrt(D / (pi t)) (a Dirichlet end: twice the two-media front's). Today the port takes the two-media law with
   the vessel as a second tube: half the tube side's flux at first, and after pi a^2 / (16 D) (98 s for a 2 mm bore and
   KCl) more than the disc can pass. **A change the user should choose (§10, Q1).**

## 3. The design

### 3.1 The profile family: a front on a link

On every tube link that joins two liquids that hold a solvent (a run between two liquid slugs; a port's aqueous edge
from `touch_ports`), for each dissolved species with a difference across it:

| Parameter | Unit | What |
|---|---|---|
| `variance` σ² | m² | the front's spread along the path (the second moment of its slope) |
| `memory` m | m | Aris's slowest mode: how far the bore's shear has carried the axis past the mean, relaxing at τ = a²/(16 D) |

**Its shape** (no third number): the cross-section's mean concentration falls from c_a to c_b as the distribution of
X = U + G, U uniform over ±|m| (the shear's ramp: the fluid at the axis ahead of the mean by m, at the wall behind it by
m) and G a Gaussian of the rest of the variance, s² = σ² - m²/3 (never under diffusion's own, 2 D × the link's age).
Short of τ it is Poiseuille's ramp blurred by diffusion, exactly; past τ, m stands at u τ while σ² grows, and the shape
is Taylor's Gaussian; a flow turned back takes m to nought and the ramp with it. A pure error function of the same
variance would put 0.230 of a tube's worth of a feed out at one tube's volume where the bore puts 0.25, and some of it
out before half a tube's volume has left, where the bore puts none (cases "a little sugar ..." and "a strong solution
...").

Its place is the link's: a run's interface (Lagrangian: it rides with the slugs, so a front needs no position of its own
while it travels with its liquid), a port's the tube's end. Its jump is not stored: it is the two cells' concentrations
(their whole numbers over their liquid volumes), as Stage 112's and 909's fronts read theirs. Two parameters per species
per link; on a lab tube of 16 cells and a handful of solutes, under 200 doubles.

The cells keep their whole numbers and stay uniform (the cell's own shape is the uniform one); the front says how the
step's exchange goes across their link, what a reading near the link sees, and when a cell must split (§3.6).

**A band is two fronts and the slug between them.** The exact solution of a top-hat of solute under constant dispersion
is the difference of two error functions, each of its edges' variance: no third shape is needed. When the band's fronts
are wider than the band, the band's slug and its neighbours exchange by the middles' law (§3.3) and the split rule keeps
the neighbours no longer than the tails reach, so the band stays three to five slugs (case "a band of sugar ...").

**Gases** in a tube are not given fronts: "a gas into a gas joins it" (TDD 95, Open) stays, as `cross_tubes` passes gas
slugs by today.

### 3.2 The front's law: Aris's one mode, closed form over the step

With u the interface's mean speed over the step (its `Slid::volume` over the bore's section and the step's seconds, the
closure's own), D the species' diffusion (`diffusion`, `chem/thermo.hpp:283`, at the two cells' mean temperature), a the
bore's radius:

  dm/dt = u - m/τ,   dσ²/dt = 2 D + (2/3) u m,   τ = a² / (16 D)

- **Short** (t ≪ τ): m = u t and σ² = 2 D t + u² t²/3: Poiseuille's ramp, the front spread uniformly from the wall (0)
  to the axis (2u t), whose variance is (2ut)²/12, blurred by diffusion.
- **Long** (t ≫ τ): dσ²/dt = 2 (D + u² a² / (48 D)): Taylor's dispersion (Taylor 1953; Aris 1956).
- **Turned back** (u changes sign while m has not decayed): u m < 0 and the spread the shear made is undone (Taylor's
  reversibility); σ² never under diffusion's own, 2 D × the link's age (the age field stays, FP1 as it is).
- **Over a step, u held** (exact for a steady speed, whatever the step):

    m' = u τ + (m - u τ) e^(-dt/τ)
    σ²' = σ² + 2 D dt + (2/3) u [u τ dt + (m - u τ) τ (1 - e^(-dt/τ))]

  with the core's own `exp` (`chem/math.hpp`, REDESIGN §3: the same bits everywhere) and no fused multiply-add.

One mode interpolates between the two exact limits; Aris's (1956) full series is the reference between them. **The build
gates it** (`docs/DATA_SOURCES.md` row, `data/sources.json` entries for Taylor 1953, Aris 1956 and the disc's 4 D a):
the variance within 5 % of Aris's series from 0.01 τ to 100 τ, or the bound is said here before the numbers are read (the
memory "limits set before numbers"). Laminar only: past Re 2300 the law is held at the laminar one and the stage says so
(Open).

Numbers the lab meets: sucrose (D 5.2e-10 m²/s) in the lab's 4 mm bore, τ = 480 s; at a siphon's 0.3 m/s, Taylor's K
would be 14 m²/s were it ever reached; in practice every tube flow in the lab is in the short limit (a ramp: a pass of a
few seconds), a slow band in a 1 mm bore at 0.7 mm/s (τ 30 s) in the long one, and a gel bridge (u = 0) is diffusion
alone.

### 3.3 What a front passes, and the chain solved over the step

What an isolated front of unit jump carries across its place over the step, per unit area, is the change of what its
shape holds past its centre, E|X| / 2 (§3.1):

  crossed = (E|X'| - E|X|) / 2,   E|X| = (1/h) ∫₀ʰ [μ erf(μ / (s√2)) + s √(2/π) e^(-μ²/2s²)] dμ,   h = |m|

in closed form with `erf` and `exp` (fdlibm's `erf` added to `chem/math.hpp`: the same bits everywhere). With h = 0 it is
(σ' - σ) / sqrt(2π), which with u = 0 is Stage 909's dc sqrt(D/π) (sqrt(age + dt) - sqrt(age)) exactly (case "what a
front carries ..."); with s = 0, (h' - h) / 4, the ramp's. The
path the step's conductance is read over is `spread_path` = dt D / crossed, no longer than the two cells' middles' distance
dz (Stage 909's rule: a front wider than its cells is their middles' law); the gap's conductance G = D A / path. In the
amounts N at the step's end, each gap's law is Stage 452's with no field along a tube (x = 0):

  J_i = a_i N_i - b_i N_{i+1},   a_i = G_i / V_i,   b_i = G_i / V_{i+1}

**A chain** is a tube's longest run of neighbouring liquid slugs that hold a solvent (a gas slug, a void or a liquid of no
solvent ends one: X2 as today, `strata.cpp:6340`), with, at each end of the tube whose port `touch_ports` wetted, the
port's layer as the chain's end cell. Each chain is solved at once:

- neutral species each alone, `chain_step` (Stage 452's `linear_step` and `thomas`, moved);
- the ions together at no current (Stage 452's `ions_step`: block-tridiagonal, Newton's, 12 rounds at most, the same
  fallback), the traces after;
- the moves applied by Stage 452's tail (`neutral_moves`: whole quanta through `carry_over` keyed by the edge and the
  species as now, each direction neutral, in the flow's order, each held to what its giver holds then).

The system is an M-matrix whose columns sum to one: nothing under nought, nothing oscillates, a step past every mode lands
on one concentration (case "the chain's step ..."). A port's layer may be an end of several chains (two tubes in a beaker)
and its column's own: each solve in turn, tubes in index order, after the columns' (the order fixed, D1 and REDESIGN §3's
"fixed order of elimination").

**The port's gap** is the tube's front in series with the vessel's disc:

  1/G_port = path_port / (D A) + 1/(4 D a)

so a fresh port passes the tube side's Dirichlet flux (the front's crossed with the vessel's concentration held at its
layer's), and a long-aged one the disc's 4 D a Δc (case "a gel tube of salt ..."). Where the vessel is stirred, the disc's
term is the stirred limit's (none: Open, the column's eddy law is not taken here).

### 3.4 The fronts as state

- `Edge::fronts`: `std::vector<FrontOf>`, `FrontOf { SpeciesId species; Front front; }`, in species order, on tube runs and
  port edges alone; set between processes by `World::set_fronts(edge, ...)` (no cell's state changes: not a primitive,
  not in the ledger, as `set_age` is).
- A front is born where a jump first stands across a link (σ² = 0, m = 0: a sharp step), spreads by §3.2 each step its two
  sides hold liquid, and is dropped where its link no longer joins two liquids (as an age is set to nought today).
- **Saved** (`state_tables.cpp`, the edge record, an array field like `front`, since 1499). A save from before holds an
  age alone: each species that differs across the link is given σ² = 2 D age and m = 0, exact for a history with no flow
  (and a tube's slugs did not spread by shear before this stage). `data/schema` and D6 (`lab_state_declared`) follow.
- **The knob** (FEATURE_KNOBS §2: off is a limit): *Dispersion* off holds the shear's term at nought (K → 0): fronts
  spread by diffusion alone, as Stage 112's did. An `Ideal` bit on a tube's cells, read by the theory view.

### 3.5 The ports' inflow and outflow

- **In:** what comes in at a port **differing from the end slug in what is dissolved** begins its own slug (the ghost path
  that unlike liquids take today), where "differs" is a bound written first: some dissolved species' concentration
  differs by more than 1e-3 of the larger of the two and by more than a quantum over the span. The contrast's
  `MERGE_BELOW` keeps its meaning for temperature and the liquids' own mix. What comes in shorter than half the bore still
  rides in its neighbour (TDD 95's rule, the entrance's own mixing), until enough of it bridges the bore.
- **Out:** what leaves the end slug leaves at its mean, as now. The split rule (§3.6) keeps an end slug next to a front no
  longer than that front's tail, so the mean is the profile's at the end to the bound.

### 3.6 Split and merge (the user's rule)

Both tests named and bounded here, before the build's numbers:

- **Split** a liquid slug k next to a link j holding a front (any species) at the tail's reach r = |m| + 2 s from the
  link (the ramp's half-width and twice the blur), when the uniform shape cannot hold the tail: r < L_k / 2, and the
  tail's amount A |Δc| E|X| / 2 is more than 1e-3 of the slug's amount of that species (or the slug holds none of it), and both parts are at least half a bore.
  The split is `transfer`s along the run to the row's free cell and `resize_slug` (as packing does now); the new link takes
  the old front's variance and memory (the tail lies across it). One split a tube a step, as one parting is today.
- **Merge** two neighbouring liquid slugs where one shape fits both: both full, `slugs_alike` as now, **and** for every
  species with a front on their link either the front is settled (sqrt(2π) σ at least their middles' distance: the
  middles' law already governs) or its jump is under the inflow's bound (1e-3 of the larger). Never by steepness alone.
- The row's cap (its cells less the two kept free) as now: past it the two most alike neighbours merge (a band's
  outermost tails first).

### 3.7 Conservation through the primitives

Every change of a cell is a primitive (GAME_SPEC §4.3): the chain's moves are `transfer`s along the run or port edge,
carrying the enthalpy of what crosses (`enthalpy_carried`, as now); splits and merges are `transfer`s along runs and
`resize_slug` spans (ledger entries); no `transform`, no `conduct`. The fronts are an edge's metadata, as `age` is: they
move nothing by themselves. C1 to C5, C9, N1 (the ions neutral by the no-current solve and Stage 351's carrier), T1 (each
species down its own difference at the step's end: §4 TF2), T2 (an implicit diffusion step makes entropy: Stage 452's T2
probes, here with no head's P dv̄, a tube having no column's weight across its runs) hold as they do. `StepFlows` books
the moves under the process they are (Column, as `cross_tubes` today): REDESIGN §3 "what each process moved".

### 3.8 Where the code goes

| Where | What |
|---|---|
| `native/core/include/chem/profile.hpp` (new) | `Front`, `FrontOf`, the law (`front_after`, `front_crossed`, `spread_path`, `aris_time`, `taylor_dispersion`), `chain_step`; `check_TF1`..`TF3` declared in `chem/invariants.hpp` |
| `native/core/src/chain.hpp`, `chain.cpp` (new) | Stage 452's `thomas`, `linear_step`, `ions_step`, `dense_solve`, `neutral_moves` moved from `strata.cpp`, unchanged |
| `native/core/src/strata.cpp` `cross_tubes` | chains in place of the edge-by-edge loop; the port's gap in series with the disc |
| `native/core/src/tube.cpp` `tend_tube` | the merge test (§3.6), the split by the tail |
| `native/core/src/closure.cpp` (`:572`, the inflow) | "differs in what is dissolved" begins a slug |
| `native/core/include/chem/world.hpp` | `Edge::fronts`, `World::set_fronts`, `StepTrace::spread`, `StepTrace::parted` (for TF2, TF3) |
| `native/game/src/state_tables.cpp` | the edge's `fronts`, migrated from `age` |
| `docs/ARCHITECTURE.md` | the map: `profile.hpp`, `chain.hpp`; the core's clauses: one chain solve for columns and tubes |

## 4. Invariants (GAME_SPEC §18's style; each with its self-test in `test_tube_profiles.cpp`)

| ID | Invariant | Kind | Stage |
|---|---|---|---|
| TF1 | A tube's fronts are fronts (Stage 1499; `chem/invariants.hpp`, §6 Tubes): fronts stand on a tube's runs and its ports' aqueous edges alone, each of a dissolved species; each variance finite and no less than 2 D times its link's age less a part in 1e9; no step grows one past its law's most for the step (2 D dt + (2/3) u_max m_max terms from its interface's recorded move); each memory finite and within |u| τ of the step's speeds. It fires on a variance under nought, one not a number, one grown past its law and a front on an edge that is no tube's | exact; 1e-9 | 1499 |
| TF2 | What a tube's fronts moved is the chain's (Stage 1499; `chem/invariants.hpp`): each row of `StepTrace::spread` moved its species down its difference at the step's end (or none), no more than the middles' law passes over the step at its effective diffusion, and its quanta are what the ledger's transfers along that edge carried. It fires on a move turned up its difference, one past the middles' law and quanta not the ledger's | exact | 1499 |
| TF3 | A tube's slugs are split and merged only by the profile's tests (Stage 1499; `chem/invariants.hpp`, §6 "Cells and profiles"): each row of `StepTrace::parted` is a split whose tail's reach was under half its slug and whose residual was past 1e-3, or a merge whose front was settled (wider than its slugs' middles) or whose jump was under the bound. It fires on a split with no residual and a merge across a narrow front | exact | 1499 |

FP1 (Stage 909) stays as it is: a tube's link keeps its age, and TF1 reads it for the floor. CC1's kind (a column's cells
made only by what makes a layer) is TF3's for a tube.

## 5. What T-AP-2 (a chromatogram's band, a voltammogram) wants from the same form

The form is a link's, not a tube's: `Front` on an edge, a law that spreads it over a step, a chain solved over the step.
T-AP-2 changes the law and adds at most two numbers; it reuses the rest.

- **A chromatogram's band.** A band in a packed column, a TLC plate or a capillary is two fronts and the slug between
  them, exactly as in a tube. What differs:
  - *Retention:* a species held by a stationary phase at a capacity factor k' moves at u / (1 + k'), not with its liquid's
    interfaces. T-AP-2 adds the front's **offset** from its link's place (one number per species, m; nought in this
    stage, where every band rides with its liquid) and moves it by u k'/(1 + k') against the liquid each step; the split
    rule follows the band. The stationary phase's amount is the same cell's second phase (a fast equilibrium per slug or
    plate: T-CORE-6's "fast solve in each plate"), never a grid.
  - *Spreading:* a packed bed's plate height (van Deemter: H = A + B/u + C u) in place of Aris's: dσ²/dt = u H(u), the
    eddy, the axial diffusion and the mass transfer terms each sourced. `front_after` takes its law by the link (an open
    bore: Aris; a bed: van Deemter; a plate: the same with Washburn's capillary speed u ∝ 1/x).
  - *The chromatogram* is the outflow's composition step by step: the end slug is no longer than the band's tail (§3.6),
    so a detector at the end reads a Gaussian (or, with a slow mass transfer, a tailed one: the memory's mode gives an
    exponential tail, the EMG shape, for free).
- **A voltammogram.** An electrode's diffusion layer is a front on the electrode's link (its rod to its liquid cell), with
  a Dirichlet end at the surface (the concentration Nernst's equation sets at the electrode's potential): a potential
  step's current is the port's law, n F A Δc sqrt(D / (π t)) (Cottrell), the front's crossed over the step. A sweep moves
  the surface's concentration continuously, and one front cannot hold that history (the Randles and Ševčík peak needs
  it): the same semi-infinite kernel 1/sqrt(t) is a sum of a few decaying exponentials (a Prony series: some six modes
  hold it within 1 % over 1 ms to 1,000 s), each a memory like Aris's m. T-AP-2 makes `memory` a short fixed array of
  modes (their rates a fixed table, the same bits everywhere), the surface's concentration the forcing; this stage holds
  one mode. The split test is unchanged (an electrode's layer is a link's profile, never cells).
- **What it does not need:** a grid along the band or across the diffusion layer, a field-specific path, or another
  solver: the chain solve over the step takes a plate's or an electrode's gap as it takes a run's.

The same form also answers T-CORE-11's other open part, heat across a column's interfaces: a front of temperature on a
column's edge with α in place of D (no shear), solved in the heat network that is already implicit. Not this stage's.

## 6. What the experiments with tubes see, and which digests move

Tubes in the lab: glass tubing laid on the bench (`lab_tubing.cpp`), a thermometer's stem (`lab_thermometer.cpp`), a gel
salt bridge (Stage 110). Experiments whose bench or play makes one (`data/benches/*.json`, `data/plays/*.json`):
`torricelli`, `manometer`, `capillary`, `syringes`, `siphon`, `thermometer`, `thermometer_ideal`, `galvanic_cell` (the
play `galvanic.json` lays a bridge), the play `tubes` and the sessions and puzzles that lay tubing.

| Experiment | What lies in its tubes | Expected |
|---|---|---|
| torricelli, manometer, capillary | mercury, water, air | nothing dissolved differs across a link: no front, no move: digest unchanged |
| thermometer, thermometer_ideal | the thread's liquid alone | unchanged |
| syringes | water and air | unchanged (no solute) |
| siphon | one copper sulfate solution, end to end, after air | one composition: no front; unchanged unless water from the syringe's side meets the solution (then a front: a small move) |
| galvanic_cell | KNO3 in agar between ZnSO4 and CuSO4 | **moves**: the ports' law (§2.5, Q1) and the bridge split by its tails; the cell's voltage within its resolution expected (the junction's ions far from its middle); Zn²⁺ reaching the copper side later than today |
| the play `tubes`, sessions, puzzles laying tubing | as laid | measured |

The digests are judged by their readings (`make verify-check` on the runners, `make sessions-check`), as Stage 452's
were; each moved one listed with its most of its resolution, beyond any listed for the user (`make approvals`). This
design has measured none.

## 7. Cost

- Per tube per step: per link and species with a front, two `exp`s, two `erf`s and a few products (16 links × a few
  species);
  per chain, one Thomas solve per neutral species (O(n), n ≤ 18 with the ports), the ions' block solve as Stage 452's
  ((m + 1)³ per block per round, n blocks, 12 rounds at most: a bridge with K⁺, NO₃⁻, Zn²⁺, Cu²⁺, SO₄²⁻ is m = 5, some
  2e4 operations a round). Against the step's 1.4 million instructions (the demo, TDD 95) under a few per cent where a
  tube holds solutes, nothing where it does not (no front: the chain is skipped).
- The explicit loop it replaces (`cross_tubes`) costs about as much per edge.
- Slugs: a band or a fed front adds two to four slugs to its tube (its tails); the closure's nodes are the slugs, so a
  tube carrying a band closes a few more nodes. The pace records of the experiments with solutes in tubes (galvanic_cell,
  siphon) are measured; the others' cannot move (no front, no split).
- Memory: two doubles per species per link; the save grows by them.

## 8. The test plan

`native/tests/test_tube_profiles.cpp` holds the stage's cases, written against the planned API and compiled only once
`chem/profile.hpp` exists (each is `STAGE_1499_CASE`; the build renames them `TEST_CASE`, or the file's `.count` entry fails:
CMake counts the lines that begin `TEST_CASE(`). Syntax-checked on 2026-12-25 against a stub of the planned header and of
`world.hpp`'s planned fields (`-fsyntax-only -Wall -Wextra -Wpedantic -Werror -Wshadow`), and as it stands (no header: no
case, every entry green).

| Case | Holds |
|---|---|
| a front with no flow ... 2 D t | the law's diffusion limit, closed form, the step's length irrelevant |
| at a steady speed ... Aris's ramp ... Taylor's dispersion | both limits; τ and K's forms; one step equals a thousand |
| a flow turned back undoes its shear's spreading | Taylor's reversibility; the floor at diffusion's |
| what a front carries ... Stage 909's law | `front_crossed` and `spread_path` reduce to Stage 909's |
| the chain's step keeps what it moves ... | conservation, positivity at 1e12 s, the rest, backward Euler's mode |
| a little sugar fed into a tube full of water ... | defect 1: nothing out before half the tube's volume; most out past two |
| a strong solution fed into a tube of water ... a quarter | defect 2: Taylor's convective limit at the outlet (0.25 of a tube's worth at one tube's volume), within 5 %: the shape's, not only the variance's |
| a band of sugar in a tube of water travels ... | defect 3: the band's mean moves with the water (2 %), its variance by the law (15 %), ≤ 5 slugs, every invariant |
| a tube of one solution ... carries no front | no front, no `spread` row, the closure as before |
| a gel tube of salt ... the port's law | defect 5: each port's output by the series law (10 %), the bridge's middle untouched, ≤ 5 slugs |
| invariant TF1 / TF2 / TF3 | each fires on its corruptions |

Also, before the ask (the build's): every Stage 95, 98, 100, 110 case of `test_tube.cpp` and `test_bridge.cpp` as it was;
every Stage 444 and 452 case of `test_sedimentation.cpp` bit for bit (the chain code moved, not changed); the random hands
with tubes (TDD 95) under TF1 to TF3; D2 with a tube's fronts saved mid-band; a save from before loaded (fronts from ages);
D6; the knob Dispersion off (the band's variance 2 D t). `make check TC="*Stage 1499*"`, then the core's tube files, under
300 s.

## 9. Risks

- **The shape's integral.** E|X| for a ramp blurred by a Gaussian is a closed form the build derives and tests at its
  two limits and against quadrature (16 points, no state) between them; `erf` is new to the core's math (fdlibm's, as
  `exp` and the trig are).
- **The one mode between the limits.** Off Aris's series by some per cent near t ≈ τ; gated (§3.2). If it misses its
  bound, the fix is a second mode (a fixed table), not a grid.
- **Unsteady and turned flows.** u is held over a step; a siphon starting or a hand jerking a syringe changes u within one.
  The closed form is exact per step at the step's mean speed; TF1 bounds it. Taylor's reversibility is right in a bore,
  but a front split by §3.6 while spread by shear does not un-split when the flow turns: its tail cell keeps what it took.
  Acceptable (a person cannot see the difference), stated.
- **More slugs.** Bands and fed fronts add slugs; a tube fed a drifting solution (a reaction in the giver) could begin a
  slug every step. The inflow's bound (1e-3), the half-bore rider rule and the merge test hold it; the random hands and
  the play `tubes` count the slugs. A row of 16 has 14 for slugs.
- **The port's law changes behaviour** (Q1): the salt bridge's ports pass more at first and less later. The galvanic
  cell's reading should not move past its resolution; its digest will.
- **Ions across a port to a column's layer** solved in the chain and again in the column: operator splitting, in a fixed
  order; at very long steps (T-SEP-3) a layer shared by a column and a chain may come to its rest in two steps, not one.
- **Merging on "settled" alone** could hold two slugs apart that differ by a trace for long: the jump bound (1e-3) merges
  them first.
- **The convective limit is short:** in the lab's tubes almost all flow is in the ramp regime, where the front's width is
  the distance flowed; a front "spreads" the length of the tube in one pass. That is the physics (and what the user will
  see as a colour gradient along the tubing, Stage 96's picture): a look is owed at the sign-off.

## 10. Open questions (for the Inbox)

- **Q1: the port's law.** Take the vessel's side as a disc on a well-mixed layer (4 D a in series with the tube's
  Dirichlet front, §3.3), which changes the salt bridge's exchange, or keep today's two-media front at the ports and
  take the fronts for the runs alone?
- **Q2: the dilute inflow's bound.** 1e-3 of the larger concentration, written first. A tighter bound (1e-6) holds a trace
  of a dye apart too, at more slugs.
- **Q3: the knob.** Dispersion as an `Ideal` bit (off: diffusion alone), or no knob (the shear is not a process a student
  turns off)?
- **Q4: turbulent tubes.** Hold the laminar law past Re 2300 (stated as a limit), or take Taylor's 1954 turbulent
  dispersion (10.1 a u*) now? No lab tube was found turbulent (a siphon's 4 mL/s through 4 mm: Re about 1,270).
- **Q5: T-AP-2's offset.** Reserve the front's offset now (a field always nought until T-AP-2), or add it with T-AP-2's
  migration?

## 11. Open (left past this stage)

- Heat across a column's interfaces (T-CORE-11's other part): the same front for temperature, not taken here.
- A stirred vessel's port (its eddy's mass transfer in place of the disc's 4 D a).
- Gases in a tube keep joining each other with no front.
- A liquid that does not mix with its neighbour slug passes nothing across their run, as now (X2 and `liquids_apart`).
