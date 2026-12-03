# TDD 110: Cells and circuits (Stage 110)

## The request

Curriculum step H (`docs/CURRICULUM.md`: C6, T9; experiments 48 and 49). Approved first on 2026-11-28 (the user's
choices then: full kinetics and resistance, Butler–Volmer with measured exchange currents capped by transport, plus
I·R from Stage 65's conductivity; one rule for the current through any solution, every ionic path carrying it by its
ions' transport numbers; electrodes split their beaker and hold it, for which Stage 112 was built first). Taken up
again on 2026-12-02. The user: "Let's do electrochemistry. Let's include electrolysis in that, and an electrochemical
battery. This should use the horizontal side by side cells feature, to allow the horizontal exchange of ions. Also,
if there's an experiment which could visually show the horizontal difference due to an electrochemical process - add
it to be a part of the stage."

The user's choices (2026-12-02):
- **three stages**, each signed off before the next: 110 the circuit, electrodes, leads, a voltmeter, a salt bridge
  and the galvanic cell (experiment 48); 139 electrolysis (a power supply, copper plating and Faraday's constant,
  experiment 49, and potassium iodide with phenolphthalein on graphite in one split beaker, the visible one); 140 a
  battery (porous-pot Daniell cells in series lighting a red LED, then a discharge through a resistor);
- **the salt bridge** an inverted U of potassium nitrate in agar gel, on the core's tubes, **one slug** (§20);
- **electrodes are rods**.

GAME_SPEC: §4.3 (three primitives), §9 "Cells and circuits", §6 Tubes (what is dissolved crosses; a gel), §10
(transport numbers), §13 (electrodes, leads, a multimeter, a salt bridge), §18 (J1 to J4), §20.

| Phase | Topic | Status |
|---|---|---|
| 110.1 | Spec; the sources read and their rows verified (`docs/DATA_SOURCES.md`, `data/sources.json`) | Kinetics, convection, ZnSO₄'s pair, the Daniell EMF and the multimeter gated; transport numbers open (the gel's obstruction none, §20) |
| 110.2 | The primitive: half-reactions (`data/electrodes.json`, `HalfReaction`, datagen's refusals), `World::conduct`, the ledger's `Conduct`, C5, C8, T1's replay | Done |
| 110.3 | The circuit: `chem/circuit.hpp`, transport numbers (`ion_terms`), electrode cells and contacts, `Simulation::conduct()`, the split and hold, J1 to J4 | Done (the split and hold moved to Stage 139, where two rods first share a vessel) |
| 110.4 | Tubes carry what is dissolved; a gel | Done: ports and runs (diffusion, a circuit's segments), a gel's tube out of the closure (F1), saved |
| 110.5 | The lab: electrodes, leads, the multimeter, the bridge; readings; save, load, digest; the screen | Done |
| 110.6 | The drawing: rods, leads, the meter, the bridge | Done as surfaces (a rod traced as a metal in its liquid: Open) |
| 110.7 | The experiment `galvanic_cell` | Done (the dilution and concentration cell: Open) |
| 110.8 | Docs, the commit gate, the pre-land; the user's sign-off | Docs done; awaiting the user |

## 110.2 The primitive

- **Half-reactions** (`data/electrodes.json`, `chem-electrodes/1`): each couple written as its reduction with its
  electrons, `"Zn+2(aq) + 2 e- -> Zn(s)"`; `chem_datagen` counts the electrons from the equation (none given out: a
  half-reaction is written as its reduction) and builds each through `HalfReaction::make` (species.hpp), which refuses
  one that does not balance in its elements with its charge its electrons' (`balanced_half`, also the generated
  table's `static_assert`), one with no solid, one naming a gas, a formula unit or a wall. ctest
  `datagen_refuses_half_unbalanced` (`Cu+2(aq) + e- -> Cu(s)`) and `datagen_refuses_half_electrons_given`.
  `chem::builtin_half_reactions()`, `chem::builtin::half::zinc`, `::copper`.
- **`World::conduct(legs)`**: legs of three kinds (`Leg`, world.hpp): an electrode's half-reaction (its solids'
  changes in the electrode's cell, the rest in the liquid's, and the electrons it took in), ions migrating between two
  liquid cells, energy along an edge. Validated whole before anything changes: each leg along an open edge between its
  two cells; an electrode leg balanced in every element with its species' charge minus its electrons
  (`Refusal::Unbalanced`); a migration of dissolved species only, none negative; electrons cancelling over the legs
  (`Unbalanced`); every cell's charge unchanged (`Refusal::Charged`); nothing below nought, no matter into a
  reservoir, nothing overflowing. One ledger entry, `LedgerEntry::Kind::Conduct`, holding the legs.
- **The checks**: C5 replays the legs (`apply_conduct`, invariants.cpp); C8 judges a circuit's half-reactions all
  together (balanced in every element and in charge: the electrons one electrode gives the other takes); T1's replay
  applies them and leaves their direction to J2; N1 is as it was (every cell ends the entry neutral).

Gates (`native/tests/test_conduct.cpp`): a Daniell-like circuit of a toy metal applied, every cell's amounts and
energy as the legs say, one entry, every invariant silent; nine corruptions refused with the state and the ledger
untouched (no migration, half of one, an electrode's electrons wrong, electrons that do not cancel, an atom from
nowhere, a leg along an edge that does not join its cells, more metal than the rod holds, a gas migrating, an energy
leg carrying an ion); C5, C8 and N1 each firing on a corrupted trace.

## 110.3 The circuit

- **The solve** (`src/circuit.cpp`, `Simulation::conduct()`, after `react()` and before the heat, in `step` and
  `advance`): nodes for the terminals, each liquid cell and each contact's surface; an interface per contact and couple
  (Butler and Volmer, its cathodic part capped by its limiting current, `interface_current`), a contact's access
  `ln(r_far/r)/(2πκh)`, a segment per side or column edge between liquid cells (`dx/(κA)` with a divider's slab, and
  Henderson's diffusion potential), the leads and the meter as resistors. Newton on the node potentials, each step's
  move held to 4RT/F, halved while the residual grows.
- **An electrode's potential on the hydrogen scale**: its half-reaction's affinity with its electrons as half a hydrogen
  molecule less a hydrogen ion (`electron_gibbs`): −T·65.3 J/mol an electron at 25 C. Leaving them out put both
  electrodes 0.20 V high (their difference right).
- **Whole quanta**: each interface's extent carried over by its edge and couple; each liquid's electrons balanced by
  whole extents; a spanning tree's segments by what each node must pass, the others carried; each ion's share by the
  largest remainder. An interface that would take over half of what its liquid holds stops the circuit for the step.
- **Transport numbers** from the limiting terms (`ion_terms`' `limiting`): Stage 65's corrected terms leave a 1 mol/kg
  2:2 salt's cations none (λ = λ°(1 − b₁z²x) − ½b₂z²x below nought at an ionic strength of 4), so sulfate alone carried
  the current. The conductivity itself is unchanged.
- **Energy**: each cell the enthalpy of what it gained and lost at its own temperature; each liquid its interfaces' ηQ
  and reversible heat (−A − ΔH of the half as run), its contacts' I²R, half of each segment's drop × current (I²R and
  the junction's emf·I); the loads to the room, the room the balance, along a tree of edges from the room.
- **J1 to J4** (`invariants.cpp`): J1 the legs whole and as recorded; J2 each interface and segment downhill; J3 each
  current its law's, every liquid cell passing on its current, each ion within a whole one of its share; J4 each
  cell's energy its enthalpy's change and its heat, the room the loads' V Q and what rounding to whole quanta moved
  (`Σ A (ξ applied − ξ solved)`, by Tellegen's theorem). Eleven corruptions, each fired
  (`invariants: J1 to J4 hold over a loaded Daniell cell ...`).

Gates (`native/tests/test_circuit.cpp`): the voltmeter at 1.100 V; under 10 Ω zinc lost and copper gained mole for
mole; the measured rows below.

## 110.4 Tubes carry what is dissolved; a gel

- **Ports** (`Simulation::touch_ports`, `src/strata.cpp`): a tube's end whose port height lies in a vessel's liquid,
  its end slug (the first from that end that holds a span) holding liquid, touches that liquid by an edge whose
  phases are the dissolved species' alone (no process moves liquid along it: the closure takes conduits, a spill its
  own pair, a column and a side their own edges). The liquid is a layer's, or the vessel's own cell where it holds its
  one liquid (`wet_spans`: a column's wet cells and its top's own; a rod's contacts found the same way).
- **Crossing** (`cross_tubes`, after `tend_tubes`): across each port (the slug's half length and the bore's radius
  apart, through the bore) and along each run between two slugs of liquid (their middles apart), what is dissolved
  diffuses by the column's law with the edge's gradient's age (`World::set_age` now takes a run's or a port's).
- **The circuit**: a port and a run are segments: a slug's half length over κA, a port's mouth 1/(4κa) (`πa/4` over
  the bore's section). A gel bridge 28 cm long of 6 mm bore and 1 mol/kg potassium nitrate is some 1 kΩ.
- **A gel** (`Tube::gel`, `World::set_tube_gel`): the closure passes its tube by and `tend_tubes` leaves its slug where
  it lies; F1 refuses a crossing along it (self-test: a liquid bridge's siphoning crossing, its tube made a gel's).
  Its obstruction of small ions is none (§20).
- **Saves**: a tubing's `gel`; every edge's gradient's age (a side's alone before).

Gates (`native/tests/test_bridge.cpp`): two beakers and a gel bridge read 1.0997 V; under 10 Ω 0.84 mA, zinc lost
and copper gained mole for mole, potassium into the copper's beaker and nitrate into the zinc's; a gel holds its slug
with the beakers 2.3 cm apart in level, its water unchanged over 10 s, potassium out and zinc in at its ends.

## 110.5 The lab

- **Kinds** `electrode` (a bench's: its `material`, a rod of the core's size, a cell of its metal with an edge to the
  room's air, ~10 W/(m² K) over its side) and `multimeter` (no cell). `lab_circuit.cpp`: `stand` (an electrode into a
  vessel, its rod displacing the liquid: `displaced_cm3`), `lead`/`unlead` (an electrode's id; `"meter.com"`,
  `"meter.v"`), `bridge` (a gel tubing of 1 mol/kg potassium nitrate, its legs at the two vessels' middles); the
  `tubing` command takes a fill's `"molal"` and `"gel"`.
- **The circuit** (`set_circuit`, before each step's processes): each electrode in the room (its vessel where it stands
  in one), each multimeter's two terminals and its 10 MΩ, each lead at copper's resistivity; given to the core only
  when it changed (`Circuit`'s `==`).
- **Readings**: `meter_volts` (the step's solved potentials across its terminals; none with a lead off) and
  `meter_reading` (Fluke 115: 0.5 % + 2 counts of 0.001 V, its share seeded by its id); `ItemView::volts`, the report's
  `volts` and `display_v`, the quantity `volts` (checks, the notebook), `material` and `metal_g` for an electrode.
- **Saves**: an electrode's `material`, the bench's `leads` (only when there are), the leads in the digest.

## 110.6 The screen and the drawing

- Gestures: an electrode dropped on a vessel stands in it; a multimeter's jack then a rod's top clips a lead (a jack
  with a lead takes it off; `ui_leads.cpp`); a vessel dropped on another opens its menu, whose "salt bridge" lays one.
  Locate names `jack:meter.com`, `clip:zinc` (the rod's top: a click on the rod itself, as a person makes it, picks
  the rod up), `panel:bridge`, `record:meter:volts`.
- Drawing (`ui_compose.cpp`): a rod a bar of `zinc_rod` or `copper_rod`; the multimeter its case, its display
  (`plot_display`) and its two jacks; each lead six sagging bars, red from `v`; the bridge the tubing's own.
- Pictures: `data/plays/galvanic.json` (`LAB_SHOTS=... make pass-cost PLAY=data/plays/galvanic.json`): the bench, and
  the cell wired and bridged, on the GPU.

## 110.7 The experiment `galvanic_cell`

`data/benches/galvanic_cell.json` (two 250 mL beakers of 1 mol/kg zinc and copper sulfate at 25 C, the rods, the
meter) and `data/tutorials/galvanic_cell.json`: each rod into its solution; the leads (com on the zinc, v on the
copper); the meter reads nothing; the bridge; it reads the cell's voltage; recorded. Its report: the voltage (1.10 V
within 0.02), what it read before the bridge, which rod is negative. Played strict, as a person and free
(`test_circuit_lab.cpp`); the lab tests: 1.096 V shown (the truth 1.0996), nothing without the bridge, reversed leads
the sign turned, the meter within Fluke's accuracy, saved and loaded to the same digest.

## Data (110.1)

Sources found by an earlier session (2026-11-28, kept in this session's scratchpad `src110/`) and being verified:
Tanaka and Tamamushi 1964's compilation (Parsons 1959: Cu and Zn in their 1 M sulfates, log i₀ = −4.7 A/cm², α ½),
Mattsson and Bockris 1959 (3.7 mA/cm² in 0.15 N CuSO₄ and 1 N H₂SO₄, a secondary quote), Buckbee, Surdzial and Metz
1969 (a Daniell cell, 1.0913 V at 25 C, ZnSO₄ 1 m || CuSO₄ 1 M, a KCl paper bridge), Kita and Kurisu 1973 (hydrogen
on copper and zinc, Stage 139), NBS Circular 52 (copper plating's efficiency, Stage 139).

## Open

- **Two rods in one vessel** share its liquid: the split and hold (§9, §E of the plan) is Stage 139's, where the
  electrolysis's two graphite rods first stand in one beaker.
- **A rod is drawn as a surface**, its metal's normal reflectance (calibrated), over the vessel's picture: not traced
  as a metal inside the glass and the liquid (a new member of the vessel's group, a cylinder of a metal's n and k).
- **Electrodes and multimeters from Supplies**: a bench sets them out; `take` does not make their cells yet.
- **The dilution and the concentration cell** (the plan's 110.7: the copper side diluted tenfold, about 30 mV a
  decade through activities; Cu | 0.01 M || 1 M | Cu): the physics holds them (Nernst through the activities is in
  E_eq), the tutorial's steps do not yet.
- **A converge scenario** (`data/converge/galvanic.json`) not written.
- **A stirred vessel's limiting current** by its dissipation (§7's grain law) not taken: free convection alone.

- **A tube's port in a split vessel** is passed by (no contact, so no ions cross there and no current): the core does
  not know which side a port is in. The galvanic cell's bridge joins two whole beakers.

- **Transport numbers not yet gated.** The model's are the ions' shares of their limiting terms (§10, §20). No
  measured table was read: Longsworth 1932 and 1935 (J. Am. Chem. Soc. 54, 2741; 57, 1185) are behind the publisher's
  wall, the OSTI report found (Spedding's, 1952) is on rare earths. KCl's t+ at infinite dilution 0.491, KNO₃'s 0.507.
