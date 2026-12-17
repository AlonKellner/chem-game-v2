# Chem Game v2: Game Specification

Version 0.545.7 (history: `CHANGELOG.md`). This file is the single source of truth for the design.

Every system is specified here in full. Each system section ends with a **Demo subset** (what the
3-stage demo of §17 implements) and a **Status** line. A statement marked *(PLANNED, Stage N)* is
specified but not yet implemented; an unmarked statement in an implemented section is enforced by
a named test.

## 1. Vision and scope

A chemistry lab where materials follow mechanical, physical and chemical laws. The player handles
glassware, heat and reagents; what happens is computed, never scripted. A result shown to the
player (grams, litres, purity, colour) is a measurement of the simulated state.

The first deliverable is the 3-stage demo (§17): extract CO₂ from malachite, make a copper sulfate
solution, then recover pure water and grow copper sulfate crystals.

## 2. Principles

1. **Conservation is structural.** Matter and energy change only through three primitives that cannot
   create or destroy them (§4.3). Conservation is an integer equality, not a tolerance.
2. **Store what is conserved, derive the rest.** State is amounts and energy. Temperature, pressure,
   volume, concentration and colour are functions of state.
3. **One table of truth.** Every equilibrium (boiling, solubility, hydrate stability, reaction
   direction) is derived from one species table of formation enthalpy, entropy and heat capacity.
   Empirical curves (Antoine, solubility tables) are test oracles, never inputs.
4. **Every process is reversible in form.** A rate is a kinetic factor times an affinity factor
   that vanishes at equilibrium and changes sign past it. No process can run uphill.
5. **Invariants over examples.** Correctness is "these properties always hold", tested over random
   worlds and long runs, not a handful of hand-tuned scenes (§18).
6. **Measured, never scripted.** No message, threshold or reward is tied to a hard-coded outcome.
7. **Minimal first, each system alone.** A system is built and validated in isolation in its
   simplest honest form before it is connected to another.
8. **Homogeneous cells.** A container is one well-mixed cell. Spatial structure is expressed by
   connecting more cells, never by structure inside a cell.
9. **Closed world.** Everything matter or energy can reach is a cell: the room's air, the burner,
   the coolant, the cabinet, the outbox, the spill tray.
10. **Determinism.** The same commands give the same bits, at any frame rate and any time
    acceleration, on every platform (§3).
11. **The engine is a host.** The game is engine-free C++ behind a C interface; Godot draws and
    forwards input (§14).
12. **Every number has a source.** A physical constant or material property carries its source and
    a confidence in `docs/DATA_SOURCES.md`. A calibrated game value is labelled as calibrated.
13. **Simplifications are declared.** Where the model departs from reality the departure is listed
    in §20 with its size.

## 3. Numeric conventions and determinism

- **Amount of substance:** `int64` quanta of 1e-12 mol (range ±9.2e6 mol).
- **Energy:** `int64` quanta of 1e-9 J (range ±9.2e9 J).
- **Time:** an integer step counter, and (Stage 115, `docs/TDD_115_CLOCK.md`) **the clock**: an `int64` count of
  ticks of 1/60 µs (range about 4,900 years), each step adding its own length. The step is 1/60 s (a million ticks)
  at 1× and faster; a slower clock takes the speed's share of it, a tick at a millionth of real time. What is timed
  (a wait, a timer, a logger, a notice part's hold, a controller's integral and PWM) is timed by the clock; every
  process reads its step's own length. (Stage 116: every process consistent at any length, held by `chem_tool
  converge` and the gate's `converge` cases within an instrument's resolution, or the model's own spread at short
  steps.)
- **The step's length** (Stage 117, `docs/TDD_117_GUIDED_STEPS.md`) is chosen by what is happening, so a fast clock
  is bound by what happens, not by its speed. The lab runs the clock on by a span (a frame's at its speed, a wait's
  seconds) in steps, each the shortest of:
  - **the guide's**: each step measures what it changed against what a step may change (`Simulation::changed`): a
    cell's temperature 0.5 K where its matter changed too (heat alone is the network's, solved over the step: §5; in a
    cell above 373 K, the converge scenarios' hottest, the limit grows as T², what makes the same change of 1 / T, as
    a rate's and a balance's go: 3.6 K at 1,000 K, 36 K at 3,170 K: Stage 497, `docs/TDD_497_HOT_CELLS.md`); a
    species' amount 2 % of the larger of it before and after (an amount under a millionth of the cell's matter, or
    under 1000 quanta, held to that instead; a vessel's column of layers, both its sides if split, as one vessel; a
    drain's every-step liquid not counted; a passing cell, §6, Stage 174, not measured) (Stage 161, `docs/TDD_161_READ.md`: a half, where the species is
    condensed in a cell that took liquid from an outlet or an overflow in the step and no rate read it: no rated
    reaction with a rate in it, no circuit's step, nothing given by an outlet, not sealed, nothing the closure
    moved. The 2 % is there because a rate is taken as the cell stood when the step began; what a burette lets
    into a flask comes at a rate the burette's level sets, and the flask's equilibria are its balance as the step
    ends, at any step. Held to 2 %, a flask's sodium, growing from none, held a titration to a fiftieth of what had
    run in at every step) (Stage 166, `docs/TDD_166_GAS_SHARE.md`: **a gas, by who reads it**. A vessel
    open to its parent is made up to its free volume at the parent's pressure as every step ends: how much gas it
    holds is its volume's and no state of its own, its state is what that gas is made of, and that is what its
    mouth's exchange reads. So there each gas's fraction of the gas may change by 2 % of itself, not its amount:
    the air a draining pipette takes in, and the steam that keeps that air wet, change no fraction, and held the
    pipette to a fiftieth of its headspace a step. A vessel no mouth exchanges gas with (sealed, or held by a
    plunger or a skin) is read through its pressure alone, by the closure and a pump: there a gas may change by
    2 % of all the gas its cell holds, a tube's cells as one, and of itself only by what the cell's own reactions
    made or took of it. Of itself, as before, in every other cell (the room's own air, which every mouth reads;
    a vessel within a sealed one), and wherever a rated reaction with a gas among its species had a rate in the
    cell in the step: its affinity and its orders read that gas. What changes a fraction is held as it was: a
    liquid taking a gas as the mouth brings it, steam driving out air) (Stage 195,
    `docs/TDD_195_GAS_SHARE_BY_READER.md`: **a gas, 6 % a step**. Each of those measures lets a gas change by
    6 %, not 2 %: what reads a gas reads it over the whole step (a mouth's exchange its fraction, the closure
    the whole gas, a measured rate its driver at both ends). Two keep 2 %: every gas in a vessel a pump draws
    on and in any vessel within it (the pump sweeps at the pressure the step began with), and a vapour where
    its own liquid lies in its cell or in a vessel within it (a fast equilibrium of the two alone: water's
    steam, ethanol's vapour), whose evaporation carries the heat that liquid's temperature reads) (Stage 256,
    `docs/TDD_256_ROOM_HUMIDITY.md`: **a gas's dissolved form, 1 % a step**. The dissolved species of a fast
    equilibrium of a gas and it alone (CO₂(aq), NH₃(aq)) may change by 1 % of itself a step, not 2 %: what a
    mouth's exchange brings in, the solution takes up at the step's start's difference, and a long step lags it
    (the iodine clock's water in the room's carbon dioxide, ten minutes guided, its conductivity 1.75 resolutions
    off at 2 %, 0.86 at 1 %; the demo 0.2 % more steps, every other converge session the same) (Stage 256:
    **a liquid's trace, by its cell's measure**. A liquid under 1 % of its cell's matter (in quanta) changes by
    2 % of that 1 %, not of itself (a dissolved species keeps its own, as a solution's probes read it by
    concentration; and a solid its own, its first grains being what its salt grows on): no reading resolves it (a
    probe needs a drop, a balance a
    milligram), and held by its own share it took the steps of the whole bench (the room's water as dew on ice
    cubes, freezing as it forms: the heating curve at 1/240 s while the cubes stood). A rated reaction held short
    because it used up such a trace shortens no step (Stage 125's rule, `Short::trace`)) (Stage 342,
    `docs/TDD_342_ALUM_PACE.md`: **a gas's trace, by its cell's gas**. A gas under a ten-thousandth of its cell's gas
    changes by its share of that part a step, not of itself, its fraction alike where a mouth makes up the gas: two
    parts per million of ethanol in a cooling dish's air, brought in from the room by its mouth and gone out by it, a
    third of itself each step, held alum's dish at 4 ms; the room's carbon dioxide (four hundred parts) and what a
    reaction makes keep their own) (Stage 515, `docs/TDD_515_ALUM_HELD_BY_TRACES.md`: a solid whose grains no surface law
    reads is measured by a hundredth of its cell too, as a liquid is; a vapour over a liquid an outlet runs in, which no
    rate reads, by a hundredth of its gas; and a gas burned as its mouth brings it (§11) by what crossed in the step as
    a part of what fills its cell to the outside's fraction, the most an exchange may, or as a trace of its gas where
    that is less: the last of alum's trihydrate and the room's ethanol burning in its dish held it at 465 steps of ten
    seconds, 87 now) (Stage 175,
    `docs/TDD_175_RATES_MEASURED.md`: **a rated reaction, by what its step held**. Its law integrates its own
    species over the step and holds its driver as the step began (§7), so what a long step misjudges is how far
    the driver moved, not how far each amount about it did. Where every rated reaction of a cell took what its
    rate asked, each one's driver is measured, as the step began against as it ends: it may change by 2 % of
    itself, counted by how much of the cell the step's extent was (in full where it moved 2 % of a species of the
    reaction or more: a reaction near its balance has a driver that is a small difference, changing by all of
    itself, and an extent of nothing; Stage 479, `docs/TDD_479_SOLID_BY_ITS_CELL.md`: a solid of the reaction by a
    hundredth of its cell at least, as a liquid's trace is, but the grains a surface law grows on or wears away: alum's
    trihydrate, made from nothing as the crucible warmed, grew by the driver's own share a step and held it there),
    and its nuclei a second alike, by how many the step's were of the particles
    there. What is condensed in such a cell is then read by no rate: it may change by a tenth, not a fiftieth
    (its heat, its volumes and its mouth still read it), and the gases its measured reactions make or take are
    read by those drivers, so they keep the fraction or the whole as a vessel's other gases do. A cell where a
    rated reaction was held short of what its rate asked (at its affinity's end, by what the cell held) took an
    equilibrium's extent, no rate's: it keeps the fiftieth of every amount, as before. Copper oxide in stirred
    acid, its copper ion growing from none, took 70 steps of ten seconds and takes 15, to the same microgram);
    and the heat a phase change or a reaction hid (Stage 161: each reaction's extent in the
    cell in the step, the rated ones', the settling's and a solve's, times its enthalpy; it was what the heat
    conducted in and the work done would have made of the cell's temperature against what it became, which in a
    cell that takes matter is the stream's own heat and no phase change), the larger of 0.03 K, 0.01
    of the difference driving its heat, and (Stage 132) what 0.1 J makes of the cell's temperature (a cell that holds
    almost nothing, a syringe's air or a crucible's last film, misjudged by tenths of a kelvin moves no more heat than a
    flask of water by hundredths; the user's approval, 2026-12-02) (a cell at a phase change keeps its temperature while
    the heat solve, blind to it, misjudges what flows in over a long step) (the Stage 101 terms that kept a jar
    pumped down from reading as hidden heat, a sealed cell's flow work and a pump's sweep, went with the measure
    they corrected, Stage 161) (Stage 178, `docs/TDD_178_HEAT_FORETOLD.md`: the heat solve takes each cell with
    the share of its heat its fast equilibria hid in the last step (§5), so what it misjudges is the hidden heat
    that share did not foretell: that is what is counted, the share's part of the step's conducted heat taken
    off; and a cell so foretold may be warmed, in the solve's own account, by 0.025 of the difference driving it
    a step (its links' conductance times the step over its capacity): past it the solve's bound would cut the
    heat a boil takes; Stage 471, `docs/TDD_471_PINNED_AT_THE_LEAST.md`: that limit grows with the step, and where it
    would be passed even at the least step, no step is there to take and it holds none: a bell jar's few millimoles
    of gas over a boiling beaker, the steam condensing on its wall). The next step is the last's, scaled to bring the largest of these to
    0.8 of its limit: twice at most, a quarter at least; a step cut short grows it no more; 1/240 s the least, a day the
    most. Back to 1/60 s after a step in which a signal part's output changed (what reads it does so a step later); and
    (Stage 125) where a rated reaction asked more than twice what its cell held (a precipitate growing from a solute
    the equilibria refill), shortened by what it took against what it asked (Stage 132: where it took something; one
    that took nothing had nothing of a reactant, which no shorter step gives it) (Stage 175: and something the
    guide counts, 1000 quanta or more: the precipitate's oxide takes a million a step; a dried cake's last film,
    asking a million and taking three as the air's damp refilled it, held alum's and the ammine's crucibles at
    1/240 s for a third of their plays) (Stage 450, `docs/TDD_450_HELD_BY_A_QUARTER.md`: by a quarter of the step at
    most, as a step's change cuts it; alum's drying cake, its film's aluminium used up at 1.07 s and its crystals
    taking what the film is refilled with whatever the step, was cut to 1/240 s and grew back over eight steps);
  - **the next event's**: a timer's zero, a notice part's hold's end, a controller's PWM edge, a logger's moment;
  - **a hand's**: 1/60 s while a pour by hand runs (a person's pace; the screen's clock is then 1× at most);
  - **the span's**: a frame's span at its speed (1/60 s at 1×; slowed, the speed's share of 1/60 s), what is left of
    a wait, a `wait_until`'s threshold where the last step's rate would cross it; a slowed clock's step (set below
    1/60 s).

  A step that would leave less than 1/240 s before its limit stretches to it (a sliver's flows read as nothing). The
  screen's frames take whole steps, so a run in frames is the run straight through (D1), what one overran owed back at
  its speed.

  The guide's next step is state (a save holds it, the digest takes it, both as before at 1/60 s); a command that
  changes the lab (its digest) takes it back to 1/60 s. A bench at rest doubles its step each step, to its next
  event. `Lab::advance` still takes whole steps of a set length (the tests', `chem_tool converge`'s fixed lengths).

  **Speed across the board (Stage 132; the user, 2026-12-01; `docs/TDD_132_SPEED.md`).** The clock's speed is the guide's steps times
  what the machine computes in a frame, and in some scenes either holds it near 1x (a bell jar pumped down with water
  boiling under it ran 20 s in 4077 steps of 4.7 ms each: real time, at any setting; Stage 101 halved its steps). The
  stage's aim: **10x at least possible in every scene**, the experiments' benches and the sessions alike.
  - **A survey first**: every bench and session played at 10x and faster, measured headless (the steps a span takes,
    what limits the guide in each, a step's cost and where it goes, by profile), a table of the weak points, and a
    gate entry that holds each scene's steps and cost against a budget from then on.
  - **General**: what every step pays (the fast equilibria after each move: settling's projection, the sealed
    solves; the lab's per-step work: a bath's displacement, the walls and the facings, the exchanges), computed only
    where what it depends on changed, or cheaper; what the guide limits by, reviewed against what it guards.
  - **Particular**: the scenes the survey finds slow, each its own cause and remedy. Known now: the bell jar's (a
    vessel standing in a bath recomputes the bath's displacement every step, 14 % of its cost; the fast equilibria
    after each settling, 60 %; steam running through the jar's few millimoles of gas and condensing on its walls holds
    the guide's species and hidden-heat limits); and a cell that holds almost nothing (a jar's gas pumped down), whose
    temperature misjudged by tenths of a kelvin reaches nothing else, held to the hidden-heat limit as a flask of
    water is (a change to the guide's limits is recalibrated against `chem_tool converge`, its cases within an
    instrument's resolution).
  - **Held**: every golden record, every converge case, and the invariants on every step, as before.
  - **The floors** (Stage 132): a scene can run at 10x where its steps run ten of the lab's seconds in 0.36 s of the
    CPU (a host's 3 ms of a 120 Hz frame). Each experiment's pace (`chem_tool pace`: its tutorial followed with the
    pupil's gestures, sampled ten of the lab's seconds at a time at the 10x step's cap) is held to its record
    (`data/pace.json`): the guide's steps, the run's own and the same on every machine, a tenth over at most; the CPU's,
    loosely, half. A sample checks the first step of each frame against every invariant, as the screen does (Stage
    154). (Stage 157) Each point is sampled at 100x's step's cap too (1.67 s), its record beside the 10x one and held
    alike: 20 of 72 experiments at 100x or more there. (Stage 163) The CPU's record is the slowest of several surveys
    of one build (their steps the same in every one, or nothing is recorded: the steps are the run's own), and a run
    that falls short in its CPU alone is run once more, short only if both are: a gate's load does not fail a scene
    whose steps are its record's. 65 of 71 experiments at 10x or more (Stage 154); the rest (ammine, alum, bell_jar, copper_cycle,
    activity_series, peroxide) the equilibria's and the hidden heat's, the redesign's (`docs/roadmap/REDESIGN.md`).
  - **Where a step's cost goes, and the settlings' corpus** (Stage 149, `docs/TDD_149_CORPUS.md`). A sample tells
    where its steps' cost went, by the step's parts (`Simulation::costs`, `Lab::costs`, a host's clock): each of the
    step's processes, its settling as the closure and the cells' equilibria, the guide's measuring, the step's start
    and its close, and around them the invariants on a checked step and the lab's own passes; each part's share of
    the sample's CPU, the two largest in the survey's table. And `chem_tool pace --corpus` keeps the settlings a play
    makes: each cell as the step's fast equilibria met it and left it, with all that makes the cell again alone (its
    amounts, its energy, its particles, how it stood), by the cell's standing and the species it held. A sample of
    every experiment's and session's is checked in (`native/tests/data/corpus/`, made by `tools/corpus.py`; a scene
    made for it beside them, a sealed vessel's layers, which no play has), and ctest makes each line's cell again
    alone and holds its settling to what was left, to the quantum: what the equilibrium solver to come is held to. Neither is state: no save, digest or trace holds a clock or an observer, and the step is the
    same with them and without.
- **Derived quantities** are float64, in SI units (K, Pa, m³, kg, mol, J).
- **Rates** are computed in float64, then converted to whole quanta. The fractional remainder of
  each process is carried in that process's accumulator, which is part of the saved state. (Stage 116) Every flow's:
  what is under a quantum of a gas exchanged at a mouth, of a solute across a layer, is carried by its process, edge
  and species (`Simulation::carry_over`), dropped in a step that does not carry the flow; an expulsion rounded up (a
  rigid cell is never left over-full) credits what it took past its share to the next step's. A flow of a few quanta
  a step runs at its rate however short the step.
- **No fused multiply-add, no fast-math** on any target (`native/cmake/fp.cmake`; test
  `toolchain: a*b+c is two roundings`).
- **No C-library transcendentals in the core** (`exp`, `log`, `pow` differ between libraries in the
  last bit). The core computes its own from `+ − × ÷` (`chem/math.hpp`: `exp`, `log`, the fdlibm
  algorithms, within one unit in the last place; lint `core_no_libm`). Their bits are pinned by
  `math: the values are pinned, bit for bit, on every platform`.
- **Range.** One step moves at most 1e18 energy quanta (1e9 J) along one edge, and an energy
  account at the end of the integer range takes no more.
- **No unordered iteration and no threads inside a step.**
- **Decisions are not epsilon comparisons.** A branch that changes what happens (a phase appears,
  a reactant runs out, a vessel overflows) is taken on integer state or on the sign of a driving
  force. Tolerances exist only in the test layer and in the second-law check (§18, T2).

## 4. Conservation kernel

### 4.1 Species

A species is a substance in a phase: `H2O(l)` and `H2O(g)` are different species. Phases: solid
`(s)`, liquid `(l)`, gas `(g)`, aqueous solute `(aq)`.

**A species is its id** (Stage 470; `docs/TDD_470_SPECIES_BY_ID.md`). Its formula is the ledger's atom vector and what
is shown, no longer its identity:
- **Every data file names a species one way** (`chemdata::Names`, `chem/formula.hpp`): by its id (`ethanol`), or by its
  formula and phase (`C2H6O(l)`) while one species alone has them. A formula that two species share names neither: it
  is refused with their ids. An equation may mix the two, `dimethyl_ether + 3 O2(g) -> 2 CO2(g) + 3 H2O(g)`.
- **Two species may share a formula and a phase** where something tells them apart: a **`smiles`** each, of different
  constitutions (ethanol and dimethyl ether), or a **`form`** (a name: a stereoisomer, a coordination isomer, a
  solid's form such as aragonite). With neither, the second is refused as listed twice.
- **A structure is read at build only** (`chem/smiles.hpp`: a subset of SMILES). The build holds it to the formula's
  atoms and charge. Two structures are one constitution where the same atoms (element, isotope, charge, hydrogens)
  are joined the same way; bond orders are left out, so a ring written aromatic or with its double bonds, and two
  resonance forms, are one. Stereo marks are read and kept and tell nothing apart: a `form` does. The kernel holds no
  structure.
- **A dissolved species that names no ions is a particle of its own, named by its id** (§4.6), an ion with its charge
  as well as a neutral molecule; another species' `ions` and `basis` may name it by that id. So two isomeric ions are
  two particles, each with its own diffusion and its own pairs.

**A table set** (Stage 478; `docs/TDD_478_TABLES_IN_PLAY.md`). The data's files are read by one reader
(`chemdata::load_tables`, `native/tables`), at build and in play:
- **A set is what the files say together:** the species table with its solution model and its liquids, the reactions,
  each with its texts (what it says, why, how it is written), the electrodes (half-reactions, the materials an
  electrode is made of with their couples, the convection at one, §9) and the media (what each species does to light,
  §12). It is made whole, or refused with the reason and the file it is in.
- **The build's tables are that reader's output,** printed as source (`chem_datagen`). A set read in play from the
  same files is the build's, each number to the bit, on every platform: the reader computes with the kernel's own
  functions (§3, never the C library's), reads a table's cells in the classic locale whatever the program's is, and
  holds no negative zero.
- **What goes with a table is found by it:** `SpeciesTable::media()` and `SpeciesTable::electrodes()`, each given once
  and shared by the table's copies (a variant table, §10 "Ideal solutions", sees and conducts as the table it was made
  from); a reaction's texts by the reaction. The kernel reads an electrode's couples by the table its world is on.
- **A table owns its names:** the texts it was made from may go.
- **The files reach the reader by name** (`chemdata::Reader`: a folder, a host's texts): the reader opens none itself.
- **What is not a set's:** the named things of the room and the glass that are no species (a surface, an emitter, a
  scatterer), the observer and a conduit's law (§6) are the build's.
- **A set a lab is opened on holds the build's species first, in the build's order,** its own after them, while the
  lab names some by the build's index (the room's air, a thermometer's mercury, glass). A lab refuses a set that
  does not, with the first species out of place (`lab::begins_as_builtin`). Roles in place of names lift it (T-FND-4).

**Where a value comes from** (Stage 510; `docs/TDD_510_PROVENANCE.md`). Every number in `data/` has one entry in
`data/sources.json`, found by the value's path, and the entry says:
- **its class:** *measured* (read at a source, and held to it by a test), *calibrated* (fitted, with why), *estimated*
  (no measurement of its own was read: taken from something else, with the method and the error expected of it) or a
  *design* (the game's choice, no claim about the world);
- **its source,** the rows of `docs/DATA_SOURCES.md` that document it, and the tests that hold it;
- **the terms its source is used under,** each kind declared open, unread or restricted. A value under restricted terms
  says why it is kept, or is left out;
- **its pack:** who supplies it (`official` for all of them, until the data is cut into packs, T-PACK-10).

The game reads the same entries in play (`chemdata::Sources`, `native/tables`): the trust page (§13.7), a supply's
readout (§13.1) and `chem_tool tables --provenance`. An estimate yields to a measurement when one is read; the order in
which several packs' values are taken is T-PACK-2's and T-PACK-3's (`docs/roadmap/GENERAL_LAWS.md` §3.1).

**Estimators** (Stage 519; `docs/TDD_519_ESTIMATORS.md`). A value the data lacks can be estimated from what a species is
made of: its formula, its ions and waters, its structure, its density, its charge (`chemdata::Estimators`; the numbers
are `data/estimators.json`'s). (Stage 532) A liquid's other phases are made by them where its row gives nothing (§8, "A
substance's phases"); no other estimate is read in play yet. The methods of each quantity, in the
order they are asked; the first that applies answers:

| Value | Methods |
|---|---|
| a solid's density | a hydrate's from its dry salt and 0.0245 nm³ a water; the volumes of its ions |
| a solid's enthalpy of formation | a hydrate's from its dry salt and −298.6 kJ/mol a water; its ions' in water, and what the other salts of each ion say they lack |
| a solid's entropy | a hydrate's from its dry salt and 40.9 J/(mol K) a water; a line in the formula unit's volume |
| a solid's heat capacity | a hydrate's from its dry salt and 42.8 J/(mol K) a water; Kopp's sum over its atoms; a line in the formula unit's volume |
| a gas's enthalpy, entropy, heat capacity | Joback and Reid's groups |
| a gas's diffusion in air | Fuller, Schettler and Giddings |
| a liquid's boiling and melting points, its heats of vaporization and fusion (Stage 532) | Joback and Reid's groups |
| a dissolved form's heat capacity and volume | its parts', the reaction's own change nought |
| an ion's diffusion in water | the mean of the other ions of its charge, but for the two whose protons hop |

- **Every method is scored on the data's own rows,** each left out in turn: only values that are measured or calibrated
  are scored or learned from, and the value scored is kept from the method. An estimate's expected error is its
  method's root mean square error there. `bench/estimates/holdout.json` keeps the scores and ctest `estimates_holdout`
  holds each method to within a tenth of its own.
- **What a solid is made of** is read from its formula as written: the fewest of the table's ions whose own formulas stand
  in it, with no atom and no charge left over. An oxide, a metal and a molecular crystal have none.
- **An estimated enthalpy does not decide whether a salt dissolves:** a solubility product so made is off by four powers
  of ten in the middle case. A measured constant has to (the anchors, T-GEN-3).

Each species has:

- an element-count vector, derived by the build from its formula (never entered), and a charge;
- a molar mass, derived from the element counts and the standard atomic weights (never entered);
- standard formation enthalpy `Hf`, standard entropy `S°`, and molar heat capacity `Cp`
  (constant in the demo; a polynomial in the full model, §10);
- a molar volume for condensed phases, derived by the build from its density;
- optical data (§12).

A **wall species** is a vessel's own material (glass, rubber). It holds heat, takes no room inside
the vessel, never moves along an edge and never reacts.

Molar enthalpy: `h_i(T) = Hf_i + Cp_i (T − T0)`, `T0 = 298.15 K`.
Molar entropy: `s_i(T) = S°_i + Cp_i ln(T/T0)`, plus the mixing terms of §4.6.

### 4.2 Cells and the closed world

A **cell** is a homogeneous region with one temperature and one composition. It stores only:

- `n_i`: the amount of each species (integer quanta);
- `E`: its energy (integer quanta). In an isobaric cell `E` is enthalpy `H`; in a rigid sealed cell
  it is internal energy `U` (§6).

A cell that can hold heat always contains an inert **wall species** (its glass or rubber), so its
heat capacity is positive even when it is otherwise empty.

**Temperature** is derived: `T = T0 + (H − Σ n_i Hf_i) / Σ n_i Cp_i`. Heat of reaction and latent
heat are never added by hand: converting species at fixed `H` changes `Σ n_i Hf_i`, and `T` moves.

A **reservoir** is an energy account at a fixed temperature (the room, a flame, the coolant): it
holds no matter, its energy is what it has received (negative: what it has given), and its entropy
is that energy over its temperature. A large body of matter whose temperature should drift (a
water bath) is an ordinary cell. The **world** is the set of all cells and reservoirs. Its totals
never change.

A world **has temperatures** when it is built with a reservoir or with a cell's temperature set
(the cell's energy is then the enthalpy of its amounts at that temperature, to the nearest
quantum). In such a world every cell must have a temperature at every step: thermodynamic data for
every species it holds, and a positive heat capacity (invariant T3). A species has thermodynamic
data only once its row of `docs/DATA_SOURCES.md` is verified.

Matter and energy enter a world only as its initial conditions (`World::Builder`). A world whose
totals would not fit the integer range is refused when built; since the totals never change, they
fit forever after.

**Edges** join two different cells and say which phases may pass (gas; liquid with its solutes;
any; none, which is heat only). The set of edges changes only at a step boundary.

### 4.3 The three primitives

Cell state is private. Only three operations change it:

- **`transfer(edge, Δn, ΔE)`** moves amounts and energy along an edge between two cells. What one
  cell loses the other gains, in the same integers. What it moves is neutral (§9, electroneutrality).
- **`transform(cell, reaction, extent)`** applies `n += ν · extent` inside one cell, with `E`
  unchanged. `ν` is the reaction's integer stoichiometric vector.
  (Stage 158) Its second form, **`settle(cell, Δn)`**, applies a change that is of several reactions at once (a
  cell brought to its fast equilibria by one solve, §8): refused unless `Δn` keeps every element and the charge and
  leaves nothing negative; `E` unchanged. In the ledger it is a transform of no one reaction (its extent 0, its
  change written out), so C5, C1 and N1 read it as they read any transform, and T1 asks of it what it can ask of a
  change that has no one affinity: that the cell's entropy is not lower after it (§18).
- **`conduct(legs)`** (Stage 110, §9 "Cells and circuits") is one circuit's current over a step, applied at once: each
  electrode's half-reaction (`n += ν · ξ` over its electrode's cell and the liquid cell it touches, the electrons
  leaving or entering through the metal), each ionic path's ions migrating between two liquid cells, and the energy
  each cell takes or gives (along its edges, the mains' and the room's included). One leg alone may carry charge; the
  whole may not: it is refused unless every half-reaction is balanced in its elements with charge `n ξ`, the
  electrons cancel over the circuit, every cell's charge is the same after it as before (N1), nothing goes negative and
  the energy sums to nothing. A circuit that cannot be applied exactly in a step carries no current in it.

A `Reaction` value is balanced in every element and in charge: an unbalanced one cannot be
constructed (`Reaction::make` refuses it). The game's reactions are data
(`data/reactions.json`); the build embeds them through that same constructor, so an unbalanced
equation fails the build (`chem_datagen`; ctest `datagen_refuses_*`), and the generated tables
repeat the proof to the compiler as a `static_assert`.

A primitive call that cannot be applied exactly is **refused**: it names its reason and changes
nothing. Reasons: an unknown cell, edge or species; a cell that is not an end of the edge; a phase
the edge does not pass; a negative amount; more than the cell holds; a result outside the integer
range; a reaction of another species table.

Every primitive call is appended to the step's **ledger**. The state change of a step equals the
sum of its ledger entries (invariant C5).

**The world at its boundary** (Stage 61). Between steps only (refused mid-step, as a connection is), the world is
open at three kinds of event, none a primitive of a step and none in a step's ledger:
- **a cell added** (`add_cell`), empty, and **supplied** (`supply`): matter and energy brought into an empty cell
  from outside, its state whole (a supply taken out of Supplies, §13);
- **a cell retired** (`retire`): everything it holds leaves the world, its edges close for good, it is empty and
  frozen from then on (an item emptied out of the trash);
- **a cell frozen** (`freeze`): it takes part in no process (no reaction, no settling, no column; its edges closed,
  and opened again as they were when it thaws, where the other end is not frozen), its state standing as it is.

The lab keeps **the ledger of the boundary**: the totals of everything supplied and everything retired. C1 to C4 hold
within every step as before; across the boundary, **C9**: what the world holds is what it began with, plus what was
supplied, less what was retired, exactly.

### 4.4 Failure policy

A violated invariant aborts in Debug and sanitizer builds. In a release build it is reported
through the error sink (the Godot host shows it in the error log) and the simulation continues
(`chem/error.hpp`, `CHEM_ASSERT`). A player command that would break a structural rule is refused
with a reason; it never corrupts state.

### 4.5 The step

One step of simulated time, in this order:

1. Apply the player's commands queued for this step boundary; log them.
2. Reactions with a rate: in each cell, each in the order of the reaction table (§7).
   Then each circuit's current (Stage 110, §9 "Cells and circuits"), one `conduct` entry a circuit, in index order.
3. Heat: each edge in index order (§5).
4. Drains: liquid runs down each drain edge in index order (§6).
5. Settling: each cell, deepest in the gas tree first, is taken to its fast equilibria (§8) and,
   if rigid, made exactly full (§6). This comes last, so a step ends with every cell at
   equilibrium and full.
6. Update crystal populations (§9). (Stage 6: within step 1, as the crystals' nucleation and growth.)
7. Check invariants (every step in tests and in Debug builds; sampled in release builds).

**Sequential application.** Each process is evaluated from the state the previous one left and
applied at once, through the primitives. Each application:

- conserves exactly (it is a primitive call);
- runs down its own driving force as the cell is at that moment (invariant T1), so it is
  second-law-safe whatever came before it;
- never passes its own equilibrium: the amount applied is capped at the last quantum before its
  driving force would change sign, so it cannot overshoot and two processes cannot oscillate
  against each other;
- is limited to what the cell holds.

The price is a dependence on the order of application, of first order in the step: at the game's
step it amounts to a time shift of about one step (measured: 0.2% of the amount at the steepest
moment of the malachite decomposition, `kinetics: halving the step halves the error`). The orders
are fixed, so the result is deterministic.

An earlier draft evaluated every rate from one frozen start-of-step state and scaled competing
processes together. It was dropped: a process applied after another in the same cell would then
run on a driving force that no longer exists, and T1 could not be exact.

**Quantisation.** A process's amount for the step is a float64; it becomes whole quanta through
that process's carried remainder (one per edge for heat, one per cell and reaction). The remainder
is dropped when the direction changes or when the amount is capped. Where less than one quantum
separates a process from its equilibrium, nothing moves and nothing is carried: a world at rest is
static (D3).

**Stable forms.** A fast process uses the exact solution of its own linear problem over the step
instead of `rate × dt`: `n (1 − e^(−k h))` for first-order decay, exact two-body relaxation for
conduction, relaxation toward a solved equilibrium for crystal growth.

### 4.6 Entropy

Each species has an **activity** `a_i` in its cell:

- **a gas:** its partial pressure over the standard pressure, `y_i P / P°` (`y_i` its mole
  fraction among the cell's gases, `P` the cell's pressure, `P°` = 1 bar);
- **a solid:** 1;
- **a dissolved species:** from the particles it is made of.
  - An electrolyte names its ions: CuSO₄(aq) is Cu²⁺ and SO₄²⁻, H₂SO₄(aq) is 2 H⁺ and SO₄²⁻. A
    dissolved species that names none is one neutral particle of its own.
  - Each particle `j` has a molality `m_j`: the sum over every dissolved species holding it,
    counted per 55.51 mol of the cell's liquid (per kg of water). It also has an activity
    coefficient `γ_j` (§10).
  - Then `ln a = Σ_j ν_j ln(m_j γ_j)`.
  - An ion shared between species is the common-ion effect. The acid's sulfate raises the
    salt's activity, so less of the salt dissolves.
- **a liquid:** the solvent, `ln a = ln x_i − φ n_particles / n_liquid`.
  - `x_i` is its fraction of the cell's liquids, and `φ` is the solution's osmotic coefficient
    (§10).
  - With nothing dissolved in a single liquid this is 1.

`γ_j` and `φ` both come from one function, the solution's excess Gibbs energy (§10): they are its
derivatives. That keeps the solvent consistent with its solutes (the Gibbs-Duhem relation), and
only a consistent pair makes the entropy a function of state.

The solvent's form is not the mole fraction `n_w / (n_w + n_dissolved)` of an earlier draft. The
random sweeps caught that inconsistent form as falling entropy.

A dissolved species needs a liquid: a cell that holds one and no liquid is not a valid state
(invariant X2). The dynamics cannot produce it: the last of the solvent has activity zero, so it
never leaves.

World entropy is the sum over cells of `Σ n_i (S°_i + Cp_i ln(T/T0) − R ln a_i)`, plus each
reservoir's energy over its temperature.

The **affinity** of a process is `A = −Σ ν_i μ_i`, with `μ_i = h_i(T) − T s_i(T, a_i)`. It is
positive when the process is spontaneous as written, zero at equilibrium, negative when its reverse
is spontaneous. A gas or a dissolved species that is absent has activity 0: making it has
infinite affinity, consuming it is impossible.

Rates carry an **affinity factor** `f(A)`: `1 − e^(−A/RT)` for `A > 0`, `−(1 − e^(A/RT))` for
`A < 0`. It lies in [−1, 1], has the sign of `A` and vanishes with it, so a process stops at
equilibrium and runs backwards past it.

### 4.7 The step's parts, held off (Stage 266)

The step is a list of parts, in the order of §4.5 (`Simulation::run_processes`, its table `STEP_PARTS`):

1. a sealed vessel sized;
2. an open vessel's plunger;
3. the rated reactions;
4. each circuit;
5. heat;
6. the rated reactions again, where the heat solve foretells;
7. work (a stirrer, a pump);
8. drains;
9. exchange at mouths;
10. the column (its stratifying, its tubes, what crosses a tube's ports);
11. the settling;
12. the overflow;
13. the rated reactions closed.

Each part is one of nine processes: reaction, heat, drain, settle, overflow, work, column, exchange and circuit. Each
entry of the ledger names the process that made it (`LedgerEntry::process`). The first eight are `StepFlows`' rows
(§13.6); the circuit's legs are booked in its `conduct` entry. An entry made outside the step's parts names none: a
command's.

**Held off.** A cell (`CellMeta::off`) and an edge (`Edge::off`) each hold a bit for each process. A process held off
in a cell, or along an edge, moves nothing there. This is the redesign's "a mask by process on cells and links"
(T-CORE-8); the physics knobs (T-KNOB-1) are made of it. What "nothing" is, process by process:

| Process | Held off in a cell | Held off along an edge |
|---|---|---|
| reaction | its rated reactions do not run (its fast equilibria are the settling's) | — |
| heat | no heat is conducted into or out of it | no heat along it |
| drain | nothing drains into or out of it | nothing drains along it |
| settle | its fast equilibria are held (no transform), whoever asks: the settling, the closure, the overflow's spill | — (a vessel's filling and its closure are its mechanics) |
| overflow | an open rigid cell keeps what would spill; nothing spills into a spill cell held off | nothing spills along it |
| work | an open vessel's plunger stands; a column with it is not sized | a stirrer's power and a pump (its edge or its work's edge) do nothing |
| column | its vessel's column is not stratified, its split sides do not exchange; a tube through it is not tended | nothing crosses it between a tube's slugs or at a port |
| exchange | no gas is exchanged at a mouth it is an end of | no gas exchanged along it |
| circuit | an electrode's contact with it carries nothing, and the current takes no path through it: a switch open there | the current takes no path along it |

- **An edge's bits and its ends' bits.** A process is held off along an edge when the edge's bit is set or either of
  its ends' bits is.
- **Some parts take a whole structure.** A column, a split vessel and a tube are each passed by as a whole where any of
  their cells or edges holds the bit.
- **When masks change.** They are set between steps only.
- **The world's own cells hold none.** These are gravity's and the surface's reservoirs: what falls is weighed,
  whatever moves it.
- **Save and digest.** A cell's and an edge's bits are saved and digested only where they are set (`off`). A world with
  none set steps, saves and digests as before.
- **What the checks allow.** A check that asks for what a process does passes by where that process is held off:
  - P1: a cell's fast equilibria;
  - V1 and V2: an open rigid cell exactly full, its overflow held off;
  - L1, and L2's shares: a column's layers.

**K0** (§18) holds the rest: no entry a part held off made crosses an edge it is held off along, nor changes a cell it
is held off in.

**Ideal limits** (Stage 270). A part held off moves nothing; some phenomena are no part of their own but a rate inside
one, and their ideal is that rate's limit. A cell holds a bit for each (`CellMeta::ideal`, `World::set_ideal`, between
steps, as its stirring; a layer grown under a cell takes that cell's), read where the rate is:

| Limit | Where it is read | At its limit |
|---|---|---|
| transport | a surface law's steps (`surface_steps`) | transport infinitely fast: the surface's own rate alone, stirred or not (a crystal dissolving at its surface's detachment, §7) |
| barrier | a crystal's nucleation (§9) | nucleation at its limit: each quantum of a supersaturated solution's excess over what its crystals grow a crystal of its own; the excess out at once, as the finest grains the world holds (a quantum each), held at its affinity's end as every rated reaction is |
| secondary | a crystal's nucleation | stirring breeds none (§9, Stage 66) |
| bubbling | what stirs a surface (§7, Stage 92) | the gas a cell's reactions make stirs nothing as it rises |
| mixed | a column's layers (its top's bit, §6) | its miscible liquids one layer: two layers merge wherever their liquids mix, whatever their contrast, and none is split by one; liquids that do not mix still part |
| diffusion | a column's layers and a split vessel's sides (its top's bit) | nothing dissolved crosses between them by diffusion (they still merge, and mix by work) |
| concentrations | a rate in solution (§7, Stage 386) | the rate at its concentrations: Brønsted and Bjerrum's activity factor 1 (no salt effect) |
| kohlrausch | a liquid's conductivity: a circuit's (§9) and its meter's (Stage 402) | Kohlrausch's limit, the sum of each ion's c λ0 |
| level | a column's heads (its top's bit, §6 Its head; Stage 428) | one pressure down the column: every layer's head nought |
| sedimentation | what is dissolved in a column's field (its top's bit, §6 What is dissolved in a field; Stage 444) | no field pulls on it: it drifts by its activity alone, no layer splits by its field, and the column's ledger weighs none of it |
| sizes | a solid's grains (§9, Sizes; Stage 509) | one size a solid, the mean of all its grains: a nucleus takes from the crystals there, fines tipped on coarse are all middling |

A limit changes a rate, never a state: every check holds with any of them (the sweeps draw them at random). (Stage
428) `level` alone moves where a layer's equilibria stand, by its heads; P1 reads them as the settling did, either way. (Stage
444) `sedimentation` moves where a column's composition rests in its field (uniform, off), not its layers' equilibria. A cell's
bits are saved and digested only where they are set (`ideal`).

### 4.8 Links by kind (Stage 267)

What an edge is a link of follows from its own fields (`link_kinds`). One edge may be several kinds: a tube's run is a
conduit's too, and a drain may conduct heat.

| Kind | Its fields |
|---|---|
| drain | `drain` |
| work | a stirrer's or a holder's, `power` ≠ 0 |
| column | `column` |
| side | `side` |
| mouth | `exchange` or `convection` > 0 |
| conduit | `conduit` with pieces |
| tube | `tube` ≥ 0 |
| pump | `pumps` |

Heat is no kind of its own: the heat network (§5) takes every edge with a conductance.

**Lists, in index order.**
- The world keeps each kind's edges in index order (`World::links`), and each cell's own edges in index order
  (`World::edges_of`).
- Every call that makes an edge or changes one of these fields keeps both lists. A value set to nought takes the edge
  off its kind's list.
- A build makes the same lists from the edges alone (`links_kept`).

**What reads them.** Each process walks its own kind's list, not every edge, and a walk from a cell walks that cell's
list, in the order the whole scan met them, so every result is as before.

| Reader | Its list |
|---|---|
| the stirrer's work | work |
| the pumps | pump |
| the drains | drain |
| the mouths' exchange | mouth |
| the closure's conduits | conduit |
| the columns and the sides | column and side |
| the gas tree | each cell's own |
| an electrode's contacts and a tube's ports | the rod's and the slug's own |
| the circuit's liquid paths and its energy tree | each cell's own |
| the overflow's spill edge | the cell's own |
| gravity's and the surface's edges | the cell's own |

The work's kept remainders are cleared where an edge does no work, as the scan of every edge did.

**A circuit's elements are links of the graph** (`World::circuit_links`).
- Each element joins two nodes: an electrode's rod by its terminal, or a junction, which is a terminal that is no
  electrode's.
- `World::joined` gives the cells one part of the bench is: those joined by open edges and by the circuit's elements.
  A reservoir is reached and goes no further, so the room's air bounds each vessel rather than joining them all.

**What stays as it was.**
- An electrode's contact and a tube's port are still made in the step, where a liquid first wets a rod or a port (their
  edges' order is the save's and the digest's). The lists find them rather than a scan.
- The heat network still takes every edge.

### 4.9 Cells by role (Stage 268)

What a cell is to the step's processes follows from its own fields (`cell_roles`). One cell may hold several roles: a
vessel's top is rigid, the head of a column, and perhaps a plunger's.

| Role | Its fields |
|---|---|
| reservoir | `reservoir` |
| matter | not a reservoir |
| rigid | `rigid` (a vessel's own cell, a tube's) |
| elastic | neither a reservoir, nor rigid, nor a layer (a balloon, the room's air) |
| layer | `layer` |
| column | a column's volume (`column_volume` > 0): a column's head |
| piston | a plunger's (`piston.area` > 0) |
| tube | a tube's (`tube` ≥ 0) |
| passing | `passing` (the air a pour passes through) |
| split | a split layer's side (`share` > 0) |
| own | gravity's or the surface's reservoir |

Whether a cell is frozen, sealed or pressed is its state, not its role: a walk still asks.

**Lists, in index order.**
- The world keeps each role's cells in index order (`World::cells_of`).
- Every call that makes a cell or changes one of these fields keeps the lists. A role a cell no longer has takes it
  off that role's list.
- A build makes the same lists from the cells alone (`roles_kept`).

**What reads them.** Each walk that went over every cell for one role walks that role's list, in the order the whole
scan met them, so every result is as before.

| Walk | Its list |
|---|---|
| the rated reactions, and the heat a cell's equilibria hid | matter |
| the open plungers, and the closure's plungers | piston |
| the overflow, the sealed groups, and the closure's tops | rigid |
| the gas tree's roots | elastic |
| the layers' equilibria | layer |
| the columns' heads | column |
| gravity's and the surface's cells | own |

The guide's walks read every cell's amounts and stay as they are.

**Demo subset:** all of §4 except polynomial `Cp` and `U` cells.
**Status:** Stage 1 implements §4.1 (formula, phase, charge, derived atoms and molar mass), §4.2
(amounts, energy, edges), §4.3 and the ledger. Stage 2 adds thermodynamic data, temperature,
reservoirs, the step loop with heat conduction (`chem/sim.hpp`) and the entropy. Stage 3 adds
reactions to the step, gas activities, affinity and the affinity factor.

## 5. Thermal

**Full design**

- **Conduction** along a thermal edge: `Q̇ = UA (T_a − T_b)`, where `UA` is the edge's conductance
  in W/K (wall material, thickness, wetted area). (Stage 116, `docs/TDD_116_ANY_STEP.md`) **Each network of cells
  joined by conducting edges is solved at once over the step**, `C dT/dt = −K T + r`, its capacities and
  conductances as the step begins and a reservoir's temperature fixed (Stage 2's edge-by-edge relaxation let the last
  edge win over a long step: a flask between a flame and the room came out 250 K colder at steps of 10 s). A network
  of one or two cells in closed form, exactly; of up to 64 by backward Euler over the step and over its two halves,
  extrapolated (Richardson's: second order), each solve direct by an elimination kept in the network's own terms
  (Grassmann, Taksar and Heyman's: every pivot a sum of positive terms, nothing lost however stiff); a larger network,
  or one whose solution would take a cell past the network's extremes as the step began or make less entropy than
  nothing, edge by edge by exact two-body relaxation in turn, `Q = C_eff (T_a − T_b)(1 − e^(−UA·h/C_eff))` with
  `C_eff = C_a C_b / (C_a + C_b)` (against a reservoir, the cell's capacity). Between two reservoirs, `Q = UA ΔT h`.
  An edge moves `UA` times its difference's integral over the step; on the tree of each network's strongest edges (to
  a reservoir where it meets one, else to its largest cell) what the cells' own changes, `C ΔT`, and the other edges
  leave it (a 1e9 W/K edge at a speck: no difference of large terms). (Stage 483, `docs/TDD_483_COMBUSTION_FLAME.md`)
  **A rated reaction's heat over the step, in a passing cell**: the heat a passing cell's rated reactions released in
  the step (they run before the heat, §4.7) is released over it, as their extents are integrated over it, not all as it began: the solve starts
  the cell at its temperature without that heat and takes the heat as a constant source, `r` (a network the direct
  solve takes; a larger one keeps it at the start). Each edge moves what its ends' temperatures from there make; the
  cells' own changes on the tree are their links' alone. A spirit burner's zone, 0.028 J/K burning 83 W, given its
  heat all at the start, was conducted from 12 K hotter at 1/240 s and 50 K at 1/60 s, and the flask over it read
  1.36 resolutions cooler at 1/30 s than at 1/240 s; it reads 0.785. A cell the guide measures holds its step to what
  its reactions change of it, so their heat a step is small: there the heat stays at the step's start (taken over the
  step in every cell, six experiments' records moved past their resolution and none nearer its run at a tenth of the
  guide's limits), as it does in a cell at a phase change, whose capacity C / (1 − share) already takes it. A network runs as far as leaves each of its cells, by its own
  state, within the extremes it began with (Stage 100: a sealed cell, whose energy is no straight line in its
  temperature; Stage 155: every cell, within half of T1's slack, as a thin layer the circuit has heated with the gas its
  electrode made; Stage 419: a sealed cell within half of T1's quanta, its heat rounded to whole ones, so a speck sealed
  over a thermometer's mercury, a few quanta of its vapour at 9 K a quantum, runs none of its network short). (Stage 178, `docs/TDD_178_HEAT_FORETOLD.md`) **A cell at a boil keeps its temperature as heat
  comes, and the solve takes it so.** As a step begins each cell's share of the last step's conducted heat that its
  fast equilibria hid is found from that step's own flows (a boil's, an evaporation's, a condensing's: taken the
  same way as the heat, and no more than came; a save holds the flows, so a loaded lab foretells as the saved one
  did), 0 to 0.999, and the solve takes the cell's capacity as `C / (1 − share)`. Its bound is unchanged: by the
  cell's own state, with its own capacity, so a cell whose liquid has gone cannot pass its source. Water boiling
  over a burner at a clock of 100x boiled off 0.014 g off short steps' in twenty seconds, in 68 steps; it boils off
  0.0008 g off, in 27. A rated reaction's hiding (ice melting at its affinity's end) is not foretold: it is taken in
  the step by the rated reactions' second pass (§7).
- **Quantisation.** `Q` becomes whole quanta through the edge's carried remainder. The remainder
  is dropped when its heat changes sign. Below one quantum along an edge whose ends what is under a quantum would
  equalise, nothing moves and nothing is carried, so a world at rest is static.
- **Convection** to a fluid reservoir: a conductance that depends on the temperature difference
  (natural convection, Rayleigh-number correlation) or on forced flow.
- **Radiation**: `Q̇ = ε σ A (T_a⁴ − T_b⁴)` between a surface and its surroundings.
- **Heat sources** are reservoirs with a temperature, never bare power sources: a flame is a hot
  reservoir coupled through a conductance set by the gas valve; an electric heater is a resistive
  element cell fed by an energy account. This keeps every heat flow second-law-safe.
- **Thermal mass of equipment**: walls, stands and thermometers are wall species or cells.
- **Spatial temperature differences** (a hot flask bottom and a cool neck) are modelled by
  splitting a vessel into connected cells.

**Demo subset:** conduction edges; a burner reservoir with a valve-scaled conductance; one combined
convective and radiative loss edge from each vessel to the room; a coolant reservoir on the
condenser.
**Status:** Stage 2 implements conduction, reservoirs and conductances that change at step
boundaries. Temperature-dependent conductances (convection, radiation) are *PLANNED* with the
equipment that needs them (Stage 8).

## 6. Pressure, gas and liquid transfer

**The room's pressure** *(Stage 101; `docs/TDD_101_PRESSURE_AROUND.md`; of the plan the user approved on 2026-11-28,
"the pressure around", and their decision that a laboratory's pressure is set by where it is, not on command)*. A
world has one room pressure, `P_room`, fixed for its life (a bench's `room.kpa`; 101.325 kPa unless it says). It is
everything this spec calls the room's pressure or `P_atm`: the pressure every open cell stands at, the reference of a
sealed cell's energy (`E = U + P_room V`) and of a pressed layer's and a void's, the push on a plunger's back, an
open end of a conduit or a tube. So a room at another pressure is a room like any other: an open beaker of water
boils where its steam's pressure is `P_room` (at 70 kPa, a laboratory 3 km up, at 90 °C by the model's own steam
table), a gas in an open vessel takes `P_room`'s volume, a syringe's plunger is pushed by it. A liquid's density and
compressibility are taken as its room's (they are measured at one atmosphere: at 70 kPa water's volume is 1.4e-5 too
large, §20). What stays at one standard atmosphere: a gas's diffusivity's reference (with its molar density there:
their product is the pressure's alone), the air's properties, and a gas's activity's standard (`P_STANDARD`, §4.6).
With `P_room` at 101.325 kPa every state is as before, to the bit (the gate:
every golden record unchanged). A bench says where its laboratory is with `room.kpa` (1 to 1000; saved with the
lab); an open vessel's readout and gauge say its room's pressure. Each cell carries its world's room pressure
(`CellMeta::room`); what a function of a
state is given no cell's record of reads one atmosphere, the open cell of a room at one atmosphere.

**Full design**

- **Pressure modes.** An *isobaric* cell (open to the room, or bounded by a slack membrane) stores
  enthalpy and sits at the pressure of what it is open to. A *rigid sealed* cell stores internal
  energy at fixed volume; its pressure is derived from the equation of state.
- **Equation of state.** Ideal gas, `P V = n R T`, with real-gas and vapour-liquid corrections as
  property models (§10).
- **Gas flow** along an edge is driven by the pressure difference through a conductance (orifice,
  tube, valve, capillary, frit), integrated implicitly. Composition moves with the flow (advection)
  and against concentration gradients (diffusion through the same opening).
- **Work is explicit.** A transfer carries `Δn · h(T_source)`. A flow between a `U` cell and an `H`
  cell books the flow work; a moving boundary (piston, membrane) books `P ΔV`.
- **Elastic vessels** follow a tension law: a balloon has an overpressure that depends on its
  stretch, and a burst pressure.
- **Liquids** have hydrostatic head: `P = P_gas + ρ g h`. Head drives pouring, dripping and
  siphons; gravitational potential energy is part of the ledger.
- **Liquid transfer** by pouring, pipetting, draining and overflow; a vessel filled past its
  capacity overflows into the spill cell.
- **Consequences:** sealed flasks that pressurise and burst, vacuum distillation, boiling points
  that move with pressure, heating by compression.

**Demo subset (the isobaric limit, and sealed cells).** A cell of matter is **elastic** (a balloon,
the open air: it takes the volume its contents need, `n_gas R T / P` plus its solids and liquids,
at 1 atm) or **rigid** (a flask: a fixed volume). A rigid cell with a gas path to an elastic cell
is **open**, at 1 atm; one with none is **sealed** (Stage 28), and its pressure follows from what
it holds.

Gas flow is not a rate: it is the algebraic condition that each rigid cell is exactly full, gas
plus solids and liquids equal to its volume. This is the full model's limit of infinite
conductance. Each step, after the reactions and the heat:

- The cells form a tree rooted at the elastic cells, breadth first along the open edges that pass
  gas, in index order. Each rigid cell, deepest first, settles with its parent.
- **Over-full:** it expels the excess fraction of its gas, at its own composition and
  temperature. Its temperature does not change, so it is then exactly full.
- **Under-full:** it draws gas of its parent's composition and temperature. The drawn gas warms or
  cools on mixing with the cell (walls included), so the amount is the positive root of
  `(n + x) R T(x) / P = free volume`, a quadratic.
- Moving gas carries its enthalpy, `n · h(T of the giving cell)`.
- Expelling changes neither the cell's temperature nor its composition, so its fast equilibria
  (§8) still hold. Drawing changes both: the equilibria are taken again and the volume again,
  until the cell draws no more.
- A parent settles after its children, and nothing a parent does afterwards changes a child, so
  one sweep leaves every cell at equilibrium and every rigid cell full.

**Drains.** A drain is a liquid edge with a direction (a condenser's outlet over a beaker). Each
step all of the upper cell's liquid, with what is dissolved in it, runs into the lower cell,
carrying its enthalpy. A drain may have a **rate** (Stage 27: a pour, §13): then each step at most
that volume of the upper cell's liquid runs down, with what is dissolved in it in proportion. Of
the upper cell's solids the liquid takes with it its own share of what it **carries** (Stage 31: a
share from 0 to 1, what is suspended in it; all of them through an upside-down vessel's mouth), and
solids run down **by themselves** at a rate of their own (their own volume a second: sediment over
a lip), liquid or none. The rates and the share are set between steps by whoever owns the drain.
**A passing cell** (Stage 174: `CellMeta::passing`) is one its liquid only passes through: the air between a
pouring lip or a tip and the vessel under it (§11, The air between), filled down one drain and emptied down
another. What it holds as a step ends is the flow of those steps and no state of its own: the step's guide (§3)
does not measure it (the cells it runs from and into are measured, as any drain's).

**Work** (Stage 32). An edge may have a **power**: that much energy a second crosses it from one
end to the other whatever their temperatures. It is work, not heat: its source is a reservoir so
hot that its energy carries no entropy (the limit of a heat reservoir as its temperature grows
without bound; 10^300 K stands for it), so the second law holds as it is checked, by T1 and T2
unchanged. A stirrer's work on the liquid it turns enters so (§11), from the lab's mains.

**Liquids that expand** *(Stage 67)*. A liquid's and a dissolved species' volume grow with the
solvent's density from 25 °C: its molar volume at `T` is the table's times `e(T) = ρ(25 °C) / ρ(T)`,
`ρ` water's at 1 atm by Kell's correlation (1975, 0–150 °C; beyond it, its value and slope at its
end; `data/solutions.json`'s `density`). Water grows by 4.0% from 25 to 100 °C and 0.12% from 20 to
25 °C, and is densest at 3.98 °C. Solids keep the table's (their expansion, about 1e-5/K, is not
modelled). Every volume of a liquid is read at its cell's temperature: a vessel's fill and level,
its overflow (a brim-full vessel warmed spills what its liquid grows by), what fits in it, a drain's
and a pour's volume (at the giver's), a column's layers and its top's size, concentrations in mol/m³,
and V1, V2, V3 and L1. An open cell's energy is unchanged: its liquid's work against the room is in
its `Cp`.

**Overflow.** A world may name one elastic cell where spills go (the bench's tray). A rigid cell
that holds more solids and liquids than its volume then spills the excess of its liquid, with
what is dissolved in it, into that cell, at the end of the step: it is left full to the brim. In
a world with no such cell, a drain gives a rigid cell only what fits and the rest stays above.
**Stage 264:** an open rigid cell may hold its **brim** over its volume (`CellMeta::brim`, m³: the liquid that stands
over a vessel's brim by its tension, §11 Over the brim), and spills what is past both to its own **spill**
(`CellMeta::spill_to`) where it has one, the world's where not. With no brim and no spill of its own, as before.

**Sealed cells** *(Stage 28)*. A rigid cell with no gas path, along open edges, to an elastic cell
is sealed; the world keeps the mark as its edges change (V3).
- **Its energy** is `E = U + P_atm V`: its internal energy and the room's work on its volume. With
  its solids and liquids incompressible and its gas ideal, `E = H(T) - n_gas R T + P_atm V_free`,
  `V_free` the volume its solids and liquids leave; heat raises it at constant volume
  (`Cv = Cp - n_gas R` for its gas). Full at 1 atm, `E` is its enthalpy: so the stored integers of
  every open cell, and its temperature when it is sealed or opened there, are unchanged.
  **Stage 67:** its liquids grow with temperature, `V_c(T) = V_solids + V_liquids(25 °C) e(T)`, and
  `V_free = V - V_c(T)`. Their Gibbs energy is `G0(T) + V_c(T) (P - P_atm)` (the table's at the
  room's pressure), so that its energy, its entropy and each species' potential are one potential's
  (`dE = T dS`, T2): `E = H(T) - n_gas R T + P_atm V_free(T) - T V_c'(T) (P - P_atm)`, its entropy
  gains `- V_c'(T) (P - P_atm)`, and each condensed species' chemical potential `v_i(T) (P - P_atm)`.
  Its temperature is `E`'s root, by Newton's steps from the linear model's; its heat capacity is
  `dE/dT`. A flask nearly full of water, heated sealed, squeezes its own gas: 230 mL of water in
  250 mL from 20 to 89 °C leaves its air 12.7 mL of its 20.3.
- **Its pressure** is `n_gas R T / V_free`; a sealed cell with gas and no free volume has none
  (refused by V3). Each gas's activity is its partial pressure over the standard's (§4.6), so its
  fast equilibria (§8) and its reactions run at that pressure: water boils where the steam tables
  say it boils at that pressure (within 2.5% of NIST from 10 kPa to 2 atm), above 100 °C in a
  flask heated sealed, below it in one cooled sealed (a partial vacuum).
- **Cells sealed together** (gas edges between them, none to an elastic cell) share one pressure:
  each step, after their equilibria, gas runs from the higher pressure to the lower, at the
  giver's composition and temperature and carrying its enthalpy, until they are equal (T1). The
  gas left behind cools as it expands; the gas pushed in warms.
  *(Stage 438; `docs/TDD_438_SEALED_GROUP_PACE.md`)* A group is settled in eight rounds, deepest
  cell first. A round's run is first the share that equalises the two alone; from the second round
  on, where the gap kept its sign, the run is what the last round says closes the rest: the gap
  left over the pressure a quantum run closed (a secant step, at most all the giver's gas). A
  beaker steaming under a pumped jar ends each step at the jar's pressure, where its rounds left
  it short and its boiling ran at the rounds' rate.
- **Opened**, a sealed cell is read as an open one: `E`, its enthalpy at 1 atm, is what a sudden
  expansion against the room leaves (cooler, from above 1 atm; warmer, from below); then it is
  settled as any open cell, within the step.
- **Sealed at the room's pressure.** A cell becomes sealed only when it is full at 1 atm, as every
  open cell is at a step's end; a starved one (below) is refused (`WouldSeal`): its vacuum would
  come from nowhere.
- **Nothing runs in or out but gas between cells sealed together:** a drain neither runs into nor
  out of a sealed cell (no gas could make way for the liquid), and a sealed cell does not overflow.

**Liquids that give** *(Stage 88; `docs/TDD_88_PRESSURE.md`; asked for by the user, 2026-11-27: "the proper
mechanisms required to solve connected vessel compression, liquid and gas transfer, and related phenomenon in a
correct and consistent manner which will make realistic and theoretical sense")*. A sealed cell's liquids are
compressible, so that every state it can be in has one pressure.
- **One potential.** With `p = P - P_atm`, a sealed cell's solids and liquids have the Gibbs energy
  `G0(T) + V_s p + V_l(T) (p - κ(T) p²/2)`: `V_s` its solids' volume, `V_l(T) = V_liquids(25 °C) e(T)` its liquids'
  and solutes' at the room's pressure (Stage 67), `κ(T)` the solvent's isothermal compressibility at 1 atm (water's by
  Kell's correlation, 1975, the density's own source: 4.59e-10 /Pa at 20 °C, least at 46.5 °C;
  `data/solutions.json`'s `compressibility`; beyond its range, its value and slope at its end). From it, and nothing
  else: the liquids' volume `V_l (1 - κ p)`; the cell's energy
  `E = H(T) - n_gas R T + P_atm V_g + V_l κ p²/2 - T V_l' (p - κ p²/2) + T V_l κ' p²/2`, `V_g` the volume its solids
  and liquids leave at its pressure; its entropy's part `- V_l' (p - κ p²/2) + V_l κ' p²/2`; a liquid's or a solute's
  chemical potential `v_i(T) (p - κ p²/2)`, a solid's `v_i p`. One potential's, so `dE = T dS - p dV` (T2).
  At the room's pressure every term is nought: an open cell is unchanged, to the bit.
- **Its pressure**, at a temperature: the root of `P (A + B (P - P_atm)) = n_gas R T`, `A = V - V_s - V_l` the room
  its solids and liquids would leave at the room's pressure (negative: they would not fit there) and `B = V_l κ`
  what a pascal squeezes out of them. A quadratic with one root that is not negative, whatever the cell holds:
  - gas over liquid: its gas's, a little under `n R T / A` (the liquid gives a little);
  - **full of liquid**, no gas: `P_atm - A / B`. Brim-full water warmed in a sealed vessel rises by `α / κ`,
    4.5 bar a kelvin at 20 °C and 10 at 50 °C; a hand's 74 kPa on a syringe's 100 mL of water squeezes 0.0034 mL
    out of it;
  - **a void**: no gas and more room than its liquid takes at no pressure: `P = 0`, the room left empty. A vapour
    it can make is then absent from an empty space, and its fast equilibrium (§8) fills the space with it: a liquid
    pulled on cavitates at its vapour pressure, by the boiling that is already there;
  - a pocket of gas squeezed small has the pressure that holds the liquid squeezed with it: no pocket is too small.
  A cell with no liquid is Stage 28's (its solids incompressible: with gas and no room, no pressure, V3).
- **A vessel's one pressure.** A sealed vessel's layers (§6, the column) stand at its pressure, each taking the
  volume it needs there, as an open vessel's stand at the room's: a layer is at a pressure, not at a volume. (A layer
  held to a volume could not boil: full of liquid it has no room to give.)
  - **A layer's state**: marked `pressed` with its top's seal (the world's, V3); its pressure over the room's
    (`over`), the volume it had taken of its vessel when the vessel was last sized, and its **cushion** `c`: its share
    of the vessel's free volume then (its top's gas's, or a void's). Its energy is `E = U + P_atm V` as a sealed
    cell's. Until the next sizing it feels its vessel as it grows: grown by `dV` it stands at
    `(P_atm + over) (c / (c - dV))^(5/3)`, and its state is where the volume its contents take, at the temperature that
    holds their enthalpy there, is what it had taken and has grown by; the same potential throughout. The law is
    stiffer than any gas's own compression either way (5/3 the largest exponent a gas has, each layer's cushion its
    share only), so the work a layer books against it is at least what its vessel's gas takes compressed and at most
    what it gives expanding: the second law's side. A large cushion is a layer at a pressure; a void is free until it
    is filled and then a wall; a vessel full of liquid leaves a billionth of the layer's own volume, next to rigid.
    (At a pressure alone a layer's boiling had no limit but its own heat: in a vessel with a microlitre of vapour
    space it made a litre of steam in a round, and heat ran from the colder layers to the warmer top.)
    Its fast equilibria run so: water boils in a layer where the vessel's pressure says (from 120 °C at 2 atm, from
    69 °C at 0.3 atm; until this stage a layer boiled at 100 °C whatever its vessel's pressure), and takes no more
    room than its vessel has. Sealed at the room's pressure, before its vessel is first sized, it is an open cell to
    the bit.
  - **Sized** (`Simulation::size_vessels`: before and after the pistons, as the column's last act, and in settling,
    where the vessel is sized to what its top came to before its layers' equilibria run, then in turn with them until
    neither moves, the equilibria's the last word): since it was last sized each layer has grown or shrunk against
    its cushion, and that work, the integral of the pressure it stood at, is booked between it and the top; then the
    one pressure at which the whole is full is found (each cell, holding its energy in its volume
    now, takes at `P` the volume `V'` with the work `-(P - P_atm)(V' - V_now)` in it; the sum of `V'` falls with `P`),
    and each cell is set there. With no gas and more room than its liquids take, it is at next to no pressure, the
    void in its top.
  - **Work between its cells** is work, not heat: energy alone along the column's edges, marked so in the step's
    ledger (`World::work`; W2), what one cell gives the other takes. A cell's resizing is in the ledger too, so a
    replay of the step reads each cell at the volume and the pressure it had as each entry ran (T1).
  - **What moves between its cells** (the column's turning, its gas rising, its solids sinking, its diffusion) takes
    its volume with it: the giver's taken volume less by what the amounts take at its state, the taker's more; and
    with its volume it carries its energy there, its enthalpy at the giver's state less the pressure's (over the
    room's) times that volume. (Its enthalpy alone is what crosses between two vessels, whose volumes stand, below.)
    All of a layer goes with all its energy and all it had taken. A layer's cells are not Stage 28's "cells sealed
    together": a column's edge is no gas path between sealed cells, as it is none from the open air.
- **What crosses carries its enthalpy at the giver's state**: `h_i(T, P)`, a gas's the table's, a solid's
  `h_i0 + v_i p`, a liquid's or a solute's `h_i0 + v_i (p - κ p²/2) - T (v_i' (p - κ p²/2) - v_i κ' p²/2)`: what the
  potential gives. A liquid leaving a pressurised cell takes the work that pushed it out (`v p`, less what its
  expansion holds back, 6 % at 20 °C); run down a pressure through anything that holds it back, its entropy rises
  by `v Δp / T`: a throttling, with no term of its own.

**Pistons** *(Stage 79; `chem/world.hpp`'s `Piston`, `Simulation::move_pistons`; `docs/TDD_79_SYRINGE.md`; asked for by
the user, 2026-11-27: "Holding the syringe handle should exert a force on it, the force of the player hand should be
limited")*. A rigid cell, or a column's top (its whole), may have a plunger: a piston of an area `A` between two
stops, its volume moved each step by the forces on it: a sealed vessel's with its pressure, as the step settles
(Stage 89, Flow between vessels, below); an open one's first in the step, at the room's pressure (what it displaces
runs out, or is drawn in, by the step's own processes).

- **Overdamped.** Its own mass stores nothing a step's friction does not take: it moves at the speed its forces give,
  `c v = F + (P - P_atm) A - f sgn v` (outward positive; `c` its drag, `f` its friction, which holds it still while
  the rest is within it), `P` its space's pressure after the step's move: implicit, so a stiff space (a liquid's) is
  as stable as a soft one.
- **The hand.** Held, it pulls the plunger toward a volume (where the player drags its handle), with what force that
  takes, at most `F_most` (79.8 N: a thumb on a plunger, the lab's `instruments.json`); past it the plunger moves
  only as its forces at `F_most` let it, or not at all. Let go, it is free: `F = 0`.
- **Tightly joined vessels** (the user, 2026-11-27: "I want to be able to connect the syringe to any vessel, sealing it
  with the connection then allowing me to interact with the plunger all the while ... a principle which will be
  applied to all setups with tightly connected vessels"; "I prefer you would simulate each of the syringes
  independently, simulating the exchange of liquid/gas between them"; asked, the exchange "solved within step"; "Does
  the tube restrict the flow? It should": an ordinary 4 mm tube). Each vessel keeps its own contents, temperature and
  pressure; what joins them holds back what crosses, and the step's moves and crossings are found together: Flow
  between vessels, below. (Stage 79 ran each plunger alone and then each connection, in sub-steps, with Poiseuille's
  law for the tube: a push was stiffer than a pull, a pair of pure water stood, and water ran thirty times too fast.
  Stage 89 replaces it.)
- **The hand's pace.** A hand moves a plunger at most 0.3 m/s (design: a person's pace), pushing only as hard as that
  and what resists take.
- **The energy.** The hand's work `F dx`, along the piston's edge from the lab's mains (Stage 32's reservoir of work),
  is the only work: `E = U + P_atm V` holds the room's work on the plunger's back and the gas's on its face, and the
  drag and friction are heat in the cell, so `F dx = (P_atm - P) dV + (c v + f) |dx|`. With `P` the pressure after
  the move, the gas takes at least the reversible work of a compression and gives at most it on an expansion: its
  entropy never falls (T2). A free plunger does no work; its cell's `E` stands.
- **Traced** (§18, W1): each piston within its stops, its hand within its most (none let go), the energy along its
  edge the hand's work over the step's moves, no more than its most over the way it went; a step's state before it read at its volume then (`StepTrace::volume_before`),
  and a sealed vessel's plunger's move in the step's ledger (a resize, as a vessel's sizing: what ran before it is
  replayed in the volume it then had, Stage 89). Work
  to or from a reservoir of work (`WORK_KELVIN`, the lab's mains) is no heat, either way (T1); a sealed cell's room for
  its gas is held at its own temperature (V3), and a sealed group still running gas after its rounds is brought to
  each cell's equilibria (P1).

**Flow between vessels** *(Stage 89; `chem/conduit.hpp`, `src/closure.cpp`; `docs/TDD_89_FLOW.md`; the second of the
two stages the user asked for, 2026-11-27: "the proper mechanisms required to solve connected vessel compression,
liquid and gas transfer, and related phenomenon in a correct and consistent manner which will make realistic and
theoretical sense"; the user's choice of flow law: the realistic one)*. This is the full design's "gas flow ...
through a conductance, integrated implicitly", for sealed vessels, liquid and gas alike.

- **A conduit** (`Edge::conduit`): what joins two vessels and holds back what crosses it: up to four round pieces in
  series, each a bore and a length (a syringe's nozzle, 2 mm by 1 cm; the tubing, 4 mm by 30 cm; the glassware's own
  numbers). An edge with one is no gas path: each end keeps its own pressure, and a vessel open to the room only
  through one is sealed from the room (a syringe on an open flask draws the flask's air through its nozzle, at the
  nozzle's pace). Where it meets each vessel (`Edge::foot`): at a foot it is given the vessel's lowest liquid while
  there is one, layer by layer, then its gas; at a top its gas, or with none its liquid.
- **Its law**, from its geometry alone (pure; every number a published correlation's, `data/flow.json`): a mass rate
  `m` takes the drop `ρ ΔP = Σ m² / (2 A²) · [64 x⁺ + N12(a, b) + e]` over its pieces, `x⁺ = L / (D Re)`,
  `Re = m D / (A μ)`:
  - `64 x⁺` is Poiseuille's drop;
  - over it, the piece's entrance, seen two ways: `a`, attached, what Shah's laminar developing flow has over
    Poiseuille's (the boundary layer's `13.76 √x⁺` short, 1.25 velocity heads long); `b`, separated, a sharp
    contraction's loss `0.5 (1 − A / A_before)` (from a vessel: 0.5) and what Churchill's friction factor (laminar,
    transition and turbulent in one formula; a smooth wall) has over Poiseuille's, times `L / D`: nothing until the
    flow is turbulent. `N12` is their 12-norm: whichever loses more, joined as Churchill joins his regimes;
  - `e`, Borda and Carnot's expansion out of the piece, `(1 − A / A_after)²` (into a vessel: 1, its jet's energy).
  The Reynolds number holds no density, so the right side is one function of `m` for a liquid and a gas. A liquid
  takes its own density; a gas the density at the mean of the two pressures and the giver's temperature (the
  isothermal pipe's `M (P₁² − P₂²) / (2 R T)`, without its acceleration term), and never more than the choked rate
  through the narrowest section, `A P₁ √(γ M / (R T)) (2 / (γ + 1))^((γ + 1) / (2 (γ − 1)))`. The drop rises with the
  rate everywhere, so the rate at a drop is one root.
  Held to measurements (`docs/DATA_SOURCES.md`, each with a gate test): a smooth pipe's turbulent friction within
  2.1 % of the fit of the Princeton Superpipe's data; a short sharp-edged tube's discharge within 0.03 in `Cd` of
  Lichtarowicz, Duggins and Markland's correlation of the measurements, l/d 2 to 10, from creeping flow to
  turbulent. Water through a syringe's nozzle at a thumb's 74 kPa: 30 mL/s (`Cd` 0.78), where Poiseuille's law gave
  2900; through two nozzles and the tube, 22.5.
- **The closure.** A **node** is a sealed vessel: a sealed rigid cell with the layers under it, at one pressure
  (Stage 88); an **end** is any cell that is not sealed, at the room's pressure. Nodes joined by conduits are a
  group; a sealed vessel with a plunger and no conduit is a group of one. The unknown is each node's pressure as the
  step ends. Given the pressures, the nodes are taken from the highest down (what crosses runs down the pressures,
  so the highest only gives):
  - **each conduit's crossing** over the step, by its law at the two end pressures, of what stands at the giver's
    port; a port that runs dry within the step gives what stands there next for the time that is left. (Stage 256)
    Each species' share is taken to its nearest quantum, so what stays keeps what crosses' composition (a syringe
    pushed to its last two quanta of water kept an ion of each of water's own, rounded down), and the most plentiful
    gives back what that rounding took past the share's mass;
  - **what crosses carries its enthalpy at the giver's end state**, `h(T_end, P_end)` (Stage 88): the giver's whole
    content is brought to its end pressure and the share that leaves is pushed out at it. That is an expansion, or a
    compression, against a constant outer pressure, which the second law allows at any step's length; what arrives
    is throttled down to the taker's pressure;
  - **each plunger's move**, by its forces at its node's end pressure (above), read as the step's whole move, the
    hand's work `F dx` with it;
  - **the room its contents then need** at that pressure: each of its cells, holding its energy with what came in
    and the hand's work, takes the volume at which it stands at `P` (Stage 88's `at_pressure`), less what leaves.
  A node's **residual** is the room its boundary gives less the room its contents need: rising with its own pressure
  (the plunger gives way, the contents are squeezed, more leaves), falling with a neighbour's (more arrives). With
  room to spare at next to no pressure the node stands there: a void, which its liquid's boiling then fills
  (Stage 88). Because every piece is taken at the end pressures, a stiff vessel (a liquid's) is as stable as a soft
  one, a push on one vessel is its neighbour's at once, and pushing takes what pulling does.
  - **Solved**: one node, a bracket and regula falsi (Illinois'), which no kink troubles; several, Newton on the
    pressures with the Jacobian by differences, a step kept only if it lowers the largest residual; what Newton
    leaves (one solve in a hundred under hands jerked at random), each node closed inside the one before it (exact;
    two or three nodes), or sweeps of each one's own solve. Sweeps alone are no method: two syringes on a tube are
    coupled 20 to 10 000 times more strongly than either gives, a little water next to much air forty million times.
    The residuals have kinks, and a vessel comes to rest on one: a plunger slowing stands a hair off the edge of its
    friction; two vessels levelling stand a hair off where what crosses turns about (a gas one way, a liquid the
    other). So each slope is taken where the node stands: over a billionth of its pressure, and no further than a
    quarter of the way to a neighbour's, toward where its residual sends it (Newton's step with the slope there
    lowers every residual; with a slope across a kink it need lower none). To 1e-10 of the volumes a residual is
    the difference of (0.2 Pa in a vessel full of water); pressures not found are not applied, the next step's to
    find: none in any test.
  - **Applied** by the primitives there already are: the hand's work along its edge and the plunger's move, what
    crosses by `transfer` (up a giver's layers with its volume, Stage 88), each marked a crossing in the ledger; then
    each column sized (Stage 88), which finds the pressure the solve found.
  - **Then the fast equilibria**, as the step settles, before the open cells: every cell the closure touched is
    brought to them; where any moved (a vapour condensing as it is squeezed), each vessel with a plunger is closed
    again, alone: its plunger's whole move at the pressure it now ends at, less what it has moved; and so on, at most
    four times. What crosses a conduit is found once in a step, with the step's moves; what the equilibria then leave
    across it is the next step's. (Crossing again within the step, "by the law less what has passed", left
    pressures at which a conduit could pass nothing either way: residuals with flat stretches, no one answer.) The
    equilibria have the last word (P1); they move a pressure back toward where it was, so the work booked at the
    solve's pressure stays on the second law's side.
- **Traced** (§18, F1): each crossing the closure made is in the step's trace with the pressures it was solved at,
  the giver's temperature there, its mass and energy and what its conduit's law was asked: down the pressures,
  within the law and the step, carrying its amounts' enthalpy at the giver's state; and each ledger entry marked a
  crossing is one of them. A crossing runs down the pressures the step ends at, found with every other of its step,
  not those a replay of the ledger reads at its entry: T1 asks an unmarked gas transfer between sealed cells the
  replay's pressures, as before, and a crossing nothing (Stage 79's exemption of "gas in a space a piston moved" is
  gone). T2, the world's entropy, is the arbiter of the whole.
- **What it gives**: two syringes of nothing but water move as one, pushed and pulled with the same force (12 N at
  1 cm/s: both frictions, both drags, the tube's drop); a hand's whole push squeezes 2 μL out of 50 mL of sealed
  water, and its pull lets it out to 7 kPa without a cavity; a hydraulic press holds four times the thumb's force on
  four times the area; air let into a vessel at a third of its pressure is choked at first, the giver cooling and
  the taker warming, and the entropy risen is the two gases' `n R ln(P / P_f)`; a syringe's last water goes through
  its foot and then its air, within one step. Three times cheaper than Stage 79's sub-steps on the syringe benches.
- **Sealed vessels joined with no conduit** (Stage 28) still share one pressure at once, by gas run between them
  until they are level.

**Heights and heads** *(Stage 94; `docs/TDD_94_HEADS.md`; the first stage of the plan the user approved on
2026-11-28 for tubing as a vessel: "The weight of the tube contents and their orientation should affect the pressure
at the ends, so situations like siphoning will work as expected")*. The full design's `P = P_gas + ρ g h`, at a
conduit's ports.

- **Heights.** A cell's floor has a height over the bench's datum (`CellMeta::height`); a conduit's port a height
  over its vessel's floor (`Edge::port_a`, `port_b`; at `PORT_TOP`, the vessel's brim). Stage 79's "foot" and "top"
  were the two ends of this. The lab's square has a side in centimetres (`data/glassware.json`, `square_cm`: what
  the picture's scale already made it), and every vessel its height from where it stands.
- **What stands at a port** is what the column holds at that height: the layer the port lies in (what of it is
  over the port), then the layers above as they come down to it, then the gas once the surface is at the port. What
  lies under a port stays: a dip tube leaves a heel. A port over the surface gives the gas (or, with none, the
  liquid: a vessel full to its top). A cell with no shape has no heights and no head: a port at 0 gives its liquid
  first, any other its gas, as in Stage 89.
- **A port's pressure** is its vessel's and the weight of the liquid over it, `P + g Σ ρ_k Δh_k` up its layers to
  the surface (the heights by the column's shape, as the step's solve begins).
- **What drives a crossing**: the two ports' pressures, less the weight of what crosses over the rise from the
  giver's port to the taker's, `(P_g + head_g) − (P_t + head_t) − ρ g ΔZ`. A gas's own weight is left out; a gas
  blown in under a liquid meets the liquid's head. With heads the giver may be the vessel at the lower pressure, so
  the solve finds every conduit's crossing first (they need the pressures and the heads alone) and then sizes the
  vessels in the crossings' order, a giver before its taker. The conduit holds what its giver gives (until a tube is
  a vessel of its own, Stage 95).
- **Never past level.** A crossing lowers the surface it leaves and raises the one it joins, by its mass over each
  one's area there, and that is in the law it is met with: the rate is the root of
  `G(m) + ρ g dt (1/A_g + 1/A_t) m = ρ ΔΦ` (`conduit_rate`'s `give`). So two vessels come level without swinging
  at any step's length. Each conduit counts its own effect on the levels; two on one vessel see each other's a
  step late.
- **Vessels open to the room** joined by a conduit are in it too (nothing to solve, each at the room's pressure,
  but their heads run what stands at their ports): communicating vessels.
- **Gravity's work is in the ledger.** A liquid that falls from its giver's surface to its taker's gives up
  `m g (Z_g − Z_t)`; pushed up, it takes it. It crosses from a reservoir of work named `gravity` (at the mains'
  temperature, so it is no heat: T1), which the world makes when its first conduit is set, with an edge to each of
  the conduit's ends: a world with no conduit is as it was, cell for cell. Without it a column filling a closed
  flask would squeeze the flask's air with nothing to pay for it, and the world's entropy would fall by `v ΔP / T`
  (T2). Pours and drains stay kinematic, as before.
- **Traced** (§18, Z1): what a cell takes from gravity in a step is its crossings' weights, each its mass times `g`
  times its fall (in the crossing's row); F1 asks the law with the drive and the give the crossing was met with,
  and its enthalpy at the giver's own pressure.
- **In the lab**: a syringe stood in an open vessel (`stand`, Stage 71) has its nozzle in the vessel's liquid, not
  the room's air: pulled, it draws the liquid up; pushed, it gives it back.
- **What it gives**: two open vessels joined at their feet level to 0.4 μm, the wide and the narrow at one height,
  at a step and at four steps' length alike; three in a row, one on a block of 6 cm, to one height over the bench;
  a vessel with its port 4 cm up drains to 4.00 cm and stops; a 1 m column of water fills a closed flask until its
  air stands at `P_atm + ρ g Δh` (110.79 kPa), gravity having given 0.056 J and the entropy never falling; a
  syringe held 10 cm over a beaker draws 39.1 mL of a 40 mL pull, its air 0.98 kPa under the room's.

**Tubes** *(Stage 95; `chem/path.hpp`, `src/closure.cpp`, `src/tube.cpp`; `docs/TDD_95_TUBES.md`; the user,
2026-11-28: "Tubing should be a vessel, with layers and all the related simulated expectations from any other
vessel ... movement along the tubing is by the pressure difference at the ends ... The weight of the tube contents
and their orientation should affect the pressure at the ends, so situations like siphoning will work as
expected")*. Rigid tubing, in the core: its picture is Stage 96's, its place on the bench Stage 97's.

- **A path** (`chem/path.hpp`, pure): vertices in space, metres, z up over the bench's datum, joined by straight
  runs; at an inner vertex the two runs are joined by an arc of the vertex's fillet radius, tangent to both (none:
  a sharp corner). Lengths are along it from its first vertex. It gives the place, the tangent and the height at a
  length, and of a stretch its mean height, its highest and lowest points and the angle it turns through. Its arcs
  ask the sine, the cosine and the arctangent, which the core computes itself (`chem/math.hpp`, §3: fdlibm's, under
  1 ulp, the same everywhere).
- **A tube** is a path, a bore and a row of cells along it, joined in order by **run edges**, with an end edge at
  each end to a vessel's cell at a port (Stage 94), or none (closed). Its contents are **slugs**: the cells of the
  row that hold something, in order from its end a to its end b, each a sealed rigid cell whose volume is the span
  of the bore it fills. The slugs fill the tube exactly (V4). A slug keeps its matter: where it lies is the volumes
  before it, so a liquid's front moves as the liquid does and the step smears nothing along the tube.
- **Each slug has its own pressure** (at the middle of its span), found with the vessels' in the closure: its
  residual the room its span gives less the room its contents need there.
- **An interface** between two slugs moves a volume `v` in the step, the root of
  `P_k − P_k+1 = D_k(v) + D_k+1(v) + ρ_k g (z_i − z_k) + ρ_k+1 g (z_k+1 − z_i) + give·v`: each slug's friction over
  the half of it next to the interface, the weight of each half over its rise (`z_i`, `z_k`: the heights of the
  interface and of the slug's middle; a gas's weight left out, as at a port), and what the move itself takes off
  the drive (the path's slope where the weights change), so a U-tube settles without passing level at any step's
  length. Nothing crosses an interface but work.
- **A slug's friction is its share of the law Stage 89 gives the whole tube.** With `F(s)` the loss in velocity
  heads from the tube's inlet to a distance `s` along it (a piece's law, above, without its expansion:
  `64 x + N12(a(x), c + t)`, `x = s / (D Re)`), a stretch from `s1` to `s2` takes `F(s2) − F(s1)` at its own
  fluid's Reynolds number (from the inlet itself, all of `F(s2)`: the contraction is the inlet's), and the
  expansion is the outlet's. The inlet is the end the stretch's own flow comes from. One fluid end to end is
  Stage 89's conduit, to the sum. A turn adds its own loss (sourced and held to its source: `docs/DATA_SOURCES.md`).
- **At an end**, by the pressures: outward, the end slug's matter crosses to the vessel (if all of it goes, the
  rest of the step's flow is the next step's); inward and alike the end slug, what stands at the port joins it.
  What lies between the port and the end slug's middle is the slug's own half, whichever way the crossing runs and
  whatever crosses: its weight is that half's (with the giver's own density each way, two waters a millionth apart
  were both downhill at once near rest). Gravity's work on what crosses there is reckoned with the same weight, for
  the volume crossed: what gravity gives and what the pressures give come to the drive over that volume, so the
  heat a crossing makes is never under nought. A droplet riding in a gas does not stop the gas at the port, nor
  hold it up: it does not bridge the bore, and the two leave side by side, each by its own law over the whole span.
- **A new slug.** Where what stands at the port is unlike the end slug (a liquid where the slug is a gas, a gas
  where it is a liquid, a liquid the column would keep apart from it), the row's end cell is a node of its own at
  the tube's end, with nothing in it as the step begins: what comes in goes to it through the tube's mouth alone
  (its contraction), and the interface between it and the end slug moves by the same law as any other. Its
  pressure is the tube's end's: not one of the solve's unknowns but the root of its own residual given its vessel's
  pressure and its end slug's, found by itself at every evaluation (an orifice with no length next to a slug's
  half is the stiffest pair in a tube). From the step's end on it is a slug like any other. What leaves still
  leaves from the end slug.
- **A slug's weight is its liquid's mass over its span** (a droplet in a gas weighs a droplet), and it is a liquid
  for its friction, and for what is alike it, where liquid fills most of it.
- **Put in order along the path**, each step before it settles (`src/tube.cpp`): alike neighbours are one slug
  (two liquids by the column's measure, each with no bubble; two gases; a gas and a void); a slug shorter than half
  its bore rides in its neighbour, and a gas with less liquid than that in it is a gas with a droplet, a liquid
  with less gas a liquid with a bubble (no plug is shorter than half its bore: it bridges the bore or it does not);
  the slugs are packed from the row's second cell, each end's cell kept free; a slug that holds a gas (or a void)
  and a liquid parts into two, the gas at its higher end. Solids ride in their slug. One parting a tube a step.
  (Stage 99) A gas that would stand under a pascal alone in that room is nothing, here as to the closure: it stays
  with its liquid, whose own equilibrium takes it back, and the room is parted off a void (mercury's vapour at 25 C
  is a quarter of a pascal: Torricelli's void over a barometer's mercury is a true one here).
- **A liquid's highest point under what it can stand** (the pressure its fast equilibria would make gas of it at:
  each one that makes one gas of what is not gas, that gas's pressure at equilibrium, `P_atm e^(A/νRT)`; nought
  with none). Where that point is its end against a gas or a void standing lower, a bore's length of the liquid is
  put with that gas, whose fast equilibrium then brings it to the liquid's own vapour pressure: a liquid
  evaporates into what lies over it. Elsewhere (the top of an arch, a closed end) the part its own weight takes
  under it is split off as a slug of its own, whose pressure is then that part's: it boils by its own equilibrium,
  or stands at nought with a void (Stage 88's third state). So a column closed at its top stands as high as the
  pressure at its foot holds it over its own vapour, with no rule for barometers.
- **Energy.** An interface's move is work between its two slugs (W2), each brought to its end pressure against
  that pressure as any vessel in the closure; what friction takes stays as heat in the slug it was lost in; the
  weight's part crosses from gravity's reservoir (Stage 94) to that slug: each half's head, as the move was met
  with it, over the volume moved (Z1: the slug's mass times `g` times its centre's fall, to the step's first
  order). A void's span holds what the room's pressure gives it (`P_atm V`: a sealed cell's energy is
  `U + P_atm V`), and no entropy. Heat passes between neighbouring liquid slugs by conduction over the bore's area
  (the column's rule).
- **What is dissolved crosses** *(Stage 110)*: between two neighbouring liquid slugs that differ in what they hold,
  and between an end slug and the liquid at its port where the end lies under it, each species diffuses by the
  column's law (§9, Nernst and Planck's at no current; the profile of two uniform media meeting, by the edge's age,
  as across a split vessel's sides), over the bore's area. A current (§9, "Cells and circuits") moves ions along the
  same edges by their transport numbers. Neither is a flow: no interface moves, no volume crosses. The liquid at a
  port is the layer its height is in, or the vessel's own cell where it holds its one liquid; in a vessel split in two
  sides (Stage 139), its side's layer (`Tube::side_a`, `side_b`: the lab's, by where the end stands against the
  vessel's middle, an end at it on the side facing the tube's other end).
- **A gel** *(Stage 110)*: a tube filled with a liquid set as a gel (agar's: what is dissolved moves through it as
  through its water, §20) takes no part in the closure: none of its slugs flows, nothing crosses its ends but by diffusion and a current, and it
  siphons nothing (F1: no crossing along a gel tube). A salt bridge is a gel tube: an inverted U of potassium nitrate
  in agar, its ends under two vessels' liquids; its length one slug (§20).
- **A span that cannot be closed is taken in halves; so is one in which a slug is emptied.** What leaves a tube
  is its end slug, then what lies behind it: where a slug gives all it holds before the span is out, the span is
  closed over its two halves in turn, so the rest has its time (else a tube could pass no more than it holds in a
  step). And where the solve for a group's pressures finds none (hands that jerk, a port run dry: a residual flat
  or broken where it stands), the same: the group's step is closed over its two halves in turn, each tube put in order between, a plunger moving in each from where it stands
  at that half's own force; down to an eighth of the step (and of 1/60 s), and (Stage 132) no more than 32 halvings in
  a step: a guided step of seconds whose spans closed at no length was halved everywhere to 1/480 s (2,047 halvings,
  two minutes for one step of a thermometer's mercury); a step whose closure missed has the guide take the next an
  eighth as long. Before that, where Newton's slope says nothing, each
  node's own solve in turn (the worst first) and Newton again from there; and where a hand has jerked, the
  plungers' moves taken on by degrees, each stage from the one before (with none of the move the old pressures all
  but close it). Newton's steps are judged by the length of all the residuals, not the largest. In a span that is
  not halved again, the share of the plungers' moves that closes is what they move in it (a hand held up there
  goes on in the next; its work is its force over what it moved). Every slug is closed to a share of its tube's
  volume (one all but emptied has next to nothing of its own).
- **Traced** (§18): V4, a tube's slugs fill it; F1 for an interface (its row: the two pressures, the heights, the
  give, the volume moved: down its drive and within its law); Z1 for a slug.
- **The lighter passing the heavier** *(Stage 98; `docs/TDD_98_PATHS.md`; `chem/conduit.hpp`'s `bubble_rise`)*. In
  a bore wide enough, a liquid that lies over a gas (or a void) along the tube's rise does not stand on it: it runs
  down the wall about the gas's nose, and the gas rises as a long bubble. Its speed is measured, not derived: for
  a tube upright, Viana et al.'s correlation of 262 experiments, `U / sqrt(g D)` by the Eötvös number
  `g ρ D² / σ` and the buoyancy Reynolds number (0.34 in a wide tube of a thin liquid); none at all where surface
  tension holds the bubble, an Eötvös number under 3.37 (Bretherton: air in water, a bore of 5.0 mm), with a fit of
  one width between that and the correlation's range (White and Beardmore's water); aslant, Zukoski's part for the
  angle added, the least bore that moves Marcotte et al.'s (a bubble that stands upright may move at 45°); level, in
  a closed tube, none. The surface tension is water's (IAPWS), every liquid's until each has its own. Each step,
  before a tube is put in order, that much of the liquid (`U A dt`, no more than there is) goes in with the gas
  under it, and the tube's own parting puts it under the gas as a slug, or with the liquid that lies there. Gravity
  gives it its fall, from the interface to the gas's lower end, as heat where it lands (`Fell`, Z1). In the bench's
  4 mm tubing with water (an Eötvös number of 2.2) nothing of this moves: a tube of that bore is as it was, to the
  bit. *What it gives*: under 40 cm of water in a 12 mm tube closed at both ends, 10 cm of air rises at the law's
  9.5 cm/s, its foot at 19.0 cm after 2 s, at the top after 4.2 s; the water has fallen the air's length and
  gravity has given its `m g h`, 0.045 J; in a 4 mm tube it stands.
- **A liquid's end pulls** *(Stage 100; `docs/TDD_100_LIQUID_IN_GLASS.md`; of the plan the user approved on
  2026-11-28: "a capillary's pull: the pressure step across a liquid's end, in the tube's law")*. Where a liquid
  slug ends against a gas or a void in a tube, the liquid's side of the interface stands under the other's by
  `4 σ cos θ / D`: Young and Laplace's step for a meniscus that is a cap of a sphere in the bore `D`, `σ` the
  liquid's surface tension against its vapour (§10) and `θ` its angle of contact with glass, a datum of each liquid
  (nought where none is given: water wets clean glass, and so do the alcohols and the oils; mercury's 133.5°,
  measured on borosilicate glass: `docs/DATA_SOURCES.md`). The interface's law takes it with the weights,
  `P_k − P_k+1 + pull = D_k(v) + D_k+1(v) + ...`, so water climbs a glass tube until its column's weight is the
  pull (Jurin: `h = 4 σ cos θ / (ρ g D)`; at 20 C its rise times the tube's radius is the 14.877 mm² Richards and
  Carver measured), and mercury stands lower in a tube than around it. Between two liquids there is no step (their
  interfacial tension: Stage 102's), nor in a vessel, whose liquid lies level (§11).
  - **Its work is the surface's.** The side the interface moves toward is given the pull times the volume moved
    over what the other side gave: what wetting the glass gives a liquid's end, and takes back as the liquid draws
    off it. It crosses from a reservoir of work, the surface's (one a world, as gravity's: at no temperature, so no
    heat), along an edge to each of a tube's cells; of it the column's weight takes half to gravity as water rises,
    and friction leaves the rest as heat in the water. Traced in the interface's row (`pull`, and the quanta the
    surface gave): F1's drive takes it, and `Y1` holds it.
  - **At a tube's mouth** a meniscus has to be passed where what leaves the tube and what stands at the port are a
    liquid and a gas. What comes in is pulled or held by the step as any interface (it begins as a slug of its own
    at the mouth: water is drawn into a tube of air; mercury goes into one only pushed by more than its step, and
    into a bore of 0.2 mm not under 5 cm of itself). A gas leaves into a liquid that wets the glass only over the
    liquid's pull (a bubble's point: under it the liquid comes in instead, never both at once), and with the gas a
    droplet of the liquid riding in it, which is the meniscus's own liquid on the gas's side of it (let out by the
    gas's pressure alone, it ran out as fast as the pull drew it in: two syringes of water on a hose of air, at
    rest, ran water in and out of the hose's mouths without end, the surface's work paying). So a tube of air with
    its mouths in water rests with the water it drew in lying in it and its air the pull over the water. A liquid that
    does not wet the glass leaves only over its own. A liquid that wets it leaves into a gas held back by nothing
    (a drop forms at the rim), while the gas comes in behind it only over the pull: between the two nothing moves,
    so a tube lifted from water keeps what its upper end's pull holds, Jurin's height of it, and lets the rest run
    out. An end open to the room's air (a vessel with no shape, and so no floor to reckon a port from) has its
    port where the tube ends: until Stage 100 it was reckoned from the bench's datum, and water at an open end 10
    cm over the bench was drawn out by 10 cm of itself that no tube held.
  - **A slug left shorter than half its bore rides in its neighbour at once**, as a step is applied, not at the
    next step's ordering: a slug is closed to a share of its tube's volume and what leaves it is counted in whole
    quanta, so one pushed out to its last quantum of water, or come in by the quantum under its own pull, had a
    span a hundredth too small for it and no state at the step's end.
  - **The solver at a mouth's turn.** A mouth at rest stands where what crosses it turns: the liquid creeps in one
    side, the gas leaves the other, their slopes a fifth apart. Newton's slopes are taken a node at a time, so one
    end's may be from one side of the turn and the other's from the other, and the step by them lowers nothing
    however it is halved. The step tried says what the slopes are along it: where the whole step lowers the
    residuals to no less than a quarter (what crosses a mouth goes as the root of its drive, far steeper over a
    pascal than where it stands: Newton went to and fro across the answer), the slopes are mended by it (Broyden's
    update) and the step taken again whole, three times at most; the best landing is gone on from, and only where
    none lowers anything is the first step halved.
  - **Where a solve begins.** A node's pressure begins as its state's. A vessel or a slug brim-full of liquid, with
    no gas in it, warmed a little at the span it had, stands megapascals from where it will (mercury 4.5 MPa a
    kelvin, water 0.6): it begins instead where it would rest against a neighbour that gives (one with a gas in it
    or room to spare, an end at the room's pressure), across an interface by its rest, across a tube's end or a
    conduit at the neighbour's own pressure, those that give first and outward from them.
  - **A liquid node's volume is told to a quantum of its liquid** (1.5 × 10⁻¹⁷ m³ of mercury, 1.8 of water): its
    tolerance is no finer, since what a step applied moves is whole (a slug of a thermometer's stem was held to a
    seventh of that). A node that holds a gas is held as it was.
  - **Out of a vessel brim-full of liquid, all of it may leave at a port**, whatever the port's height: nothing is
    there to take its place under it. (Of a vessel with a gas over its liquid, what lies over the port.)
  - **A liquid coming to a liquid only unlike it** (warmer, stronger) begins a slug of its own while the tube has
    three cells to spare; with its row all but full it joins the end slug.
  - **A void's energy is its span's, to the quantum.** A span with nothing in it holds `(P_atm - P) V`. An
    interface's work next to one is what leaves it holding that (with what the surface gives it), counted from what
    it holds and not from the move: a thread creeping in a fine bore moves by less than half a quantum's worth a
    step, and work rounded by itself was none, step after step.
  - **A liquid stands under a meniscus.** Its highest point is under what it can stand (above) where its own
    pressure is its pull under what would make gas of it: a span of gas can open in the bore only against the same
    step. (Without this the column under a barometer's vapour, which stands the pull under that vapour, was split
    at its top at every step.)
  - *What it gives*: water 59.44, 29.72 and 14.86 mm over its dish in bores of 0.5, 1 and 2 mm at 20 C (Jurin's
    to 2·10⁻⁵; rise times radius 14.861 mm², the measured 14.877 less the air's weight); mercury 10.07 mm under its dish's in a bore of 1 mm; of 4 cm of water in
    a lifted tube of 1 mm, 2.94 cm left; a barometer's mercury in a bore of 5 mm 761.43 mm, the 2.0 mm of its
    capillary depression under `P_atm / ρ g`, and its water 5.9 mm over where its vapour alone would hold it.
- **What is left out, by intent**: inertia (a U-tube settles and does not swing); a bubble's own shape and the
  film about it (slugs with flat interfaces); the lighter spreading over the heavier in a level run; air coming in
  at a tube's end against the liquid going out (a bottle's glug); what is dissolved crossing an interface (1e-9 m²/s through a bore: a
  centimetre in a day) and dispersion along a slug; a slug's state is read at its middle's pressure (a liquid's
  volume differs by its compressibility times half its head: 2e-6 a metre of water). One bore a tube.
- **What it gives**: a slug of water between airs at 2 atm and 1 settles at Boyle's 132 989 Pa; a U of water
  between a flask and the room stands `ρ g Δh` apart to 1.4e-5; a level tube full of water passes what Stage 89's
  conduit does, crossing for crossing; a siphon runs over its arch at its law's rate (to 6e-5), never past level;
  started empty it does not run (the water rises in the deeper leg while the air leaves by the shallower, and
  stands); hands jerked at random on two syringes joined by a tube leave no solve short; it breaks when the giver's surface passes its port (air follows the water in, the taker's water stands
  in its own leg at its own level); water let into a level tube of air crosses 27 cm in 1.52 s, the law alone 1.49;
  a column of water closed at its top stands 10.040 m over its dish, its own vapour over it at 3160 Pa (IAPWS:
  3170 at 25 C); mercury 763.44 mm under a void (`P_atm / ρ g` by the table's density: 763.43); each, from Stage
  100, with its end's pull in its bore of 5 mm: 10.046 m and 761.43 mm.

**Starved cells.** A rigid cell is left under-full, and flagged `starved` in the step's trace,
when its parent holds less gas than it needs (it draws all there is), or when a fast reaction in
it consumes gas as fast as it arrives (it draws its fill at most eight times a step). In reality
that is a partial vacuum; an open cell has no pressure below 1 atm to give it, so it is treated as
at 1 atm (a sealed one has its own). A cell is never left over-full.

Pouring and dripping are kinematic (no rate, no gravitational energy).
**Status:** Stage 4 implements the demo subset for gas, Stage 5 the drains, Stage 7 pouring,
Stage 8 overflow and the balloon's capacity (§13), Stage 28 sealed cells. Stage 89 gas and liquid flow at a finite conductance between sealed
vessels (conduits). Still to build: the balloon's tension law, a valve's and a frit's conduit, hydrostatic head and
gravitational energy, siphons, a vacuum pump.

**The vertical dimension** (Stage 47; `chem/sim.hpp`, `src/strata.cpp`; `docs/TDD_47_COLUMN.md`; asked for by the
user, 2026-11-24: "allowing for things like water and oil to not mix permanently, but for them to have some heat
transfer"; "adjacent cells should have a gradient between them, not always a crisp line").
- **A column.** A vessel of a standard shape is a column: its own rigid cell (its wall, its gas, the uppermost of
  its liquid) and, under it, layer cells, each a homogeneous layer of liquid with what is dissolved in it and its
  solids. Joined by column edges, which are no gas path (no gas tree, no sealing runs along them). Its shape is its
  glassware's (Stage 51): the inside's volume at 64 heights from the floor to the brim (`CellMeta::column_shape`,
  saved). A layer's bottom, middle (by volume) and top heights, and the area across each interface, come from it,
  so a conical flask's narrowing is in its diffusion, conduction and mixing; a column given none is a cylinder of
  its floor's area.
- **Grown as it needs.** A vessel starts as one cell. A column with no spare layer, where a steep step wants one,
  grows by four empty layers under its bottom at the next step's start (from the state alone: a saved lab grows as
  an unsaved one); one a gentle pour needs grows the same way. Emptied layers stay as spares (a world's cell ids are
  never reused). The bounds: no layer is split below half a millimetre, and (Stage 116) a column (a side) grows to
  32 layers at most, its resolution at any step (a split vessel's sides, a layer split a step faster than alike ones
  merged, grew without end at steps of a tenth of a second); past it a steep step waits for a layer to come free.
- **Its field** (Stage 420; T-SEP-1, `docs/roadmap/SEPARATION.md`; `docs/TDD_420_FIELD.md`). A column feels its
  own acceleration down its depth, a(d) = a₀ + w₂ d, d the depth under its top's liquid surface:
  `CellMeta::field` (a₀, m/s²) and `CellMeta::field_gradient` (w₂, 1/s²) on its top, set by whoever holds the
  vessel before each step (`World::set_field`; a rate the column reads, not state, as `stirring` is), standard
  gravity (`chem::STANDARD_GRAVITY`, 9.80665 m/s², the CGPM's of 1901) and none until set. A swing-bucket rotor's is
  exactly linear in depth: a₀ = g cos θ + ω² R sin θ, w₂ = ω² sin² θ (R the surface's radius, θ the bucket's swing).
  Every law of a column's own reads it at the depth it acts at: a stirrer's mixing and a stream's plunge (the
  potential energy they pay for), a split vessel's sides overturning (their head, ∫ρ a dd), bubbles stirring as they
  rise, an electrode's convection (Grashof's number). What joins vessels (a conduit's or a tube's head, a crossing's
  fall, Z1) and what falls through the room (streams, drops, rivulets, flames) keep standard gravity; a vessel in a
  holder takes no conduit or tube. Every law at a₀ = g, w₂ = 0 computes what it did, bit for bit. (Stage 468) A bench
  centrifuge sets it on each tube it holds before each step (§13 centrifuge), and the lab's settling reads it: a
  vessel's sinking solids' fronts by their depth (§11, Kynch's zones). Its wall's convection keeps g's (§20).
- **Its weight** (Stage 426; T-SEP-7, `docs/TDD_426_COLUMN_WEIGHT.md`). A column's potential energy is in the
  ledger. It is Σ over its cells (its top's condensed matter the uppermost) of each one's mass, its solids and liquids
  (never its gas, never a wall), times the mean of ψ over its solution's volume (a solid takes none of a column's
  height: it lies in its solution, as the column's heights are read). (Stage 508) A solid is weighed where it lies, at its
  cell's foot if it sinks in that cell's liquid and at its top if it floats, as m ψ + V p, V its volume and p the head of the
  liquid over it: its weight less that of the liquid it displaces, so a bead coming to its band gives up what its buoyancy
  does, and a layer split or merged round it costs nothing. At g this is a millionth of what a step's heat is; at 200,000 g a
  bead left out of it took the world's entropy down (T2). ψ(h) = a₀ h + w₂ (H h − h²/2) per kilogram,
  h the height over the floor (the vessel's shape: `column_height`, a split side's at its share), H the surface's
  height as the step's column process begins; g h under standard gravity. The mean is Gauss–Legendre's three
  points over the cell's volume: exact for a cylinder in a linear field. It is taken as the column's process begins
  and again before the column is sized at its pressure (a sealed vessel's) or its top resized; the difference, to a
  quantum, crosses gravity's edges (`World::weigh`: every column's top and layer has one, the world's gravity
  reservoir made with the first), shared by heat capacity among the cells whose matter changed in between (largest
  remainders; none with a heat capacity: the top's). What sinks warms them; what rises in a column with no stirrer
  cools them by what it lifts. (Stage 316) A stirred column's rise is its stirrer's work: it crosses from the world's
  reservoir of the stirrers' work (`World::stirs_cell`, at WORK_KELVIN, the lab's mains to a stirrer; made with
  gravity's by `weigh_columns`) to gravity's, the cells' heat untouched, as a stirrer's work is never booked as heat
  (a solid lifted off the floor takes no entropy from its liquid: T2). A trace row (`Weighed`: the top, the two
  energies, the weight, each cell's share, the stirrers' reservoir's alone where it paid) is held by Z1. What a reaction, a heating or a sizing does to the column's heights between those
  two moments is not booked (§20 `column_weight_between`): a millionth of a kelvin a step. (Stage 508) A column that
  warms as its matter moves (a salt parting from its water) grows and lifts its own weight, at its heat's cost. A real
  liquid has that back as the heat of its compression, T (∂W/∂T), which an entropy taken at the top's pressure (Its
  head) leaves out: the row says what was lifted over the temperature (`Weighed::lift`), and T2 counts it.
- **Its head** (Stage 428; T-SEP-6, `docs/TDD_428_HEAD_IN_LAYERS.md`). Each layer stands at its top's pressure and
  its head: the weight over its mean depth, `CellMeta::head` (Pa). In the column's own field (Its field), at a height
  h in a layer of density ρ, p(h) = Σ over the cells over it of ρⱼ (ψ(topⱼ) − ψ(floorⱼ)), and ρ (ψ(top) − ψ(h)), ψ
  the weight's (Its weight); its mean over the layer's volume by the same three points (exact for a cylinder in a
  linear field: g/A times the mass over it and half its own). The simulation keeps it as a step begins (what a
  command left) and again before the step's settling (what its processes left), and it is saved, so a lab loaded
  reads what one played on reads (`Simulation::weigh_heads`). What a layer's chemistry stands at reads it: a gas's
  activity there is its share of the top's pressure and the head (water at the foot of a deep column boils hotter:
  Clausius and Clapeyron's R T²/L ln(P/P₀), 0.3 K under 10 cm of water at 1 g; near 210 °C at 4,000 g in a 5 cm
  tube), and each condensed species' potential takes v (p − k p²/2) over it (`potential_over`, its partial molar
  volume of mixing with it: Stage 427), the joint solve as the settling. Its energy, its entropy and its volume stand
  at its top's pressure (§20 `head_in_chemistry_alone`): the work a column's weight does is gravity's (Its weight).
  A sealed vessel's layer is sized at its top's pressure (P2), its head over it as an open one's is. A hot floor's
  nucleate boiling (§7, Stage 53) already stood at its surface's pressure and its liquid's head (ρ g depth: 0.26 K
  under 10 cm). Off (the knob V5, `pressure.head`, a vessel's: `Ideal::Level`): one pressure down a column, every
  head nought, its hot floor boiling at its surface's pressure (`bubbles::Floor::level`).
- **What is dissolved in a field** (Stage 444; T-SEP-8, `docs/TDD_444_SOLUTION_GRADIENT.md`). A true solution
  orders itself in its column's field: each species at rest stands at one total potential down the column,
  μ + M ψ, its head (Its head) in μ. Between two layers a gap dz apart, at the field a there, each species' drift
  down is Φ = [(M − v̄ ρ) a dz − P (v̄ₗ − v̄ᵤ)] / RT − (ln γₗ − ln γᵤ): its buoyant mass (v̄ its partial molar volume,
  Stage 427; ρ the two layers' mean density), (Stage 452) the change of its partial molar volume down the gap under
  their mean head P (its head's v̄ P falls by v̄ dP and by P dv̄: what moving it lifts or lowers over it, as the column's
  weight has it), and the fall of its activity coefficient on the scale of concentration (the cell's log activity
  less its log concentration: Pitzer's for ions, NRTL's for liquids). It moves by Scharfetter and
  Gummel's flux, D A / dz [B(−x) cᵤ − B(x) cₗ], B(x) = x / (eˣ − 1) (its series near nought: B(0) is 1 exactly,
  so a column with no drift diffuses as Fick's did), x = Φ − z Δ, and so stands still exactly where its rest
  is, at any step. Ions carry no current: Δ, the field F (φₗ − φᵤ) / RT that holds them together, is the root of
  Σ zᵢ Jᵢ (Newton's, from the linear first order, 12 rounds at most); a salt sediments as a whole, each ion with
  half its weight (a 1:1 salt's concentrations at rest in the ratio e^(Φ/2)). (Stage 452, `docs/TDD_452_IMPLICIT_COLUMN.md`)
  A column's gaps are solved together, in one implicit step (backward Euler): each gap's flux at the step's end
  amounts, its drift, volumes and geometry as the step begins (read again at its end, twice at most, where it moves a
  species by a ten-thousandth of a cell's matter), each neutral species and each liquid that mixes through the whole
  column by Thomas's algorithm, the ions with each gap's no-current field by Newton's on the block-tridiagonal system;
  what each gap moves applied in the flow's order (down top to bottom, then up bottom to top). Every mode decays by
  1/(1 + λ dt): the slowest at diffusion's own pace at any step, a step past every λ landing on the rest. No cap: the
  system is an M-matrix, its fixed point the rest. Liquids cross (`liquids_cross`) by the
  same law on their activities: B(−Φ) aᵤ − B(Φ) aₗ, Φ the buoyancy alone (ethanol rises from water). Between a
  split vessel's sides and along a tube's slugs, across no field, the drift is the activity's alone.
  - **A layer splits where its field orders it.** A layer's rest in its field differs from its top to its floor by
    Σ wᵢ |σᵢ| h (w the species' mass share, σ its exponent a metre: the ions' at the linear field that holds them,
    Σ z c σ / Σ z² c, `rest_exponents`); past a step's worth (a thousandth, as a steep step's) the layer splits in halves,
    and two alike layers do not merge where they would, as one, be ordered past it. A column grows layers for it as
    for a steep step. NaCl at 1 g orders a 10 cm column to some 1e-5: one layer. 3 M NaCl at 4,000 g in a 5 cm
    tube splits; at 100,000 g it resolves into 16 layers and more. (Stage 508) Its
    halves, alike still, overturn only where the step's own drift would leave the lower the lighter: the lower starts a
    hair the warmer, by what sinks into it.
  - **Each layer's profile** (`Simulation::profile`, derived, never state). Within a layer a species stands, about
    the layer's own mean (its whole-number amounts, its chemistry), as Mason and Weaver's closed form has it: its
    rest σ h e^(−σ z) / (1 − e^(−σ h)), and on its way there the series of its modes, each fading at
    D (k² + σ²/4), from uniform at the moment its column was last mixed (`CellMeta::mixed_ticks` on its top, in
    the world's ticks: stamped on a stir, a pour landing, an overturn; saved, not digested). A profile integrates
    to its layer's amount exactly. D is Stokes and Einstein's for a liquid. Read by height (instruments and
    samples, T-SEP-4); the cells' fluxes read the layers' means.
  - **A profile keeps its field** (Stage 474, `docs/TDD_474_COLUMN_READ_BY_HEIGHT.md`). A profile formed in one field
    does not vanish when the field changes: a spun tube's gradient stays in it when the rotor stops, and fades at
    diffusion's pace. A column's top keeps when its field last moved (`CellMeta::field_since`: a move of its surface by
    a hundredth, or of its rise over 10 cm by as much, begins a new epoch) and the field its profiles formed in before
    (`held_field`, `held_gradient`, `held_age`, `held_ticks` when it was left). Of the epoch left and the one held, the
    stronger is kept: its field (at 5 cm down) times its age (at most 1e6 s), the held one's faded by e^(−t/1e6 s).
    The profile is then this epoch's, aged from its start or the column's mixing, whichever is later, and the held one's
    difference from uniform, Mason and Weaver's at its own field and age, fading at the slowest mode's rate in this
    field, D (π²/h² + σ²/4); never below nought. A mixing clears it (held before the last mixing: none). Mason and
    Weaver's equation is linear, so the two relax on their own; the fade by the first mode alone is §20's. Saved, not
    digested: the step reads no profile (SD3).
  - **The sedimentation potential** (`Simulation::sedimentation_potential`): Σ over a column's gaps of Δ RT / F,
    the potential its foot stands at over its top, on the conventional ionic volumes (H⁺'s nought). 1 M NaCl at
    rest at 100,000 g in a 15 mL tube: 1.64 mV, the closed form's (RT/F) (σ_Na − σ_Cl) / 2 over its span 1.65.
  - Off (the knob M9, `mixing.sedimentation`, a vessel's: `Ideal::Sedimentation`): no field pulls on what is
    dissolved; its activity alone drives it (a diffusion potential stays), and its column's ledger weighs none of it
    (the diffusion's and the alike merges' change of the column's potential energy is not gravity's, `Weighed::unweighed`).
- **Each step** (the column's process, after the drains and before settling):
  - gas in a layer rises to the layer over it, carrying its enthalpy;
  - the layers in use stay together under the top: one with no liquid over it rises into that place;
  - solids sink to the lowest liquid; a solid lighter than the liquid it is in (Stage 71: ice on water) floats up to
    the topmost liquid instead (one with no liquid round it falls into the liquid under it);
  - two layers merge where the lower is the lighter (it overturns: convective adjustment), or where they are alike
    and no steep step is beside them (one is enough);
  - stirred, the layers mix as far as the turning pays (Stage 49): of the work the turning dissipates this step
    (`CellMeta::stirring`, W, set by whoever turns it: the lab's turning energy over its 1.5 s), Γ = 0.2 raises
    the column's potential energy (Linden 1979's maximum mixing efficiency). It is spent from the bottom up (the
    stirrer stands on the floor; the layer it stirs deepens up the column). Two layers that exchange a volume v
    (each mixed as it lands) raise it by g (ρ_lower − ρ_upper) v d, d the distance between their middles; at
    V_u V_l / (V_u + V_l) they are one and merge, and what is left goes to the interface over them; where it pays
    for less, they exchange what it pays for. A stir stopped short leaves the column part mixed;
  - a pour's stream (Stage 51): what drained into the top this step landed at the speed of its fall (from a lip, an
    outlet or a cap 1 cm over the mouth to the liquid's surface, `sqrt(2 g h)`; `CellMeta::landing`). Its kinetic
    energy, ½ m u², is work on the column, of which Γ raises the potential energy. Its entrainment first: a jet of
    flux q and momentum flux M = q u entrains 0.32 sqrt(π/4) sqrt(M) a metre of its path (Ricou and Spalding 1961:
    0.32 Q0 x / d0). It passes the top and each layer no denser than its mixture, and plunges into a denser one no
    further than a forced fountain rises (Turner 1966: 2.46 M^(3/4) B^(-1/2), B = g' q). What it entrains it lifts
    into the top, paying g [Σ between (ρ_k − ρ_j) h_j + (ρ_k − ρ_top) h_top / 2] a cubic metre from the work. What
    is left mixes from the top down. Liquids of nearly one density mix fully as they are poured; strongly
    different ones as far as the stream's energy pays; a gentle pour lays a clean layer;
  - two layers that stay exchange what is dissolved down its gradient (Fick's law across the distance between
    their middles, each species' own diffusion coefficient, §7) and heat (by conduction, k A / dz, the solvent's
    conductivity; the edge's conductance set at the step's start);
  - where two neighbours differ steeply (a kelvin, or a thousandth of the solution's mass in a species) and a
    spare layer is there, the thicker splits into two halves, which then evolve apart. A gradient is resolved by
    thin homogeneous layers, never by a cell that is not one: cells stay homogeneous (§4.2);
  - the top is the size its layers leave it.
- **What is lighter.** A layer's density is its liquid's and its solutes' mass over their volume, the table's
  molar volumes scaled by the solvent's own expansion from 25 °C (Lienhard's water, `data/solutions.json`'s
  `solvent`).
- **In the lab.** A layered vessel reads as a whole (its contents, its temperature as they would come to mixed); the
  readout and the debug panel say how it is layered. Every pour pushes the liquid there down a place and lands as a
  layer of its own (Stage 51); its stream then mixes it as below. A gentle pour (`"gentle": true`, the pour menu's
  "pour gently") runs down the wall as a trickle and lands at no speed. A burner under a layered vessel heats its
  lowest layer. A bench may start a vessel layered (`"layers"`, from the top
  down). Saved and loaded, a column goes on exactly.
- **Poured from.** A layered vessel tipped to pour gives its top layer first; the one under it rises to the lip as
  the level falls to it. A pour reads the whole vessel's liquid (how much it holds, whether any stands over its
  lip). An outlet at its bottom, and the cap of one upside down, draw from its lowest layer that holds anything
  (Stage 49): their drains follow it at each step's boundary, as a burner's edge does, their rates kept.
- **Seen** (§12.2): a band of each layer's own liquid, read at the pixel's height. The layers lie level in the
  room at any turn, as the surface does: a band's top is the level that holds the liquid of the layers under it,
  read in the vessel's frame as the surface's is, and (Stage 208) of the surface's own shape (a lip it runs over
  stands its head over a flat surface's level: a top layer thinner than that was drawn under the ones beneath it).
  What it pours is seen as the layer at its lip (§12.3, The air between).
- **The wall in rings** (Stage 53; `lab/walls.hpp`, `docs/TDD_53_WALLS.md`). A glassware vessel's glass is its
  floor and rings of about 1 cm up to its brim (4 to 24), each a cell of the glass by its share: each a vessel's
  wall in its own right, as each layer of the column is a cell in its own right. Each loses heat to the room by its
  own outside, at its own temperature: its side by natural convection into the room's air (Churchill and Chu, the
  vessel's height its length), a floor's base as a disc facing down (Kadambi and Drake warmer than the air; Raithby
  and Hollands colder), and radiation by the wall species' emittance (glass: Lienhard's Table 10.1). Heat crosses
  half its glass to either side, in series with what it touches. A vessel whose wall has no known conductivity or
  emittance (the foam cup) keeps its bench's `loss`, shared by outside area. It conducts to the ring over it through the glass
  (the wall species' `conductivity`; borosilicate 1.2 W/(m K)). Each step its contact with each cell of the column
  is what it touches there times how fast heat crosses: natural convection on a vertical wall (Churchill and Chu),
  into the liquid (the liquid's depth its length) or into the gas over it (air: Lienhard's Table A.6). (Stage 411)
  A liquid's layer is driven by its density's span across it: Boussinesq's `|β| ΔT` at its film's temperature where
  both its ends expand alike; where its expansion turns within the layer (water's densest, about 4 °C), the lesser
  side's span besides (β straight between its ends), so its drive is never nought while its temperatures differ and
  has no cusp a ring could settle on (`walls::layer_drive`). The floor and
  the lowest liquid use Stage 45's heated floor (convection, boiling past its onset). (Stage 160) The floor is the
  liquid's by how much of it the liquid covers: all of it where the liquid would stand a micron deep over it (the
  depth the walls read a level to), its share of that under it; by the rest the floor's heat goes through the
  film into the gas over it, the liquid's contact and a dry floor's in series. A cell is of one temperature, so
  a floor that was the liquid's from the liquid's first quantum heated the gas over a dew as it heats a pool: a
  flask of vapour cooling to its dew point took 68 times the heat from its floor at the first quanta of dew, rose
  ten kelvin in four seconds and blew out 3 % of its vapour. A burner heats the floor. A
  floor boils with hysteresis: it starts past its cavities' onset and goes on down to its boiling point (its
  cavities keep their vapour), so a floor a flame holds between the two boils steadily. The floor's inside surface,
  half its glass under the middle the ring stands for, is where what crosses the glass is what the surface passes
  on: found to a bracket of 1e-9 K (Stage 72: by ITP, Oliveira and Takahashi 2020, never more steps than a
  bisection's and one, a few where the flux is smooth; the onset is a step in it). The floor's convection takes
  Lienhard's correction for thick boundary layers (8.37b) at every Nusselt number (Stage 73; it stopped at 10, a step
  down there, and two such surfaces stood within it): it rises with the floor's temperature, the surface is one.
  (Stage 80) What a vessel's walls read is taken on a grid: a temperature to 0.01 K, a level to a micrometre, the
  water's activity to 1e-6, a pressure to 0.01 Pa; each ring's outside and each contact is worked out again only once
  what it reads has moved on it. A convection's coefficient goes as dT^1/4, so 0.01 K at 10 K is 0.025 % of it. What
  the walls pass stays a function of the state alone: a lab saved and loaded sets what it would have (D2).
- **A powder bed** (Stage 53): solids lying on a floor take its heat through their bed over half its thickness, at
  Zehner and Schlünder's stagnant conductivity (broken grains, C = 1.40; the porosity the sediment's), with the
  liquid over them as its fluid, or the gas. A grain's conductivity is its species'; a bed's grains are those of its
  solids that have one, and a bed with none conducts as its fluid.
- **L1** (§18) holds a column together.
- **Its overflow** (Stage 71): a column that holds more than its vessel (another stood in it, its liquids grown)
  spills its excess from its topmost liquid down, past what L1 allows and no sooner.
- **A vessel in a vessel** (Stage 71; `docs/TDD_71_ICE.md`; asked for by the user, 2026-11-27: "each ring interacts
  with the layers it touches, heat transfer is by layer/ring, not full vessel to full vessel"; "the inner vessel
  should change the volume integral of the outer vessel, such that each layer is displaced the correct amount,
  increasing the level the correct amount"). The lab's `stand {item, in}` stands a vessel upright on another's
  floor, where its outside fits within the other's inside at every height and its foot with the others' in its
  floor; `place` takes it out. While it stands there:
  - **the other's volume integral** is its inside's less the inner's outside, from its foot to its rim
    (`glass::Vessel::outside_below`): the world's column reshaped (`World::reshape_column`: its whole volume and its
    volume under each height), the lab's levels read through it. Each layer's heights, the level, the surface, the
    overflow and what fits move by what the inner displaces at its height; a brim-full one spills it;
  - **ring by layer**: each ring of the inner's wall has an edge to each cell of the other's column, its conductance
    what of the ring's outside lies in that cell's heights: the liquid by the wall into water (Churchill and Chu,
    the other's depth its length), the gas over it by the wall into air, in series with half its glass; its floor's
    base the other's lowest cell. Its rings lose to the room only by what of them stands over the other's brim;
  - the other holds where it stands (it cannot be moved, stowed or poured from) while one stands in it; saved and
    loaded, the edges are the world's, found again.

- **Layers of liquids that do not mix** (Stage 99; `docs/TDD_99_LIQUIDS.md`; the user's word above, "water and oil to
  not mix permanently"). Whether two liquids mix is §10's hull, and a column gives it a place:
  - **Alikeness counts the liquids.** How much two layers differ adds the sum of the differences of their liquid
    species' shares of the liquid's mass, in the unit a dissolved species' has (a thousandth). Ethanol poured gently
    on water is a layer of its own until it has diffused or been mixed in.
  - **A boundary.** Two neighbouring layers whose liquids, taken together, would be two liquids (the flash of
    their sum) meet at a boundary. They never merge as alike. A stirrer's and a stream's work exchange nothing
    across it: each liquid is stirred in itself, and they stand apart through a stir. Where the lower is the
    lighter they overturn as any two layers do: they become one cell, which parts.
  - **Parting.** A layer holding two liquids parts: the lighter stays, the denser goes into a layer of its own
    under it, the layers under that a place down (where a layer is spare; until one is, the cell holds both, at the
    hull's activities). What is dissolved goes with the liquid that dissolves it. Solids sink or float by density as
    before (Stage 71): copper sinks through water and floats on mercury.
  - **No layer is thinner than a molecule** (Stage 532, `docs/TDD_532_PHASE_SIBLINGS.md`): a cell parts only where each
    of its liquids would lie over 0.3 nm deep where the column's contents come to, and a layer whose liquid is thinner joins its
    neighbour, whatever their liquids. A layer with no liquid at all (its last of it froze) joins the one over it. So a
    frozen plug keeps its last film of melt and the dew that falls on it in one cell, where they freeze onto it.
  - **Crossing.** Each liquid species crosses between two layers down its activity: in a step, `D A / dz · C ·
    (a_upper − a_lower) / max(γ_upper, γ_lower) · dt`, C the layers' mean molar concentration of liquid, D
    Stokes and Einstein's for a sphere of its molar volume in the two layers' mean viscosity, and no further than
    half the way to equal. Between layers that mix this is Fick's law on mole fractions; across a boundary the
    liquid on the other side fills to its saturation and no further (water in dodecane: six parts in ten thousand).
    Dissolved species do not cross a boundary (their partition between two liquids, iodine's extraction, is Open).
  - **In a tube** slugs of liquids that do not mix are unlike, and stay slugs, in the order they came; a liquid
    that falls through a gas in a wide bore (Stage 98) does so by its own viscosity and surface tension. A heavier
    liquid falling through a lighter one there is Open (with the columns of mercury, Stage 102: it needs the two
    liquids' interfacial tension).

**Side by side** (Stage 112; `chem/sim.hpp`, `src/strata.cpp`; `docs/TDD_112_SIDES.md`; asked for by the user,
2026-11-28: "If this introduces any horizontal asymmetry in some vessels, make sure to simulate them as two connected
horizontal cells/vessels, each with its own layers as usual, but also there could be a gradient between those
horizontal cells, for example voltage, or concentration, or temperature, or color. It should be represented visually
and in the simulation, the horizontal gradient should have a role like all gradients so far"; the user's choices: split
where an asymmetry arises, this mechanism first and on its own). A vessel's liquid may stand as two columns side by
side under its one top: a **left** and a **right**, each a chain of layers as a column's are, each with its **share** of
the cross-section at every height (`CellMeta::share`, `side`; the two shares the whole). A round cross-section split
at a share is split by a chord whose offset from the axis over the radius is the disc segment's (`split_offset`), the
partition's length that chord (`split_chord`).
- **Who splits.** Whoever makes the asymmetry: `Simulation::split_vessel(top, share, held)` between steps (Stage 110's
  electrodes), refused for a sealed vessel (one at one pressure is one column: Stage 88); a bench's vessel may be set
  out split (`"sides": {share, left, right, held}`). A split divides each layer's matter and energy by its share into
  the layer beside it; the vessel's uppermost liquid takes a place at the top of each side. **Joined** again
  (`join_vessel`, over a step: each of the right's layers into the left's at its middle's height, the right's column
  closed off as the step ends, `World::unsplit`) once what stands at each height on the one is alike what stands there
  on the other, unless the sides are **held** apart (`hold_sides`); a sealed one at once. Alike: the heights at which
  their densities differ by more than a twentieth of the vessel's range (at least 0.1 kg/m³) no more than two of the
  thinnest layers, and their contrast at each height, over the depth, under a steep step's (a gradient resolved into
  thin layers lines up as a whole; two solutions of one density and other colours stay apart).
- **Its top** keeps a film of the surface over both sides (at most half a millimetre, a tenth of the liquid): where
  it meets the air it evaporates and takes up gases as a top's liquid does. What comes into it past that (a pour, what
  condenses) is shared out into the two sides' first layers by share at the step's start of the column's process, its
  solids all. It is sized after both sides, the whole less every layer of both.
- **Each step**, each side stratifies as a column does (gas up, solids down, overturning, merging, splitting a steep
  step, Fick's law and conduction between its layers; a stirrer's work by its share), its film neither merging with
  nor overturning into a side's layer; then, along the **side edges** (`Edge::side`: between every layer of the left
  and every layer of the right; liquid and solid, no gas path):
  - **one level**: the two surfaces stand at one level (within a micrometre): what stands higher runs across from its
    topmost liquid;
  - **the exchange by height** (the user's test, 2026-11-29: lifted, the two sides' layers stood at different heights,
    the boundary crisp): at each height (over 32 slices of the depth, cut at every interface of either side) the
    liquid runs across by the difference of the two sides' pressures there, less the one offset that leaves no net
    flow, at c √(|Δp| / ρ) through the slice's height times the partition's length; c = 0.4746 · 3 / √2, so that two
    even halves carry across their lock what Rotunno, Klemp, Bryan and Muraki 2011's constant state does (each layer
    half the depth at 0.4746 √(g′H); the Boussinesq two-layer flow with Benjamin's fronts, which their Navier–Stokes
    runs bear out). What runs across **lands at the height its density belongs at** on the other side: merged into a
    layer alike it, else a layer of its own between the lighter over it and the denser under it. So a difference
    across relaxes until the two sides' layers stand at the same heights, and the two are then one (below); no more
    than half a layer goes in a step;
  - **stirred**, its turbulence exchanges what faces across: u = (ε w)^⅓ (Kolmogorov's), ε the stirring's power per kg,
    w the partition's length, through the overlap's area, as far as the two are one;
  - **the gradient across, a profile, no cells** (the user's proposal, 2026-11-29: "can we just directly represent
    each cell and the gradient step between them in a way which would be closely equivalent to actual multiple cells,
    but without simulating the actual separate cells?"; chosen: across first, the profile everywhere): each side edge
    keeps its gradient's **age** (`Edge::age`, s: how long its two layers have faced each other with liquid, as two
    liquids met at a sharp step; a step older each step they do, none once they do not). Across it what is dissolved
    crosses as the closed form of two uniform media meeting gives, Δc √(D/π) (√(age + dt) − √age) (their boundary at the two's mean) through the
    overlap's height times the partition's length, each species its own D (its error-function profile of variance
    2 D age), with Nernst and Planck's field as a column's layers have it; once a profile is wider than the two sides'
    middles are apart (half the cross-section over the partition's length), as between those middles; a divider's
    slab in series. Heat by conduction (the side edge's conductance, set at the step's start), across the middles'
    distance. Each cell holds its own matter and what has crossed into it and reacts on it as one uniform liquid; the
    drawing alone shows where in it the crossed matter lies (§12; the user's choice: the cells react on their
    contents, the rendering shows the gradient).
- **A porous divider** (`CellMeta::Divider`, `Simulation::set_divider`; asked for by the user, 2026-11-29, to see a
  gradient across and one down at once; the user's choice: its slowing from a measured source): a slab of sintered glass
  beads between the two sides (`data/walls.json`: 3 mm, porosity 0.40, formation factor 3.4, Bolève et al. 2007's for
  glass-bead packs). While it stands the sides are held apart and no liquid runs across (no lock exchange, no stirring
  across; the two surfaces still level, as through its pores); what is dissolved crosses its slab at D / F in series
  with the liquid on either side, heat at its conductivity (Zehner and Schlünder's bed of glass spheres in water, Stage
  53's). The lab's `divider {vessel, on}` sets one down a vessel's middle (splitting it in halves) or lifts it; the
  selected vessel's button, "divider" or "lift divider"; a bench's `"sides": {..., "divider": true}`; a tutorial's
  check `divided`.
- **In the lab**: a vessel's layers are both sides' (its whole, its fill, its contents); its view lists its left's in
  `layers` and its right's in `layers_right`, each from the film down, and `split` (the left's share); a burner heats
  each side's lowest layer through its share of the floor, each ring meets each side's layers on its arc of the wall;
  a drain leaves from one side's lowest layer; a conduit's end in it (the closure, Stage 89) is both sides', what stands at
  its port ordered by height over them. Saved and loaded with its shares, sides, holds and side edges (a lab with
  none saves and digests as before).
- **L2** (§18) holds a split vessel's sides together.

**Gas exchanged at an open mouth** (Stage 50; asked for by the user, 2026-11-25, as the weighing experiments showed
a dish keeping its own carbon dioxide and steam). Gas moved only by bulk flow until Stage 50; now an open vessel's
gas also exchanges with the room's air by **diffusion** through its mouth.
- An edge may exchange gas (`Edge::exchange`, `World::set_exchange`): its area over the length it diffuses along,
  m. Each step, after the drains and before the settling (`Process::Exchange`), each gas crosses it from the cell
  where its **mole fraction** is the higher, at `D c G (x_a − x_b)` mol/s: `D` its diffusion in air at the two
  cells' mean temperature (`gas_diffusion`: `D298 (T / 298.15)^n exp(−B (1/T − 1/298.15))`, NIST TN 2279's form, `B` steam's
  alone, Stage 129; `data/species.json`'s `air_diffusion`,
  `docs/DATA_SOURCES.md`), `c` the gas's molar density at 1 atm there, `G` the edge's. Over the step, the exact
  relaxation of the two cells' fractions toward each other, never past equal, each gas with its own enthalpy.
  Driven by the mole fraction, the same air at two temperatures exchanges nothing.
- (Stage 111) **And by buoyancy** (`Edge::convection`, `World::set_convection`): a volume `Q` that crosses each way
  a second, every gas at `Q c (x_a − x_b)` mol/s in the same relaxation (only gases cross an exchange).
- **A vessel's mouth** (the lab, at each step's boundary): Stefan's tube from what the vessel holds up to its
  brim, `G` the integral of `dz / A(z)` over the inside's cross-section inverted (at least 3 mm under the brim's
  mouth). A vessel of no standard shape, and one closed by what is on its mouth, exchange nothing. (Stage 111) Where
  its gas is lighter than the room's air (hotter, or richer in steam), Epstein's buoyant exchange through a horizontal
  opening, `Q = Fr D² (g D Δρ / ρ̄)^½`, `D` its mouth's width, `ρ̄` the two gases' mean density, `Fr` his fit over
  the opening's depth over its width (0.055 for a thin rim; `lab::walls::exchange_flow`); through a stopper's bore or
  a lid's gap, the smaller of the mouth's and the bore's (Stage 437: under a vessel resting on the mouth, the gap all
  round its rim, `rest_gap_mm`, as a bore of its area `π D g` and the rim's depth, in series for diffusion as a bore
  is); a net outflow through it (boiling's steam) cuts it as
  Cooper's combined model has it, to nothing at flooding (`lab::walls::exchange_left`). A vessel that holds a liquid
  keeps to diffusion (the user's choice, 2026-12-01): its gas is held at its liquid's saturation, a real one's far
  from it, and buoyancy would carry that away many times faster than water evaporates (a liquid's evaporation at its
  surface is not yet rated: §20). Every edge's exchange is worked out from the fractions as the process began, so two
  vessels alike exchange alike. (Stage 507, `docs/TDD_507_BURNED_AS_IT_COMES.md`) **A gas burned as its mouth brings
  it**: the rated reactions take a step's burning before the exchange, which alone would fill the cell as if none
  burned while it did. A gas they burned is held by both over the step, `n′ = r (x_out − n / N) − k n`, from what the
  cell held before the burning, `r` the mouth's rate and `k` the burning's (what it left of the gas is `e^(−kh)` of
  it), less what the last step brought and burned none of (the cell is found `kh / (1 − e^(−kh))` times as full as a
  steady burning keeps it), and what crosses is the mouth's part (Stage 515: `k` from what the law asks of the step, not what the last
  step's correction left of it; a gas it runs out is burned at once; Stage 533, `docs/TDD_533_A_FLARE_THAT_SETTLES.md`: a law
  of the first order in the gas at its own rate, `k h` what it asks over what is held, where the step takes all there is
  too, and the cell then found holding a time constant's worth of its step's); what it adds displaces as much of the gas the cell holds, each by its share,
  and never turns a gas against its fraction nor carries it past equal (E1).
- **What follows**: an open beaker of water evaporates into the room's air at Stefan's rate (in the model's 20 °C,
  2.338 kPa of vapour; a 250 mL beaker of water loses a few tenths of a gram an hour, its water a little under the
  room's temperature); a dish's own carbon dioxide and steam leave it as it stands.
- (Stage 302) **An exhaust** (`Edge::exhaust`, `World::set_exhaust`; the knob H10 off, §13.19): a mouth may name an
  edge from its `a` to a colder cell. A gas that leaves `a` across the mouth, by the exchange or by the gas tree's
  equalising, first gives that cell the heat its enthalpy carries over that cell's temperature, along that edge, hot
  to cold (a transfer of heat alone, of the process at work, `Simulation::exhaust`), and leaves with the rest: the
  same energy out of `a` as ever, its gas as cool as the colder cell, as a counterflow would leave it. Not where that
  cell is no colder than `a`, a reservoir, or the edge is held off for the process; between steps it is set, an edge
  that does not meet `a` refused. A spirit burner's (§13): its gases cooled to what it heats.
- **E1** (§18) holds each exchange to its difference; T1 holds every other gas transfer to bulk flow.

## 7. Chemical kinetics

**Full design**

- A **reaction** has an integer stoichiometric vector, the cell phase it runs in, and a rate law.
- **Rate law:** `r = k(T) · Π a_j^{order_j} · geometry · f(A)`, `f` the affinity factor of §4.6.
  - `k(T) = A_pre · e^(−Ea/RT)` (Arrhenius). Temperature enters once.
  - Activities `a_j`: molality for solutes, partial pressure for gases, 1 for pure solids/liquids.
  - Geometry: for a reaction at a solid's surface, the surface area, derived from the solid's
    amount and particle population (shrinking-core form `n0^(1/3) n^(2/3)`).
  - The affinity factor makes every reaction reversible and stops it at equilibrium.
- **All reactions run concurrently.** There is no priority order. Competition for a reactant is
  resolved by the limiter of §4.5.
- **Stirring** speeds transport-limited rates, never equilibrium (Stage 57: by the dissipation it puts into the liquid,
  through the Sherwood number below; until then a factor, `mixing`, of 3 stirred).
- **Catalysts and inhibitors** change `k`, continuously in their concentration.
- **No yield factors.** An imperfect yield is the result of side reactions and equilibrium, each
  balanced.
- **Unknown products** of harsh conditions (charring) are balanced pseudo-species with a declared
  composition.

- **First-order law** (`data/reactions.json`, `"law": "first_order"`): the rate is proportional to
  the amount of one reactant, `r = k(T) · n_in · f(A)`. Over one step `h` the extent is the exact
  solution of that decay, `(n_in / |ν_in|)(1 − e^(−k |f| h))` in the direction of `f`: any rate is
  stable, and a reaction that could finish many times over in one step simply finishes.
- **Surface law** (`"law": "surface"`): the reaction happens at the surface of one of its solids,
  `in`, a reactant (it dissolves) or a product (it grows). Two steps in series, each a rate per
  square metre of the solid's surface, in moles of the reaction (Stage 23):
  - **at the surface**, `s = k(T) · m_driver^q · f(A)`, with `k` in mol/m²/s and `q` the driver's
    order (`"driver_order"`, 1 unless the data says otherwise: ½ for copper oxide in sulfuric
    acid);
  - **by transport** through the liquid, to the surface or away from it,
    `t = (Sh · D / d) · |C − C_eq| / ν`: `D` the carried species' diffusion coefficient, `d` the
    particles' diameter, `C` its concentration (mol per m³ of the solvent), `ν` its coefficient
    in the reaction, `Sh` the Sherwood number (Stage 57): Sano, Yamaguchi and Adachi's (1974), measured for suspended
    particles of 60–1100 µm in stirred vessels, `Sh = 2 + 0.4 (ε d⁴ / ν³)^(1/4) Sc^(1/3)`, ε the power the cell's
    stirring dissipates for each kg of its liquid (`CellMeta::stirring`, the lab's, Stage 49), ν the liquid's
    kinematic viscosity (water's table over the liquid's own density), `Sc = ν / D`: 2 in still liquid, 43 for a
    half-millimetre crystal in a beaker stirred at 0.1 W/kg. `C_eq` is the concentration at which the reaction would be at equilibrium with all else
    held: what the surface is at when transport alone limits. It is found from the affinity
    itself (Newton's steps in `ln n`, from the affinity's slope, until a step would move the gap
    by under 1%: one or two near equilibrium), so activity coefficients count as they do
    everywhere (§10). An absent species is read from one quantum's worth; where another species
    is absent and the affinity infinite, `C_eq` is 0 for what the direction uses up, and
    transport puts no limit on what it makes.
  - The carried species is the driver, if any (the acid an oxide's dissolving uses up), else the
    reaction's dissolved species (a crystal's salt).
  - **A crystal dissolving** (Stage 57; `"dissolution": "transport"`, the copper sulfates): its surface step is a
    thousand times its growth's (it gives up its ions; only growing builds a lattice), so transport sets the pace, as
    in a real crystal (Mullin: dissolution is generally diffusion controlled); the surface's factor still brings it
    to nothing at equilibrium. Stirred, 3 g of the pentahydrate in 10 g of water is all but gone in five minutes.
  - `1/r = 1/s + 1/t`, times the area. The slower step limits: a reaction controlled at its
    surface (copper oxide in the acid) is hardly sped by stirring; one held back by transport (a
    crystal of a millimetre growing) is, as far as transport is its limit. Both are read at the
    step's start.
  - **Diffusion**: a dissolved species' `D` is its particles' moving together,
    `Σν_i / Σ(ν_i / D_i)` over them: for a cation and an anion, Nernst–Hartley's
    `(|z+| + |z−|) D+ D− / (|z+| D+ + |z−| D−)`. Each ion's is measured at 25 °C and scaled as
    `T / η(T)` with water's viscosity (Stokes–Einstein; `data/solutions.json`). A species with no
    ions, or with an ion that has no coefficient, puts no limit on transport.
  - The **area** is that of the solid's particles as equal spheres:
    `(36π)^(1/3) N^(1/3) (n v)^(2/3)`, from its amount `n`, molar volume `v` and particle count `N`
    (§9); of a solid of several sizes (§9, Sizes), each size its own, at its own transport.
  - The **driver**, if any, is a dissolved reactant whose molality the surface step goes with
    (the acid, for an oxide dissolving in it). It is its concentration, not its activity: the
    rate counts what reaches the surface (Stage 19; with ideal solutions the two were the same).
    (Stage 111) Or a gas: its partial pressure over the standard's (oxygen, for a metal burning in air), its
    transport the gas's diffusion to the grains through the gas round them (`Sh = 2`), from its concentration in the
    cell's gas to nought at a surface that takes it as it comes. Magnesium burns so (Ea 148 kJ/mol, calibrated to Wu et
    al.'s bulk magnesium at 500 C); so does its nitride, and nitrogen takes it a thousand times more slowly than oxygen
    (a calibration: no rate measured), so the nitride forms only where the oxygen has run out.
  - (Stage 382, `docs/TDD_382_IODINE.md` §2) **A solid and its own gas**: with no driver and nothing dissolved, one gas
    among its terms (a solid subliming, its vapour depositing), that gas carried through the cell's gas round the
    grains by diffusion (`Sh = 2`: Maxwell's law, a sphere's `2π d D (c_eq − c)`), from its concentration in the cell's
    gas `c` to the equilibrium's at the surface, `c_eq = c e^(A / ν R T)` (the table's vapour pressure over the
    solid), per its coefficient; the way it goes the affinity's. The surface step, Hertz and Knudsen's flux
    `P_sat / √(2π M R T)` (a sticking coefficient of one), is thousands of times faster, so the air sets the pace:
    a sealed flask of crystals fills with vapour in tens of seconds, an open beaker of a few crystals stays pale as its
    mouth lets the vapour out faster than they give it. With no grains the gas deposits on nothing. (Stage 532) **A
    solid in its own melt is wet with it**: while the cell holds any of the liquid that evaporates to the same gas, the
    solid gives and takes none. The liquid's evaporation, an equilibrium, is the surface the gas meets. Ice in an ice
    bath melts and freezes; ice colder than its melting point, dry, gives its vapour to the air.
  - **Mixing** is the cell's stirring: 1 at rest. It multiplies the Sherwood number, and so the
    transport step, and nothing else (Stage 23; until then it multiplied every surface rate).
  - With this area the cube root of the amount moves linearly in time, so the step is exact: a
    solid that would dissolve many times over in a step is simply gone.
  - **Bubbles stir** (Stage 92): the gas a cell's rated reactions made last step rises through its liquid, and its
    buoyancy's power per kg of the liquid, g u (u the gas's volume flux at the room's pressure over the vessel's
    cross-section: a bubble column's), adds to a stirrer's dissipation in the Sherwood number. Magnesium in still acid
    stirs itself (Roald's unrotated bar within a third). (Stage 202, `docs/TDD_202_BUBBLES_SAVED.md`) What the bubbles stir a cell by on the
    next step is state, as a remainder is: a save holds it (`remainders.bubbling`, where any cell bubbles), and a
    loaded lab's first step stirs its surfaces as the lab it was saved from would have.
  - **A solid a surface reaction makes** (Stage 92: copper put out on zinc) comes as grains no larger than its own
    `grain_um`, as a precipitate does: a spongy deposit, not one lump.
- **Solution law** (`"law": "solution"`, Stage 87): a reaction among dissolved species, in moles of the reaction per
  kg of the cell's solvent per second,
  `r = k(T) · Π m_j^{n_j} · (Π γ_j^{n_j} / γ‡) · f(A)`, `orders` its list of species `j` with their orders `n_j`
  (one to four, each ≥ 0), `m_j` each one's molality.
  - **Activities** (Brønsted and Bjerrum's primary salt effect): each `γ_j` the activity model's (§10), and `γ‡` the
    activated complex's, a particle of their charge `z‡ = Σ n_j z_j` with the model's Debye–Hückel part alone. Oppositely
    charged reactants (crystal violet and hydroxide) slow as the ionic strength rises, like charges speed, a neutral
    one with an ion hardly moves: in dilute solution `ln(k/k₀) = 2A z_A z_B √I`, the limiting law.
  - An order may name any dissolved species: a reactant, a product, or one in none of the reaction's terms, a
    **catalyst**. A catalyst changes the rate and never the equilibrium, which is the reaction's own (`f(A)`), and no
    step moves it.
  - Over a step `h` the extent is exact in its first reactant with an order, `in`, the others and the activities held:
    order 1, `m(h) = m e^(−ν k′ h)`; order `n`, `m(h) = (m^(1−n) + (n−1) ν k′ h)^(1/(1−n))`, nought where that comes to
    nothing (an order under 1 runs out in a finite time), `k′` the rate over `m_in^{n_in}`; backwards, the rate as it is
    at the step's start. Then the limiter of §4.5 and the affinity's sign as every rated law: a reaction that could
    finish many times over in a step simply finishes, and none passes its equilibrium.
  - Per kg of solvent, so twice the solution goes the same way, molality for molality (M2).
  - While a species with an order is absent its rate is nought, and nothing is probed.
  - Inhibitors (a negative order) are not taken: such a rate grows without bound as its species runs out.
- **Gas law** (`"law": "gas"`, Stage 108): a reaction among a cell's gases, in moles of the reaction per second,
  `r = A e^(−Ea/RT) · Π C_j^{n_j} · V · f(A)`, `C_j` each ordered gas's concentration in mol/cm³ (y_j P / RT), `V` the
  cell's gas volume in cm³: Westbrook and Dryer's one-step global form (1981), what they fitted to flames' speeds and
  limits. Over a step it is exact in its first ordered reactant as the solution law is, the others held; the limiter
  and the affinity's sign as every rated law. Burning is this law: at a room's temperature ethanol's vapour and the
  air's oxygen stand for ever (`e^(−Ea/RT)` some 1e-22), in a flame they burn as fast as they meet, and a flame keeps
  itself hot by what it burns. Its heat is the species table's: the heat of combustion is the products' formation
  less the fuel's, nothing entered.
- **A rate read at both ends of its step** (Stage 175, `docs/TDD_175_RATES_MEASURED.md`). Every rated law integrates
  its own species over the step (a solid's cube root, an order's decay) and holds the rest as the step began: its
  **driver** (`Simulation::rate_driver`): a solution's and a gas's `k′` with the other orders, the activities and
  `f(A)`; the first-order law's `k f(A)`; a surface's flux through its two steps in series. A reaction that took
  what its rate asked (neither cut at its affinity's end nor by what its cell held) has its driver read again as the
  step ends, after the cell's settling, and the step is made the trapezoid's: half the driver's change, of what was
  asked, is carried in the reaction's remainder for the next step to take (a driver that turned counts as nought,
  one past threefold as threefold). The rate is then second-order in the step, by a reading the guide makes anyway
  (§3). What is carried against the reaction's direction takes from what the next step asks, to nothing at most.
  The blue salt dissolving, stirred, cooling as it goes, read 0.010 g off short steps after ten seconds at 100x; it
  reads 0.0002 g off. Copper hydroxide blackening in hot base, a ramp from a few per cent to nearly all within a
  minute, converges from 1/480 s (0.688, 0.697, 0.691 of it black at two minutes at 1/480, 1/960 and 1/1920 s);
  read as the step began alone it was still falling there (0.749, 0.727, 0.708).
- **Asked again after the heat** (Stage 178, `docs/TDD_178_HEAT_FORETOLD.md`). The rated reactions run before the
  step's heat is conducted. One that stands at its balance as the step begins (ice in a bath at its melting point)
  finds nothing to do, the heat then comes, and it took that heat a step on: what the bath held of water stood a
  step's melting behind, 0.03 g of an ice bath at steps of a second. So each rated reaction that took nothing before
  the heat (and made no nucleus), or was cut at its affinity's end having taken something, is asked once more after
  it, by its own law over the step, less what it took: one rate's worth a step, at whichever state. From its second
  step a bath stands at its balance as each step begins, and its melting is the step's own heat's.
- **A cell's reactions together** (Stage 213, `docs/TDD_213_WHAT_THE_HIDDEN_HEAT_HELD.md`). The rated reactions of a
  cell go over the step at once, not each after the last: once one of them has moved the cell, the rates of those
  after it (their drivers, their nuclei, the drivers the step's end is read against) are read from the cell as the
  step began, and what each may take (its reactants, its affinity's end, the activity model's range) from the cell
  as it now stands. Read one after another, each took its rate from a cell the reactions before it had already moved
  a whole step: salt on an ice bath, the melting read a brine a step saltier and led short steps' by half a step's
  dissolving, an error in proportion to the step (0.0095 g of its water after ten seconds at 100x, a balance's 0.01 g;
  three times the limits, 0.031 g). Together: 0.0002 g, and 0.0007 g.
- **Through a solution's own balance** (Stage 463, `docs/TDD_463_BUFFERED_TAKE.md`). A rated reaction held short of
  what its rate asked, where the step asked more of a species it consumes than the cell held, goes on through a fast
  equilibrium of the cell that makes that species from a larger store: as one reaction, `a·rated + b·fast` with the
  species gone from it (`2 K⁺ + HSO₄⁻ → K₂SO₄ + H⁺`), its affinity the rated reaction's while the equilibrium stands
  at its balance, to the combined reaction's own end, what the cell holds of its reactants, or the rest of the rate's
  asking, whichever is first; the cell's solve then takes the equilibrium to its balance again. Only a solution's own
  balances (its speciation: no gas, no solid in the fast reaction): a vapour condensing to a film goes by a surface
  (a liquid's trace, Stage 256). Before, it took the species each step and the equilibrium made it again before the
  next: potassium sulfate in alum's ethanol wash grew by the free sulfate a step, a ten-thousandth of the hydrogen
  sulfate, an amount in proportion to the steps, not to the time, and the guide held the step at its least for half a
  minute. One transform, the combined reaction's (T1 asks each down its own affinity); its parts counted as theirs in
  the tallies and the flows.
- **Burning in a flame** (Stage 124: the spirit burner, `native/game/src/lab_spirit.cpp`): a flame burns in a zone of
  its own, a rigid cell of its gases open to the room's air (100 mL: the flame and the hot gas about it). Its bottle
  drains into its wick's top at Spalding's burning rate, `ṁ = 4π r (k/c_p) ln(1 + B)` (B the fuel's mass transfer
  number, Kanury's 3.25 for ethanol; k/c_p calibrated to ethanol's measured droplet burning constant, 0.81 mm²/s), while
  it is lit: its zone above the fuel's autoignition temperature (363 °C), or a match at it. The zone's heat boils the
  fuel at the wick's top, a cell whose only gas path is into the zone: the zone takes vapour, never a liquid. The zone
  draws the room's air by diffusion (`exchange`, enough that air never limits it) and burns the vapour by the gas law;
  its temperature is the energy's own. Its plume carries heat into the room's air as the air it entrains would, at
  air's heat capacity (calibrated: its zone alone, radiating nothing, stands at ethanol's adiabatic flame temperature,
  2196 K; the table's constant heat capacities would burn a stoichiometric mixture at 2840 K). A share of the heat its
  burning released over the step before leaves as radiation, to the room (0.22, methanol's measured radiant fraction).
  What stands over it takes heat across the flame's laminar boundary layer, Sibulkin's stagnation-point law (`h =
  0.763 (βρμ)^½ Pr^−0.6 c_p`, `β = U / d`, U the buoyant speed over the gap) over a disc of the flame's diameter's
  radius. What a vessel over it gets is a result: the rest goes with the gases, as it goes from a spirit burner under a
  flask. While one is lit, a step is at most 1/60 s (§3; its zone's gases turn over in half a second). (Stage 483) Its
  zone and its wick's top are what its fuel passes through (`passing`, as the air between a pour's lip and what it
  fills): the wick's top is fed its step's fuel at once and boils it at once, its vapour 739 K at steps of 1/240 s and
  594 K at 1/60 s, a state of the step's length, not its own; the guide measures what they heat and burn, not them.
  Every step the guide grew moved them, and it held the lamp at 1/240 s; it takes a quarter of the steps.
- A reaction runs in a cell only where every species it names has thermodynamic data.

**Demo subset:** malachite decomposition `Cu2CO3(OH)2(s) → 2 CuO(s) + CO2(g) + H2O(g)`, first
order in malachite; `CuO(s) + H2SO4(aq) → CuSO4(aq) + H2O(l)` at its surface, half order in the
acid, with transport in series.
**Status:** Stage 3 implements the first-order law and the malachite decomposition, Stage 6 the
surface law, stirring and the oxide's dissolution. Stage 23: transport in series with the surface
step, the driver's order, and every rate measured (`docs/DATA_SOURCES.md`). Stage 87: the solution law, its salt
effect and catalysts. Stage 91: persulfate oxidising iodide (the iodine clock).

**Instant and inert reactions** (Stage 386, `docs/TDD_386_INSTANT_REACTIONS.md`; the knobs K1 and K6, §13.19). A rated
reaction may be given to the simulation at another law, the whole bench's, between steps:
- **Instant**: a fast equilibrium (§8), taken to its affinity's zero every step with the cell's other fast ones in
  one solve: no rate, no nucleation barrier, no transport limit. A solid made where there is none appears as one lump
  (X1 holds). P1 checks it, since it is in the fast list.
- **Inert**: left out of both lists. It never runs, however far from its equilibrium, and P1 does not check it. This
  is an isolation, for any reaction, a fast one's too (water's vaporisation inert: no boiling, no evaporation).
- **The lists changed between steps** (`Simulation::retable`, `remap_rated`): each rated reaction's state in each
  cell (its remainders of extent and of nucleation, its tally) is carried by its id. One made instant or inert leaves
  its own, and one rated again starts from none. The step's flows of the last step are dropped where the lists
  change, and nothing else moves: the lists as they were, every remainder as it was, to the bit.
- **The salt effect off** (K6, a vessel's, the cell's ideal bit `Concentrations`, §4.7): a rate in solution is read
  at its concentrations, Brønsted and Bjerrum's activity factor 1 (`solution_rate`, `solution_extent`; the lab's
  "how fast" too). Persulfate and iodide, ions of like charge, in half-molal sodium nitrate meet some ten times slower
  without it.

## 8. Phase change

**Full design**

- A phase change is a reaction between two species of the same formula. Its equilibrium follows
  from the species table: liquid and vapour are in equilibrium where `a_w · p_sat(T) = y_w · P`,
  with `p_sat` derived from `Hf`, `S°`, `Cp` of the two species.
- **Fast phase changes** (boiling, condensation on a cold surface) are equilibrium projections:
  find the extent that restores equilibrium at fixed energy and fixed totals. It is a monotone
  one-dimensional root; dry-out and total condensation are its clamped ends.
- **Slow phase changes** (evaporation from a still surface into moving air, melting of a lump,
  sublimation) are kinetic, limited by transport through a boundary layer.
- **Pressure shifts equilibria** through activity as well *(Stage 28: in a sealed cell, §6)*: a gas's
  activity is its partial pressure, so water boils above 100 °C in a flask heated sealed and below
  it in one cooled sealed; the boiling point at a pressure is a consequence, not a rule.
- **Solutes shift equilibria** through activity: boiling-point elevation and freezing-point
  depression are consequences, not rules.
- **Melting and freezing, sublimation, supercritical fluids** use the same construction with the
  corresponding species.
- **Ice** (Stage 71, `docs/TDD_71_ICE.md`): `ice`, H2O(s), from IAPWS R10-06 (melting at 101 325 Pa at
  273.152519 K, its heat of fusion 6006.8 J/mol, its cp and density there; hf and s0 at 298.15 K fitted so the model
  melts at IAPWS's point with water's own cp, its absolute entropy then IAPWS's). Melting and freezing are one
  kinetic reaction, `water_freezing`, H2O(l) → H2O(s), the surface law (§7) at ice's surface:
  - **heat, not attachment, sets its pace**: a surface reaction that carries no dissolved species (a pure liquid
    freezing, a solid melting) is limited in series by the heat its change gives out or takes in, carried between
    the surface and the liquid, `Nu k / d (T − T_eq) / |ΔH|` per m², `T − T_eq = A T / ΔH`, Nu Sano's form with the
    Prandtl number (2 at rest, raised by the stirring's dissipation, Stage 57). (Stage 490) At rest each grain
    conducts to its own share of the liquid, `Nu = 2 / (1 − a/b)`, `(b/a)³ = 1 + V_liquid / V_solid` (steady
    conduction between concentric spheres, the outer one Happel's cell, 1958, holding the grain's share of the liquid): 2 in
    plenty of liquid, large in a mush whose liquid is a film between its grains (crushed ice in a little meltwater
    holds at its melting point);
  - **supercooling**: ice's first crystal by a nucleation barrier, `nucleation · (kg of water) · e^(−B / ln² S)` a
    second (the classical form, `nucleation_barrier`), fitted to Wilson and Haymet's tubes (a median at −10.45 °C
    cooled at 4.5 K/min) and Wilson's spread; once one is there it grows, the heat of freezing warms the liquid back
    to its freezing point, and it holds there while the cold draws the heat away;
  - **a mush**: a solid with a grain (`grain_um`) grows by the surface law as crystals no larger than it (new crystals
    start in a fluid: Stage 533, what another solid gives back of it, magnesium its nitride's, thickens the grains there are); ice's
    100 µm, its dendrites' large area in a supercooled liquid (calibrated). (Stage 490) What grows fills its grains
    up to that size first; only what is over is new crystals, its count the equal spheres' with the old grains' and
    the new crystals' area together (crushed ice that frost settles on keeps its pieces);
  - **freezing-point depression** through the water's activity (Pitzer's, §10): copper sulfate's lowering within
    1.2 % of the International Critical Tables to 0.8 mol/kg, sodium chloride's within 3 % to 1 mol/kg;
  - ice floats (§6).
- **Iodine** (Stage 382, `docs/TDD_382_IODINE.md`): `iodine`, I2(s), dark crystals, and `iodine_vapour`, I2(g), violet,
  from NIST-JANAF (I-024, I-027: the crystal the reference state, the gas's ΔfH 62.421 kJ/mol, each S° and Cp at
  298.15 K). Sublimation, `iodine_sublimation`, I2(s) → I2(g), the surface law's (§7, "A solid and its own gas"): the
  crystals give their vapour as fast as it spreads from them through the air (its diffusion Takahashi's 0.08 cm²/s),
  until the gas over them holds iodine at its vapour pressure, 41 Pa at 25 °C (JANAF's ΔfG), 0.57 kPa at 60 °C, within
  3 % of the CRC's 1 and 10 mmHg at 38.7 and 73.2 °C; its heat (62 kJ/mol) from the cell; what the mouth's exchange
  carries out, the crystals make good as fast as their surface lets them (a powder keeps an open beaker's air near its
  vapour pressure, a few crystals leave it pale); a supersaturated gas deposits on the crystals there. Not yet: its
  melting (114 °C), its solubility in water and its vapour over iodine water (the TDD's Open).
  (Stage 382 first made it the equilibrium law, as every evaporation is.)
- **A substance's phases** (Stage 532, `docs/TDD_532_PHASE_SIBLINGS.md`): made as a set of tables is read
  (`native/tables/src/phases.hpp`), after all that the data lists, so nothing listed moves its place.
  - **Each liquid's solid and vapour that no row gives** (`solid_<liquid>`, `<liquid>_vapour`): from the liquid's own
    `"melts"` (celsius and kj at one atmosphere; its solid's density and cp, and the K it supercools by, where
    measured) and `"boils"` (celsius and kj; its vapour's cp and cm2_s), else estimated from its structure by Joback and
    Reid's groups, else none (nor where the estimate would have the liquid solid, or boiled away, at 25 °C: Joback's
    melting points are 59 K off on the data's liquids, root mean square). The other phase's hf and s0 are what puts the two level there with that heat, each
    phase's cp held. A solid's cp is Kopp's and its density 1.12 of its liquid's where the row has none. A row made
    says what it was made from and each value estimated, with its method.
  - **The changes of phase as a family**: where the table has two phases of one substance (one formula, one
    constitution, one form) and no reaction between them alone, it is made. A liquid and its gas: the equilibrium law. A
    liquid and its solid: ice's surface law, its first crystal's barrier set so that a liquid supercools by its own
    `supercools`, or by dodecane's share of its melting point (0.0114). A solid and its gas: iodine's surface law, the
    surface's step its vapour pressure's flux into vacuum (Hertz and Knudsen). A listed reaction stands in place of the
    family's.
  - The data's five liquids have their solids so (cyclohexane at 6.67 °C and dodecane at −9.56 °C within a bench's
    reach), and **ice gives its vapour to dry air**. Pressure moves each change as it moves every reaction (ice melts 0.0075 K
    colder an atmosphere).
  - A first crystal's rate counts the liquid's own mass where the liquid freezes pure, a solution's water where a salt
    comes out of it.
  - Not yet: a solid's own liquid (iodine's, a metal's; T-FND-6), a vapour's deposit on a cold wall but iodine's.

- **A salt by its solubility** (Stage 539, `docs/TDD_539_SALTS_ON_DEMAND.md`; `native/tables/src/salts.hpp`): a solid's row may give
  `"dissolves"` in place of its thermochemistry: `log_k`, its solubility product's at 25 °C in its own formula's ions, with its
  density, and where they are measured the heat of solution (`kj`) and its heat capacity (`cp`).
  - **Its ions and waters are read from its formula** (the fewest of the table's ions that stand in it as written, as the
    estimators read them). One that is not the table's ions is refused.
  - **Its enthalpy and entropy are what give that constant back**, exactly, on the table's own ions. With its heat measured,
    its entropy follows; with none, its entropy is Glasser and Jenkins's by its volume and its enthalpy follows. A cp not
    given is Kopp's. Each value estimated says its method. A row with both a `thermo` and a `dissolves` is refused.
  - **Its precipitation is made with it**, by the equilibrium law, where no listed reaction is that one: its ions and waters
    to the solid. It stands after the changes of phase.
  - A salt's solubility estimated from its ions alone is four powers of ten off (Stage 519), so no pair without a measured
    constant has a solid so (T-GEN-4).

- **The equilibrium law** (`data/reactions.json`, `"law": "equilibrium"`): each step, in each
  cell, the reaction is taken to the last quantum before its affinity would change sign, or to the
  end of what the cell holds. The search is a secant step from the two ends with a bisection
  every third, on the affinity along the reaction's own extent at fixed enthalpy; (Stage 80) where the affinity at
  no extent and at one quantum are known, the quantum before the line through them crosses zero and the next are
  asked first, and the search goes on from them (an equilibrium shifted by a few quanta, the usual step's, in two).
- Several fast equilibria that share a species in one cell are taken in turn, up to sixteen rounds. Each is
  probed again only once the cell has changed since it was last probed (Stage 44): one that cannot move, or
  that moved last, rests until another moves, so a cell where one equilibrium moves settles in one round.
- **Together** (Stage 63, `docs/TDD_63_IONS.md`). Equilibria that trade a species close on their joint balance
  slowly in turn (the bisulfate, copper's hydrolysis and water's ionisation trading hydrogen ions). After each
  round they are solved together: a quasi-Newton step on their extents from the affinities themselves
  (Pitzer's and all), the slope the ideal solution's, `A_r' = −RT Σ_i ν_ri ν_si / n_i`. It is damped so that no
  dissolved amount falls below a tenth of what it held, and a solid may be used up (its reaction then leaves
  the system), as may a dissolved species down to a few quanta, at the limit of its rounding. A reaction found
  dependent on the others leaves too (the hydroxide's dissolving in acid is its precipitation and water's
  ionisation together). (Stage 132) Which is dependent is told on the slopes scaled by their diagonal, so a trace's
  slope, its amount's inverse, does not make a plentiful species' reaction look like the others' combination; and one
  that left as a combination comes back once one of those it combined leaves (copper hydroxide's dissolving as its
  ammine, once free copper ion is a trace). The joint extents are rounded and applied, each only while it runs down its own
  affinity (T1) and (Stage 256) no further than the activity model's range, as each round's own (X3); the next round's
  own projections finish each to its quantum (P1 unchanged).
- **The activity model's range** (Stage 63). Past an ionic strength of 20 mol/kg (a 2:2 salt at 5 mol/kg, a 1:1
  at 20; Pitzer's fits hold to about 6 mol/kg of a salt) a fast equilibrium among dissolved species alone
  stands as it was: the game cannot say how such a solution's ions share themselves. A solution boiled
  nearly dry keeps the traces its ions held; what crystallizes out of it still does. (Stage 85) And no fast
  equilibrium carries a solution there: its extent is bounded where the ionic strength reaches 20 (along an
  extent the strength is K (A + B x) / (L + D x), so the bound is exact; `within_range`), and an equilibrium held
  at that edge is as far as it may go (P1 reads the same bound). Water boils off a solution down to the edge and
  no further, unless its salt crystallizes first; a funnel's first drop, a milligram drying in an empty beaker's
  air, stays a solution. (Before: its ions were left with a quantum of water, where Pitzer's sums diverge, ln
  gamma near -3.5e5, and its entropy was no function of its state: the next drop diluted it, and the world's
  entropy fell.) (Stage 130) A rated reaction is bound the same way: none takes a solution past the edge, and none
  strengthens one already past it (a dried crystal of the ammine salt dissolved into the last milligram of its wash,
  its own water of crystallisation keeping the film alive at tens of mol/kg, and lost its ammonia to the air).
- **A solution dried out** (Stage 256; the user, 2026-12-06: as a solution's last solvent leaves past the range, its
  ions come out as the most stable solids they can form, never ions without water). A solution the solve leaves at
  the range's edge (an ionic strength of 0.999 of 20 or more) is solved again with its crystallizations at their
  balance: the rated reactions that make a solid out of the solution alone (a salt's, a hydrate's, the ammine
  salt's, copper oxide's from cuprate), with every fast equilibrium that trades with no gas, its solvent as it
  stands. What can crystallize comes out, and the solve takes the solvent on toward the edge again; up to eight such
  passes a step, the last the solve's (P1). (One solve of both has its answer at the corner where the liquid
  vanishes, and its rounds crawl there without arriving.) A film of salt water in dry air leaves its salt as
  crystals and its water in the gas within a minute; a copper-ammonia liquor dried on its cake leaves the ammine
  salt, ammonium sulfate and brochantite (the basic copper sulfate: a solution's crystallization with no nucleation,
  it grows only on crystals of its own); alum's liquor, in the room's humid air, potassium sulfate and then
  potassium hydrogen sulfate, which stands for the acid salts K₃H(SO₄)₂ and Ky between them (Stage 297). A cell
  past the range already (a quantum's rounding) is taken no further by any reaction, fast or rated (X3); what no
  solid of the tables can take stays at the edge.
- **A crystal whose ion is taken as it comes** (Stage 256). A rated reaction's step ends where its affinity would
  pass zero; where the reaction makes a species the cell has none of, its affinity is boundless, and where one
  quantum already passes zero, its balance lies inside its first quantum: the fast equilibria hold that species
  under one (brochantite into ammonia: its free copper's balance some 1e-14 mol/L, the copper taken as the ammine).
  Its step is then judged on the cell as the fast equilibria leave it: the rate's step, or the largest of its eighths
  down to a two-millionth after which they leave the affinity in its direction and the cell's entropy at its energy
  risen, or nothing. (The affinity alone is no promise: alum's crystals in an alkaline liquor already saturated with
  them as aluminate read a boundless affinity, the aluminium ion at nought by its rounding, while dissolving them
  lowered the cell's entropy.) Brochantite dissolves into 1 M ammonia within seconds, and into pure water only to its
  balance.

**What follows without being written:** water under dry air evaporates until its partial
pressure is the saturation pressure, and cools doing it. A flask of boiling water sits at the
boiling point and makes vapour exactly as fast as heat arrives. Vapour in a cool cell condenses
and warms it. A condenser settles at the temperature where its coolant takes what the steam
brings.

**Demo subset:** water liquid/vapour projection in the flask, the balloon and the condenser;
condensate drips to the beaker.
**Status:** Stage 5 implements the equilibrium law and water's liquid/vapour equilibrium; solute
activity is in it from Stage 19 (Pitzer's excess, §10). Stage 71: ice, melting and freezing as a kinetic phase
change. Stage 382: iodine's sublimation, limited by its vapour's diffusion from the crystals through the air (§7's
surface law). Evaporation from a still liquid's surface, limited by transport, remains *PLANNED*.

**Components** (Stage 150, `docs/TDD_150_COMPONENTS.md`; `chem/components.hpp`). What a set of reactions conserves
is found from their stoichiometry alone, in whole numbers (`components_of`): how many of the reactions are
independent and which (one left out is a combination of those before it); the sums of species' amounts that no
extent of any of them changes (a cell's **components**: as many as the species they name less the independent
reactions); and the reactions' invariant factors (Smith's normal form). Where every factor is 1, whole extents of
the reactions reach every whole-number change of the species that keeps the components, so an equilibrium found in
real numbers rounds to whole extents with nothing left over. The table's fast reactions are held to that (`components:
the table's fast reactions`): today 91 of them over 107 species, 72 independent, 35 components. A cell at its fast
equilibria is known by its components and its energy; nothing reads them in the step yet (the redesign's T-CORE-5
and T-CORE-6, `docs/roadmap/REDESIGN.md`).

**A cell's equilibrium as one solve** (Stage 152, `docs/TDD_152_EQUILIBRIUM.md`; `chem/equilibrium.hpp`). An open
cell's fast equilibrium is one problem: the amounts and the temperature of greatest entropy that keep its enthalpy
and its components. `equilibrium_open` solves it in the components' potentials (about ten unknowns a cell: a
potential a component, each mixture's sum (Stage 532: a sum for each of the liquids it stands as, §10), each solid
that is there, the temperature), by Newton's rounds with an
ideal mixture's slope, the activities the step's own (`detail::activities`: the same mixture, the same excess). A
species of a mixture has its amount from the potentials, so a trace is a real number and costs nothing. A solid
joins where it would form and leaves where it is used up; a mixture that is not there (a gas in a cell that holds
none, a liquid in a dry one) forms where it would; the ionic strength stays within the activity model's range
(§10). It gives amounts in real numbers, not a state, and nothing in the step reads it yet. Held to: the step's
settling on cells made by hand (within three quanta of every species), and Stage 149's corpus (of its 1,429 open
cells 1,420 solved; where the solve and the settling differ, the solve's is the state of more entropy at the same
matter and energy: the settling stops short where the way between two species passes through one of a quantum).

**A cell settled by its solve** (Stage 158, `docs/TDD_158_SETTLED.md`; the redesign's T-CORE-6, its first part).
The solve's answer is made a state, and a step can take it:
- **Whole.** The cell's conserved sums are put in the basis of the species the answer holds most of: each of those
  is one sum's own, and takes what keeps the sum, exactly, once every other species is rounded to its nearest
  whole amount. A large amount is known no nearer than a part in 1e13 of it (a dozen quanta of 1e14), so what a
  sum's own species takes up is nothing to it, and no small species is made by difference from a large one
  (Stage 160: two quanta of a solid that cannot be, from a gas of 1e14, in the random worlds). Where a sum's own
  species holds several of another (a dimer its monomers) the sum's numbers are fractions: each sum is kept in
  whole numbers over a divisor, and where the others' rounding leaves a sum that does not divide, the species of
  it nearest its own amount the other way is rounded that way. So every component is kept to the quantum and the
  energy is the cell's. A cell held at the edge of the activity model's range is rounded to the range's side of
  the edge, and (Stage 162) held within it by the measure the step reads: the solve stands at the edge to a part
  in 1e13, so where the whole state's ionic strength is still past the most, the species that lowers it most goes
  a quantum further. A dissolved species needs a liquid (X2), and the last of a solvent, of activity nought, never leaves:
  where the cell would hold a dissolved species and no liquid that dissolves, the liquid keeps a quantum.
- **In two tiers.** Rounding a species moves the others' activities by a part in their mixture's amount. That is
  nothing to a species that answers by its own amount; but a mixture's main species (a liquid that is nearly all
  the liquid, a gas that is nearly all the gas) answers through its partner elsewhere, and where the mixture is
  small beside that partner (a film of water under a flask of its vapour, with a quantum of something dissolved in
  it) the balance between the two would stand thousands of quanta from where the real answer had it. So with every
  other species held at its whole amount, each mixture's main species and the sums' own are solved once more and
  made whole. What is then left of rounding is a species' own.
- **A small species for a sum's own.** Where a sum's own species is small (a film of solution's charge, kept by
  its hydrogen ions) and the others' rounding leaves it a quantum or more from the solve's amount, the species of
  its sum whose rounding was nearest the other way is rounded that way instead.
- **Taken** unless the cell stands at that state already, as near as the solve can tell: no species differing by
  more than two quanta, nor by any where two quanta are more than a millionth of it. So a cell is not moved twice,
  and one at its boiling point (its steam known to a quantum or two in ten to the thirteenth) is not moved back
  and forth. A cell past the activity model's range, which
  the solve would bring back to the range's edge against its entropy, is left to the step's own settling; so is a
  cell the solve finds no answer for (among them one so far past the range that its excess is no number).
- **In the step** (`Simulation::set_solving`; Stage 160: on as a simulation is made and as a lab opens): an open cell that
  is neither sealed nor pressed is settled by `World::settle` (§4.3) with the whole state's change, where the
  step's settling would take its fast reactions one by one. The change is told in the step's flows as whole
  extents of the cell's independent reactions (they make it exactly: the table's reactions reach every such
  change, above), a solid that appears comes as its grains, and the rigid cell's filling follows as it does a
  settling. A sealed or a pressed cell is settled as before, and so is a cell the solve has no answer for: none in
  64 rounds since its phases last changed (a solid joining or going, a liquid or a gas forming, the range's bound
  holding or letting go: Stage 403), nor in 256 in all, or sixteen rounds in a row that take under a thousandth of
  their step (a liquid alone far over its boiling point: a lit wick's).
- **One solver a simulation** (`EquilibriumSolver`): what depends only on which species a cell holds (the reactions
  that can go, their components, what turns a change into extents) is found once for each holding and kept; a
  memo of pure functions, no part of the state. The rounds' slope being an ideal mixture's, a strong solution's
  steps fall by a steady share a round: two full steps in a row that are one series are taken with what the series
  has left. A series that turns back each round (the second against the first, a share of −4 to −0.05: coefficients
  that turn faster than the slope, as an acid salt's film at the range's edge) is taken the same way, to where its
  swing turns (Stage 297). A full round that moves nothing by a tenth of a quantum is rest; so are rounds at the
  numbers' floor, under two quanta and no better than the best, two in a row whether whole or part (Stage 321).
**A cell's speciation** (Stage 161, `docs/TDD_161_READ.md`; T-CORE-6's third part). The state is whole amounts;
what reads a species of a few quanta wants a real number. `Simulation::speciation` gives a cell's species in real
numbers: the solve's answer of the cell as it stands, where the solve is the cell's (an open cell, solving on, an
answer found), else its whole amounts. A pure function of the state and the cell's standing, and no state itself.
A vessel's pH and its conductivity are read of it (`chem::ph`, `chem::conductivity` of real amounts: the same
mixture, the same sums): a condenser's film of 4 mg of water holds six quanta of hydrogen ions and six of
bicarbonate, and read of whole amounts its conductivity moved by a sixth with one of them, 0.70 to 0.90 µS/cm from
one stepping of the same distillation to another; read of its speciation it is 0.847, and 0.849 at steps a tenth as
long. Not yet read of it: an indicator's colour, an electrode, a rated reaction's drivers.

**The switch on** (Stage 160, `docs/TDD_160_SOLVED.md`; T-CORE-6's second part). A lab's open cells are settled
by their solve. What it moved in what is measured is in that document, reading by reading; P1 holds as it did, with
a floor under it (§18): an affinity under a part in 1e10 of RT is none, the solve's own nearness.

## 9. Solutions and crystallization

**Full design**

- **Dissolution and precipitation** are reactions between a solid and its solute. Solubility is
  where the affinity vanishes; it is derived, and compared with literature as an oracle.
- **Electrolytes** dissociate into ions with charge; activity coefficients come from §10.
  Acid/base equilibria and pH follow from the ions.
- **Hydrates** are distinct solid species. Which hydrate is stable follows from temperature and
  water activity.
- **Crystal population.** Each solid in a cell carries a particle count. Nucleation creates
  particles at a rate that rises steeply with supersaturation (and prefers surfaces, §11); growth
  and dissolution move mass. Mean size is derived from mass and count; the full model tracks a
  size distribution by moments. Slow cooling gives few large crystals, fast cooling many small.
- **Purity** of a solid product: inclusions and adhering mother liquor are amounts of other
  species in the same cell.

**Particles.** Each solid in a cell is in a number of particles: a powder's grains, a crop of
crystals. The count is state, saved with the rest, but not a conserved quantity:

- a solid that appears is one lump; one that is used up has none (invariant X1). A solid that comes out of a
  solution by a fast equilibrium, a precipitate, comes as grains of its own size (`grain_um`, Stage 44):
  its volume shared among spheres of that diameter;
- a solid made from a solid keeps its grains (the oxide from the malachite);
- **nucleation** adds particles where the surface law makes a solid from a supersaturated
  solution: `k_n · (kg of solvent) · (S − 1)^p` per second, `S = e^(A/RT)` the supersaturation.
  (Stage 125, `docs/TDD_125_NUCLEUS.md`) A nucleus is a count: its own mass is far under a quantum (a critical
  nucleus holds tens to thousands of formula units, a quantum some 6e11), so nuclei add particles and nothing else,
  but where the solid is absent: its first nuclei bring its first quantum, the least the world holds of it. They grow
  by the surface law, a size of their own beside the crystals there (Sizes, below; until Stage 509 the solid's whole
  amount was shared among them all). (Until Stage 125 each nucleus was a quantum of the
  solid, a crystal of about 6 µm: a burst of them asked more than a solution held, and a precipitate growing through
  a solute the equilibria refill went as many quanta a step as there were steps);
- **secondary nucleation** (Stage 66, `docs/TDD_66_SEEDS.md`): where the solid grows and the cell is stirred, the
  crystals there breed, fragments the turning chips off them growing as crystals of their own:
  `k_s · ε · (kg of the crystals) · (S − 1)^b` more a second, ε the stirring's dissipation per kg of the liquid
  (§6, Stage 49), each fragment a count as a nucleus is (Stage 125). A seed in a still solution only grows; stirred, it sets a solution's
  excess out in minutes, in a shower of small crystals, and a cooled liquor's first crystal is followed by a crash.
  Calibrated (`docs/DATA_SOURCES.md`, Seeds): linear in ε and in the crystals' mass, b the measured nucleation order;
- the mean size is derived: the solid's volume shared equally among its particles, as spheres.

**Sizes** (Stage 509, `docs/TDD_509_SIZE_CLASSES.md`; T-SEP-12). A solid's grains may be of several sizes at once: up to
eight classes in a cell, each a count of equal spheres and what they hold (`CellState::grades`), the widest first. Their
counts are the solid's particles, what they hold its amount (invariant X4). A solid of one size has none: its count
alone is its state, and all it does is what it did.

- **Grown or dissolved by a surface law**, each class changes by its own grains: the surface step is each one's alike, the
  transport step each one's own (`Sh` at its own diameter: a still liquid's goes as 1/d, the stirring's part does not
  read it), `dL/dt = 2 v J(L)` by the midpoint's rate. Fines go first, and a seed keeps its size under a shower of
  crystals.
- **Changed by anything else** (a fast equilibrium: a precipitate redissolving), every grain's diameter changes by the
  same length (McCabe's law), the finest gone first; a first-order step (a hydrate drying through) takes each grain's
  share alike.
- **Nuclei and fragments** are a class of their own, of next to no mass, that grows from where it is. A solid that grows as
  a mush (one with a `grain_um`: ice, a precipitate) keeps one size, as do a cell's solids at the limit `sizes` (§4.7).
- **Moved** (tipped, poured, drained, settled between layers), each class goes by whole grains in its share: fines tipped
  on coarse grains stay fine. A solid made from a solid takes its classes.
- **At most eight**: two within a twentieth across are one; past eight, the two neighbours whose joining changes the
  area least are joined, their number and what they hold kept (twenty sizes in eight: the area to 0.3 %; an experiment's
  readings against sixty-four classes': within 0.7 of an instrument's resolution).
- The step's error guide (§3) reads a sized solid's rate at its volume over its area (Sauter's mean size).

Growth and nucleation compete for the same supersaturation, so slow cooling gives fewer, larger
crystals and fast cooling more, smaller ones, without a rule saying so. With the measured rates
(Stage 23) crystals start rarely, and keep starting for as long as the solution stays
supersaturated, while the salt reaches the few there are by diffusion: the difference is about
a tenth (Stage 509), and a crop of millimetre crystals takes about two hours to come out near room
temperature.

**The four forms of the salt.**
- CuSO₄·5H₂O, CuSO₄·3H₂O, CuSO₄·H₂O and CuSO₄ each crystallise from the solution, and dissolve
  into it, by the surface law with nucleation.
- Each hydrate loses water to the next in a first-order step that gives off steam:
  5 → 3 → 1 → 0.
- Which form is stable follows from the temperature and the water's activity, and nothing else
  says so:
  - Under its saturated solution the pentahydrate gives way to the trihydrate at 93.2 °C. This is
    derived, and measured at 95.9 °C.
  - Boiled down, a solution starts crystals near 10 g of water. A trihydrate that forms above the
    transition dissolves again as the solution cools, and the pentahydrate grows.
  - Boiled dry and heated on, the hydrates turn white as their water leaves.
- Water on the white salt dissolves it and grows the blue pentahydrate.

**Ions as species** (Stage 63; `docs/TDD_63_IONS.md`). Dissolved matter is its ions, each a species of its own
and its own particle: H⁺, OH⁻, Cu²⁺, SO₄²⁻, HSO₄⁻, Na⁺, Ni²⁺, CuOH⁺.
- **The formula units are retired** (sulfuric acid, copper sulfate, sodium hydroxide, sodium sulfate, nickel
  sulfate): kept in the table, which grows only at its end, so an old save still loads. A bench's, a save's or
  a builder's amount of one is taken as its ions. A tutorial's or a goal's reading of one is as many of it as
  the item's dissolved matter could make, element by element, so copper sulfate reads the copper dissolved,
  in any of its ions. Their data are the ions' split exactly, H⁺ at nought by the convention: every solution
  keeps its energy, entropy, volume and solubility.
- **Electroneutrality** (invariant N1): no step changes a cell's charge. A transfer moves ions only as neutral
  matter, the fewest quanta left behind where the ions asked for would carry a charge (`neutral_part`). Only
  what is dissolved is charged, and a world is built neutral.
- **A column's diffusion** between layers is Nernst and Planck's at no current: each ion by its own
  coefficient and the field that carries no charge, so a fast ion drags its slow counter-ion and a salt crosses
  at Nernst and Hartley's coefficient. An ion with a share of the layer's conductance under a thousandth (a
  trace: H⁺ and OH⁻ in a salt) is held to its own bound. What its whole quanta leave charged is carried by the
  ion of the other sign both layers hold the most of, as much as its charge divides, and the quantum or two left by
  the next (Stage 351: an odd charge once went whole to a trace, hydrogen sulfate, past its own gradient: T2).
- **Transport to a grain** carries an ion with the reaction's other ions on its side, at Nernst and Hartley's
  coefficient (Σν / Σ(ν/D)).
- **A reaction as a student writes it** (`"written"`): in formula units, CuO(s) + H₂SO₄(aq) → CuSO₄(aq) + H₂O(l),
  where the reaction itself is in ions, CuO(s) + 2 H⁺(aq) → Cu²⁺(aq) + H₂O(l). The calculator and the planner
  use it; the generator refuses one that is not a whole multiple of the reaction once its units are their ions.
- On the screen an ion is written as chemists write it (Cu2+, SO4 2-, H+), and a dissolved trace that reads
  nothing at the readout's resolution (water's own ions) is not listed.

**Acids and bases** (Stage 43; `docs/TDD_43_ACIDITY.md`; in ions from Stage 63). A strong base (NaOH: Na⁺ and
OH⁻) and sulfuric acid, whose second hydrogen is held in part as bisulfate (HSO₄⁻ ⇌ H⁺ + SO₄²⁻, a fast equilibrium
at PHREEQC's measured constant: 0.1 mol/kg of the acid holds 0.073 mol/kg of bisulfate and reads pH 1.02).
- **The neutralisation** is water's own ionisation reversed, a fast equilibrium (§8): H⁺(aq) + OH⁻(aq) → H₂O(l),
  K = 1/Kw. An acid and a base never stand together in a solution: the one there is less of is used up, to the
  little water's own ionisation leaves of it. Its heat follows from the tables, −55.84 kJ a water, with the
  bisulfate's share where the acid's second hydrogen comes from it, so the solution warms. Pure water holds its
  1e-7 mol/kg of each ion; sodium sulfate is the bisulfate's base and reads a little over 7.
- **The pH** is −log₁₀ a(H⁺), read from the ions: the difference of the hydrogen ions over the hydroxide ions is
  what water's ionisation leaves unchanged, and water's own ions solve (m_H + x)(m_OH + x)·γ_H·γ_OH = Kw·a(H₂O)
  from it, below a quantum of either too.
  - Kw comes from water's ionisation at 25 °C (NBS), its heat capacity held constant, and is within 0.06 of
    IAPWS from 0 to 100 °C. Each γ is Pitzer's single-ion coefficient (§10).
  - A vessel with a liquid shows it (the readout, the debug panel), and a monitor or a goal can read it
    (`ph`, §13.3).
- **Copper's hydrolysis**, Cu²⁺ + H₂O ⇌ CuOH⁺ + H⁺ at MINTEQ's constant, a fast equilibrium: a copper sulfate solution
  is acid, 0.5 mol/kg reads pH 4.8 (measured about 4: the dimer Cu₂(OH)₂²⁺ is left out, §20).
**Precipitation and gas** (Stage 44; `docs/TDD_44_PRECIPITATION.md`).
- **A precipitate.** Copper hydroxide, Cu(OH)₂(s), comes out of a copper sulfate solution with a base by a
  fast equilibrium: CuSO₄(aq) + 2 NaOH(aq) → Cu(OH)₂(s) + Na₂SO₄(aq). Its solubility follows from the tables:
  log \*Ks 8.55 (evaluated 8.64 to 8.67), Ksp 4e-20; with base to spare, no copper stays dissolved. It comes
  as grains of 0.3 µm, pale blue.
- **Back into an acid.** Cu(OH)₂(s) + 2 H⁺(aq) → Cu²⁺(aq) + 2 H₂O(l), a fast equilibrium too: an acid takes
  a base first, then dissolves the hydroxide. A copper sulfate solution heated near its boiling point gives up a
  little of it, which turns to oxide (Stage 63: hot copper sulfate hydrolyses).
- **Black with heat.** The hydroxide is less stable than copper oxide and water (−5.5 kJ/mol), and turns into
  it slowly, first order: Cu(OH)₂(s) → CuO(s) + H₂O(g), Fukuda's measured rate (Ea 127 kJ/mol). Two years at
  25 °C, half an hour under boiling water, seconds dry above 150 °C. The oxide keeps its grains.
- **A gas from a solid.** Malachite dissolves in sulfuric acid at its surface (Nicol's rate: order 0.65 in the
  acid, Ea 53.6 kJ/mol; Stage 63: refitted at his conditions in the free hydrogen ions, order 0.6822 and
  55.4 kJ/mol; Stage 129; Stage 321, with the mixing terms, 0.6792 and 55.4), its carbonate leaving as carbon dioxide: Cu₂CO₃(OH)₂(s) + 4 H⁺(aq) → 2 Cu²⁺(aq) + CO₂(g) +
  3 H₂O(l), written Cu₂CO₃(OH)₂(s) + 2 H₂SO₄(aq) → 2 CuSO₄(aq) + CO₂(g) + 3 H₂O(l).
- The pH is read only within the activity model's range: past 6 mol/kg left over of an acid or a base (one
  boiled nearly dry), a solution has none.

**Weak acids, bases, indicators and salts** (Stage 64; `docs/TDD_64_WEAK_ACIDS.md`; `docs/CURRICULUM.md`, step D).
- **The species**: chloride, potassium, ammonium and ammonia, acetate and acetic acid, carbonate, hydrogen carbonate
  and dissolved CO₂, the phosphates and phosphoric acid, phthalate (KHP's), ammonia gas; the indicators
  phenolphthalein, bromothymol blue and methyl red; the salts NaCl, KCl, NH₄Cl, NaHCO₃, Na₂CO₃ and its decahydrate,
  anhydrous sodium acetate and KHP; retired units for the acids, bases and salts a bench or a calculation names.
- **A dissolved species states its masters** (`basis`: HCO₃⁻ is CO₃²⁻ and H⁺, NH₃ is NH₄⁺ less H⁺), whole waters
  making up the rest; a retired unit is read back by them (acetate's carbon is not carbonate's).
- **Each weak acid and base is a fast equilibrium** at its measured constant, written with whichever of H⁺ and OH⁻ is
  plentiful near its pKa: acetic acid 4.76, ammonium 9.25, carbonic acid 6.35 and 10.33, phosphoric acid 2.15, 7.20
  and 12.34, phthalic acid 2.95 and 5.41. Buffers follow (0.025 mol/kg of each phosphate reads 6.863 against IUPAC's
  6.865; carbonate 9.987 against 10.012; 0.05 mol/kg KHP 3.987 against 4.005), and the salts' pH (sodium acetate
  basic, ammonium chloride acid).
- **Gases dissolve by Henry's law**: CO₂ and NH₃ between a solution and the gas over it, a fast equilibrium; a layer
  with no gas makes a bubble only when what is dissolved exceeds what 1 atm of it holds.
- **The indicators** are weak acids whose forms absorb as measured (their spectra read from published plots):
  phenolphthalein colourless to pH 8, pink above 9.5; bromothymol blue yellow, green near 7, blue; methyl red red to
  yellow about 5. Each is a trace beside what it reads, and in pure water a trace of it is itself the acid.
- **A salt dissolves at transport's pace and saturates its solution at its measured solubility** (NaCl 6.16 mol/kg,
  KCl 4.77, NaHCO₃ 1.22, the decahydrate 2.79, KHP 0.558 at 25 C).
- **H⁺'s heat capacity** is on the ions' footing (−216.35 J/K mol, the shift every ion's has from NBS's): water's
  ionisation then has its measured −223.8, and each acid's constant moves with temperature by its own.
- **A bench opens at its fast equilibria** at the temperatures it states (a bench's acid formerly cooled 2.6 K on its
  first step, as its bisulfate formed).


**Metals, their salts and precipitates** (Stage 76; `docs/TDD_76_METALS.md`; `docs/CURRICULUM.md`, step E's first part).
- **The elements** calcium, magnesium, barium, silver, iron, zinc, aluminium and cobalt; **their ions** Ca²⁺, Mg²⁺,
  Ba²⁺, Ag⁺, Fe²⁺, Fe³⁺, Zn²⁺, Al³⁺, Co²⁺, and nitrate; NBS's ΔfH° and S°, OBIGT's Cp° and V° on the ions' footing.
- **Hydrolysis**: Fe³⁺ and Al³⁺ each give up a hydrogen ion to the water (FeOH²⁺, AlOH²⁺, NIST 46.3's constants), a fast
  equilibrium: 0.1 mol/kg iron(III) chloride reads pH 2.2, aluminium chloride 3.4.
- **Precipitates**, each a fast equilibrium at MINTEQ v4's solubility product, its solid as fine grains: silver
  chloride and silver oxide, barium sulfate and carbonate, calcium carbonate (calcite), gypsum, the hydroxides of
  calcium, magnesium, iron(II), iron(III) (ferrihydrite), zinc (ε), aluminium (amorphous) and cobalt (pink). Each
  solid's S° is the one that gives its measured solubility product on NBS's enthalpy. A hydroxide comes out of a base
  and an acid dissolves it; a carbonate dissolves into an acid as hydrogen carbonate and carbon dioxide.
- Saturated calcium hydroxide reads NIST SRM 2193b's certified pH within 0.05 from 5 to 35 °C, and is less soluble as
  it warms.
- **Colours**: cobalt(II) pink (Ballhausen and Jørgensen's spectrum), iron(III) yellow by FeOH²⁺'s charge-transfer
  band's tail (Byrne and Kester's, King's); the white precipitates a white powder's, iron(III) hydroxide's rust brown,
  cobalt hydroxide's pink and silver oxide's dark brown calibrated to how each looks.
- The activity model's pairs: Pitzer and Mayorga 1973's chlorides and nitrates, Harvie, Møller and Weare's calcium
  and magnesium with sulfate, hydroxide and hydrogen carbonate.

**Complexes and their colours** (Stage 81; `docs/TDD_81_COMPLEXES.md`; `docs/CURRICULUM.md`, step E's second part:
experiments 12, 42, 43, 51, 52, 54). A complex is a dissolved species made of a metal ion and its ligands, formed and
broken as a fast equilibrium with them (its basis: what it is made of, as FeOH²⁺'s is).
- **Its constant** is its measured one at zero ionic strength: its ΔfH° NBS's (Wagman et al. 1982) or its parts' plus
  its measured reaction enthalpy, and its S° the one that gives the measured log K. Its Cp° and V° are its parts'
  (the reaction's ΔCp and ΔV taken as nought where none is measured: its log K moves with temperature by its enthalpy
  alone, van 't Hoff's). Its activity is Debye and Hückel's within Pitzer's (no pair of its own).
- **Copper and ammonia**: Cu(NH₃)ₙ²⁺, n = 1 to 4, by NBS's free energies; deep blue (Bjerrum 1932's tetrammine).
  **Silver and ammonia**: AgNH₃⁺, Ag(NH₃)₂⁺ (MINTEQ v4): silver chloride dissolves in ammonia.
- **Hydroxo complexes**: Zn(OH)₃⁻, Zn(OH)₄²⁻, Al(OH)₄⁻ (MINTEQ v4): zinc and aluminium hydroxides redissolve in excess
  base.
- **Thiocyanate** SCN⁻ (NBS) and iron(III)'s FeSCN²⁺, Fe(SCN)₂⁺: blood red (their constants calibrated in the model's
  activities to Below, Connick and Coppel 1958's and Lister and Rivington's measured quotients; Ozutsumi et al.
  1992's spectra, Betts and Dainton's 5000 at 460 nm).
- **Cobalt and chloride**: CoCl₄²⁻: in strong hydrochloric acid cobalt turns from pink to blue, and bluer as it warms
  (its constant calibrated to Bjerrum, Halonin and Skibsted 1975's α₄ at 8.23 M HCl; their spectrum).
- **Chromium(VI)**: CrO₄²⁻ yellow (Haupt 1952, NBS), HCrO₄⁻ and Cr₂O₇²⁻ orange as acid turns chromate to dichromate
  (MINTEQ v4, NBS SP 260-54); dichromate's visible band calibrated to its look (no open source measures it).
- **EDTA** (Y⁴⁻ and its acids) and its complexes with calcium, magnesium, copper, zinc and iron (MINTEQ v4, NIST 46),
  and Eriochrome Black T (Lindstrom 1959's constants and spectra), the indicator a titration of water's hardness
  turns from wine red to blue.
- **Each series step by step, each solid straight into its complex**: amounts are quanta of 10⁻¹² mol, and a free ion
  under a precipitate or a complex is far under one, so a complex formed from the free ion alone never takes the
  solid: copper hydroxide dissolves into the tetrammine, silver chloride and oxide into the diammine, zinc's and
  aluminium's hydroxides into their hydroxo complexes directly.

**Redox in solution** (Stage 91; `docs/TDD_91_REDOX.md`; `docs/CURRICULUM.md`, step F's second part: experiments 38
and 47). An electron transfer is a reaction like any other, balanced in its atoms and its charge, written without
electrons; its equilibrium is its species' Gibbs energies, as the standard potentials are.
- **Fast**, a fast equilibrium (§8): iodine with iodide, I₂ + I⁻ ⇌ I₃⁻ (Palmer, Ramette and Mesmer 1984's 698);
  iodine with thiosulfate, I₂ + 2 S₂O₃²⁻ → 2 I⁻ + S₄O₆²⁻ (at 10⁹ /M/s, Scheper and Margerum); permanganate with
  iron(II) in acid, MnO₄⁻ + 5 Fe²⁺ + 8 H⁺ → Mn²⁺ + 5 Fe³⁺ + 4 H₂O (log K 62.8, as E° 1.51 and 0.771 V give). Each lies so
  far to one side that what it takes runs out: a titration's end point.
- **Slow**, the solution law (§7): persulfate oxidising iodide, S₂O₈²⁻ + 2 I⁻ → 2 SO₄²⁻ + I₂, first order in each, its k
  Jette and King 1929's at their ionic strength, faster with salt (two ions of like charge), Ea 51.4 kJ/mol. With
  thiosulfate present its iodine is taken back at once: none shows until the thiosulfate is spent, the iodine clock,
  its time t = [S₂O₃²⁻]₀ / 2k[S₂O₈²⁻][I⁻].
- **Colours**: permanganate's purple (McBeath et al. 2020's measured spectrum, 3270 at 525 nm), triiodide's and
  iodine's yellow-brown (Pursell and Pursell 2016's). Manganese(II), iron(II), thiosulfate, tetrathionate and persulfate
  are colourless here. Starch's blue with iodine is not modelled: no constant or absorptivity for it is measured.
- Only the reactions named react: permanganate does not oxidise iodide here, nor iron(III) iodide, nor persulfate
  thiosulfate or water; nothing decomposes permanganate or thiosulfate.

**Metals and displacement** (Stage 92; `docs/TDD_92_METALS.md`; `docs/CURRICULUM.md`, step F's third part: experiments
46, 11 and 28). Copper, zinc, magnesium, iron and silver as solids (NBS's rows), hydrogen as a gas.
- **Displacement**: a metal in the solution of a less reactive one's ions dissolves as its own ions and puts the other
  out (ten pairs among Mg > Zn > Fe > Cu > Ag), by the surface law, transport-controlled as measured (Sareyed-Dim's
  cementation at the Levich rate): the rate is the ions' arrival, faster stirred. The reverse never runs (its affinity).
- **Metals in acid**: magnesium transport-controlled (Roald 1950), zinc and iron at their measured corrosion rates in
  1 M HCl (Abdallah et al., Diki et al.), copper and silver not at all.
- **Copper hydroxide to oxide in base**: Cu(OH)₃⁻ and Cu(OH)₄²⁻ (MINTEQ v4), and black copper oxide growing from
  Cu(OH)₄²⁻ (Cudennec and Lecerf's route) at a rate calibrated to a class's copper cycle: minutes hot in excess base,
  months in water.
- **Their look** (§12): each metal's diffuse colour is its normal-incidence reflectance by Fresnel from its measured
  n + k, a deposit's fine grains darker (design); their long-wave emissivity polished metal's. No gloss: a solid is drawn
  diffuse (true metal reflection at a solid's surface is open).

**Alum and the copper-ammonia salt** (Stage 130; `docs/TDD_130_ALUM_AMMINE.md`; `docs/CURRICULUM.md`, experiment 51).
- **Aluminium in base**: 2 Al + 2 OH⁻ + 6 H₂O → 2 Al(OH)₄⁻ + 3 H₂, the surface law first order in hydroxide at
  Porciúncula et al.'s rate and activation energy for foil (37.3 kJ/mol); the acid then brings aluminium hydroxide down
  and takes it up again (Stages 76 and 81's equilibria, and acid on aluminate directly, Al(OH)₄⁻ + H⁺ → Al(OH)₃ + H₂O:
  the same balance, its own path; taken through the hydroxide and water's ionisation alone, a pour of acid into hot
  aluminate left the fast equilibria thousands of rounds from it, each moved by traces).
- **Potassium alum**, KAl(SO₄)₂·12H₂O (NBS's thermodynamics), crystallising by the surface law at Temmel et al.'s
  growth; its solubility Seidell's from 0 to 90 C through an Al³⁺–SO₄²⁻ Pitzer pair calibrated on it.
- **Tetraamminecopper(II) sulfate**, [Cu(NH₃)₄]SO₄·H₂O: its entropy calibrated to its one measured solubility (Brauer);
  ethanol brings it out by Born's term (§10, Salts in mixed solvents), the model's prediction.
- **A dry crystal stays one** (the surface law): a solid gives its species up into a solution only where a liquid that
  dissolves is there to hold them; a dry hydrate or ammine does not dissolve into the water of its own crystals (what
  a dry solid loses, its water or ammonia, is a reaction of its own: alum's since Stage 138, none for the ammine).
- **Alum's water** (Stage 138; `docs/TDD_138_ALUM_AMMINE_ANALYSES.md`): heated, KAl(SO₄)₂·12H₂O gives nine waters up as
  steam and is the 3-hydrate (NBS's), which past some 250 C gives the last three and is burnt alum, KAl(SO₄)₂; each step
  first order in its solid as the copper sulfate hydrates' are, at Dai et al.'s activation energies, the first's
  prefactor calibrated to Sun et al.'s thermogravimetry (nine waters lost by 200 C at 10 C/min). Not modelled: its
  melting in its own water (85.84 C), burnt alum's sulfur trioxide (from some 600 C), water taken back.

**Cells and circuits** (Stage 110; `docs/TDD_110_CELLS.md`; `docs/CURRICULUM.md`, step H: C6, T9, experiment 48;
Stages 139 and 140 add electrolysis and a battery). A current is matter changing at two metals and ions moving
between them, all at once: the third primitive, `conduct` (§4.3). Nothing carries a cell's charge but a circuit, and
no cell is ever charged.
- **Half-reactions** (`data/electrodes.json`, embedded by `chem_datagen` through a constructor that refuses one
  unbalanced in its elements, or whose charge is not its electrons': ctest `datagen_refuses_half_*`): a couple written
  as its reduction with `n` electrons, Zn²⁺ + 2 e⁻ → Zn(s), Cu²⁺ + 2 e⁻ → Cu(s); the solid on the metal's side, the rest
  in the liquid it touches. No electron is a species: a half-reaction's electrons are the charge it sends through the
  metal. (Stage 139) A couple on an inert electrode has no solid, its metal's side empty: hydrogen from its ion and from
  water (2 H⁺ + 2 e⁻ → H₂, 2 H₂O + 2 e⁻ → H₂ + 2 OH⁻), oxygen likewise, iodine's (I₃⁻ + 2 e⁻ → 3 I⁻) on graphite. A
  gas a couple makes goes into the layer it touches and rises from it as any gas there (§6).
- **Its equilibrium potential** is its affinity's: `E_eq = A / nF`, A the affinity of the half-reaction's species as a
  reduction, its electrons on the hydrogen scale (an electron is half a hydrogen molecule less a hydrogen ion, each at
  its standard state and the cell's temperature: −T·65.3 J/mol at 25 C, hydrogen's entropy), from the tables'
  Gibbs energies and the cells' activities (the solid's in the electrode's cell, the rest in the liquid's, each at its
  own temperature), on the hydrogen scale as the tables are (ΔfG(H⁺) = 0). A cell's voltage at no current is the
  difference of its two halves', a Daniell cell's 1.10 V at unit activities, and Nernst's law, 29.6 mV for a tenfold
  change of a 2-electron couple's activity at 25 C, is the activity term of A (gated: Buckbee, Surdzial and Metz
  1969's measured cell, §DATA_SOURCES). (Stage 139) A gas a couple makes or takes is taken as a bubble of it alone at
  the layer's pressure: where an electrode makes a gas it forms as bubbles on it.
- **An electrode** is a metal rod standing in a vessel (§13): a cell of its own holding its metal (so it can be
  weighed), touching each liquid layer its immersed part passes through by a **contact** edge (no phase passes it:
  nothing but a circuit's legs runs along it). Its area in a layer is its perimeter over the height it is immersed in
  that layer, or the vessel's own liquid where it holds one. **Two electrodes in one vessel split it** (Stage 139: Stage
  112's sides, `split_vessel(top, ½, held)`): each its own side, held apart while both stand in it; taking one out lets
  the sides join once alike. Each rod's side is its order among what stands in the vessel, the first on the left (as
  the screen stands them, §13); a divider's hold is the divider's (a porous pot, Stage 112), the rods take its sides.
- **The interface law**: the current density at an electrode's surface in a layer is Butler and Volmer's, each way
  capped by what it uses reaching the surface (Stage 139: both ways),
  `i = i₀ (e^{α_a f η} − e^{−α_c f η}) / (1 + i₀ e^{α_a f η} / i_La + i₀ e^{−α_c f η} / i_Lc)`, `f = F / RT`, the
  overpotential `η = (V_metal − φ_liquid) − E_eq`, each couple its own α_c and α_a (copper's 0.5 and 1.5: Cu²⁺ + e⁻ → Cu⁺
  slow). Each way's limit by what it uses: an ion by its transport (below), a solid or the solvent none, **a gas nought**:
  no gas is dissolved (§20), so a couple runs only the way that makes its gas. A way blocked leaves nothing past
  equilibrium on its side: the open way's exponential less one, nought beyond (never against η: J2). `i₀` the
  **sum of the couple's paths** (Stage 139), each measured in its own solution: its exchange current density at its
  source's molality, scaled by the ion's molality to its reaction order (`1 − α_c`: the source's eq. (12), in
  concentrations) and by another species it goes with to its own (copper's in acid, first order in H⁺: §20). `i_L` the
  limiting current of the reacting ion reaching a vertical surface by natural convection, `i_L = n F D c Sh / h`, Sh
  Wilke, Eisenberg and Tobias's correlation over the immersed height h, the density difference the solution's over its
  water's (a stirred vessel's by its dissipation, as a grain's, §7, is Open). Several half-reactions on one surface (Stage
  139: hydrogen beside copper) each run at the same η-less potential, the current their sum.
- **The circuit** (`chem/circuit.hpp`): the metals' nodes (rods and terminals joined by leads), each liquid cell the
  circuit passes through, and an inner node at each interface; its branches the interfaces, each liquid **segment**
  between two neighbouring liquid cells (a side edge, a column edge, a tube's run or a tube's mouth), each rod's access
  to its layer, the leads, a meter, and (Stages 139, 140) a supply, a resistor and an LED. **A supply** (Stage 139) holds
  its set voltage through its output's resistance while its current is under its limit, and holds that current past
  it (a bench supply's constant voltage and constant current), the two joined smoothly:
  `i = −I_set tanh((V_set − ΔV) / (R_out I_set))` out of its positive. **A diode** (Stage 140, an LED) is Shockley's
  junction behind its series resistance, `I = I_s (e^{V_j / (n kT/q)} − 1)`, the two joined at an inner node the solve
  makes for it (as an interface's surface), its junction at the room's temperature; what it takes, its light and its
  heat, goes to the room. Every branch passes more
  current the more voltage it is given, so the potentials that balance every node minimise one convex function (the
  network's co-content): **solved each step** by Newton's method on the node potentials with a line search on it, the
  state as the step began, and applied as one `conduct` entry. A circuit with no closed loop (a voltmeter's leads on
  one rod) carries nothing; a voltmeter's 10 MΩ carries a current too small to change a reading's last digit in a
  day.
- **A segment** has a resistance `Σ dx / (κ A)` over its two halves (κ §10's conductivity of each cell; across a split
  vessel's sides the chord's area over the overlap and the distance between the sides' middles, a divider's slab
  `L F / κ` beside, as Stage 112's diffusion across; a tube's run along its bore) and a **diffusion potential**, the
  zero-current field between its two cells' solutions, Henderson's: `φ_b − φ_a = (RT/F) [Σ (L_b − L_a)/z] / [Σ (L_b −
  L_a)] · ln(Σ L_a / Σ L_b)`, L an ion's limiting term `c λ°` (finite where an ion is in one cell only; for one salt at
  two strengths, Planck's `−(RT/F) Σ (t_i / z_i) Δln c_i`). The segment's current is `(φ_a − φ_b − emf) / R`, its emf the
  fall the junction holds at no current. So a junction's potential is not a special case: a salt bridge's comes from
  its ions as a split vessel's does.
- **One rule for the current through any solution** (the user, 2026-11-28): each segment's charge is carried by every
  ion there by its **transport number** `t_i = c_i λ°_i / Σ c λ°` (§10: its share of the limiting terms), cations
  toward the cathode, anions toward the anode, each from the cell it leaves; so the liquid at the anode gains the
  metal's ions and loses its anions to the bridge, every cell staying neutral. In whole quanta: each loop's charge a
  multiple of the circuit's electrons, each ion's share by largest remainder (within a whole ion of its share: J3).
- **Energy**: each cell's change is the enthalpy of what it gained and lost at its own temperature, plus where the
  current loses energy: η Q at each interface and its half-reaction's reversible heat (−T ΔS of the half-reaction,
  by the tables' ion entropies) into the liquid it touches, I² R dt of each segment shared by its two halves'
  resistances. A supply's V Q comes from the mains (Stage 139: a reservoir of work, along an edge to an electrode's
  cell; J4 holds the mains to what the supplies gave); what a lead, a meter, a resistor or an LED takes goes to the room
  (an LED's light too). How a cell's reversible heat divides between its two electrodes is a convention (§20).
- **In the step**: after the reactions, before conduction (§4.5), so its heats spread in the same step and its ions
  move before the columns settle; nothing runs where there is no circuit. The step's guide (§3) sees what it changes as
  any process's; an interface takes at most half of a reactant its liquid holds in one step (Stage 151: that interface
  alone held to it, before the electrons are balanced). (Stage 151) Each ion's share of a segment's charge is placed by
  its transport number alone: what a thin layer between two others gives on it takes in at once (one entry; a cell
  left short is refused). Every interface's η Q is heat, a current under a quantum's this step too (its matter carried);
  an ion carries its enthalpy from the cell it leaves, the cell it enters taking the difference as heat; the electrons'
  enthalpy is taken at 25 C (nought on the hydrogen scale), for the electrons cancel over a circuit only at one
  temperature. The Newton step has a floor of conductance on each node (10⁻⁹ S) for a node no branch gives a slope at. (Stage
  155) Its tolerance is also 10⁻¹⁰ of the largest branch's current, and a solve that stalls is taken within 10⁻⁸ of
  it; a segment's remainders are placed a unit at a time, first to ions still within their share.

**Demo subset:**
- CuSO₄ and H₂SO₄ as electrolytes of their ions (§4.6, §10). CuSO₄(aq)'s `Hf`, `S°` and `Cp` are
  fitted to the solubility curve.
- The four forms of the salt, above.
- A dissolved species takes its apparent molar volume.
- Particles as equal spheres, one count per solid per cell (Stage 509: a count a size, Sizes).
- Decanting: a pour by hand runs the liquid off its sediment, which runs once its flat section stands over
  the lip (Stage 31, §11).

**Status:**
- Stage 6 implements the pentahydrate, ideal-dilute solutions of neutral solutes, and dissolved
  species that take no volume.
- Stage 19 makes the solutes electrolytes and gives them their volumes, and adds the lower
  hydrates and the stepwise dehydration. Signed off by the user on 2026-11-19 (Stage 19).
- Stage 43 adds the strong base, its salt, the neutralisation and the pH; Stage 44 the precipitate, its
  dissolving in acid and its turning to oxide, and malachite dissolving in acid.
- Stage 63 makes dissolved matter its ions: the bisulfate, copper's hydrolysis, the fast equilibria solved
  together, electroneutrality, a column's diffusion at no current.
- Stage 64 adds the weak acids and bases, the gases' dissolving, the indicators and the salts experiments 14 to 20
  weigh; the masters a retired unit is read back by; a bench opened at its fast equilibria.
- Stage 76 adds eight metals, their salts, their hydrolysis and thirteen precipitates.
- Stage 81 adds complexes (copper's and silver's ammines, zinc's and aluminium's hydroxo complexes, iron(III)'s
  thiocyanates, cobalt's tetrachloro, chromate and dichromate, EDTA's and its indicator's) and their colours; flame
  emission is a stage of its own (the user's split, 2026-11-27).
- Stage 82 adds lithium's and strontium's ions and their chlorides and nitrates, for the flame tests (§12.5).
- Stage 85 gives iron(III) its Pitzer pairs (with nitrate chromium(III) nitrate's, with chloride Millero and Pierrot's)
  and FeSCN2+ one with nitrate, fitted with its constant to Below, Connick and Coppel's quotients at 0.40 and 1.00;
  and bounds every fast equilibrium at the activity model's range (§8).
- Stage 91 adds redox in solution: manganese, iodine and the sulfur oxyanions, the iodine clock and two titrations.
- Stage 92 adds the metals as solids, hydrogen, displacement, metals in acid, copper's hydroxo complexes and the base
  route to copper oxide; bubbles stir; the activity series, the copper cycle and hydrogen's molar volume.

## 10. Property models

**Full design.** The original prototype's thermodynamics set, as models layered on the species
table. Each must be consistent with it: an excess enthalpy is part of `h`, an activity coefficient
is part of `μ`, so conservation and the second law are untouched.

- **Volume:** ideal mixing plus Redlich-Kister excess volume (water/ethanol contraction).
- **Heat capacity:** Shomate polynomials; excess enthalpy of mixing (heat of mixing and dilution).
- **Vapour-liquid equilibrium:** activity coefficients (Margules, Van Laar), Raoult and Henry laws.
- **Electrolyte activity:** Debye-Hückel, then Pitzer for concentrated solutions.
- **Transport:** viscosity (Andrade, Grunberg-Nissan), diffusion (Stokes-Einstein), thermal
  conductivity (Filippov).
- **Surface tension** (Macleod-Sugden), **osmotic pressure**, **dielectric constant**.
- **Real gases:** virial or cubic equation of state.

**Each liquid's own (Stage 108).** A liquid species may have its own density by temperature (Kell's form: water's
Kell 1975, the others a cubic fitted to their reference equations of state), viscosity and rows for convection and
conduction (`data/liquids.json`; water's moved there from `solutions.json` unchanged). Its volume grows from 25 C by its
own density (each liquid a group of its own in a cell's expanding volume, the solutes with water's); a cell's liquid's
viscosity is Grunberg and Nissan's ideal mean (ln mu = sum x_i ln mu_i) and its rows the mean of its liquids' by
volume; a liquid with no entry, and every solute, grows and flows as water does. Water alone computes as it did
before, to the bit.

**Each liquid's own, the rest (Stage 99; `docs/TDD_99_LIQUIDS.md`; of the plan the user approved on 2026-11-28).**
- **Mercury and dodecane** have entries of their own. Mercury's density is Holman and ten Seldam's (1994): Cook's
  13545.854 kg/m³ at 20 C and Beattie's expansion as Ambrose refitted it, from −20 to 300 C; its viscosity,
  conduction and heat capacity its reference tables'; its vapour a species (`mercury_vapour`) whose rows are fitted
  to Huber, Laesecke and Friend's (2006) vapour pressure, 0.26 Pa at 25 C: an open beaker of mercury loses a few
  micrograms an hour, and does not boil under 357 C. Dodecane (the hydrocarbon oil) by its reference equations of
  state and transport, its vapour fitted to its vapour pressure as Stage 108's.
- **Compressibility.** Each liquid has its own isothermal compressibility by temperature at one atmosphere
  (`compressibility`, Kell's form: water's Kell's; ethanol's, acetone's, cyclohexane's and dodecane's a cubic fitted
  to their reference equations of state; mercury's Holman and ten Seldam's). The potential of "Liquids that give"
  (§6) is a sum over a cell's liquids, `G = G0(T) + V_s p + Σ_g V_g(T) (p − κ_g(T) p² / 2)`, the solutes' volumes in
  water's group: its volume, its energy, its entropy and each species' potential follow from that one function as
  they did from Stage 88's. Mercury gives a twelfth of what water does; the organic liquids two and a half times.
- **Surface tension.** Each liquid has its own against its vapour (`tension`: `σ = Σ a_i (1 − T / T_c)^n_i`, Mulero,
  Cachadiña and Parra's 2012 correlations; mercury's its measured line). A cell's liquid's is the mean of its
  liquids' by volume (a limit stated: a little ethanol lowers water's far more than its share). It is read by a long
  bubble's rise in a tube (§6) and by boiling's bubbles (§11).

**Liquids that do not mix (Stage 99; approved by the user on 2026-11-30: whether two liquids mix is the activity
model's, fitted to measured mutual solubilities, not a table of pairs that never mix).** A pair that `splits` has NRTL
parameters as any pair (fitted to its two measured solubilities), and they are used. A cell's liquids stand on the
lower convex hull of their Gibbs energy of mixing: where one liquid of the cell's composition would be unstable, the
cell holds two liquids (or three) in equilibrium, every species at one activity in all of them.
- **The flash.** With one candidate liquid for each of the cell's liquids that split from one another, each begun
  nearly pure: the liquids' shares `β_j ≥ 0` minimise Michelsen's `Q(β) = Σ_j β_j − Σ_i z_i ln E_i`, `E_i = Σ_j β_j /
  γ_i^j` (convex; Newton's steps), their compositions are `x_i^j = z_i / (E_i γ_i^j)`, and the γ are worked out again
  at them, until nothing changes. A candidate left with no share is not there; two that come to one composition are
  one. One liquid left: plain NRTL at the cell's composition.
- **The activity.** `ln a_i = ln(x_i^j γ_i^j)` in any liquid j that is there: the cell's `ln γ_i` is that less `ln
  z_i`, so everything that reads an activity reads the hull's. The entropy is still `−R Σ n ln a`, the energy the
  species table's (Euler's theorem on the hull: it is one Gibbs function, and Gibbs and Duhem hold across the gap).
  A cell holding water and cyclohexane therefore stands at both vapour pressures at once (their heteroazeotrope: it
  boils at 69.4 C, under either's boiling point), each dissolved in the other to its measured trace, whether or not
  layers hold the two apart; no liquid's activity is over 1.
- **What is dissolved is dissolved in the liquids that dissolve it.** A liquid may say it holds no solutes
  (`dissolves: false`: mercury, cyclohexane, dodecane). Molality is per 55.51 mol of the cell's liquids that do; the
  solvent's share of the solution's excess (`−φ n_particles / n_solvent`) is theirs alone. A cell with no such liquid
  cannot hold a dissolved species (it is undefined there, as with no liquid at all). With every liquid dissolving,
  it is Stage 108's to the bit.
- **Each pair** (`liquids.json` `pairs`): water and cyclohexane, water and dodecane, mercury and each other liquid
  split, each fitted to its measured mutual solubilities (a solubility never measured, water's and the organic
  liquids' in mercury, is a design value: a part in 10⁹). α is 0.2, and 0.1 with mercury: at 0.2 so small a
  solubility needs τ of 20, where NRTL's Gibbs energy has a third liquid, half and half, under the two that are
  there (L1 found it). Dodecane mixes with cyclohexane ideally, and with ethanol and acetone too (Open: they mix
  fully at 25 C, but far from ideally).

**A stopper with a bore (Stage 108).** A stopper may have a hole through it (`bore_mm`, `bore_length_mm`): on a mouth
it leaves the mouth open, gas leaving or entering it as the cell needs, and the vessel's gas exchanged with the room's
air by diffusion through the bore, π r² / L in series with the vessel's own mouth (§6, Stage 50). A stopper moves with
its vessel (a stoppered flask is carried, weighed, stood in a bath); one vessel stands alone in another wherever its
outside is within the other's inside at every height.

**Liquids that mix (Stage 108): NRTL.** A liquid's activity among the cell's liquids is `ln a = ln x_i − φ n_particles /
n_liquid + ln γ_i`, `ln γ_i` by Renon and Prausnitz's NRTL over the liquids' mole fractions (solutes not counted): for
each pair the table lists (`liquids.json` `pairs`), `τ_ab`, `τ_ba` and `α`, held at every temperature, so `G^E/RT` is a
function of composition alone: the excess is entropic, the energy the species table's, the entropy `−R Σ n ln(x γ)`
(a heat of mixing is Open; Pitzer's heat of dilution is built, Stage 341). A pair not listed mixes ideally. A pair that separates where
it meets (`splits`: water and cyclohexane) is "Liquids that do not mix", above (Stage 99; until then it mixed ideally:
one liquid holding both would stand at activities far above 1). Each pair is fitted to measured isobaric vapour-liquid
equilibria with the game's own vapour pressures; the vapours' rows are calibrated to measured vapour pressures (the
game holds heat capacities constant, and its vapour is an ideal gas). Water's ionisation reads water's activity
without its NRTL share.

**Salts in mixed solvents (Stage 130; `docs/TDD_130_ALUM_AMMINE.md`; the user's choices of 2026-12-01: Born by the
mixture's measured dielectric constant, each measured salt's residual in its ions' radii).**
- Molality is per kilogram of the liquids that dissolve: each liquid's moles weighted by its molar mass over water's
  (`SpeciesDef::solvent_weight`, water exactly 1, so water alone is unchanged to the bit), the same weight in its
  activity's `−φ n_particles / n_liquid` term.
- The mixture's dielectric constant `ε` at 20 C: a pair's measured table where the liquids are water and one other
  (`liquids.json` `pairs` `dielectric`, ethanol's Mohsen-Nia and Amiri's), read straight between its rows; else the
  liquids' mole-fraction mean of their own (`dielectric`). Held at every temperature.
- Each ion's ln γ gains Born's `z² e² N_A / (8π ε0 R T0 r) (1/ε − 1/ε_w)`, `r` its Born radius (`solutions.json`
  `born`: Marcus's radius in water; the ions of a salt measured in water-ethanol fitted to it), T0 25 C as A_φ.
  Debye-Hückel's A and Pitzer's β stay water's (scaling A by ε^-3/2 over-corrected every salt measured).
- Each liquid's activity takes its share of the Born term, `−Σ_j n_j z_j² B/r_j · (∂ε/∂n_k) / ε²`, by the table's
  exact slope, so the ions' and liquids' activities are one Gibbs energy's derivatives (Gibbs-Duhem held by a test to
  1e-5 of its terms, and the world's entropy, T2).
- Gated: NaCl and KCl saturate water-ethanol at Galleguillos et al.'s solubilities to 90 % ethanol, copper sulfate at
  Urrejola et al.'s to 20 %, within 0.25 in the saturation index (one doubtful point 0.45; `docs/DATA_SOURCES.md`). A
  salt not measured (alum, the ammine) is Born alone: the model's prediction.

**Electrolytes (Pitzer).** The solution's excess Gibbs energy, per kilogram of water `w`:

`G_ex / (w R T) = f(I) + Σ_c Σ_a 2 m_c m_a (B_ca + Z C_ca)`

- `I = ½ Σ m_j z_j²` is the ionic strength, and `Z = Σ m_j |z_j|`.
- `f(I) = −A_φ (4I/b) ln(1 + b√I)`, with `A_φ = 0.392` at 25 °C (by temperature: below) and `b = 1.2`.
- `B_ca = β0 + β1 g(α1 √I) + β2 g(α2 √I)`, with `g(x) = 2(1 − (1 + x) e^(−x)) / x²`.
- `C_ca = C^φ / (2 √|z_c z_a|)`.
- The sum runs over the pairs of a cation and an anion that `data/solutions.json` gives
  parameters for.

**Mixed electrolytes** *(Stage 321; `docs/TDD_321_MIXED_ELECTROLYTES.md`)*. Two ions of one sign add
`Σ_{i<j} m_i m_j (2 Φ_ij + Σ_k m_k ψ_ijk)`, `k` over the ions of the other sign, to `G_ex / (w R T)`.
- `Φ_ij = θ_ij + Eθ_ij(I)`.
- θ and ψ are `data/solutions.json`'s "mixing" section: PHREEQC's `pitzer.dat`, Harvie, Moller and Weare's set,
  each at 25 °C. Two ions with none listed have θ and ψ nought.
- Eθ is the unsymmetrical mixing of unlike charges of one sign, from `A_φ` alone (Pitzer 1991, Appendix B; Harvie's
  fit of J). It acts between every two such ions, listed or not. It is summed by charge: one J for each product of
  charges.
- The derivatives of the same function give every ion's ln γ and the water's share, so Gibbs and Duhem hold with the
  mixing terms.
- An ion that is absent takes no mixing term, as it takes no pair term.
- Gated (`native/tests/test_mixed_electrolytes.cpp`): Harned's HCl–NaCl mixtures, NaCl and KCl in HCl, NaCl with
  Na₂SO₄, K₂SO₄ in H₂SO₄, and the pentahydrate in H₂SO₄.

The derivatives of `G_ex` are the activity coefficients: `ln γ_j = ∂(G_ex/RT)/∂n_j`. Its
derivative by the water is the solvent's share, `−φ` of §4.6. Both are taken from one function,
so they are consistent by construction.

**The excess with temperature** *(Stage 341; `docs/TDD_341_ACTIVITIES_WITH_TEMPERATURE.md`)*. `A_φ` and every
parameter change with temperature: `A_φ` by Archer and Wang's (1990) table, a pair or mixing term by its source's own
function (PHREEQC's `pitzer.dat`, Silvester and Pitzer 1978, Höffler 2017; `docs/DATA_SOURCES.md`, "Activities with
temperature"). Each change is fitted, when a table is made, to two functions of T over 0 to 100 °C, so the excess is
taken to second order about T0 = 298.15 K:
- `ln γ_j(T) = ln γ_j(T0) + ℓ_j u(T) + c_j v(T)`, with `u = T0²(1/T − 1/T0) + 2T0 ln(T/T0)` and `v = T0³(1/T − 1/T0) +
  T0² ln(T/T0)`; ℓ_j and c_j are ln γ_j's slope and curve at T0, from the same pass as its value.
- The excess enthalpy (the heat of dilution) is straight in T: `H_ex = L + J (T − T0)`, `L = −R T0² Σ n ℓ`,
  `J = −2R T0 Σ n ℓ − R T0² Σ n c`. It is in every energy sum (`matter_sums`, a parcel's own share of it carried), so a
  cell's temperature is still a closed form of its energy: `T = T0 + (E − F − L) / (C + J)`.
- `S_ex = −R Σ n ln γ(T) + H_ex / T`, exactly `−∂G_ex/∂T`. The solve's `θ` takes each species' partial molar excess
  enthalpy.
- Past the fits' range the slope and curve, and ψ's m³ terms at 25 °C, are taken with the solvent made up smoothly to an
  edge at I = 10: `n_eff = (n⁸ + n_edge⁸)^⅛`, one function of the amounts, so a brine boiled down keeps the second law
  and Gibbs and Duhem. (ψ extrapolated had grown without bound: a film of potassium sulfate and hydrogen sulfate at
  I 20 read its potassium sulfate a tenth saturated, where it is supersaturated all the way.)
- At 25 °C every activity is as before; only the energy holds the heat of dilution.
- A pair with no temperature source keeps its 25 °C values (`docs/TDD_341_ACTIVITIES_WITH_TEMPERATURE.md`, §7).

**Ideal solutions** (Stage 362; `docs/TDD_362_MODEL_KNOBS.md`; the model knobs S1-S3, §13.19). A table's
solution model with parts left out (`SpeciesTable::idealised`), every species, ion and number else as its own: the
electrolyte's (S1: `a_phi` nought, no pairs, thetas or psis, no E-theta: gamma 1 and the solvent's activity
`exp(-M_w Σm)`, Raoult's; a salt's affinity moves by `2 RT ln` of its molality's ratio; and, since Stage 341, no
change of A_phi with temperature: `a_phi_slope`, `a_phi_curve` nought), the liquids' (S2: no NRTL
pair: each liquid at its mole fraction, every pair one liquid) and Born's (S3: `water_dielectric` nought: a salt in
water-ethanol as in water at its molality). A world may be read by either between steps, its amounts and its energy
held (`chem_tests.ideal_solution`). Since Stage 341 the real model's excess has an enthalpy (the heat of dilution, in
a cell's energy) and the ideal's has none, so a solution's held energy is another temperature in each: 2 mol/kg of
potassium chloride in 20 % ethanol at 25 C reads 0.40 K colder ideal; back, it is as it was, to the bit.

**Ideal volumes** (Stage 370; `docs/TDD_370_IDEAL_VOLUMES.md`; the model knobs V1 and V3, §13.19; Stage 413, `docs/TDD_413_INCOMPRESSIBLE.md`: V2). The same variant table's
volumes' parts: every liquid at its 25 C density at every temperature (V1: each Kell row a constant, its value at 25 C,
water's, mercury's and every liquid's alike: `expansion` 1, its slopes nought; every molar volume its 25 C one, so no
warm layer stands over a cold one, nothing overflows on warming, and a mercury thermometer's thread stands where its
25 C volume puts it), none giving under pressure (V2, Stage 413: every compressibility row a thousandth,
`IDEAL_COMPRESSIBILITY`, a liquid's own and the solvent's that a liquid without one would take, and every density
held at 25 C as V1 holds it. A liquid that hardly gives but still expands has no stable state in a rigid cell:
`C_v = C_p − T V α² / κ_T` falls below nought as κ_T does, so an incompressible liquid is one of constant density, as
a textbook takes it. Nought itself would leave a sealed cell full of liquid, a tube's slug or a thermometer's bulb,
with no pressure of its own; a thousandth gives it one, a thousand times stiffer) and no pull at a liquid's end along glass (V3: `capillarity` false,
`liquid_wetting` nought: no capillary rise, no depression of mercury, a meniscus square to the glass; each liquid's
surface tension its own still). Convection's rows (the solvent's `beta`, §6) stay the table's: how a wall's film and a
hot floor carry heat are the heat knobs' (H4, H5). Unlike an ideal solution these enter a sealed or pressed cell's
energy (its `−T V_c′(T)(P − P_atm)` and its cushion's terms), so there one state is another temperature in each; in an
open cell they do not, to the bit (`chem_tests.ideal_volumes`).

**Volumes that mix** (Stage 427; `docs/TDD_427_VOLUMES_THAT_MIX.md`; T-SEP-5, R-SEP-2; the model knob V4, §13.19). A
mixture takes its liquids' own volumes and its solutes' at infinite dilution, and the **volume of mixing**: the pressure's
derivative of its excess Gibbs energy, in two parts.
- Its liquids': Redlich and Kister's `V^E = n x_a x_b Σ_k A_k (x_a − x_b)^k` for each pair `liquids.json` lists
  (`volumes`), the x over the mixture's liquids (solutes not counted, as NRTL's). Ethanol and water contract by up to 3.6 %
  (50 mL of each make 96.5 mL), acetone and water by up to 1.5 %; a pair not listed mixes at its liquids' own volumes.
- Its electrolyte's: Pitzer's excess with `A_φ` and every pair's parameters their pressure derivatives, per kilogram of
  solvent `A_V (I/b) ln(1 + b√I) + R T₀ Σ_c Σ_a m_c m_a (2 B^V + Z C^V)`, `B^V = β⁰ⱽ + β¹ⱽ g(α₁√I) + β²ⱽ g(α₂√I)`
  (`solutions.json` `volume`: Krumgalz, Pogorelsky and Pitzer 1996, 17 salts at 25 °C, each to its saturation); a pair
  without terms has Debye and Hückel's `A_V` alone. Each ion's own volume is its conventional partial molar volume at
  infinite dilution (V̄⁰(H⁺) nought), so a salt's apparent molar volume rises with its strength as measured (NaCl's
  16.6 cm³/mol at infinite dilution, 20.0 at 3 mol/kg).

Every species' **partial molar volume** is its own and its derivative of the volume of mixing; they sum to the mixture's
volume (Euler), and one function gives them all (`partial_molar_volume`, `volume_of_mixing`, `chem/thermo.hpp`). Every
volume of a cell reads it: its fill and level, a column's layers and their densities, a sealed or pressed cell's pressure
and energy (its parts' `v̄ (p − k p²/2)` in the chemical potential, held over a solve's extent as its activity
coefficients are), its conductivity's concentrations, a pour's and a spill's shares; a hand filling to a mark pours what
mixing takes away. The volume of mixing is at 25 °C, grown with each liquid's own expansion. Past an ionic strength of 30
the electrolyte's is the mixture's with its solvent made up smoothly to that edge (the excess's `n_eff`, Stage 341).
V4 off (`volume.mixing`): no volume of mixing, every liquid at its own volume and every solute at its infinite dilution's.
Gated at the sources' conditions (`native/tests/test_volumes_mixing.cpp`): Osborne's ethanol–water densities at 25 °C,
Estrada-Baltazar's acetone–water, Pitzer, Peiper and Busey's NaCl to 6 mol/kg, and each salt's Eq. 15.

**Conductivity** (Stage 65; `docs/TDD_65_TITRATIONS.md`; `chem/thermo.hpp`, `conductivity`). A solution's, read from its
ions, no state of its own: `κ = Σ c_i λ_i` over its ions, `c_i` per litre of the liquid at its temperature.
- Each ion's limiting molar conductivity is Nernst and Einstein's from its diffusion coefficient, `λ°_i = z_i² F² D_i /
  (R T)`: Kohlrausch's independent migration, one mobility for diffusion and conductance.
- Its atmosphere lowers it, Debye, Hückel and Onsager's relaxation and electrophoresis over an ion size (Robinson and
  Stokes): `λ_i = λ°_i − (B1 z_i² λ°_i + ½ B2 z_i²) √I / (1 + B a √I)`, I the ionic strength in mol/L,
  `B1 = 8.2046·10⁵ / (εT)^1.5`, `B2 = 82.487 / (η (εT)^0.5)`, `B = 50.29 / (εT)^0.5` Å⁻¹, water's dielectric constant ε
  by temperature (Malmberg and Maryott) and its viscosity η the table's; one size, a = 4.2 Å. Exact for a 1:1
  electrolyte's pair in the limiting law; for an ion of higher charge the per-ion form is an approximation.
- The hydrogen and hydroxide ions are taken at their exact balance with water, as the pH is: pure water reads
  0.055 µS/cm.
- **An ion's mobility with temperature** is Walden's rule with an exponent of its own, `D ∝ T η^−p`: 0.87 for the
  ions, 0.61 for H⁺, whose protons hop (Grotthuss); 1, Stokes and Einstein, for a neutral solute. The column's
  diffusion and the transport to a grain move with it (§6, §9).
- Held to (`native/tests/test_conductivity.cpp`): KCl and NaCl within 0.5 % of Shedlovsky's from 0.0001 to
  0.12 mol/L; HCl within 0.5 % of Hamer and DeWane's to 0.1 mol/L, its limiting conductance within 1 % from 5 to
  45 °C; the KCl standards within 1 % at 0, 18 and 25 °C to 0.1 demal; acetic acid within 2 % of MacInnes and
  Shedlovsky's. Invariant Q1.
- **Transport numbers** *(Stage 110)*: each ion's share of a solution's limiting conductance, `t_i = c_i λ°_i / Σ c
  λ°` (`ion_terms` gives each ion's term and its limiting term; `conductivity` is the sum of the first, the same to the
  bit); a current's charge across a segment is carried by each ion by its share in the cell it leaves (§9, "Cells and
  circuits"; §20). To be held to measured cation transport numbers (Hittorf's or the moving boundary's): none read
  yet (TDD 110, Open).
- **A room's carbon dioxide** (Stage 65; asked for by the user, 2026-11-27: "on by default, ... specific experiments ...
  may explicitly turn it off"): 420 ppm of its air, today's atmosphere's, which every vessel's air takes at the
  bench's opening; a bench's room may name another `co2_ppm`, 0 for none. Water open to it reads 0.8 µS/cm, as
  distilled water does; a base open to it takes it up.
- **A room's water** (Stage 256; asked for by the user, 2026-12-06, after the demo's blue crystals lost their water in
  the dry room, "realistic ... university level, average lab requirements"): its air holds water vapour at a relative
  humidity, 45 % of water's saturation at the room's temperature unless its bench's room names another
  `humidity_pct` (0 to 100; 0 the dry room of earlier stages). Laboratories without a humidity control of their own
  are kept at 30 to 60 % (`docs/DATA_SOURCES.md`, "The room's water"). Steam takes `RH p_sat(T) / P` of every cell's
  air at the bench's opening, its dry gases scaled down in their own proportions. What follows: copper sulfate
  pentahydrate keeps its water in an open dish (its equilibrium with the trihydrate is 30 % RH at 20 °C, Cotti et al.
  2024), and does lose it in a room drier than that; water evaporates more slowly (its vapour's gradient smaller); the
  room's air is lighter (steam's 18 g/mol). A vessel's pH and conductivity are read of a solution of a drop or more
  (0.05 mL, `least_ml` of `data/instruments.json`; the user's choice): the dew a humid room leaves, and the film a
  drained vessel keeps, read nothing.

**Demo subset:**
- Electrolytes by the equations above, their change with temperature as above (Stage 341):
  - CuSO₄: Pitzer and Mayorga (1974), without their C^φ: extrapolated, it turns the water's
    activity back up beyond 65 mol/kg.
  - (Stage 256) The copper ammines with sulfate, Cu(NH₃)ₙ²⁺ (n = 1 to 4): copper sulfate's, as the 2:2 sulfates' are
    alike; none is measured for an ammine. Without a pair, a concentrated ammine liquor had Debye and Hückel's term
    alone, and its activities fell far too low past an ionic strength of 5 (a cake's dew dissolved seven times the
    salt it does, and held its water at an activity of 0.45).
  - H₂SO₄: fitted, as fully dissociated, to Staples' (1981) recommended values.
  - No mixing terms between ions of the same sign.
- A dissolved species takes a constant volume: its apparent molar volume.
- Constant `Cp` and an ideal gas.

**Status:**
- Stage 6: ideal-dilute solutions and additive volumes.
- Stage 19: electrolytes, and dissolved volumes. Signed off by the user on 2026-11-19.

## 11. Surface effects

**Full design.** Structure at walls, expressed as extra cells and edges rather than structure
inside a cell.

- **Wall film:** a thin cell between bulk liquid and wall, where surface reactions, corrosion of
  the wall and preferential nucleation happen.
- **Deposits:** crusts, soot and residue are solids held by the wall cell; they add thermal
  resistance and change what is seen. *(A vapour's deposit on a cold wall: built, Stage 425, below; crusts,
  soot and residue, and their resistance: PLANNED.)*
- **Wetting and meniscus**; **bubbles** as a transient gas population in a liquid (built for a heated floor
  and a reaction's gas, Stage 45: below).
- **Cleaning:** removing deposits by solvent, heat or abrasion.
- **A liquid's surface as a shape** *(asked for by the user, 2026-11-20 and 2026-12-03; at rest:
  built, Stage 165, below; stirred and agitated: PLANNED)*. A liquid's surface is not level where it
  meets glass. The full design gives it a shape, which the optical pass traces as it traces glass (a
  surface that bends rays up and down as well as across, §12.3):
  - **At rest:** level, but for the meniscus, where it climbs the glass (over about a capillary
    length, `sqrt(γ / ρg)`: 2.7 mm for water) and is seen from the side as a dark line.
  - **Stirred:** a vortex. Within the stirrer's reach the liquid turns as a body and its surface
    is a paraboloid, `z = ω² r² / 2g`; beyond it the turning falls off and the surface rises to
    the wall. Its depth follows how fast it is stirred; a vessel stirred too fast for its liquid
    draws air to the stirrer.
  - **Agitated:** carried or set down, a liquid sloshes in its vessel's first mode
    (`ω² = g k tanh(k h)`, `k = 1.841 / R` in a round vessel) and settles by its viscosity; poured
    into, it is broken where the stream lands; boiling, by the bubbles that reach it.
  - **Kept:** a surface's shape moves no matter out of its cell and changes no volume; the work
    of stirring is heat in the liquid (C5), as a burner's is. The values (surface tension,
    viscosity, contact angle on glass) are rows of `docs/DATA_SOURCES.md` before they are used.

**What lies in a vessel** (Stages 30 to 32; `lab/contents.hpp`; asked for by the user, 2026-11-22).
One model gives the lab's pour (§13) and the picture (§12.3) the same shapes, for a vessel turned by
any angle about the eye's axis:

- **A level** is a height along the room's up. Across each height the inside is a disc, so the part
  of it under a level is a circular segment in closed form; summed along the axis, the volume under
  a level, and by halving the level under which a volume lies. A level's cut through the inside is a
  line as the eye sees it, with a middle, and a surface with an area.
- **The liquid's surface** is level in the room at any turn, where the inside under it, less the
  sediment under it and less the vortex, holds the liquid.
- **Sediment** is a flat section with a **pile** on it: a cone standing on the section's cut, as
  wide as the cut and as deep as gives it the cut's area, so its volume is that area times its
  height over three whatever the vessel and the turn. The pile is as peaked as the angle of repose
  allows (35°), and its peak is where the two hold the powder's bulk (the powder over its packing,
  0.5). A little powder on a flat floor is a low cone across it; more raises the flat section;
  turned, it lies in the low corner. (Stage 316) A sludge of flocs stands at no slope: it rained onto the whole floor as
  it settled and flows, so it is a flat section alone, level in the room.
- **A vortex** (Stage 32) is a cone hanging from the liquid's surface, centred on it. A stirred
  liquid turns, and for any swirl that turns in columns its kinetic energy is the liquid's weight on
  a unit of its surface times the volume the surface's dip displaces: `E = (M g / A) V` (the slope
  of the surface balances the turning, `dh/dr = v² / g r`, and both sides are `∫ v² r dr`; each
  column at the liquid's depth: `docs/TDD_32_VORTEX.md`). The cone
  has the proportions of the space it has, the surface's ellipse by the depth `D` under its middle
  (to the glass, or the sediment): its share `s` of that space displaces `s³ A D / 3`, so
  `s = cbrt(E / E_most)` with `E_most = M g D / 3`. A heavier liquid holds more energy in a smaller
  vortex; a shallow one cannot make a deep one; at `E_most` the vortex reaches the glass.
- **The turning's energy**: `dE/dt = P − E / τ`, never more than `E_most`. The stirrer's work `P`
  (0.01 W) is the mains' and enters the ledger (§6), heat in the liquid as a burner's is; a liquid
  left alone keeps turning for `τ` (1.5 s). Both are the game's choices. A stirrer rigged by PWM
  (§13.3) gives its duty's share.
  (Stage 213) A step stirs its liquid by the dissipation's mean over the step, `E / τ` averaged along its exponential
  toward its end, not by its end's: a stirrer spinning up gave a long step its end's for the whole of it, and ice in a
  stirred cup (a sphere's heat by the dissipation to a quarter) melted a quarter faster over a first long step.
- **What the turning holds up.** A grain falls through the liquid at Stokes' speed,
  `v = (ρ_s − ρ) g d² / 18 μ`; holding the solids up takes the power they would give up falling,
  their weight in the liquid times that speed; the turning has its dissipation, `E / τ`, to give,
  and holds up that share of them, the rest lying as sediment. Fine powder stays up in a liquid
  barely turning; coarse heavy grains ask for more than the stirrer gives. Let go, they settle at
  their speed through the liquid's depth. What is held up goes with a poured liquid (§6) and is a
  haze in it (§12.3). Water's viscosity is a row of `docs/DATA_SOURCES.md`.
- **A precipitate's flocs** (Stage 316; `lab/flocs.hpp`, `data/flocs.json`, `docs/TDD_316_FLOCS.md`). A grain falls at
  Ferguson and Church's speed, `R g d² / (C1 ν + √(0.75 C2 R g d³))` (Stokes' where it is slow), in its liquid's own
  viscosity at its temperature. What a vessel's sinking solids gain while it holds a liquid is born in it, held up: a
  precipitate is made through the liquid, a powder poured in falls through it (what a bench sets out, or a lab loads,
  lies; a gain that only grows the grains there, a crystal growing where it lies, stays where they are). Its fine grains clump: they meet by their Brownian motion, the liquid's shear (`G = √(P / μ V)`, P the
  turning's dissipation) and their falling (Smoluchowski's `8kT/3μ`, `(4/3) G d³`, `π d² · ½ v`), and grains under
  some 20 µm stick (`1 / (1 + (d / 20 µm)⁴)` of their meetings). A floc of `k` grains is fractal (Kranenburg):
  `d = d₀ k^(1/D)`, its excess density `Δρ₀ (d/d₀)^(D−3)`, D 2.2. It grows until the shear breaks it (0.995 mm up
  to a slow stir's 30 s⁻¹, as `G^−½` past it) or until the flocs fill the liquid (a gel: `φ (d/d₀)^(3−D) = 1`).
  Crowded, they settle together (zone settling; the user's choice at the second look, 2026-12-10): filling `φ` of the
  liquid under the front, hindered to `(1 − φ)^4.65` of their free fall (Richardson and Zaki), or, near filling it,
  as their network drains (Darcy's flow through a Kozeny–Carman bed of their mesh, weighted `φ^4.65`), the faster of
  the two; they meet by their falling at the hindered speed. A fine precipitate is a cloud for some minutes, its top
  then sinks over minutes where its grains alone would take a day. What comes to lie is a sludge at the flocs' own
  share `(d/d₀)^(D−3)` (`Item::bed_share`, saved and digested), which packs as its network drains, its top ever
  slower, to a heap's packing at most; the lab reads its solids, not their bulk. Calibrated to Guerra et al.'s
  measured flocs (iron(III) hydroxide's at 1.42 mm/s, settling together at 100 mg/L of iron). One floc size a vessel,
  its solids' mean grain; its instruments' turbidity is its grains' (§12.3, §13).
- **A settling suspension: Kynch's zones** (Stage 316 phase 10, the user's choice at the fourth look, 2026-12-13, in
  place of phase 9's column of layer cells, which parted and merged and so flickered). A vessel's sinking solids (those
  heavier than its liquid, of many grains) are in three zones of its one liquid cell, its state (`Item::lying_m3`,
  `cloud_m3`, `bed_share`, saved and digested): a bed on its floor, what lies at the bed's share of its bulk; a cloud
  over it to the cloud's top, every held-up solid at one share φ; clear liquid over that. Heights are volumes from the
  floor, its liquid's and those solids' bulk under them. The lab gives its flocs a settling law (their speed at 24
  shares from 10⁻⁵ to a heap's packing, `lab/flocs.hpp`) and moves the fronts each step, in sub-steps of a twentieth of
  the cloud: the cloud's top sinks at v(φ) (the shock between clear liquid and the cloud), the bed's top rises by the
  shock between the cloud and the bed, the bed taking `φ v(φ) φ_g / (φ_g − φ)` a unit of area a second at its fresh
  share φ_g, the flocs' gel point `(d/d₀)^(D−3)` (half a heap's packing at most; a heap's packing where the grains do
  not floc), so φ stays the cloud's as it settles (Kynch's constant-rate period); where the two tops meet, or the
  cloud's share reaches the gel point (its flocs fill the liquid: a network), all of it lies. The bed packs as its
  network drains (`flocs::packed_share`), so its top sinks ever slower. Every front moves continuously: nothing parts
  or merges.
  - (Stage 468) **In a field** (a tube spinning, §6 Its field) each front moves at the field where it stands: the law
    tabulated at the field at its liquid's surface and at its foot, a front's speed between the two by its depth on a
    log–log line (exact for a power of the field: Stokes's a¹, Newton's a^½; a coarse grain's fall is in both tables);
    a floc's growth by its falling and the bed's packing as its network drains at the field at the bed's top. At g everywhere the two
    laws are one and every front moves as before, bit for bit. A capped tube settles as an open one.
  - (Stage 485, T-SEP-11) **Floating and banding.** A solid of grains lighter than the liquid it is in rises by the
    same law, mirrored: a second set of zones (`Item::rise_lying_m3`, `rise_cloud_m3`, `rise_bed_share`,
    `rise_floc_m`, saved), heights measured down from the surface: a cream packed under it, the cloud's foot rising
    by v(φ) at the grains' buoyancy `|ρ_s − ρ_l|`, clear liquid under it; in a field its grains move toward the axis.
    Each set rests at its **band**: where the column's liquid is in layers the kernel holds a solid in the layer whose
    liquid is lighter and the one under it denser (its isopycnic interface, Stage 71's moves); a sinking set's bed
    rests on that interface, a rising set's cream under it, the set's heights shifted by the bulk beyond its band
    (`base_m3`, derived each step), and its law reads the liquid it crosses. A set whose solids band at several
    interfaces rests at their mean, by volume (§20). (Stage 508) In a **gradient a rotor made** (its column in a field over 2 g, or its
    profiles formed in one and not stirred since) a lump stands at its mark inside a layer, not at the layer's face: each
    layer's density is a straight line through its mean, its slope the lesser of its two neighbours' (whole in a layer
    thinner than a sixteenth of the column, none in one over an eighth), and a lump rests where that line is its own
    density, by the liquid's own heights, the solids under it and half its own volume added; its beads are drawn about it.
    So a band moves as its gradient does, with no step where it passes from one layer to the next. A **lump** (fewer than `SETTLING_GRAINS`) rests at once at its
    band: on the floor, at an interface, or floating under the surface (its share above it `1 − ρ_s/ρ_l`), and is
    drawn there. `suspended` is both sets' held-up share of every solid. **FL1** (§18): at rest, a vessel's solids
    lie at their bands, the liquid under each denser and over it lighter; a layer split in halves (a steep step, a
    field's rest) sends its solids where they lie, the lower half taking those no lighter than its liquid, where it
    shared them by halves before.
  - (Stage 513, T-SEP-12, `docs/TDD_513_SIZES_SETTLE.md`) **Sizes settling.** A cloud of several sizes, of one solid
    (§9 Sizes) or of several, some of whose grains fall alone, has a top for each: as far under where the cloud was let
    go as that size has fallen, at (1 − φ)^4.65 of its own speed, φ all the cloud's solids (Lockett and Al-Habbooby).
    Under its own top a size stands as thick as it began; the bed takes what is not held, so for one size it is the
    shock above. A size out of a spread (a neighbour within twice across) is every speed between its edges, evenly: its
    top is a ramp. The grains that stick fall as the set's flocs, whatever their size. Kept (`Item::falling`, a rising
    set's `rise.falling`; saved): where the cloud began, its clock (s of free fall), how far its flocs came, what it
    holds of each size; what of each solid is held is what its strata do not hold: fewer than were kept (dissolved,
    poured off), each size its share; more (born, stirred up), the slowest to fall first. Poured or drawn
    from, each size stands as it stood, under the new surface. In a field
    that grows with depth a grain's fall is `(e^{g v t} − 1)/g`. Mixed, its clock is at nought, and each size leaves it at its
    own speed; what turning holds up is the slowest first, and a bed it lifts from gives up its slowest first. What
    lands is graded; a pour's slice and a draw's take the sizes that stand in them (`Edge::carried_sizes`); turbidity
    and the picture's haze are each size's own, by height. A cloud of one size, or all of it flocs, is the one front
    above, bit for bit.
  - (Stage 522, T-SEP-12, `docs/TDD_522_MIXED_SIZES.md`) **On a wall that narrows, and spun.** What falls on a wall that
    slopes slides down it to the bed: a cloud clears as fast as its grains fall over the widest section it fills
    (Ponder, Nakamura and Kuroda), not its bed's, and keeps its share. In a field that grows with depth its grains part
    as they fall, so it thins: of several sizes, each by `1 + g d` for the `d` it has fallen. **Its top is read** on the
    vessel's scale or marks, `cloud_ml`: where the cloud is half as thick as at its foot, all down its sediment's level.
    A bench's solid may be set out in up to eight widths, `"sizes": [{"um", "share"}]`, shares by weight (§9 Sizes; not
    with `particles`). Grains stick under `floc.cohesive_um`, or under the solid's own width in `floc.cohesive_um_of`
    (plastic beads 0: size standards, they never clump).
  - Solids born in it (a precipitate, a powder poured in) join the cloud, or make one through the whole liquid where
    there is none, as thin as they are few (under a millionth of its solids with no cloud: they lie, as the last of a
    haze does); solids lost (dissolved) leave the cloud first; the level falling past the cloud's top takes it down.
    What a bench sets out, a dry vessel holds and an older save holds lies (`lying_m3` below 0: all of it); a clear
    liquid's is none.
  - While its liquid turns (a stirrer, and its swirl as it dies down) or while a stream landing in it holds all it
    holds up, the cloud is mixed to its level, and what is held up goes toward what the turning pays for (K3): their
    weight in the liquid times their speed at their share is what holding them up takes, of which the dissipation
    pays `MIXING_EFFICIENCY` (0.2, Stage 49); it is lifted from the bed as fast as the liquid turns (a stirrer's alone:
    a stream lifts nothing off the bed) and settles back by the shock. M7 off, or while an open outlet drains it, what
    the turning does not hold up lies at once.
  - A pour from its top takes the solids of the slice it takes from its level down (`Lab::Impl::carried`): of clear
    liquid none, of the cloud its share.
  - Its flocs grow at the cloud's concentration. The picture reads the zones (below, A settling precipitate, seen).
- **H1, H2** (§18) hold what lies in a vessel to its amounts and to its bounds.

Not built: sloshing, a paraboloid's vortex (a cone has its volume and its place).

**A liquid's surface at rest** (Stage 165; `lab/surface.hpp`, `docs/TDD_165_SURFACE.md`; R-LIQ-1; asked for by the
user, 2026-12-03: "the surface is never truely flat. Don't over do it, but find good enough approximations").
- **One law.** A surface's curvature holds the weight of the liquid it lifts or lets down. For a long edge Laplace's
  equation has an exact first integral, `z² / 2l² = 1 − cos ψ`: `z` the surface's height over its level far from the
  edge, `ψ` its inclination where it stands at that height, `l = sqrt(γ / ρg)` the liquid's capillary length (2.7 mm
  for water). Glass that slopes `β` from the level (through the liquid) and that the liquid meets at the angle `θ`
  is left at `ψ = β − θ`: the liquid climbs glass steeper than its angle and stands lower at glass that is not. So
  - at an upright wall it stands `l sqrt(2 (1 − sin θ))` high: water on clean glass 3.86 mm, mercury 1.4 mm lower;
  - on a level floor it stands `2 l sin(θ/2)` thick and no thinner: a puddle (water on dry glass 1.7 mm, mercury
    3.5 mm); a liquid with no angle on dry glass (the alcohols, the oils) has no puddle and spreads.
  Two angles a liquid: with glass it has wetted (the wall it stands at: `data/liquids.json`, Stage 100) and with
  dry glass, advancing (the floor it spreads over: `data/surface.json`); a mixture's are its liquids' by volume and
  tension. The liquid's own tension and density, at its temperature: a warmed liquid, or water with ethanol stirred
  in, changes its surface as it changes.
- **The edge as drawn.** An arc of a circle from the glass, where it stands at the law's height and leaves at its
  inclination (upright at most: an edge that overhangs is drawn upright at its foot), to where it lies along the
  level. In a vessel narrower than the edge is wide it is a sphere's cap, as a tube's meniscus (§6). At the two ends
  of the level's line as it is seen the glass has two slopes (a vessel turned; a cone's wall): the edge is each
  end's own, and around the surface between them. The glass's slope is taken over the edge's own reach, so a corner
  in the glass is no step in the edge. An edge is no higher than the glass, no lower than half the liquid's depth,
  and holds half the liquid at most (the last of a wetting liquid lies in the corner).
- **One shape from a drop to a level** (Stage 215, `docs/TDD_215_ONE_SURFACE.md`; R-LIQ-10; the user, 2026-12-05:
  "as if the pooling actually reach the vessel edges and just continues as a real liquid would ... I want both
  effects to compromise together without a real transition"; turned, the same: Stage 226, below). In an upright vessel, whatever its floor (level, a
  round bottom, a cone's point), a liquid is one surface at every amount: a level middle and its edge, the edge's
  foot on the glass. As the liquid grows the foot **slides** along the glass's inside from the floor's middle, over
  the floor, round its corner and up the wall, to the brim and over it; no pool turns into a level surface, and
  there is nothing between two shapes.
  - Where the foot stands the glass slopes `β` and the liquid meets it at an angle between dry glass's and wetted
    glass's, `cos θ = cos θ_dry (1 − m) + cos θ_wall m`, `m = sin² β`: on a floor it is a puddle's, on an upright wall
    a meniscus's. The edge is Laplace's for that slope and angle (above), no wider than the foot is from the axis.
  - A corner in the glass is its slope turning: the foot stands at the corner while the slope turns through it
    (by half a degree a step), the edge growing from the floor's to the wall's.
  - **The middle never falls as the liquid grows.** Where Laplace's middle would fall (water wicking up a beaker's
    corner rises faster than the liquid comes), the middle is held and rises by half what the foot rises; the edge
    is what lies from the middle to the foot, its width between its neighbours'. A real liquid there jumps (it
    wicks up the corner at once); here it is spread over the corner.
  - What it holds: the glass under the foot's height, the column from the foot to the middle, and the edge's band;
    a vortex hangs from the middle no wider than the footprint. The amount, found along the foot's path by bisection
    between its points and false position within them.
  - A pool is the same surface with its edge down to the foot: its footprint the foot's circle, its depth the
    middle's over the lowest point. A wetting liquid with no angle on dry glass has no pool: its foot runs to the
    corner at once and the little there is lies there.
- **One shape at any turn** (Stage 226, `docs/TDD_226_ONE_SHAPE_TURNED.md`; R-LIQ-10; the user, 2026-12-05: "Fix
  the tipping jump next"; Stage 172's gathered pool before it: "The liquid must appear to animate smoothly at all
  points in time"). The shape above at every turn, not only upright: no second model for a turned vessel, so
  nothing steps as a vessel leaves upright or comes back.
  - **Two feet on one loop.** The glass's inside, seen from the eye, is one loop: from the brim on one side, down
    and across the floor, to the brim on the other, and back across the mouth (open: no glass). The feet start
    together where the loop is lowest (upright, the floor's middle; turned, its low side; past its side, its lip or
    its mouth: a mean over the loop within a dozen capillary lengths of the lowest level, weighted by `exp(−rise / l)`
    and fading to nothing as the ridge between a place and the lowest rises to that reach or to the loop's top, so
    the start moves smoothly as a flat floor tips and no stretch joins at once) and slide apart along it, one each
    way, to where they meet (each foot's way on rises its own way round, so they meet at one place: upright, the
    mouth's middle).
  - **The mouth.** A foot in the mouth stands where the surface meets it, level to it. Where the mouth leans over
    the liquid (short of lying on its side), its middle rises a thousand times as fast as the foot crosses it, by how
    far it leans: a foot at the brim stays there and the liquid stands over it. Facing down, the mouth is a floor: a
    vessel upside down holds its liquid in its mouth, its feet up the glass from the brims.
  - At each place along the path, as upright: the glass's slope `β` **in the room**, the angle between dry and
    wetted glass by `sin² β`, Laplace's edge for them no wider than the room the foot has, the middle `L − h`
    held where it would fall (rising by half what the foot does), a held edge's width eased from Laplace's toward
    its neighbours' over a tenth of a capillary length of hold (so an edge on a floor barely tipped is not
    widened at once). How far a foot has gone: its middle, plus 0.03 of the path it has slid and 0.02 cm a radian
    of the glass's slope it has turned through (so a foot climbs a steep wall later than it slides over a flat
    floor, and turns a corner as a corner). Both feet are found at one such `ask`; the middle is their mean.
  - The **footprint** lies on the level between the feet: half as long as they are apart along the level's line,
    as deep into the depth as the vessel is round about their middle and no deeper than they are apart. Its sole is
    the plane through the feet's middle: level where they meet, turning to the line through them as they part by a
    capillary length (where the liquid starts at a corner or a flared lip, the glass's own line there cuts through
    the vessel). Its under side is the room's, but where it stands nearly upright, its feet one over the other: there
    the side the wetted glass lies on. What it holds: the inside under the sole, the footprint's prism from the sole
    to the middle, the edge's band, less the vortex and less what the start's sole held (glass past the start that
    stands lower); found by false position over `ask`. A pool (the liquid ends at its footprint) is a surface whose
    edges both come down; one that comes down at a brim alone meets the glass there.
  - **At the brim** (the path's end), the edge stands no deeper under the middle than a puddle's thickness or a
    capillary length (Stage 172: deeper, it runs as deep as it stands; at a lip a stream runs over, it stands no
    lower than the middle), the bound easing in by the foot's distance from the brim along the glass, so a foot
    reaching the brim meets it without a step. Past the brim the middle rises over it.
  - So a little water in a turned beaker is a pool where its glass is lowest, mercury's thicker, a spirit's a film
    along the glass; a pool on a floor creeps toward the low side as the floor tips (a millimetre for every two
    milliradians: about where a real one lets go, Furmidge's balance of its weight and its edge's hysteresis).
  - Past its side, where the lowest place moves from one hollow of the glass to another (a flask's body to its lip
    at 105°), the liquid goes with it at once, as the level surface's did: a real one stays in its hollow until it
    flows over (no history here; §20).
- **Kept.** The shape moves no matter and changes no volume: the liquid's region with its edge holds exactly the
  liquid (H1), the level under a climbing edge lower by what the edge holds. Nothing of it jumps as a vessel fills
  or turns (H3; R-LIQ-8). Only the picture has the shape (§12.3): what the simulation reads of a surface (a pour's
  head, the floor a liquid wets, the surface that evaporates) is the level one's (§20).

**Drops** (Stage 174; `lab/drops.hpp`, `docs/TDD_174_DROPS.md`; R-LIQ-3; asked for by the user, 2026-12-03: "a slow
or thin stream forms drops, both in animation and in simulation, each drop should have a finite volume").
- **A tip's drop.** A drop hangs from a tip by the tension round the tip's wetted rim and falls when it weighs what
  that holds, less what stays on the tip: `m g = r γ / F(x)`, `x = r / V^(1/3)`, `F = 0.14782 + 0.27896 x − 0.166
  x²` (Tate's law with Harkins and Brown's correction as Lando and Oakley fitted it; `1 / 2π` would be Tate's own).
  Water from a stalagmometer's 5.14 mm end: 74.4 mg, 0.62 of Tate's (measured: 74.36). A burette's tip: a
  twentieth of a millilitre. A tip wider than the fit reaches (a rod's flat end) lets fall the drop of the widest
  it covers, 0.22 mL of water: what hangs under a wide wet face is as large as the liquid's own length lets it
  be. By the liquid's tension and density as they are: a spirit's drop is under half of water's.
  **A pouring lip is no such face** (the user's look, 2026-12-04: the drops at the rim "look huge, much larger
  than the ones created by the stream separating into beads"): its liquid comes over a wet edge and has no rim to
  hang from; the neck its drop leaves by is the liquid's own, its capillary length `sqrt(γ / ρg)` (water 2.7 mm),
  and the drop that rim gives by the same law is 0.07 mL of water. That rim is chosen, not measured: no source
  was read for a drop leaving a beaker's lip.
- **Dripping, or a stream.** A tip of inside diameter D and outside D_o lets its liquid go as drops until the liquid
  leaves faster than its own free end is drawn back: at the Weber number `ρ V² D / γ = 4 (Bo_o / Bo) [1 + K Bo_o Bo −
  sqrt((1 + K Bo_o Bo)² − 1)]²`, `Bo = sqrt(ρ g D² / 2γ)` (Clanet and Lasheras; `K = 0.37`): `4 D_o / D` for a fine
  tip, less for a wide one. A burette's tip goes over at 0.44 mL/s of water.
- **A stream's length.** A stream runs `L = 12 D sqrt(We) (1 + 3 sqrt(We) / Re)` before it breaks (Weber's length;
  12 for most streams, Lienhard and Day's water 11.5), a viscous liquid's further; beyond it it is drops, each one
  wavelength of the thread's fastest disturbance (Rayleigh: `ka = 0.697`, 9.02 radii long), 1.89 of the thread's
  radius.
- **The air between: one account of all that leaves** (`Lab::Impl::aired`, `lab/stream.hpp`; the user, 2026-12-04:
  "a single generalized model of pouring simulation, with no fallbacks and shortcuts at any code path"; "the flow
  input should not affect a liquid section which is far from the lip"). An outlet's tip (a burette's, a pipette's,
  a funnel's stem), an upside-down vessel's mouth and a held vessel's pouring lip let their liquid go by a law (§13:
  the tap's orifice under its head; the lip's weir). What the law passes **leaves** its vessel, is **in the air**
  for its fall, and **lands**: three places, and it is in one of them at a time.
  - **Owed, then a drop; or a stream.** While the law passes less than the tip's stream's rate, what it passes is
    owed to a drop that has not left (it hangs at a tip of glass, or stands out over a lip: its vessel's still);
    when that comes to a drop's volume the drop leaves, whole. At the stream's rate and over it, all the law passes
    leaves as it is passed, and what was owed with it. A tip's rim, where its drop hangs, is its bore and a
    millimetre of glass each side (a design number: a burette's tip some 3 mm across, a drop of 0.043 mL of water;
    a funnel's stem's 0.13 mL); a lip's is its liquid's capillary length (above: 0.07 mL of water), and it streams
    from 1.7 mL/s or so. What is owed at a lip and no longer passed (its liquid under the lip again) is drawn back
    behind it within a fifth of a second (`LIP_BACK_S`); at a tip what hangs, hangs. **A lip holds a film**: where
    its law would pass less than a drop in a second (`LIP_HOLDS_S`), nothing leaves; so thin a film is stuck there
    by its tension, as a dry lip holds a puddle's thickness back, and it lets go again as that does. So a pour
    ends: the last of it is some drops, and then a residue that stays.
  - **In the air** (`Item::aloft`): what has left and not landed, in the order it left: each **length** of a stream
    (what left from one moment to another: no longer than a 120th of a second, nor going on once the rate or the
    lip's head is a tenth off what it began with), each **drop** (left at one moment), a powder's stream the same;
    with its volume, how long each bit of it takes to land, and how it left (a lip's head and turn, a drop's speed).
    Its matter is in a cell of its own, the **air between** (`<vessel>~aloft`, made when first something leaves a
    vessel so; a cell its liquid only passes through, §6): it goes there down a drain in the step it leaves, with
    its enthalpy and what it carries, and from there down a drain into the vessel under it in the step it lands.
    The vessel it left holds it no more (its level, its mass and its lip's law are of what is in it), and the vessel
    under it not yet (its level, its mass and its chemistry wait for it).
  - **Its fall** (`lab/stream.hpp`: one model, the lab's for when a bit lands and the screen's for where it is).
    A stream leaves a lip as an ellipse as deep as the mouth is wet and as thick as the liquid stands over the lip,
    at the speed of what runs over that section (no more than its head gives it); it goes on the way it leaves, round
    a shoulder as tight as that speed makes it (`v² / g`; no tighter than the stream is thick), and straight down;
    its speed along that path is that of its fall from where it left (`v² = v0² + 2 g h`). A tip's leaves straight
    down at the speed its bore gives it. Each bit lands when it has come as far along its path as the liquid under
    it is (the vessel's level there, a lip a centimetre over its mouth): some tenths of a second.
  - **Landing**: of each length the share whose fall ends within the step lands in it; a drop lands whole. When
    the last of what is in the air lands, all that the air's cell holds goes with it (nothing is left there by
    rounding). A step longer than a fall lets go and lands within itself; a hundred times shorter, the same amounts
    a hundred times finer: at any speed of the clock the same pour.
  - **A pour ended, an outlet taken off, with liquid in the air**: the vessel is its own again at once; what is in
    the air lands where it was going (that vessel gone: on the tray).
  - Not through the air: **a script's pour** (`pour {from, to, ml}`: an amount moved at the vessel's own rate
    within its command; no frame of it is ever on the screen), and a filter crucible's frit, which has no tip over
    the liquid under it. They are as they were.
  - Saved (an item's `air`: what is owed, what is aloft, its cell and drains) and digested; a lab in which nothing
    ever left through the air saves and digests as before.

**Over the brim** (Stage 264; `lab/surface.hpp`, `lab/rivulet.hpp`, `docs/TDD_264_OVER_THE_BRIM.md`; R-LIQ-4; asked
for by the user, 2026-12-03: "a thin layer holds above the brim, a low arc; when tension fails, a thin coat runs down
the outside until it joins a liquid, or gathers at the vessel's bottom and pours or drips to the next surface"; the
user's choices, 2026-12-06: one rivulet, not a sheet; the tray's puddles a stage of their own, 265).
- **The brim's hold.** An upright open vessel's liquid may stand over its brim. Its edge is pinned at the brim's
  outer edge, where the glass turns down through a right angle, and stays pinned while the surface leaves the brim
  at no more than `θ + 90°` (Gibbs' inequality at an edge; Oliver, Huh and Mason 1977), `θ` its angle with the
  wetted glass. Laplace's first integral (above) then lets the middle stand `h = l sqrt(2 (1 + sin θ))` over the
  brim: water on clean glass 3.9 mm. The volume so held over a mouth of radius `R` is the least of two shapes, each
  the hold of one size of mouth: a wide mouth's, `π R² h` less the edge's `2π R l² cos θ` (the area under an edge
  that leaves at `θ + 90°`: its weight is the tension's pull, `ρ g A = γ sin ψ`); and a narrow one's, the cap of a
  sphere meeting the brim at that angle, no taller than `h`. A 250 mL beaker holds some 13 mL of water over its
  brim; a test tube a third of a millilitre. Of the liquid it holds, at its temperature, as the surface's law has it everywhere.
  A vessel turned holds what its lip's law holds (a puddle's thickness, Stage 172): its hold falls with its
  turn to that, `cos² turn` of the way, no step.
- **In the kernel** (§6 Overflow): a rigid open cell holds up to its volume and its **brim** (`CellMeta::brim`,
  m³, set by the lab before each step: the hold of the liquid it has); a column, its column's volume and its top's.
  What is past that spills to the cell's own **spill** (`CellMeta::spill_to`: its vessel's coat), or the world's
  where it has none. V2 holds a rigid cell to its volume and its brim.
- **Where it lets go.** What passes the hold runs over an upright vessel's brim on the screen's right (a design
  choice; a beaker's spout and a turned vessel's low side, where a real one lets go first, are planned). From there
  it runs down the outside as **one rivulet**, along the glass's outside profile, to the outside's lowest place.
  The brim lets go as a lip at no tilt does (the user, 2026-12-07; Drops, above): its rim the liquid's own length,
  its drop Tate's there (water: 0.079 mL), and the rate its drops become a stream at Clanet and Lasheras' (water:
  1.7 mL/s). Slower (a mean over the last quarter second, a design number), what comes over gathers on the brim's
  outer edge and leaves it a whole drop at a time, each a **bead** down the wall; faster, a rivulet, which takes with
  it what had gathered. **No drop waits on a rim** (the user, 2026-12-08): one gathering on a brim, or over a pouring
  lip, leaves once it is whole or once it has gathered for 10 s (a design number, the user's: "at most 10 seconds
  between drops, regardless of the flow"), whatever it is then. A trickle drips small drops 10 s apart, then whole
  ones closer and closer as it quickens, then runs as a rivulet. (A lip's hold stops its drip before it is that slow;
  a tip's drop, a burette's, hangs as it is.)
- **The rivulet** (`lab/rivulet.hpp`). A thin stream on a wall at `α` from the level is a section of a parabola,
  half as wide as `a`, as deep in the middle as `β a / 2`, `β` its angle with the dry glass: it carries `Q = 4 ρ g
  sin α β³ a⁴ / (105 μ)` (Duffy and Moffatt's, the small-flux limit at any slope; Wilson and Duffy's restatement). So its width at each place is the flow's, its liquid's and the wall's slope's; its
  mean speed `Q / A`, `A = (2/3) β a²`, but no faster than a fall from the brim would bring it (the law has no
  inertia), coming over at 0.14 m/s (a design number). A bead runs at the slowest rivulet's speed, so nothing jumps
  as one becomes the other. (Stage 265, the user 2026-12-08: "one continuous rivulet") **What is on its way** is
  kept along it, 32 equal lengths of it and where its front has come to: while liquid comes over it is one rivulet
  from its brim to its front, however its rate goes. A change of rate is a change of its section that runs down it
  (a kinematic wave: a section of area `A` carries the law's `Q(A)` at the way's mean slope, each length passing on
  to the next what that carries, no faster than the fall's mean speed nor slower than a bead's, so a tail drains);
  its front runs into the dry way at the speed of what is behind it. What comes over a step stands over its brim and
  goes onto the way at `1 − e^(−t/0.05 s)` of it in `t` (the brim's own hold: the lab lets liquid over a step at a time,
  unevenly as a hand's pour lands; 0.05 s a design number), evenly through a step. A stop is a tail that thins from
  its brim down as the rest runs on. Beads only onto a dry wall: what comes over slowly onto a wet one runs down the
  rivulet that is there.
  A liquid that wets glass wholly has no `β`: its rivulet is taken at `β` no less than 5° (a design number); one as
  wide as the wall is round is the wall's sheet (it is no wider). What runs down is **on the wall**: its matter in
  the vessel's coat (`<vessel>~coat`, made the first time it lets go; a cell its liquid passes through, like the air
  between), the beads' as the air's are (each a length, its run down the wall its fall), the rivulet's its way's.
- **Where it ends: the first surface under it.** A vessel stood in a bath: the rivulet runs into the bath's liquid
  where it meets it. A vessel on the bench: it runs onto the bench, the tray's (Stage 265 draws it as puddles). A
  vessel stood on another (a funnel in a flask's neck): into that one. A vessel held up (on a burner's gauze, a
  stand, a balance's pan raised over the bench): it gathers at its foot, the lowest of its outside, and leaves it as
  a lip's liquid leaves (the drops and streams above, from a rim the liquid's own length), onto what is under it, or
  the tray. Where it ends is the vessel's place now: one moved with liquid on its wall takes it with it. (Stage 265)
  A vessel on the bench stands a square over the floor: it is held up by that much more, and what reaches its foot
  falls to the floor the same way. A drop at a foot leaves 10 s after it began at most, whole or not, more coming or
  not, as at a lip; one set down from over something lets what hung at its foot run on with the rest. Seen (the
  user, 2026-12-08: "connected at the local minimum the rivulet found ... vertical from there ... The seam ...
  invisible"): held up, the rivulet's way goes on from its foot straight down to what is under it, and what leaves
  the foot as a stream is one body with the rivulet that reaches it, one stream's law along both (the rivulet's
  section to its foot, a falling stream's from there).
- **Seen** (§12): the rivulet on the outside wall at its width (no thinner than anything is drawn, §12.3), one
  body with its vessel's surface, as a lip's stream is: from under the surface, over the brim's top as high as it is
  thick, round its outer edge and down the outside to where it ends, one path (Stage 265, the user: "a direct
  continuation with the stream, they should not be separate paths, but segments/sections of the same path"): held up,
  on from its foot straight down to what is under it. The rivulet is one body along it, from its brim (from under the
  surface while liquid comes over) to its front at the frame's time, its section along it its way's (its width the
  law's for what each length carries, the rest its depth; its front's length no thicker than the one behind it or
  what the brim's rate carries); reaching its foot while a stream leaves it, the same body on down as far as that
  stream has fallen; what leaves the foot after, the same path's stretches. In the picture's plane, at the vessel's
  right silhouette. Its path is laid about the brim's rate (its mean over the last quarter second) or its way's mean
  section, weighed by section, where that is more, so as the rate changes it moves a little a frame. A bead
  as a drop on the wall, what gathers toward the next as a drop on the brim's edge, on its way round from the front
  to the rivulet's way (a quarter turn, as far as the more of its share of 10 s and of a whole drop); at a raised foot, a
  lip's stream (thinning and speeding as it falls) or drops, straight down. A stream poured into a full vessel lands
  at its brim's height at most, where its surface is drawn. It comes and goes at width nothing: the first liquid over
  the brim widens it from zero, and the last that runs down narrows it to zero (R-LIQ-8). Planned: the liquid over
  the brim as the surface's shape over the mouth, its middle level and its edge the law's arc down to the brim's
  outer edge (the pass draws a vessel's liquid inside its glass alone: TDD_264 Open); a turned vessel's rivulet.
- **Kept.** Every quantum is in the vessel, on its wall, in the air or where it landed (M1, E1); the vessel holds
  its own and its brim's (V2), a column's top too (L1); nothing jumps as a vessel fills past its brim or turns
  (H3). Saved (the cell's `brim` and `spill_to`, the vessel's `coat`) and digested; a lab
  in which nothing ever went over a brim saves and digests as before.

**The floor and its puddles** (Stage 265; `docs/TDD_265_PUDDLES.md`; R-LIQ-4; asked for by the user, 2026-12-08:
"The puddles should appear at lab 'floor' ... one grid square above [the bottom of the screen] ... Items may not be
placed below that point, it's the lowest point of the lab. The floor itself should be a solid thing ... distinct from
the walls"; puddles "as if they are ... vessels of their own ... They should still merge upon contact").
- **The floor** is the bench's top: a solid plate across the bench, its top one square over the grid's bottom (the
  bottom row is the plate's), the lowest place of the lab. Everything standing on the bench stands on it; nothing is
  placed under it (a footprint's bottom row is the plate's, as the stand's room under a vessel's foot always was).
  Seen: a solid of its own (a grey metal plate, darker than the walls and unruled), in the optical pass as any
  opaque body. Its top is the top of the grid's line there (a line is a pixel's strip over its square's edge), so the
  wall is white right over the floor's edge and a puddle's colour is seen against it (the user's third look); every
  foot stands on its line's top so, a pixel of the layout over its square's edge.
- **A puddle is a cell of its own**, made where liquid first lands on the floor (a vessel's coat cell's way, Stage
  264): its own matter, its temperature, its reactions, its heat to the plate under it (100 W/m²K over its area, a
  design number), and its evaporation to the room's air.
- **A puddle evaporates** (Stage 350; `docs/TDD_350_PUDDLES_DRY.md`; the user's choice, 2026-12-09). A puddle
  has no air of its own: what leaves it goes to the room's air at a sessile drop's rate, diffusion through still air
  (Hu and Larson 2002, J. Phys. Chem. B 106, 1334, their eq. 19). For each species of its liquid with a vapour, and
  each gas dissolved in it (a fast change of phase in the table, liquid or dissolved to gas, one to one):
  `ṅ = π R D (c_s − c_∞) (0.27 θ² + 1.30)` mol/s. Here:
  - R is the puddle's radius;
  - θ is the angle of the cap with the puddle's radius and thickness, `2 atan(h/R)`: a drop's own angle while it is
    a cap, near nothing for a pancake, where the law is the flat disc's `4 R D Δc`; held to π/2, the law's range;
  - D is the vapour's diffusivity in air (the table's) at the mean of the puddle's and the air's temperatures;
  - c_s is the vapour's concentration over the liquid at the puddle's temperature: its activity in the liquid times
    its pure liquid's vapour pressure, both the table's, as the fast equilibrium has them;
  - c_∞ is the vapour's concentration in the room's air.

  Water evaporates from a puddle into air under 100 % humidity; it condenses onto one colder than the air's dew point,
  or onto salt water whose activity is under the air's humidity, by the same law (c_s under c_∞). As each step
  begins, the rate at its start times its length (Stage 213), in whole quanta, no more than is there, moves as gas
  alone through the puddle's own edge to the room's air: going, made gas in the puddle by its change of phase;
  coming, made liquid in it by its change run back. The puddle pays the heat of the change of phase, up to a fifth of
  what a step may change a temperature by; the room's air the rest. The plate under it holds it where what it conducts
  in pays that heat, and a step longer than the puddle's own time takes its rate at the mean of its way there. A
  puddle left with no liquid keeps its solids (a residue, its cell kept); one with nothing at all is free. Water at 25 °C
  in a room at 45 %: a 10 mL puddle (8.7 cm across at its 1.7 mm) loses about 0.2 mL an hour; a drop of a hundredth of
  a millilitre (a cap 5 mm across) is gone in about an hour. Still air is a simplification (§20): a real room's draughts and the
  puddle's own convection evaporate a centimetres-wide puddle faster.
  What lands on the floor lands in the puddle under the place it lands at, or makes one there: a rivulet's end at a
  vessel's foot (at its right silhouette), what falls from a raised vessel's foot, what was in the air when the
  vessel under it was taken away (under where it was), a burst vessel's contents (under it), and a cell's spill with
  no place of its own (the floor's middle). The world's spill (the tray, §6) is what is left when there is no floor
  to land on.
- **Its shape: a pancake** (§11 Surface, Stage 165's pool): as thick as its liquid's puddle, `2 l sin(θ/2)` (water:
  1.7 mm), its rim the law's arc, round, its volume what it holds; the floor wets as dry glass does (its angle the
  liquid's on dry glass: a design choice, TDD_265 Open). At its true size (decision 2 of the liquids' track): a water
  puddle is a pixel thick at the bench's zoom, four at 4x. Seen (the user, 2026-12-08: "as a vessel's pool"): a flat
  slab its thickness all across, closed at its rim, no thinner than 1.1 px.
- **Two puddles that touch merge at once**: all of one moves into the other (one `transfer`), at the centre their
  volumes weigh to, and the emptied cell is free for the next puddle. Their matter meets as it would (a reaction runs
  from that step). A bench holds at most 16 puddles (a design number); one more joins the nearest instead.
- **A merge is drawn as it happens** (the user, 2026-12-08: "the merger should animate them from two separate puddle
  shapes into one puddle shapes, interpolating their colors"): the lab keeps what each was (its centre, its size,
  what it was made of) and when they merged; for 0.5 s of the lab's time (a design number) each is drawn moving from
  its own place and size to the merged one's, made of a share of its own matter and of the merged puddle's that goes
  over to the merged one's (so its colour goes over as its concentrations do), a closed form of the time since the
  merge; at its end, one puddle. Nothing jumps at any speed of the clock (R-LIQ-8).
- **Kept.** Every quantum is in a vessel, on its wall, in the air, in a puddle or in the tray (M1, E1); a merge moves
  every quantum and no energy is made (M1, E1). Saved (each puddle's cell, place, and recent merges) and digested; a
  lab in which nothing ever reached the floor saves and digests as before.

**Boiling's bubbles** (Stage 45; `lab/bubbles.hpp`, `docs/TDD_45_BUBBLES.md`; asked for by the user, 2026-11-24).
A liquid heated from below is unstable: its warm bottom rises, and natural convection keeps the bulk within a
little of one temperature (one cell, §5). What is not uniform is a thin boundary layer against the hot floor,
which can stand above the boiling point while the bulk is well below it. Bubbles start there, rise, and give
their heat to a bulk cooler than their own boiling point until they are gone, or reach the surface.
- **Derived, not state.** A bubble lives a tenth of a second and temperatures change over minutes, so each
  step's bubbles follow from the heat the floor took from a burner (the edge's flow, §13.6), the bulk's
  temperature, the liquid's depth and its water's activity. Where the heat goes is the same either way: the
  burner's heat is the bulk's, whether a bubble carried it or convection did. Nothing is conserved by them,
  and nothing changes in the world or its digest.
- **The floor.** Its heat is shared between natural convection (Raithby and Hollands, the length A/P) and
  nucleate boiling (Rohsenow) where it is hot enough to boil: where the floor's largest cavity (glass: 3.5 µm)
  holds a nucleus, 2σ/r = a_w p_sat(T) − p, at the floor's pressure, the room's plus the liquid's weight (its
  boiling point 0.3 K higher under 10 cm of water).
- **A bubble** leaves the floor at Fritz's size (2.3 mm), rises at its terminal speed (Baz-Rodríguez), and where
  the bulk is under the boiling point at its height gives it its latent heat (Chen and Mayinger), shrinking. It
  is gone at a twentieth of its size: a third of a millimetre up in cold water, a centimetre or two a kelvin
  under the boil. At the boil they reach the surface, still shrinking a little low down, where the floor's
  boiling point is the higher.
- **Seen.** The bubbles are a haze in the liquid, from the floor up to where they end. They are a **scatter
  medium** of the optics (`data/optics/media.json`'s scatterers, `bubbles`): a single-scattering albedo at each
  wavelength (1: they absorb nothing), an extinction efficiency (2) and an asymmetry (0.85). Their haze's
  extinction is the efficiency times their cross-section a cubic metre, times 1 − g (they scatter mostly
  forward), falling as (1 − z / end)^p, p keeping its integral up the column; what it turns back is their
  albedo, a row of the vessel's spectra (§12.2).
  A reaction's gas (§9's malachite) rises as bubbles of Fritz's size to the surface, the same at every height.
  A body's vec4 6 holds them (§12.2).
- **Bubbles as a texture** (Stage 233, `docs/TDD_233_BUBBLE_TEXTURE.md`; R-LIQ-5, R-LIQ-8). The haze's extinction is
  drawn as the bubbles that make it: a weight with mean one multiplies each source's (the floor's steam, a reaction's
  gas, the plume about an electrode), so the extinction's mean is the state's and an instrument reads what it read.
  - **The animation's phase**: the lab's simulated seconds at the frame's clock (as what is in the air, Stage 208),
    wrapped at 64 s. A frame's setting, never state: no save, digest or record holds it; negative, nothing is drawn
    moving (every picture as before).
  - **A lattice fixed in the vessel**: lanes 0.5 cm wide across it from its axis; on each, slots of birth time of
    1/128 s, each with up to six bubbles. A slot's bubbles on average are the floor's births under its lane, n u times
    its width times the chord through the vessel's round section at the bubble's own place across, 2 √(R² − x²) (n the
    bubbles a cubic centimetre where they are born, u their rise): they fill the vessel's volume, so more are seen
    through its middle than at its sides, and a bubble is the same from every pixel and ray that asks of its place;
    its j-th bubble, its hash h, is there where that share passes j + h, and grows from nothing over a tenth of it. A bubble born at t_b is u (t − t_b) over its source, at a hashed place across its lane, its radius
    the source's (steam's falling as (1 − z / end)^(p / 2), the extinction's profile at a constant count), gone at its
    end or the surface. What a slot holds past six is spread evenly.
  - **At its true size**, as a pixel of width σ sees it: (3 r² / ρ²)(1 − d² / ρ²)² within ρ² = r² + σ², whose integral
    is π r² whatever σ is; the weight is the bubbles' sum over its expectation, closed in the rate (its ease's
    integral a logarithm).
  - **Smooth in every parameter** (decision 6): lanes, slots and hashes never move; a rate, a size or a rise enters only
    the closed form, so a bubble slides or grows as they change, and a falling rate shrinks the last bubbles to nothing.
  - A body's vec4 9 and 10 hold each source's number, radius and rise (§12.3); the pass draws them (§12.2, An animated
    pixel).
- **A settling precipitate, seen** (Stage 316, `docs/TDD_316_FLOCS.md`; §11 A precipitate's flocs). A vessel whose
  solids settle is hazy by height: its held-up solids are drawn at 64 heights from its floor to its level, each a share
  of their mean (`ItemView::held_by_height`, from its zones: none in the bed, the cloud's share between the fronts,
  none over it, each sample its height's mean, so a front moving by a hair moves a sample by a hair; the per-pixel
  source's `held_at`), so a cloud's top sinks and clears over it. Its flocs are drawn falling under the front on the
  bubbles' lattice, as two sources with the rise negative: the number a cubic centimetre, the floc's radius and its fall
  (a body's vec4 11; its w the front). Their clock runs 256 times slower than the bubbles' (a floc falls a millimetre a
  second), and the two sources' copies are half that period apart, each fading to nothing where its clock wraps, so
  their sum's mean is one at every phase and nothing jumps. They are drawn only where they are seen as flocs: a
  cohesive share past half, flocs more than twice their grains. The haze's mean is the state's, as the bubbles' is,
  its fine share's clumped: a floc of D over 2 shades its own disc, `(d/d₀)^(2−D)` of its grains' apart (to a
  hundredth in the exponent), so a cloud thins as it clumps. Its sludge is drawn as bulky as it lies (its
  solids over `bed_share / 0.5`, its liquid in its pores), sinking as it packs, and level across the floor (the sixth
  look: it rained onto the whole floor, and flows), its top the bed's front, the cloud resting on it.
- **A thin haze and a wet powder** (Stage 457, `docs/TDD_457_THIN_HAZE.md`; T-LIQ-19). A haze's light is Kubelka and
  Munk's two fluxes over its depth (the per-pixel source's `diffused`): its grains' deep reflectance r (their row) gives
  s = (1 − r)/(1 + r), K/S = 2s²/(1 − s²) and S X = τ′(1 − s²); the slab lit by the room from both sides takes in
  A = 1 − R − T of the diffuse light it meets (1 − e^(−2τ′)), and the pixel's line, meeting `haze` = 1 − e^(−τ′),
  sends on the room's light of it but that share: haze (1 − A/(1 − e^(−2τ′))). Deep, r (as before); thin, haze (1 − s²),
  paler; a white haze (bubbles) as before. Its depth τ′ is its grains' Mie extinction at 550 nm in the liquid, less
  what they throw forward (δ-scaled: Q_ext − g Q_sca, to a thousandth), where their index is sourced (`data/grains.json`;
  else the efficiency of 2, as before). A powder under a liquid is darker: its grains absorb as dry, and scatter
  Q_sca(1 − g) by Mie against the liquid's index (`lab/mie.hpp`, Bohren and Huffman's series), so s_wet² = s²/(s² +
  (1 − s²) t_liquid/t_air) (`mie::wet_reflectance`), each solid's share of the row remixed by mass; a metal's and a
  solid's of no index stay as their rows. A row placed by eye as its precipitate is seen in water (`grains.json`'s
  `placed_in`: copper hydroxide's, iron(II) hydroxide's, brochantite's) goes from water's index to what lies around it
  by the same law: as placed under water, paler dry. A grain over a millimetre scatters as one of a millimetre (Stage
  502, `mie::RAYS_UM`): light goes through it as rays, and what its surface turns aside over its shadow no longer
  follows its size, where the series has as many terms as the size parameter (a 4 mm crystal's, 35,000); what it takes
  in and what turns light aside within it are its own size's.
- **Wet powders as measured** (Stage 490, `docs/TDD_490_WET_POWDERS.md`; T-LIQ-19). A grain turns aside its surface's
  light (Mie against what lies around it) and its inner scatterers' (`grains.json`'s `inner`: a freezer's ice's air
  bubbles, 0.2 % of it, 43 µm, Mie as Mullen and Warren's bubbly ice, k_sca = 1.5 V_f / r), the same in air and under
  a liquid. Where a solid's absorption index is sourced (`grains.json`'s `absorption`: ice's, Warren and Brandt's), its
  grains' deep reflectance is their own, s² = Q_abs / (Q_abs + t), Q_abs a large weakly absorbing sphere's, α (2D/3)
  m²(1 − (1 − 1/m²)^(3/2)), not its row's: crushed ice white and faintly blue in air (0.99 at 450 nm, 0.83 at 700),
  paler under water than its row made it. A bed of grains (packed as a heap, a sludge at its share) turns aside 1.5 φ
  t / D a centimetre; where that is under e^(−16) within a millimetre in its liquid or in air, the bed is seen through:
  no sediment to a ray, but a haze of its grains along the line of sight's chord through its heap (`bed_depth`),
  wet under its liquid's level, dry over it; a bed whose pores its liquid does not fill is wet to the level the
  liquid fills them to (its capillary fringe within it: a vessel does not drain), dry over it. Crushed ice
  in its meltwater all but vanishes, a faint haze; out of it, white. Every bed past it (every precipitate's) is
  opaque, as before.
- **A sediment as strata** (Stage 473, `docs/TDD_473_SEDIMENT_STRATA.md`; T-LIQ-20; the user's scope, 2026-12-14:
  shapes first, one colour for the whole). What lies is a pile its own size: at its slope s its base is no wider than
  its height over s (a spatula's dose a small cone at its repose where it landed, not one as wide as the floor),
  clipped by the walls once it reaches them, its apex where it arrived along the level's line (`contents::lying`'s
  `apex`, −1 to 1 of the room its base leaves). A vessel keeps what lies as the deposits it arrived in, from its floor
  up (`Item::strata`, saved, not digested: each its solids' volume, the place it fell at, its slope, and whether it
  rained): a tip lands at a point (`Item::point`, until it lies) where the vessel is dry or the grains are coarse
  (they fall as a clump); what a cloud lets down rains over the floor (level where its grains floc, a sludge; at
  their repose where not); in a liquid holding nothing up, what grows where it lies thickens the top deposit; what a
  bench sets out is a heap at the middle. What leaves (dissolved, scooped, lifted by a stirrer) leaves from the top
  down; like neighbours are one (two points at their volumes' mean place), and past eight the two neighbours least between
  them are one, as the greater lies (Stage 482; at Stage 473 the lowest two, level) (`ItemView::strata`). Upright, the heap stands on what lies level under it (a vessel body's `MORE`
  w, the level's height). Tea leaves (Einstein 1926): while a liquid spins down with no stirrer on, what
  lies with a slope on top is carried to the middle (a point moved toward it, rain gathered into a mound there) a
  share of itself a turn of the liquid (its speed a solid body's from its swirl's energy); a sludge stays level.
- **What floats** (Stage 485, `docs/TDD_485_FLOATING_AND_BANDING.md`; T-SEP-11). What lies of a vessel's solids off its
  floor (§6 Floating and banding) is drawn where it lies: a cream or floating beads hang under their liquid's surface, a
  bed on a denser liquid lies on that boundary, each a level slab as thick as its solids stand with their gaps, coloured
  by its own solids as a stratum is. Light that comes to one ends in it. At most four a vessel (the thickest). A
  column's boundaries stand where its liquids' do: each band's share is its solution's volume, its solutes' with it, and
  what floats or lies in it. Its
  sediment's strata hold what rests on its floor alone, and a hand's pour takes a cream with the liquid it floats on
  before what lies under it (§4.3 `Edge::carried_of`: each solid at its own share).
  - **A pile its liquid cannot bear** stands on the floor. A liquid bears a pile once it fills the pores of what sinks
    into it: its solids' volume times (their density less what is over them) / (the liquid's less that), times (1 −
    packing) / packing. With less of it than that down to the floor the pile is the floor's, its underside coming down
    to it without a jump: 110 g of crushed ice stands on a beaker's floor in 100 g of water, and floats in 120.
- **A sediment's strata coloured** (Stage 476, `docs/TDD_476_STRATA_COLOURS.md`; T-LIQ-20 part 2; the user's choices,
  2026-12-14: picture only, bands by height). Each deposit holds its own solids (`Item::Stratum::solids`, each
  species' volume; saved, not digested): what newly lies is made of what was held up; a solid that leaves (dissolved,
  reacted) leaves the deposits holding it from the top; where nothing is held up, a solid made from another lies where
  that one was (a change in place). Drawn, the level's deposits are bands by height, each its own solids' colour
  (mixed as a vessel's are, wet under its liquid), its top the level that holds its bulk and every band's under it, in
  the room at any turn; a rain that buried the pile hides what it buried of it (Stage 500; mixed in it before); the pile its points' colour. A ray that
  ends in the sediment takes the colour of the band, or the pile, it ended in, in the pass and in the truth alike. The
  lab's pour takes the vessel's mix as before (but Stage 482's).
  - **What is held up its own colour** (Stage 487, `docs/TDD_487_CLOUD_COLOUR.md`; the user's choice, 2026-12-14):
    the haze and the flocs are each solid's amount less what the deposits hold of it, mixed and coloured as a deposit
    is; a layer none of it the sediment takes that colour, in the pass and the truth alike. A cloud of the whole's mix
    is drawn as before. Copper hydroxide's blue cloud over a black heap of copper oxide is blue, not grey.
- **A sediment poured from its top, settled graded** (Stage 482, `docs/TDD_482_SEDIMENT_STRATA.md`; T-LIQ-20 part 3;
  the user's choices, 2026-12-14: graded by fall speed, one cell with the strata following it). A hand's pour runs a
  sediment of more than one solid from its top deposit down: its drain takes each solid by itself up to what the top
  deposit holds of it (`Edge::solids_from`, `World::set_drain_from`, §4.3: of each solid at most what the cell holds,
  none given every solid at its share as before), so malachite tipped on copper oxide leaves before the oxide does,
  dry or under water (after the water, Stage 475's order). What settles out of a liquid is graded: each step's arrival
  is made of what is held up by each solid's flux, its volume held up times its own fall (its grains' where they do not
  stick, its flocs' where they do; a lump at once), one that runs out leaving the rest to the others; so coarse copper
  oxide stirred up with fine malachite lies under it. Two deposits of the same solids are one while each solid's share
  of them is within a quarter of the other's. A sediment of one solid pours, settles and lies as before.
- **Each deposit its own packing** (Stage 500, `docs/TDD_500_EACH_DEPOSIT.md`; T-LIQ-20 part 4; the user's ask,
  2026-12-15). Where a vessel holds grains of more than one kind (more than one solid that sinks, or one whose deposits
  are more than twice another's width), each deposit has its own share of its bulk and its own grains (`Item::Stratum::share`,
  `Solid::grains`; saved, not digested). It comes to lie at its own gel point: `f` of its volume flocs at theirs, the
  rest whole grains among them, `1 / ((1 − f) + f / gel)`, a heap's packing at most; a cloud that filled its flocs'
  network lies at the share it had. A sludge's deposits that lie
  on one another pack as one sludge: what any gives up leaves through those over it, so each drains by its own grains'
  mesh (the flocs' Darcy flow) over the height of them all, and a sludge kept as several deposits packs as it would as
  one. What lies packed on them presses them: the liquid is driven by its weight and theirs, so a loaded sludge packs
  sooner. A heap of grains stays at a heap's packing. The bed's share (`bed_share`, digested) is theirs by bulk. A deposit's grains keep
  their number as they dissolve; a tip's are its own until it lands (`Item::tipped`). **The cloud clumps, falls, gels
  and shades by its own grains**, what is held up less what lies (a turbidity sensor reads those too); what a stirrer
  must lift is all of it. Drawn, each deposit is at its own bulk: a heap of grains stands while a sludge rises about it,
  and what the sludge buries of it is hidden behind it (but where a heap is as wide as its vessel: there it lies against
  the glass, a band under the sludge's); each part's colour is by its own grains. Of one kind of grain, all is as
  before, to the bit.
- **Read**: the readout and the debug panel say where the bubbles end and how hot the floor is; a monitor
  reads `bubbles_cm` (§13.3).
- **B1** (§18) holds the bubbles to the liquid and to the heat the floor took.

**Steam over a mouth** (Stage 369; `lab/cloud.hpp`, `docs/TDD_369_STEAM.md`; R-LIQ-7, R-LIQ-8; asked for by the
user, 2026-12-03, its scope 2026-12-09: steam, the cloud general, fumes and smoke the next stages). What an open
mouth sends out rises over it and, where it is a vapour that the room's air takes past saturation, is seen as a fog.
Derived from the state, never state: no save, digest or record holds it.
- **What is sent out** (`ItemView::cloud`): each gas by the step's own law at the mouth (§6, Stage 50 and 111: D c G
  and the buoyant exchange, times its fractions' difference, the rate the step's relaxation starts at) and what the
  last step's settling drove out (a boil's steam, as the vessel's gas is mixed); a gas whose liquid the table has (the
  same atoms) is a vapour; the heat the gases carry over the room's and how much lighter they are than as much of
  the room's air. Through a stopper's bore, from the bore; a mouth on anything but the room sends nothing.
- **The heat it rises by** (the user, 2026-12-10: "an infinite vertical cone ... use energy to quantify the effect and
  its movement upwards"): one plume for all the heat that rises over the mouth, `lab::plume`'s (§12.5 Heat shimmer,
  Heskestad's Gaussian plume, its heat the same through every height, so the higher, the wider, slower and cooler).
  Its heat: the heater's gas past the vessel (a Bunsen's methane, or a spirit burner's ethanol, burnt with the air it
  takes: its heat, its moles, the water it made), and the mouth's gases' heat and lightness, or water's measured
  buoyancy where it is more (β = 5.3, B = βgṁ: the latent heat its condensation releases; Fourcade et al. 2026). What
  rises is the mouth's gas and the heater's mixed; its share on the axis is what is sent a second over the plume's flux
  by its own profiles, no more than one; its rise the plume's speed. Over a burning Bunsen its hot gas keeps the
  mixture over saturation everywhere: no fog until it is shut; a beaker off its burner steams.
- **The mixing line**: a share s of what rises in the room's air lies on a straight line in temperature and in each
  vapour's fraction (the room's own humidity, §13). Where a vapour passes its saturation (the table's, its
  evaporation's ΔH, ΔS and Δc_p), the excess condenses, its heat warming the mixture back toward saturation (one
  root). The fog's droplets grow one on each of the room's air's condensation nuclei (6.4e9 a cubic metre, the share
  1 − s of the mixture that is the room's air), the water condensed shared among them (Fourcade et al.'s scaling),
  extinction efficiency 2: Q π r² n a metre. A pure steam plume's cloud goes as Fourcade et al.'s ṁ^(2/5), 0.63 of
  their measured length (§20).
- **Its picture**: a line of sight at a height sees the plume's Gaussian width times one function of the share on its
  nearest point, tabulated once for the source; a grid of these columns over the cloud's box, as a flame's field
  (§12.5), across its whole width, its rows the closer the nearer the mouth. Its box ends where a line of sight's
  optical depth at its puffs' most falls under a thousandth (what the eye cannot tell from none).
- **Its puffs**: the share on the axis fluctuates about its mean by 0.4 (its root mean square, Papanicolaou and
  List's), reached over a mouth's diameter, in three harmonics carried up at the axis's speed (the rise's lag a
  closed form) and slanted across, and the plume sways by a quarter of its width; at its mouth's frequency (Cetegen
  and Ahmed's 1.5 / √D, fixed: what is sent never shifts the phase). Each cell's column at 16 phases, its mean and
  first three harmonics kept, so it is drawn as a flame's cycle is (§12.5 "A flame moves"); its mean the cloud at
  rest, which an instrument reads. Each harmonic as far as the grid's rows hold it: one whose phase turns by g
  cycles between rows is faded by e^(−(g/0.12)²), so the puffs show near the mouth and merge into the plume a few
  mouths up (unfaded, a growing box slid its rows through each puff, which swelled and shrank as they passed).
- **Drawn**: a Cone over the box whose column is an optical depth: a haze (1 − e^(−τ)) that turns the room's light
  back by the fog's albedo (`scatterers.fog`, white) and glows with nothing; animated from a pixel's two colours, its
  light a straight line in the haze. The long-wave sees none of it (§20).
- **Smooth in every parameter** (decision 6): the cloud is a continuous function of what is sent, the temperatures
  and the mouth; it grows from nothing as the fog's least share is passed, and shrinks to nothing; its box's edges
  are found to their crossing, not a scan's step. The screen makes it again where `cloud::rounded`'s key moves (each
  flow to 4 % of itself, each fraction to 2 %, each temperature to half a kelvin: at most some 0.006 of haze a make),
  so a pixel keeps its history while it moves by less.
- **In a zoomed view** a cloud goes by its foot's middle, its mouth: by its box's middle, far over the mouth, it went
  in and out of the viewed part as it grew.
- **A coloured gas** (Stage 382, `docs/TDD_382_IODINE.md` §4): a gas the mouth sends that absorbs light (its optics
  `absorb`: iodine's vapour) tints the plume it rises in, whether or not anything condenses. Its fraction in what
  rises over the room's, on the same mixing line; a line of sight's column of the mixture (s P / R T a litre, over the
  plume's Gaussian width, as the fog's) in a second channel of the cloud's grid, and what each mol/L cm of it takes at
  each nm (`Σ ε_i ln 10 x_i`) as the body's gas row: a second Cone over the same box and field, its gas's path a
  layer's `gas_cm` as a headspace's (§12). Its box ends as the fog's, where the optical depth at its most falls under a
  thousandth; a strong absorber is seen high up where the plume is wide, so a tint's rows widen with the height (the
  narrowest straight widening that holds each height's width), its mouth not a cell or two across. What it rises by
  counts the mouth's buoyant exchange whole: as many moles out at the vessel's gas as in at the room's, their heat and
  lightness (counted by the gases sent out on net alone, warm air carrying iodine's heavy vapour sank). A plume that
  sinks is not drawn yet; so that a tint does not appear at once as the balance is passed, a heavy gas's tint is
  weighed by the plume's net buoyancy over its gross, from nothing at the balance.

**A vapour on a cold wall** (Stage 425; `docs/TDD_425_COLD_DEPOSITS.md`; asked for by the user, 2026-12-12, Stage
382's Open "A deposit on a cold surface"). A cell is one temperature; its walls are not (Stage 53's rings). Each
ring's face to a gas (its dry span over the liquid, a dry bare floor) passes heat at its coefficient `h`, and the
gas's vapour by the same flow:

- **Its rate:** `h_m A c (x − x_w)` mol/s, `x` the vapour's fraction of the gas, `x_w` its saturation over its solid
  at the ring's temperature and the gas's pressure, `c` the gas's molar density at the face; `h_m = h / (ρ c_p
  Le^(2/3))`, the heat and mass transfer analogy (Chilton and Colburn; Lienhard eq. 11.73), `Le = α / D`.
- **Over its saturation** the vapour is the ring's solid (a deposit, held by the ring's cell), its enthalpy at the
  gas's temperature the ring's: the latent heat warms the wall. **Under it**, a ring's deposit sublimes back, its
  enthalpy at the ring's temperature taken from the ring. Bare glass takes the first molecule and gives nothing.
- **One law:** a gas's rings relax together (`Simulation::deposit_on_walls`, the Exchange part), so a warm wall's
  deposit goes over to a cold one through the gas between (a still); a beaker's upper walls, cooler than its warm
  air, take crystals; and a flask of ice water resting on its mouth takes them on its floor (Stage 437: its outside
  under the rim faces the beaker's gas there, a cold surface facing down, Raithby and Hollands' disc over the mouth's
  width).
- **Which vapours:** a reaction's data says so (`"walls": true` on a sublimation, one solid to one gas): iodine's
  alone (the user's choice). Every vapour's condensing on cold walls, water's dew among them, liquid or solid, is
  one of the next stages (the user: "generalized condensation should be one of the next stages").
- Invariant WD1 (§18).

**Demo subset:** what lies in a vessel, as above. Crystals nucleate in the bulk cell.
**Status:** Stages 30 to 32 implement it (`docs/TDD_30_CONTENTS.md`, `docs/TDD_32_VORTEX.md`); the rest is specified, after the demo.

## 12. Optics

What the player sees is computed from composition. The renderer is 2D: each vessel is a body of
revolution seen from the side.

**Full design**

- **Spectral textures (§12.1).** Everything with an effect on light (a container's wall, its
  contents, a solid, a label, the wall behind the bench, a light) describes that effect by a
  spectral texture: spectral distributions mixed, point by point, by weights. The format of a
  texture is independent of the effect it is given; the effect is assigned separately.
- **Spectral transport (§12.2).** Each light's energy is cut into bands of equal energy, as the
  display weighs it; each band keeps its exact energy and colour, and carries one point that reads
  everything the light passes through at an exact wavelength. The points move every frame, and
  each pixel averages its frames until its content changes. Energy is never lost, a spectral line
  of any width is a share of a light's energy like any other, and every distribution, whatever
  its effect, is read at the same points. The range is the visible, and the ultraviolet when a
  light or a fluorescent material in the scene needs it.
- **Absorption (Beer-Lambert):** `T(λ) = exp(−D(λ) ℓ)`, where `D` is the pixel's absorption
  coefficient (a texture: for contents, `Σ ε_i(λ) c_i` with concentrations from the live state)
  and `ℓ` the path through the layer at that pixel (for a vessel, the chord through the body of
  revolution). Partial coverage at an edge is `T^coverage`.
- **Absorption spectra:** sums of line shapes (Gaussian and Voigt, in wavenumber, with Doppler and
  pressure broadening for gases), a band-gap edge for solids, and the solvent's own absorption:
  pure water's measured spectrum, weak and rising toward the red, which leaves a beaker clear and
  turns a column of metres blue, with its molecular scattering.
- **Thermal emission:** Planck radiance times emissivity `1 − T(λ)` (Kirchhoff).
- **Scattering:** Rayleigh and Mie extinction by suspended particles and droplets; scattered light
  returns as in-medium haze and as an aura around the medium.
- **Reflection:** spectral diffuse reflectance of solids, powders and printed surfaces under the
  light that reaches them.
- **Refraction:** at each interface the view ray bends by Snell's law using the analytic surface
  normal, with the index `n(λ)` a texture like any other (Cauchy for glass and water; it may vary
  over an object). The scene behind is evaluated again at the displaced point, in the same pass;
  no spectral picture of the scene is stored. Fresnel reflectance gives rim highlights.
  Dispersion: each point bends by the index at its own wavelength, so the colour fringes settle
  over frames like everything else. No ray tracing: one bend per interface, single bounce.
- **Fluorescence:** light absorbed at the excitation wavelengths (the ultraviolet included) is
  re-emitted as a light of its own: the emission line shape, holding the absorbed energy times a
  quantum yield, with its own energy bands.
- **Illumination modes:** daylight (D65), ultraviolet lamp, darkness (emission only). A mode is a
  set of light textures.
- **Spectrum probe** (built in Stage 42 as the spectral viewer's, §13): the full-resolution spectrum
  of a small disc of the screen, computed at 1 nm on the CPU from the same textures, and plotted on
  the viewer's own screen. It reads rays through points uniform over the disc (a nanometre's own
  sequence each, coarse first: every 16th nanometre, then the 8ths between, down to each one) and
  averages them over time, so it settles to the disc's own uniform integral (`O19`); it starts again
  where the disc moves or what it looks through changes, as a pixel's history does.
- **Exposure** (Stage 90, `docs/TDD_90_EXPOSURE.md`; the user's proposal, 2026-11-28): the eye adapting as a pupil
  does. Each frame a meter on the GPU sums each pixel's light (a body's history, the wall's own where none is; its
  luminance, in shares of the room's white) over 16 x 9 blocks of 120 x 120 pixels, a group's in shared memory and once
  into its block; a one-thread step takes the brightest block's mean light B and moves the exposure toward
  min(1 / B, 1), held between level / 64 and 8 level (the room's lights' level), in its logarithm, closing with a time
  constant of 0.1 s and opening with 0.7 s (most of the way in 0.3 s and 2 s: the user's "pupil-like"), stepped by the
  seconds the host gave the frame (Stage 280: a play's 1/120 s, whatever the machine makes of it). The screen
  multiplies the pass's light by it before the gamut, the wall's too; where it has moved by more than half a per cent
  every pixel is shown again at it, a settled one and a bare wall's too. It is exactly 1 in the room at its full light
  with nothing brighter than its white (every colour judged so far shown as it was); a flame's block darkens the room
  (a fresh sodium flame: about 0.78). A single bright pixel moves its block's mean by little: a glint does not close
  the eye. The comparison of the picture with the truth (O4) reads the exposure back and shows the truth at it.
- **The room's lights** (Stage 90): the top bar's "lights", a click a step, 100, 30, 10, 3 and 1 % and back. What the
  room's light lights is the pass's own (shares of its white); what emits light of its own (a flame, a lamp, a hot
  thing's glow, a screen) is the brighter against it by the level's inverse, so a dimmed room looks as it was until the
  eye can open no wider (8 times), and a faint glow stands out. A view setting of the screen's, not the lab's.
- **Light brighter than the display** (a channel past its brightest: a flame test's flame, a hot
  solid, a lamp) is scaled down by its brightest channel, keeping its hue and chroma, as a camera
  shows a flame (Stage 82, the user's choice: until then a colour past the white of OKLab's lightness
  1 was drawn white, so a sodium flame could not be yellow). Then:
- **Colours no display has** (a spectral line, a deep copper blue)
  are brought into the display's gamut keeping their lightness and hue and giving up saturation:
  chroma reduced at constant lightness and hue in OKLCh, the method of CSS Color 4, onto the
  display's own gamut. Not clipped per channel, which shifts both lightness and hue. The user
  preferred mapping to clipping in the scene test. *Built (Stage 10)* onto sRGB, which is what the
  Godot host's 2D output is; onto Display P3 where a host can output it is *PLANNED*.

**Pipeline.** The lab layer emits the scene: the bodies on the screen (profiles of revolution),
each body's layers in the order light crosses them, each layer an effect with a spectral texture;
every texture's channels as 1 nm rows and line lists, its weights (constants in the scene, or
images), and every light's energy tables. One GPU pass computes each pixel: reject by bounding
box, find the path through each layer, and for each light's bands read the layers at the band's
point (mixing each texture's channels by their weights there), add the band's colour times what
gets through, and fold the frame into the pixel's history. Refraction stays in that pass: the
scene behind a refracting surface is evaluated again at the displaced point. Nothing is read back
from the GPU, and the scene is uploaded only when it changes. The per-pixel function is written
once, in a subset that compiles both as shader and as C++; the C++ build is the reference, frame
by frame (the points' sequence is deterministic).

### 12.1 Spectral textures and effects

**A spectral texture** has channels and weights:

- **A channel** is one spectral distribution `D_c(λ)`: a continuum at 1 nm over the range
  transport needs (a measured table, broad line shapes, an edge, a Planck curve, evaluated at 1 nm
  by the lab layer), plus a list of lines (centre, width, shape, strength) for structure narrower
  than a nanometre. Lines are read analytically at an exact wavelength, so a line of any width,
  and any number of them, keeps its energy (in a light) or its effect (in an absorber). Nothing
  about a line is special-cased: a narrow line and a broad band are the same kind of thing at
  different widths.
- **A weight** says how much of a channel there is at each point of the object: a constant, a
  gradient (up the height of a vessel, across a layer, along a wall's thickness), an image (a
  picture's colour separations), or a live quantity of the simulation (a concentration). *Built
  (Stage 42)* for an image's weights of an emitting texture: the spectral viewer's screen, three
  channels (its primaries) weighted pixel by pixel by its picture, each pixel's three subpixels side
  by side, read exactly over any sample from each row's running sums (`O17`).
- **At a point**, the texture's distribution is the weighted sum `D(λ) = Σ_c w_c D_c(λ)`. However
  many channels made it, each pixel has exactly one spectral distribution per texture, and that
  distribution is what takes effect.

**An effect** is what that distribution does to the light. Any texture can be given any effect;
the format does not change:

| Effect | The distribution is | At a pixel |
|---|---|---|
| absorb | an absorption coefficient, per cm | multiplies the light by `exp(−D ℓ)`, `ℓ` the path through the layer |
| reflect | a diffuse reflectance, 0 to 1 | returns `D` times the light falling on it |
| emit | a radiance | adds `D` |
| light | a light's spectral power | lights what reflects; the backdrop, the ambient light and a lamp are lights |
| scatter | an extinction coefficient, with the fraction scattered | dims like absorb, and returns the scattered part as haze and aura |
| fluoresce | a pair: an excitation and an emission distribution, with a quantum yield | moves absorbed light from the excitation bands to the emission bands |
| refract | a refractive index | bends the view ray at the object's surfaces |

**An object is a stack of layers**, each an effect with a texture, in the order light meets them.
A flask of solution is: the glass (absorb, and refract), the contents (absorb: the composition;
scatter: what is suspended; reflect: what lies on the bottom), the glass again. A container with
several layers (two liquids that do not mix, a crust on the wall, a coating, a liquid stratified
after a pour) adds layers, or gives one layer a gradient. (Built for a vessel's column, Stage 47: a band of each
layer's own liquid, its row of the body's spectra, read at the pixel's height; the band table a row of the body's
set, `lab/optics_scene.hpp`'s `BANDS_ROW`. Stage 112, §6's side by side: a split vessel's left's bands are its own
table, its right's a table in a set of their own, named by the last place of its own table, whose last place holds
the partition's offset across; a place is on the right where, turned back to where the vessel stands upright, it lies
further from the axis than that share of the vessel's half-width (exact for a split in halves, the one there is
yet); each side's level the one that holds what lies under it at its share of the cross-section; its right's
temperatures by height a contents' table in that set; both read by the one source in the pass and the truth, both
sides' rows in the body's signature, O1 holding the right's table to its ranges. Its gradient across: the right's set's
liquid row holds the profile's scale, 2 √(D age) (D what is dissolved's by its moles), and the share of the difference
in each side's liquid (the rest a divider's slab's); a place's absorbance across is each side's band at its height
mixed by the share of the right's matter there, a erfc(−x/l) on the left, 1 − b erfc(x/l) on the right, x from the
partition (exact: an absorbance is linear in what absorbs). The water by a divider tints, fading away from it.)

**A column drawn graded** (Stage 455, T-SEP-9). A column's layers are its cells, each its mean; where they hold a
gradient the column has resolved (a step split into thin layers, §6; a field's order), the picture draws the gradient
and not a stair of bands. Each band's colour is a profile by height, linear about its middle, its slope its two
neighbours' differences limited by minmod (van Leer's MUSCL), so:
- **its mean is its layer's**: the profile's mean over the band is its colour at its middle, its own;
- **no height is past both neighbours**: a band beside a step the column still holds (a thin layer against a thick one
  it has not resolved) takes the smaller difference, all but none, and the step stays a step;
- **the column's ends are flat** (no flux through a closed end), and **a boundary of liquids that do not mix**, a tube's
  slugs and a split vessel's divider stay steps.

A band runs on into a neighbour's as a share of the difference: at a level z the neighbour's share is α (z − m) /
(m' − m), m its middle and m' the neighbour's, its `alpha` one toward the band under it and one toward the band over
it. With the rows per wavelength the slope is minmod's at each wavelength and α the least squares fit of those slopes
to the difference (exact where one colour's amount varies, as in a salt's own gradient), within 0 to 1 and drawn to a
thousandth. The band table's entry is its set, bottom, top, middle, its colour's two αs and its index's (Stage 537;
`BAND_STRIDE` 8, `MAX_BANDS` 41, under Stage 316's held-up solids by height: a column holds 32 layers). Neighbouring layers
of one liquid whose rows are the same to the bit are one band, and one of several layers, known even, runs on into neither
neighbour (Stage 537: how many layers an even part is kept in changes from step to step, what is there does not); O1 holds a middle within its band and an α in 0 to 1 toward a neighbour beyond it. The pass
and the truth read it through one source (`band_in`), the flat view in slices (§12.7). 

**A gradient bends light** (Stage 460, T-SEP-9). The view's rays run level, along the layers: an index that steps at
the bands' planes would bend none of them. So in a graded column the index varies within each band as its colour does:
n² linear in the level in each half of a band, n²(z) = (1 − w) n_a² + w n_b², w = α (z − m) / (m' − m), α Stage 455's fit
over the index alone (Stage 537: one α for the colour and the index moved with a colour that spreads, and every ray through
the column was traced again for it). A ray in a
linear n² goes along a parabola, r(τ) = o + p τ + (B/4) up τ², p = n u, its along-level momentum kept (Bouguer's
n sin θ), and is walked as chords, each to a knot (a half's end) or to where it sags 2e-3 cm from its chord, 24 a shape
at most (then straight). A wall or surface is met along a chord, the way there its tangent; at a knot the along-level
momentum is kept and a ray that cannot enter (n² < |p_h|²) is turned back whole: a mirage's total reflection, with no
Fresnel where n is continuous. A boundary of liquids that do not mix stays a step, met as a stratum's (Stage 127); a
metal bends nothing. A body is **graded** where, within one stratum, two neighbouring bands (liquid, not apart, no k)
have different indices: its block's spare number is its band set + 1, nought the old way, bit for bit. The pass and the
truth bend alike (O39).

**A solution's index** (Stage 460). By Lorentz and Lorenz, (n² − 1)/(n² + 2) of a solution is its liquids' (their mean
index) by their share of its volume, plus each solute's molar refraction a mole over the solution's volume: its liquids',
its solutes' at infinite dilution and their volume of mixing (§10, "Volumes that mix"). The refractions are the ions'
at the D line on Fajans' split (`data/optics/media.json` `refractions`; `docs/DATA_SOURCES.md`, "Ionic molar
refractions (Stage 460)"); across the visible each runs as water's (n² − 1)/(n² + 2) does. A solute with none is left out,
its volume too. A body's own index, each band's and each stratum's are a solution's; a band's index is its layer's.

**The live composition is a spectral texture.** A cell's species with optical spectra are its
channels and their concentrations its weights, uniform over a homogeneous cell (§2, principle 8).
Water is a channel like any other.

**Example: a printed picture.** A label on a bottle, a poster on the wall, a page on the bench. It
is two layers:

1. **reflect**: the paper, one channel at weight 1;
2. **absorb**, crossed twice (into the paper and back out): four channels, the absorption spectra
   of the cyan, magenta, yellow and black inks; their weights are the picture's four separations,
   one image (one RGBA texture holds all four), each scaled by its ink's thickness.

At a pixel the eye receives `light(λ) · R_paper(λ) · exp(−2 Σ_c w_c(u, v) k_c(λ) t)`. The picture's
colours come from real spectra, so the same print under daylight, by a flame's light, through a
beaker of blue solution standing in front of it, or under the ultraviolet lamp (where the paper's
optical brightener glows: a third, fluorescent layer) is computed, not tinted. This is a dye print,
where inks add their absorption. A halftone print is the same format with the dots drawn in the
weight images, or with the Neugebauer primaries (paper and each overprint of the inks) as the
channels of a reflect texture, weighted by their area fractions.

**More examples.** A dense solution poured under water before it mixes: one absorb texture whose
channel weights fall with height. A tinted glass that is thicker at the base: one channel, its
weight following the thickness. A pattern of light on the wall from a window: a light texture
with an image weight.

**On the GPU** a texture is its channels, each a 1 nm row of a table texture and a line list, and
its weights: constants in the scene table, or images sampled at the pixel, four channels to an
RGBA image. At a point's wavelength the pixel's distribution is the weighted sum of the channels
there; then the effect. A texture given the light (or emit) effect also has its energy tables
(§12.2), built on the CPU when it changes. Anything drawn as flat colour (the interface, labels of
the interface) is not optics and stays in the draw list.

The original prototype gave each material a palette of spectral textures (transmission, emission,
reflection) and each shape a mask; this generalises it: any number of channels, any weights, and
the effect assigned apart from the format.

### 12.2 Spectral samples

**Energy bands with moving points.** A pixel's light is a sum over the lights that reach it: the
room's light off the wall or a print, a lamp, a glowing solid, a gas, a fluorescent re-emission.
For each light:

1. **Its energy bands.** The light's spectrum (continuum and lines), times what the display makes
   of each wavelength (the magnitudes of the display's R, G and B matching curves summed), is cut
   into `n` bands of equal energy. Each band's exact colour, the light's own XYZ over it, is known.
   A light keeps two tables over its energy, built on the CPU at whatever resolution its lines need
   (a line a hundredth of a nanometre wide is resolved): the wavelength at each share of the
   energy, and the cumulative colour up to it. From them the GPU forms the `n` bands for any `n`.
   (Stage 498) The room light's last entry runs from 715 to 780 nm, where its light falls a hundredfold: the cumulative
   colour inside it is read by the nanometre (after the table the other way), or a narrow line there (a flame's potassium,
   766.5 nm) weighs ten times its own. The bands are where they were.
2. **One point per band.** Each band carries one point at an exact wavelength inside it, placed
   by an offset that is the pixel's own and moves every frame (a golden-ratio step, so successive
   frames fill the band evenly). At its point the band reads every layer between the light and
   the eye: absorbers (continuum and lines), reflectances, inks, a gas's own reabsorption, the
   refractive index.
3. **The frame.** The pixel's colour this frame is the sum, over the lights and their bands, of
   each band's exact colour times what gets through at its point. The light's energy is exact in
   every band of every frame; only how its layers treat the inside of a band is estimated, and the
   moving points settle that over frames.
4. **The pixel's history.** Each pixel has a content key: everything its colour depends on that
   can change (which bodies cover it and what they hold, its path through each, the mixture of
   each, a reaction's progress, what lies behind). While the key is the same the history is valid.
   When the key changes, a fixed estimate is taken again: 8 bands, each read at its middle, no
   moving points. The history holds what the moving points add to the fixed estimate, so the
   pixel shows the fixed estimate now plus its history's average. If the same bodies still cover
   the pixel and the fixed estimate has moved by at most 4 on the eye metric since the history
   began (Stage 90: its colours as shown, at the display's exposure, and where one is brighter than
   the display both scaled by the brighter's brightest channel: a light beyond the display told apart
   by its amount, not by the one colour the display shows it as), the history is kept, aged by how far the estimate moved (half its weight per unit);
   otherwise it starts again. A body moved by a pixel, a reaction a step further on, keep their
   history; a jump, a pour, a body arriving or leaving start it again. (Stage 77) A pixel read by its own
   rays whose rays moved (its beam traced again: what lies in its vessel changed on rows they pass) starts
   again too: what its corrections found was found along the rays it had (a pile lowered slowly, a
   fraction of a pixel a frame, left its old shape behind, `docs/TDD_77_GHOST.md`). (Stage 440) Not one that has
   settled (128 points) and whose fixed estimate came out within a quarter on the eye metric: its history is kept,
   aged as the drift rule ages it, and halved besides, so what its corrections found along the old rays weighs half
   against the fresh points that take it over (a dissolving heap drawn anew under a rim's rays,
   `docs/TDD_440_HALVED_HISTORY.md`; nearer the truth than a history started again). (Stage 316) One not settled
   that has taken a batch since its rays last moved (or a frame before) and whose fixed estimate came out within a
   hundredth keeps what its corrections found at the weight of one point, which the next frame's fresh points outweigh: a sludge's bed growing by a 64th of a pixel every few frames
   started its pixels again before they settled, and each showed its fixed estimate alone for a frame, the bed's edge a
   row off. One whose rays move at every frame takes no batch between, and starts again the third. A spectral line in a light
   is just a share of its energy (one line with 30% of the energy owns 30% of the bands, however
   narrow it is), so nothing is special-cased and nothing is lost.
   **Bubbles cached as two colours** (Stage 233, §11 Bubbles as a texture): a pixel is stepped, keyed and settled in
   the mean scene, as any pixel; its bubbles are drawn as it is shown. The light is affine in a layer's haze at every
   step of its way to the eye (what lies in front passes a share of it and adds its own: a coloured liquid, a lens, the
   long-wave signal alike), and colour from spectrum is a sum, so a pixel's light is a straight line in X, the extra
   light its bubbly layer lets through (X = exp(−(drawn − mean) · chord): 1 in the mean scene, exp(mean · chord) with
   no bubbles). As its fixed estimate is read, the bubbly body its light passes is noted, and where (the tap); the
   estimate is read once more with none of that body's bubbles (its kept beams recoloured, tracing nothing). Its state
   keeps the difference and the tap. Shown at the frame's phase, it adds the difference times
   (X − 1) / (exp(mean · chord) − 1), X from one lookup of the texture at the tap: a settled pixel with bubbles costs
   its showing alone. What follows the light non-linearly (the thermal view's palette, the exposure) comes after. A
   pixel whose light passes two bubbly bodies is drawn in the mean. A vessel's own bubbles are read where the pixel
   looks into it, whatever ray asks; one seen through another vessel, where the ray meets it. Instruments (the
   spectrometer's sample, the thermal camera, the meter) read the mean scene.
   **A place read once** (Stage 287): of what a band reads of a layer at its point, only the spectra's rows depend
   on the wavelength. Which band of a layered or split vessel's liquid lies at the place (its side, the split's
   profile, the search down its column, a tube's length along its path), its contents' and its wall's temperatures
   there, and whether it has a haze along a path and bubbles at all, are the place's: found once for the bands a
   pixel or a kept beam is read for there, then each band reads its rows by them. A body that has no bubbles is not
   asked for them (none are its mean and none are drawn). The same arithmetic in the same order: the pass's digest
   is as it was.
5. **The budget: points by need.** A pixel's points are shared among its lights by their
   strength there, at least two each. How many points a pixel takes is its own: from the spread
   of its frames on the eye metric it knows the noise of one point, and asks for as many more as
   bring its average's expected error to 2. A pixel whose history has just started asks for 64; a
   pixel that is done asks for none, but only after at least 4 frames and 128 points, so a lucky
   early estimate cannot stop it. A pixel never takes fewer than 16 points in a frame (a smaller
   batch of energy bands converges to a visibly wrong colour where a layer changes inside a
   band). Asks above the frame's budget are scaled down by the screen's mean ask (a mipmap chain
   on the GPU, nothing read back). The budget is a ceiling, the setting that trades speed for
   accuracy on weaker hardware; a still scene costs almost nothing.
6. **Where a pixel's light jumps in wavelength.** Two things make a pixel's light jump or spike
   within a band, and each has its own answer, so that a narrow window of wavelengths is never
   left to chance:
   - **A view bent by glass, sweeping across the wall.** The landing of a pixel's rays moves with
     the wavelength, across the edges of what is drawn there. This needs no sampling: the wall's
     light is integrated exactly over the band's sweep (§12.3), whatever edges it crosses. (Until
     Stage 20 each edge crossed was found by bisection and the band cut there, at most 24 a
     pixel.)
   - **A narrow absorption line** in what the pixel looks through: the band is cut at its core, a
     width and a half each side, each part its own exact colour and its own point. A light's own
     lines need none: its energy table gives each its share.

   Without them, a pixel that sees a thin slit through a prism, a window of 0.7% of the light's
   energy, can miss it in its first frames, measure no noise and stop for good; and the fixed
   estimate, as blind, keeps a stale history when the prism turns.
   The content key holds each layer's coverage and, through glass, where the ray crosses it.

**How the choice is measured:**

1. **Reference:** float64 integration at 1 nm over 380–780 nm against the CIE 1931 observer and
   the D65 illuminant (`chem/optics.hpp`; the tables are data, `data/optics/`).
2. **What the screen shows:** reference and method are both brought into the display's gamut
   (above), encoded to 8-bit sRGB and rounded, as a display receives them, and compared there.
3. **The eye metric**, fitted to the user's own marks in blind tests on their display: CIEDE2000
   with lightness weighted double (`kL = 0.5`), chroma a third (`kC = 3`) and hue a half
   (`kH = 2`), plus a term for a grey shown as a colour or a colour as a grey,
   `8 |ln((C₂ + 8) / (C₁ + 8))|` (`C` the CIELAB chroma). Above 8 a difference is visible: 46 of
   the 48 squares the user marked "not good enough" score above it, 30 of the 2,248 unmarked do.
4. **The test set:** random spectra from eleven families (Gaussian bands in wavelength and in
   wavenumber, Lorentzian, skewed, narrow lines, edges, power laws, vibronic progressions, smooth
   noise, interference ripple, flat), a twelfth of 3 to 40 lines a twentieth of a nanometre to two
   wide, kept as lines, and mixtures of them, at random depths; through a liquid,
   under a liquid over a solid, behind a tinted wall, and printed pictures; and every colour of
   the shipped media. To tell methods apart, hard spectra are drawn more often.
5. **Acceptance:** two blind tests, judged by the user on their display. A palette test: squares
   of the 1 nm truth beside the method, running live pixel by pixel and frame by frame, the
   method's name hidden, with a control palette that is the truth on both halves; it judges
   spectral accuracy, settled and in the first frames. A scene test: a live GPU scene (a printed
   poster, vessels dragged, jumping, poured into and reacting, a sodium lamp, a glowing gas, a
   glass of thin absorption lines), truth beside method; it judges motion.
6. **Decision:** energy bands with moving points, weighted by the display's curves, each band
   read with its own colour; each pixel's history kept by its content key and the fixed estimate
   (item 4); points by need, never fewer than 16 in a frame (item 5). *Built (Stage 10).* `O3`
   holds it to the user's threshold over 1,500 random spectra: settled (16 moving points, 64
   frames) none is visible, the worst 2.3 and the mean 0.11; the first frame after a change (64
   points) is visible on 1 in 1,500. The reference's own frames hold a still scene, a dragged
   body, a pour and a slow reaction to no pixel visibly wrong for 6 frames running (`optics: the
   renderer's frames ...`), and `O4` holds the GPU's settled picture to the truth.

**False positives and false negatives with cuts** (`chem_tool study frames`, the reference's own
frames against the truth): the prism demo, opened, turned and moved: visible 24.8% to 0.00% of
pixel-frames, persistent 23.1% to 0.00%, points a pixel a frame 15.3 to 1.55, wasted 7.25 to 0.80;
a bench of glass vessels dragged, jumping, poured into and reacting: none visible either way (the
content key's geometry took it from 1.23%, with runs of 92 frames, to none); sixteen glasses of
random hard spectra with narrow lines: none visible either way, the longest visible run 2 frames
to 0, wasted 0.79 to 0.86 (the lines' cuts cost a point each). The scene test replayed with its
dragged ball a refracting glass sphere of water: behind the ball, 16 points everywhere shows 8.4%
visible; the decided method, with or without cuts, none; water and glass bend too little for a
view to cross an edge between wavelengths, so the cuts change nothing there.

**What the user's eye decided** (rounds 4 to 8; details in `docs/TDD_10_OPTICS.md`):

- **Points that move every frame beat fixed bands.** With 8, 16 or 32 points and the last 16
  frames averaged, the user marked no square of a hard palette not good enough; fixed bands of
  the earlier kind (24) had four. At 32 points the user could not pick a worst square.
- **Points must follow each light's energy, not the eye.** Spread by the eye under daylight, 16
  points flicker on a lamp of spectral lines: 30 of 144 squares marked, "just terrible". Cut by
  energy, the same 16 left none marked; with the display's curves as the weight, settled squares
  average 0.51 on the eye metric, against 0.66 with the eye's X+Y+Z.
- **Bands that keep each band's energy are also good** (24 of them: none marked), which is the
  energy bands' inheritance; the moving points add the exact reading of thin lines and sharp
  absorbers inside a band.
- **Resetting a pixel's history on any change looked best in motion** ("movement is smooth,
  settling is perfect"). History carried with moving objects by a tolerance, and pixels frozen
  once settled, smeared and kept grain that never faded; they are not used.
- **History kept by the fixed estimate, points by need, looked as good or better at a twelfth of
  the work** (round 8: "most of the time I can't tell the difference, and when subtle differences
  do happen, they are quickly fixed"). Each point weighted by its own colour (unbiased at any
  number of points) looked "maybe slightly worse"; the band's colour is kept.

**False positives and false negatives** (round 8's scene replayed on the CPU against the truth,
every second pixel, 600 frames). A false positive is a point spent on a pixel whose colour did not
change and was already right (eye metric 4 or less); a false negative is a pixel shown visibly
wrong (above 8), persistent if for 6 frames or more.

| Method | Points a pixel a frame | Of them wasted | Visible | Persistent |
|---|---|---|---|---|
| 16 points everywhere, reset on any change | 16.0 | 98% | 0.3% (moving bodies 11.7%) | 0.0% |
| Eagerness, a mean of 16 | 9.0 | 93% | 0.1% | 0.0% |
| Eagerness, a mean of 4 | 3.3 | 72% | 6.4% (a reacting tube 56%) | 5.9% |
| Decided (item 4, item 5) | 1.3 | 61% | 0.0% (after a change 1.0%) | 0.0% |

The eagerness map failed on three counts: converged pixels kept spending (the time term), any
motion over a pixel reset it though its colour barely moved (93% of resets discarded a right
colour), and small batches converged to wrong colours (8 points: visible on 3.5% of pixels for
ever, 19.5% under a lamp of lines; 16: none, worst 3.1). The decided method's remaining waste is
the fixed estimate taken again where a key changed but the colour did not, the cost of checking.
Sharing a young pixel's history with its neighbours made moving bodies worse (1.2% to 3.5%) and
is not used.

**What was measured before** (the eye metric, 3,000 to 20,000 spectra):

- **Fixed bases are no better than bands.** At 24 numbers a spectrum, the share of visible errors
  is 0.77% for bands, 1.07% for piecewise-linear depth with knots adapted to the scene, 1.37% for
  a mixture of Gaussians, 1.47% for PCA, 1.73% for a cosine (Fourier) series. Any basis smooths a
  sharp feature of the optical depth before the exponential, and that is the error. Gaussians stay
  the form spectra are written in (absorption bands are Gaussian in wavenumber).
- **Two methods were more accurate and are not taken,** because they do not fit §12.1: an exact
  colour-against-path-length table for each body (visible on 0.02% of spectra) settles a body's
  colour as RGB, so nothing spectral can follow; learned virtual samples (correlated-k: 16 of them
  beat 96 bands on a library of 67 spectra) have no wavelength, so neither refraction nor
  fluorescence nor the ultraviolet can use them, and a texture's values would depend on its effect.
- **Bands with three strengths each** (a Gauss quadrature of the band's absorption) are accurate
  (16 bands: 0.04% visible), but the quadrature belongs to one spectrum and does not survive
  mixing channels per pixel.
- **Plain bands** need about 96 to reach the same quality on hard spectra (0.07% of random spectra
  visible, 1.5% of hard ones); 24 leave 1.0% and 17%. Adapting the cuts to a body's spectra
  roughly halves the error.

**The first measurement** (Stage 10, superseded by the method above): CIEDE2000 on unclipped
colours, over the demo's 110 colours. A band carried the average of each absorber's coefficient,
weighted by what the eye and the illuminant make of each nanometre:

| Bands | Cuts | Worst ΔE₀₀ | Mean |
|---|---|---|---|
| 8 | equal weight | 4.9 | 1.0 |
| 16 | equal weight | 2.5 | 0.46 |
| 14 | fitted to the test set | 0.74 | 0.24 |
| **24** | **equal weight** | **0.80** | **0.19** |
| 32 | equal weight | 0.49 | 0.11 |

The game rendered with these 24 bands (`chem::optics::game_bands`) until the decision above was
built, held to worst ΔE₀₀ ≤ 1.0 and mean ≤ 0.5 over the demo's colours (the first `O3`). The
bands stay in the core for `chem_tool study spectrum`.

### 12.3 The optical pass of the demo

**Light and backdrop.** The room is lit by D65. Behind the cabinet, the bench and the outbox is a
wall that reflects evenly (radiance 0.73 of the room's white); what is in the glass is seen by
the light that comes through it from that wall. The room's white is 100 cd/m², which is what a
glowing body is measured against.

**A body** is a vessel or a balloon, as the screen places it, in painting order:

- **A vessel is its glassware** (Stage 24; until then a cylinder of its volume and of the
  proportions it was drawn with): a beaker, a conical flask or a bottle in its standard's shape,
  seen from the side (below, *A vessel's whole shape*). Through an upright band of it the path is
  the chord `2R·sqrt(1 − (x/R)²)`, in real centimetres.
- **Its liquid** fills it to the height its condensed volume reaches, and dims the light behind
  it by `exp(−Σ ε_i(λ) c_i L)` at each point's wavelength, with `c_i` the live concentration of
  each liquid or dissolved species that has an absorption spectrum: water itself, as measured,
  and the solutes, each with its narrow lines if it has any.
- **A gas's colour** (Stage 382): the gas over its contents, from their top (or its floor) to its rim, dims the light
  by `exp(−Σ ε_i(λ) c_i L)` too, `c_i` each gas's moles over the gas's volume, `L` its chord there: iodine's vapour,
  taking the green (three bands, 734 L/mol/cm at 533 nm; its fine bands smoothed away, Stage 520), shows violet over its warm crystals.
  What it takes it gives back at its temperature (Kirchhoff, as a liquid's). The gas is its cell's, one throughout.
- **Its solids at rest** are a heap at a powder's angle of repose (35°, packing 0.5): a cone until
  it reaches the wall; a sludge of flocs (Stage 316, §11 A settling suspension) a level layer across the floor, its
  top the bed's front, so the cloud rests on it. The heap is seen by the room's light: its reflectance (a mixture's by
  mass), and, under liquid, the liquid there and back, one chord. It is drawn to a 1,024th of a pixel (Stage 347),
  and a heap that grows or dissolves is drawn as it was until it has moved a 64th of a pixel (Stage 431: each drawing
  anew traces again every beam through its vessel's rows from its floor to the heap's top).
- **Its solids stirred** are suspended: each particle shades its own cross-section twice over
  (extinction efficiency 2), so the liquid's extinction is `2 N (π d²/4) / V`; light it removes is
  replaced by the room's light off the solid, through half a chord of the liquid.
- **A hot solid glows:** Planck's law times its emissivity `1 − reflectance`, at 1 nm, as a
  multiple of the room's light at each wavelength: a light in the pass (Stage 21; until then its
  colour, integrated in the lab layer, was added to the pixel outside its history).
- **A balloon is a ball** of its volume. Its rubber is a wall crossed twice, aslant near the rim
  (`2t / cos θ`, at most four reference thicknesses), and thinner the further it is stretched
  (`t ∝ 1/R²`). What condensed inside lies at the bottom.
- **An edge covers a pixel by degrees:** depths are multiplied by the coverage (`T^coverage`), a
  solid is mixed in by it.

**The scene** (`lab/optics_scene.hpp`, `cg_ui_optics`): 4 vec4s for the room and 8 for each of at
most 256 bodies (its rectangle, form, haze and wall, glow, identity (a signature of its contents
and its lines), glass and layer, and what it is made of; one is unused); the grid of squares that says which
bodies reach into each; each set of six spectra at 1 nm (a liquid's optical depth per centimetre,
its solids' reflectance, its wall's depth, its liquid's and its wall's refractive index, its
solids' glow); up to 256 narrow lines; the room light's energy table (4,097 entries); each body's
shape as the surfaces a ray meets, with how it lies and what lies in it; the wall's table; and the
rectangles of the bodies, where the passes that trace run. Each has a revision of its own, a number no scene
has had before (Stage 47: a host showing the lab and then the prism uploads a table by its revision alone).
**The renderer** (`native/game/shader/optics_pixel.glsl`, copied into the Godot project) is the
method of §12.2 for one pixel: its path, the rays of its beam, what gets through at a wavelength,
a batch of points, the fixed estimate, the frame's step and what it shows. The Godot host runs it
as compute shaders each frame, compiled three times: a pass over the whole screen for the pixels
no body bends (it holds nothing of the tracing, since on the GPU a pass costs what its shader
could do, done or not); and over the rectangles of the bodies that bend, a pass that traces the
corners pixels share, then one that traces and reads each pixel's beam. Each pixel's state is in
four float images on the GPU and its beam in a record there; the screen's asks are summed there
for the next frame's budget; nothing is read back. **The reference** is the same file
compiled as C++ in float64 (`optics_through`, `optics_truth`, `optics_pixel`, `optics_picture`,
`OpticsFrames`, `optics_compare`). There is one renderer (Stage 35): until then a body's rays were
traced before the game ran into refraction maps, a held vessel's through what stood behind it into
tables, and a pixel read those (Stages 20 to 28; `docs/TDD_35_ONE.md` has what was removed).
**The picture is in three layers:** the draw list's first part (the room), the optical pass, the
draw list's second part (labels, the burner and its flame, a condenser's outlet, wires, the readout and
panels). A vessel has no drawn outline and its liquid no drawn surface (Stage 21): its glass, its
liquid and what the two do to the light are all of it, so that what is held before it bends all of
it. What the second part still draws of the lab's own things is not in the pass yet (§20).

**Refraction and Fresnel** (Stage 11). A vessel is a glass cylinder around what it holds, and
light bends at each of its surfaces:

- **What is behind is drawn.** The room behind the bodies is the lit wall and what is drawn on it
  (the bench's grid, the panels' edges: the draw list's first part), each a flat grey of its own
  radiance. The scene carries, for each body, the drawn shapes its bent rays can reach, and a
  point reads the wall where its ray lands. Outside a body the same shapes are the flat drawing,
  so a vessel's rim meets the wall with no seam where nothing bends. Each shape is on the pixels
  the host paints it on, those whose centres it covers (an outline's stroke centred on its edges),
  (a line one pixel wide on a whole coordinate is one row, not two of half its darkness). And the
  pass shows the wall itself wherever no body is: **the room and the bodies are one picture** at the
  game's pixels, which a host scales to its window as one (Stage 25: a window not of the game's own
  size drew the room sharp at its own pixels and the pass stretched, so they met in a box around
  every vessel). Only the overlays (text, panels, markers) are drawn at the window's own pixels.
- **The glass.** Each vessel's wall is borosilicate glass, as thick as the vessel is made: a
  thickness of its own in the bench's data (`wall_mm`: ISO 3819's least wall for a beaker of its
  capacity, 0.8 mm at 50 mL, 1.1 mm at 250 mL; from Stage 24 each kind's own standard's: the
  conical flask's 0.9 mm at 250 mL (ISO 1773), the bottle's 1.5 mm at 500 mL (ISO 4796-1); `docs/DATA_SOURCES.md`), apart
  from the wall's mass, which is its heat's (Stage 20; until then the thickness was the mass
  spread over the side and the floor, two to three times too thick). A wall of no thickness is
  no glass: the liquid's own surfaces bend. A wall as thick as the vessel is wide is glass all
  through. **Its floor** is that: glass from side to side, as high as it is thick (`floor_mm`:
  1.9, 2.6, 3.1 mm, calibrated; Stage 21), a rod seen from the side, which shows the wall behind
  it turned over and three times its size; what the vessel holds rests on it. It is a third core
  of the vessel, beside its liquid and the air over it. Its index is the
  glass's `n(λ)` (a Cauchy fit to Schott's table for BOROFLOAT 33); the liquid's is water's (the
  Sellmeier formula of Daimon and Masumura at 20 °C); above the liquid, air (1). Both are spectra
  at 1 nm like any other, so a point bends by the index at its own wavelength (dispersion).
- **The bend.** The camera looks straight in; the cylinder's axis is upright, so a ray bends only
  across it. Through concentric cylinders the ray keeps its distance `d` from the axis times the
  index (`n d` is constant), so at a surface of radius `r` between indices `n₁` outside and `n₂`
  inside it meets the normal at `asin(d / (n₁ r))` and leaves it at `asin(d / (n₂ r))`. The ray's
  total turn `δ` is twice the sum of those differences over the surfaces it crosses going in, and
  it leaves on a line at distance `d` from the axis, turned by `δ`: on the wall, `D` behind the
  axis, it lands at `(d − D sin δ) / cos δ` from it. `D` is the distance from the vessels to the
  wall behind them (calibrated: 20 cm). A ray whose `d / n` misses an inner surface stays in the
  glass.
- **The chord.** Inside a medium the ray's distance from the axis is `d / n`, so the liquid's
  chord is `2 sqrt(r² − (d / n)²)`, at each point's own wavelength: the path the light really
  takes, which Beer-Lambert reads.
- **Fresnel.** At each surface the unpolarised reflectance of the two angles (`R`, from Fresnel's
  equations; at normal incidence `((n₁ − n₂)/(n₁ + n₂))²`) is turned away; what gets through all
  four surfaces is `T = Π (1 − R)`. What is turned away shows the room (below), as one
  radiance, the mean of its faces: a vessel's rims, where light meets the glass aslant, show more
  of the room and less of the wall, as glass on a bench does.
- **The room** (Stage 33) is a cube about the screen's middle, twice the screen's width on a side
  (3,840 px), its back face the wall. A ray that leaves the last body it meets goes on to a face.
  Each face is ruled in sixteen cells across, and the cells along the cube's twelve edges are
  black. Where the ray comes to one of those it brings black; where it reaches the wall elsewhere
  it lands on it (on the screen, the wall as it is drawn; beyond the screen, the wall's white less
  its ruling's share); where it comes to another face it brings that white. So a ray bent far, as
  at a rim, is darker than the wall behind, and no ray ends in nothing. (Endless white planes,
  tried first, left a vessel all but unseen; the darkness beside the bench, before them, gave grey
  patches where a vortex turned rays back.)
- **How far a ray is followed in one body** (Stage 33). It may be turned back (total reflection)
  four times and meet sixteen surfaces; after either it goes straight on from where it is, as if
  the rest of the body were not there, with what its surfaces have passed. Light held in the glass
  of a rim is not followed to its end; a ray through a surface, a vortex and a floor is turned
  back at none, and is followed.
- **What it does not bend:** a heap of solid (its surface is seen as it lies), the balloon (thin
  rubber around gas), the liquid's surface. Up and down, from Stage 24, a vessel bends where its
  shape does (a flare, a corner, a cone, a shoulder, a lip); until then nothing bent up and down.

**A pixel is the light of all its rays** (Stage 20). A pixel is not a point: it gathers the light
of every ray through its area, and its colour is their average (a box filter).
- **A pixel's rays are traced in the pass** (Stage 29).
  - A body's shape is a list of surface patches: each a quadric or a plane (a cylinder, a sphere,
    a cone, a face) or part of a torus, with its bounds and the medium on each side. A ray meets a
    quadric by a quadratic and a torus by its quartic's roots in closed form, so there is no shape
    the tracer does not know, only lists it has not been given.
  - A ray tries only the surfaces its heights and its distance from the axis can meet: each patch
    carries the heights and rings it can be passed over by.
  - At each surface the ray refracts by vector Snell, losing what Fresnel reflects; where it
    cannot pass it is turned back, all of it.
  - It gives where the ray leaves and how it is headed, what its surfaces let through, its
    liquid's chord along the ray's own path, and its route (the surfaces it met, in order).
  - **Two tracers, written apart.** The pass's is in the per-pixel source: float32 on the GPU,
    float64 in the reference, one text. The truth's (`lab/optics_trace.hpp`) is float64 on the CPU
    and shares with it only the shapes. `O9` holds the first to the second ray by ray; `O15` holds
    the pass's tracer in single precision to itself in double.
- **A beam.** A pixel's rays are its four corners and its middle, each traced at four wavelengths
  (the nodes: even in 1/λ², which glass and water disperse nearly straight in). Between the nodes a
  ray is the cubic through them: where it lands, what passes, its chord's square.
  - **The footprint goes through the middle ray:** four triangles from the pixel's edges to where
    its middle ray lands.
  - **Where the rays go different ways** (a rim, a liquid's surface, a fold) the beam is its middle
    ray alone.
  - **Where four nodes cannot hold the spectrum** (a prism's): a ray traced between the nodes is
    held to where their cubic puts it, and where it is not there the stretch of the spectrum is
    halved, each half a beam with nodes of its own (`O10`).
  - **Where the nodes themselves go different ways**, between two neighbours that go one way the
    ray is the line between them; where two neighbours part, its nearer node's.
- **A pixel is its beam's reading and the mean of its rays' corrections** (Stage 29). A pixel's
  light is one integral, over its area and the spectrum, of what a ray's way lets through times
  the wall where it lands. So the pixel is **the beam's exact reading, plus the average of (a
  traced ray's light less the beam's own light at that ray's place and wavelength)**.
  - The mean is the integral whatever the beam is like (a control variate). The difference is
    bounded (`O2`), so the error after N rays is at most the largest difference over √N.
  - Where the glass is smooth the difference is nothing: four pixels in five are right at once,
    thin lines on the wall included (the beam's reading integrates the wall exactly).
  - It is the method of §12.2 as it was. The fixed estimate is the beam's reading in 8 bands. A
    frame's batch is the beam's reading of the frame's bands and the corrections of the rays
    traced that frame. Where a beam's rays go one way, one band in four has a correction, weighed
    as four.
  - A correction is one ray, at a place of the pixel and a wavelength of its band (each from a
    sequence of its own), read along the beam's own sweep carried to where the ray lands: a ray
    that just misses a bright line where the beam's just hits it is a small difference, not the
    line's whole light.
  - Every pixel costs the same: a beam when what it looks through changes, a few rays a frame
    while it is not settled. Nothing waits for a hardest pixel.
  - No body is a special case: a prism, a grating (each order a way of its own; a ray is followed
    in one way at a time and a pixel is the sum of its ways by their shares), a vessel at any turn.
  - What it gives up: a pixel on an edge is not right at once. Its grain fades over frames.
- **Rays are traced when they change, not when a pixel reads** (Stage 33).
  - **A pixel's beam is kept** in a record (24 vec4s: where its rays land at the four nodes and
    what its middle ray passes), with the key it was traced for. The key has two parts: shape
    (where the bodies are, how they lie, their levels and cones) and colour (spectra, lines, the
    wall). A colour's change traces nothing: the fixed estimate is read again from the record. A
    change of what lies in a vessel leaves a record standing where the rows that changed are not
    rows its rays passed. `O12`: at every frame a kept beam is the beam traced afresh. What lies in
    a vessel is drawn to a sixty-fourth of a pixel, and so (Stage 171, `docs/TDD_171_SURFACE_GRAIN.md`)
    is a liquid's surface row, where its core begins: a liquid warming or dissolving moves its volume
    a little at every step, and its rows stand for some hundreds of frames, not one.
  - **Corners are shared:** one pass traces the lattice of pixel corners (each serves four
    pixels); the next traces each pixel's middle ray and puts its beam together.
  - **A pixel whose rays have just moved** shows its beam's reading alone that frame; its
    corrections start the frame after. What its batches found before is kept to show while it
    moves, weighing less the further its fixed estimate has moved.
  - **The rays have a budget of their own:** 300,000 points a frame, less 8 for each beam traced
    the frame before. Where it gives fewer than a batch each, the pixels that have one are chosen
    by tile (2 × 32 pixels): the GPU runs pixels in groups that wait for their slowest. A pixel
    whose rays go one way asks an eighth of what it wants until its batches show a need. `O13`: no
    pixel follows more than 96 rays in a frame, and a settled scene follows none.
  - **The budget is held to what a frame costs** (Stage 187, `docs/TDD_187_GOVERNOR.md`; `lab::Governor`):
    a host times each frame (one to the next: Metal gives the pass no timestamps) and its CPU's part,
    and traces the next frame's rays under what the governor gives: lowered once two of the last ten
    frames miss the target (a refresh at 120 Hz, a tenth over: Stage 216, `docs/TDD_216_GOVERNOR_WINDOW.md`;
    Stage 187 asked two in a row, which a load that misses every other frame never makes), by what
    the frames missed by (to a half at most, never under 15,000 points). Where the frame's CPU's part
    is itself over the target, the target is that part (Stage 293, `docs/TDD_293_GOVERNOR_CPU.md`:
    fewer rays bring a frame to it and no further; Stage 187 lowered nothing then, and the stood
    tubes seen close, their scene composed in 10 ms, kept the whole budget at 60 to 100 ms a frame);
    a frame its CPU's part explains lowers nothing. The cut is judged by the frames after it that
    still miss (eight, after the two that are still the budget's before it: Stage 293), taken back
    and held where it bought under 0.15 of what it would buy a frame that is all rays (Stage 434,
    `docs/TDD_434_FUTILE_CUT.md`: Stage 216's quarter took back the cuts fizz's frames paid for, whose
    rays are a fifth of them, the frames between its heap's asking under the budget); a hold
    ends where the frames grow half again (a new load). Where the frames after a cut fell by all it
    could buy a frame that is all rays, down to their CPU's part (their median past it under a
    quarter of what the frames before the cut took past theirs), the GPU hides under the CPU and
    they cannot tell whether the cut or the load's own fall brought them there: the budget before
    the cut is tried again at once, judged as a probe (Stage 303, `docs/TDD_303_GOVERNOR_FALL.md`:
    the room's view come to rest, its frames 26 to 44 ms and then 13 at a CPU's 10 whatever the
    budget, was held at a half to four fifths for 64 frames while its pixels settled). A load grown by
    a quarter or more (the pixels read by rays: a view come closer, a vessel brought) begins with as much
    less of the budget as it is more, the cut under judgement dropped (Stage 496,
    `docs/TDD_496_DRAWN_UNTIL_SEEN.md`): a settled view asks little and keeps the target at any budget, so
    its budget is whole again whatever a frame that spent it would cost, and the closer view, every one
    of its pixels asking, spent all of it while cuts of a half came once in ten frames. Frames whose pixels
    asked for under four fifths of the budget raise nothing (Stage 511: the host reads back what was asked, some
    frames late): they keep the target at any budget, and tell nothing of it. The frames of a view still arriving
    (its pixels traced in turns) lower it where they miss, and nothing is judged, held or raised by them: most of
    such a frame is its beams, and a cut made in its last frames, judged by the settling's first, dearer by
    themselves, seemed to have bought nothing and was taken back and held. Raised by a quarter after
    eight frames that keep it, the wait doubled when a raise is soon missed and halved when one
    holds. Frames no cut answers (kept, or missed at the floor or held) count toward a raise as
    well; where any of them missed, the raise is judged by what frames take past their CPU's part
    and taken back where they grow by an eighth of what it would cost a frame that is all rays
    (Stage 293: the tubes' bench seen whole after the close, 13 ms a frame at any budget, stayed at
    the floor where only a kept frame raised); a frame over a second (a shader's first compile) tells it nothing. What the rays find is
    the same, over more frames: a vessel seen close settles more slowly, at some 50 ms a frame on
    the M3 Pro where the whole budget took 170. `O34`.
  - **A kept beam keeps the wall under it** (Stage 201, `docs/TDD_201_LEAN_PASS.md`): its fixed
    estimate reads the wall under its footprint at every step of every band, which is its geometry's,
    never a colour's. Its first fixed estimate writes each step's wall into the beam's record (64 at
    most, a head and 16 vec4s, under a signature of the bands' edges and the wall's table), and a
    re-colouring reads them back; walls kept for other steps are written again. `O35`.
  - **The beams' pixels are stepped first by a lean pass** (Stage 201): the same source compiled
    with whatever traces a ray or reads a wall afresh a stub that says the step missed. A step that
    missed stores nothing (its record's writes held back from the miss on), and is put in a list;
    the full pass then steps the listed pixels alone, packed, as it would have stepped them. What a
    pass costs follows its shader's size, and the lean one is a re-colouring's. `O36`.
  - **A kept beam's parts are read apart** (Stage 221, `docs/TDD_221_CLOSE_UP_COST.md`): the few
    pixels the lean pass leaves cost what their slowest batch costs, run serially on one lane (the
    bath seen close: 2,000 pixels, 57 ms). So the full pass reads no part of a kept beam's bands: it
    puts each (its light and its correction's ray) in a list, a thread a part reads them (the parts
    pass), and a finishing pass sums each pixel's parts and takes its history. A sensor's display and a
    beam traced in the frame read theirs in place. The same arithmetic in another order (the close-up
    57 + 0 ms to 7 + 11). `O37`. (Stage 407, `docs/TDD_407_LEAN_PARTS_APART.md`) The lean pass puts
    its parts apart too: a pixel that takes corrections is not left to the full pass for them (in the
    census's waiting frames, a third to two thirds of the full pass's pixels traced nothing and were
    there for their corrections). A lean step that put parts apart and then missed empties its pending
    record, which the finishing pass passes by, and the full pass puts its own. A list has room for every part a frame asks at
    the rays' budget (Stage 287: 393,216 a list, from 131,072): a part past its room is read in
    place, on its pixel's lane, as before the lists (the stood tubes seen close asked 239,000 of one
    list and the full pass took 80 ms of the frame's 126; 2 ms of 73 with the room).
  - **A kept beam whose rays part keeps the rows they pass** (Stage 248,
    `docs/TDD_248_PARTED_ROWS.md`): its corrections came by other ways than its corner rays, so it
    said every row, and a liquid's level falling by a hair anywhere in what the pixel looks through
    traced it again (Le Chatelier's bath seen close: a quarter of its pixels at every lab step). It
    keeps its corner rays' rows and each correction's ray's, and is traced again only where what
    lies there changed on those; held, it is taken as traced (its history starts again), so the
    picture is as it was. `O12`. Where the change is on no row at all (Stage 542: a bed seen through, which
    moves no ray) it is one of colour, and the pixel's history follows its colour.
  - **A kept beam stands while nothing moved where its rays flew** (Stage 518,
    `docs/TDD_518_WHERE_ITS_RAYS_FLEW.md`). A beam was kept under the places of every body its rays
    *could* reach: through a vessel's glass a reflection may go anywhere, so a bottle carried along
    the bench had every vessel on it traced again at every move of the hand. A beam now keeps where
    its rays did fly free: a box on the screen about its pixel and, once a body has turned a ray,
    which cells of the screen (12 by 8) it crossed within reach of the nearest layer's plane, where
    what is carried hangs. The scene says what moved since the one before it: the box of the bodies
    that did, as they were and as they are, and, where all of them are of the nearest layer, that
    box's cells. Where neither meets, the beam is the beam traced afresh, and its record goes on
    under the places of now. A correction's ray is taken in as it is traced. `O12`.
  - **A pixel whose beam so stands goes on as it was**: where what it looks through and what its rays
    may reach also look as they did, wherever they stand, it is neither coloured again nor started
    again: as settled as it was, under the key of now. For that a carried vessel holds its surface's
    row in it (drawn to a sixty-fourth of the screen's pixels, it lay a little higher or lower in its
    glass at every move), and a print, a bar's ends and a flat thing are told by what they are, not
    by where.
  - **On the GPU, pixels traced again in great numbers take turns** (Stage 382; Stage 464,
    `docs/TDD_464_MOVED_IN_TURNS.md`). A pixel with no kept record (its tile past the pool) is
    stepped on its turn, as many a frame as the rays' budget holds beams. A pixel whose own record
    no longer holds (what its rays found moved: the freezing point's ice heaps, growing a fifth of a
    pixel a frame, and their solution's index with its temperature, under 15,000 pixels) is traced
    again on its tile's turn, at most 4,096 a frame while each has its turn in eight (Stage 537,
    `docs/TDD_537_SEEN_CLOSE.md`: the colouring's tiles and its longest stride; one in four before, each pixel
    a turn of its own, and 345,000 of a beaker's seen close were stepped at every frame to be told to wait);
    the rest show what they showed, at most seven frames behind (`O42`). How many there are is kept from frame to frame, an eighth less at each
    (Stage 518: a hand moves one frame in two of a display's 120, and the count of the frame before
    was none at every move, so all were traced at once). A history starting again, a new exposure, a pixel newly covered (its
    record another's: a vessel moved, the view panned) and a sensor's display are stepped at once.
    The CPU's frames never take turns: no digest or golden moves.
  - **A view come to rest is traced in turns** (Stage 511, `docs/TDD_511_ARRIVALS_IN_TURNS.md`). After a zoom or a
    pan every pixel read by its own rays shows the picture carried from where it stood and has no beam yet, and
    all of them were traced in one frame (the tubes come to 6x: 254,000, 61 to 102 ms). Some 12,000 a frame are
    traced, each on its turn by how many are left; the rest show the picture carried, 32 frames at the most.
  - **A pixel has one kept record** (Stage 511). The pool holds 381,000 of them. A record was given to a pixel for
    each rectangle it lies in, though the first alone steps it: tubes standing in a bath asked three for one pixel,
    and at 6x the pool was spent before the last rectangles, whose pixels were traced again at every read. The
    records are given to the screen's tiles the rectangles lie over (8 by 8 pixels), each once and held while the
    tile is covered (`O44`). The screen's pool is made whole as the game opens (Stage 534,
    `docs/TDD_534_LONE_SLOW_FRAMES.md`): grown with the view, a closer one made a new buffer and copied the old into it, 23 ms
    of its first frame. Where a view's rectangles need more, the screen's pool grows past its 384 MB, up to a sixteenth of the
    machine's memory and 1 GB at the most (Stage 549, `docs/TDD_549_WHAT_A_PANEL_HIDES.md`): the larger one is filled beside
    it, 48 MB a frame, and taken when it is whole, the records it has carried over, its new places given to some tiles a frame;
    a pixel that has lost its record but shows what it showed (as deep a liquid, as much glass) is traced on its turn, as one
    whose rays moved; a side-by-side screen's pool does not
    grow past 384 MB. A record's place in the pool is carried between the passes as two whole numbers (Stage 517,
    `docs/TDD_517_FALSE_LIGHT.md`): the pool is 25 million vec4s long, and a float holds every whole number to 16.8
    million alone (`O45`).
  - **What a panel hides is not drawn** (Stage 549, `docs/TDD_549_WHAT_A_PANEL_HIDES.md`). An open panel (the notebook, the
    experiments' list, a part's settings, the pour's) is painted opaque over the pass, and what lay under it was traced all
    the same: of the freezing point's bath seen close with the notebook open, half. The open panels' boxes, drawn in to whole
    tiles of 8 pixels by 32, are cut out of the scene's rectangles, and the pass over the whole screen and the exposure's meter go
    round them: the eye adapts to what is seen. They are by what is open when the scene is made, so that a panel's place is
    drawn in the very frame it shuts; what it hid is then shown as of now, as any pixel whose content changed (`O47`).
  - **A frame's work under one budget** (Stage 495, `docs/TDD_495_WORK_UNDER_ONE_BUDGET.md`; the
    zoom track's second decision: behind its budget a changing vessel's pixels update a few frames
    late instead of the frame running long). Seen close, the beams' passes' time was two kinds of
    step nothing budgeted. *An idle step*: a pixel waiting for its corrections, its content as it
    was, was stepped at every frame to find that it was not its tile's turn for a batch; that step
    is not taken (what it asks is still asked; after a batch it is stepped once for what it asks
    now), and the frames are the same, value for value (`O41`). *A colouring*: a pixel whose
    content changed while its kept record is its own for the shape it looks through (a liquid's
    colour, a bath's temperature at each step of the lab) was coloured again at once, however many
    there were; it is coloured on its tile's turn, the stride the budget's: two points a pixel
    against three quarters of the rays' budget, by the count kept of them from frame to frame (the
    most of a frame's and seven eighths of what was kept, so a lab stepping one frame in a few
    does not colour all of them at each step), a power of two and eight at most, so that a turn at
    the longest stride is a turn at every shorter one and no pixel waits eight frames (`O42`).
    The count kept knows nothing of a change that comes after a quiet second, whose first frame coloured them all:
    once the frame has had as many as the stride has room for, the rest wait by the longest (Stage 534). The
    rest show what they showed, at most seven frames behind, their bubbles at the frame's phase.
    A pixel that waits carries its record through each change of what lies in its vessel as its
    step would (the new tag where the rows its rays pass are untouched; `O12`): one whose rays
    moved, or with a beam whose rays part where some row changed, does not wait.
    The corrections' budget is the rays' less the beams traced and less the colouring's part (a
    quarter is theirs at the least): the governor's one number reaches all three. A turn is a
    tile's (2 by 32 pixels, the passes' group: a group runs as long as its slowest pixel, and
    turns scattered pixel by pixel saved nothing), and the passes' groups lie on the screen's
    tiles. A history starting again, a new exposure, a pixel newly covered, one whose shape moved
    and a sensor's display are stepped at once, as before. The CPU's frames take neither unless
    asked (`OpticsFrames::idle`, `turns`: the tests'): no digest or golden moves.
  - **Drawn as it was until it moves visibly** (Stage 496, `docs/TDD_496_DRAWN_UNTIL_SEEN.md`). A key moves
    when what it stands for does, by however little, and a colour drifting by thousandths of itself (an
    equilibrium following its bath) or a level creeping by a 64th of a pixel had every pixel that looks
    through the vessel coloured again at each step of the lab, the closer the view the more of them. The
    screen's scene draws what a vessel holds as it last drew it until it has moved visibly from that. *Its
    colours* (what its liquid and its gas absorb, a solid's reflectance): until the cube root of the light
    through the body's width would move by over a 200th at some wavelength (0.2 of L*, some 0.4 on the eye
    metric, where under 1 is the same picture); all its sets or none, and drawn anew at once where any
    other row of them moves (its glass, its glow, its bands). *Its liquid's index*, with its colours (Stage
    537): until a ray through it could land a quarter of a pixel elsewhere, turned by as much as the index moved
    over twice the body's width, so the closer the view the sooner. *Its liquid's surface* (level,
    vortex, shape): until some part has moved a 16th of a pixel, all its parts or none, where the vessel
    stands and is seen as it was and its liquid is neither layered nor graded. *A bed seen through* (Stage 536,
    `docs/TDD_536_ICE_DRAWN_AS_IT_WAS.md`: melting ice; its level, its pile, its top, its foot): by the surface's
    limit, apart from the surface. No ray is traced again for a bed's change (Stage 542,
    `docs/TDD_542_A_BED_MOVES_NO_RAY.md`): none bends in a bed seen through or ends there, and how deep a ray
    passes it is read where the ray is coloured; only a beam that brought the vessel's own light as light is
    (its guard, Stage 281). Held against what is drawn,
    not against the scene before, so a drift adds up and is drawn once it has gone so far (`O43`). The
    scene the probes read is composed apart and holds nothing: what is read is what is there
    (`OpticsRoom::held`, the screen's alone).
  - **A pixel within a body's rectangle and beyond its outline** is not its pixel (each shape
    carries its reach in 32 bands of its height).
- **Brightness is not made or lost by bending.** Glass that squeezes a larger patch of wall into
  a pixel spreads the pixel's rays over more directions in step: the radiance along a ray is
  conserved (the radiance theorem). A uniform wall seen through any clear shape is as bright as
  it is (`O7`). What a pixel's rays gather does change: squeezed, a pixel sees more of the
  wall's fine lines, and each line keeps its light: summed over the pixels, it is what the rays
  that land on it bring (`O8`), over a wider image where the glass magnifies. Light
  concentrated onto a surface (caustics) is another matter, and is not built.
- **The wall is a table.** The edges of everything drawn on it cut it into cells, each of one
  radiance, the topmost shape's as on the screen. Each row of pixels has its profile across, with
  its running integral and that integral's integral, so the wall's light over any interval, and
  over an interval sweeping, is exact: however many shapes, however large, however they overlap.
  An interval within one cell is read as that cell's radiance, and one over a single edge by its
  share each side of it, not as a difference of integrals (Stage 517): past the screen a cell is
  thousands of pixels wide, and in single precision that difference is wrong by more than a
  narrow interval's whole light (`O45`).
- **The footprint.** A pixel's rays land on a patch of the wall, and as the wavelength crosses a
  band the patch sweeps along the wall.
  - The wall's light is integrated exactly over the patch and over the sweep: over each row the
    patch covers, that row's light across (exact, from the table), weighed by the patch's width in
    the row. No edge is missed, in place or along the sweep, and a thin line keeps its light
    whichever way it is drawn (`O8`).
  - A band is swept in straight steps, even in wavelength: as many as keep the sweep within a
    fiftieth of a pixel of the true landing, at most 16. Each step is weighed by its share of the
    band's energy: a band is even in energy, not in wavelength.
  - What is smooth in wavelength (the liquids' absorption, what the surfaces let through) is read
    once a step, at the step's own point (the band's moving point, §12.2).
  - Where every ray of a beam, or of a step of a band, lands in one cell of the wall's table on
    rows alike there, the integral is that cell's radiance.
  - The fixed estimate reads a footprint as its corners' quad, one piece: a pixel comes to its
    batches' mean whatever its fixed estimate is.
- **Layers of refraction** (Stage 21). What the player holds is a layer of its own, shown in
  front of what stands on the bench.
  - **Every layer is a full optical body**, the held one as much as one that stands: its glass
    and liquid bend and disperse, its surfaces turn light away by Fresnel, its contents absorb
    along the bent chord, its haze scatters, its solids reflect, its hot solids glow, its narrow
    lines are cut: every effect of §12.1 to §12.3, each pixel the light of all its rays.
  - **Light between layers is a spectrum, never a colour.** What a layer behind sends forward is
    its radiance at each wavelength; the layer in front bends each wavelength by its own index
    and takes from it what its own contents absorb. A blue solution seen through a yellow one is
    the product of the two spectra along the bent ray, not a mixture of two drawn colours, and a
    layer is never a finished picture laid over another.
  - **One world, in pixels.** Each item is drawn at its own scale, so the screen's pixels are the
    one measure every body shares, in depth as across. Layer 0 is the bench's: its bodies' axes
    stand on one plane. Layer `k` stands `k` gaps nearer the eye (a gap: 120 px, calibrated; the
    hand's is layer 1; up to six layers). The wall stands behind the bench's plane at half the
    bench's depth (Stage 319: a laboratory bench's 750 mm, EN 13150's 600 to 900; its placed layer
    in the middle of it, the wall flush at its back): 37.5 cm at the bench's scale, 220 px at 1x,
    for every body (before: 284 px, calibrated, 20 cm at a 250 mL vessel's scale; a scene made by
    hand keeps it). A body's own scale gives only
    its lengths in centimetres: what its liquid absorbs along a chord, its glass's share of its
    radius. A vessel picked up sees the wall from a gap further.
  - **A ray is followed layer by layer:** from the eye straight in; at each layer, nearest first,
    the body its line meets there is traced through its own surfaces, and the ray goes on from
    where it leaves as it leaves, aslant up and down as well as across, to the nearest body of
    the layer it reaches next (Stage 114: each layer once, at most one complex in it, the
    ones standing in a body or overlapping it traced with it; turned back, the layers in front);
    behind the last it goes on to the room. A pixel looks through four
    bodies at most.
  - **Each body is read where the rays cross it:** a vessel's liquid along the rays' own chords
    there, its haze, its heap of solid, what its surfaces turn away; a body that bends nothing (a
    balloon, a slab) where the ray crosses its layer's plane. What the bodies do is gathered from
    the eye inward: each takes what reaches it to `a` times it plus `b`.
  - **A hot solid's glow is a light in the pass**: each body's glow at 1 nm (Planck's law times
    the solid's emissivity, as a multiple of the room's light there), seen where the solid is
    seen, through half a chord of its liquid: bent, absorbed and turned away by whatever is in
    front of it, as the wall's light is. Nothing is added to a pixel outside its history.
  - **What it does not do** (§20): a ray heading away from the eye is followed into the layers behind
    the one it left, not back into a nearer one; a ray turned back or sideways, into the layers in front
    of it alone (Stage 114); none meets another thing of its own layer.
  - `O4`, `O5`, `O6`, `O7` and `O8` hold through every layer, against the same independent truth:
    its own tracer through every body of the one world.
- **Everything that takes space is physical** (Stage 22, signed off by the user on 2026-11-21; the user, 2026-11-20: "If
  it's an actual space taking part - it should have a spectral visual. The only non spectral
  colors and elements should be overlays like highlights and interaction elements").
  - **Every thing that stands on the bench is a body of the optical pass**, with a shape and
    spectra of its own. Seen through what is held, each is bent and tinted as a vessel is, and what
    is held is seen in front of it.

    | Thing | Its body |
    |---|---|
    | A signal part, a circuit | A slab: an opaque rounded rectangle with its face's reflectance, each kind its own colour (a timer blue, a monitor green, an alarm red, a notice ochre, a writer purple, a circuit dark blue). Nothing is written on it |
    | A timer's time left | A strip of light along its foot, as long as the share of its time that is left |
    | A part's state | A lamp on its face: a small slab that glows while the part signals (green), or while an alarm rings (amber), and is dark glass otherwise |
    | A wire, a rig | A bar: an opaque line of a width between two places, with its insulation's reflectance |
    | A burner | A slab, of its metal's reflectance |
    | Its flame | A cone of glowing gas: it emits along the path through it and absorbs nothing; from a sooty yellow to a blue as its valve opens |
    | A condenser's outlet | A bar (its glass is not traced) |

  - **Three more shapes** beside the cylinder, the ball and the prism: the slab (a rectangle, its
    corners rounded by a radius), the bar (every place within half its width of a line between two
    points), the cone (seen from the side a triangle; the path through it at a place is the chord
    of its round section there). A slab and a bar are opaque: what covers a pixel of them is seen
    by the room's light off it, as a heap of solid is. None of the three bends.
  - **What a body is made of is named, and shared**: a body's spectra (six rows at 1 nm) are a set
    it names by number, so fifty parts are one set. A vessel's set is its own.
  - **As many bodies as a bench of parts needs** (256), and a pixel finds its own without looking
    at all of them: the screen is cut into squares of 40 px, and each square lists the bodies that
    reach into it (fifteen at most: the nearest the eye; Stage 26: with seven, two signal parts side by side, each a face, a lamp and ports, lost the first drawn of them, half a part unseen; a sensing line is one body, dashed by the pass). What stands in a vessel's rows on a layer
    behind it is found on the CPU, when the scene is composed, and is part of the vessel's
    signature.
  - **No lab thing is drawn over the pass.** What the screen draws flat is what is not in the
    lab: highlights (a selection, a tutorial's pointer, a wire while it carries a signal, the drip
    from a condenser's outlet to what stands under it), readouts, panels and the parts' boxes in the cabinet
    (Stage 241; they show each kind's colour, computed from the same spectrum). On the bench a label is
    written only for what is chosen: an item's name and temperature, a part's name and what it is
    set to. The cabinet and the outbox are the screen's panels, and name what they hold.
    (The user, on seeing Stage 22's pictures: labels always on the grid were confusing, and text
    on a part did not look like part of it. Text drawn through the pass is not built: a part is
    known by its colour, its lamp and, for a timer, its strip.)
  - Their spectra are calibrated, not measured (`docs/DATA_SOURCES.md`): simple shapes placed so
    that each thing has the colour it is known to have.
- **A vessel turned** (Stage 27: pouring; Stage 30). A body may be turned in the screen's plane by
  any angle, about a pivot (a place of the screen): a pour by hand turns about its pouring lip, a
  vessel set upside down is half a turn about its middle. The eye looks along the axis it turns
  about, so its glass is the same to every ray as when it stands: both tracers take a ray into the
  body's own frame (its place turned back about the pivot), follow it there, and turn where it
  leaves forward again. The scene carries, for each body, where it stands upright, its turn and its
  pivot, and its rectangle is the one that holds all of it turned. A vessel is drawn at any turn: its rays are traced as
  it lies.
- **What lies in it** (Stage 30; §11). The core of a vessel made as glassware is not one medium: a
  ray is in the sediment, the liquid or the air by where it is (under the sediment's flat section
  or in its pile; under the liquid's surface and outside its vortex; else air), and the surfaces
  between them are surfaces of the tracers, met only while the ray is in the core: the liquid's
  level and the vortex's cone bend and turn back light as glass does (Snell, Fresnel, total
  reflection), the sediment ends the ray, lit by the room through the liquid there and back. The
  scene carries them in the vessel's own frame beside its turn. A pixel's history follows how its
  body lies (its turn, its levels, its cones), as it follows what the body holds.
- **A stream** (Stage 31) is a column of what pours, from the lip or the mouth it leaves straight
  down to where it lands, thinning as it falls faster: what passes a second is the same at every
  height, so its radius there is `sqrt(Q / (π sqrt(v0² + 2 g y)))`, from the speed it leaves at
  (over a lip, `sqrt(2 g head)`). Drawn in short lengths, each as wide as it is there; its spectra
  its liquid's, hazy with what it carries; a dry powder's its grains, a cloud through it (Stage 475).
  (Stage 172; the user, 2026-12-03: "appear to start at the actual edge, connect smoothly to the
  liquid surface and connect downwards", its centre straight down onto "the first target vessel
  surface exactly on the center. If needed, the pouring vessel will move".)
  - **One body with its vessel's liquid** (the user's first look, 2026-12-04: "a single contiguous
    volume of liquid", its boundary at the lip turning with the vessel; "more z depth, not circular
    symmetry ... match the direction of the lip along the z axis"; not thick where it leaves). A
    liquid's stream over a lip is one shape, `trace::stream`: a path's shape (as a tube's, §12.3 Bent
    cylinders) with no glass, whose section is an **ellipse that changes along the path**, `b`
    across in the picture's plane and `a` into the depth:
    - **Its path** begins under the vessel's surface, a little behind the lip; goes out over the
      lip the way the liquid leaves (level; along the neck, for a vessel turned past level), its
      foot on the lip; turns straight down on its **shoulder**, an arc of the radius its speed
      gives it (`v² / g`, no tighter than the stream is thick); and falls on its axis to where it
      lands.
    - **Where it leaves** its section is the mouth's wet opening: as deep as the mouth's circle is
      wide where the liquid's level crosses the mouth's plane (`a0`), and as thick as the liquid
      stands over the lip (`2 b0`, 0.98 of the head). Its speed there is what runs over that
      section, `v0 = Q / (π a0 b0)`.
    - **As it falls** what passes a second is the same at every height: `a b = a0 b0 / sqrt(1 +
      fallen / (v0² / 2g))`. Its depth comes in to its thickness, a round thread, over about its own
      depth of fall (what leaves the sides of a round lip leaves toward its middle): `a = r + (a0 −
      sqrt(a0 b0)) exp(−s / 1.2 a0)`, `r = sqrt(a b)`. So it is thin and deep at the lip and a
      thread below, with no step anywhere. Each end is closed by its own taper (under the surface a
      nose a half-thickness long; where it lands, 0.3 mm). It is drawn no thinner than a pixel of
      the screen and a tenth (while a scene moves the pass reads a pixel by rays at its corners,
      which a thing thinner than a pixel slips between: a column's lengths were never narrower
      than a pixel either).
    - **Met by rays** as a torus is, with no closed form: stepping along the ray within the piece's
      reach, each step no longer than the surface can be near and no shorter than a share of the
      section's lesser radius (0.05 outside it, 0.25 in it), halving where the surface is crossed;
      the same in the truth and in the pass (`stream_hit`, `stream_meet`).
    - **Of its vessel's complex.** The stream overlaps the vessel it leaves and is drawn with it
      (§12.3, A ray's next body): a ray in the stream is in the one liquid on both sides of where
      they join, so there is no surface there, and none upright at the lip. In the pouring vessel
      the liquid stands level to a lip a stream runs over (over a dry lip that holds, its edge
      comes down to the lip as a puddle's does, §11: a low bulge). The pouring vessel and its
      stream are a layer nearer the eye than what they pour into, held by a hand or by a command;
      the stream ends on the surface it lands on.
    An upside-down vessel's stream is a column, as before. (Stage 475; the user, 2026-12-14: "the pouring animation
    should look similar for now") A powder's leaves the lip as a liquid's does, one body along the same path from its
    lip's head and turn, as wide as it runs as it stands (its grains' own volume over their packing), its grains a
    cloud through it bending nothing (of no liquid's index). A dry or a wet powder's own look is for later.
  - **The air between** (Stage 174; §11; R-LIQ-3; the user, 2026-12-04: "start at the top - then the liquid fills
    from top to bottom, stop at the top - then the liquid is removed from top to bottom"; and, of a pour slowed a
    hundred times: "a smooth transition in all of those cases ... with no fallbacks and shortcuts"). **What is seen
    of a liquid in the air is what the lab has aloft, and nothing else**: no body is drawn from a rate, a tilt or a
    flag. Of what is aloft (`ItemView::aloft`):
    - **A stream's stretch**: the lengths that left one after another with no time between are one body, the
      stream's shape (`trace::stream`) along its path from where its last bit is to where its first is, each end
      closed by a nose. Leaving still, it begins within its vessel behind the lip (one body with the vessel's
      liquid, of its complex) and its path is the stream's as the vessel stands now, from the lip where the lip is;
      in the air (its tip let it go), a body alone, on the path it had as its last bit left, from where the lip's
      edge was then. **As wide along it as what left when**: its section's area at eight places along it is that
      of the bit that is there (its rate over the last bit's, and their speeds there the other way), straight
      between them (`trace::Stream::profile`): a stream thins from the top as its rate falls, and what left
      earlier stays as wide as it left. Where each bit is on the path is by the lab's own account of its fall
      (`lab/stream.hpp`), so set on the drawn path that it comes to the surface drawn under it in the step the
      lab lands it in: nothing waits at a surface, and nothing is gone before it is there.
    - **A drop** at its true size, no smaller than a pixel and a tenth. **A tip's**: the drop that hangs is a ball
      of what is owed, its top at the tip, growing; let go, it is that ball falling from where it hung. **A
      lip's**: nothing hangs (the user: "the accumulation which makes the big drops should just be the surface
      tension stretched to the extreme ... drops are on the move"): what is owed stands out over the lip, the
      beginning of the stream's own path (one body with the vessel's liquid), as long as an ellipsoid of the lip's
      section that holds it; let go, it is that ellipsoid, on the stream's path, round the shoulder and down, drawn
      round into a ball over its liquid's own time for it (`2 sqrt(r³ / (g l²))`, l its capillary length: some
      hundredths of a second).
    - **A stream that breaks** before it lands (§11: an outlet's thread's length from its tip, a lip's from its
      shoulder's foot; only where that is clear of the surface): its body ends where it breaks, and from there its
      drops, each one wavelength of the thread there, one every wavelength's time by the lab's clock, each as far
      on as its speed there and its fall since have brought it, sixteen at the most; **each grows out of the
      thread's end**, as thick as the thread as it leaves and whole a wavelength's time on. Only where the stream's
      liquid is: between its last bit and its first.
    - **A powder's stream**: along a liquid's path, from its last bit to its first (Stage 475; until then a column).
    - **Of what it is made of** (Stage 208; R-LIQ-9; the user, 2026-12-05: "the color of the stream is of the bottom
      liquid or some mixture ... the visual color of the stream and drops are wrong"): each length and each drop
      carries what left with it (`Item::Aloft::made`: each liquid or dissolved species, mol, of the cell it left
      from, by the share of that cell's liquid that left, as its drain takes it; Stage 345: more than that cell holds,
      the rest from the layer under it, which comes up as it empties within the step, and so on down its column;
      saved, not digested: the air cell holds the matter). A stretch is one body whose liquid is a band of each run of its lengths that are alike (no
      concentration apart by a fiftieth, `Ui::Impl::ALIKE`; sixteen at the most, a tube's slugs, the most alike
      neighbours one), each along the path from where its first bit is: so a layered vessel's stream is its top
      layer's colour, and the next layer's comes down it from the lip as that layer reaches the lip. A drop is its
      own; what hangs at a tip or stands out over a lip, the layer it leaves from (`ItemView::leaving`).
    - **At the frame's clock** (Stage 208; the user: "a strange non smooth motion happening when the top liquid is
      nearly fully poured"): the lab takes its steps whole (Stage 117), so its clock is ahead of the frame's or
      behind it by what the frame owes it, up to a step: at 45 frames a second it moves a step one frame and two the
      next. What is in the air is drawn where the frame's time has it (each bit's time since it left, and a breaking
      stream's drops' clock, moved by what is owed), so it falls as smoothly as the hand over it turns, whatever
      steps the lab takes. A stretch's first bit, with none ahead of it in the air, is drawn landed where the lab
      lands it within a step of the frame (Stage 264: the stream reaches its surface for the frames the step spans);
      (Stage 353) a bit behind another is where the frame's time has it, so the colour where the next layer begins
      does not jump to the surface while the last of the layer before still falls below it. (Stage 265) And what lies in a vessel: its liquid, drawn on from its step by the change its
      last two steps both made (the lesser, and none where they differ in sign: a flow, not a liquid poured in at once
      by a command), times what the frame owes. A hand turns its vessel at every frame; at its step's liquid, its surface
      went up toward its lip and back at every step. What the screen reads to the person is the step's.
    So a pour begins at the lip and its front goes down to the surface; it thins from the top as the hand turns
    back; it leaves the lip and its last falls on; then some drops, and the lip's liquid drawn back behind it. At
    a hundredth of the clock's speed every one of these is a motion of a fraction of a pixel a frame.
  - **Where it comes down.** On the middle of the first surface under it in the vessel it pours
    into: the liquid's on its axis (under its level by a vortex's depth), a pool's top, a pile's,
    or the floor. The pouring vessel stands so that it does: its lip's tip short of the middle by
    the turned lip's own offset and the stream's reach (its shoulder's, as its head and its rate
    change; before it runs, the reach it will begin with); one held by a command, not this hand,
    stands where a hand would hold it.
  - **An outlet's stream** (a burette's and a pipette's tip, a funnel's stem, a filter crucible's)
    falls from its tip, the vessel's foot on its axis, at the speed its bore gives what runs, onto
    the middle of what stands under it.
- **Beyond the screen** (Stage 30; Stage 33). A ray may land past the screen's edges (a turned
  vessel throws rays far): the wall's table has a row over the screen's rows and one under them,
  and cells to the left and to the right, all the room's wall beyond the screen (above). Far off
  to either side it has the two places a ray that comes to another face is put: black to the
  left, white to the right. The truth reads the same room, from what is drawn and those rules.
- **A vessel's whole shape** (Stage 24). Every vessel is a piece of glassware made to its
  standard, and its shape is one model, shared: the lab's capacity, the liquid's level, the
  screen's silhouette and the tracer's surfaces are all read from it.
  - **Glassware** (`data/glassware.json`): a bench's vessel names its kind and its nominal
    capacity; its dimensions are its standard's row for that capacity (`docs/DATA_SOURCES.md`).
    What a standard leaves open (a "smooth curve", a "suitable radius") is calibrated within the
    standard's words and flagged so.
    - **The low-form beaker** (ISO 3819): its outside diameter and height; its side flared near the
      brim "in a smooth and regular curve", the brim 5 to 15 % wider than the body; its edge
      finished in a plane parallel to its base; an outside radius where base meets side of 15 to
      20 % of its diameter from 250 mL, at least 5 % below. (Its spout is not built: §20.)
    - **The conical flask** (ISO 1773, Table 1): the body's greatest diameter, the neck's outside
      diameter, the height; a neck 1 to 1.25 times its own diameter long, its top "suitably
      reinforced" (a bead); a radius where base meets side of 15 to 20 % of the greatest diameter.
    - **The screw-neck bottle** (ISO 4796-1): its outside diameter, its height to the shoulder and
      overall; a cylindrical side; a radius at the base and at the shoulder; a conical upper part,
      met by the neck in as small a radius as can be made; a neck with a strengthening lip. (Its
      thread and cap are not built: §20.)
    - Each has its standard's least wall, and a floor of its own (calibrated, §20).
  - **The profile.** Seen in section a vessel is its outside profile turned about its axis: a
    chain of straight pieces and arcs, each meeting the next along a common tangent (a flat base,
    the arc of its corner, the side, a flare, a shoulder, a neck, the arc of a lip). The inside is
    the outside moved in by the wall's thickness, exactly (a line moved is a line, an arc an arc of
    another radius), and over the floor by the floor's. The top of a beaker's wall is a flat ring;
    a neck's bead is a half-round as thick as twice the wall.
  - **Its capacity** is the inside's volume to the brim (or to the neck's top), integrated over the
    profile. The lab's cell is that volume (§6): a 250 mL beaker holds about a tenth more to its
    brim, as ISO 3819 asks (`capacity: the standards' own volumes` holds each kind to its
    standard's capacity rule: the beaker's 10 % or 10 mm, the flask's nominal at the neck's base,
    the bottle's nominal at the shoulder and about 15 % more at the neck). The nominal capacity is
    only the vessel's name.
  - **The liquid's level** is the height where the inside's volume below it is what the vessel
    holds, condensed (found by halving): a cone fills faster as it narrows.
  - **On the screen** a vessel is drawn as wide as before (by its nominal capacity) and as tall as
    its standard's proportions; its silhouette is its outside profile.
  - **The tracers' surfaces.** A straight piece turned about the axis is a cone (a cylinder, a flat
    ring): a quadric. An arc turned about the axis is part of a torus, which has no quadratic. The
    truth's tracer meets it where the torus's quartic changes sign, found by stepping along the ray
    within the patch's bounds (its heights, its rings about the axis, its arc's angles) and
    halving, to 1e-13 of the distance. The pass's takes the quartic's roots in closed form
    (Ferrari's, from where the ray is nearest the axis), each made exact by three of Newton's steps
    on the distance to the torus itself (Stage 33). An arc centred on the axis is a sphere, a
    quadric. Held to closed forms: a beaker's upright band traces within 1e-9 of the glass
    cylinder's closed form, a profile ball as the ball; each arc's first crossing is a fine search
    of its quartic's; and every surface of every vessel names the media on its two sides alike (no
    crossing from a medium into itself).
  - **A pixel's history follows how its body lies.** Its key (§12.2) holds its body's shape, its
    turn, what lies in it and where it stands: moved, its pixels read their new rays, never keep
    their old ones.
  - **A vessel's print** (Stage 345; the user, 2026-12-08: "some of them should have marks on the outside of the
    glass, and I want it to be visualized ... just like the markings of real lab equipment"). A graduated kind is
    printed in an enamel (`print` in `data/glassware.json`; the enamels' reflectances surfaces of
    `data/optics/media.json`: a white, a burette's amber, a syringe's black) on the outside of its glass, on the
    side that faces the eye:
    - **Its marks** (`glass::Vessel::marks`, made with the shape at build time): a line at each of its marks
      (`marks_ml`, or a cylinder's, a burette's or a syringe's `graduation_ml`), longer at each `major_ml`, longest
      and numbered at each `label_ml`, each at the height its volume stands at (`level`; a burette's reading counted
      down from its zero line; a syringe's from its plunger fully in). None stands past the last, its nominal volume
      or its scale's end ("no mark beyond the last mark of the vessel, in the beaker case 250ml"): the glass from
      there to its brim is bare. A vessel's volume has no line at its floor; a scale read from its zero has its zero
      line. A pipette's and a volumetric flask's one mark is a ring round the glass.
    - **A piece's print is its own.** Its marks are off their true volumes as its readings by them are (§13,
      Readings; Stage 50, 52): by its marks' error or its class's tolerance, as drawn from the lab's seed, one scale
      `f` for the piece; a value printed stands at its true volume over `f`, so that what the liquid is seen against
      is what it is read as.
    - **Its look**: a line at each mark from a place a little left of the middle facing the eye, its rank's length
      round the glass (`minor_mm`, `major_mm`, `label_mm`), `line_mm` thick; a numbered line's number after it,
      `digit_mm` tall, its middle on the line, its digits a plain sans of strokes (`lab/optics_print.hpp`). Each place
      round the outside is seen where the eye sees it, `r sin(s / r)` across (its ends drawn nearer each other as the
      glass curves away).
    - **In the pass** the print is a thing of the lab in front of its vessel, on its layer (Stage 22: `OpticsBody::Print`):
      opaque, of its enamel's surface, lit by the room; every place within half a stroke's width of one of its strokes.
      Its strokes are laid out each frame where the vessel stands, carried, turned or upside down, in the screen's
      pixels; the pass reads them in order along the vessel's axis as seen (a search for the first that can reach a
      place, then those that begin before it), each of a pixel's 4 x 4 places as a bar's are. The truth reads it
      through the same source, and against its own 64 rays a pixel (a print's test, Stage 345). Seen through the glass
      from the back, the print on the far side is not drawn: the print faces the eye.
- **The truth** for the GPU (`O4`) and the two invariants is independent of the renderer: a
  brute-force average of a fine grid of sub-pixel rays, each traced exactly, every band read.
  From Stage 24 each ray is traced in three dimensions through the body's own surfaces by the
  general tracer, with no map, no interpolation and no footprint (until then the truth had a
  tracer of its own, for upright cylinders and the prism only).

**Demo subset:** absorption, reflection, thermal emission, analytic haze, daylight, fixed exposure
(§12.3); every layer a texture with constant weights (the live composition, the powders by mass,
the rubber, the lit wall); pure water's absorption; then refraction and Fresnel as a separate stage.
**Status:** Stage 10 implements §12.3 by the method of §12.2: spectral textures (§12.1) with
constant weights (the live composition, the powders by mass, the rubber, the lit wall) and line
lists, the room's light in energy bands with moving points, each pixel's history kept by its
content key and points by need, gamut mapping onto sRGB, and pure water as measured. The glow of a
hot solid was its exact colour, added outside the history (until Stage 21). Stage 11 adds refraction and Fresnel
through each vessel's glass and liquid, with dispersion, the bench's drawing seen bent, and the
prism demo: a prism of flint glass (N-SF11) traced through its flat faces, before a slit of white
light in a dark room (`make prism`). Stage 20 makes each pixel the light of all its rays (a
general tracer on the CPU, a refraction map for each body, the wall as a table read exactly), and
gives each vessel's glass its real thickness. Signed off by the user on 2026-11-20 (Stage 20).
Stage 21 adds layers of refraction: what is held is seen in front of what stands, a ray followed
through every layer by the bodies' maps, each body read where the ray crosses it, a hot solid's
glow a light in the pass; no outline is drawn, and a vessel's floor is glass. Signed off by the
user on 2026-11-20 (Stage 21). Stage 24 gives every vessel its whole shape: glassware to its
standard (the low-form beaker, the conical flask, the screw-neck bottle), one profile read by the
lab's capacity, the liquid's level, the silhouette and the tracer (arcs as tori, traced
numerically), a map for each band of a curved vessel's rows read along each row's outline, made
before the game runs, and the truth traced in three dimensions; rays bending up and down in the
renderer is Stage 25's. Stage 29 traces a pixel's own rays in the pass (a beam's reading and the
mean of its rays' corrections), which draws a vessel at any turn and what lies in it (Stages 30 to
32); Stage 33 makes it fast (beams kept, corners shared, a budget of rays: the display's 120 frames
a second on the machine it was measured on); Stage 35 makes it the only renderer: the maps, their
store and the tables of a held vessel's rays are removed. Open in it (`docs/TDD_35_ONE.md`,
`docs/TDD_33_FAST.md`): a prism's slit where a ray is turned back inside the prism, and a pixel in
ten thousand that stops asking for rays while visibly off the truth (the GPU's settled picture has a
handful; they are not single precision's: the same source in double has them, `O16`). Stage 42
builds an image's weights for an emitting texture (a screen), the spectrum probe (§12) and a view of
the room (below). The rest of the full design (lights besides the room's, gradient weights and
an image's for the other effects, Voigt lines, band gaps, fluorescence, ultraviolet and dark modes,
Rayleigh and Mie auras, light cast through glass onto a surface (caustics, a rainbow on a wall),
adapted exposure, Display P3 output) is specified and not built.

**A view of the room** (Stage 42; §13.1). The screen's room (the cabinet, the bench, the outbox) is
seen from 1× to 16×: the room is laid out anew at the view, every body, the wall's drawing and the
depths (the wall's distance, a layer's gap, the room's cube and its middle) scaled with it, so a view
is the same room larger (`O18`: for what lands on the view's own screen) and shows what is finer (a
screen's subpixels). The wall's ruling is drawn as the pixel strips 1× paints, and a glassware
vessel's axis stands on a whole pixel of the layout, so 1× is unchanged and every view is its
geometry scaled. **A view's change resamples the settled pixels** (the user's word: pixels start
from the settled ones, a small change settles almost at once, nothing is traced while the view
moves, and each pixel is computed once after it stops). While the view moves (it changed within the
last 120 ms of the screen's clock: its frames' seconds summed, not the machine's, so a play's view rests after the
same frames at every run, Stage 280) the scene stands at the view it was made at, its pixels kept as the anchor, and a pass
(`OPTICS_RESAMPLE_PASS`, the same source) shows them carried to the view now (between pixels' middles
closer, the mean over a pixel's span further out; beyond what the anchor holds, the room's picture at
1× where some view has shown it, every anchor folded into it as the view starts to move, and the bare
wall where none has, Stage 330; zoomed, past the screen's edge too, the room there as the view lays it out,
its ruling continued, Stage 333), tracing nothing. The screen past the view (the panels, the top bar)
is left as it is: a panel's pixel the pass leaves clear stays clear (Stage 330: written opaque, it
showed black while the view moved). At rest the scene is made once at the view and each pixel starts from
its anchor's state carried to it (its estimate and corrections, the fewest of its points, its noise),
its content key's colour part the scene's and its shape parts none: its first frame reads its fixed
estimate, and the drift rule keeps its history or starts it again, as for any change of content
(`O20`). The probes read the room as laid out, whatever the view.

**Reflection traced; each material's own index** (Stage 78, `docs/TDD_78_REFLECTION.md`; the user's word: "just like
we simulate refraction, we also need to simulate reflection ... randomly reflect/refract sampled rays depending on the
angle of attack of a ray, and the averaging will make it look as it should"). Until Stage 78 what Fresnel turned away
showed one radiance, the room's faces' mean, and every liquid bent as water.
- **Each material's index, complex where it absorbs.** An index is `n + ik` at each nanometre: a Sellmeier formula or a
  Cauchy fit (a clear dielectric, `k` nought), or a measured table of `n` and `k` (`nk_table`: a metal, its points
  the source's own, read between them linearly in the dielectric function `ε = (n + ik)²` against the photon's
  energy, as such sources tabulate it). A metal's `n` may be under one; its `k` large. A vessel's liquid takes the
  index of its liquids by their volumes (water's for a solution, mercury's for mercury; a solute's share is not
  modelled, §20).
- **Fresnel with a complex index** (Born and Wolf §13.2, unpolarised: the mean of the s and p waves' reflectances),
  exact for light arriving from a clear medium; at a metal what is not reflected enters and is absorbed within its
  skin depth (tens of nanometres: the ray ends there, absorbed). Liquid mercury from air at normal incidence turns back
  about 0.78 of the light at every visible wavelength.
- **A metal turns back without a branch.** What goes into it is lost, so a ray that comes to a metal is always turned
  back, carrying R of its light: a pure function of where it starts and its wavelength, so a beam that meets mercury
  is its mirror image, kept and shared as any beam (Stage 33), sharp from the first frame.
- **A clear surface's first reflection is a ray of its own** (Stage 109, `docs/TDD_109_CLEAR_REFLECTION.md`; the
  user's choices, 2026-12-01: the front reflection now, walked as a mercury mirror's ray is). Of what a body's clear
  surfaces turn away (Fresnel's unpolarised reflectance, by wavelength), the first clear surface a ray meets (the face
  toward the eye) sends its share along its mirror direction as a ray of its own, walked from that surface by the same
  walk a ray mercury turns back takes (`ray_met`'s second leg; the truth's `exact_ray` from a `MirrorStart`): turned
  back toward the eye or sideways, the layers in front of its body's (something held is seen in it), heading away, the
  layers behind; then the room's faces, the wall, far off. What it brings (what it met, and the room where it ends) is
  that share's light; the ray's own walk goes on through the surface as before. What the later surfaces turn away
  shows the room's mean. The pass's tracer and the truth's keep that surface's share, place and way alike, and a kept
  beam keeps the mirror's share and its light at its nodes, so it shows from the first frame; a clear vessel's pixels
  follow every body of another layer (§12.3's history: what its reflection may meet). (The later surfaces:
  the next bullet, Stage 133.)
- **A later clear surface's reflection is a branch, walked once** (Stage 133, `docs/TDD_133_INNER_REFLECTIONS.md`; the
  user's rules, 2026-12-01: "second walked, rest drawn"; "reflected rays may not be further reflected"). A ray splits
  only at the clear surfaces its own path crosses: each one's share turned away starts a branch there, along the mirror
  direction, in the media the ray came from. A branch is the body's own tracer started from that state (which never
  follows a reflection: what a branch's surfaces would turn away shows the room's mean), so it leaves its body on a
  fixed path, its glass, liquid and surfaces shaded as any met body's; then it is walked as the first surface's is.
  The truth sums every branch (linear in the surfaces met). The pass walks the first surface's branch and, as a third
  leg, the strongest later one (exact from the first frame); a correction's ray draws one later branch by its seed in
  proportion to its share and stands it for them all, so the corrections bring the rest (`O27`).
  **A later branch is kept as geometry, not light** (Stage 169, `docs/TDD_169_BRANCH_GEOMETRY.md`; the roadmap's
  T-REN-3): what it brings is the body that turned it doing what it does (its pass and chord there, where and how it met
  it) to what comes from beyond it (the wall where it lands and anything after: light), by its share. A ray and a kept
  beam keep that, and colour it where they are read, with what the body holds then: a change of a body's colours alone
  traces none of its beams (its colours are not of its shape tag), and its reflections show the colours it has now.
  **What a beam's legs bring as light is held to the bodies whose light it is** (Stage 281,
  `docs/TDD_281_BEYOND_GEOMETRY.md`): the body a beam's later branch meets next past its first meeting of its own is
  kept as geometry, as its own is (which body, where, its pass, its chord, what it absorbed; the user's choice, the
  hybrid), and coloured where the beam is read; what comes from beyond it is kept as light. Every body past that one
  (its own met again too), the next one of a way whose next is not the beam's, and every body the first surface's
  mirror meets (none, measured), up to four a beam, is the beam's guard. Each body's light has
  a tag (everything of it the shading reads: its rows exactly, its temperatures where they show, its glow and bubbles); a kept beam keeps
  their tags and is traced again where any of them changes, and one whose legs met more than four is traced at every read.
  The colours of the bodies behind a body are not in its beam key: a change of colour traces again only the beams that
  met it, of any layer (a body's own layer's too, whose light no key held before: O12 failed in Le Chatelier's tubes).
  The colours stay in what a pixel's history follows, while the corrections bring light (Stage 170).
- **The limits the picture is drawn with** (Stage 465, `docs/TDD_465_ZOOM_MEASURED.md` §10; the user's choice,
  2026-12-14, on each one's measured gain and its pictures beside the picture with none). The GPU's passes are compiled
  with five limits on a ray. The truth and the CPU's frames keep none: they are the picture the limits are held to.
  (1) No later branch is walked: its share crosses the body whose surface turned it as the ray itself did (the same
  pass and chord, coloured where the beam is read) and brings the wall's light at the pixel. (2) A ray is traced at one
  wavelength, 550 nm, and the spectrum's rays land where it does; a prism's and a grating's are traced at four. (3) A
  ray turned back inside a body goes straight on with what its surfaces passed, (4) as does one that has met four
  surfaces of a body. (5) A pixel whose rays all go one way asks no corrections: its beam's estimate is shown as it is.
  Where vessels fill the screen the frame is a third of what it was (Le Chatelier's tubes in their bath at 6x: 61 ms to
  21) and a still bottle's frame while it settles there goes from 19 ms to 5; under 1 % of a picture's pixels differ
  visibly from the picture with none (the study's thirteen plays; ctest `pass_limits` holds a bottle's frames to 10 in a thousand).
  `make run FULL=1` shows the picture with none, and the screenshots' `O4` holds that one to the truth. Refused, as
  measured: what stands in a vessel drawn flat (44 % of the frame, and its glass lost).
- **Lifted while the frame holds** (Stage 484, `docs/TDD_484_LIMITS_BY_THE_FRAME.md`; the user's ask: the limits turned
  on and off by the frame rate, as the passes are shown while others compile). The five limits are the picture's
  level 0, where it starts; a level lifts some, in the order of what lifting shows for what it costs: (1) the
  meetings (sixteen a body, four turnings back), (2) the branch inside a vessel, (3) the four wavelengths, (4) the
  one-way pixels' corrections: the picture with none, the truth's. The limits are a frame's values, not a pass's
  constants: the host gives each pass the level's five numbers in its parameters, so a change of level compiles
  nothing (2 to 4 % of a heavy frame, against constants). `lab::Detail` sets the level beside the rays' governor,
  from the same two numbers a frame (its time, its CPU's part) and the pixels read by rays. A frame's time shows no
  room under the target (a display hands out whole refreshes), so a lift is a trial: after half a second of kept
  frames, the rays' budget whole, the level goes up through every step not known to fail under this load (a light
  bench is at the picture with none in one lift, its pixels traced again once). Where the lift's frames miss, the
  level comes down by what they missed by (each step counted at its usual cost), every step passed on the way is
  known to fail under that load and is tried alone after, and the wait of the first of them is four times as long (to
  a minute), so a steady load tries what it cannot afford ever more rarely; a load fallen by a quarter is tried anew.
  Frames missed under a load come by itself (a view come closer, a pour) lower the level the same way, to level 0 at
  the lowest, where the rays' governor cuts its budget as it did; while the level is over 0 a missed frame lowers the
  level and not the rays. Frames are missed where the last ten took a refresh and a quarter more than their own (two
  dropped refreshes, or every frame an eighth over): a late frame the next one makes up (a display's pacing) and one
  slow frame are no trend, and neither lowers the level nor starts the wait again. A lift moves the level's tag in a
  refracting pixel's shape key, and in the small part of its key (Stage 517: in the large one, a sum of hashed tags, a
  float rounds it away): what was kept of its rays (a lattice corner, a kept beam, its history) is traced again, in
  turns where they are many (Stage 464), and a pixel at rest
  asks again; a lowering traces nothing again (what was traced with fewer limits is the better picture and costs no
  more: the bottle lowered at 6x, TDD 484 §3). The governor off (a setting; a timing): level 0; a limit the
  environment asks (`make run FULL=1`) is that at every level. O40.
- **A lift is taken up in turns, and judged once it has settled** (Stage 521, `docs/TDD_521_LIFTS_IN_TURNS.md`). A lift traces
  again every pixel a vessel bends, and each then asks for its corrections: a load of its own, as a view come to rest is.
  It is taken up tile by tile (the GPU's groups, in a random order), as many tiles a frame as hold 4,096 of the pixels
  read by rays, half as many after each frame that misses (1,024 at the least), a tenth more after each that keeps
  (`lab::LiftTurns`). Until its turn a tile's pixels and corners are keyed
  by the lifts before: their kept rays hold (a beam that stands where nothing moved by its rays, too: Stage 518's rule is
  told the shape by the same lifts), what they hold changes colour as ever, nothing waits; a corner of the pixels'
  lattice is lifted with the first tile it touches, so no pixel is traced by corners from before the lift. The frames
  of a lift are not its level's: while its pixels are traced, and while they ask for all the rays' budget gives, the
  level stands and the rays' governor has the frames (a lift begins with the budget's least, 15,000 points: a resting view's budget is whole
  for want of asks; it raises and cuts the budget; nothing is judged by a cut made while tiles are
  still being lifted). The level is judged by its frames from there. A lift whose corrections take the whole budget for four
  seconds, or whose frames miss where the budget has no answer (at its least, or a cut of it bought nothing) and the
  turns are at their slowest, is taken back, and what its pixels still ask is not held against the level below; another load ends the wait.
  A level is kept where its frames keep the target on the mean (the last 48, to 3 %), not where each is only within a tenth
  of it. A view come closer (the pixels read by rays a quarter more than when the level was lifted, as the rays' budget has it) is at level 0 at once, and
  lifted again once it has settled: an arrival is never traced at a wider view's level. O40.
- **The room's faces are ruled as the wall is** (the user's choice, 2026-11-27: a mirror shows them): each face but
  the wall a white plane ruled a line each way every square of the bench, its edge cells black, read exactly (its
  mean is the faces' mean of before, `beyond`). A ray that comes to a face is put at its own place on it.
- **A ray turned back meets the room's things in three dimensions** (the user's report, 2026-11-27: held items and
  things beside the mercury were not seen in it; the user's choice: "Give them depth"). A ray that leaves a body turned
  back toward the eye or sideways (by a mirror, or held in a rim's glass) no longer goes straight to the room: it meets
  the nearest of every body in the room (Stage 114: of each layer in front of its own, the user's rules), a vessel by
  its own surfaces, **a flat thing as a box as deep as it is wide**
  standing on its plane, its picture on its front and back as drawn, on its sides with its width laid along its
  depth, on its top and bottom its edge row (where the picture lets light through, the ray passes); four such meetings
  at most, then the room's faces. A ray heading on toward the wall sees a flat thing where it crosses its plane, as
  before. The panels (Supplies, Storage) are the screen's, not the room's: no ray meets them so. A mirror's pixels
  follow every other body in the room (its signature of them), so a thing carried past it is seen moving in it
  (Stage 114: a thing held in the hand; one beside it on the bench is no longer seen in it, the user's choice).
- **A flat thing with a gloss** (a burner's metal, a balance's pan): a surface may name an index; it then turns back
  `R` of the room in the mirror direction beside its diffuse share, `1 − R` (not yet built: TDD 78, open).

**A ray's next body** (Stage 83, `docs/TDD_83_NEXT_BODY.md`; the user's word at Stage 71: "when a vessel is inside a
vessel - rays should be rendered as entering the outer vessel, and then proceeding to hit any surface along the way
and reacting accordingly, including the inner vessel. For example, a ray may enter the outer vessel, then enter the
inner vessel, then exit the inner vessel, and then exit the outer vessel, and only then reach a wall"). Until Stage 83
a ray left a body for the layer behind it, a neighbour on its own layer unseen, and a vessel standing in another was
drawn on the layer nearer the eye, in front of the other's glass and liquid.
- **A body has a depth of its own** (`OpticsBody::depth`: pixels away from the eye from its layer's plane; nought at
  first): its axis stands at `-layer × gap + depth`, in both tracers, and a flat thing's plane with it.
- **A body may stand in another** (`OpticsBody::within`: the index of the one it stands in). It is on that one's layer
  at its depth (the lab's `stand`: a test tube in a beaker, in an ice bath).
- **A vessel complex** (Stage 114, `docs/TDD_114_PASS_COST.md`; the user's rules): the glassware of one layer that
  stands in one another or whose rectangles on the screen overlap (a tipped vessel by its turned box), four bodies at
  most, by how deep each stands and then as given. A body made to no standard (a pour's stream's piece, a plain
  cylinder) is a cylinder with no ends, bounded by its rows: it joins none. A complex is traced at once: at each step
  the ray meets the nearest surface of any of its bodies, each read in its own frame (its own turn, its own scale), the
  ray's way kept in the first one's.
- **Where the ray is, is the deepest standing body of the complex it is in.** A body standing in another is inside it:
  within its outside its glass and its core are its own, and around it is whatever of the other is there (its liquid,
  the air over its liquid). So a surface between the two bends and turns light away by both their indices (a tube's
  glass from the water around it, not from air), and what the ray goes through is taken by the medium it is in. What
  of the outer one lies within the inner one (its liquid's level) is not met there; a ray that leaves the inner one
  comes into what of the others it is still in is at that place (their states: its liquid, the air over it, or its
  sediment, where it ends), or air. A body whose core it is in but over whose rim it now is, it has left by its mouth.
  Bodies that only overlap stand as deep as each would alone: leaving one, the ray is in air.
- **What each body of a complex does is its own**: what its surfaces pass and turn away, what its glass and its medium
  take in, its liquid's chord; each body the ray met is one of its four, in the order the ray first met them.
- **A ray's walk** (the user's rules, Stage 114): from the eye in, a layer at a time, **each layer once**, and in each at
  most **one complex** (the one its line meets first) and the layer's flat things where its line, as it arrives,
  crosses their planes. Heading away from the eye, it goes on to the layers behind; turned back toward the eye or
  sideways, to the layers in front of the one that turned it, the nearest thing of each (a complex by its surfaces, a
  flat thing as a box as deep as it is wide), while it comes on toward the eye. Then the room's faces. **Nothing meets
  another thing of its own layer**: vessels side by side do not see each other, and a mirror shows the layers in front
  of it, not its neighbours (the user's choice, dropping Stage 78's). A ray may go through a thing on every layer.
- **Tubing** (the user's rule for Stage 96 and after): each tubing complex on a layer of its own in front of the placed
  layer, passing in front of placed things; its first section, into a vessel, joins that vessel's complex.
- **A pixel's history follows what its rays can reach** (`O12`): a body's signature follows the bodies of the other
  layers that share its rows, and its own complex.
- **The pass's cost** (Stage 114): the passes that trace are compiled twice, with groups (`OPTICS_GROUPS`) and without
  (a complex of one body: the group's tracer no code of the pass, and no pixel pays its registers); the host runs the
  first only over the rectangles whose rays may reach a complex of more than one body (`cg_optics.rectangle_groups`).
  A body is traced in one place of the walk (the GPU's compiler writes every call out where it is made).
  (Stage 96) The host runs the passes in runs of one pipeline: every rectangle's corners, then every rectangle's
  pixels, a barrier only between the two (a barrier or a change of pipeline between two dispatches costs 1.2 ms on
  the machine measured, and a tube is a rectangle a footprint). No pass reads what another of its kind wrote: a
  corner is traced for what stands at its place, and a pixel in two rectangles is the first's by where it is.
- **The pass's digest** (Stage 242): the pass's own frames, stepped on the CPU through the plays a host times
  (`data/plays`: the bench settled, carried, poured and stirred; tubes standing in a bath; a body in another; mercury;
  the long-wave camera; the spectral viewer; layers; a prism; and, by what those left unrun of the source (Stage
  252: `make pass-coverage`), glass tubing, the lamps, tubes carried free, two liquids side by side and
  Torricelli's tube), in double and in single precision as the GPU steps
  them (the lean pass's step first), come at every mark of a play to a digest of every sampled pixel as it stands:
  its history, estimate and aux, and its colour, bit for bit (`lab::optics_frames_digest`; `chem_tool study pass`,
  which prints with it the work the frames took: pixels read, rays, corrections, walls found, pixels the lean pass
  stepped). Two builds of the per-pixel source that print the same digests came to the same bits through every
  frame. A change of the source says which of two things it does and is held to it (`make pass-ab BASE=...`): **the
  same bits**, every digest the base's; or **the same picture**, where bits moved, no pixel of any mark further
  from the base's than 1 on the eye metric (an eighth of what is visible). Anything else is a change of the picture
  and is the user's to approve. The digest is no record in the repository: it is made at both commits on one
  machine, so another machine's sine or a scene composed otherwise is on both sides alike. The plays run on a clock
  that counts their frames, so a run is the run before it. **A pixel begins as a GPU's invocation begins**
  (`OpticsFrames::fresh`): the source's per-thread globals are what they are declared as at every invocation on
  the GPU, and what the last pixel left on the CPU's builds; frames whose corners and pixels each begin with them as
  declared are, bit for bit, the frames that keep them, and a global with no initialiser (garbage on the GPU) does
  not build. A global declared under a condition of the preprocessor is set under the same condition (Stage 247):
  a build that has not the global has not its statement. **Every pass compiles off the GPU** (Stage 259): each of
  the host's passes' sources, assembled as the host assembles it, is compiled by the shading language's own
  compiler at every gate (ctest `shader_compiles`), and what a pass holds is counted from its SPIR-V and held
  (`tools/pass_budget.json`; Stage 279: within 2 % over the record, on every machine alike): its instructions, and
  its `main` with every call written out where it is made, once constants are carried through. What the device takes to compile a pass cold is measured in a window
  (`make compile-cost`), and does not follow that count: a change's gain there is measured, not reckoned. **What each pass takes of a frame is measured by a play's mark** (Stage 272, `make pass-times`): the
  host's list ended after each kind of pass and the device waited for, a base's or a stubbed source's frames turn
  about with the tree's, a difference kept only where the turns do not meet. Code a frame does not reach costs it
  nothing there; a waited mark's milliseconds compare versions and passes, and a player's frame is the unwaited
  one.
- Held by `O9` (the pass's rays the truth's) on a test tube of copper sulfate solution standing in a beaker of water
  seen through the beaker, a tube standing above its bath's liquid and two cylinders crossing at different depths;
  by `O15` and `O16` on the same; by `O29`, a closed form; and (Stage 114) the plain build's walk held ray by ray to
  the reference's on scenes with no complex (`test_walks.cpp`, `optics_ray_plain`).

**Bent cylinders** (Stage 96, `docs/TDD_96_BENT.md`; the user: "Rendering bent cylinders as tubes"; built: the
truth's tracer, the scene, the pass, on the GPU in the tubes' scene; the bench's tubing is Stage 97). Until Stage 96 the one shape that bends light is a vessel turned about its own upright
axis: every patch a quadric or a ring of a torus about that axis, one frame a body (a turn about the eye's axis),
what lies in it one surface across one "up". A tube (§6, Tubes) is none of that: it runs along a path in space, and
what it holds lies along it.
- **A patch may have a frame of its own.** A shape holds **pieces**: each a frame (a turn in space and a place,
  no scale: `p' = R (p - o)`, from the shape's frame into the piece's) and the patches read in it. In its own frame a
  patch is what it was: a quadric with no cross terms, or a ring of a torus about the frame's y. A ray is taken into
  a piece's frame, met there, and the normal brought back by the same turn; lengths along the ray are the same in
  every frame, so the nearest meeting of all the pieces' is the nearest. A shape with no pieces is read as before,
  to the bit.
- **A turn's sweep.** A torus's ring may be bounded about its own axis as well: from its frame's x toward its z by
  an angle under a half turn (until now only by a box: quarters).
- **A tube's shape is made from its path** (`chem/path.hpp`: straight runs joined by arcs at the vertices'
  fillets), its bore and its wall. A straight run is one piece, its y along the run: an outer cylinder (glass
  within, what is around it without) and an inner one (the core within), between the run's ends. An arc is one
  piece, its y the arc's axis and its origin the arc's centre: an outer and an inner ring of a torus over the arc's
  sweep. Where a piece ends the next begins, on the same circle with the same tangent: no surface lies between
  them, glass goes on as glass and the core as the core. At each end of the tube the glass ends in a flat ring and
  the core in a disc across the bore (its mouth). The volume within the inner surface is the bore's section times
  the path's length exactly (Pappus, for the arcs): the volume the core gives the tube (§6).
- **What lies in a tube lies along it**: its **slugs** (§6), each from a length along the path to the next, each a
  liquid or not (a gas, a void). Between two slugs the bore is crossed by a flat interface: in a run a plane across
  it, in an arc a half-plane through the arc's axis. A ray meets an interface as it meets a liquid's surface in a
  vessel (it is what lies in the body, not its shape: when a front moves, the shape stands). Where a ray is in the
  core, it is in the slug that holds that place, read from the piece it is in (in a run the place along its y, in
  an arc the angle about its axis).
- **Each slug has its own medium**: its own index, extinction and absorption (water against air, and mercury, a
  mirror, against either), so an interface bends and turns back light by the two slugs' indices, the wall by the
  glass's and the slug's that touches it there, and what a ray goes through is taken by the slug it is in. The
  pass keeps one chord of a tube for a ray, the slug's that holds most of it (a ray within a bore's length of an
  interface: §20); the truth each slug's own. A slug's temperature is read where the ray is along the path, not by
  the screen's row. A droplet that rides in a gas and a bubble in a liquid (§6: less than half a bore's length) are
  not drawn.
  *Built (Stage 96)*: each liquid slug its own liquid's absorption, a **band** of the body as a layered vessel's
  layer is (§12.2, Stage 47), lying along the path: a slug holds one of its item's layers (`OpticsTube::Slug::layer`)
  or the item's liquid as a whole, and a pixel shows the band of the place along the path that the tube is nearest
  there as seen (`tube_along`). The liquids of one tube bend light by one index, the item's liquid's, as a vessel's
  layers do: two liquid slugs in a row meet with no interface to a ray (water against mercury in one tube: Stage
  102's to give).
- **Found by where it is.** A tube's box is its path's in three dimensions (not its rectangle's size taken as a
  depth: a run into the depth is small on the screen and long behind it); each piece has a ball around it, and a ray
  that misses the ball is not taken into the piece. On the screen a tube is over a pixel where the pixel lies
  within the outer radius of a piece's centre-line as seen (a band about each run and each arc): the passes that
  trace run over the pieces' own rectangles, and the grid of the room's squares lists a tube only in the squares its
  pieces reach, so a tube bent round a corner of the bench does not make the whole of its rectangle its own.
- **Sections and layers** (the user, 2026-11-29: "For tubing as a vessel in a vessel, only the tubing section which
  is in the vessel is part of the complex, the not tubing section is not, and should not be rendered as such. This
  allows two elements connected by tubing to construct a siphon to be representable as two complexes separate, or
  even three complexes if the intermediate tubing is counted as a third separate complex from the others"; and, as
  the renderer's session relayed it: "Each tubing should be placed in a new layer in front of the placed layer ...
  A single tubing complex may not cross itself, but multiple tubing complexes may overlap, by each being allocated a
  dedicated layer ... regular tubing may pass in front of placed elements, and that's intended"). A tube is drawn in
  **sections**, each a body: the stretch of it within a vessel it enters is of that vessel's complex (Stage 114:
  the bodies of one layer that stand in one another are traced at once), inside it, bent by what is around it there;
  the stretch between vessels is by itself, on a layer of its own nearer the eye than what stands on the bench, and
  passes in front of it. A tubing does not cross itself; two may lie over each other on the screen, each on its own
  layer. A section is that stretch of the path cut flat across (as a tube's own end: a ring of glass and a disc
  across the bore), its pieces at their places along the whole path: what lies in the tube is given along the path,
  whichever section shows it. A path's own depth (away from the eye) is each piece's, about its body's.
- **Tubing layers** (the user, 2026-11-29: "if a tubing does not cross any other vessel in the layer and no other
  tubing, it may reside within the default placed layer, as an optimization ... tubes which connect a vessel to a
  tubing layer ... go across layers and should be handled carefully. They go across in z space, and should be
  considered as elements of both layers. Once the bridging tube reaches the tubing layer - the rest of the tubes are
  just of that layer and may go in front of vessels of the placed layer"; of the bridge: "when a ray checks the front
  layer it might reach that tube, and the same is true for the back layer. The only difference is that if a ray
  reached it once in one layer, it cannot reach it again in another layer, it's the same vessel"; "the bridge should
  count as a member of all layers it goes through").
  - **Where a tubing lies.** One that crosses no other vessel of the placed layer and no other tubing lies in the
    placed layer itself, with what it joins: no layer of its own, no bridge. Otherwise it has a tubing layer, nearer
    the eye than the placed layer; tubings that do not lie over each other on the screen may share one, and one that
    lies over another has its own.
  - **Three kinds of section**, where a tubing has a layer of its own. *The vessel's tube*: the stretch connected to
    a vessel, wholly in that vessel's layer and of its complex (cut at the vessel's rim). *The bridge*: the stretch
    from the vessel's tube to the tubing layer, which goes across in depth, toward the eye, from the one layer's
    plane to the other's. *The rest*: every stretch from one bridge to the next, wholly in the tubing layer; it may
    pass in front of the placed layer's vessels.
  - **A bridge is a member of every layer it goes through** (the vessel's, the tubing's, any between): a ray that
    comes to any of those layers may meet it there, with that layer's complex where it lies over one. It is one
    vessel: a ray that has met it in one layer does not meet it again in another.
  - Laid by the bench (Stage 97: which tubings need a layer, which may share one, where each bridge goes); drawn and
    traced here. A bridge is laid aslant, going on along the tube as it crosses in depth (the tubes' scene's: 6 cm
    along for two layers' gap): one straight toward the eye is seen along its bore, a dark spot of the solution's
    whole depth.
- **A pixel's history** (`O12`): a tube's shape tag takes its path, bore and wall, never its slugs; its content tag
  its interfaces and which slugs are liquid. An interface is drawn to a 16th of a pixel along the path (Stage 445; a
  64th until then: a thermometer's column creeping in its bath crossed one every other frame, and its bath's pixels
  whose rays pass the column's end had their beams traced again before their histories settled). Where an interface has moved, the rows that stand again are those of
  the stretch of the path between where it was and where it is, the tube's width about it: a front rising in an
  upright run reads again only the rows it has passed.
- **Limits.** A shape from a path holds 64 pieces at most (the pass's loop), a tube 16 slugs (§6: its row of
  cells). A longer path is two tubes joined (Stage 97: a real bench's way). One bore and one wall a tube; glass
  only.
- Held by `O30` (closed forms: a piece's frame, a tube seen across, a turn, an interface) and `O31` (a path's shape
  is closed) in the truth's tracer and the pass's; by `O9`, `O15` and `O16` on a straight tube, a quarter turn, an S
  in depth and a tube half full with its front moving; and the pass's cost on a bench of ten tubes
  (`make pass-cost`).

**A vessel's liquids, each its own medium** (Stage 127, `docs/TDD_127_STRATA.md`; the user, at Stage 99's sign-off:
"Please document the mercury thing and implement the mirror version on a later stage, but soon"). Until Stage 127 a
vessel's liquid bent light by one index, the mean of its liquids' by volume, whatever its layers: oil over water
bent as one liquid between the two, and mercury under water, left out of the mean, was a dark band (§20, Stage 99).
- **Strata.** A vessel's layers (§6) that mix with the one under them are one liquid to a ray; where two layers meet
  at a boundary of liquids that do not mix (§6, Layers of liquids that do not mix: the layer's `apart`), a new
  **stratum** begins. A stratum is a medium of its own: its index is its own liquids' mean by volume (as a
  vessel's one liquid's was), complex where it is a metal; each liquid's share of a mean, a stratum's or a
  vessel's one liquid's, is taken to a thousandth (with the shares as they came the mean moved by a float's last
  digit every dozen frames as the volumes drifted, and every pixel of the vessel began again each time: a beaker of
  oil over water was never read to the end). What a liquid holds of another dissolved (under a
  thousandth of the stratum's volume: dodecane's two parts in a million of mercury) is atoms apart and is not
  weighed. A stratum that is half a liquid metal or more is the metal (its other liquids not weighed); one that
  holds less of it (two liquids in one layer, before they part) is its clear liquids, the metal taking light by its
  extinction as a band does (Stage 99's reading, kept for that moment alone).
- **A boundary is a level surface** in the room, at any turn, as the liquid's top is (the level that holds the
  strata under it, §11): a ray that comes to it bends by the two strata's indices and loses what Fresnel turns
  away, or is turned back whole past the critical angle; onto a metal stratum it is turned back by the complex
  Fresnel reflectance **from the liquid it is in** (water against mercury turns back 0.73 head on at 589 nm, air
  against it 0.78), the rest absorbed in the metal's skin. The wall's glass meets the stratum that touches it
  there: glass against mercury is a mirror too, seen through the glass at the mercury's own height.
- **Where a ray is in the liquid, it is in the stratum that holds that place** (by its level, as it is in the
  liquid or the air over it by the surface's). The vortex and the sediment are as they were: a vortex hangs from
  the top, the sediment lies on the floor in the lowest stratum's place.
- **What is taken on the way** is as before: a ray's chord in the liquid is its way in every clear stratum, and the
  pixel shows the band at the place it looks (§12.2, Stage 47; §20). A ray never goes into a metal.
- **Four strata a vessel at most** (the pass's registers): a fifth and those over it are of the fourth. A split
  vessel's strata (§6, Side by side) are its left side's. A tube's slugs are as Stage 96 left them (one index a
  tube in the pass; Stage 102's to give).
- **A pixel's history** (`O12`): the strata's indices are of the body's shape tag (as its liquid's index is), their
  boundaries' levels of its content tag; where a boundary has moved, the rows between where it was and where it is
  stand again, with those any ray can reach from there (as for the top: Stage 33).
- Held by `O32` (closed forms at a boundary, in the truth's tracer and the pass's), and by `O9`, `O15` and `O16` on
  a beaker of oil over water over mercury, upright and tipped.

### 12.4 The long-wave range (Stage 46)

What a thermal camera sees (Stage 47): the long-wave infrared, **8–14 µm**, an LWIR microbolometer's band.
Visible light never reaches it (a camera's germanium optics are opaque to it), and it sees by what things
emit at their temperatures. It is rendered by **the same pipeline** as the visible, in another range of
the spectrum, with another mapping into colour.

- **A second range.** Every spectral row has a long-wave segment beside its visible one: 8000 to 14000 nm
  at 20 nm (301 values). Water's and glass's complex indices are measured (Hale and Querry; fused silica
  by Kitamura et al., a stand-in for borosilicate); the lab's things are grey bodies of a tabled
  emissivity; a wall of latex is grey; a flame is a grey gas and its soot (`docs/DATA_SOURCES.md`). An
  index n + ik enters the pass as the real index with its reflectance at normal incidence, and k as an
  absorption coefficient, 4πk/λ: glass and water are opaque in the band (a vessel shows its outer glass).
- **Its light.** The room is isothermal: its wall, its cube and the room in front are a black body at the
  room's temperature, and a pixel's points in the range are drawn from that body's light times the
  sensor's response (flat over the band), cut by equal shares of its signal (the visible light's energy
  table, the same construction). On that scale the room's whole signal is 1.
- **Every body emits by its temperature (Kirchhoff).** A layer that passes `a` and turns away `r` of what
  comes to it emits `θ_T(λ)(1 − a − r)`, where `θ_T` is its temperature's Planck radiance over the
  room's light at the same wavelength: in the long-wave range the black body's ratio, in the visible
  zero below 500 K (a hot solid's glow, which this replaces). A body's temperature is its cell's (Stage 53: a
  vessel's glass is each of its rings' own, read along its axis where a ray crosses it, and what it holds each of
  its layers' own, read by the level; both run continuously between their parts' middles, where heat crosses and a
  temperature has no step; what its contents do not pass or turn back they emit at theirs, what its wall takes in at
  the wall's); a
  stream is its source's; a lit flame is at its flame's temperature; the rest of the lab at the
  room's. *The thermal radiance theorem*: in a room at one temperature every point reads exactly the
  room's light, through any geometry (`O21`).
- **The sensor's mapping** (the camera, Stage 47): a pixel whose path meets a camera's screen reads in
  front of it in the visible, and at the screen its point moves to the matching point of the camera's
  frame and goes on there in the long-wave range (the same functions: refraction, reflection,
  absorption, emission), at a point of the long-wave light's shares. The pixel's colour is one step from
  spectrum to RGB: the band signal's mean → the camera's temperature (Planck inverted over the band,
  with its emissivity and reflected temperature) → its palette, filtered by what is in front of the
  screen and with that's own light added (`O25`). *A debug infrared view* (off by default) is the same
  mapping at the eye for every pixel.
- **One scene, complete at any view.** The frame can be anywhere in the room, on the screen or off it
  at a view: the scene keeps every body at every view, and its grid lies on the room's own squares
  scaled by the view, so any point of the room finds its bodies. A body can be hidden from a ray (a
  camera from its own frame).

### 12.5 A flame's light (Stage 82)

A flame shows what is in it: the flame test (curriculum experiment 10). Data: `data/flame.json`
(`docs/DATA_SOURCES.md`, "Flame emission (Stage 82)").
- **Atomic lines**: each element's neutral atom's lines in the visible (measured wavelengths, A_ki, g_k,
  E_k). In a flame at T a line's light is in proportion to g_k A_ki exp(−hc E_k / kT) / λ over the
  ground level's g (Boltzmann's populations; the partition function the ground level's g). Sodium's
  D lines, potassium's red doublet, lithium's 670.8, calcium's 422.7, strontium's 460.7, barium's 553.5
  and copper's 510.6 nm come out the strongest of their elements at the burner's 2200 K.
- **Molecular bands**: the alkaline earths' and copper's flames are their monohydroxides' colours (CaOH,
  SrOH, BaOH, CuOH; Meyerriecks and Kosanke's bands, Gaussians of 4 nm), each molecule's light calibrated
  against sodium's atoms at the lab burner's temperature (copper's atoms are barely excited there; its
  green is its CuOH's), at another temperature by Boltzmann's factor for each band's photon.
- **Brightness**: an element's light per mole is its atoms' Boltzmann sum against sodium's at the lab
  burner's temperature and its bands', times `per_mol` (calibrated: a fresh drop of 0.1 M far outshines
  the flame's own blue). A hotter flame is brighter by its Boltzmann factors.
- **The flame test** (`flame_test`): a loop dipped in a vessel's solution carries a drop (0.02 mL) of it
  into a lit burner's flame: the drop's share of each shown element's atoms joins the flame's load, which
  fades by exp(−t / 3 s). The load is the burner's display state (saved; in the digest only when it holds
  something), not matter: the drop is not taken from the vessel (`§20`). On the screen, a vessel holding
  liquid carried onto a lit burner is a flame test.
- **In the pass**: the load's light is added to the flame's mantle's glow (`GLOW_ROW`; Stage 313, below), each line's energy on
  the two nanometres either side of it in proportion to its distance from each (its light and its centre
  kept exactly), each band a Gaussian normalised over the nanometres; the pass, the truth and the spectral
  viewer read it as they read any glow. The scene's key changes with the load, quantised to 5 % steps of
  each element's amount, so a fading flame is traced again only as it changes by a step.

**A flame's fields (Stage 313; the roadmap's T-LIQ-6, R-LIQ-6).** A flame's shape is solved, not drawn
(`lab/flame_field.hpp`; data `data/flame.json` "field"; `docs/DATA_SOURCES.md`, "A flame's fields (Stage 313)"):
- **The solver** (run at build time by `chem_flamegen`, as `chem_glassgen` makes the glassware): an axisymmetric
  buoyant jet at low Mach number. Its gas is a mixture fraction Z, its temperature Burke and Schumann's T(Z) with
  the corner smoothed, its density the ideal gas's at T and the mixture's molar mass. Z and the soot are carried
  by MacCormack's semi-Lagrangian step (limited) and diffused, with viscosity and diffusivity as T^1.7. The flow is
  buoyant and expands where Z's diffusion heats it, and Dodd and Ferrante's projection solves its pressure
  directly. Soot forms where the mixture is rich and hot and burns where it is lean and hot.
- **Its channels**: four, each the mean through every line of sight (Abel's projection) on a grid of 16 across its
  half width by 48 up its box:
  - the premixed inner cone, a Bunsen's past its rich limit: a shell where Poiseuille's profile's speed normal to
    it is methane's laminar flame speed, its light by that speed;
  - the mantle: where the mixture is stoichiometric (a window in ln phi), times its scalar dissipation;
  - the soot: its density times Planck's ratio at 600 nm;
  - the hot gas: how much lighter it is than the room's air.
- **A ladder per burner**: the Bunsen's valve (gas and primary air together), the spirit burner's burning (what its
  zone burnt over the last step, a share of its wick's rate: `ItemView::burning`). Between two rungs the box goes
  straight, and each rung's grid is read at the same share of its own box, so the shape morphs and a valve's smooth
  turn is a smooth change on the screen. Nothing of it is state.
- **Drawn**: as up to three Cone bodies over the field's box that share its grid in the images' buffer (`MORE`: its
  start, 3, the channel and the long-wave channel, pixels of path a unit). `thing_at` reads the column between the
  cells' centres, and the shading is a Cone's (the path through glowing gas). The inner cone and the mantle emit
  by their emitters (below, "A flame's blue"), and the flame's metals glow in the mantle. The soot glows by
  heat: its absorption is its emitter's light over Planck's law at the flame's temperature (Kirchhoff's), so it is
  as bright as the emitter where it is thin, no brighter than a black body where it is thick, and it darkens what
  is behind it. In the long-wave the mantle reads the hot gas with `flame_blue`'s grey gas, and the soot its soot.
  Each channel's light is calibrated to the cone it replaced, by luminance (`match`). The flat tier draws each
  channel's outline, where its column passes a sixth of its most.
- **Measured**: Roper's flame height (within 30 % for the Bunsen below its rich limit, 40 % for the spirit
  burner), the puffing frequency for its bore (Cetegen and Ahmed, within 30 %), and methane's laminar flame speed
  through its measured points.

**A flame's blue** (Stage 498; `docs/TDD_498_FLAME_LIGHT.md`; `docs/DATA_SOURCES.md`, "A flame's light (Stage 498)").
What a sootless flame glows with is three molecules' light, each a table of energy a nanometre made ahead from its
measured constants (`tools/flame_light.py`, `data/optics/flame_{ch,c2,co2}.csv`): CH*'s bands (431 nm), C2*'s Swan bands
(474, 517, 564 nm) and CO2*'s continuum.
- The premixed inner cone: CH*, CO2* and C2*, the last against the first by its equivalence ratio (`c2_ch`, Kojima et
  al.'s; `flame_field::blend`): violet-blue with the air wide open, blue-green as it is closed.
- The mantle over a premixed cone burns carbon monoxide and hydrogen: CO2*'s continuum alone. A diffusion flame's (the
  valve shut, a spirit burner's) is mostly CH*'s. Between, by how much of the cone stands.
- Each mixture is as bright as the emitter before it: the colour moves with the valve, the brightness with the field.
- A metal's light beside it: potassium's violet pair at its measured share of the red one (a flame takes back most of a
  resonance line's own light), and copper's chloride's blue bands beside its hydroxide's green, by the chloride the
  drop held (a drop carries its chloride only with copper: a flame's load is otherwise its metals).
- A metal's line that holds a thousandth of its light, or a fiftieth of what the eye takes of it, has cuts of its own
  (§12.2); while a flame's sixteen cuts allow it, one at each whole nanometre of the line, between which its glow is a
  straight line, so a band read at its middle has the line exactly.

**A flame moves** (Stage 314; the roadmap's T-LIQ-6 part 2; `docs/TDD_314_FLAME_FLICKER.md`). A flame puffs. Its
puffing is a closed form of the simulated time and the burner's state, never state, so any speed-up or slow-down
draws the same flame at the same moment:
- **Its cycle, solved ahead** (`chem_flamegen`): the solver keeps its fields every 2 ms while it averages. Each frame's
  phase is its share of the way between the light's two rises through its mean around it, so each cycle runs 0 to 1
  however long it is. Each rung keeps its first three harmonics over its mean (`Rung::wave`: each one's cosine and
  sine grids, projected as the mean is). Phase nought is where the light rises, so every rung's puff leaves at the
  same phase and the harmonics morph between rungs as the mean does. (Stage 488) A rise is counted only after a dip
  below its mean by half its deviation; a rung puffs where its first three harmonics hold `cycle_held` (0.4) of its
  fluctuation (`flame_field::puffs`), and stands still where they do not. Wide open,
  where the Bunsen's inner cone stands stiff, there is no cycle, and the cycle fades out between the rungs.
- **Its time**: φ = f t, t the pass's phase (the lab's simulated seconds, wrapped at 64 s), f the burner's frequency
  (Stage 488: the mean of its puffing rungs' solved frequencies; its bore's, Cetegen and Ahmed's, where none puffs; to
  a 64th of a hertz: a whole number of cycles in 64 s, so its wrap is no step). One
  frequency for each burner, whatever its flow, so turning the valve never shifts the phase.
- **A frame is its mean over the span it stands for** (`OpticsScene::phase_span`, the simulated seconds since the
  frame before): each harmonic n is turned to its phase at the span's middle and multiplied by sinc(π n f Δ).
  At 1x and 60 frames a second, the third harmonic is damped to a third. A span of a whole cycle or more (a
  speed-up) shows the mean, with no strobing. No column is under nought. (Stage 498) Nor is any harmonic
  over twice its cell's mean, which no light never under nought has: the ladders are held to it as they are read, or a
  cell whose column is next to nothing draws a block of light beside the flame.
- **Drawn**: the pass is stepped in the mean scene and caches a flame as Stage 233 caches bubbles (§12.2, two
  colours):
  - the pixel's layers name the moving flame they glow with (its first body, `FLAME_CYCLE`), and its second colour
    is read with that flame dark (`path_without`);
  - shown at the frame's phase, the light is a straight line between the two colours in R. R is the flame's
    columns there at the phase over their mean, each channel weighed by its luminance (`FLAME_WEIGHTS`; in the
    long-wave its hot gas alone);
  - R is exact where one channel is all the pixel sees. (Stage 498) Where channels mix there is an R for each of CIE X,
    Y and Z, each channel weighed by its own (`FLAME_X`, `FLAME_Z`, the metals' light with the mantle's), so the
    brightness and the hue both hold where the yellow soot and the blue mantle puff unlike each other.
  - A pixel that sees two moving things (a flame and bubbles) is drawn in the mean, as two bubbly bodies are.
  - An instrument reads the mean.
- **The flat tier** draws each channel's outline at the frame's phase, its level the mean's.
- **The Godot host**: the push constant is at its 128 bytes, so its word for whether the phase moved is now a
  float (`phase_step`): −1 if it did not, otherwise the span. The C API gains `cg_optics.phase_span`.

**Under a floor** (Stage 320; `docs/TDD_320_FLAME_FLOOR.md`; `docs/DATA_SOURCES.md`, "A flame under a floor (Stage
320)"). A flame that meets what stands over it spreads along its bottom, as a Bunsen's flame spreads under a gauze:
- **Solved ahead** (`chem_flamegen`): each Bunsen rung is solved again with a cold wall across its top at `floors`
  shares of its free box's height. At the wall: no flow through it, no slip along it, no flux of pressure or of its
  scalars; the expansion's sponge at the side, where the gas leaves; a domain `floor_across` bore radii wide. No
  flame lives within half the quenching distance of the wall (`quench_mm`): the mantle's, the soot's and the inner
  cone's light fade to nothing across it, the hot gas does not. The spirit burner's flame is short of any floor the
  bench puts over it, so its ladder has none.
- **Read at the gap** (`flame_field::at(kind, param, gap)`): at a share of its free box's height of 1 or more, the
  free field as it is; under it, between the free field and each floor's, bilinear in the parameter and the share;
  under the last floor, the last's. Its box's top is the floor. A smooth change of the gap is a smooth change of the
  flame (R-LIQ-8).
- **The floor** (`Ui::Impl::flame_gap_m`): the lowest bottom of what stands on the bench over its free flame (a beaker
  on its gauze, a crucible), the rule `flame_open` already cut its box by; to a 20th of a millimetre. The field is made
  again only where the parameter or the gap moved.
- No column is under nought: the scheme's undershoot at a sharp edge (soot's, most under a floor) is clamped where the
  grid is written.

**A laboratory burner's gas** (Stage 336; `docs/TDD_336_BUNSEN_GAS.md`; `docs/DATA_SOURCES.md`, "A Bunsen's gas (Stage
336)"). The Bunsen's flame is solved at a laboratory burner's rating, 105 L/h of methane through a 13 mm bore (Stage
313's: 600 mL/min through 10 mm). Its flame is two to three times taller: wide open, an inner cone some 5 cm high in a
mantle some 15 cm high; its tip at a tripod's gauze, as a laboratory sets it. Its heat in the lab is as it was (some 475
W into a cold vessel, 0.45 of the burner's 1.05 kW): only the flame drawn changes.

**Heat shimmer** (Stage 319; `docs/TDD_319_HEAT_SHIMMER.md`; `docs/DATA_SOURCES.md`, "Heat shimmer (Stage 319)",
"Buoyant plume (Stage 319)"; `lab/shimmer.hpp`, `data/shimmer.json`, `lab/plume.hpp`, `data/plume.json`). What is seen past a flame's hot gas wavers, at its true size, a closed form of
the frame's time.

- **The bend.** Air's index goes as its density (Gladstone and Dale): n - 1 is dry air's at the room's temperature
  (Edlén's standard air at 589.3 nm, as the density). A line of sight through the flame is bent by its hot column's
  gradient, -(n - 1) grad C, away from its hot core. C is the field's hot channel, the column of 1 - rho / rho_room. The
  wall it meets moves by the bend times its depth behind the flame. So a hotter, wider or stronger flame bends more by
  itself, and nothing is tuned per flame.
- **Its heat is kept.** What a flame gives the room's air rises as a plume (`lab/plume.hpp`, `data/plume.json`;
  Heskestad's laws as NIST's CFAST gives them): for an ideal gas at the room's pressure its heat flux through every
  height is rho_room c_p T_room times the integral of its deficit delta times its speed, and the air it draws in
  carries none, so that flux is the same at every height. Its speed and widths are Heskestad's; its centreline's
  deficit is solved from its heat at each height. So as it spreads its contrast falls: no plume is hotter than its
  heat allows.
- **Its heat** is its source's: a Bunsen's, its methane at its valve burnt to steam, less its light (its radiant
  fraction, a diffusion flame's 0.12 with its air shut, premixed 0.045 wide open) and less what a vessel over it takes
  (the kernel's flows from its flame into the vessel); a spirit burner's, the kernel's own flame's and its plume's.
- **Where it begins.** Within the flame's box the field's hot channel (its solved gas), blended into the plume from
  where its light ends (its tip: the highest a row's brightest line of sight is a twentieth of its brightest row's)
  to the box's top; no lower than where its centreline falls to 900 K over the room (Heskestad's hottest: nearer, a
  flame is its own). Its virtual origin is Heskestad's over its bore. Under a vessel it rises from the vessel's
  floor as wide as the vessel, carrying what the vessel did not take, and is drawn over the vessel too (the heat goes
  round it).
- **Its turbulence**, from where its flame's light ends (grown over a tenth of its box), its field's gas and its
  plume's alike. Its column is times 1 + a N: a, its centreline's temperature fluctuation (0.38 of its excess)
  averaged along a line of sight across its eddies (their integral scale 0.16 of its width), some 0.14; N, twelve
  whole-hertz waves (2 to 90 Hz), each its share of von Kármán's spectrum about the frequency its eddies pass at (its
  speed over their size), a slower wave a wider eddy, carried up with its gas, each averaged over the frame's span
  (as an eye averages what is faster). It does not sway: the room's air is still.
- **It fades as it rises**, its bend's angle with its contrast. It is drawn while it bends a line of sight by more
  than 1e-5 rad (a twentieth of a pixel at the screen's most zoom), faded over the last fifth of that: some 2.3 m over
  a Bunsen wide open, 0.8 m over a spirit burner. The angle is the same at every zoom; the screen's pixels are its
  true size's.
- **At true size it is small.** Some 0.2 px at 1x and 1.7 px at 4x for a Bunsen wide open in its box, with the wall
  37.5 cm behind it; 0.23 px at 4x just over its box, 0.09 px 27 cm higher. It shows where the wall has lines to move.
- **Drawn as a pixel is shown, never traced.** Each pixel's box is seen on the wall with each of its edges moved by the
  bend there (from the columns either side of it): a pixel's edge is its neighbour's, so the boxes tile the wall, none
  of its light missed or seen twice (radiance kept along a line of sight), however fast the bend changes. The bare
  wall is shown as the wall's mean over that box. A pixel through the flame adds the wall over it less the wall over
  its own box. A body covering the pixel, at the flame's layer or nearer, is not moved.
- **Smooth everywhere.** The flame's hot gas is read by a quadratic B-spline of its grid (its gradient, the bend,
  continuous), carried past its box's sides and under its bottom and faded there; it is handed to the plume over a
  quarter of its box at least whatever its heat; every fade's first and second derivatives are nought at its ends.
- **A vessel's outside** (Stage 380; `docs/TDD_380_SHIMMER_SOURCES.md`; `docs/DATA_SOURCES.md`, "A vessel's outside
  (Stage 380)"). A vessel warmer or colder than the room is a source too. Its sides grow a laminar boundary layer
  (Squire's integral solution: its excess (1 - y / delta)^2 across it, delta growing as the quarter power of the height
  from its foot, a cold wall's from its top), seen beside its glass as its shell's chord, (16/15) sqrt(2 r delta)
  delta_w (1 - s / delta)^(5/2), its outside a frustum from its foot to its top (a conical flask's narrowing to its
  neck). Its plume carries the heat its outside gives the room's air by convection: the kernel's rings' loss to the
  room less what they radiate (each at its own temperature), its sides' and its floor's base's. It rises from its top as
  wide as its top, a cold vessel's sinking from its floor as wide as its foot, the layer handed to it over a half width.
  A vessel whose layer and plume bend light by less than 1e-5 rad is none (a beaker a few degrees off the room's).
  Each source is a block of the scene's header (up to eight: flames first), in no body's vectors (a body's tags follow
  them, and a source's heat moves at every step).
- **Neither state nor anything an instrument reads**, which is the mean scene's. The flat tier draws none.

### 12.6 Discharge lamps (Stage 85)

A discharge lamp (a bench's `lamp`, its `gas`: H, He, Hg or Ne) is its gas's lines in the visible, at the relative
intensities its sources observed, but hydrogen's calculated (`data/lamps.json`; Stage 520: helium's, neon's, mercury's of
papers of the National Bureau of Standards; a lamp's lines against each other, no radiometric calibration),
their light all together calibrated as bright as a fresh sodium flame's (§12.5). It is drawn as a tube of glowing gas (a
cone as wide at every height, `OpticsBody::tube`) over its base; its lines are added to the tube's glow as a flame's
are, each read every frame by its band cuts. It is a burner that heats nothing (at the room's temperature, no
conductance), its valve its power (the readout's "power"). The spectral viewer's readout lists the lines it sees: each
nanometre that stands over its neighbours and three times over the light three nanometres to either side, the
brightest six (hydrogen's: 389, 397, 410, 434, 486, 656).

### 12.7 The room flat, with no pass (Stage 244)

A machine with no compute (a browser, Godot's Compatibility renderer, a machine without Vulkan, D3D12 or Metal, a
headless run), and any machine while the pass's shaders compile, draws the room flat (`docs/roadmap/GPU_QUALITY.md`
§3.1, the OFF tier). The same bodies the pass would trace are painted on the host's 2D canvas, each in one flat
colour, where the pass's picture would be:
- a slab its surface's colour in the room's light, or its light's when lit; a bar a line; a flame a triangle in its
  emitter's colour; a screen its picture;
- a vessel its glass's outline, and inside it each layer (or the whole liquid) in the colour of the room's light
  through one chord of it, the liquid's surface a line, the sediment in its reflectance's colour;
- no refraction, reflection, haze or shading.

The instruments read the room as they do with a pass: the screen composes the room in its own frame, and each probe
reads it with its own rays and budget. A flat probe's reading equals a passed one's. A supply's picture is captured
in the visible range whatever the view, against the wall as painted, without the flat bodies.

The web build (Stage 251) is this tier: a browser's page has no compute, so its room is always drawn flat, and its
instruments read on the CPU as everywhere else.

**Seen while compiling (Stage 349).** Nothing the hand works with goes unseen while the pass's shaders compile.
- The room is drawn flat until the passes over the whole screen are compiled.
- From then on, until the passes over the bodies read by their own rays are compiled too (a rectangle's corners,
  beams and lean beams; with groups where a body stands in another), the host's pass leaves every rectangle to its
  screen's pass, where clear glass shows nothing. Every body with a rectangle is then painted flat over the pass's
  picture, as above: vessels, tubes and streams, carried, poured or stirred alike.
- Once the passes are ready, none is painted flat.
- The host says which passes are ready (`cg_ui_set_passes_ready`); the screen decides it by the scene's own
  rectangles, as the host's pass does. O38 holds it.
- (Stage 352) A rectangle's passes are ready once its parts' passes (the corrections', and the one that finishes
  them) are compiled as well: the full passes trace no correction of their own.

### 12.8 Nothing changes at once (Stage 526)

The rule (the user, 2026-12-15): **everything is visually smooth on a slow enough time scale.** Nothing in a lab is
instant at the scale an eye sees, so nothing on the bench may change at once. What does is a fault: it is given a
ramp, or the process behind it is made to unfold in time. `docs/TDD_526_SMOOTH.md`; R-SMOOTH-1.

- **What is held.** The scene, and how it answers a hand: everything drawn through the optical pass, while a person
  plays. Not held: panels, digits and notices (the screen's own, drawn flat); the view's zoom and pan; a physics knob
  at its ideal limit (instant by declaration, §3); a command given as JSON (no person's gesture).
- **The slowest scale.** The most sudden things a lab shows, and the frame a slow-motion film needs for each to look
  gradual (orders of magnitude):

  | Event | Front or rise | A frame of |
  |---|---|---|
  | A lighter's spark, a diode switched on | light rises in about 10 ns | 1–10 ns |
  | Glass cracking | about 1,500 m/s | 0.1–1 µs |
  | A balloon tearing | about 500 m/s | 1–10 µs |
  | A stopper's pop, gas let go | sound, 340 m/s | about 10 µs |
  | A film or a bubble's cap bursting, a drop pinching off | about 10 m/s | 10–100 µs |
  | Hydrogen's pop in a tube, a burner lighting | 1–20 m/s | 0.1–1 ms |
  | A superheated liquid bumping | about 1 m/s | about 1 ms |
  | A precipitate, an indicator (mixing limits them, not the reaction) | | 1–100 ms |

  Nothing material crosses a visible distance faster than a crack in glass: a microsecond a frame makes every
  material event gradual, and only light switching on is faster. The floor is **one tick of the lab's clock a
  frame** (1/60 µs, about 17 ns): the clock's own slowest setting (§3), under what glass needs and at a spark's rise.
  It is no new constant. What the floor does not judge is whether a ramp's length is physically right: that is each
  fix's own data.
- **The walk** (the user's method). A play is played in its own frames. Where a frame moves the picture by much, it
  is played again from before it in two halves, and so on. (Stage 529) One change at once in one tile settles a frame,
  so its tiles are followed down two at a time, those that moved most first, each into the half that still moves it;
  only where those come out smooth are the next ones read, in the halves as they were played. A piece ends
  in one of three ways: no half of it moves the picture by much (smooth); it is one tick long and still moves it (a
  change at once: a violation); or the frames allowed for one frame's halving are spent (4,096: unresolved, counted
  apart, never passed silently). A frame of the play holds one violation: once one is found in it, its other pieces
  are left.
- **A half that only moves.** A thing in motion changes a picture in proportion to its frame's length; what changes at
  once changes one half by all of it. A half that moved a tile by no more than 0.8 of what its whole frame moved it
  by is motion, and is not halved again. (0 turns the rule off: every piece that moves the picture by much is halved
  to the tick. The rule's blind spot: a jump under faster motion in the same tile and frame.)
- **The measure.** The screen in tiles of 32 pixels, a tile in cells of 4, one sample a cell at a place of its own
  ((i − j) mod 4 across and (i + j + 1) mod 4 down in cell (i, j)), so that a line of pixels along the grid meets two
  samples of a tile wherever it lies. A sample moved where what the screen shows of it differs by more than 4 on the
  eye metric (§12.6) and lies as far outside what the other picture shows at that pixel and the eight about it (each
  of L\*, a\*, b\* between the least and the most of them), held both ways. A picture shifted by a pixel, or by a
  part of one, shows at each pixel something between what its neighbours showed: it has moved, not changed. What came
  from nowhere, or went, lies outside them. (Stage 529: those about a sample cost eight samples more, so they are read
  only where the answer needs them, the four beside it before the four at its corners: of a frame, for its tiles that differ most, until one of them moved by much; for
  three halvings; and where a halving ends. Between, what differs is followed, the most that can have moved.) A frame moved the picture by much where more than 4 samples of one tile
  moved: an edge that passes is a line of pixels, an area that flips is a tile.
- **The mean scene.** What a frame's phase draws (bubbles, a flame's flicker, flocs, shimmer) is read as its mean,
  the way an instrument reads it. An animation is a closed form of the time, smooth by its own tests (R-LIQ-8); what
  is held here is what it is drawn from.
- **The estimate and the truth.** Where to halve is found by a pixel's first frame (the renderer's own estimate with
  no history: the same each time, a seventh of the truth's cost). What changed at once is the truth's to say: at a
  tick, the tiles that moved most (eight at most) are read by the truth in both scenes, and only what it holds is a
  change at once.
- **Only what differs is read.** Two scenes are compared by what each body is drawn from (its numbers, its lie, its
  shape, its sets of spectra, its image), whatever place those have in the tables; a sample under nothing that
  differs is as it was. A half is read only where its whole frame moved a sample. (Stage 529) A body may also show
  another that differs, through its glass or in its side: a tile under such a body alone is asked by four of its
  samples, and read whole where one of them moved. (What this can miss: a change seen only through another vessel, in
  a patch of a tile that none of the four meets.)
- **A hand's frames.** A resume point holds no hand, so a frame under a hand is played again on a screen made new,
  placed at the last frame with no hand at work and given every input and frame since, as the first screen recorded
  them (§13.9). In a piece of a frame the pointer is as far along its way as the piece ends: a hand moves through a
  frame. A press, a release and a key stay at their frame's start: what answers them is held as it is.
- **Several frames in one** (Stage 529). The play's frames are looked at up to eight together: the picture before them
  and the picture after them. Where it moved by much between the two, they are halved among the pictures kept of them,
  down to the frames that moved it. One at a time where much moves, twice as many after each look that found nothing.
  Never past an act of the hand, nor past a frame in which a body comes or goes or the room's light changes. (What this
  can miss: any other change that comes and goes again within the eight. `--stride 1` looks at each.)
- **A frame like one found** (Stage 529). A fault that comes every frame (a vessel in hand that moves in hops) is one
  fault. Where a frame that held a change at once is followed by others that differ as it did (the same bodies, each in
  the same of where it stands, what it holds, its shape, its image, what is drawn in it), the second, the fourth, the
  eighth, ... of them are walked and the rest are counted with it. Never past an act of the hand: a press, a release or
  a key begins afresh, and the frame it comes in is walked. (What this can miss: another change at once, of the same
  kind in the same body, in a frame between. `--every` walks them all.)
- **Declared exceptions** (the user, 2026-12-15: "rare and explicitly excluded"). `data/smooth.json` names each by
  the cause the game knows it by, with why. A change at once that shows a declared cause is reported as excluded,
  never passed silently. The first two: the room's lights switched (`room_lights`), and an instrument's display
  (`displays`: its pixels are not judged, and each walk counts how many differed there).
- **The record of what stands** (Stage 545; the user, 2026-12-15: a ratchet). `bench/smooth/ID.json` keeps an
  experiment's changes at once, a row a tutorial's step and the thing that changed, with the most a sample moved, the
  most tiles, and how many frames. Every experiment is walked once a day on main where it moved, in main's verification
  (the user, 2026-12-16), and the run fails on a row that is not in the record, or one moved by over a quarter more (and
  2) or over half as many tiles again (and 4). How many frames is told and fails nothing. `make smooth-check`,
  `make smooth-record` (a row new or worse only with the user's approval).
- `chem_tool smooth ID...` walks an experiment played as a person plays it, and prints each change at once: when,
  the tutorial's step, the body, the tile, with pictures of before and after (`--shots DIR`). `SM1` holds it (§18).

## 13. Lab layer and interaction

The engine-free game layer (`native/game`, namespace `lab`): a bench of equipment over one closed
world, driven by commands.

**The bench** is data (`data/benches/*.json`, `chem-bench/2`): the room, and the items with what
they hold. Every item of equipment exists from the start, as cells of the one world; no equipment
is created or destroyed in play (the signal parts of §13.3 hold no matter, and come from the
cabinet, unlimited). Items:

- **vessel:** a rigid cell with a wall and a heat loss to the room, made as a piece of glassware
  (`glassware`: a kind of `data/glassware.json` and its nominal capacity, `volume_ml`): its volume
  is the glassware's capacity to the brim, and its wall's and floor's thicknesses are the
  glassware's (§12.3, Stage 24). It starts open to the room's air and full of it. One with a
  `coolant` is a condenser.
- **balloon:** an elastic cell with a wall, and a capacity.
- **burner:** a reservoir at its flame's temperature, and its conductance with the valve open.
- **lamp** (Stage 85, §12.6): a discharge lamp, a burner that heats nothing (at the room's temperature, no conductance),
  its gas's lines its light, its valve its power. Refused as a vessel's heat and as a flame test's flame.
- **oven** (Stage 85): a drying oven, a burner with no flame: a reservoir at its temperature (110 C) and its conductance
  (0.3 W/K) to what stands in it. A vessel carried onto it goes in (`heat`); moved off it, the oven stays on its own
  square; carried into it from a balance's pan, the balance stays on its own.
- **A filter crucible** (Stage 85, glassware `filter_crucible`): a sintered glass crucible, its flat frit draining by
  Darcy's law under a water pump's suction and its liquid's own head; drained, it keeps its frit's water and its
  cake's pores' (a wet cake, its porosity 0.5), which only drying takes: (Stage 508) its last step draws what is left over
  that, so what stays is the same whatever its steps' length. Bulb pipettes of 5 and 10 mL (ISO 648, Stage
  85) beside the 25. A pipette empty to its tolerance draws to its mark again. (Stage 130, the user's choice: "suction
  draws air") Drained on its flask, the pump draws the room's air through its cake by the frit's own law, Darcy's at the
  pump's difference, its water's permeability scaled by water's viscosity over air's (some 1.8 L a minute): the air
  leaves the cake's pores at their liquid's saturation, an exchange through its mouth at that rate, so a cake washed
  with ethanol dries on the flask in minutes, one wet with water in hours, and cools as it dries. Off its flask, or with
  liquid still over its frit, none.
- **viewer** (Stage 42): the spectral viewer, an instrument with no cell and no edge: it holds no
  matter and changes nothing in the world (the world and its digest are the same with it and
  without it). Its screen shows the spectrum its probe reads (§12: the spectrum probe), always:
  where its probe is fixed (on an item or a part, at a place of it in its own frame; on the room;
  in its holder), or where it is carried. Off the bench (in the cabinet, the trash, the outbox) it
  is off, its screen dark.
- **thermal** (Stage 48): a thermal camera, an 8–14 µm microbolometer's (§12.4), an instrument with no cell
  and no edge, like the viewer.
  - **Its frame.** A rectangle the size of its screen. Over its own screen by default (see-through: it shows
    what is behind it, and goes with it), or fixed on the room, where it stays when the camera moves. It
    goes back over its screen when the camera leaves the bench.
  - **Its screen** shows each of its frame's sensor pixels (the layout's pixels there) as the renderer's
    sensor display: the band's mean signal, a temperature by its emissivity and the room it reflects, a
    colour of its palette over its span. Over that it shows:
    - its palette's scale with the span's ends;
    - its centre's cross and spot reading;
    - its emissivity and AUTO or LOCK;
    - ">150" or ">650" past its gain;
    - with its marks on, a red mark on its hottest pixel and a blue one on its coldest, with their
      temperatures.
  - **Its search** for those runs a step a frame over the room laid out (`lab/thermal.hpp`, O26).
  - **Its settings**: a palette (iron bow, white hot, black hot, rainbow, arctic: `data/thermal.json`); an
    emissivity (0.10 to 1.00, 0.95 at first); a reflected temperature (the room's at first); marks on or off;
    its range auto (its hottest to its coldest, moved only past half a kelvin or 3 %) or locked to a level
    and span; its gain auto, high (−20 to 150 °C) or low (0 to 650 °C; auto: low above 140 °C, high again
    below 120 °C).
  - Its own body is hidden from its rays: it does not see itself, and sees every other instrument.
  - Off the bench it is off, its screen dark.
- **balance** (Stage 50): an instrument with no cell and no edge, like the viewer, that goes **under** a
  vessel as a burner does (`weigh`), never under one with a burner under it. Its **load** is the vessel,
  what it holds and what is on its mouth (a stopper; a balloon and its gas; a condenser and what it holds).
  - **What it reads.** Calibrated with steel weights, it reads a load's **conventional mass** (OIML D 28):
    `(m − ρ_air V) / (1 − ρ_air / ρ_ref)`, `V` all the load's own volume (its glass, its solids and liquids,
    its gas), `ρ_air` the room's air from its state (its composition and temperature, at 1 atm), `ρ_ref`
    8000 kg/m³. An open vessel's air weighs nothing on it; a hot vessel's air weighs less than nothing, so
    the vessel reads light; carbon dioxide in a beaker weighs something.
  - **Its display**: the net reading, the conventional mass less its **tare**, plus its linearity's error
    (an offset in proportion to the load, drawn once from the bench's seed), to its readability; `OL` past
    its capacity. `tare` makes the tare the load's conventional mass now (its display 0).
  - **Its models** (`data/instruments.json`, design): `top_loading`, 0.01 g to 620 g, linearity 0.02 g; and
    `analytical`, 0.1 mg to 220 g, linearity 0.2 mg.
  - It is in the report; its tare is saved, not digested. Off the bench its display is dark.
- **rack** (Stage 423, T-SEP-2; `docs/TDD_423_HOLDERS.md`): a test-tube rack of stainless steel wire, an instrument
  with no cell and no edge that **holds** vessels at its **places**: six, one square each, along its foot (its holes
  `data/instruments.json`'s `rack`, design). It is the first kind that holds more than one thing (`KindDef::places`;
  a centrifuge's rotor is the next, T-SEP-3).
  - **Held.** `load {rack, item, place?}` stands a vessel in a place (the first free one, or the one named, from 1),
    its foot on the bench under the rack's foot at that place's square, from the bench or straight from the cabinet.
    A vessel goes in whose outside is no wider than the rack's hole; one joined, pouring, standing in or over
    something, or with something under it, is refused with the reason, as a balance refuses it. `unload {rack,
    place}` (or `item`) sets it beside the rack.
  - **What holds it is where it stands.** A vessel is held exactly while it stands at its place (`Item::held_by`,
    `Item::held_at`): placed elsewhere, stowed or trashed it lets go, after every command, as a viewer's
    probe is let go (Stage 42). The rack moved (`place`, `move`) carries what it holds with it, every square checked as one move's;
    stowed or trashed, it lets go of all it holds, which stand where they stood. A held vessel and its rack share
    their squares; nothing else stands on them.
  - It changes nothing in the world: it carries no heat (§20 `rack_carries_no_heat`), and what it holds stands on the
    bench (its foot plate is not under it). It is in the report (each place and what it holds) and saved; its places
    are digested (what holds what is the lab's state).
- **centrifuge** (Stage 468, T-SEP-3; `docs/TDD_468_BENCH_CENTRIFUGE.md`): a bench centrifuge, a Hettich ROTOFIX 32 A
  with its swing-out rotor 1619 (`data/centrifuges.json`, from the maker's operating instructions and data sheet: six
  places for 15 and 50 mL conical tubes, 500 to 4000 rpm in steps of 100, 2701 × g at its tubes' tip, 151 mm from
  the axis; a run-up of 22 s to 97 % of 4000 rpm, a run-down of 25 s, a timer of 1 to 99 min or continuous; its
  housing and lid metal; 366 × 430 × 257 mm). An instrument with no cell of its own that **holds** tubes in its
  rotor's places, as a rack does, under a lid.
  - **Loaded.** With its lid open, `load {centrifuge, item, place?}` puts a centrifuge tube (a vessel whose glassware
    is `centrifuge_tube`) in a place (the one named, 1 to 6, round the rotor; none named, Stage 474: the free one that leaves its load best balanced, the first of those alike, as a hand puts a tube opposite its balance), from the bench or
    the cabinet: it is **held** inside (`Place::Held`), off the bench and out of view, its cells and everything in
    them as they were; `unload {centrifuge, place}` (or `item`) sets it beside the centrifuge. Moved, the centrifuge
    carries what it holds; stowed or trashed, what it holds goes to storage. Held, a tube is not placed, poured,
    stirred or moved until it is unloaded.
  - **The lid** (`lid {centrifuge, open}`) opens only while the rotor is still, as the machine's lock does; the
    rotor starts only with it shut.
  - **The run.** `spin {centrifuge, rpm, seconds?}` sets its speed (500 to 4000 rpm, in steps of 100) and its timer
    (60 to 5940 s, none: continuous) and starts it; `stop {centrifuge}` brakes it. Its speed is a closed form of the
    time since: it runs up at a constant 176.4 rpm/s (97 % of 4000 rpm in 22 s), runs at its speed, and at the timer's
    end (counted from the start) or a stop runs down at 160 rpm/s (4000 rpm in 25 s). Each ramp's end and the timer's
    are the step's events: no step passes one (§3).
  - **Its field.** Before each step, on each tube it holds, the column's field (§6 Its field) is the swing-out
    rotor's at the step's mean ω² (the mean of the closed form's square over the step): the bucket hangs along the
    resultant of g and ω² r at its middle, tan θ = ω² r_c / g (r_c the tube's middle, its tip at 151 mm), a₀ = g cos θ +
    ω² R sin θ, w₂ = ω² sin² θ, R the radius of its liquid's surface (the tip's less its liquid's height along it,
    sin θ). Still, g and none. The relative centrifugal force it shows is ω² r / g at the tip.
  - **Unbalanced.** Its load's imbalance is the sum of its tubes' masses round the rotor (each at its place's angle,
    60° apart), in grams (design: the maker gives none): over 2 g the machine shakes, drawn shaking and warned of;
    over 10 g during a run-up its drive cuts out ("error -3-", as the maker's) and the rotor coasts down unbraked at
    33.3 rpm/s (4000 rpm in 120 s: the lid's wait after a fault, the maker's), warned of, never refused.
  - **Windage.** The turning air warms its tubes: each gets ω³-proportional work from the mains, P (rpm / 4000)³,
    P calibrated so that a 15 mL tube of water at 4000 rpm warms 10 K in an hour (the maker's figure for a centrifuge
    without cooling). Knob `rotor.windage` off: none.
  - On the screen a spectral body (its housing and lid of powder-coated metal, grey, the lid raised behind it while
    open; its panel and display, its speed), drawn shaking when unbalanced (5 Hz, 2 mm, a closed form of the clock);
    a tube carried onto it is loaded at the free place that balances its load best (Stage 474). Its readout: its lid, start or stop, a tube taken out
    (the first held), its speed (500 to 4000 in steps of 500) and its timer (continuous, 1 to 99 min) to start at;
    the speed (rpm), the force (× g) and the time left, its balance, each place and what it holds. The rig word
    `spin` sets its speed as a share of 4000 rpm, to its step (none: stopped; §13.3); condition `spinning` (a
    centrifuge turning: Stage 474, a run under way from its start to its rest, as its lid's lock has it) and its quantities `rpm` and `rcf`; condition `turning` (Stage 522: a vessel's liquid stirred, or not yet at rest since). In the report, saved and digested (its lid, its run's
    start, speed, timer, stop and coast, what it holds; a held tube's windage edge).
  - **Held, out of reach.** A held tube answers only `load` (to another place) and `unload`: placing, pouring,
    stirring, capping or moving it is refused ("unload it first"); a still rotor's tube is at g.
- **ultracentrifuge** (Stage 508, T-SEP-10; `docs/TDD_508_ULTRACENTRIFUGE.md`): a benchtop ultracentrifuge, a Beckman
  Coulter Optima MAX-XP with its swinging-bucket rotor MLS-50 (`data/centrifuges.json`, from the maker's rotor manual and
  data sheet): four places for 5 mL tubes, 5000 to 50 000 rpm in steps of 1000, 268 000 × g at its tubes' foot, 95.8 mm
  from the axis; up in 8¼ min and down in 4; a timer of 1 min to 99 h 59 min or continuous; 739 × 617 × 345 mm. It is the
  centrifuge's kind with another rotor: every command, report and reading of the centrifuge's is its own (`load`, `unload`,
  `lid`, `spin`, `stop`, the rig word `spin`, the condition `spinning`), the field by the same law (§6 Its field), and these are its own:
  - **In vacuum, at a set temperature.** A held tube is in its chamber's vacuum: no windage, and its tubes' heat goes
    to the chamber alone, held at its `celsius` (the bench's, 0 to 40, 20 where none is given; design: 0.05 W/K a tube).
  - **Its speed is rated** for a contents' density of 1.2 g/mL: a denser solution, ρ the densest tube's as the run starts, asks
    for no more than 50 000 √(1.2/ρ) rpm (the maker's). Past it the run is warned of, never refused.
  - **Balance** is closer: it shakes over 0.1 g and its drive cuts out over 0.5 (design; the maker asks for tubes alike
    opposite each other), coasting 20 min to rest.
  - Its panel steps its speed by 5000 rpm and its timer by 1, 3, 6, 12, 24, 48, 72 and 96 h.
- **Its tube** (glassware `ultracentrifuge_tube`, Stage 508): 13 × 51 mm, 5 mL, round-floored, closed by its bucket's cap:
  it bears the chamber's vacuum. Taken as glass (§20).
- **A micropipette** (Stage 508, a `pipette` of 0.2 mL): a straight glass capillary 125 mm long to ISO 7550, its ring 90 mm
  up, its bore 1.7 mm; filled and drained as any pipette. Dipped, it takes a slice of a 5 mL tube some 2 mm thick: three drops
  for the refractometer. Beads and lumps are wider than its bore and stay.
- **Centrifuge tubes** (Stage 423, glassware `centrifuge_tube`): a conical tube of borosilicate glass with a screw cap
  (sealed upright, as a bottle's is): 15 mL (PYREX 8082-15, 17 × 134 mm) and 50 mL (KIMAX 0553832C, 29 × 147 mm),
  a cone from a round tip to its bore, graduated. On the bench it stands on its squares by itself, as a test tube does
  (§20); in a rack it stands as one stands there.
- **refractometer** (Stage 474, T-SEP-4; `docs/TDD_474_COLUMN_READ_BY_HEIGHT.md`): an Abbe refractometer, an ATAGO
  NAR-1T (`data/instruments.json`, from the maker's catalogue and its NAR-2T's manual: nD 1.3000 to 1.7000, its scale
  to 0.001 read between its lines to 1e-4, within ±0.0002 at 20 °C; a lamp at the sodium D line; its prisms held at a
  bath's temperature, 20 °C, the bath not drawn; two or three drops of a sample). An instrument with a cell of its
  own, its prisms' sample, sealed between them, its heat the room's air's.
  - `sample {refractometer, from, at_mm?}` lays three drops (0.05 mL a drop, design) from a vessel on its prism, drawn
    as `fill` draws (at a height where `at_mm` is given); `empty {refractometer, into?}` wipes them off, into a vessel
    or onto the bench's tray. Drops on drops mix.
  - It reads `nd`, its sample's index at the D line (589.3 nm) at 20 °C relative to the room's air (§12.3 "A
    solution's index": its liquids' by their volume, its solutes' molar refractions by Lorentz and Lorenz, every
    volume at 20 °C; the air's by Ciddor's standard air at the room's temperature and pressure), its error drawn
    within ±0.0002 and rounded to 1e-4; nothing under two drops, nothing out of its range. Its sample's solids are
    not read (§20).
- **density meter** (`density_meter`, Stage 474): a portable oscillating U-tube density meter, an Anton Paar DMA 35
  (`data/instruments.json`, from the maker's manual: 0 to 3 g/cm³ to 0.0001, within ±0.001; its sample's temperature
  to 0.1 °C within ±0.2 °C; 2 mL of a sample drawn by its pump; it measures at the sample's own temperature). An
  instrument with a cell of its own, its U-tube, sealed, its heat to the room's air through the instrument (a time
  constant of 20 s for 2 mL of water, design).
  - `sample {density_meter, from, at_mm?}` pumps 2 mL from a vessel into it, drawn as `fill` draws, what it held
    pushed out first into the tray; `empty {density_meter, into?}` pushes it out, into a vessel or onto the tray.
  - It reads `g_cm3`, what fills its U-tube (a suspension's solids with its liquid, as an oscillating tube weighs
    them), and `celsius`, its temperature; each error drawn within its accuracy, rounded to its step; nothing short of
    its 2 mL.
- **On the screen** (Stage 474): an empty pipette carried with its tip in a vessel's liquid (wherever the hand holds
  it: the vessel is the one its tip is in) shows a line across the vessel at its tip and its height over the floor
  (mm, an overlay); let go there, it draws there (`at_mm`). (Stage 508) `depth:<vessel>:<mm>` names that place for a
  tutorial's or a play's drag: where the hand puts the tip at that height; a guide marks it as a line across the vessel. A vessel carried onto a refractometer puts three drops on
  its prism, onto a density meter its pump draws 2 mL from the vessel's top; a density meter carried onto a vessel
  draws its 2 mL. Each is a spectral body (a refractometer's base, pillar, prism box and telescope; a density meter's case,
  display and filling tube); its readout says what it reads, and a button wipes its prism or pushes out its sample.
- **the tray:** the bench's own, under everything: where what overflows goes (§6).

**Readings** (Stage 50). A bench's `readings` is `truth` (the default) or `instruments`, and its `seed` an
integer (0 without one). By instruments:
- each vessel has a **thermometer** (0.1 °C, ±0.2 °C) and, while it holds a liquid, a **pH meter** (0.01,
  ±0.02) and (Stage 65) a **conductivity meter** (±0.5 % of its reading, auto-ranging: 0.01 µS/cm below 20, 0.1 to
  200, 1 to 2000, then 0.01, 0.1 and 1 mS/cm; the solution's conductivity at its own temperature, not compensated to
  25 °C); a reading is the truth plus its instrument's offset, drawn once from the seed within its
  accuracy, rounded to its resolution;
- its liquid's volume is read by its **marks** (`data/glassware.json`: a size's spacing of marks, and the
  marks' error, ±5 % on a beaker or a flask, ±10 % on a bottle): the truth scaled by a share drawn once
  within that error, to the nearest mark;
- the readout shows those readings and the vessel's **label** (a bench's text for it), not what it holds;
  a balance shows its display. The debug panel still shows the truth (§13.6).
- An offset is a hash of the seed and the instrument's key (the vessel's id and what it reads) taken to a
  uniform share in [−1, 1] (FNV-1a, then SplitMix64): the same bench draws the same instruments on every
  machine.
- **The hand**: a pour or a tip with `about` moves the amount asked times `1 + 0.10 u`, `u` the hash of the
  seed, the hand's count of amounts drawn before it (Stage 340: saved as `hands`; until then the world's step, so a
  change to the chemistry that changed how many steps a wait took drew every hand's miss again) and the two vessels,
  and at most what there is. The screen sends `about` by instruments: a
  typed amount is what is aimed at, and what was taken is known by weighing it.
  A typed amount is in mL where what is in hand holds a liquid, in grams of its solids where it holds solids and
  its liquid is less than they are in volume: a damp powder or a drained filter cake is tipped by mass (Stage 138;
  before, a cake's last trace of its wash made it mL and the tip took all of it).
- With `seed` or `about` set the seed is digested (the hand's draws depend on it); a bench without them
  digests as before.
- **A thermometer's lag** (Stage 52): by instruments a vessel's thermometer follows it as a first-order instrument,
  its probe's time constant (4.3 s: t90 10 s in stirred water, `data/instruments.json`); what it reads is saved,
  not digested.
- **Volumetric glass** (Stage 52) reads to its class: a burette from its zero line down, a measuring cylinder up,
  each the truth plus its scale's error (its class A tolerance times a share drawn once from the seed, in
  proportion to how far along its scale the reading is), to a tenth of its division, one digit past its scale as
  it is read by eye. A pipette's or a volumetric flask's **mark** stands at its own true volume, its nominal plus
  its tolerance times a share drawn once.
- **A pressure gauge** (Stage 54): a sealed vessel's pressure, read to 0.1 kPa within ±0.5 kPa (`data/instruments.json`,
  `gauge`, design), its offset drawn once from the seed; an open vessel's is the room's.
- **Unknowns** (Stage 54): a bench's amount given as a range, `{"mol": [lo, hi]}` (or `g`), is drawn once within it
  from the seed (the item's id and the species its key): the same bench holds the same unknown on every machine and
  after every reset; its truth is in the debug panel and the report.

**Volumetric glassware** (Stage 52), each made to its ISO standard's rows (`data/glassware.json`,
`docs/DATA_SOURCES.md`, Volumetric glassware): a 50 mL **burette** (ISO 385, ±0.05 mL), a 25 mL bulb **pipette**
(ISO 648, ±0.03 mL), 100 and 250 mL **volumetric flasks** (ISO 1042, ±0.10 / ±0.15 mL), 10, 25 and 100 mL
**measuring cylinders** (ISO 4788, ±0.1 / ±0.25 / ±0.5 mL), and a **foam cup** (expanded polystyrene, a wall species,
the calorimeter's).
- **An outlet at its foot** (a burette, a pipette): `attach` stands it on a vessel's mouth, its tip in it, the mouth
  still open to the room; it drains into the vessel through its tip at Torricelli's rate under its own head over
  the tip, through a sharp-edged orifice (Cd 0.61), as far open as its **stopcock** (its `cap`, 0 shut to 1 open: a
  slider, rigged, followed by a controller). The tip's bore is the one that gives its standard's delivery time
  (the burette's scale in 80 s, ISO 385's 60–100; the pipette's volume in 35 s, ISO 648's 25–50). A pipette has no
  stopcock: it delivers as it stands. `detach` lifts it off, holding what is left.
- **`fill {item, from}`, to the mark**: a pipette draws, a volumetric flask is made up, from a vessel's liquid with
  what is dissolved in it, until its own liquid stands at its mark; refused past it, from too little, or while it
  stands on something.
  - **At a height** (Stage 474, T-SEP-4; `docs/TDD_474_COLUMN_READ_BY_HEIGHT.md`): `fill {item, from, at_mm}` draws
    where its tip stands, `at_mm` over the vessel's inside floor (held within what it holds). What it draws is a slab
    of the vessel's contents about the tip, as much of its volume as the draw (at the surface from the top down, at
    the floor from the floor up). Of each layer the slab crosses, the share of its liquid there; of each species, that
    share of the layer's amount times its profile's mean over that part (§6 "What is dissolved in a field":
    `Simulation::profile`, by sixteen equal volumes, so weighted by the vessel's section); of a settling suspension's
    solids (§6 "A settling suspension"), its cloud's share where the slab crosses its cloud and its bed's where it
    crosses its bed, each sinking solid by its share of their volume (a lump is not drawn). The slab's length is
    found so that what is drawn stands at the volume asked. A draw does not mix: each layer keeps its profile over
    its new thickness (§20). (Stage 508) A lump (a bead, ice) is not drawn, but takes its room where it rests: the liquid
    over it stands that much higher. Without `at_mm`, a draw is the vessel's top liquid's, as since Stage 52. DR1 (§18).
- Tall glassware stands on tall footprints (a burette 2 × 12, a pipette 2 × 11, a cylinder or a volumetric flask
  2 × 6 or 2 × 8).

**A gas syringe** (Stage 79, `docs/TDD_79_SYRINGE.md`; asked for by the user, 2026-11-27): `gas_syringe`, a ground
glass barrel of 100 mL over a 120 mm scale, its nozzle at its foot, its plunger a piston (§6, Pistons: 0.3 N of
friction, 70 N s/m of drag; design). A bench sets where its plunger stands (`plunger_ml`) and whether its nozzle is
capped (`capped`); its nozzle capped seals it (the cap control: `cap`, as a bottle's screw cap, while it is joined to
nothing), put on a vessel's mouth (`attach`: their gas one space, neither open to the room) or joined to another
syringe's by a tube (`tube`, `untube`: gas and liquid both pass). Its plunger is held by a hand toward a volume on its
scale with at most a hand's force, 79.8 N (`plunger {item, ml}`), let go (`plunger {item, free}`), or locked where the
hand leaves it, its lock's clamp holding it with up to 300 N (`plunger {item, lock}`). Read: its scale at its plunger
(`plunger_ml`, by instruments to half a millilitre), its pressure (`kpa`; past next to no gas, the pressure its plunger
stands at), the hand's force (`hand_n`), its lock (`locked`). On the screen its plunger is a rod of ground glass in its
bore and its handle a bar across its top: **a physical control**, dragged along its barrel on the bench, the hand
pulling the plunger toward the pointer while it is held, let go when the button is (not a slider in the readout:
`plunger:<id>`, `plunger:<id>@<ml>`); while a hand works it a strict tutorial's clock runs. Its lock and its nozzle's
cap are buttons in the readout; a syringe dropped on a vessel offers "on its mouth", on another syringe "tube to it";
a tube hangs between two nozzles. Its gas faces its glass to its plunger's face, no higher (§6, the wall in rings). A
bench may set itself out by commands before anyone acts (`setup`). A vessel standing in another is hit before it, and
moves from one into another.

**Glass tubing** *(Stage 97; `docs/TDD_97_TUBING.md`; the user, 2026-11-28: "Tubing
should be a vessel, with layers and all the related simulated expectations from any other vessel", of any path, moved
by the pressures at its ends, siphons working; its picture by the user's rules of 2026-11-29, §12.3, "Tubing
layers")*. Rigid glass tubing laid on the bench: the core's tube (§6, Tubes), drawn as bent cylinders (§12.3).

- **A tubing** is a path in the bench's plane, a bore and a wall (`data/glassware.json`, `glass_tubing`: 4 mm of
  bore, 1 mm of wall, its bends of 8 mm about their centre-line; design). The path is points in centimetres, `x` from
  the bench's left edge and `z` up from its lowest row's foot (where a vessel in that row stands), joined by straight
  runs, each inner point rounded by the bend. It is laid by `tubing {id, path}` and taken off by `untube {tubing}`.
  (Stage 98) Of another bore with `bore_mm` (0.5 to 30; Stage 100: capillary tubing, from half a millimetre where
  it was 2): its glass by the stock's proportions, a wall of an eighth of its bore and a millimetre at least, bends
  of two bores and no tighter than its own outer diameter (a fine tube's wall is thicker than its bore). In fine
  tubing a liquid's end pulls (§6, Tubes: water stands 59 mm high in 0.5 mm). In wide tubing a long bubble rises
  past the water (§6,
  Tubes: 9 cm/s in 12 mm), and a siphon of it runs out in seconds where the stock's takes half a minute.
  The lab makes the core's tube of it (the path at depth nought, 16 cells, full of the room's air at the room's
  pressure), with gravity's edges; from then on it is a vessel like any other: stepped, traced, checked (V4, F1, Z1),
  saved, loaded and in the digest.
- **An end is where it lies.** An end that lies within a vessel's hollow, on the bench, whose tubing goes from there
  up out of that vessel's mouth without leaving the hollow, is **in** that vessel: joined to it at the end's own
  height over its floor (Stage 94's port: a dip tube leaves the heel under it; over the surface it takes the gas).
  Any other end is open to the room, at the room's air. A tubing that passes over a vessel on the screen without
  ending in it so is in front of it, not in it. No end is refused for where it lies.
- **Ends follow the bench.** After any command that moves, places or takes away a vessel, each end is looked at
  again: a vessel taken from under an end leaves it open to the room; one put where an end comes down through its
  mouth takes it. The tubing itself stays where it was laid (held as by a clamp). What runs out of an end open to
  the room is spilled: it lies in the room's air cell, and a notice says so (when it begins, and each time it has
  doubled).
- **Through what closes a mouth.** A stopper, or a syringe on the mouth, stays tight about a tubing that passes it
  (bored for it): what a vessel is sealed by is as it was. So a flask stoppered with a tube through its stopper
  gives its gas only by the tube; a syringe on a vessel beside a tube draws through the tube.
- **Refused, with the reason**: a path of fewer than two points, off the bench, with a run too short for its bends,
  that crosses or touches itself (the user: "a single tubing complex may not cross itself"), or of more than 64
  pieces; an end in a vessel within a tube's width of another tubing's stretch in that vessel; a tubing that would
  lie over four others on the screen (the picture has four tubing layers); a name already taken.
- **Taken off**, what it holds goes where its ends are: each slug to the end it is nearer along the path (the
  vessel there, or the room: spilled), in the step's own primitives, energy and matter kept; its cells stay in the
  world, empty and frozen.
- **Where it lies in depth is the picture's alone** (§12.3, Tubing layers): the lab says for each tubing its layer
  and its sections, anew whenever the bench changes. A tubing whose stretch between vessels lies over no vessel on
  the bench and no other tubing is in the placed layer. Any other has a tubing layer (layers 2 to 5, nearer the
  eye than what is in hand, layer 1): in the order laid, the lowest not held by one laid before that it lies over.
  With a layer of its own it has, from each vessel it ends in, **a bridge**: from the vessel's rim, `bridge_mm`
  along the tube for each layer crossed, coming toward the eye as it goes on along its path (through a bend where
  the run is short). The core's tube keeps the plane's path: a bridge's slant adds to the picture's length, not to
  the tube's (§20). A vessel's tube is cut a centimetre over the rim (what goes on from there is clear of the
  vessel's own rectangle on the screen), and it is of its vessel's complex alone: the stretch that goes on from its
  cut is no member for touching it there (two vessels joined in the placed layer would be one complex of five, and
  a complex traces four). A vessel stands where the screen draws it: with a burner under it, on a balance's pan
  or in a spectrophotometer's well, that much higher.
- **Read** (`LabView::tubings`, the report): each tubing's path, its ends (the vessel, the height, or the room),
  its layer, and its slugs in order from its first end: where each ends along the path, whether it is a liquid,
  its volume, temperature and pressure, and its contents as a vessel's layer's (the picture's colour). A vessel's
  `tubes` is a quantity: how many ends of tubing are in it (a tutorial's check). (Stage 99) So is `liquids`: how many
  liquids that do not mix stand in a vessel, one over another (its layers from the top, one more for each that meets
  the liquid over it at a boundary, §6).
- **On the screen**: a box in the cabinet, "glass tubing", after the signal parts in the "parts" and "glass" tabs (Stage 241: a button in the parts' drawer until then; a bench's `setup` may lay one by command).
  Clicked, the next clicks on the bench are its points, on the lattice of half squares (in a vessel's hollow, at
  the height clicked); a point not level with or over the last is reached by two runs at a right angle, upward
  first out of a vessel, across first otherwise, and from one vessel straight into another up over both brims by a
  square, across and down. A second click on the last point, `Enter`, or a click off the bench lays it;
  `Backspace` takes back its last point; `Escape` or the other button gives it up. What is laid so far is drawn
  flat over the room, with the run to the pointer. Clicks alone: no new kind of drag. A laid tubing is chosen by a
  click on it (where no item is under the pointer) and taken off by the button that then stands beside it.
  `tubing:new`, `tubing:<id>`, `tubing:<id>:off`, `tubing-point:<x>,<z>` (`Ui::locate`). (Stage 98) Its button
  pressed again before a point is laid: wide tubing, 12 mm of bore (the button says which); (Stage 100) then 2, 1
  and 0.5 mm (`glass_tubing.sizes.offered_mm`); once more, the stock's.
- **What stands in it** *(Stage 100; `docs/TDD_100_LIQUID_IN_GLASS.md`)*. A tubing chosen, or pointed at, says its
  bore, its length and the liquid in it, and, with an end in a vessel's liquid, how far its liquid stands over or
  under the liquid around it. Two quantities are a tubing's own, by its id (`conditions.hpp`; a tutorial's check,
  a report's truth, the notebook): `column_mm`, the length of liquid in it, and `rise_mm`, its liquid's end over
  the surface of the vessel its end is in (under it: negative; no end in a liquid: none). A vessel's height, for a
  tube's end in it, is its inside floor's (until Stage 100 its foot's: every end in a vessel stood the thickness of
  its base, 2.6 mm in a 250 mL beaker, deeper than it was drawn).
- **Not yet**: a tubing's end on a syringe's nozzle or a vessel's side arm (no glassware has one); a tubing in a
  vessel that stands in another; the wall's own heat (a slug takes heat along the tube and from what crosses);
  moving a laid tubing (taken off and laid again).

**Flexible tubing** *(Stage 98; `docs/TDD_98_PATHS.md`; the plan the user approved on 2026-11-28, and their choice
of 2026-11-30: "Real tube")*. The tube that joins two syringes' nozzles (`tube`, `untube`: Stage 79's was an edge
with a conduit and no volume, drawn as flat bars) is a real one: the core's tube (§6), 30 cm of 4 mm bore
(`data/glassware.json`, `tubing`), 3.8 mL.

- **It hangs** between the two nozzles (each at its syringe's foot) by its length: a V under the lower of the
  two, as deep as its length takes it; one over the other, a loop three bends wide; where it would hang under the
  bench's lowest row's foot it lies along it, its slack to both sides (`tubing::hanging`). It does not stretch.
- **Joined** (`tube {item, to}`), it holds the room's air, an end on each syringe's foot; the two nozzles are
  closed to the room, as before. Refused where it does not reach.
- **Hung again** whenever a syringe is moved (`World::bend_tube`: another path of its length; what lies in it lies
  where it did along it, and from then on by the new heights). Where it no longer reaches, or a syringe is put
  away, it comes off by itself, with a notice.
- **Taken off** (`untube {item}`, or by itself), what it holds runs out onto the bench (the room's air cell, with
  the notice of a spill) and both nozzles are open to the room again. Not into the syringes: they are sealed while
  it is on, and a liquid put into a sealed syringe by hand would squeeze its gas with no work done.
- **What it changes**: two syringes of water on a hose are no more one body of water. The hose's air lies between
  them: pushed, the other still follows as far (to 2 %), but the push, which drives water into 4 mm of bore, takes
  all a hand has, and the pull less. One syringe 20 cm over the other: they stand while the hose holds air; the
  hose filled by a push, they are a siphon between two plungers, and the high one runs empty (2.0 kPa of water
  against 0.7 kPa of friction).
- **In the picture** it is a tubing as any (§12.3: its sections, its layer), drawn as glass (§20). A save from
  before it keeps its tube as it was (an edge, flat bars).

**A thermometer of mercury in glass** *(Stage 100; `docs/TDD_100_LIQUID_IN_GLASS.md`; of the plan the user approved
on 2026-11-28: "A thermometer is a vessel: a bulb and a capillary (a tube), mercury ..., sealed", and their decision
that glass grows in thermometers only)*. Glassware `thermometer` (`data/glassware.json`): nothing of it is a rule for
thermometers. It reads what its own mercury does.

- **What it is.** A bulb of borosilicate glass, 8 mm across and 17 mm tall outside with a wall of half a
  millimetre (0.59 mL inside), and over it a stem 6 mm across and 200 mm long with a bore of 0.3 mm, closed at its
  top. The bulb is a vessel's cell, sealed, brim-full of mercury; the stem is the core's tube (§6, Tubes) joined to
  it, the mercury's thread in it and nothing over the thread (a void). It comes filled so that its thread ends 20 mm
  up the stem at the ice point. It is never open: nothing is poured into it or out of it.
- **Its glass grows** (the user's decision: a thermometer's glass alone). The bulb's volume is `V_20 (1 + 3 a (T -
  20 °C))`, `a` borosilicate's mean linear expansion, 3.3 × 10⁻⁶ /K (`docs/DATA_SOURCES.md`), `T` its glass's
  temperature: a plunger of the bulb's cell, held where the glass's temperature puts it at each step, its work the
  mains' as a hand's is (§6). So the thread shows the mercury's expansion less the glass's, 1.73 × 10⁻⁴ of the bulb
  a kelvin, 1.44 mm. The stem's bore does not grow (§20).
- **Its scale** is made as a maker makes one: the thread's end at the ice point and at the steam point (0 and 100
  °C, all of it at that temperature: by the model's own mercury and glass, once for the kind), and a hundred even
  divisions between and beyond. Its reading is where the thread's end stands on that scale: `reading_c`, a quantity
  of its own (a check's, a report's, the notebook's), and what its readout says, to a tenth of a division. It reads
  from 14 under the ice point (the bulb's top) to 124 °C (the stem's); warmed past that its bulb bursts (2 MPa: it
  has no chamber at its top). Between its two points an even scale is not the temperature: at 25 °C it reads 24.89
  and at 50 °C 49.84, mercury's expansion bending upward and this glass's not at all.
- **Its heat.** The bulb's through its wall as any vessel's (its glass's own heat with it): to the room's air where
  it stands on the bench; stood in a vessel (`stand`, Stage 71), to that vessel's liquid and gas where each lies
  against it. Each stretch of the thread through the stem's glass, a thick cylinder (`2 π k L / ln(r_o / r_i)`, k
  1.2 W/(m K)) and what is outside it at its height: the liquid of the vessel it stands in, that vessel's gas, or
  the room's air. So what it reads is its own mercury's temperature: it lags (some seconds in water, a minute in
  air), a small sample is cooled by it, and the part of its thread that stands in the room's air is at the room's
  temperature, not the bath's (the emergent stem's error: about half a degree for 60 divisions out of a bath at 70 °C).
- **In the lab.** A bench's item, or one of its Supplies; on the bench it stands on its bulb, one square wide and
  seven tall. `stand {item, in}` puts it in a vessel; taken out as any vessel stood in another. It is not stirred,
  poured, capped or put on a mouth (each refused, with why), and its stem is not taken off (it is sealed to its
  bulb; no tubing's end lies in its bulb). Its stem goes where its bulb goes. Warmed past its scale it bursts: it is
  broken, and its stem comes off with what it held. The lab's own thermometer of every vessel (§13, Readings) stays
  as it is, the digital one: a mercury thermometer is beside it, to be read against it. On the screen it is taken
  by its stem as by its bulb, and chosen it says "mercury thermometer: it reads ... C" and where its thread stands.
  Picked up, all of it is carried: its stem is drawn over its bulb in hand (the user, at Stage 100's look: "The
  whole thermometer should be picked up, liquid and glass and everything included"), and laid where it is put down.
- **In the picture** its bulb is a vessel of mercury (a metal: §12.3, a small mirror) and its stem a tubing of
  thick glass. Not yet drawn (§20): its mercury's thread in the stem, and its bulb where it stands in another
  vessel's liquid. Its divisions are not drawn; pointed at, it says what it reads.
- **Not yet**: one of dyed alcohol (no dye is a species yet); a maximum thermometer's constriction; a Beckmann's
  reservoir; its divisions drawn.

**Electrodes, leads, a meter and a salt bridge** *(Stage 110; `docs/TDD_110_CELLS.md`; §9 "Cells and circuits";
`docs/CURRICULUM.md` T9)*. What a galvanic cell is made of, each a thing on the bench that works by §9's physics.
- **An electrode** (`kind: electrode`, its `material` one of `data/electrodes.json`'s: zinc and copper in Stage 110,
  graphite in Stage 139): a rod of its metal, 6 mm across and 120 mm long (the core's `Circuit::Electrode`), a cell of
  the core holding the rod's metal, losing heat from its side to the room's air. On the bench it stands upright;
  `stand {item, in}` stands it in a vessel, its foot a centimetre over the floor, its rod displacing the liquid it is
  in and touching each layer it passes through, or the vessel's own liquid where it holds one (§9). Stood in a vessel
  that already holds one, the two split it at its middle and hold its sides apart (Stage 139, §9: each rod its side by
  its order, the first on the left as the screen stands them); one lifted out lets them go. Taken out (put on the
  bench), it carries away no liquid (§20). Dropped on a balance (Stage 151) it is weighed, as a cathode is before and
  after it is plated (lifted out of its vessel first). A bench sets it out; taking one from Supplies is Open.
- **Leads** join terminals: `lead {a, b}` and `unlead {a, b}`, each end an electrode's id (its clip), a multimeter's
  `"meter.com"`, `"meter.v"` or (Stage 151) `"meter.a"`, or a supply's `"psu.pos"` or `"psu.neg"`; a lead may join two
  jacks. A lead is copper wire, a metre of 0.5 mm² (copper's resistivity over that: some
  0.03 Ω), hanging between its ends. Terminals joined by leads are one node of the circuit (§9); before each step the
  lab makes the world's circuit of what stands and what is led, given to the core only when it changed.
- **A multimeter** (`kind: multimeter`): a voltmeter of 10 MΩ between its `v` and `com` terminals, reading volts to a
  millivolt (to 10 mV past 6 V) within its stated accuracy (`data/instruments.json`'s `multimeter`, from Stage 151 a
  Fluke 177's, ±(0.09 % + 2 counts); its offset seeded as every instrument's), its display on its face; with a lead
  off it reads nothing. (Stage 151) Its **mA input** `a`: an ammeter in series, its burden 2 Ω to `com`, reading to
  0.01 mA under 60 mA and 0.1 mA to 400 mA, ±(1.0 % + 3 counts), nothing past it; led on `com` and `a` it shows the
  current, not volts. `volts` and `amps` are quantities of its own (a check's, a report's, the notebook's).
- **A bench supply** (Stage 151; `kind: supply`, its `volts` and `amps` at the start; `data/instruments.json`'s
  `supply`, a Korad KA3003's): its `pos` and `neg` terminals held at its voltage while its current is under its limit,
  and its current held there past it (§9's supply), each set to its step (10 mV, 1 mA) and output within its setup
  accuracy, ±(0.5 % + 20 mV) and ±(0.5 % + 5 mA) (seeded), read back alike on its two displays. `supply {item, volts,
  amps}` sets either or both. Its work is the mains' (an edge from the mains to each electrode). `volts`, `amps`,
  `set_volts` and `set_amps` are its quantities.
- **A salt bridge**: `bridge {item, from, to}` lays glass tubing of 6 mm bore as an inverted U from one vessel into
  another, its legs at the two vessels' middles, its ends 1.5 cm over their floors, its top 3 cm over the higher rim,
  filled with potassium nitrate (1 mol/kg) set as a gel (§6: `"gel": true`, which `tubing` takes too, with a fill's
  `"molal"`: what is dissolved in it). Taken off as tubing is (`untube`).
- **On the screen**: an electrode dropped on a vessel stands in it; on a balance, it is weighed. A lead is laid by
  clicking an instrument's jack, then an electrode's top or another jack (`jack:meter.com`, `clip:zinc`, `jack:psu.neg`);
  a jack clicked that has a lead takes it off. A supply chosen takes a typed number, set by its "set volts" or "set
  amps" (`volts:psu`, `amps:psu`). A vessel dropped on
  another opens its menu, whose "salt bridge" lays one from the first into the second (`panel:bridge`). Chosen, an
  electrode says its metal and its vessel; the meter what it reads, where each lead goes, and its accuracy.
- **In the picture** (§12): a rod is a bar of its metal's look (its reflectance at normal incidence from its n and k,
  two thirds of it, calibrated: not yet traced as a metal in the liquid it stands in, TDD 110 Open); a lead a sagging
  cable, red from `v`, black from `com`; the meter a case with a display and two jacks; a bridge the tubing's glass, its
  gel clear. (Stage 151) A graphite rod at Djurišić and Li's reflectance; the supply a case with its two displays and
  its two terminals; the gas an electrode makes bubbles up through its vessel's liquid as a reaction's does (§12;
  Stage 159: the most's as a plume, a column 0.8 cm in radius about its rod, its chord through the column read at the
  bubbles' every read; its glints not drawn, so faint: TDD 159 Open).
- **An LED and a resistor** (Stage 140; `kind: led`, `kind: resistor` with its `ohms`): an LED is
  `data/instruments.json`'s `led`, a Kingbright WP7113ID (its forward curve fitted by Shockley's law, §9; red, 627 nm,
  45 nm wide; 40 mcd at 10 mA, in proportion to its current), its terminals `anode` and `cathode`; a resistor's `a` and
  `b`. `amps`, the current through either, is a quantity of its own. Lit, an LED's core glows as a lamp's tube does
  (§12), its spectrum by its current. A lead may begin at a rod's clip (two cells joined rod to rod in series), and a
  tutorial may check a lead (`"lead": [a, b]`).
- **The experiments** (Stage 140): `battery`, Daniell cells in porous pots (Stage 112's dividers): one cell's 1.1 V leaves
  the LED dark, two in series light it (about 1.7 mA).
- **The experiments** (Stage 155): `battery` goes on to a discharge, a 10 Ω resistor and the multimeter in series for ten
  minutes, the first zinc weighed before and after (some 6 mg); `iodide_electrolysis` lays a porous divider between its
  rods, so its two colours stay apart.
- **The experiments** (Stage 151): `electroplating` (curriculum 49: the cathode weighed before and after ten minutes at
  0.2 A in acid copper sulfate, Faraday's constant from Q M / 2Δm) and `iodide_electrolysis` (two graphite rods in
  potassium iodide with phenolphthalein at 6 V: the cathode's side pink with hydrogen, the anode's yellow-brown with
  triiodide). A tutorial's check may wait on its step's time (`"step_s"`: seconds of the lab's clock since the step
  began).

**A bell jar** *(Stage 101; `docs/TDD_101_PRESSURE_AROUND.md`; the user, 2026-11-28: a pressure and vacuum chamber,
"that's the way these kinds of experiments would have happened in real life, where you can't change the pressure of
a room on command")*. A glass bell jar on a ground plate (`bell_jar`): a rigid vessel of the room's air that other
vessels stand in (`stand {item, in}`, as in a bath, on its plate). What stands in it is open to its air, not to the
room's: its mouth's gas path is to the jar's cell. With its stopcock shut the jar and what is open in it are sealed
together (§6, Sealed cells: one pressure, gas running between them until they are equal), so each is at the jar's
pressure, boils where its steam's pressure is the jar's, and its gas takes the jar's pressure's volume.
- **Its stopcock** in its neck's stopper: a conduit of its bore to the room's air (§6, Flow between vessels; no gas
  path: the jar a node of the closure), its `cap` control (`cap {item, to}`: the screen's "stopcock" button; open
  unless a bench says `capped`): open, the room's air runs in, or the jar's out, until they are at one pressure.
- **A vacuum pump** at its plate's port (`pump {item, on}`, a control): running, it sweeps a volume a second from
  the jar at the jar's pressure and gives it to the room's air (a displacement pump), down to its least pressure,
  where what leaks back past its vanes is what it sweeps (`World::set_pump`; invariant U1). Its work is the mains',
  the isothermal compression from the pressure it leaves the jar at to the room's over its efficiency (`n R T
  ln(P_room / P_left) / e`), heat in the room's air, at `T` the warmer of the jar's gas and the air (Stage 269: priced
  at the jar's alone, a jar pumped down colder than the air, an ideal pump's heat fell short), so the world's entropy
  never falls (T2), an ideal pump's (`e = 1`, §13.19) included. Stopped, it holds
  what it has drawn. Its sweep, least pressure and efficiency are the jar's data (design: a small rotary vane
  pump's, 0.5 L/s to 10 Pa, a quarter).
- **Lifting it**: to stand a vessel in it, or take one out, the jar is lifted, only at the room's pressure (the air
  holds a pumped jar down on its plate). A vessel stood in it displaces its air. Nothing reaches what stands in it
  but the jar's air: it is sealed with the jar (no pouring into it, no attaching to the jar's neck).
- **Its gauge** is the jar's pressure, as a sealed vessel's readout shows it.
- **What it shows**: water at 25 °C in an open beaker in it, the jar pumped down, boils at 3.2 kPa (its steam's
  pressure: the table's); warm water at 60 °C at 20 kPa; a sealed syringe of air in it grows as Boyle says (its
  plunger free); air let back in, all returns.
- **Not yet**: a balloon in a jar (a balloon is held at the room's pressure: §20); a jar pressed over the room's
  pressure (a pump that pushes); a jar's own glass bursting under a vacuum (it holds a whole atmosphere).

**Columns of mercury** *(Stage 102; `docs/TDD_102_COLUMNS.md`; the user, 2026-12-01: a Torricelli barometer and
U-tube manometers, open and closed; mercury drawn in a tube and within another vessel's liquid; no inertia)*. They
are glass tubing (above) laid holding a liquid, with an end closed: no instrument of their own, the core's tube
(§6, Tubes) doing the rest.
- **A tubing laid holding a liquid**: `tubing {..., fill: [{species, from_cm, to_cm}], closed: ["a", "b"]}`. Each
  fill a stretch of its path (centimetres along it from its first point, end a; one past its end ends at it)
  holding that liquid at the room's temperature, supplied as its air is (the rest the room's air at its pressure). A closed end is sealed glass, joined
  to nothing (as a thermometer's stem's top): where the liquid falls from it, what is over it is a void, the liquid's
  own vapour (§6, Tubes: Torricelli's).
- **A Torricelli barometer**: a dish of mercury and a tubing 90 cm tall, closed at its top, full of mercury, its foot
  under the dish's surface. The column falls to stand the room's pressure over its own weight: 760 mm over the dish
  at one atmosphere and 0 °C, by mercury's density at its temperature (762.8 mm at 20 °C: lighter, taller), less its capillary
  depression in its bore. Its reading is its `rise_mm` (above). A square is 3.4 cm whatever the bench, so a
  barometer's bench has more rows than the lab's: 40 (136 cm), and 75 columns (Stage 134: the screen's shape).
- **The scale follows the bench** (the user, 2026-12-01: "Scale follows bench"): a bench is drawn at its square's
  scale, everything on it alike (glass at 11.75 px a centimetre times the square's share of 40 px, and every other
  thing's own size so), fixed while the bench is open (the user's Stage 71 rule, its glass at one scale, its real
  size, holds within it). A bench of 15 rows is drawn as it always was; one of 40, at 15/40 of that.
- **A taller bench** *(Stage 134; `docs/TDD_134_TALLER_BENCH.md`; the user, 2026-12-01: "The scale of the bench
  should be larger, at least 100 cm in height, preferably more"; "Every bench"; "Perhaps some experiments are allowed
  different scales, I'll allow it"; "Specific benches are allowed to be smaller, but it's never the default"; "The
  bench must always have the same width/height ratio which fits the screen. Higher means wider as well")*. The
  bench is 56 squares by 30 (191 by 102 cm) unless it says otherwise, drawn at half the old scale. **Its shape is
  the screen's**: its columns are its rows times 28/15 (rounded), so it fills the screen's bench whatever its size
  (40 rows: 75 columns). A bench smaller than 30 rows says why (`"smaller": "..."`); none is, today. Every bench
  file's items keep their places by the bench's foot (their rows from the bottom as they were) and stand in its
  middle (their columns moved by half the width it gained); its tubings' paths, its tutorials' and plays' squares
  and commands move with them (`tools/taller_bench.py`, once). The check `bench_shape` holds every bench in
  `data/benches` to it. **A signal part stays one square** (14 px on the screen; the user's "One square, big
  clicks"): its ports keep their click areas, which cover most of it and may overlap. A press takes the handle whose
  area's centre is nearest; a handle pressed and let go where it was is a click on the part (only a drag draws a
  line from it); what is in hand has no handles.
- **Under a bell jar**: the dish stood in the jar, the tubing laid down through the jar's neck (its stopper bored for
  it, as for its stopcock), its foot in the dish: the column stands the jar's pressure, falls as the jar is pumped
  down and climbs back as the air is let in. An end in a vessel that stands in another is in the inner vessel (the
  deepest whose hollow holds it); an end in the jar's own hollow is in the jar's air.
- **A U-tube manometer**: a U of tubing with a liquid in its bend (mercury, or water for small pressures), one end
  in a vessel (through its stopper), the other open to the room: its two surfaces stand apart by the vessel's
  pressure over the room's over `ρ g` (and their ends' pulls, §6, Tubes). **Closed**, as a vacuum gauge: one leg
  closed and full of mercury, the other's end in the bell jar: the closed leg's mercury stands over the open leg's by
  the jar's pressure over `ρ g`, and comes off the closed end once the jar is pumped under the weight of that leg
  (a leg of 15 cm reads under 20 kPa). Its reading, a tubing's own (`conditions.hpp`): `head_mm`, the height of its
  liquid's surface toward end b over its surface toward end a (none, unless one column of liquid has a surface
  toward each end).
- **No inertia**: a column settles without swinging (the user's choice); every reading is taken at rest.
- **Drawn** (§12.3): a tube's mercury is a metal, as a vessel's mercury is (a tube's body takes its largest liquid's
  contents: a tube of mercury and another liquid is drawn by the larger alone, §20); and a vessel of mercury standing
  within another vessel's liquid is a mirror in that liquid (Stage 102 probed both, as Stages 127 and 109 left them).
- **Not built** (the user's choice): the eudiometer and the pneumatic trough, the McLeod gauge.

**A filter funnel** (Stage 59, `docs/TDD_59_FILTERING.md`): `filter_funnel`, a 60° cone 75 mm across on a stem
(ISO 4798's form) with a Whatman grade 1 paper folded in quarters; an outlet vessel with no stopcock, `attach`ed on a
mouth it runs into it as it stands. Its paper drains by Darcy's law, every patch of the wetted cone in proportion to the
head over it, the stem's column hanging under it, `Q = k 2π tan 30° / cos 30° (h³/6 + L h²/2)`, its permeance from the
paper's Herzberg time (150 s: 100 mL at 20 °C through 10 cm² under 10 cm), as water's viscosity goes; its cone drained,
its stem runs out. It keeps every grain (an outlet's drain carries liquid only); its inside is its cone's, the paper its floor, where its residue rests. Drained, holding only a residue,
carried onto a vessel it opens the pour menu: its residue is scraped out ("tip in the solid").

**The notebook** (Stage 54, `lab/notebook.hpp`; `docs/TDD_54_NOTEBOOK.md`). What a student writes down, kept by the lab:
- **An entry** is a moment's reading: its step, its label (the item and what was read, or the student's), its
  quantity (§13.3's `item`, `what`, `measure`), its value and unit, and whether an instrument read it. By instruments
  a reading is the instrument's (a thermometer's, a pH meter's, a burette's or a cylinder's scale, marks', a balance's
  display, the gauge's), never the truth it hides; what no instrument reads (a species' amount) is refused, "no
  instrument reads it". With the truth, it is the truth.
- **`record {item, what, measure?, label?}`** writes one now; **`log {…, every}`** keeps a **logger** that writes one
  at every whole multiple of `every` seconds (1 to 3600) from the next, at the end of the step that reaches it;
  **`unlog {item, what, measure?}`**; **`erase {entry?}`** one entry, or every one. At most 2000 entries: the oldest
  go first.
- It is saved with the lab (`notebook`: its pages and loggers, only when it has any) and not digested: it changes
  nothing in the world, and a lab with a notebook is the same lab as one without.
- **A table and a line**: the notebook's columns by label, a row a moment (paired by the step they were read at, or
  each against time); each axis as it is, its natural logarithm or its reciprocal (of a Celsius temperature, 1/K);
  a least-squares line through the points (`fit_line`), its slope, intercept and R². A y pairs with the x written at
  the same moment, or else the last x written before it (Stage 55).
- **`note {label, value, unit?}`** (Stage 55): a number the student writes, under a label (a standard's
  concentration): an entry of no quantity and no instrument.
- (Stage 229's `merge`, a member's entries merged into a notebook: retired with the class layer in Stage 231,
  `docs/TDD_231_COMMUNITY_PIVOT.md`; a journal or save that holds one is refused, with why.)

**A spectrophotometer** (Stage 55, `lab/spectro.hpp`; `docs/TDD_55_SPECTRO.md`): a single-beam instrument, matterless
like a balance, its own kind (`spectrophotometer`, a footprint of 5 × 3).
- **A cuvette** (`data/glassware.json`, `cuvette`, design): a round glass cell 12 mm across outside, 10 mm inside: its
  path. Only a cuvette fits the well: `insert {spectrophotometer, cuvette, onto?}` stands it there (as `weigh` sets a
  vessel on a pan), `remove` takes the instrument from under it; a cuvette lifted out leaves it where it stood.
- **Its wavelength**, `tune {spectrophotometer, nm}`: 380 to 780 nm (the simulation's light), to the nanometre; the
  true wavelength is the one set plus an error drawn once from the seed within ±2 nm.
- **`blank {spectrophotometer}`**: the detector's signal through what stands in its well now, at the wavelength set,
  kept as its 100 % T (saved, not digested). What it reads after is −log10 of the signal over the blank's, to 0.001;
  past 3.000, `OL`; without a blank, nothing.
- **Its light** (`data/instruments.json`, design): a tungsten lamp (Planck's law at 2900 K) through a triangular slit
  of 4 nm, the sample's transmittance from the pass's own spectra (each solute's decadic molar absorptivity at 1 nm,
  water's own) along its path at the beam's height, 15 mm over the cuvette's floor: the layer there, or air when the
  liquid stands lower, nothing through solids at it. Stray light: 0.1 % of the band's light in the blank, of every
  colour the lamp gives, through the sample. So Beer and Lambert hold where they do (A within half a percent of
  ε c l at 750 nm up to 1), a high absorbance flattens (an ideal 2.5 reads about 2.45), and a wavelength changed after
  the blank reads the lamp's slope.
- Quantities: `absorbance`, `nm` (§13.3); both are an instrument's in the notebook, by instruments or not.
- **Its cell holder** (Stage 56; `docs/TDD_56_RATES.md`): `holder {spectrophotometer, celsius}` sets it (20 to 80 C;
  without `celsius`, off). While it is set and a cuvette stands in its well, a heater along an edge from the mains
  into the cuvette's lowest layer (warmth at a column's foot overturns through it), its power 5 W for each kelvin the
  cuvette is under the set temperature, at most 10 W (`data/instruments.json`, design); it only heats. The edge is made
  when it is wanted and taken off when it is not; the set temperature is saved and, while set, digested. A quantity:
  `holder` (C).
- **A suspension in the beam** (Stage 56): the grains a cuvette's stirring holds up (its `suspended` share, Stage 32)
  dim the beam, each taking twice its cross-section out of it (a grain far larger than the light's wavelength), the
  same at every wavelength: 50 mg of copper oxide's 38 µm grains held up in 3.5 mL read 0.39. Only the settled share
  stacks at the floor. Stopped, they settle out of the beam within half a minute. A vessel's quantity: `suspended`
  (%, the share of its solids held up).

**Places.** The bench is a grid of squares (28 × 15 in the demo's benches).
- **Footprints.** An item on the bench stands on a footprint of squares: the room for its body,
  what stands on its mouth starts above it, and a vessel's stand over a burner. Footprints are by
  kind and volume, or the bench's own `size`:
  - a vessel under 100 mL, 2 × 6; a larger one, 3 × 7;
  - a condenser, 2 × 5;
  - a balloon, 4 × 5;
  - a burner, 3 × 3;
  - a viewer, 7 × 4 (its case and screen, and its probe's holder beside them);
  - a balance, 4 × 2 (Stage 50);
  - a signal part, 1 × 1.

  Footprints never overlap; `at` is the footprint's top-left square.
- **Places.** An item is on the bench, on a vessel's mouth, under a vessel (a burner), in Storage (the outbox),
  or in the trash; or it has left the world (`retired`, Stage 61).
- **Resting on a mouth** (Stage 437, docs/TDD_437_RESTING_FLASK.md). A piece of glassware (not an outlet's, a
  syringe's) whose outside is wider than another's mouth rests on it, sunk till its outside meets the mouth's inside
  (`glass::rests_at`: a sphere's `R − √(R² − m²)`, a flat floor wider than the mouth on its rim); one narrower would
  go in, and is stood in instead. Its cells stand that far down; its own mouth is open to the room; the other's mouth
  exchanges with the room through the gap round its rim (§6). Each of its rings faces each cell of the other's
  column over the span they share under the rim (as a vessel stood in another, §6), a flat floor's base disc over the
  mouth the gas under it; what is over the rim faces the room. Glass on glass along the rim passes no heat (a line).
  It rests on neither a vessel that rests or stands in another, nor one that pours or is poured into.
- **Supplies** (Stage 61; the cabinet before it). What the bench gives without a square (`at`) is a **supply**: a
  template, made once in a world of its own (a bench of it alone, never stepped), and **no part of the room's
  world**: no cell, no edge, no step. A supply never runs out. **Taking one out** (`take`) grafts a copy into the
  room's world: its template's cells added and supplied as they are there (at the room's temperature, as the bench
  describes them), each layer under the cell over it, its edges joined to the room, the room's air and the mains;
  the ledger counts what came in (C9). The first copy has the supply's id, the next `id2`, `id3`... (an id is never
  given twice). A command that names a supply none of whose copies is out takes one out first, into Storage, from
  where the command puts it; refused, it leaves the lab as it was, that copy too. Nothing goes back to Supplies.
  A supply's template is a pattern (Stage 188): built once and shared, never changed, by every lab of the process
  that holds the same supply on the same tables.
- **Storage** (Stage 61: the outbox): as many slots as it needs, at least six, a goal on any (§13.5). What is in it
  is in the world and simulated (it cools, reacts, evaporates), and is used straight from there (placed, heated,
  attached, poured from) as the cabinet's was. What went to the cabinet goes to Storage: `stow`, a stopper that
  pops with no square beside, a shattered vessel, `unheat`, `detach`, `unweigh` and `remove` with no room beside,
  `restore` where its square is taken.
- **The trash** (Stage 61): an item put in it is **frozen** (all its cells: it takes part in no process, its edges
  closed), and `restore` thaws it exactly as it went in. Emptied (`empty_trash`, or past its capacity), an item
  **leaves the world**: its cells are retired, the ledger counts what left (C9), and it is no longer an item.
- **Setting down.** The lab sets an item down "beside" another (after `unheat`, `detach`, a
  burner left by `submit`) on the first free footprint: rows by how far their foot is from the
  other's foot, then columns by how far from it, the left first.
- **Using it.** Equipment is used on the bench, or straight from Storage; a command on an item in the trash is
  refused (but those that take it out).
- **The bench file** gives each item its square (`at`), or makes it a supply. A
  `chem-bench/1` file is a grid of cells, one item to a cell: each footprint is one square.

**Commands** are JSON objects with a `do`. They are everything a player can do; a host maps
input to them, and a session script is a list of them.

- **Each command an entry** (Stage 180, `docs/TDD_180_COMMANDS.md`). The commands are listed once
  (`lab_commands.cpp`'s `COMMANDS`): each name with its handler and its marks (whether it may name what is in the trash, whether
  it is a wait). The lab finds a command's handler by its name. The command format's variants (§13.8) name the
  same commands in the same order, held by a test: a command without a declared shape, or a shape no command has,
  is found.
- **A kind as its components** (Stage 182, `docs/TDD_182_KINDS.md`). The circuit's kinds (an electrode, a multimeter,
  a supply, an LED, a resistor) are each one entry (`kinds.cpp`): its name and footprint, whether it holds a cell,
  its terminals, what it reads and is set to, and how a bench builds it, what it is in the circuit, its view, its
  report and its stated error. The lab asks the entry, not the kind (ctest `lab_kinds`). (Stage 183) And the screen
  its own (`ui_kinds.cpp`): a kind's drawn size, its jacks (its ports, where), its body in the picture, its readout,
  what a drag of it onto another item does. (Stage 184) The instruments (a balance, a spectrophotometer, the spectral
  viewer, a thermal camera) are entries too: what stands on them and how high, what they measure, what they do each
  step, the commands that act on them. (Stage 185) Their screen's entries too: what stands on them, a slider, an
  instrument's screen, the reading its record button offers.
- **A refusal is a reason** (Stage 180): an id, its values by name, and the English its text is made from (today's
  text exactly), at the place that refuses; an id names one set of words wherever it is given (ctest
  `lab_reasons`). The lab keeps the last refused command's reason (`Lab::refusal()`): what a replay's reader groups
  refusals by, and what a table of another language will be keyed on (T-COM, localisation).

| `do` | Fields | Effect |
|---|---|---|
| `take` | `supply`, `at` [column, row] or none | (Stage 61) a new copy of a supply, onto a free square of the bench, or with none into Storage; refused where it has no room |
| `place` | `item`, `at` [column, row] | from Storage or the trash onto the bench, or along it (a signal part too); a supply none of whose copies is out, taken out; refused where something stands, off the grid, or while the item is joined to another |
| `move` | `items`, `by` [columns, rows] | several items and parts along the bench together, by one offset: all of them or none, with the reason (one would be off the grid, or land on something left behind) |
| `stow` | `item` | into Storage (Stage 61: its first free slot without a goal; nothing goes back to Supplies); a signal part back to the cabinet's parts |
| `trash` | `item` | (Stage 34) puts an item or a signal part in the trash: an item frozen there (Stage 61: as it went in, taking part in nothing; refused as `stow` is), a part with its settings kept and its wires and rigs, those to anything outside it too, off the lab and kept with it (a circuit with all it holds; Stage 38: until then those to outside were taken off for good), signalling nothing while it is there. The trash holds 64 (`TRASH_MOST`), oldest first out: an item out of the world (Stage 61), a part for good. Any other command on what is in the trash is refused, but `place` (out onto a free square), `stow` (an item, to Storage), `restore` and `empty_trash` |
| `restore` | `item`, or none | (Stage 34) brings back what was last put in the trash, or the one named, thawed as it went in (Stage 61), to where it stood: its square, or Storage. Where its square is taken an item goes to Storage, and a part stays in the trash and says so. A wire or a rig kept in the trash comes back once both its ends are on the lab again (Stage 38), and a controller rigged again tunes itself |
| `empty_trash` | — | (Stage 38) everything in the trash leaves it for good, as the oldest does past its capacity: an item out of the world with all it holds (Stage 61: its cells retired, the ledger counting it), a part scrapped with what joined it. Refused when it is empty |
| `heat` | `burner`, `vessel` | puts the burner under the vessel, from the bench or straight from the cabinet (its valve as it is) |
| `unheat` | `burner` | takes it away, to stand beside the vessel |
| `valve` | `burner`, `to` (0 to 1) | sets the flame: the conductance to the vessel is `to` × the burner's. Refused for a spirit burner |
| `light` | `burner` | (Stage 124) a match struck at a spirit burner's wick: its cap off, `match_w` into its zone from the mains for `match_s` (data/flame.json), lifting it past its fuel's autoignition. Refused for any other burner |
| `snuff` | `burner` | (Stage 124) a spirit burner's cap put on: its wick fed nothing more, its flame goes out |
| `flame_test` | `burner`, `from` | (Stage 82, §12.5) a loop's drop of `from`'s liquid in the burner's flame: each shown element's atoms in the drop join the flame's load, fading in 3 s (Stage 85: every metal of its positive ions held, those with lines coloured; a burner's `flame_umol` reads them). Refused for a burner not lit, a lamp or an oven, and a vessel with no liquid |
| `stir` | `vessel`, `on` | stirring: the vessel's mixing is 3 while on (§7) |
| `pour` | `from`, `to`, `ml` or `all`; `about` | moves liquid, with what is dissolved in it in proportion, and its enthalpy; with `about` (Stage 50), the hand's amount (Readings) |
| `tip` | `from`, `to`, `species`, `g` or `all`; `about` | moves a solid, with its particles in proportion; with no `species` (Stage 50), the solids in proportion to their masses; with `about`, the hand's amount |
| `weigh` | `balance`, `vessel`, `onto` | (Stage 50) puts the balance under the vessel where the vessel stands, from the bench or straight from the cabinet; with `onto`, sets the vessel on the balance where the balance stands (its foot on the balance's, centred), from the bench or the cabinet, as `place` moves it. Refused under a vessel with a burner or a balance under it, and over anything the vessel would stand on. (Stage 124) A spirit burner is weighed as a vessel is, its bottle's fuel and its glass; a weighed one goes under nothing until it is off the balance |
| `unweigh` | `balance` | (Stage 50) takes it away, to stand beside the vessel |
| `tare` | `balance` | (Stage 50) its tare becomes its load's conventional mass now (0 with nothing on it). Saved; not digested |
| `probe` | `viewer`, `on`, `at` | (Stage 42) fixes a viewer's probe: `on` an item or a part (its id; the viewer itself too: it reads its own screen, a frame late), at `at` [u, v] of it in its own frame (0 to 1 across and down its rectangle upright; 0.5, 0.5 without); with `at` alone, on the room at that point (in squares from the bench's top-left corner); with neither, back in its holder. Refused for a viewer off the bench, or on what is in the trash or is not there. It goes back to its holder when what it is on leaves the lab (a part scrapped, the trash emptied) or the viewer leaves the bench. Saved; not digested: it acts on nothing in the world |
| `frame` | `item`, `room` or `home` | (Stage 48) fixes a thermal camera's frame on the room, its top-left at `room` [x, y] in squares from the bench's top-left corner; or sends it `home`, over the camera's own screen. Refused for a camera off the bench. Saved; not digested |
| `thermal` | `item`, any of `palette`, `emissivity`, `reflected_c` (a number, or "room"), `markers`, `range` ("auto", "lock"), `level_c`, `span_c`, `gain` ("auto", "high", "low") | (Stage 48) a thermal camera's settings, each checked first (a refused command changes none of them). Saved; not digested |
| `attach` | `item`, `to` | puts a balloon or a condenser on a vessel's mouth (from the bench or straight from the cabinet): a gas connection, and the mouth closed to the room; (Stage 437) a piece of glassware wider than the mouth rests on it (Places) |
| `detach` | `item` | takes it off and sets it down beside the vessel: the vessel's mouth open to the room again; a balloon is then sealed |
| `under` | `item`, `of` | stands a vessel under another's outlet: a drain (§6). The drain comes off when either vessel is placed elsewhere, moved apart from the other, stowed or handed in (at a step boundary); moved together, they stay joined |
| `undrain` | `of` | takes away what a vessel's outlet runs into (Stage 34): the drain comes off, both vessels stay where they are |
| `submit` | `item`, `slot` | hands it in, to a slot of Storage (§13.5; Stage 61: the outbox, its slots as many as it needs, and what is in one taken out again as from Storage); it must not be on or hold anything. It leaves an outlet it stood under. A burner under it stays on the bench. With no `slot`, the first free slot without a goal, else the first free one; refused when the slot holds something, or none is free |
| `goal` | `slot`, `name`, `terms` | the player's own goal for a slot (§13.5), made or changed; refused on a game goal's slot |
| `ungoal` | `slot` | takes the player's goal off a slot; refused for a game goal |
| `wait` | `seconds` | advances time |
| `wait_until` | `item`, a condition, `timeout` | advances until `species` is `below_g` or `above_g`, or the item is `below_c` or `above_c`; or until the alarm `rings`; fails at the timeout |
| `part` | `kind`, `at` | a timer, monitor or alarm out of the cabinet's parts onto a free square (§13.3) |
| `scrap` | `part` | back to the cabinet's parts, with its wires and rigs |
| `set` | `part`, a monitor's `item`, `what`, `measure`, `compare`, `value` or `values`; a timer's `seconds` | its settings |
| `wire`, `unwire` | `from`, `to` | a part's signal into another's input |
| `rig`, `unrig` | `from`, `item`, `control`, `on` and `off`, or `change` | a part's signal onto a control: a vessel's `stir`, a burner's `valve`, a timer's `reset` |
| `reset` | `timer` | back to its preset, by hand |
| `ack` | `alarm`, or none for all | answers a ringing alarm |

- **Refusals.** A command that cannot be done is refused with its reason, and changes nothing: an
  unknown item, the wrong kind of item, a mouth that is taken, more than a vessel holds, liquid
  that does not fit, a seal on a vessel not at the room's pressure (§6), a pour or a tip into or
  out of a sealed vessel, anything done with a broken one. One exception: a command that
  changes connections takes effect at a step boundary, so it first takes the lab to the end of a
  step in progress (at most one step, 1/60 s).
- **Tipping is instantaneous**, along a handling connection that passes solid and never gas. It
  leaves a step in progress, so a change of connections after one takes the lab to that step's end
  first.
- **Pouring is a control** (Stage 27; asked for by the user, 2026-11-22). A vessel in a **pouring
  position** over another pours down a drain with a rate (§6), which the control sets each step:
  - **A pour by hand** (Stage 31): the player carries a vessel over another and presses. The vessel
    goes from the hand to where its pouring lip (the one nearer the other's axis) is over the middle
    of the other's mouth, a little above it, and turns about that lip while the button is held, up
    to its **full tilt** (the turn at which it holds nothing below its lip: 109° for the bottle);
    let go, it turns back upright and is in the hand again, where the pour ends. It is drawn so
    (§12.3). `pour {from, rate}` (0 to 1) sets the tilt's share of the full tilt.
    What runs is what the geometry gives (§11): nothing until the liquid's surface stands over the
    lip; then, each second, **Torricelli's speed over the wet part of the mouth's opening**,
    `Q = Cd ∫ sqrt(2 g · depth) dA`, contracted as a jet from a sharp edge is (`Cd = π / (π + 2)`,
    Kirchhoff). Short of lying on its side the liquid leaves level over the lip, through the
    opening as seen from the side: a weir, for a small head `Cd sqrt(2g) (π/4) sqrt(2R / sin θ) h²`.
    Turned further it leaves along the mouth's axis, through the opening itself; upside down that
    is an orifice under the head. One integral; never more in a step than stands over the lip, so
    the surface comes down to the lip and not under it. The vessels' own rates (below) are what
    their mouths pass under a head of 5 to 6 mm.
    **A lip holds** (Stage 172; `docs/TDD_172_LIP_STREAM.md`; R-LIQ-2). A dry lip holds its liquid
    back as a floor holds a puddle (§11, A liquid's surface at rest): nothing runs until the liquid
    stands over the lip by a puddle's thickness of it as it is (water 1.7 mm; ethanol, which wets
    dry glass, nothing; mercury 3.5 mm). Then it lets go and runs by the law above under all its
    head, on down to the lip; once none stands over the lip, the lip is dry and holds again. One
    flag a pour, saved. A script's pour and an upside-down one are not held.
    **A hand's pace** (Stage 172, 174; `Ui::Impl::hand_frame`). The user, 2026-12-04: "a full pour from any
    vessel with any liquid quantity should take 5 seconds of lab time until no liquid comes out (either empty or
    some residue is stuck) ... a smooth step of flow, where it starts slow, increases for 2.5 seconds, then
    decreases for 2.5 seconds until empty"; 2026-12-05: "from the moment I press the mouse button ... the approach
    to make the surface meet the lip ... as quick as possible without being jarring to look at, not in lab time -
    but animation time ... Same when releasing the pour", and "The different animation phases make the vessel
    jerk around horizontally and angularly". A hand's pour is four moves, each begun where the last left the
    vessel and as fast as it was turning and moving then, so that nothing jumps in where it is or how fast it goes:
    - **To it**, by the screen's clock: from the hand to the pouring place and turned on to the tilt at which what
      it holds first leaves its lip as it is (`Lab::pour_starts`: a dry lip's hold and its film's, §12), both on
      one curve, fast at first and slowing as it arrives (I_u(2, 3), its speed 12 u (1 - u)^2) over
      `MOVE_SECONDS` (0.5 s) for the whole way, less for part of it (its root). At any speed of the clock the
      same half second; the lab's clock runs on meanwhile at its own.
    - **Pouring**, by the lab's clock: all that is in it (or all but what its bar asks to be left, below) in
      `POUR_SECONDS` (5 s) **from the pour's start** (Stage 345: the press, the approach and the bar's second; the
      press itself until then): the rate the hand means is a smooth step up over 2.5 s to `V / 2.5` (V what was in
      it at the start, less what is to be left: 96 mL/s for 240 mL, 12 for 30) and a smooth step down over 2.5 s; what is behind or ahead of that plan is made up over a quarter of
      a second, so that by the end all of it is out but what the lip keeps (its last few drops: the stream ends at
      5.0 s, the lip's film drips on to some 5.6 s). The vessel follows the tilt its law gives that rate at as it is
      filled now (`Lab::pour_tilt`) as a hand follows what it means, critically damped at 12 a second (`FOLLOW_RATE`:
      no jump in how fast it turns, into its full tilt too), and never back while the button is held (where something
      is to be left, back as its law asks: a falling rate with liquid still in it is a vessel turned back). Where it is
      held follows its stream's reach the same way (the user, 2026-12-05: "After the last drop, the vessel jerks
      suddenly ... I expect it to not move or move smoothly"): a step in what runs, a lip's film taking hold of its
      last drops, moves neither the vessel nor what falls from it by a jump. Past the five seconds it comes to rest
      as it is. (Stage 207) The tilt is asked of the law from where it was a frame ago, at a few tilts a frame (each
      tilt asked is the vessel's volumes worked out at it; Stage 528: at the few levels its answer reads, not at all 129),
      to a millionth of the full tilt.
    - **Let go** (the user: "I expect the liquid to simulate as if it's tilted back, slowing down with the
      appropriate flow at each angle"), by the lab's clock: it turns on no further, and what runs dies away as a
      smooth step down over `BACK_SECONDS` (0.6 s) from what ran as it was let go, the vessel following the tilt
      its law gives that.
    - **Back**, by the screen's clock: upright and to the hand, slow from where it poured and faster after
      (I_u(3, 2), the approach's mirror), in half a second for the whole way. Pressed again on the way, it goes to
      the pouring place again from where it is; pressed again as what it poured dies away, it pours on from there.
    - **To a mark** (Stage 345; the user, 2026-12-08: "a sort of compromise between free hand pouring and accurate
      pouring"). A vessel that holds anything (Stage 475: a liquid, a powder, or both) shows on the press a **pour bar**: a straight column `BAR_PX` (300) screen
      pixels tall, its foot (0 mL) at the pivot the vessel turns about at its pouring place (its lip's tip, `LIP_GAP`
      over the other's mouth; Stage 381, the user, 2026-12-09), beside it on its side away from what it pours into and
      clear of it at any turn (past the circle its farthest corner turns on), and its top what the vessel holds to its
      brim, so a larger vessel is more mL to the pixel ("less sensitive/accurate than pouring with a small vessel, which is similar to real
      life"). It is a simplified view of the vessel: its own marks, as printed on its glass (§12.3, "A vessel's
      print": the ink, the numbered ones numbered, none past its last), each where the volume its print says stands
      on this piece (a printed P at P / f); and what the vessel holds in it, each layer to its own height in its own
      colour as the pass draws it (one colour where it is mixed), falling as it empties. (Stage 475; the user,
      2026-12-14: "pouring doesn't count solids in the volume") Its volumes are what the vessel holds **as it stands**
      (`ItemView::held_ml`): its settled solids a **bed** at its foot, their gaps and all (their own volume over the
      share of the bed they fill, a heap's 0.5, a sludge's less, as the picture draws it; `bed_ml`), in their colour
      as the flat picture's sediment; its liquids over it, less what fills the bed's gaps, each in its colour, with
      what they hold up; a dry powder its heap. With no solids, its liquid's volume as before. Painted at the
      screen's own scale, the room seen closer or not. Nothing is filled behind it: its outline
      and its liquids' colours alone, its marks edged in black and all its writing white edged in black (the user,
      2026-12-09), read on the wall and on the bench alike. Beyond its numbers it says, as its marks read them, its
      target's volume, each boundary between its liquids and its surface, and its capacity as printed on it ("max
      250 mL" on a 250 mL beaker, by its mark); one nearer than 14 px to another already said is left out, the
      target's first, each by a short stub out of the bar; (Stage 475) the bed's top is such a boundary. The target is a level line across the bar, inside it, on its
      liquid, wherever the pointer is. The vessel's own marks and numbers are drawn last, over all of these.
      **The target bar** (Stage 381; the user, 2026-12-09: "a bar for the target vessel ... exactly like the pouring
      vessel bar ... the target line should be the expected volume after the pour, it should be reversly synced to
      the pouring bar target line, and be in the empty section"): what it pours into, drawn as the pour bar is (its
      liquids, its own marks and numbers, "max", its boundaries), `BAR_PX` tall to its brim, its top at that vessel's
      top, beside it on its side away from the vessel in hand, its writing on its side away from its vessel (a bar
      left of its vessel is written to its left, as in a mirror). Its line is what that vessel **will hold after the
      pour**, by simple addition: what it held at the press, and what held then in the vessel poured from less the
      target (`into0 + from0 − target`), in its empty part; it moves against the pour bar's line, by the bars'
      capacities, and holds still as the pour fills it, its note "N mL after" as its marks read it. Past its brim (a
      powder in it taking its room) the pour would spill: the line at the brim in red, the bar's outline red, a
      warning over it, its note "spills N mL"; past its last printed mark but under its brim, the line amber. A pour
      is never refused for it. A vessel of no known glass shows no target bar. The two bars' heights never overlap
      (the pour bar over the lip, the target bar under the other's top).
      The pointer's height on the screen is the **target: what is to be left**, from nothing to what the vessel
      holds now (the user, 2026-12-09). At the pour bar's height it is read on the pour bar; at the target bar's
      (Stage 381: "if it's at the height of the target bar, it should move the target bar target line") it is what
      that vessel is to hold after, read on the target bar, and from it what is to be left; between them, the pour
      bar's foot. It is read only once the pointer has left the press's height by more than `SNAP_PX`, so a hand's
      shake at the press keeps "all of it". Either way it locks onto **both vessels' marks** (and the foot, and what
      the vessel holds), placed on the bar it is read on: within `SNAP_PX` (6) of one, and within a third of the
      way to the next stop either side of it, so that two vessels' marks a few pixels apart leave room between them
      for a target of one's own. The target unchanged for `STILL_S` (1 s) of the screen's clock (a move that leaves it
      as it was, sideways or within a mark's lock, does not start the second again), a **segment** begins: the
      pour above, from what is in it to the target, in its five seconds. Held still from the press, the target is
      the foot and the pour is all of it, as before, a second later. The target changed while it pours, what runs
      dies away as let go, the vessel staying at its pouring place (`Hand::Waits`), held where nothing runs; its
      second over, it pours on to the new target. A target at or above what is left: nothing runs; it waits at
      the lip. Up and Down step the target a mark of either vessel, up to what it holds (what is said: "N mL to be
      left, M mL in the <vessel> after", or what spills). Letting go is as before.
      What is left ends within 1 % of the brim of the target (the plan's own catch-up; its stream's last drops);
      the lab is asked `pour {from, rate}` as by any hand.
    The keys `[` and `]` (or `-` and `+`) set the clock's speed a stop of its slider down and up, at any time, to
    watch a pour begin slowly (a hand at work still runs at 1x at the most).
    (Stage 475; the user, 2026-12-14: "Solids should be pourable just like liquids") A powder, dry or under its
    liquid, is poured as a liquid is: the same approach, bar, target, five seconds and let-go, the vessel turned to
    the tilt its law gives the rate the hand means, that rate as what it holds stands (`Lab::pour_tilt`: what runs of
    its liquid, and its bed's solids over their packing while the bed runs). The pace is the screen's;
    `pour {from, rate}` is as it was.
    With the liquid goes what is dissolved in it and the share of its solids it holds up (§11);
    the sediment stays, **decanted**, until its flat section stands over the lip, and then runs by
    the same law, by itself; a dry powder pours so too. (Stage 475; the user, 2026-12-14: "they should pour last,
    after all liquid layers") **The liquids first, then the bed**: the sediment runs only while none of its liquid
    runs over the lip (a film its tension holds there runs none), so a vessel empties from the top: its liquid layers,
    then its bed. Its settled solids are one bed (two powders put in one after the other lie mixed in it: not
    strata). Its stream leaves the lip as a liquid's does, along the same path, as wide as it runs as it stands, its
    grains a cloud through it (§12.3).
  - **A script's pour**: `pour {from, to, ml | all}` is as it was (Stage 27): exactly that much, at
    the vessel's own rate (`pour_ml_s` in `data/glassware.json`: a beaker's lip pours faster than a
    flask's or a bottle's neck), its liquid with what is dissolved in it, decanted; then upright.
  - **A placed pour**: `invert {item, over}` stands a vessel upside down above another, its mouth
    closed by a **cap**, held by a stand; `place`, `stow` or `submit` takes it off again, upright.
    The cap is a control as a burner's valve is: `cap {item, to}` (0 shut to 1 open), a slider in
    the readout, rigged from signal parts (`rig` its `cap`), followed by a controller. The flow is
    an orifice's under the head of liquid above it, `Q = to × Cd × A sqrt(2 g h)` (Torricelli; `Cd`
    0.61, a sharp-edged orifice; the cap's bore in `data/glassware.json`), its liquid with what is
    dissolved in it; air comes in through the cap as liquid leaves (its gas stays open to the room).
  - Either way the target fills and, filled past its brim, spills into the tray (§6); the stream is
    drawn as a body of the pass, a thin column of the liquid itself (§12.3).
- **Supports appear with the glassware** (Stage 27): a vessel over a burner stands on a tripod with
  a wire gauze; what is on a vessel's mouth (a balloon, a condenser) and a vessel set upside down
  are held by a retort stand and a clamp. They come and go with what they hold, are drawn by the
  pass as metal, and change nothing else (the burner's conductance is calibrated with its gauze).
- **Adjacency decides what joins what** (Stage 27), by each vessel's mouth (`data/glassware.json`):
  a balloon or a condenser fits a neck no wider than it seals (a flask's, a bottle's), not a
  beaker's rim; a vessel under an outlet, or under an inverted vessel, catches it if its mouth is
  at least as wide as what drips; a burner goes under one vessel. A join that does not fit is
  refused with the reason, naming the mouth.
- **A balloon bursts** when its contents pass its capacity: it comes off the vessel it is on
  (whose mouth opens to the room), its gas is the room's, and it cannot be used again. The report
  lists it among the lab's events.
- **A crucible** (Stage 111; glassware `crucible`, 30 mL, a porcelain wall): over a burner it stands in a pipeclay
  triangle; its **lid** a stopper with `lid_mm`, which rests on any mouth up to its width rather than sealing a neck,
  with a gap (`bore_mm`, `bore_length_mm`) its air exchanges through. A thermometer's `caught_up` condition: its
  reading within 0.05 K of what it follows (a tutorial waits on it before a reading).
- **A spirit burner** (Stage 124; a bench item of kind `spirit_burner`: `fuel_g` of ethanol, 30 g unless stated;
  `glass_g`; `radiant_fraction` to set its own): a burner (it goes under a vessel, on a gauze, as any does) of three
  cells, its flame's zone, its wick's top and its bottle (§7, Burning in a flame). It has no valve: a match lights it
  (`light`), its cap puts it out (`snuff`). Its view: `lit`, `capped`, `striking`, its contents its bottle's and its
  wick's, its `celsius` its zone's. On the screen a glass lamp, its fuel's level seen in it, its wick and its flame (a
  cone of its zone's temperature, blue with a little yellow at its tip); in its readout "light" and "cap". What stands
  on an instrument (a burner on a balance's pan) is picked before the instrument where they overlap.
  - (Stage 302) **Its account** (where the heat went, §13.20): since it was made, what its burning released (the
    table's heat of its vapour burnt to steam, from its zone's extents), what crossed from its zone to the vessel over
    it (along every edge to a cell of it: its floor's, a massless wall's, and an exhaust's), what its plume took to the
    air and its light to the room. Its quantities `released_kj`, `vessel_kj`, `plume_kj`, `light_kj` (a report's and
    a record's, "lamp.vessel_kj"); saved (`spirit_heat`), not digested: what the steps did.
- **Sealing, and what gives way** (Stage 28; asked for by the user, 2026-11-22). A vessel sealed has
  its own pressure (§6), in its report and its readout.
  - **A rubber stopper** (`attach {item: stopper, to}`, a bench item of kind `stopper`) seals a neck
    no wider than a balloon's fitting seals (adjacency, above). Its friction holds it in by a force
    (`hold_n`, 30 N, calibrated: `docs/DATA_SOURCES.md`): the pressure that pushes it out is that
    force over its neck's bore, +37 kPa in the flask's. Past it, the stopper **pops** out, beside
    the vessel, whose mouth is open to the room again. A vacuum only presses it in. `detach` pulls it
    out by hand.
  - **A screw cap** fits a bottle (its glassware's thread, `screw_cap`): upright, `cap {item, to}`
    0 screws it on and seals it, 1 takes it off. It is a control as the upside-down cap is: a button
    in the readout, rigged from parts, followed by a controller; set upside down, the bottle's cap
    is the orifice of a placed pour, and screwed on it comes off first. It holds until the glass
    gives way.
  - **Glass bursts** past its rating over the room's pressure (`burst_kpa` in
    `data/glassware.json`: a bottle +300 kPa, a flask +200, a beaker +150; calibrated): what is on
    its mouth comes off, a burner under it is set beside it, its drains come off; its gas goes into
    the room's air and the rest into the tray; and it is **broken**: empty, in the cabinet, refusing
    every use. A danger.
  - What gives way first is checked after every step: the stopper when it holds less than the
    glass, else the glass. Nearing it (80 %), the lab warns (§13.4).
  - Nothing pours or is tipped into or out of a sealed vessel (a held or placed pour, a scripted
    one): a sealed vessel takes nothing through a drain (§6).
- **Save and load.** A lab saves as text (`chem-save/2`; `/1` until Stage 177): every amount, energy and particle
  count, the connections, the processes' carried remainders, where each item stands, and whether
  a step is in progress. Numbers that are not integers are saved as their bits. A loaded lab
  continues exactly as the saved one would have (invariant D2): saved in a step a command moved
  matter in, it refuses until the step closes what a step in progress refuses (a change of the
  connections), as the saved one did (Stage 69). And it reads as the saved one read: the save holds
  the last step's flows (not state; what a vessel's boiling's bubbles and a reaction's rate are read
  from), and a vessel's contacts with what it holds are found as it loads (Stage 69).
  - **The state declared once** (Stage 177, `docs/TDD_177_DECLARED_STATE.md`). Each field of the lab's state is
    declared once, in a record of its struct. That covers an item, a part, a rig, a wire, the bench's own state, a
    cell, an edge, the remainders and the flows. A field's declaration holds:
    - its key;
    - its encoding (a number by its bits, a time, an enum by name, a cell or an item, a species or a reaction by
      its id);
    - its default (it is written only when it differs from it);
    - the item kinds it belongs to;
    - whether the digest reads it.

    The save and the load are made from the records; a field added is one declaration. The oven's square and the
    ledger of what came in and left (C9) are saved as well (until Stage 177 a loaded lab began its ledger again).
  - **`chem-save/2`** names the tables it was made on by their ids:
    - its species, in order;
    - its reactions, as a simulation orders them (those with a rate law, then the equilibria);
    - their hash.

    Every list by species or by reaction in it is in those orders. A save made on another species table is laid
    in the lab's by id, and a species it holds that the tables have not is refused by name: what it is made of and
    its charge are not known, so it can be neither kept nor left out with every total as it was. A save is checked on
    load against its declared format (§13.8). A `chem-save/1` save is turned into `/2` as it loads: its species are the
    tables' first (they only grow at their end), its reactions the lab's own, an item's kind and place by name; its
    lists by reaction, which name none, are read where they are as long as the lab's and begin at nought where not.
  - **An older save opens** (Stage 544, `docs/TDD_544_OLDER_SAVES.md`). A save's reactions are matched with the lab's by
    id, in whatever order either has them:
    - a reaction added since the save was made starts from nought and acts in it from then on;
    - a reaction the tables have no more is left out, its remainder (under a quantum) with it, as is a law set for it;
    - no matter is in a reaction, so every total is the save's.

    The screen says which were added and which are gone, once, as the save opens; nothing is refused for them.
  - **A copy** (Stage 188, `docs/TDD_188_COPIES.md`): a lab copied as itself, without a save's text, is the same lab
    (its digest, its save) and goes on as it would; what is of the lab object and not of its state (its stamp, a
    journal, a cost clock, the checks, the step's length and the guide's limits) is as a load leaves it. A controller's
    trial, a refused take's rollback and the screen's copy a lab so.
  - **A bench written back** (Stage 198, `docs/TDD_198_BENCH_WRITTEN_BACK.md`; D8): a lab that no time has passed in
    is written as a bench (`Lab::bench`, `cg_lab_bench`): the bench it was opened from, with every command it took
    since in its `setup`, in order (a refused one not). Opened, it is the same lab: its digest, and its save but for
    what is news (a bench's start is no news). Its unknowns stay unknowns, drawn again by its seed. After a step, and
    for a lab loaded from a save, it is refused: the save holds it.
- **Invariants.** With checking on (the default) every invariant of §18 is checked on every
  step. A failure stops the lab: it reports the invariant and takes no more commands.
- **Reports** are functions of state: per item its temperature, the volume of its gas and of its
  solids and liquids, and each species' amount, mass, particle count and size; and the world's
  totals of every element, of mass and of energy, with whether they are what they were at the
  start.
- **The digest** is the SHA-256 of the whole state: every amount, energy and particle count, the
  processes' carried remainders, the connections, the stirring, the step; and, once there is a
  part, the signals: every part's settings and state, the wires, the rigs. Where things stand is
  not in it. Equal digests are equal states.
  - (Stage 181, `docs/TDD_181_DIGEST.md`) It is made from the state's records (§13, Save and load): the lab's
    state written as the save writes it, each field declared digested, and hashed. It reads:
    - everything a save holds;
    - but where things stand (positions, footprints, an outbox's slots, an oven's square, a viewer's probe, a
      part's square and circuit);
    - but names (an item's id and label, a cell's name, a tubing's id);
    - but what happened (events, notices, the notebook, goals, the controls' log, the C9 ledger, a vessel handed
      in);
    - but a camera's display and the save's own head.

    So it reads what the digest before it did not: a cell's kind and volume, an item's links and settings (a
    burner's valve, a stopper's hold), the room's pressure, the last step's flows. A list of numbers is written to
    it by its places not nought, and a trial's copies by their own digests. A field's declaration says whether it
    is read; nothing else does.
- **Sessions** (`data/sessions/*.json`, `chem-session/1`): a bench and a script. A session's
  **record** (`bench/sessions/*.jsonl`) is the digest after each command; replaying the session
  must reproduce it (invariant D4).
- **A record's readings** (Stage 147, `docs/TDD_147_RECORDS.md`; `lab/record.hpp`): beside the digests,
  `bench/sessions/NAME.readings.jsonl` holds what instruments read after each command, each with its resolution: a
  vessel's temperature to 0.1 C, its pH to 0.01, its pressure to 0.1 kPa, its conductivity to 0.5 %, each substance's
  mass in each phase to 0.01 g (`converge_readings`, as the converged steps are held: §3), and each warning's and
  danger's time to a second (`RECORD_NOTICE_SECONDS`, a design value). The two say different things. The digests
  say whether the state is the same to the bit: a change that says it moves no behaviour holds them. The readings
  say, where a digest moved, whether anything a player could read did. A session **differs within its record** where
  every reading is within its resolution of the record's (a relative one's of the larger of the two; a reading only
  one has is nought in the other), and **beyond** it where one is not, or where the commands are not the same. Within,
  the record is made again as it is, the readings that moved listed in the stage's document; beyond is a change in
  behaviour, shown reading by reading and approved by the user before the record is made again.
- **A lab's tables** (Stage 148, `docs/TDD_148_TABLES.md`; `lab/tables.hpp`): a lab is opened on a species table and
  a reaction list (`lab::Tables`), the built-in ones unless it is given others (`Lab::open`, `Lab::load`, `Ui::open`).
  The species table is the caller's to keep while its labs live; the lab keeps its own copy of the reactions, in the
  order given (`Lab::tables()`). Each reaction is one over that species table: a lab refuses one of another. Everything
  the lab layer looks up of a species or a reaction it looks up there: the lab layer names the built-in tables in one
  file (ctest `game_tables`). A view names its lab's table (`LabView::table`, `ItemView::table`), and what reads a view
  reads by the table it names; a view made by hand names none and is read by the built-in table, each such reading
  counted (`table_fallbacks`: a lab's own paths make none). Copies of a lab (a supply's, a controller's trial's, a
  refused command's rollback, the screen's) are on its tables. A table is not state: no save, digest or export holds
  which one a lab is on.
  (Stage 478, §4.1 "A table set") A lab on a set read in play (`lab::tables_of`, `cg_lab_open_on`) sees, conducts and
  says by it: what a species does to light (the scene, a cloud's tint, the spectrophotometer's sample, the
  refractometer's: Stage 504), an electrode's
  material and its couples, and a reaction's texts are its table's. Two readings stay the build's, by name: the
  long-wave range's water and glass, and the colour reader's samples.

### 13.1 The screen

The screen is engine-free too (`lab/ui.hpp`): a lab, a pointer, and a draw list. A host forwards
its pointer, calls a frame, and paints the list. Everything a player does on the screen becomes a
lab command here, so it is the same on every host and is tested without one.

**Layout** (1920 × 1080): the cabinet on the left; the bench's grid of squares in the middle; the
outbox under it, as wide as the bench (Stage 241: the drawer of signal parts beside it until then, its parts the
cabinet's since); on the right the readout; on top the clock.

**Supplies** (Stage 48: the cabinet, the user's word; Stage 61: Supplies). Every supply is in a box of one size
(100 px square), two to a row, as large as fits it, its name under it.
- As many rows as fit over the trash are shown, scrolled a whole row at a time: by the wheel over Supplies
  (a notch a row; over the bench the wheel zooms: Stage 290, at any view), or by its bar, dragged.
- What is scrolled out of sight is not on the screen.
- **A box is a picture** (Stage 61), captured ahead, never rendered live: of the supply alone in its box, by the
  renderer's own source on the CPU (`optics_pixel`) from the screen's own scene, and **painted by the screen under the
  pass** (the draw list's `Image`, the host's texture kept by its hash): it is no part of the scene, and no ray of
  anything rendered meets it (the user: a picture in the scene was a screen's three primaries, seen in colours through
  the rims of what was held). It holds to the pass within 8-bit rounding. Pictures are kept by what is drawn of a supply (a hash of
  it), built ahead for the benches of `data/` (`make pictures`, `chem_tool capture`: the file is its cache), given
  back by the host and kept by it; a box with none yet is drawn by the pass while its own is captured apart, a
  supply at a time.
- **The panels are the screen's, not the room's** (Stage 61, the user): what is held over Supplies, Storage or the
  trash sees the room's wall through it, the bench's grid continued over them, not their boxes, pictures or what
  stands in them (their bodies carry the pixel source's `PANEL_BIT`, passed over wherever something in hand covers
  them within its outline; their outlines are drawn over the pass). A vessel in a panel likewise sees the wall.
- Dragged out, a supply gives a copy (`take`): onto a free square, onto equipment as the copy would be, back over
  Supplies or into the trash nothing. Carried to Supplies, an item goes to Storage.
- **Search** (Stage 61): a field over Supplies and one over Storage (`search:supplies`, `search:storage`), typed
  into once clicked (Escape clears it). Its words, any order, any case, each matching one of a box's keywords
  (`lab/search.hpp`): what it is (its id, label, kind, glassware, capacity), what it holds (each species' id, words,
  formula and phase, "solution", "empty"), what it is made of (its wall), what it is for (a slot's number and its
  goal's name), its state (hot over 40 °C, cold under 10 °C, boiling, sealed, stoppered, broken).
  - **A soft match** *(Stage 225; asked for by the user, 2026-12-05: "I want all search capabilities in this game to
    be a fuzzy soft partial match, which will help with small changes and mistakes in spelling.")* A typed word
    matches a keyword it starts (as it did from Stage 61); or, three characters or more and from a letter, one it lies
    within ("sulf": "bisulfate", "so4": "h2so4"); or one a slip or two of spelling from one of its starts, its first
    letter as typed: a letter put in, taken out or changed, or two neighbours swapped, each one slip (the optimal
    string alignment distance), one slip for a word of five to seven characters, two from eight ("beakr", "aluminum",
    "sulphate", "phenolpthalein"). A word under five characters, or with a digit in it, has no slips: four letters and
    a slip met too many words ("titr": "litres", "nitrate"), and a capacity, a slot or a formula is meant as typed
    ("250ml" finds no 200 mL flask, "h2so3" no sulfuric acid; "50ml" lies within no "250ml"). In Supplies and
    Storage what it finds is filtered as before, in its order (no box moves as a word is typed); the experiments'
    list ranks it (§13.7: the user, 2026-12-05, "rank exact matches first in the experiments list"). Every search of the game is this one: Supplies',
    Storage's, the experiments' list's (§13.7) and the author's palette (§13.11, by the cabinet's).
- Instruments in it are off (their screens dark).
- **Its parts** *(Stage 241; asked for by the user, 2026-12-06: "I don't like the fact that parts are not a section of
  the supplies. Please merge the parts menu into the supplies.")* After its supplies, a box for each signal part
  (timer, monitor, alarm, notice, writer, controller: its name under it) and one
  for glass tubing (§12, Glass tubing); (Stage 246) each drawn as the bench draws it, below. A part's box is pressed as the drawer's tile was (§13.3): in hand, then put
  down on a square; the tubing's starts laying one (pressed again before a point, the next bore). Its search finds
  them by their names and what they do. Their names stay `drawer:<kind>` and `tubing:new`.
- **Its tabs** *(Stage 241; the user: "add tabs to the supplies cabinet, where each tab is a filter for a theme ...
  This should clear a large portion of the screen")* Two rows of four under its title, each a theme's filter
  (`lab/themes.hpp`), the chosen one lit, its boxes from their first row: **all**; **glass** (a vessel or balloon
  holding nothing but air, a stopper, the glass tubing); **materials** (one holding something); **acids** and **bases**
  (a material whose liquid's pH is at most 5, at least 9: water's 5.6 with the room's carbon dioxide neither, a
  metal's salt whose ion takes water's hydroxide an acid as its solution is; one past the pH's range by its free
  hydrogen and hydroxide ions; a dry supply by 1 g of it in 100 g of water, Stage 246 below); **heat** (a burner, an oven, a spirit burner); **instruments**
  (a kind's entry names its theme: the balance, cameras, viewer, spectrophotometer, electrodes, meters, power supply,
  LED, resistor; a discharge lamp, which heats nothing); **parts**. A tab with nothing in it on the bench is not
  shown (its place left empty). The search narrows within the tab. Under the parts' tab, how a part is wired. A tab
  is the player's under a tutorial too, as the search is, and no tutorial's step (the recorder leaves it out): a
  play, a pupil and the host's `reveal` press the tab that holds what they take (`tab:<key>`; `lab::scroll_to`).
  The screen's work keeps it (`cabinet_tab`, left out at "all").
- **A dry supply's acid or base** *(Stage 246; the user's choice of the next stage, 2026-12-06)*: a supply that holds
  no liquid is an acid or a base by the pH of 1 g of its solids in 100 g of water at 25 C, as a supplier's sheet
  states a solid's (10 g/L): the cell's fast reactions solved together with each crystal's dissolving (rated, §7, but
  at its balance in a sheet's flask; `ItemView::ph_in_water`). Potassium hydrogen phthalate is an acid (3.99), alum
  and the copper sulfates are (3.9, 4.9); sodium carbonate (11.3), chalk (9.9), slaked lime (12.5), magnesium
  hydroxide (10.4) are bases; ammonium chloride (5.1) and sodium acetate (8.8), a weak base's and a weak acid's salts,
  sodium bicarbonate (8.1), salt and the metals are neither. A reaction with water that is rated and no dissolving (an
  oxide's or a nitride's slaking: magnesium oxide, its nitride) is not taken: they are neither. Worked out once, for
  each supply's template as the bench is first viewed (a template is shared by every lab of the process, Stage 188),
  never at a frame. Where the open file withholds pH (§13.10) no supply is an acid or a base: those tabs are not
  shown, which would tell it.
- **A box as the bench shows it** *(Stage 246; asked for by the user, 2026-12-06: "Each element should look exactly
  like it would when placed on the lab grid, including parts")*: a supply's box was already its picture by the
  optical pass (Stage 61). A part's box is now too: its face, its lamp, its port and sense port, a timer's strip,
  bodies of the pass as a freshly placed one's in the bench's proportions, at the box's size (64 px: a bench's own
  square, 20 px on a 56 by 30 bench, would leave its face too small to read). The glass tubing's box is a stretch of
  the stock tubing across it, glass of the pass. Each is a picture like a supply's (its key: the renderer's, the
  part, its size; `part:<kind>` in the build's list, `make pictures`), traced once and then shown; until it is, its
  bodies are traced live.
- **What it is** *(Stage 246; the user: "Right clicking a supply cabinet element should show the details of it, but
  also a description, for example right clicking a monitor in the supply cabinet should show an explanation about
  what monitors are and how to use them")*: the right button on a supply chooses it (its details in the readout, as
  before) and adds what it is and how it is used; on a part's box or the tubing's, nothing is taken in hand and the
  readout says the same of the part. The texts are `data/about.json` (`chem-about/1`), one by an item's kind, a
  vessel's by its glassware, a burner's lamp, a condenser (`lab/about.hpp`); every kind the palette, a bench or the
  cabinet's parts hold has one (a test), and every text names a thing that can be in the cabinet.
- **Storage takes the drawer's corner** (Stage 241): as wide as the bench, ten slots in sight.

**A thermal camera's frame** (Stage 48) is taken up by its handle, a tab over its top-right corner, as the
viewer's probe is:
- pressed and dragged, it goes where it is let go; pressed and let go in place, it is in hand until the next
  press;
- carried, the screen shows where it is, live;
- let go more than half over its own screen, it goes home; anywhere else, it is fixed on the room there;
- Escape puts a frame in hand back where it was.

Its controls are in the readout, while it is selected: the palette's chips, marks on and off, the gain, "frame
home", the emissivity and the reflected temperature − and +, AUTO or LOCK (locking at the span it shows), and the
level and span − and +. The readout says where its frame is, its hottest and coldest and where they are, its
centre, and the span it shows at what gain.

**A balance** (Stage 50) is a case with a steel pan and a display in its front, whose seven segments show its
reading (dark off the bench). A vessel carried onto it is set on its pan (`weigh` with `onto`); the balance
carried onto a vessel goes under it (`weigh`); carried away from under a vessel, it comes out (`unweigh`); a vessel
carried off it leaves it where it stood. Selected, its readout has "tare", and says what it reads, what is on its
pan, and its model's readability, capacity and linearity.

**Amounts** (Stage 50). While the pour menu is open, digits and a point type its amount, shown top right: mL of
the vessel's liquid, or, from a vessel with none, g of its solid. Backspace takes one back, Enter pours (or tips)
it, Escape closes the menu; the slider clears it. A tip button tips the amount typed, or all without one.

**Volumetric glassware on the screen** (Stage 52): tall pieces drawn no taller than 400 px, in their proportions; a
burette's stopcock a key across it, a mark etched round a neck at its true volume. A pipette carried onto a vessel
draws to its mark while it is empty, and stands on it and delivers while it holds liquid; a burette carried onto a
vessel stands on it; neither pours by tilting. The pour menu into a volumetric flask has "to the mark". A burette's
readout has its tap's slider and its reading; a mark's vessel says how its liquid stands to it.

**The notebook on the screen** (Stage 54). The top bar's "notebook" opens its panel over the bench: the last ten
entries, a plot of one column against another or against time (the column buttons cycle through them; each axis's
transform cycles as it is, ln, 1/x; "fit" draws the least-squares line, with its slope, intercept and R²), and the
loggers; "log 1 s", "5 s", "30 s" log the column last recorded, "unlog" stops them. In the readout, a "+" beside each
reading records it (`record:<item>:<what>`): a vessel's temperature, pH, volume and pressure, a balance's display.

**The report** (Stage 54): a tutorial's `report` (§13.2) takes the student's numbers on the card once the run is
complete, in place of the readout: a field for each result, typed (digits, a point, a sign, an exponent; Backspace,
Enter checks, Escape leaves it) and checked: the truth, worked out then, and whether the student's value is within
its tolerance or how far off it is, beside the textbook's ideal and why they differ.

**A spectrophotometer on the screen** (Stage 55): its case, a dark well on its top and two displays in seven segments
(the absorbance, and the wavelength set) are bodies of the pass; a cuvette carried onto it stands in its well, drawn
30 px across in its own proportions. Its readout: the wavelength's slider (`nm:<id>@<nm>`), a nanometre down or up
(`nm:<id>:-`, `:+`), "blank", "+ A" (record), what it reads, and a warning when it was blanked at another wavelength.
The notebook's **write row** (Stage 55): a label's field, a number's, "write"; the label stays for the next; a field
clicked into is replaced by what is typed next (Stage 56). A spectrophotometer's readout has its cell holder's switch
("holder off", on at 25 C: `cell:<id>`) and 5 C down or up (`cell:<id>:-`, `:+`), and the warmth of the cuvette in its
well (Stage 56). The top bar's
speed buttons, "check every step" and "reset" are narrower (Stage 55), so the notebook's button stands between reset
and the clock, no longer over it.

**The calculator and the reference** (Stage 58, `lab/calculator.hpp`; `docs/TDD_58_CALCULATOR.md`): the notebook's
panel has three tabs (`notebook:tab:<notebook|calculator|reference>`).
- **The calculator** (`notebook:calc:<mass|moles|solution|dilution|reaction>`): the student chooses what to work out
  and types its fields (`notebook:calc:field:<k>`: a formula's letters, a number's digits; a field clicked into is
  replaced by what is typed next); its working is shown as it is typed. A formula's molar mass and composition from the
  tables' standard atomic weights (`chem/formula.hpp`'s grammar, shared with the data generator; one of an element the
  tables do not hold is refused, naming it); moles, n = m / M; a solution's mass, m = c V M; a dilution, V1 = c2 V2 /
  c1; a reaction (chosen with `notebook:calc:prev`, `:next`): a mass for each term, each reactant's extent, the limiting
  one, what each term uses or makes, and from what was got of its first product, the yield. `notebook:calc:note`
  writes its main result in the notebook under its label (M, n, m, V1, theoretical, yield).
- **The reference** (`notebook:ref:<elements|species|reactions|solubility>`), from the simulation's own tables: the
  periodic table's first four periods with the elements the tables hold lit and their weights; every species' formula,
  phase, molar mass, ΔfH, S°, Cp; every reaction's equation and law; copper sulfate's solubility every ten degrees from
  0 to 90 C, the model's own equilibrium.
- A tutorial's check `calculated` (§13.2): the calculator shows a result of that kind.
- **The planner** (Stage 60, `lab/planner.hpp`; `docs/TDD_60_PLANNER.md`), the panel's fourth tab
  (`notebook:tab:planner`): a target's formula, grams and purity (`notebook:plan:target`, `:grams`, `:purity`); the
  route back from it a step at a time (`notebook:plan:add`, `:remove`), each step a reaction chosen with arrows
  (`notebook:plan:prev:<k>`, `:next:<k>`) among those that make what it is asked for (the target, or the first reactant
  of the step before that some reaction makes; another choice drops the steps after it) and the yield expected of it
  (`notebook:plan:yield:<k>`, %). Worked back: each step's extent, its product needed over its yield; every reactant
  it needs, the one the next step makes carried, the rest bought. `notebook:plan:goal` sets the target as a player's
  goal (§13.5) on the first free slot: its mass, at least, and its purity. `calculated` "plan" while it is worked out.
  The panel's close and erase stand at its right.

**A report's choices** (Stage 85): an item of the report may be no number but choices (`choices`: each a label and a
truth, an expression above zero where it holds; `single`: one only). The card shows them as chips (`report:<k>:<i>`);
checked, it is right where the picks are exactly the choices that hold, and those that hold are outlined. A choice item
is not asked as a prediction. **An unknown from a list** (`one_of` in place of `contents`): a vessel holds one of a list
of contents, drawn once by the bench's seed.

**Predictions** (Stage 55): while a tutorial runs and its report's predictions are not all made, and nothing is
selected, the readout's place holds a field for each (`predict:<n>`) and "predict" (`predict:make`); a prediction made
is kept as typed, and the report shows it beside the result ("you predicted ...").

**Progress** (Stage 55): the experiments list marks each completed experiment "done" and the first not done in the
catalogue's order, with a tutorial, "next". `Ui::progress`, `set_progress` (`chem-progress/1`: `{"format", "done":
[ids]}`; an id the catalogue has not is kept); the C API's `cg_ui_progress`, `cg_ui_set_progress`; the Godot host
keeps it in `progress_path` (`user://progress.json`), written whenever it changes.

**By instruments** (Stage 50) a vessel's readout shows its label, its thermometer's, its pH meter's and (Stage 65) its
conductivity meter's readings and
what its marks read of its liquid, never what it holds; the pour menu's slider speaks in its marks' terms, its tip
buttons are one, "the solid", and what the menu pours or tips is a hand's (`about`).

**An item's controls are not on the bench** (Stage 22, signed off by the user on 2026-11-21; asked for on 2026-11-20).
Until Stage 22 a vessel's "stir" button and a burner's valve stood on the grid beside the item,
always. They are interaction, not lab things, and they covered what the optical pass shows: they
are in the readout's column, under what the selected item holds, for the item that is selected
(a vessel standing on the bench with liquid in it: "stir"; a burner on the bench or under a
vessel: its valve, a slider from shut to open). Nothing of them is on the grid; a tutorial's step
that asks for one asks first for its item to be chosen.

**Gestures.** Everything is a click or a drag. **An item is carried** (Stage 27; asked for by the user,
2026-11-22): a click on it (pressed and let go over it) picks it up, and chooses it; it follows the
pointer with no button held; the next click puts it down, as the table says; a click where it cannot
go does nothing; a click on its own place, or Escape, puts it back. Over a vessel it pours into, the
left button pours by hand while it is held (§13: the vessel goes to the other's mouth, turned to
where its liquid first leaves its lip, in half a second, and pours at a hand's pace, §13 above; let go,
what runs dies away and it is upright again and back in the hand in half a second; pressed again before
that, it goes back to pouring), and the right button opens the full
menu. Dragging is for wires, sensing,
sliders and the selection's rectangle: a drag over an item moves nothing.

| Gesture | Command |
|---|---|
| carry an item to a free cell of the bench | `place` |
| carry an item to the cabinet | `stow` |
| carry an item or a part to the trash (the box at the cabinet's foot), or Backspace with it in hand or chosen and nothing being typed (Stage 34) | `trash`; the last put there stands in the box and is taken up again as an item of the cabinet is (`place`, `stow`) |
| the undo key (Ctrl+Z, Cmd+Z; Stage 34) | `restore`: the last put in the trash is back where it stood, and chosen |
| `]` or `+`, `[` or `-`, nothing being typed (Stage 174) | the clock's speed a stop of its slider up or down (the screen's: no command) |
| the trash box's "empty", while something is in it (Stage 38) | `empty_trash` |
| carry a burner onto a vessel | `heat` |
| carry a balloon, a condenser or a stopper onto a vessel | `attach` (a stopper: into its neck, sealing it; Stage 28) |
| drag a line from the end of a condenser's outlet to a vessel (Stage 34: as a wire from a part's port; to another vessel, it is moved; let go on nothing, it comes off; Stage 278: or click the outlet, then click where it ends) | `under`, after `undrain` where it ran into another; `undrain` |
| carry a vessel over another vessel: the left button | a held pour: `hold`, then `pour` with the tilt's `rate` while held; let go, `unpour` |
| carry a vessel over another vessel: the right button | the full menu: a slider for how much liquid, `pour`; a button for each solid, `tip`; upside down with a cap, `invert` |
| take a viewer's probe up from where it is (a click: in hand until the next press; or pressed and dragged: where the button is let go), Stage 42 | while it is carried it reads where it is, at every frame (a sweep of every nanometre first); let go on an item or a part, `probe` `on` it at that place of it; on the viewer's own screen, `on` the viewer; on the rest of the viewer, home; on the room, `probe` `at`; Escape puts it back where it was |
| the readout's "probe home", the viewer chosen (Stage 42) | `probe` (back in its holder) |
| the wheel or a pinch over the bench; two fingers or the middle button held; Home, Ctrl/Cmd+0 or the view's "fit"; the view's "whole" (Stage 42; Stage 290) | the room's view (below): zoomed about the pointer, a quarter a notch, 1× to 16×; moved; the experiment's first view again; all of it again |
| carry an item onto a slot of the outbox | `submit` to that slot (§13.5) |
| carry something off what it is on, or a burner from under a vessel | `detach` or `unheat`, then whatever the putting down means |
| drag the slider beside a burner | `valve` |
| click a spirit burner's "light" or "cap" (Stage 124) | `light`, `snuff` |
| carry a spirit burner onto a balance; a vessel onto a spirit burner (Stage 124) | `weigh` (`onto`); `heat` |
| click a vessel's stir button | `stir` |
| click a bottle's cap button, upright (Stage 28) | `cap` 0 (screwed on: sealed) or 1 (off) |
| drag a selection along the bench | `move` |
| press a part's box in the cabinet (Stage 241: in the drawer until then), then press a free square (Stage 34: in hand between the two, as an item from the cabinet; Escape, or a press off the bench, puts it back); or drag it out | `part`, and its settings open (§13.3) |
| drag from a part's port (or a monitor's sensing port) onto a part, a vessel, a burner (Stage 278: or click the port, then click where it ends; Escape lets it go) | `wire`, or the rig's settings: `rig` |

**The selection.**
- A click on an item, without moving it, chooses it. A click with Shift, Ctrl or Cmd adds an item
  to the selection, or takes it away.
- A rectangle drawn from an empty square chooses everything on the bench it touches; with one of
  those keys held, it adds to the selection.
- A click on an empty square, or Escape, lets go of the selection.
- The readout shows the last item chosen.
- A dragged item of a selection of several carries all of them, one `move` (all of them or none).
  Dropped on the cabinet, the equipment is stowed and the parts go back to it (Stage 241: the drawer until then).
- The selection is the screen's, not the lab's. A tutorial takes one item at a time.

A refusal's reason is shown in the readout, and nothing has changed. A click outside the pour
panel closes it.

**The clock:** pause; **a slider of the speed** (Stage 115; the user's request, 2026-11-29: "Up to 1,000,000x, and
also slowdown up to 1,000,000x ... as an exponential slider"), a place on its track `u` from 0 to 1 the speed
`10^(12u − 6)` to two figures, snapped within four pixels to a stop (each power of ten, 60× and 600×), 1× marked;
`speed:<n>` its place of a speed; reset. **A hand at work keeps the clock at real time at most** (the user's choice):
while a vessel is poured by hand or a plunger's handle is held, a faster speed is 1×, said beside the slider ("hand:
1x"), and comes back when the hand lets go. A frame advances the lab by its real time times the speed, at most twenty
simulated seconds a frame (at 1× and faster; slower, twelve hundred steps): beyond that the clock runs slow, never the
picture; slowed, a frame of a sixtieth of a second takes one step. The top bar's time is minutes, seconds and tenths
for the first hour (a digit more for each tenfold slowing past a tenth), then hours, days and years. **A frame's cost is the same at any speed** (Stage 36): a host gives the lab's steps a budget of
the CPU's time in a frame (`cg_ui_set_budget`; the Godot host 3 ms of a 120 Hz display's 8.3), and a
frame runs whole steps until it has spent it; what it could not run is run in the next frames, no more
than one frame's worth carried. Where a moment is heavy the clock keeps a lower speed for it, shown
beside the clock ("keeping 212x"), and the picture keeps its frames. The steps are the same steps however they fall
into frames (§3; `D1`): at 1× and faster each is 1/60 s, so a lab is the same at any of those speeds and any budget;
a slowed clock's steps are its speed's.

**The steps on a thread of their own** (Stage 164). Where a host asks (`cg_ui_set_threaded`; the Godot host wherever
there is a second core), a frame asks its steps of one thread, the stepper, and returns: the screen is painted and
its optical scene made while they run, of the lab as those steps began, so a picture shows the lab a
frame late. Whatever is next asked of the screen that could read or change the lab (a pointer, a key, a reading, the
next frame) first waits for them, at the end of a step, and then makes of them what a frame makes (an alarm's ring,
the view, the tutorial's following); what a host paints with (the draw list, the optical scene, the view's place,
and whether two screens stand side by side: Stage 512) never waits. So a gesture lands between whole steps, as it
always did, and whoever asks finds the frame's steps run. The lab's view is made on that thread too, once the steps
end and within their most (Stage 512): the screen that collects them makes none.
The steps are the lab's own, one after another on that one thread (§3: no threads inside a step), so they are the
same steps (`D1`). Under no budget a frame holds the steps it holds without the thread, a tutorial's frame among
them (the stepper stops in the second where the tutorial would make something of the lab, and goes on once it has).
Under a budget how many a frame holds is the machine's, as it always was: the steps have the budget whoever waits
(a screen that asks at once, its frames one upon another, finds no fewer steps run than it would have run itself),
and past it they go on while nobody waits for the lab, a millisecond's steps at a time, until they have had the
thread's most. The Godot host's most is three quarters of the display's frame (6.2 ms of a 120 Hz display's 8.3
where the budget is 3, 12.5 of a 60 Hz display's), the rest left for the screen to take its lab back before the
next frame begins.

**A command that runs the lab's time itself** (Stage 527): the pour panel's pour, whose every step is run as it is
pressed, up to a minute of the lab at once. On a screen whose steps have a thread and a most (a host that draws to a
display) the stepper runs it, as the one command it is, and the screen goes on drawing: the panel away, the pour as it
goes, from a view of the lab made after a step wherever a frame has drawn the last. What is asked of the screen
meanwhile that could touch the lab (a pointer, a key, the wheel, the view's calls) is kept in its order and done once
the command has ended, each finding the screen as if it had waited; the frames drawn meanwhile are then one frame of no
steps between one such thing and the next, and are recorded so, and a frame of no steps owes the lab none. So the lab,
the journal and a replay are those of a screen that waits (`D1`, `D9`). Anything else asked of the screen waits for the
command's end, and so does a screen with no thread, or none with a most, and a replay's.

**Invariants on the screen.** One step of every frame is checked against every invariant; "check
every step" checks them all. The readout's first line is the conservation laws: every element,
mass and energy unchanged since the bench was opened, or not.

**The readout** shows what the pointer is on: its temperature, its pressure (Stage 28; sealed: what
it gives way at, amber near it; broken: so), its liquid's pH (Stage 43), the volume of its gas and of its solids and liquids,
and each species' mass, particle count and size; then the lab's events and the last refusal.
**The cabinet's shelves** share its height among what the bench can put in it (Stage 28: 118 px
each, or less).

**The view of the room** (Stage 42; the user's word: to inspect small details closely, such as the
viewer's screen and its plot). A camera on the bench and the wall above it (Stage 290, the user's word: the zoom
does not move the cabinet; the cabinet with its trash and the outbox are the screen's, as they are at any view), from
1× (all of it) to 16×, zoomed about the pointer by the wheel or a pinch, moved by two fingers or the middle button.
**An experiment begins at its first view** (Stage 290, the user's word): what is placed (every item on the bench, on,
under or in another, a circuit's part, a tubing's path; the rectangle round their bodies as drawn) with a quarter of
its size more on every side, centred and as large as the view shows it whole, no closer than 4× (by the bench's edge,
as near its middle as the view allows); nothing placed, the bench's middle at 2×. Opening, choosing, resetting and
loading an experiment, and the author's bench, begin there; a resume point keeps its own view. Home, Ctrl/Cmd+0 and
the view's "fit" (in its top right corner, shown where the view is not the first) come back to it, the view's "whole"
(shown while zoomed) to 1×; its scale beside them. What of the bench the view puts past its part of the screen
(over the panels, the top bar) is not shown: not drawn, and not seen by the optical pass (§12.3), but what is in
hand. A ray bent through the bench comes to the room's wall at any view (Stage 294, the user's word: the refraction
bends the rays to the same background, as bright, whatever the zoom; the background does not change for being off the
view's part of the screen): one from a pixel within the view reads the room at the view continued past its part of
the screen, as the view lays the whole room out (what is drawn on it at 1×, past the screen's edge the far wall's
mean); one from a panel's pixel the screen's own wall, as at 1×. The top bar, the readout's column and the panels stay as they are, over the
room. The room is laid out anew at the view (§12.3), names and highlights over it are placed by the
view at their own size, and the pointer's points over the room are the view's: a gesture is the same
command at any view. Nothing of it is the lab's: it is not saved.

**Drawing.** What is in a vessel, and a balloon, is the optical pass of §12.3. The draw list is
flat and in two parts, one under that pass and one over it: the room and its grid under; glass as
lines, a liquid's surface as a line (a clear liquid is otherwise invisible until Stage 11's
refraction), a flame by its valve, labels, the readout and panels over.

**Full design, not yet built:** a balloon's tension against its stretch; a vacuum pump; siphons;
glass that implodes under a vacuum; a stopper pushed into a neck that holds more than its friction
(wired, or clamped).

**Demo subset:** the benches of `data/benches/` (`demo.json` for the scripted session, `lab.json`
for play: everything in the cabinet), the commands and the screen above.
**Status:** Stage 7 implements the bench, the commands, reports, the digest and sessions; Stage 8
places, the tray, bursting and save/load; Stage 9 the screen and the Godot host; Stage 13 the grid
of squares and footprints, the selection and `move`; Stage 27 pouring as a control, supports and
adjacency; Stage 28 sealing: the stopper, the screw cap, glass bursting; Stage 42 the spectral
viewer and its probe, and the view of the room.

### 13.2 The tutorial

A tutorial (`lab/tutorial.hpp`; data in `data/tutorials/`, `chem-tutorial/1`) is a play of the lab
in steps. It reads the lab and never commands it: everything is still done by the player's own
gestures, and a run with a tutorial is the same lab as one without.

- **A step** has a part (the demo's stage), a title, what to do, why (the chemistry), its checks,
  and the gestures it asks for, named as the screen's `locate` names things.
- **A check** is a condition on the lab's view with a text: an item's place, what it is on or
  under, what drains into what, handed in, stirred, burst; its valve, temperature, liquid volume;
  a species' mass, or its share of the solids and liquids; what alone it holds; the screen's speed;
  the world's totals unchanged.
  - Any of §13.3's quantities, compared: `{"quantity": {"what", "measure"}, "compare", "value"
    | "values"}`. Purity, a species' share (%), is one.
  - The signals: a part (`part`: its kind, what a monitor watches and how, whether an alarm rang),
    a wire (`wire`: from and to, by id or kind), a rig (`rig`: from, item, control, its
    settings).
  - The selection, and the part editor while it is open (`selected`, `editor`).
  - The goals (§13.5): an item's `slot`; a goal met (`goal`: its id); every game goal met
    (`goals_met`).
  - The notebook (Stage 54): a quantity of an item being logged (`logging`), or recorded at least
    once (`recorded`; Stage 55: at least `recorded_count` times); a number written under a label
    (`noted`, and `noted_value`: that number; Stage 55; `noted_count`: at least so many, Stage 56).
  - The planner (Stage 60): `calculated` "plan", while it shows a route worked out.
  - Predictions (Stage 55): at least so many of the report's predictions made (`predicted`).
  - The calculator (Stage 58): it shows a result of that kind (`calculated`: mass, moles, solution, dilution,
    reaction).

  Conditions combine with `all`, `any` and `not`. They are the shared module's
  (`lab/conditions.hpp`), as signals read them. A check is marked
  `wait` when the lab is waited on for it rather than a gesture; every check of a step that asks
  for no gesture is waited on. One that names an item the bench
  does not have, or a species the tables do not, is refused when the tutorial is opened.
- **Strict or free** (Stage 41; asked for by the user, 2026-11-24). A switch on the card,
  "strict", on as the screen opens, is the player's at any time, like the clock: strict, the
  tutorial holds the player to its steps, as the next two points say; free, it only guides. Free,
  the card, its checks and the pulsing outline stay, and steps pass and runs fail exactly as when
  strict (the state decides), but every gesture is taken and the clock is the player's: it runs
  whether a step asks for a gesture or waits on the lab, still a second at a time so a step passes
  in the second it holds. Switched back to strict mid-run, the next gesture is held to the step
  again at once; a lab that went off the steps meanwhile may leave a step its own gestures cannot
  pass, and reset starts it again. The mode is the screen's: it stays through a reset and another
  experiment (§13.7), and is not in the lab's save or digest (the tutorial is not).
- **One step at a time** (strict). While a tutorial runs, the screen takes only the current step's
  gestures: a drag of the item it names, let go where it goes (onto the item it names, into a
  free square for a square, into the outbox or the cabinet); a click on the button, valve or
  slider it names. Anything else is refused, with what the step asks for, and changes nothing.
  While the step waits on the lab, no gesture is taken. The clock's buttons and reset are always
  the player's. Once the run is complete or has failed, the screen is the player's again.
- **The clock waits for the player** (strict). While the step asks for a gesture, the lab's time does not
  pass; it runs only while every open check is waited on. The screen then advances the lab a
  second at a time and stops in the second the wait ends, at any speed: a player is never too
  slow for the lab, and a 600x clock cannot boil a flask dry while the player reaches for the
  valve. (Stage 404) Where every check a step waits on is a quantity compared with a value (a
  species' mass, a temperature, a quantity above or below; all of such), the lab watches them
  itself each step and stops at the step they are met in, each step cut to land on it by the
  rate of the step before (as `wait_until` does, Stage 117): the wait ends where what it waits
  for is met, not up to a second past it, and where it ends is a smooth function of the lab (a
  last bit no longer moves a dish heated at 30 C a second by a second's heat). What the last
  watched step read is the lab's, saved and journaled, so a run in pieces or from a save steps
  as the run straight through.
- **Passing.** After every frame and every gesture, the current step is passed when all its checks
  hold, and so on while the next ones hold too: a step done early is passed when it is reached.
  The state decides, not the order the gestures came in.
- **Failing.** A tutorial lists its failures, each a condition with what went wrong; the first that
  holds ends the run, as does an invariant stopping the lab. A failed run stays failed until the
  screen's reset, which starts the lab and the tutorial again.
- **Completing.** Once every step is passed, its goal is checked: if every goal check holds the
  tutorial is complete, and it reports what was made, measured from the state (a species' grams,
  purity, share of the gas, crystals; or, Stage 41, any quantity of §13.3 as it was when the run
  began, its least and its most while it ran, read each time the tutorial follows the lab, and
  now); if one does not,
  the run has failed, and the card says which.
- **The report** (Stage 54): `report`, a list of results the student works out and types in at the
  end: each its label, unit, its **truth** as an expression over the lab's quantities (numbers,
  + − × ÷, parentheses, unary minus, and `item.what` or `item.what.measure`, §13.3's), worked out
  when the student checks it; its `tolerance`, absolute or `relative`; the textbook's `ideal`, if it
  has one, and `why` they differ. An expression that names what the bench does not have is refused
  when the tutorial is opened. The report is the screen's, not the lab's: typed numbers are not saved.
  An item marked `predict` (Stage 55) is also asked for before the run, as a prediction.
- **On the screen** the card stands above the readout: the part, the step's number and a progress
  bar, the title, what to do and why, and each check with a box, ticked when it holds, with the
  value it waits on ("now 1.509 g"). A pulsing outline points at the last of the step's gestures
  that is on the screen now (for a drag, both ends and an arrow), while a check that is not waited
  on is still open; with the item in hand, only where it goes.

**Demo subset:** `data/tutorials/demo.json` over `data/benches/lab.json`: the demo in 36 steps; Stage 13 teaches the signals at the boil-down: a monitor sensing the flask (Stage 26), on its water, rigged to close the burner's valve and wired to an alarm.
Its failures: the balloon burst; acid poured before the malachite has broken down (in liquid it
never gets hot enough); the crystals overheated to a lower hydrate or the anhydrous salt; the
balloon handed in without the CO₂, the beaker with more than water, the flask with its liquor or
without its crystals; anything else handed in. Its goal is the bench's three game goals met
(§13.5, which carry §17's "done when"), and the totals unchanged; it hands each item in onto its
goal's slot. The Godot host opens
it by default (`tutorial_path`).
**Status:** Stage 12. `tutorial: followed with its own gestures, step by step, it completes the
demo` plays every step's gestures through the screen and waits for the lab. `tutorial: played as a
person plays it, slowly, at the speed it asks for, it completes` plays them as a person does: a
second and a half before each gesture, the pointer moved across the screen frame by frame, a
slider taken at its knob, a drop into the outbox over what was handed in before, the clock at
600x.

### 13.3 Signals

Signals let the player act on the lab while its clock runs fast. They are **parts** on the bench
that watch the lab and act on it (`lab/signals.hpp`):

- **A timer** counts down.
- **A monitor** compares a quantity.
- **A controller** holds a quantity at a target, by a level it sets on a control (Stage 26).
- **An alarm** stops the clock and shows the player what set it off.

Parts are **wired** to each other and **rigged** to the lab's controls. Parts belong to the lab:
they are saved, loaded and digested with it. A bench with no part digests as it did before them,
so the sessions' records are unchanged.

- **Parts** come from the cabinet, unlimited (Stage 241: a drawer of their own until then), and go back to it.
  - Commands: `part {kind, at}` (ids `timer1`, `monitor1`, … never used again); `scrap`, or
    `stow` (the cabinet's parts).
  - Each stands on one square of the bench. Parts hold no matter and are not cells of the world.
  - They are placed, and moved with a selection, like equipment.
- **Synchronous evaluation**, at the end of every step:
  - Every part reads its inputs' signals as they were at the end of the step before, and all are
    updated together.
  - So any wiring is well defined and deterministic: loops, and a part wired into itself,
    included.
  - Every link, a wire or a rig, takes one step (1/60 s), so a chain of N parts answers in N steps.
  - The order the parts were made in changes nothing.
- **Gating.**
  - A part with no inputs is enabled.
  - With inputs, a part is enabled while any of them is on: inputs in parallel are OR.
  - A part signals while its own condition holds and it is enabled. A chain of parts is therefore
    AND.
- **Sensing** (Stage 26). A monitor and a controller **sense** one item: `sense {part, item}` and
  `unsense {part}`. What it reads is a quantity of that item (`set`'s `what` and `measure`); sensing
  another item forgets the quantity, and the part is unset until it is set again. A `set` that names
  an `item` senses it too, so every session written before sensing reads as it did.
  - **The quantities**, in three kinds:
    - **a material** the item holds (a species, not its wall): its mass (`g`), amount (`mol`),
      volume (`ml`, Stage 28: a solid's or a liquid's own, a solute's apparent, a gas's share of the
      gas), purity (`purity`), and for a solid its particle count (`count`) and size (`size`);
    - **the vessel**: its temperature (`celsius`), its pressure (`kpa`, Stage 28: an open one's is
      the room's), its liquid's pH (`ph`, Stage 43: while it holds one; a goal's term can read
      it too), the mass of all it holds (`mass_g`), its liquid (`liquid_ml`), its solids
      (`solid_ml`), its solids and liquids (`condensed_ml`), its gas (`gas_ml`); how high its
      bubbles reach over its floor (`bubbles_cm`, Stage 45: its liquid's depth where they reach the
      surface, 0 with none; while it holds a liquid);
    - **other**: a balloon's fill (`fill`), a burner's valve (`valve`).
- **A monitor** (`set {part, item, what, measure, compare, value | values}`):
  - Its own condition is a comparison (§13.2's quantities and comparisons, purity included) of the
    quantity it senses, read every step.
  - "Reaches" holds when the value lies between its last two readings, ends included.
  - A monitor not yet set signals nothing.
- **A timer** (`set {part, seconds}`):
  - Its preset is shown as hh:mm:ss.mmm and kept in steps; setting it resets it.
  - It counts down one step per step while the lab runs.
  - At zero its own condition holds, and stays held until the timer is reset.
  - Its **reset** control sets it back to its preset. Reset can be done by hand (`reset {timer}`)
    or by a rig, once per event.
- **A controller** (`set {part, item, what, measure, target, speed}`; Stage 26):
  - It senses a quantity, as a monitor does, and holds it at its **target**. The player chooses
    only the target and a **speed**: `gentle`, `normal` or `fast`.
  - Its output is a **level**, 0 to 1, computed every step. While its inputs do not let it, or
    while it is not set or not tuned, its level is 0. It signals (to wires) while its level is above
    0.
  - **Tuned by trying the process.** When it is set, and whenever a rig from it is made or taken
    off, it tries what it controls on a copy of the lab: the copy runs with every control rigged
    from it full on, and again full off, from the lab as it stands, until the difference between the
    two readings reaches half again the distance to the target, or levels off (a third of the
    trial moved it by under a hundredth), or an hour of the lab's time passes; it is read each second. That difference is fitted with a first-order process with a delay (its gain `K`, its
    time constant `tau`, its delay `theta`; a process that does not level off within the trial, as
    an integrator, its slope `K / tau`). The gains are Skogestad's SIMC rules for a PI controller
    (Skogestad 2003): the closed loop's time `tau_c` is the process's own time `T` (gentle), a
    quarter of it (normal) or a twentieth (fast), never under `theta` (SIMC's tight choice, which a
    process with no delay would make endless); `T` is `tau`, or the trial's length for an
    integrator; `Kc = tau / (K (tau_c + theta))`, `Ti = min(tau, 4 (tau_c + theta))`, or for an
    integrator `Kc = 1 / (k' (tau_c + theta))`, `Ti = 4 (tau_c + theta)`; the delay is at least two
    steps (a step to read, a step to act). Its direction is the sign of `K`.
  - **The law.** Each step, the error is the target less the reading; the level is
    `Kc (e + I / Ti)`, kept within 0 and 1; the integral `I` grows by the error times the step only
    while the level is not held at a limit it would pass (no wind-up). It starts at 0 when the
    controller is set or tuned.
  - **The trial runs beside the lab** (Stage 39): its copies are made from the lab as it stands when
    the trial starts, and run two seconds of their time (`TRIAL_PER_STEP`) at each of the lab's
    steps, so no step costs more than two of its seconds on two copies (2.3 ms on the measuring
    machine, where the whole trial in one step was 50 ms, and an hour's could be seconds). Until it
    ends, a controller set or rigged is not tuned (its level 0, its state shown as "trying"); one
    tuned before and tuned again keeps its gains until the trial's, then takes them with its level
    carried over. A trial running is part of the lab's state: saved and loaded with its copies, in
    the digest, the same however the steps are grouped (D1). A controller unset, sensing another
    item, scrapped or put in the trash drops its trial.
  - A trial that finds nothing moves (no rig, or a control that changes nothing it senses) leaves it
    untuned, with the reason in a notice; it writes a notice when it is tuned, with its gains. Its
    rigs to a cap are tried as its valves are (Stage 28).
  - **Tuned again as what it controls changes** (Stage 28; asked for by the user, 2026-11-22). Tuned,
    it keeps what its item held at the trial: its contents' mass, its heat capacity, and which
    materials are there (a milligram or more). At each reading of the detectors (§13.4), where
    either has changed by a tenth, or a material has come or gone, and no pour into or out of the
    item is running, it is tuned again on copies of the lab as it stands now. Its level is carried
    over: its integral is set to give it, with the new gains, so the loop goes on with no bump. The
    trial's copies do not tune their own controllers again.
  - **Held at a limit** short of its target for a minute (full on and still below, or off and still
    above), it writes a warning, once, until it leaves the limit: "controller1 cannot hold flask:
    temperature (C) at 150: what it controls is full on, and it reads 100.4".
- **An alarm** has inputs and no output.
  - It rings in the step its input turns on, and rings until it is answered (`ack`, or the screen
    playing on).
  - An alarm with no input never rings.
  - `advance` may stop at the end of a step in which an alarm started ringing. A session's `wait`
    does not stop there; `wait_until {rings}` waits for one.
- **Wires**: `wire {from, to}` and `unwire`. A wire from an alarm is refused, and so is a
  duplicate.
- **Rigs**: `rig {from, item, control, on, off}` or `rig {from, item, control, change}`, and
  `unrig`.
  - A rig is an input to a control:
    - a vessel's `stir`: true to stir, false to stop;
    - a burner's `valve`: 0 to 1;
    - a timer's `reset`: true.
  - It gives settings either for its source turning **on** and turning **off**, or for any
    **change**, never both. A setting left out, or null, leaves the control as it is.
  - **A controller's rig follows its level** (`rig {from, item, control}`, no settings): a valve is
    set to the level; stirring, an on-or-off control, is switched by **PWM**: in each period (a
    tenth of the controller's `tau`, from 10 s to 10 min, in whole steps) it is on for the level's
    share of the period, as the level stood at the period's start, then off. It acts in a step only
    when the control differs from what it follows, and writes no notice for it. A timer's reset
    cannot follow a level, and is refused.
  - **Events set state, and the last event wins.**
    - When a rig's source changes, as it was at the end of the step before, and the rig has a
      setting for that change, the setting is applied at the end of the step.
    - It is applied through the same paths as the player's own commands; there is no new physics
      path.
    - The control keeps that state until the next event from any input.
  - **Any number of rigs per control.** When several act in one step, they act in the order they
    were made, so the newest wins.
  - **The player is another input.** A `stir`, `valve` or `reset` command sets the control in the
    same way, and every rig stays attached.
  - The lab keeps each control's last setting, who made it (a part, or the player) and when.
- **Invariants:** G1 to G4 (§18).
- **On the screen:**
  - **Making and placing.**
    - The parts are boxes in the cabinet, after its supplies (Stage 241: a drawer beside the outbox until then). A
      part dragged out of its box is made on the square where it is let go, and its settings open.
    - A part shows its name, its state (a timer's time left, a monitor's comparison), a lamp lit
      while it signals, and its port on its right. A monitor and a controller have a second port,
      at their foot: their **sensing port**.
    - A drag from a sensing port onto a vessel, a balloon or a burner senses it: a **sensing line**,
      dashed, unlike a wire or a rig, from the part's foot to the item, lit while the part reads it.
      Its settings open.
    - A drag from a port is a wire:
      - onto a monitor or an alarm: a wire into it;
      - onto a timer: a choice, a wire into its input or a rig onto its reset;
      - onto a vessel or a burner: a rig, whose settings open.
    - Wires and rigs are drawn as lines, lit while their source signals.
    - Dropped on equipment or in the outbox, a part is refused, with the reason.
  - **The editor** (a panel like the pour panel):
    - a monitor's and a controller's open only on a part that senses an item (one that does not
      says so, and how: "drag from its sensing port onto what it should watch"). Guided, each step a
      short closed list of what the item has now, the next shown once the last is chosen:
      1. the kind: a material, the vessel, other (a kind with nothing in it is not offered);
      2. for a material, which of those the item holds now;
      3. the measure (for a material: mass, amount, volume, purity, and for a solid particles and
         size);
      4. a monitor's comparison and values typed or nudged at three scales; a controller's target,
         typed or nudged, and its speed;
    - a timer's: its preset, typed or nudged by a minute, ten seconds or a second;
    - a notice part's: its level, its item, the text a notice must contain (typed), and its seconds
      (typed); a writer's: its level, its item, its words, and when it writes: as its input turns
      on, off, or on either change (Stage 28);
    - a rig's: its form, and each setting, a choice or a valve's per cent.

    Enter sets it, escape cancels, and the clock waits while it is open.
  - **The readout** for a part: its state, its inputs, its wires and rigs, each with a button that
    takes it off, and "edit" and "reset". For equipment, each control's last setting, and who made
    it.
  - **A ring** pauses the clock. It outlines, pulsing:
    - the alarm;
    - the parts upstream that set it off, and the items their monitors watch;
    - the wires between them.

    It selects the watched item, and names the chain in the message: "alarm1 rang: monitor1,
    flask: H2O(l) (g) below 10.000 g (now 9.996 g)". Playing on answers it.
- **A strict tutorial** (§13.2) restricts every gesture of the signals to its step's own:
  - the drags out of the parts' boxes and from ports;
  - every button of the editor, its cancel and Escape included, so a part is never left half set;
  - the keys: text is taken only while it is still the start of what the step asks to type.

  When "set" is the step's last gesture, the command is first tried on a copy of the lab, and
  refused unless the step's checks would then hold, with what the step still asks for. A wrong
  setting cannot be set. In the editor the pointer outlines the first of the step's gestures that
  is not yet done: a choice until it is chosen, a value box until it holds the text the step
  types, and "set" only then.

- **Circuits.** A selection's signal parts on the bench, circuits included, collapse into one
  compact part: `circuit {parts}`, ids `circuit1`, …
  - **Where it goes.** The new circuit stands on the free square nearest the parts' top-left:
    rows by distance, then columns, the left first. It is usually the first part's own square,
    freed.
  - **Inside it.** The parts keep their layout on the circuit's own grid: their extent, at least
    6 × 4. They stand on no square of the bench.
  - **Signals.** A circuit signals nothing itself and takes no wire or rig. What is in it signals,
    and is wired and rigged, exactly as it would out of it. Wires and rigs that cross its edge are
    kept.
  - **The digest.** Where parts are kept is not the world: a lab with a circuit has the digest of
    the same parts loose, step for step.
  - **Working inside.**
    - `part {kind, at, in}` makes a part inside a circuit.
    - `place` moves a part within its circuit's grid.
    - `move` takes a circuit as one square, with all it holds; a part in a circuit moves with it.
    - `scrap` takes a circuit away with all it holds, at every depth, with their wires and rigs.
  - **Giving back.** `uncircuit {circuit}` puts its parts back on the bench, as they lie in it:
    - from its square, or the nearest place where all of them fit, in the same order;
    - refused, with the reason, where nowhere has room;
    - a circuit inside another is given back once the outer one is;
    - what was in it at depth stays in the circuits it was in.
  - **Nesting.** Circuits hold circuits, to any depth.
  - **On the screen:**
    - While the selection holds signal parts on the bench, Storage's top offers "create circuit" (Stage 241: the
      drawer until then).
    - On the bench a circuit is a square that names it and how many parts it holds. Its lamp is lit
      while something in it signals out of it, and it is outlined when an alarm in it rings.
    - Wires and rigs to what is inside a closed circuit are drawn from its square.
    - The readout offers "open" and "give back". Open, the circuit's inside is a panel, over the
      outbox where it fits so the bench stays in sight. In it, its parts are moved, made out of the
      cabinet's parts, set, wired and rigged, also out to the bench; "up" opens the circuit around it, and
      "close" closes it. A part dragged out of the panel stays in it, with the reason.

**Demo subset:** all of the above; signed off by the user on 2026-11-17 (circuits: Stage 14, signed off the same day; the notice part and the writer: Stage 16, §13.4). Sensing drawn and guided, and controllers: Stage 26 (asked for by the user, 2026-11-21: "placing monitors should be a good, guided and non overwhelming experience"; a controller's tuning is its target and a speed alone).
**Full design, not yet built:**
- a material's volume and a vessel's pressure as quantities;
- a controller tuned again as what it controls changes (it is tuned when it is set or rigged).

**Status:** Stage 13; circuits Stage 14; sensing and controllers Stage 26.

### 13.4 Notices

The lab says what happened, as **notices**: the step, a level, the item it is about, and what it
says. The player may silence any level.

- **Levels:** detail, event, warning, danger.
- **What the lab notices.** The detectors read every quarter of a lab-second, and write a notice
  where the state changed since their last reading:
  - **A reaction with a rate law starting or stopping in an item:** when it moves more than a
    ten-millionth of a mole a reading, or none.
    - Its start's level and text are the reaction's own, from `data/reactions.json` (`notice`):
      an event for the malachite breaking down, a warning for the crystals losing their water.
    - Its stop is a detail.
    - Reactions of the equilibrium law (evaporation) are not noticed.
  - **A solid, liquid or dissolved species appearing in an item** (at least a milligram), or used
    up there (under a tenth of one): an event. Not when a hand moved it: an item poured or tipped
    from or into since the last reading writes no such notice.
  - **Boiling:** an item with liquid water at 99.5 °C or more boils, an event. It stops boiling
    below 99 °C, an event, or it boils dry, a warning. **Sealed** (Stage 28), at whatever
    temperature its pressure lets it: while its water goes to steam (more than 10 µg a reading)
    under a gas that is steam (97 % or more), "flask boils, sealed, at 86 C and 61 kPa"; it stops as
    its water stops going (it condenses as it cools) or its gas is less than 95 % steam.
  - **A balloon 80 % full or more:** a warning, once until it is below 70 % again.
  - **A sealed vessel at 80 % of what gives way** (Stage 28), over the room's pressure: a warning,
    once until it is below 70 % again: "flask is at 132 kPa: its stopper pops past 138 kPa".
  - **A pour** (Stage 28): its running, a detail ("acid pours into flask"); its stopping, a detail;
    its vessel run dry while it pours, an event ("acid is empty: nothing more pours into flask").
  - **A spill into the tray:** a warning; what condenses or boils in the tray is no spill (its gas
    is counted too).
- **What happens at once:**
  - a balloon bursting, a danger;
  - a stopper popping, a warning; a vessel's glass bursting, a danger (Stage 28);
  - a controller tuned again, a detail, and its tuning, an event; one that cannot hold its target, a
    warning (Stage 28);
  - an invariant failing, a danger;
  - a timer reaching zero, a detail;
  - a rig setting a control, a detail;
  - an alarm ringing, an event;
  - a writer's notice, at its level.
- **History, not state.** The notices, and what the detectors last saw, are saved and loaded:
  a loaded lab writes the same notices as one that was not saved. They are not in the digest. What
  is there when the bench opens is not news. The lab keeps the last 2000.
- **The notice part** (§13.3, out of the cabinet's parts) signals when the lab writes a notice at or above
  its level, about its item if it names one, its words **containing** its text if it has one
  (Stage 28; whatever their case; at most 40 bytes): `set {part, level, item, contains, seconds}`.
  It signals for its **seconds** after a notice it hears (one step unless set; at most an hour), from
  the step it hears it; another restarts them. Wired to an alarm, it stops the clock on, say,
  every warning; with "burst" and 30 s, a controller's rig can shut a valve for half a minute after
  anything bursts.
- **The writer** (§13.3, out of the cabinet's parts) writes a notice of its own when its input turns on, or
  off, or on either change, as it is set (Stage 28; on by default): `set {part, level, says, item,
  writes}`, `writes` one of `on`, `off`, `change`.
  - Its words are the player's, at most 80 bytes; with none, "writer1 was signalled".
  - It is about its item, or about itself when it names none, so a notice part can hear one writer
    alone.
  - Like an alarm, it takes inputs and sends no signal; with no input it never writes. It writes once
    for each change it is set for: on its input turning on, a writer of `on` writes again only when
    the input has turned off and on.
  - Its notice is written at the end of the step its input changed, and heard by notice parts in
    the step after: one more link.
  - So the notices are a bus: writers post to it, notice parts hear from it, and the lab posts
    its own notices beside theirs.
- **On the screen:**
  - The newest notice of the levels heard stands beside the clock.
  - "Notices" opens a panel over the readout: a switch for each level, and every notice heard,
    newest first, with its time and level.
  - A silenced level is still kept, and is shown again when its switch is turned back on. Details
    start silenced.
  - The notices are the player's under a tutorial too, like the clock.

**Demo subset:** all of the above; signed off by the user on 2026-11-18 (Stage 16).

### 13.5 Goals

The outbox is **Storage** (Stage 61): **as many slots as it needs** (at least six; always one free after the last
that holds anything or has a goal), six on the screen at a time, scrolled a slot at a time by the wheel over it or
its bar, those its search leaves. A slot may hold a **goal**: what should be handed in there. A goal
does not judge the player: it says what is wanted, and whether what is there meets it now.

- **A goal** has an id, a name, its slot, and its **terms**: each a quantity of whatever is handed
  in there (§13.3's quantities without an item: `{"quantity": {"what", "measure"}, "compare",
  "value" | "values"}`), compared. It is **met** while a slot holds an item and every term holds
  of it, measured live: what is handed in still changes (it cools, it reacts).
- **The game's goals** come with the bench (`"goals"`, the same form, each with its `id`). They
  are locked: the player cannot change or remove them. A tutorial's goal can name them.
- **The player's goals** are made, changed and taken off with `goal {slot, name, terms}` and
  `ungoal {slot}`, on any slot without a game goal (ids `goal1`, … never used again).
- **Handing in** is to a slot (§13 `submit`): one item to a slot. A drop onto a slot on the screen
  hands it in there. A submit with no slot keeps the scripts as they were: the first free slot
  without a goal.
- **Notices** (§13.4): a goal becoming met is an event, about the goal's id ("goal met: the
  balloon holds carbon dioxide"); one no longer met, a warning. A notice part can hear one goal by
  its id.
- **Monitors** read a goal as a quantity: `{"item": <goal id>, "what": "met"}`, 1 while it is met
  and 0 while it is not (a command; on the screen a notice part hears a goal by its id).
- **Conditions** (§13.2) read them: `{"goal": <id>}` holds while that goal is met;
  `{"goals_met": true}` while every game goal is.
- **History, not state.** Goals and which slot holds what are saved and loaded, and are not in
  the digest; the sessions' records are unchanged.
- **On the screen** each slot shows its goal: the name, each term with its value now, and what was
  handed in there. Its state is seen at a glance: met, a green band and border and "met"; an item
  there that falls short, amber and "not met"; nothing there yet, "open". A slot without a game goal has "+ goal" (or
  "edit"), which opens the goal editor: a name, typed, and up to three terms, each a quantity
  (any species, or the temperature, the liquid, the gas), a comparison and a value.

**Demo subset:** the interactive bench's three game goals, in slots 1 to 3:
- `co2`, "carbon dioxide in the balloon": CO₂ at least 0.5 g;
- `water`, "pure water in the beaker": water at least 20 g, and at least 99.99 % of the solids
  and liquids;
- `crystals`, "copper sulfate crystals, 99.9 % pure": CuSO₄·5H₂O at least 5 g, and at least
  99.9 % of the solids and liquids.

The tutorial's goal is those three met, and the world's totals unchanged; its hand-in failures stay,
since what is handed in cannot be taken back. Signed off by the user on 2026-11-18 (Stage 17).

### 13.6 The debug panel

What the lab is doing, and why, for the item selected: the state's truth, the last step's flows,
and each reaction's account of itself (`Lab::debug`).

- **The last step's flows** (`Simulation::flows`, the core): what the step's two primitives moved,
  summed by process: reactions, heat, drains, settling (gas in and out, boiling and condensing),
  overflow.
  - For each edge and process: the energy and the mass moved from one end to the other.
  - For each cell and reaction (those with a rate law, then those of the equilibrium law): the
    extent applied.
  - They are kept whether the step was checked or not, are not state, and equal the ledger's sums
    (with T1's signs: heat from the hotter cell to the colder).
- **For the item** (`Lab::debug(item)`):
  - its temperature and heat capacity (sealed, at constant volume);
  - its pressure, open or sealed, and what it gives way at; its pour, as a pour: held (its tilt) or
    upside down (its cap's opening and the head of liquid over it), and its rate; a pour's flow is
    named a pour, not a drain (Stage 28);
  - **what it holds:** each species' amount and mass; its mole fraction in its own mixture (of the
    gas, of the solution); a solute's molality; its activity;
  - **its flows** in the last step, each with what is at the edge's other end and the process: heat
    (W) and matter (g/s), positive into the item;
  - **each reaction** that names a species it holds: the equation, why it happens (the reaction's
    `explain` in `data/reactions.json`), its rate in the last step (mol/s), its affinity now
    (kJ/mol), and **what limits it**.
- **What limits a reaction**, worked out from its kinetics and the state, the first that applies:
  - no temperature to weigh it at;
  - **at equilibrium** (its affinity under a thousandth of RT);
  - a species it would consume is used up: "no CuO(s) left" (running backwards: "would run
    backwards, but there is no CuO(s)");
  - no rate law: it does not run on its own;
  - the equilibrium law: held at its equilibrium every step;
  - **running backwards**, with its rate;
  - the first-order law: **too cold** while its time constant 1/(k |f|) is over a minute, with the
    temperature from which it is fast ("too cold: 3e-9 mol/s at 120 °C, fast from about 357 °C");
    otherwise its half-life;
  - the surface law, using up a solid: its surface (the area of its particles), the activity of
    its driver, and its stirring;
  - the surface law, growing a solid: the supersaturation S = e^(A/RT), and new particles a second
    while none has started; undersaturated, the solid dissolves.
- **On the screen:** "debug" by the clock opens the panel over the readout, for the item selected.
  - "step" advances the lab exactly one step (1/60 s), the clock paused; under a tutorial, only
    while the tutorial lets the clock run.
  - "export" hands the host the lab's save and the screen's work (`chem-resume/1`, Stage 196, §13.9;
    `cg_ui_take_export`); the Godot host writes it to `user://saves/`. Opened, it continues with the same digests
    (D2) and the same screen (D7).

- **For a signal part** (Stage 28; asked for by the user, 2026-11-22), what it is doing: a timer's
  time left; a monitor's quantity, comparison and reading; a notice part's filter and hold, and
  whether it is on; a writer's level, words and when it writes; a controller's quantity, target and
  speed, the process its trial found, its gains and PWM period, its reading, error, integral, level
  and PWM, what it was tuned on, and how long it has been held at a limit.

**Demo subset:** all of the above. Signed off by the user on 2026-11-18 (Stage 18); vessels' pressure
and pours, and signal parts, Stage 28.

### 13.7 Experiments

*(Stage 41; asked for by the user, 2026-11-24: "more experiments, similar to the current tutorial
... explore all of the features which would be required for step by step chemical principles
lessons".)* An experiment is a bench and a tutorial over it (or none), in steps like the demo's,
each about one property of matter; not yet a lesson in a principle, but the ground lessons will
stand on.

- **The catalogue** (`data/experiments.json`, `chem-experiments/1`): each experiment's id, title,
  a summary, its bench and its tutorial (`null` for none), as paths from the catalogue's folder; or a scene of
  the optics alone (Stage 47: `"scene": "prism"`, the prism and the grating), which the screen shows in place
  of the lab, the list over it, the wheel turning the prism (the list's rows while it is open). A
  host reads it and hands the screen its text with a reader of the paths (`Ui::experiments`,
  `cg_ui_experiments`); every experiment is opened then, and a catalogue with one that cannot be
  is refused whole.
- **On the screen.** The top bar's "experiments", over the cabinet, opens the list over the bench:
  each experiment's title and summary, the one shown marked. One clicked opens its bench and its
  tutorial in place of what is open; reset then starts that one again. The list is the player's
  under a tutorial too, strict or free, like the clock; with something in hand, a press is where it
  goes, not the list's. The one shown is the entry whose bench and tutorial are what is open.
- **Scrolling and search** *(Stage 78; asked for by the user, 2026-11-27: "The amount of experiments is
  getting quite difficult to navigate. Please make it a scrollable list with search bar functionality.")*
  The list is one column of rows (each its title, its summary, done or next; over the rows, how many with
  steps are done and the next by name, wherever the list is scrolled), ten in sight, scrolled a whole row at
  a time as Supplies' cabinet is: by the wheel or a trackpad's two fingers anywhere while it is open (not the
  room's view), or by its bar held and dragged. A row out of sight is not drawn and takes no press, so
  nothing spills past the panel. It opens with the entry shown in sight. A search field heads it and takes the
  keys while the list is open: each word typed must match one of an entry's words (its id's, title's and
  summary's, and its `keywords` if the catalogue gives any: `lab/search.hpp`, Supplies' and Storage's
  matching; Stage 225: its start, a part of it, or a slip or two of spelling from it, §13.1). (Stage 225) The
  rows left are the nearest first (`search::rank`: each word's nearest keyword, summed: the keyword itself 0, one it
  starts 1, one it lies within 2, a slip 3, two slips 4), the catalogue's order among equals: "cell" lists the
  galvanic cell and the battery before Torricelli's barometer, the rows filtered at each key and the list back at its top; with none left it says *no
  experiments match*. Enter opens the first row left; Escape clears the query, or with none closes the list;
  closed, the query is let go. On the screen (`Ui::locate`): `experiments:search`, `experiments:scroll` (where
  the wheel turns it), `experiments:bar` and `experiments:bar@<0..1>`; `experiment:<id>` only for a row left
  and in sight. A play or a pupil that names a row out of sight scrolls to it first as a hand does, the wheel
  turned over the list until it is in sight (`lab::scroll_to`), so a play written for the short list still
  reaches every row (`data/plays/experiments.json`: the list at a person's pace).
- **The experiments** (each played through the screen to its end, strict, strict at a person's
  pace, and free: `native/tests/game/test_experiments.cpp`):
  - `vacuum`, *boiling under a vacuum* (§6): steam drives a flask's air out; stoppered at once and
    cooled, the steam condenses and the flask falls below 10 kPa (a monitor on its pressure); a
    gentle flame boils it at 50 °C; the full flame pops the stopper at 138 kPa. Fails: the stopper
    in with air still in the flask.
  - `solution_heat`, *hot and cold dissolving* (§4.2): the same 0.050 mol of copper sulfate in two
    beakers of 50 g of water, two monitors on their temperatures; the white anhydrous salt warms
    its water by 10.6 K, the blue pentahydrate cools its own by 1.7 K (adiabatic, 11.4 and 2.2 K:
    `chem_tool study solution_heat`, within 0.1 K of the closed form). The heats come from the
    tables alone: −64.6 and +14.6 kJ/mol at 25 °C.
  - `rate`, *what speeds a reaction* (§7): CuO in 1 M acid in three beakers, still, stirred, and
    held near 60 °C by a thermostat the player makes (a monitor below 60 °C rigged to open the
    burner's valve to 30 % and close it above); the warm oxide is gone while the others have lost
    under a tenth, the stirred no more than the still (the surface sets the pace).
  - `dilution`, *diluting an acid* (§9, Stage 43): 1 M sulfuric acid diluted tenfold three times;
    the pH climbs from 1.07 to 1.85 to 2.73, a little less than a unit each time (the ions' activity
    coefficients rise as it thins); a monitor on the pH.
  - `neutralisation`, *an acid meets a base* (§9, Stage 43): 1 M sodium hydroxide poured into 25 mL
    of 1 M sulfuric acid, 40, 8 and 5 mL; the solution warms by about 7 K, and the pH stays below 3
    with 4 % of the acid left, then leaps to 12 (`chem_tool study neutralisation`: the titration
    curve, every mixture within 0.02 K of the closed form).
  - `precipitate`, *a precipitate* (§9, Stage 44): 1 M sodium hydroxide into 0.01 mol of copper
    sulfate, 10 then 15 mL; the pale blue hydroxide comes out, 0.976 g, and the liquid is left clear
    with base to spare; a burner boils it down and the powder turns black, 0.795 g of copper oxide;
    cooled, 20 mL of 1 M acid dissolves it blue again (`chem_tool study precipitation`).
  - `boiling`, *bubbles of a boil* (§11, Stage 45): a burner at full flame under a beaker of 200 g of
    water; bubbles start at its floor at once and vanish a fraction of a millimetre up in the cold
    water; a monitor on how high they reach signals above 5 cm as the water nears the boil, and at
    the boil they reach the surface.
  - `fizz`, *a gas from a solid* (§9, Stage 44): 2 g of malachite tipped into 50 mL of 1 M acid
    under a balloon dissolves in about two minutes; 0.009 mol of carbon dioxide leaves it, 0.12 g
    of it into the balloon with 220 mL of gas, the rest in the flask's own air; the acid turns blue.
  - `layers`, *two liquids, layered* (§6, Stage 47): green nickel sulfate over denser blue copper
    sulfate in a beaker, no tutorial: the clock at 600x blurs their boundary as each diffuses into the
    other (about a centimetre in ten hours), a stirrer mixes them, a burner under it heats the lower.
  - `sides`, *two liquids, side by side* (§6, Stage 112): a beaker set out split, blue copper sulfate on its left
    and water on its right, no tutorial: the blue runs under the water as a gravity current within a second, the
    water over it, and the two then diffuse; beside it the same layered from the start.
  - `divider`, *two liquids behind a divider* (§6, Stage 112): green over blue on the left of a porous divider, water
    on its right, both gradients at once; its tutorial lifts the divider and the blue runs under the water.
  - `prism`, *light through a prism and a grating* (§12.3, Stage 47): the optics demo, now in the list.
  - `hydrate`, *the water in blue crystals* (§13 the balance and Readings, Stage 50; `docs/CURRICULUM.md`
    experiment 6): read by instruments. A dish tared on an analytical balance, about 2 g of the
    pentahydrate scooped into it (2.178 g at the bench's seed), heated until white, cooled and weighed
    again: the balance reads 1.414 g, and x from the two readings comes out 4.8, a little under 5, as in
    a lab that cools its dish in the air: the dry salt takes back some of its own water as it cools.
  - `carbonate`, *what heat takes from a carbonate* (Stage 50; experiment 7): read by instruments, weighed
    by difference on a top-loading balance: about 1.5 g of malachite (1.548 g) heated until black leaves
    1.114 g of copper oxide, the equation's 72.0 %.
  - `standard`, *a standard solution* (Stage 52; experiment 2): read by instruments. About 2.5 g of the
    pentahydrate weighed into a tared volumetric flask (2.745 g), dissolved, made up to the mark; 25 mL pipetted
    into a second flask and made up: a quarter of it, by the pipette's and the flask's own volumes.
  - `titration`, *a titration* (Stage 52; experiment 13): read by instruments. 25 mL of about 0.05 M sulfuric acid
    pipetted into a flask, 0.100 M sodium hydroxide run in from the burette, fast until the pH passes 2.2, then
    slowly past 7: 25.96 mL, the pH 9.04 after the last drops.
  - `calorimeter`, *the heat of neutralisation* (Stage 52; experiment 22): read by instruments. 50 mL of 1 M base
    and 25 mL of 1 M acid measured in a cylinder and mixed in a foam cup: 20.0 to 28.0 °C, the thermometer a few
    seconds behind.
  - `titration_curve`, *a titration's curve* (Stage 54; experiment 13's curve): read by instruments, the acid an
    unknown (0.0125 to 0.0175 mol of sulfuric acid in its 250 mL, drawn from the seed). The flask's pH and the
    burette's scale logged every second while the base runs in slowly; the notebook's plot of pH against the
    burette's reading shows the end point. Its report: the end point (mL, within 0.4 mL) and the acid's
    concentration (mol/L, within 3 %).
  - `vapour`, *water's vapour pressure* (Stage 54; experiment 30): read by instruments, with a gauge. Water boiled in
    a flask to drive the air out, stoppered, and its temperature and pressure logged every 5 s while it cools; ln P
    against 1/T is a line whose slope is −ΔH/R: 41.7 kJ/mol (R² 0.9998), against the textbook's 40.65 at the boil:
    water's heat of vaporisation is larger at the lower temperatures the line spans (43.99 at 25 °C). Its report
    the heat of vaporisation within 6 %.
  - `beer`, *Beer and Lambert's line* (Stage 55; experiment 34): read by instruments. A guess of the unknown's
    concentration by eye first; the spectrophotometer set at 750 nm and blanked with water; four standards of copper
    sulfate (0.020 to 0.080 M) read, each concentration written in the notebook beside its absorbance; the unknown
    (0.035 to 0.065 M, from the seed) read. A against c is a line through zero, its slope 10.12 L/mol at the bench's
    seed (R² 0.99999) against NBS's 10.23 at 750 nm: the instrument's true wavelength is a little under what it shows.
    Its report: the molar absorptivity (within 4 %) and the unknown's concentration (within 3 %, predicted first).
  - `rates`, *rates: the order and the activation energy* (Stage 56; experiment 36): read by instruments. A guess of the
    order in the acid first; then four runs, each 50 mg of copper oxide tipped into 3.5 mL of sulfuric acid in a
    cuvette held by the cell holder and stirred; once its grains are held up, blanked against the suspension, and its
    time to read 0.050 at 750 nm written down: 1 M at 25, 35 and 45 C (208, 85 and 37 s at the bench's seed), 0.5 M at
    35 C (120 s). ln t against 1/T: 68.8 kJ/mol (R² 0.9999) against the oxide's 69; the order ln(120 / 85) / ln 2 =
    0.50, the surface law's square root, against the guess of 1 the card makes. Its report: the activation energy
    (within 15 %) and the order (within 0.15).
  - `solubility`, *a solubility curve* (Stage 57; experiments 4 and 45): read by instruments. A guess of the solubility
    at 50 C first; then four beakers of 10.0 g of water with 5, 6, 7 and 8 g of the pentahydrate (27.1 to 39.7 g of
    the salt per 100 g), each heated gently and stirred until its last crystal goes, its thermometer read then: 40.4,
    48.9, 55.8 and 60.8 C at the bench's seed, 3 to 4 K past the model's own saturation (the solution lags the
    warming, as a student heating too fast finds). ln s against 1/T: 16.1 kJ/mol against the model's 15.0 over
    25–60 C; 32.4 g at 50 C against its 34.6 and the handbook's 33.3. Its report: the solubility at 50 C (within 8 %,
    predicted first) and the heat of solution (within 25 %).
  - `prepare`, *a solution by calculation* (Stage 58; experiment 2 with S2): read by instruments. The calculator works
    out the pentahydrate's molar mass (249.68 g/mol) and the mass for 100 mL of 0.0500 M (1.248 g, written in the
    notebook); about that much is weighed into a tared volumetric flask (1.2101 g at the bench's seed: a hand's few
    percent short), dissolved and made up; the moles the balance's reading gives, in the flask's 0.100 L, are the
    concentration made: 0.04847 mol/L against the flask's 0.04850. Its report: that concentration, within 1 %.
  - `separate`, *separating a mixture* (Stage 59; experiment 3): read by instruments. 2.000 g of the pentahydrate mixed
    with an unknown mass of copper oxide (0.6 to 1.4 g from the seed); a guess first; water and stirring dissolve the
    sulfate; poured through the filter funnel, the rest of the powder scraped after it, drained, scraped into a tared
    dish and weighed: 0.9515 g at the bench's seed against its 0.95148, none through the paper. Its report: the oxide's
    mass, within 1 %.
  - `yield`, *limiting reagent and percent yield* (Stage 60; experiment 8): read by instruments. A guess of the yield
    first; the planner works out the crystals (1.536 g) and the base (12.3 mL of 1.00 M) for 0.600 g of copper
    hydroxide; about that much of the crystals weighed into a tared beaker, dissolved, 15 mL of the base poured in
    (in excess: the copper limits), the precipitate filtered, scraped into a tared dish and weighed: 0.6344 g from
    1.6232 g of the crystals at the bench's seed, 100.0 % of the theoretical 0.6342 g. Its report: the percent yield,
    within 1 point, predicted first.
  - `quota`, *crystals to a quota* (Stage 62; experiment 50): read by instruments. A guess first; the planner works back
    from 3.00 g of the pentahydrate at 99 %, 70 % expected to crystallize, by malachite in sulfuric acid (1.90 g of
    malachite, 17.2 mL of 1 M acid) and sets the goal on slot 1; the malachite weighed (1.86 g at the bench's seed),
    dissolved in 20 mL of the acid, boiled down to about 7 mL, cooled until the crop has grown past 2.5 g, filtered
    and handed in: 2.50 g, 59.5 % of the copper, short of the quota (the liquor keeps the rest; a crop harvested later
    is larger). Its report: the crystals' mass, predicted first, and the share of the copper that crystallized.
  - `seed`, *supersaturation and a seed* (Stage 66; experiment 35): two beakers of the same clear solution, 0.0656 mol
    of copper sulfate in 50 g of water (1.06 times its solubility at 20 °C), and a 10 mg seed crystal for each. A guess
    first; one seed tipped into each, the right beaker stirred: its seed breeds (§9, secondary nucleation) and the
    excess comes out in minutes, 1.03 g in 1.2 million crystals of about 90 µm, while the still seed grows to 10.3 mg,
    one crystal. Its report: the stirred beaker's crystals, predicted first.
  - `freezing_point`, *freezing points* (Stage 71; experiment 33): a freezing mixture made of an ice bath and salt
    (to −23 °C), then a test tube of water and one of 0.50 mol/kg sodium chloride stood in it (§6, a vessel in a
    vessel) and logged: the water supercools to −9.7 °C, jumps back to 0 °C and holds while it freezes; the solution
    jumps back to about −2 °C and falls as its ice concentrates it. A guess first; its report: the solution's
    freezing point, and the cryoscopic constant from it (1.71 against an ideal 1.86).
  - `boiling_point`, *boiling points* (Stage 282; experiment 32): a beaker of 100 g of water and one of 100 g of water
    with 0.100 mol of sodium chloride (1.00 mol/kg) heated side by side on quarter-open flames and logged: the water
    boils and holds near 100 °C; the solution flattens 0.97 K higher (Clarke and Glew: 0.960 K) and climbs as its
    water boils away (§8: the boiling point lowered by the water's activity, §10). A guess first; its report: how much
    higher the solution boils, and the ebullioscopic constant from it (0.48 against an ideal 0.512).
  - Stage 101's, the room's pressure (`docs/TDD_101_PRESSURE_AROUND.md`):
    - `mountain` ("Boiling up a mountain"): a laboratory about 3 km up, its room at 70 kPa: a beaker of water at full
      flame boils at 90 °C and stays there. Its report: the boiling temperature, and where the same water boils by
      the sea.
    - `bell_jar` ("Boiling without a flame"): 30 g of water at 40 °C stood under a bell jar, its stopcock shut and
      its pump running: the water boils with no flame where its steam's pressure is the jar's, and cools as it boils
      (under 30 °C within a minute). Its report: the water's temperature, the jar's pressure (its steam's), and where
      the heat that boiled it came from.
  - Stage 100's, with a mercury thermometer (`docs/TDD_100_LIQUID_IN_GLASS.md`):
    - `thermometer` (of the plan the user approved on 2026-11-28): a mercury thermometer read in the room (19.9
      °C), stood in ice water, where its reading falls to its ice mark over a minute, and then in water at 60 °C,
      where it climbs to the water's temperature. Each reading recorded. Its report: what it reads in the ice
      water, how its reading goes from one bath to the other, and whose temperature it is that it reads.
  - Stage 100's, with capillary tubing (`docs/TDD_100_LIQUID_IN_GLASS.md`):
    - `capillary` (the plan's "Experiment `capillary`"): three glass tubes with bores of 2, 1 and 0.5 mm stand in a
      beaker of water dyed purple with permanganate: the water stands 14.8, 29.7 and 59.3 mm over the beaker's in
      them (Jurin's 14.9, 29.7 and 59.4). The beaker dragged away, each lets what stood under the beaker's surface
      run out of its mouth and keeps that height, the finest last (some five seconds: a bore half as wide lets a
      sixteenth through). Its report: the three lengths kept, what halving a bore does, what a tube taken out of
      the water keeps.
  - Stage 97's, with glass tubing (`docs/TDD_97_TUBING.md`):
    - `siphon` (asked for by the user: "situations like siphoning will work as expected"): tubing laid by clicks
      from a beaker of 150 mL of copper sulfate solution over into an empty one two squares lower. It stands; a
      syringe on the lower beaker's mouth draws its air out and the solution over; the syringe taken off, it runs on
      at about 4 mL a second until the higher beaker is down to the tubing's end (36 mL left, 108 mL over).
  - Stage 79's, with the gas syringe (`docs/TDD_79_SYRINGE.md`):
    - `syringes` (asked for by the user): a sealed syringe of water (pushed at a hand's most it gives 0.09 mL, its
      bubble's), one of air (pushed to 35 mL, let go it springs back to 59 of 60), two of water joined by a tube (one
      pushed to 20 mL, the other out to 60, in step), two of air joined (the other out to about 80, behind while it
      moves and a little off at rest).
    - `boyle` (experiment 27): a capped syringe of 100 mL of air locked at 80 and 60 mL, each read once back at the
      room's temperature: P V 10101 against 10132 kPa mL. A guess first.
    - `charles` (experiment 27; asked for by the user: a cool bath and a hot bath): a capped syringe of 30 mL of air,
      its plunger free, stood in ice water (28.1 mL at 1 °C) and then in hot water (35.1 mL at 70 °C): its line reaches
      nothing at about −277 °C. A guess first.
    - `molar_volume` (experiment 28): 0.50 g of malachite tipped into sulfuric acid, a free syringe put on the flask's
      mouth: 53.4 mL of carbon dioxide, 23.6 L/mol against 24.1 (a little dissolves in the acid). A guess first.
  - `heating_curve`, *a heating curve and the heat of fusion* (Stage 71; experiment 26): two ice cubes stirred into
    warm water in a foam cup (40 to 20.0 °C: 334.6 J/g), then crushed ice from the freezer heated and stirred, logged:
    flat at 0 °C while it melts, flat at 100 °C while it boils. A guess first; its report: the heat of fusion.
  - Stage 65's, read by instruments, each with its report:
    - `standardise` (experiment 14): sodium hydroxide of about 0.1 M (drawn by the seed) against half a gram of KHP on
      the analytical balance, run in fast to 18 mL, then drop by drop to phenolphthalein's first lasting pink; at the
      bench's seed 0.1001 mol/L found against 0.1003.
    - `vinegar` (experiment 15): a vinegar of unknown strength diluted tenfold in a volumetric flask and stirred, 25 mL
      titrated with the pH and the burette logged; the end point (17.66 mL against 17.68), its strength (0.706 mol/L)
      and acetic acid's pKa at half the end point (4.69, the thermodynamic 4.76 less its activity's share).
    - `carbonate_curve` (experiment 16): sodium carbonate against hydrochloric acid, phenolphthalein then methyl red,
      the curve's two steps, the second twice the first (13.85 and 27.68 mL against 13.82 and 27.65).
    - `buffer` (experiment 17): an acetate buffer of 10 mmol of each, weighed and made up; its pH (4.67) against
      Henderson and Hasselbalch's (4.76), a guess first; the same acid into it (down 0.07) and into water (to 2.16).
    - `salts_ph` (experiment 18): five salts' pH (NaCl 7.08, NH4Cl 5.32, sodium acetate 8.85, NaHCO3 8.41, Na2CO3
      11.43), a guess first; bromothymol blue's apparent pKa from its absorbance at 616 nm in acid, base and a phosphate
      buffer (7.08 against 7.10).
    - `antacid` (experiment 19): a tablet of sodium hydrogen carbonate given 5 mmol of acid, boiled until its carbon
      dioxide is gone, the rest titrated back with potassium hydroxide; 3.63 mmol found against 3.59, 12.0 mmol a gram.
    - `conductivity` (experiment 20): strong, weak and no electrolytes on the conductivity meter (HCl 3,804, NaCl 1,067,
      acetic acid 148, water under the room's 420 ppm of CO2 0.9 uS/cm), a guess first; then a conductometric
      titration, the acid diluted with 175 mL of water, its falling and rising lines crossing at 11.62 mL against
      11.81.
  - Step E (Stage 85, `docs/TDD_85_ANALYSIS.md`; experiment 51, alum and the copper–ammonia salt, moved after steps F
    and I, the user's scope):
    - `alum` and `ammine` (experiment 51, Stage 130): alum from 0.50 g of aluminium foil, and tetraamminecopper(II)
      sulfate from 2.50 g of copper sulfate crystals brought out by ethanol; each filtered on a weighed sintered
      crucible, washed twice with ethanol, dried on the suction and weighed: the percent yield. (Stage 256) The ammine's cake as
      the sources wash it (Brauer, Biltz and Hall): 1:1 ammonia-ethanol, then ethanol, then acetone, which carries the
      ethanol off; dried on the suction until it holds under 5 mg of water, and back to the room's temperature before
      it is weighed. The cake chills as the acetone leaves and takes the humid room's water as dew, which it gives up
      within half an hour: 79 % collected (the sources' 76 to 96 %). Then each analysed
      (Stage 138): about 1 g of the alum heated in a porcelain crucible to burnt alum and weighed (x in
      KAl(SO₄)₂·xH₂O); about 0.3 g of the ammine made up to 100 mL in 1 M ammonia and read at 600 nm against four
      tetrammine standards (its copper by mass, 25.86 % pure).
    - `gravimetric` (experiment 10): an unknown chloride's silver chloride, filtered into a weighed sintered glass
      crucible on a suction flask, washed twice, dried in the oven at 110 C to constant mass (two weighings agree within
      the balance's 0.2 mg) and weighed; 0.10885 M found against 0.10884.
    - `sulfate` (experiment 10, Stage 282): an unknown sodium sulfate's barium sulfate, brought out by barium chloride
      in dilute hydrochloric acid, filtered, washed, dried and weighed as `gravimetric`'s; 0.04204 M found against
      0.04205.
    - `qualitative` (experiment 12): an unknown, one of twelve salts drawn by the seed; its anion by acidified silver
      nitrate, acidified barium chloride and acid, its cation by sodium hydroxide and a flame test; both answers chosen.
    - `lechatelier` (experiment 42): iron(III) thiocyanate with more of either reactant, chromate with acid, cobalt
      chloride in 10 mol/kg hydrochloric acid warmed to 55 C (5 % of it turned blue), each against a tube left as it is;
      which way each went, chosen, its truth read from the tubes.
    - `kc` (experiment 43): FeSCN2+'s constant by Benesi and Hildebrand's double reciprocal, four mixtures in Below,
      Connick and Coppel's medium (0.40 ionic strength, iron 1 to 5 mM in excess); 148 found against the quotient 142.
    - `ksp` (experiment 44): calcium hydroxide over its solid in water and in 0.100 M calcium chloride, filtered and
      titrated: [OH-] 0.0406 and 0.0309 M (0.0402 and 0.0292), Ksp from water, and the common ion's direction chosen.
    - `hardness` (experiment 52): a hard water (its calcium and magnesium drawn by the seed) titrated with EDTA at pH 10
      to Eriochrome Black T's blue; 320.7 mg/L as calcium carbonate against 319.6.
    - `spectra` (experiment 54): four discharge lamps through the spectral viewer; hydrogen's Balmer lines listed
      (389, 397, 410, 434, 486, 656 nm) and the Rydberg constant from two of them (1.0975e7 /m).
    - `flames` (experiments 12 and C14; Stage 90, the user's request): the burner's flame shut and open, then seven
      metals' flame tests by eye and through the spectral viewer, the flame cleared between them (sodium 589, lithium
      671, potassium 766 nm, nearly hidden even with the room's lights at 10 %; calcium's, strontium's, barium's and
      copper's monohydroxide bands, each peak noted), a sodium and potassium mixture (yellow, and 766 nm in the
      viewer), two unknowns drawn by the seed, and a mole of sodium's photons, 203 kJ. The flame's load is checked
      element by element (`flame_umol` with an element for its measure); a tutorial reads the room's lights
      (`lights_at_most`, `lights_at_least`); the viewer's probe dropped in a lit flame rests on its burner.
    - `mixtures` (C9; Stage 108): ethanol and two mixtures with water (50 and 20 % by mass) boiled in a water bath, each
      read off its plateau: 78.1, 81.5 and 86.7 C against Kamihama et al.'s 78.3, 81.8 and 86.6 and Raoult's 78.3, 92.0
      and 97.4; the first vapour richer in ethanol than its liquid.
    - `dumas` (experiment 29; Stage 108): a volatile unknown (acetone or cyclohexane, by the seed) boiled away in a 250 mL
      conical flask under a stopper with a capillary through it, in 800 mL of boiling water in a 1000 mL beaker; the
      flask at the vapour's temperature, cooled to 22 C and weighed: M = m R T / (P V), 45 g/mol for acetone, low by the
      share of the flask its vapour still holds at the weighing (Dumas's correction, which the report explains).
    - `oil_and_water` (Stage 99): 30 g of dodecane, then 135 g of mercury, poured into 80 g of blue copper sulfate
      solution: the oil over the solution over the mercury, by their densities (0.75, 1.03 and 13.5 g/mL); stirred,
      still layers; the copper all in the water. The report asks where each lies and how many liquids stand there.
    - `magnesium_oxide` (experiment 9; Stage 111): 0.25 g of magnesium ribbon burned in a porcelain crucible over a
      burner, its lid lifted for the flare, heated on until all oxide, a few drops of water and heated again, weighed
      cold: Mg : O 1.000. Where its oxygen runs out under the lid, a little nitride, which the air burns while the
      crucible is hot.
    - `specific_heat` (experiment 21; Stage 111): the foam cup's constant by warm and cold water, then an unknown
      metal lump (aluminium, iron, copper or lead, by the seed) heated in a boiling bath and dropped in; its c, and
      Dulong and Petit's name for it (aluminium: 0.93 J/g K against the CRC's 0.897 at 25 C).
    - `combustion` (experiment 25; Stage 124): a spirit burner of ethanol weighed, heating 100 g of water in a 250 mL
      conical flask 20 K warmer, capped and weighed again: some 1.6 g burned, -239 kJ/mol, 17 % of the table's 1367
      (the heat of burning to liquid water): the rest goes up past the flask in the hot gases, a fifth as its light,
      a little into the glass, some unburned; its report asks where.
    - (Stage 302, §13.20) three pairs, each opened side by side (its bench's `shadow` with `"show": "both"`), their
      reports reading both labs: `combustion_ideal` (`no_losses`: each burner's account, the real flame's some 24 %
      to the flask, 32 % its plume, 22 % its light; the ideal's 91 %, its water 84 % of the table's), `freezing_ideal`
      (K3 off: the real water supercools several degrees, the ideal one freezes at 0 C) and `thermometer_ideal` (H8
      off: ten seconds in 60 C water, the real thermometer reads 49 C, the ideal one the water).
  - `demo`, the demo's tutorial (§13.2), and `free_lab`, its bench with no tutorial.
- **To come** *(PLANNED)*, each needing the simulation to grow first (`docs/EXPERIMENTS_ROADMAP.md`):
  the rest of acids, bases and pH (weak acids, indicators, a burette); the rest of precipitation and gas (a sodium carbonate, a cloudy suspension); boiling, bubbling and agitation (bubbles from a heated floor's film, collapsing in a cooler bulk); freezing and
  melting; pressure and temperature; humidity and saturation; the vertical dimension (a vessel as a column of
  layers); two liquids (oil and water); and the lessons' own mechanics (a
  prediction; the notebook and the plot are Stage 54's). The first-year curriculum's experiments, each with what it needs, are listed in
  `docs/CURRICULUM.md`.

- **Verified by playing** (Stage 199, `docs/TDD_199_VERIFY.md`; `lab/verify.hpp`, `chem_tool verify`, `cg_verify`).
  An experiment is verified in two parts:
  - **Its files.** The catalogue is opened whole, as a screen opens it. Each experiment's bench must be readable and
    open.
  - **Its tutorial played to its end**, through the screen, by nothing but its own gestures (the pupil the tests
    play by, §13.2), in each of three ways (Stage 288: four):
    - strict, each step's gestures made at once;
    - at a person's pace (a second and a half to read and reach, the pointer moved across the screen);
    - free;
    - (Stage 288) by keys: at a person's pace, each gesture made by its keyboard twin (§13.18, its fourth part) and
      no pointer, a key a fifth of a second.

    Every invariant is checked on every step.

  A run fails on any of these:
  - a gesture whose thing is not on the screen, or a gesture refused;
  - a step that does not pass within its wait (six hours of the lab's time unless asked otherwise; Stage 508: two minutes of the
    screen's where the clock runs faster than that);
  - a clock that stands while no gesture is due;
  - a failed invariant, or a failed tutorial;
  - totals not what they were at the start;
  - a report whose truth (or a choice's) cannot be worked out at the end.

  - (Stage 203) a report item whose truth is not within its tolerance of its `answer`, worked out from the notebook;
  - (Stage 203) a `single` choice where not exactly one choice holds.

  An experiment with no tutorial, and a scene, is verified by its files alone. The experiments' tests play through
  the same pupil.
- **A report's answer** (Stage 203, `docs/TDD_203_UNKNOWNS.md`). A numeric report item may give, beside its `truth`,
  an `answer`: what a student works out from the notebook. Its expression reads the notebook's entries of a quantity
  `item.what[.measure]` (by instruments, what was read), oldest first: `first`, `last`, `entry(q, k)`, `least`,
  `most`, `count`; and of a curve as the notebook's plot pairs it (each `y` entry with the `x` recorded at its moment,
  or else the last `x` before it), in `x`'s order: `endpoint(x, y[, lo, hi])`, its end point (the middle of the two
  neighbouring points with the steepest change of `y` over `x`, those with `x` in `[lo, hi]` only where given);
  `x_at_least(x, y)` and `x_at_most(x, y)`; and `at(y, x, x0)`, the curve read at `x0`, straight between its
  neighbours. A truth may read the notebook as an answer does; either may name a supply, which the notebook holds
  once it is taken out.
  (Stage 344, `docs/TDD_344_WORKED_ANSWERS.md`) A curve's axis may also be `time` (each `y` entry's own moment, in
  seconds; an `x` only), and either axis `ln(q)` or `inv(q)` as the notebook's plot draws it (`inv` of a temperature
  is of kelvin). Of a curve: `slope(x, y[, lo, hi])` and `intercept(x, y[, lo, hi])`, its least-squares line's;
  `x_start(x, y)`, its first `x`; `x_above(x, y, level)`, the first `x` where `y` is above `level`. Of a quantity's
  entries: `rebound(q)`, the highest after the lowest (a supercooled liquid's freezing point); `held(q, d)`, the first
  entry the next moves less than `d` from, past one that moved `d` or more (a plateau after warming: a boiling point).
  Most experiments with a numeric report give an `answer` worked from their own notebook, and those whose readings
  were never recorded record them (`docs/TDD_344_WORKED_ANSWERS.md` lists which).
- **The lints** (Stage 203). Errors: a vessel holding something on a bench read by instruments has a `label`; every
  item a gesture names is on the bench. A warning: a tolerance tighter than the readings support (each entry the
  answer reads nudged by half its instrument's resolution, the answer's changes summed).
- **The unknowns' sweep** (Stage 203, `chem_tool verify --unknowns`). Each unknown of a bench (a content's amount as a
  range `[lo, hi]`, an item's `one_of`) is played at its points, one at a time, the others at their middle or first
  entry: a range at its low end, middle and high end; a `one_of` at each entry. The bench is written with each unknown
  pinned and played strict, its end checked as above.
- **A golden record** (Stage 204, `docs/TDD_204_GOLDEN_RECORD.md`; `bench/verify/ID.jsonl`). Each experiment's strict
  run, at its bench's seed, is kept: after each step its digest and what instruments read (§13, A record's readings),
  and last the report's truths and answers, each read to its tolerance. A run is held to its record by its readings:
  the same digests are the same run; a digest moved with every reading within its resolution of the record's is the
  outcome as it was; a reading beyond it is a change in behaviour, recorded again only with the user's approval
  (`chem_tool verify --check`, `make verify-check`, `make verify-record`; ctest `verify_golden.ID`).

**How far to trust it** (Stage 223, `docs/TDD_223_TRUST_PAGE.md`; R-TEACH-8). Each experiment has a page, written
from data so it stays true as the code changes, for whoever plays it or makes a level of it (or turned round, to find
the simplification). Its six sections: what it models (its species by name and formula, its reactions as a student writes
them, its equipment); where it differs from the textbook as reality does (its tutorial's report items' `why`); where
it differs from reality (§20's rows about the model that touch it, each with its error); the data behind it (the
`data/sources.json` entries it reads, measured, calibrated, estimated (with the method and the error expected) or a
design, each with its source's terms and its tests, the part of an entry that is the experiment's alone, and the general
ones by file: Stage 510); what the pictures are not (the picture spectral, §20's rows about
the picture that touch it, overlays flat); its instruments' errors (each instrument's resolution and stated error from
`data/instruments.json`, and §20's rows about instruments). §20 is data (`data/simplifications.json`,
`chem-simplifications/1`): each row's text, its error, what it is about (`model`, `picture`, `instrument`) and the facts
of an experiment it touches (`all`; `species:`, `reaction:` with `*`; `kind:`, `glassware:`, `phase:`; `tube`,
`sides`, `scene:`; a list: all of them), a row untagged refused by the schema. An experiment's facts are its bench's
and tutorial's: its items' kinds, glassware and contents (a salt's ions, the room's air), then every reaction whose
reactants are all there, its products added, until nothing is added (what the lab can make of what it holds: more than
a run may show, never less). §20 is written from the data (`tools/simplifications.py --write`; ctest
`simplifications_drift`). `chem_tool trust [ID...] [--format html|md|tex|docx] [--out DIR]` writes the pages (every
experiment's where none is named); in the game, the experiments' list's "how far to trust it" on a row saves its page
through the host's save, in the export panel's document formats (HTML where none is chosen); the lab moves nowhere.

**How long it takes** (Stage 229, `docs/TDD_229_GROUPS.md`; R-TEACH-9). Each experiment with a tutorial has a time
at a person's pace: verify's person run (its gestures at a person's pace, its waits at the speeds its tutorial sets)
counts the screen's seconds it passed, and its cards (each step's title, text and why, each report item's label) are
read at 120 words a minute, a slow reader's pace (a design value). The whole, in minutes (at least one), is kept in
`data/times.json` (`chem-times/1`; `chem_tool verify --times`, `make times-record`) and held to it beside the golden
record (`verify --times-check`, `verify_golden.ID`: the same minutes, or within a tenth and at least a minute, as a
reading within its resolution; beyond fails). The list shows "about N min at a person's pace" on its row and the
trust page says it after the summary. It is a floor: a person who knows what to do, no answer typed, nothing undone.

**Each reason's share** (Stage 332, `docs/TDD_332_SHARES.md`; the roadmap's T-KNOB-4, R-KNOB-5; the user, 2026-12-08:
Shapley shares, every experiment, recorded ahead). How far an experiment's result is off, and why, measured by playing
it with the knobs (§13.19) off in every combination:

- **What is measured**: each of its report's items that is a number (a unit, not a choice) and reads the real lab
  alone (no `ideal.`): where it has an answer, the student's error, the answer less the truth; where it has none, the
  truth's value. Each is read off the strict run's report line (its golden record's last line, §13.7 Verified by
  playing). `f(S)` is that value with the knobs of S off, the bench's own `knobs` beside them.
- **Against what**: the `textbook` preset (§13.19), or a pair's own knobs where the bench is a pair (§13.20): those
  are its reasons. The **gap** is `f(∅) - f(P)` for P its reasons, and **the method's own** is `f(P)`: what no knob
  takes away (the formula's own approximations, its constants, the instruments' resolution, a student's waits).
- **A subject is no reason**: a knob off alone with which the tutorial no longer plays to its end (supercooling with
  nucleation off: freezing_point) is the experiment's subject. It stays on and is named.
- **Each reason's share is its Shapley value**: its effect averaged over every order the reasons are turned off in,
  so the shares add up to the gap whatever the order, and what two reasons do together is split between them. A
  reason whose run alone moves no item by a hundredth of its tolerance is untouched and has no share; an item is shown
  where something moves it that much, or its error is that large (a weighing by difference is its truth to the last
  digits). Where more reasons remain than the
  experiment's budget plays (2^n strict runs, at most 64, within some twenty minutes of a runner's CPU), the
  smallest by their effect alone are one player, "the rest"; where even each reason's run alone is beyond the budget,
  the players are the catalogue's groups (heat, kinetics, mixing, mechanics). A run that does not play to its end
  leaves the experiment unmeasured, with why.
- **Recorded ahead** in `data/shares.json` (`chem-shares/1`; `chem_tool shares [ID...] --record FILE`, `make
  shares-record` on the runners), held by ctest `shares_drift`: each experiment's `f(∅)` within a tenth of its gap
  (or a hundredth of its tolerance, the larger) of its golden record's report line, and D34. A golden record moved beyond
  that wants the experiment's shares measured again (`make shares-record ID=...`).
- **Shown** on the trust page, under "Where it differs from the textbook, as reality does": each item's table, its
  real value, each reason's share (in its unit and of the gap) and the method's own; and in the lab report's
  Discussion, the same tables for the experiment the session plays (§13.9).

**Demo subset:** the catalogue above. The Godot host lists it by default (`experiments_path`).
**Status:** Stage 41; the acids' two in Stage 43, precipitation's and the gas's in Stage 44.

### 13.8 Formats, declared once

(Stage 143, `docs/TDD_143_FORMATS.md`; R-ED-4, `docs/roadmap/EDITOR.md` §2.3.) Every format an author writes, and every
lab command, is described once, in `lab/schema.hpp`: each object's keys, each key's types, whether it is required, its
range, its unit, its words (a string's values) and a line of what it is. The formats are a bench (`chem-bench/2`, and
`chem-bench/1`), a tutorial (`chem-tutorial/1`), the experiments' catalogue (`chem-experiments/1`), a play
(`chem-play/1`), a session (`chem-session/1`) and a command (by its `do`). An object of kinds (a bench's item, by its
`kind`; a command, by its `do`) is one kind's keys and those every kind shares; an object of names (what a vessel
holds, by species) is any name, each of one type.

- **Strict.** A document is checked against its description before it is read: a key the description does not hold, a
  key of the wrong type (`"loss": "0.3"`, which took 0.5 before), a number outside its range, a word not of its words
  or a required key missing is refused, naming where (`items[3].volum_ml: not a key of a vessel (did you mean
  "volume_ml"?)`), and nothing of it is read. A whole number written `5.0` is one. A command refused so changes
  nothing (§13, Refusals).
- **One description, three readers.** The loaders' check; `chem_tool schema <format>`, the description as JSON Schema
  2020-12, every object closed to keys it does not declare (`data/schema/<format>.json`, checked in: a change to it is
  a change of format, approved as a golden is); the editor's fields (T-ED-4), its label, unit and range.
- **Held** (ctest): the printed schemas equal the checked-in ones; every file under `data/` of an authored format,
  every command they and the tests' sessions give, passes the check; a key declared is a key some loader reads (its
  name in the loaders' sources), so the description cannot run ahead of the code.
- **A save is declared, not authored** (Stage 177). `chem-save/2` is written and read by the game alone. Its format
  is made from the state's records (§13, Save and load), printed and held as the authored ones are
  (`data/schema/chem-save-2.json`), and a save is checked against it as it loads. A `chem-save/1` save is turned
  into `/2` first.
- **Not authored, not held:** progress and pictures (§13.7), and the tables `chem_datagen` compiles (species,
  reactions: they have their own checks, §3).

### 13.9 Exports

(Stage 145, `docs/TDD_145_EXPORTS.md`; R-EXP-1 and R-EXP-4, `docs/roadmap/EXPORTS_AND_REPLAY.md` §3.) What a
student collected leaves the game as files another program reads, so the data is analysed as a real lab's is.

- **What each instrument states.** Every reading the notebook takes from an instrument (§13, Readings) names that
  instrument, its stated error (half the width of the band its offset is drawn from: `a`) and its resolution (`r`).
  Examples: a thermometer's 0.2 °C and 0.1 °C; a balance's linearity and readability; a beaker's marks; a burette's
  tolerance at that point of its scale and a tenth of a division; a multimeter's share of the reading plus its counts.
  Its standard uncertainty is GUM's type B, both as rectangular distributions: `u = √(a²/3 + r²/12)` (JCGM 100:2008
  §4.3.7 and F.2.2.1). A truth is "exact (the model)". A number the student wrote is "written", with no uncertainty.
  What an instrument states is worked out where its reading is (`lab::stated`, beside `lab::reading`). A test holds
  each to the readings the lab makes, as I1 (§18) does: on the shipped benches, every instrument's reading lies within
  its stated `a` and `r / 2` of what it follows (a thermometer: its lagged temperature). So the exported uncertainty
  is the one the readings keep to.
- **The exports** (`lab/export.hpp`, pure: text from what the lab and the screen hold; the host writes the files):
  - the notebook as `chem-notebook/1` JSON, as long CSV (an entry a row: when, label, item, quantity, value, unit,
    source, instrument, `a`, `r`, `u`), and as wide CSV (a moment a row, a label a column). It also gives how many
    entries the notebook keeps (2000), so a reader knows whether older ones were dropped;
  - the plot as SVG, drawn from its points, axes, transforms and fitted line (not from the screen's picture);
  - the report as `chem-report/1` JSON, CSV and Markdown: each item's label, unit, prediction, answer, and once
    checked, whether it was within, with the truth and its tolerance. **An unchecked item's truth is not exported.**
  - each spectral viewer's spectrum as CSV: a nanometre a row (380 to 780), the mean, its rays, their spread, the
    mean's standard error and the curve the screen shows; its aim and whether it has settled.
  CSV is RFC 4180, UTF-8 with a byte-order mark (so °C survives a spreadsheet), a dot for the decimal point, each
  number as the lab holds it (round-trip) and as it is shown.
- **On the screen.** The notebook's panel has an "export" button. It gathers every export the bench has now into
  one set of named files (`notebook.json`, `notebook.csv`, `notebook-wide.csv`, `plot.svg`, `report.json`,
  `report.csv`, `report.md`, `spectrum-<viewer>.csv`), and the host writes the set into a folder of its own
  (`user://exports/<time>/`). It changes nothing in the lab.
- **Through the C API** (§14): `cg_lab_notebook` (a lab's notebook in a format), `cg_ui_exports` (the set now) and
  `cg_ui_take_exports` (the set the button asked for). `chem_tool run SESSION --export DIR` writes a session's
  notebook at its end.
- **The lab journal** (Stage 186, `docs/TDD_186_JOURNAL.md`; R-EXP-2, `docs/roadmap/EXPORTS_AND_REPLAY.md` §2): a
  record of everything done to a lab, kept as it is played, that replays to the same state bit for bit, headless.
  - **What it records** (`lab/journal.hpp`, `chem-journal/1`: JSON lines, a header, then a record a line, its kind in
    `r`; both declared, §13.8). Set on a lab, a journal is told of every command (`cmd`: as given, whether it ran, its
    reason's id where refused, the digest after), every run (`run`: the ticks run and the longest step; runs of whole
    steps at one longest with nothing between are one record, as D1 makes them one run), every advance (`adv`), the
    tools' settings of the step (`pace`, `guide`) and a failed invariant (`fail`: the lab takes nothing more). It is
    not state: a copy, a save and a lab loaded from one have none, so a scratch copy or a trial is silent.
  - **The screen records** every lab that replaces its own (`open`: why, `open`, `choose`, `reset` or `rollback` (a
    supply's copy taken back, its clock with it), its whole save and digest), a `checkpoint` (save and digest) every
    five minutes of its clock, and a `mark` (the digest and the save's SHA-256) where the journal ends. A command's
    digest costs about 2 ms, and a hand's pour gives a command a frame: the screen writes one a quarter of the lab's
    second at most, and after every refusal; a tool, every one.
  - **The replay** (`lab::Replay`, `chem_tool replay JOURNAL [--to N] [--check] [--save OUT]`): each record applied
    in order to a lab of its own and held to what it recorded: a command's outcome, reason and digest, a run's ticks,
    an `open`'s, a checkpoint's and a mark's digest and save, byte for byte. At the first difference it names the
    record, the last that agreed and the checkpoint before it; `seek` goes from the last lab placed or checkpoint at
    or before a clock. Checked (`--check`), every step is held to every invariant. A journal names its build: another
    build's replay is advisory (a change of the steps changes what it replays to).
  - **The host** (Godot) records from its first frame into `user://journals/<date>_<time>.jsonl.part`, a file a run,
    appending each frame's text and flushing at a lab placed and a checkpoint; it is kept only with the player's
    approval (Stage 200, below). It stays on the machine. Not compressed: a save is 230 to 330 KB on the shipped
    benches, the cost play's journal 87 KB.
- **The screen's work, and the game resumed** (Stage 196, `docs/TDD_196_SCREEN_WORK.md`; T-EXP-2, R-EXP-4,
  R-TEACH-2, `docs/roadmap/EXPORTS_AND_REPLAY.md` §2.3). What a student does on the screen and nowhere in the lab is
  kept as `chem-screen/1` (declared, §13.8):
  - **What it holds:** the bench a reset opens again; the tutorial (its text) and where it stands (`Tutorial::state`:
    running, complete or failed, the step, when the step began, each result's start, least and most, the failure) and
    whether it is strict; the report's answers, guesses, predictions and the latest check of each item (attempts are
    T-TEACH-1's); the notebook's plot (axes, transforms, fit) and its unwritten row; the calculator's kind, reaction
    and fields as typed; the clock's speed, whether it is paused and checks every step; the room's view (scale and
    place); the panels open (the notebook and its tab, the notices and the levels heard).
  - **Not kept:** what a frame works out again (readouts, pictures, rays), a gesture in progress (an item in hand, a
    pour by hand, a field being typed into), the debug panel and the planner. The experiment shown is found again by
    its tutorial in the catalogue.
  - **`chem-resume/1`** (`{"format", "save": chem-save/2, "screen": chem-screen/1}`): where the game stands.
    `Ui::resume_point` writes one; `Ui::resume` places its lab (a journal records it as `open`, why `load`) and sets
    the screen's work; `Ui::open` takes one as it takes a save. A screen's work whose tutorial is of another count of
    steps or results, or whose report is of another length than its tutorial's, is refused, and the screen is left as
    it was. The tutorial opens from its own text, so a resumed tutorial needs no catalogue.
  - **The game resumes on relaunch** (the user's choice, 2026-12-04): the Godot host keeps a resume point at
    `resume_path` (the main scene's `user://resume.json`) every five minutes and as it closes, and opens from it at
    launch, after the bench, the tutorial and the catalogue. One an older game kept opens (Stage 544). One that does not
    (a key this build's format has not, a broken file) is set aside as `resume.json.bad`, with a warning, and the bench opens as before. To begin afresh: the reset
    button, or an experiment chosen.
  - **The journal's checkpoints** carry the screen's work (`screen`), for the visual replay; the lab's replay reads
    the lab's records only.
- **The screen's layer, and the visual replay** (Stage 200, `docs/TDD_200_VISUAL_REPLAY.md`; T-EXP-4, R-EXP-3,
  `docs/roadmap/EXPORTS_AND_REPLAY.md` §2.3, §2.5). A session is watched again on the screen as it was played.
  - **What the screen records** besides the lab's records: each input as given (`in`: the pointer `p` with where,
    whether pressed and the keys held; a key `k`; the view's zoom `z`, pan `v`, back to the first view `o` and whole `w`,
    Stage 290), and its frames (`f`: a
    flat list of [seconds, count, cut], equal frames with nothing between run together; `cut` the ticks a frame ran
    where the budget or the stepping thread cut it short, else -1). Frames are written when anything else is; a lab
    record does not end them. The screen's first `open` carries its screen's work, as checkpoints do; a checkpoint
    waits for a quiet moment (no button down, nothing in hand, no pour by hand, no field or menu open) and carries the
    frame's debt (what the clock owes, at what speed) and the screen's clock. The screen's work keeps the selection,
    and the cabinet's and Storage's scroll and search.
  - **The replay** (`lab::ScreenReplay`, `chem_tool replay JOURNAL --screen [--catalogue F]`): a screen of its own,
    opened where the journal begins (its first lab, its screen's work), given each input and frame in order, every
    budget off and the wall clock its own; each lab record it writes is held to the recorded one, line for line
    (D9). **Seeking**: ahead by playing on; back from the replay's own copy of the lab at the last checkpoint it
    played past (exact), or from the start. Or straight to a checkpoint from the journal's own save there
    (`seek_by_saves`: exact since D2 holds mid-reaction, Stage 202).
  - **Kept with the player's approval** (the user's choice, 2026-12-05): as the window closes, the screen asks "Keep
    this session's journal, to replay it?" (Keep, Discard; its input the question's alone, recorded nowhere); keep
    renames the `.part` to `.jsonl`, discard deletes it, then the game closes. A run in which no command was given is
    not asked about: discarded. A `.part` a run left without the question (a crash) is asked about at the next launch.
  - **On the screen**: the experiments' menu lists the kept journals under "replays", newest first (with no
    catalogue, the menu is the replays' alone). One chosen plays on the screen as recorded, with a drawn hand
    (filled while pressed) and a bar: play or pause, the speed (1x to 32x), a scrub bar with the checkpoints marked (a
    press seeks), the time, and "back to the lab", which returns to the lab as it was (its clock not run meanwhile).
    Live input is the bar's alone.
  - **Through the C API** (§14): `cg_ui_ask_keep_journal`, `cg_ui_take_keep_answer`, `cg_ui_set_journals`,
    `cg_ui_take_replay_asked`, and `cg_replay_*` (the replaying screen borrowed as a `cg_ui` for drawing and locating).
- **The lab report** (Stage 205, `docs/TDD_205_LAB_REPORT.md`; T-EXP-5, R-EXP-4,
  `docs/roadmap/EXPORTS_AND_REPLAY.md` §3). A run's write-up, made by the game from what was done (its submission, the
  instructor's class and its analytics: retired in Stage 231, below).
  - **The document** (`lab/report_doc.hpp`, `lab::doc`): a title and blocks (headings, paragraphs of runs: text,
    emphasis, a name, a quantity; lists; tables with each column's alignment; figures: a plot as data). One writer a
    format, each pure: **HTML** (one file, its CSS and its figures' SVG inline), **Markdown** (GitHub's, figures as
    the SVG files beside it), **LaTeX** (`siunitx`'s `\num{v \pm u}`, `booktabs` and `longtable`, figures as
    `pgfplots` from the points and the fit); **Word** (Stage 206, `docs/TDD_206_WORD.md`: Office Open XML, transitional,
    its styles Word's own (Title, Heading 1–3, Caption; a table style of booktabs' rules; Word's own numbered lists),
    each figure Word's own scatter chart drawn from the plot's points and its fit, the data a workbook embedded
    beside it for "Edit Data"; no time in the package, so the same document gives the same bytes). A quantity is written by its uncertainty's digits
    (GUM: the uncertainty to two significant figures, the value to the same place). Each escapes what its format
    holds special (A1).
  - **The procedure** (`lab/procedure.hpp`): a journal is told of each command as it runs and keeps, beside its
    records, the command with the lab's time and, where matter moves, each vessel's contents before and after. Like
    commands in a row are one entry (a hand's pour, a command a frame). The report writes it as merged steps, each
    with the lab's time (`m:ss`, `h:mm:ss` past an hour): "0:02–0:07 poured 237.6 mL of solution from *acid* into
    *flask*", a stir or a heating from its start to its end, a take and its place one line; refusals are left out of
    it and listed in the appendix. It is kept with the screen's work (`chem-screen/1`'s `procedure`), so a resumed
    game continues it; a lab opened, chosen or reset begins it again.
  - **The lab report** (`Ui::lab_report`): the title (the experiment's, else "A lab report") with a name and a date
    left for the student (a journal holds neither); a line saying the game wrote it from the journal; the aim (the
    catalogue's summary, else a blank); the equipment and materials (each item the procedure named: what it is and
    its size, what it held as taken) and each instrument as it states its readings (`a`, `r`, `u`); the procedure;
    the notebook's entries (the newest 200: value ± u, what read it) and its plot; the report's items (answer,
    prediction, whether within; the truth once checked); a discussion left for the student; the appendix (refusals
    and warnings).
  - **On the screen**: the notebook's "export" opens a panel: a box a format (the lab report as Word, HTML, Markdown,
    LaTeX; the data as CSV, JSON; the plot as SVG; every one at first) and "save to…", which gives the host the files
    of the formats chosen. The host asks where (its platform's folder dialog, the folder last chosen first) and keeps
    the formats and the folder between runs (the main scene's `user://settings.json`: what the player turned off, so a format added
    later is on); with no dialog (headless),
    `user://exports/<time>/`.
  - **Retired in Stage 231** (`docs/TDD_231_COMMUNITY_PIVOT.md`: the game is a community sandbox, not a classroom
    tool): the notebook's "submit" and its bundle (`chem-submission/1`, `lab::verify_submission`, `chem_tool submit`
    and `submission`; D10), what the instructor saw of a class (`lab/analytics.hpp`, `chem_tool class`, the class's
    tables and page; D11), the instructor in the game (the class panel, `cg_ui_class_*`; D13) and the class's
    mistakes and deviation (D15). Kept: a run as steps and two runs' edit distance (`procedure_steps`,
    `procedure_distance` in `lab/procedure.hpp`), for the replays' comparisons (T-COM-5).
  - **Through the C API** (§14): `cg_ui_export_formats`, `cg_ui_export_format_names`, `cg_ui_set_export_formats`,
    `cg_ui_lab_report` (the text formats), `cg_ui_lab_report_file` (any, as bytes).

### 13.10 A level's rules (limits a file declares)

(Stage 214, `docs/TDD_214_FILE_LIMITS.md`; R-ED-7, R-ED-8, `docs/roadmap/EDITOR.md` §2.7; Stage 231: a level's rules,
`docs/TDD_231_COMMUNITY_PIVOT.md`.) The game is one sandbox, unlimited by default. A bench, a tutorial or a
catalogue's entry may declare `"limits"`, on the screen its **rules**, which hold while that file is open and no
longer. They make a level a challenge (the answer out of view, the clock held); they are not security (any file can
be edited): a level edited is another challenge (T-COM-1).

- **The limits:** `debug: false` (no debug panel, no export from it); `readings: "instruments"` (§13, Readings, from
  any of the three files); `instruments: {"ph": false, ...}` (a quantity withheld: no readout line, no notebook
  entry); `card_values: false` (no live value on a tutorial's or a goal's card); `sensing: "instruments"` (monitors,
  controllers and goals read what an instrument reads, nothing where none reads; a sensing part's editor offers only
  that); `report_truth: "never"` (a checked report says right or wrong and why, not the truth; none in the exports,
  the lab report or the tutorial's results); `speed_most` (the clock no faster); `supplies` (the cabinet holds only
  those listed).
- **The strictest wins.** A tutorial or an entry may tighten its bench's limits, never loosen them.
- **Held by the lab.** The screen joins its files' limits into the bench it opens; the lab saves them, writes them
  back (§13, A bench written back), and every journal and resume point carries them. `sensing` is digested; the
  screen's limits are saved, not digested; a lab with none saves and digests as before.
- **The screen only.** The C API's report, saves and journals keep the truth.
- **One seed a level** (Stage 231). The seeds per student and per group (Stages 214, 229: `seed`, `course`,
  `assignment`, `student`, `group`, the list's id prompts, `chem_tool seed`, `verify --student` and `--group`; D17)
  are retired: a level's seed is its bench's, so everyone who plays it plays the same challenge. A bench, tutorial or
  entry naming one of those keys is refused by the strict schema; a save from before that holds one opens, the key
  passed over.

### 13.11 The author mode

(Stage 220, `docs/TDD_220_AUTHOR_MODE.md`; D14; the roadmap's T-ED-4, its first part; R-ED-1, `docs/roadmap/EDITOR.md`
§2.2.) A bench is authored by arranging it, with the player's own gestures, in the game itself. The inspector,
the tutorial recorder and the text panels come after, each a stage of its own.

- **Entered from the experiments' list:** "author a new bench" (an empty bench of the default grid and room), or
  "author" on any entry (its bench). No time passes in it: the clock is held (paused, its speed shut) for as long as
  it is open. The bench's limits (§13.10) are kept in the file and not applied: the author sees everything.
- **The file is the truth.** The author mode holds the bench being authored as its file (`chem-bench/2`); the lab on
  the screen is always that file opened. After each gesture the file changes and the lab is opened from it again. A
  file that does not open is not taken: the gesture is undone and the opening's reason is said.
- **Gestures arrange the file** through the lab's own commands, as in play: a command taken, the lab is written back
  as items (`Lab::bench`, its items form below) and that is the file. A gesture whose command would pass time (a tip
  closing a step) is refused: "arranging passes no time". A `setup` command naming an item that left the file is refused
  by the opening, its reason said.
- **The palette** (`data/palette.json`, `lab::palette`) fills the cabinet after the bench's own supplies: every kind
  of item, every glassware kind in every capacity it is offered in, and a jar of every species a jar can hold (not a
  wall, retired or charged; with its thermodynamic data), searched by the cabinet's search. The bench on the screen
  is the file with the palette's entries as supplies (each renamed to the next free name where the file holds its
  id), so an entry is taken, carried and dropped as any supply is, its copy's id its name (`beaker_250ml`, then
  `beaker_250ml2`); the file keeps only what was taken. Built with the bench, each template once a process (Stage
  188; 71 jars and their templates opened in 0.08 s), each picture captured as a supply's is.
  - A jar (design values, `data/sources.json`): a solid 5 g in a 50 mL beaker, its grains the cabinet's (2.5e6); a
    liquid 100 g in a 250 mL beaker; a dissolved species 0.025 mol in 249 g of water (0.1 M) in a 500 mL bottle,
    its label its molarity; a gas 0.01 mol (about 245 mL) in a 250 mL conical flask.
  - A bench item dropped on the cabinet becomes one of the bench's supplies (its square taken from the file); dropped
    on the outbox or the trash it leaves the file.
- **Kept** with a name (letters, digits, `_` and `-`, at most 40): `user://authored/<name>/bench.json`, and the
  author's catalogue `user://authored/experiments.json` holds an entry for it (its title the name, free play). The
  experiments' list shows those entries under "Yours", played and authored again like any other; kept under the
  same name again, it is replaced.
- **The items form of a bench written back** (`Lab::bench(why, BenchForm::items)`, `cg_lab_bench_items`,
  `chem_tool run --bench FILE --items`): the bench written back (§13, A bench written back) with the commands it
  took folded into its items, in order, while each can be: a supply taken onto a square is its spec there (the
  copy's id, `at`), one taken into Storage and then placed on a square the same (the screen's press takes a supply
  into the hand first), a `place` or a `move` to a square is that item's `at`. The first command that cannot
  (tubing, a stand, an attachment, a copy holding more than one item, a copy never put on a square) stops the fold,
  and it and every command after it stay in the `setup`. Its refusals are the bench's. A bench's item may bear a
  supply's name, as the first copy taken out of it does (before, a bench was refused one).

- **The inspector** (Stage 227, `docs/TDD_227_INSPECTOR.md`; T-ED-4's second part). A bench item chosen while
  authoring (a vessel, a balloon or a stopper: what holds matter) shows, in the readout and in place of what play
  shows of it, its file's own values to edit:
  - its **label**, typed (empty: none);
  - a vessel's **temperature**, typed or nudged (none: the room's);
  - its **contents**, a row a species: the amount typed or nudged by the unit's steps (§13.3's), in g or mol (the
    unit turned by its molar mass), removed by its "x"; a species added by a search (§13.8's matching), at its jar's
    amount (§13.11's palette: a solid 5 g, a liquid 100 g, a dissolved species 0.025 mol with no water, a gas
    0.01 mol), its particles a solid jar's.
  An amount with a range, and an item whose matter is in `layers`, `sides` or `one_of`, is shown and not edited: the
  unknowns are the next part's. Each edit is the file's, opened again as any author gesture is; refused, the value
  before it stays and why is said. An amount is above 0 (a species is taken out by its "x").
- **The unknowns** (Stage 230, `docs/TDD_230_UNKNOWNS.md`; T-ED-4's next part). What a student is to find is authored
  in the inspector too, and what a seed rolls of it is shown:
  - **A range:** a species row's "range" turns its amount into a low and a high (the amount, and 1.5 times it), each
    typed or nudged; turned back, the amount is their middle. Its rolled value (this seed's) is shown under it.
  - **Alternatives** (`one_of`): "alternatives" turns the contents into alternative A; "+ alternative" copies the one
    shown as the next; tabs A, B, C... choose which the rows edit, each with its "x"; one left, it is the contents
    again. The rolled one is marked.
  - **The bench's own values**, shown with nothing chosen: its seed (typed, or "roll another seed": the next of a
    fixed sequence, `lab::next_seed`), its readings (truth or instruments), and its rules (§13.10): readings, sensing,
    the report's truth, debug and the most speed.
  - **A copy** (Stage 236, §13.12): a published level is authored from the list's "edit a copy" ("edit" on one of
    yours); the bar says it is a copy and another challenge, and kept under the player's own name its entry records
    `from: {id, sha256}`.
  - **As played** (Stage 231; Stage 230's "as a student"): the author's bar's "as played" opens the file with its
    rules applied, as a player opens it; the inspector is set aside and the readout is play's, and nothing done in it is the file's
    (no time passes still), until it is pressed again.
  - A rolled value is the lab's own (`lab::rolled`, `lab::rolled_pick`: what `Lab::open` rolls with), at the file's own
    seed.
- **The tutorial recorder** (Stage 234, `docs/TDD_234_RECORDER.md`; T-ED-4's next part, R-ED-2). A tutorial is
  authored by playing it once:
  - **Record**: the author's bar's "record a tutorial" opens the file as it is played (its limits applied), the
    clock running. Every gesture is recorded by its name on the screen (`Ui::name_at`, the inverse of `locate`): a
    click on a name; a press carried to another place a drag; an item picked up and put down (a click on it, then one
    where it goes) a drag from the item to where it went; text typed, and Enter, Backspace and Escape, a typing. The
    recorder's own buttons are not recorded, nor a wheel's zoom or pan, nor a press a play does not make (an item
    in hand pressed with the right button where nothing is poured into, or a pour held by hand: a play pours by the
    menu).
  - **End step**: the clock held, the step's checks proposed from what changed since it began, each a condition
    false as it began and true as it ends: what an item stands under, in or on, and its place; a species'
    grams in a vessel past nine tenths of its change; a temperature likewise; a valve's opening;
    stirring, a lid, a lamp; a reading recorded; a note written; the clock's speed. The author ticks those to keep
    (the first ticked); "next step" goes on.
  - **Drafted text**: each step's title and text drafted from its gestures ("Pick up the flask and put it on the
    bench."), to be written over in the text panels (T-ED-4's last part).
  - **Stop**: the recording is played back strictly from the bench, as `chem_tool verify` plays a tutorial (each
    step's gestures, then its checks waited on). Kept only where every gesture finds its name and every step's
    checks hold; else nothing is kept and the step is said. Kept, the tutorial is the file's: kept with the bench, it
    plays from the list.
- **The tutorial's texts and "test"** (Stage 237, `docs/TDD_237_TEXT_PANELS.md`; T-ED-4's last part, R-ED-2). The
  author's bar's "tutorial" shows the bench's tutorial in the readout, in the inspector's place:
  - **Its steps** listed, one chosen: its part, title, text and why typed in place (the text wrapped as the card
    shows it), and each check's text; a step moved up or down, or taken out (a check likewise). The tutorial's
    title typed above them. Nothing but text and order is edited here: a step's gestures and conditions are the
    recording's.
  - **Test**: the author's bar's "test" plays the bench and its tutorial as `chem_tool verify` does, on a thread of
    its own while the author goes on: strict, at a person's pace and free, then each range at its low end, middle
    and high end and each alternative, strict. Its progress is said on the bar; its verdict is listed in the readout,
    a run a line: passed, or the step it failed at and why. Changing the file while it runs stops it.
  - A step's text is the player's: the card shows it as typed. A tutorial with no steps left is no tutorial.
- **The report, the results and the goals** (Stage 240, `docs/TDD_240_REPORT_GOALS.md`; T-ED-4, R-ED-2, R-ED-3). The
  tutorial's panel has three tabs, "steps", "report" and "results":
  - **The report**: its questions listed (moved, taken out), "+ number" and "+ choice". A number's label, unit,
    truth, tolerance (absolute or a share of the truth), why, and whether it is asked before the run; a choice's
    choices, each a label and a truth, and whether one answer only. A truth is an expression of the lab (§13.6):
    "pick" builds a quantity's name from the bench's items (its supplies by the name their first copy takes, a named
    tubing), each item's kinds and quantities (a material: the species it holds, or any species found by a search; a
    vessel's pH, conductivity and bubbles, and a solid's count and size, before there are any) and a species' measure;
    it takes the place of a truth of 0, follows an operator typed last, or is added (+) to the rest; the rest is typed.
    Beside each truth, its value where the last "test" (its strict run) ended, a choice's whether it holds there, and
    where its tolerance is tighter than the readings support.
  - **The results** (the lines the card shows when the tutorial is complete): each a label, a quantity picked as a
    truth is, and the figures shown (at the start, least, most, now; a species' grams, purity, share of the gas,
    crystals); moved, taken out, "+ line".
  - **The goals**: in the author mode the outbox's own editor ("+ goal", "edit" on a slot) writes the bench's goals,
    the game's: a name, the slot, up to three terms. Once kept they are locked in play, as every game goal is.
- **A vessel holds no more than its volume** (to its brim): a bench whose vessel's solids and liquids, as built, take
  more is refused (the kernel's builder, since Stage 3); since Stage 227 its refusal names the vessel and both volumes
  ("the rigid cell \"b\" holds 501 mL of solids and liquids: more than its 75 mL"), so an inspector's amount that
  overfills is refused with them.

### 13.12 A level as a challenge

(Stage 236, `docs/TDD_236_LEVEL_IDENTITY.md`; the roadmap's T-COM-1, R-COM-1, `docs/roadmap/COMMUNITY.md`.) A level is
an entry of the catalogue: a bench and its tutorial, the entry's rules (§13.10) and seed joined into the bench. Played
as published, its rules hold; to allow more, the player edits a copy (§13.11), which is another challenge. Whoever
watches a replay can tell which challenge it was.

- **A level's identity** (`lab/level.hpp`, `level_sha256`): SHA-256 over `chem-level/1`, a newline, and the canonical
  JSON (keys in order, no space) of `{"bench": ..., "tutorial": ...}`: the bench as played (the entry's rules and seed
  joined) and its tutorial (`null` for none). The same files give the same identity on every machine; any change to
  the bench, the tutorial, the rules or the seed gives another. A level's id is its name; the identity is the
  challenge: two ids with the same files are one challenge.
- **Recorded with its files.** The screen's work (chem-screen/1) of a level open names it: `level: {id, title, sha256,
  from?}` beside the `bench` and `tutorial` it is made from. A journal holds the screen's work after every lab placed
  and at its checkpoints, so every replay carries its level's files and plays on any machine.
- **A copy names where it came from.** The author mode opens a published level as a copy; kept under the player's
  own name (under "yours"), its entry records `from: {id, sha256}`: the level it was made from. A copy of a copy keeps
  the first's `from`.
- **What a replay says of its level** (`Ui::level`, `LevelStanding`), from the files it carries, the identity made
  again from them and held against the viewer's catalogue:
  - *the published challenge*: a published level of the viewer's has that identity (whatever its id);
  - *your level*: one of the viewer's own ("yours") has it;
  - *an edited copy of X*: none has it, and its `from` is X as the viewer has X;
  - *another version of X*: none has it, nor its `from`, but X has its id (the game's data changed, or a copy kept
    under a published id);
  - *a level you do not have*: none of these; it still plays, from its own files;
  - *the free lab*: no level was open (a bench of its own, the author mode).
  A recorded identity that is not its files' (a journal edited by hand) is said too, and the files' is the one held.
  The replay's bar shows the level's title and what it is.
- `chem_tool levels [--data DIR]`: each level of the catalogue, its id, identity and title.

### 13.13 Settings

(Stage 238, `docs/TDD_238_SETTINGS.md`; the roadmap's T-COM-2, R-COM-2.) The player's own preferences, and the rules
of a lab that is the player's, in one panel: the experiments list's "settings" (beside its "replays").

- **The player's preferences** (`chem-settings/1`; `Ui::settings`, `Ui::set_settings`, the host keeps them in its
  `settings.json`): a name (`player`: written into each journal's header from then on, `chem-journal/1`'s `player`;
  none: anonymous), the lab's steps on a thread of their own (`threaded`), the frame's ray budget held to its time
  (`governor`: the frame governor, §12.3), what is done with a session's journal as the game closes (`journals`: ask,
  always kept, never kept) and the formats the notebook's export writes (`export_formats_off`, §13.9). The screen
  holds them and tells the host when they change; the host applies what is its own (the thread, the governor, the
  journals) and keeps them between runs.
- **The rules** (§13.10), shown with what this lab holds: the debug panel, readings, sensing, the cards' values, the
  report's truth and the clock's most speed.
  - *In the free lab, in a level of the player's own, and in an open bench* (a published level with no tutorial: no
    challenge to hold, as "The lab, free") each is set from the panel: the lab command `rules {limits}` (journalled,
    so a replay sets it again; `sensing` is digested from then on; `readings` sets the lab's readings), and the
    screen's bench takes the rules, so a reset keeps them. A level whose rules were set is an edited copy of it
    (§13.12: `from` its id and identity; a copy's, its own source), and its replays say so.
  - *In a published challenge* (a level with a tutorial) they are shown locked: "held while this level is played as
    published", and "edit a copy" opens the author mode on a copy (§13.11). The `rules` command itself is the lab's:
    what is locked is the screen's.
- Nothing here changes a level's file, and the C API's report, saves and journals keep the truth (§13.10).

### 13.14 The replay library

(Stage 243, `docs/TDD_243_REPLAY_LIBRARY.md`; the roadmap's T-COM-3, R-COM-3.) The experiments list's "replays": the
player's own journals and those in the folders of others' the player adds, a level played a row.

- **A journal read from its lines alone** (`lab/library.hpp`: `summarize_journal`; no lab is opened): its player (the
  header's, §13.13), its frames and their time, the lab's commands, whether a rule was set from the settings, each
  level played in it (the screen's work that names it: §13.12) with where it began and was left, its identity as it
  was left, its tutorial's state and step then, and its rules in words; and its chapters, each level begun and each
  step of the procedure (`procedure_steps`: a run of the same step one), at the frame it began.
- **What a journal tells of its levels.** The screen writes its work beside the journal's records it flushes
  already, so no record of the lab's moves: as a level is left (its work where its tutorial last moved), as one is
  placed (the next frame), and at the mark. A journal written before has its work at its start and checkpoints alone,
  and is read as far as they say.
- **A row**: when, the player ("anonymous" for none), the level and what it is to this game (§13.12: the published
  challenge, an edited copy of X, a level you do not have...), its length, how it ended ("complete", "to step 3 of 7",
  "failed at step 2 of 7", "no tutorial"), its rules and the folder it is from. A journal with no level is one row,
  "the free lab".
  - *Sorted* by a column's heading (again: the other way); *filtered* by typed words, each a word of the row's
    (§13.3's search: a prefix, a part, a slip or two).
  - *Opened* where its level begins (the journal's first from its start), played on; its "chapters" list the level's
    chapters, each opened where it begins.
- **The folders of others'** ("add a folder of replays": the platform's dialog) are kept in the settings
  (`replay_folders`), each listed under the player's own by its name, taken away by a press.
- **"next step"** on the replay's bar seeks to where the next chapter begins (§13.9's seeking), and the bar says
  what it is; each chapter is a tick under the track.

### 13.15 Level packs

(Stage 245, `docs/TDD_245_PACKS.md`; the roadmap's T-ED-5, R-ED-6, `docs/roadmap/COMMUNITY.md` §5.) A pack is levels
handed on as one file: a zip of its catalogue with its files.

- **The file**: a zip of stored entries (`lab/zip.hpp`; a compressed one is refused, saying so: "zip it stored, `zip
  -0`"), named `<name>.zip` (its name: letters, digits, `_` and `-`). It holds `experiments.json` (chem-experiments/1,
  checked as the game's is), each bench and tutorial its entries name by a path inside it, and optionally replays
  under `replays/` (chem-journal/1, each a level's). A path outside the pack (`..`, absolute), an entry a level needs
  and the pack lacks, or a level that does not open refuses the pack, with why; nothing of it is listed.
- **Read from `user://packs/`**: each zip there at start, its levels listed after the game's and "yours", the packs
  in their names' order, each row marked "pack: <name>" (its name is searched too). Its levels are named by it in the game (`<pack>/<id>`), so no pack's id meets the game's or another's;
  each level's identity (§13.12) is its files', unchanged by the name. A pack's level is a published challenge to its
  viewer (§13.12): played as published, its rules held; "edit a copy" makes one of the player's own.
- **The packs panel** ("packs" beside the list's "settings"): the packs read, each with its levels' and replays'
  counts; "import a pack" and "make a pack" in it.
- **"import a pack"**: the host asks for a zip, copies it into `user://packs/` (one of the same name
  replaced) and the list shows it at once; refused, it is not copied and why is said.
- **"make a pack"**: the player's own levels listed, each ticked to go in, "with my
  replays" (each ticked level's journals), and the pack's name; made, the zip is written to `user://packs/` and
  listed. Each level goes in under its own id with its bench and tutorial as kept (`<id>/bench.json`,
  `<id>/tutorial.json`), its `from` kept; the same levels make the same bytes.
- **Replays in a pack** are listed by the replay library (§13.14) with the pack as their source ("from pack:
  <name>"), and say what their level is to the viewer as every replay does: a pack's level is the published challenge
  there. "With my replays" puts in each of the player's own journals (not a folder of others') that played a ticked
  level, by its identity, each journal once, as `replays/<id>-<n>.jsonl`.
- `chem_tool pack make DIR NAME [ID ...]` writes `NAME.zip` from a catalogue folder (every level, or those named);
  `chem_tool pack check FILE.zip` reads it as the game does: each level, its id in the game and its identity.

### 13.16 Comparisons

(Stage 249, `docs/TDD_249_COMPARISONS.md`; the roadmap's T-COM-5, R-COM-5.) Two runs side by side: any two rows of the
replay library (§13.14), the player's own or others', the same level or not.

- **Chosen in the library**: "compare" on one row, then on another ("with this"); the first pressed again lets it go.
  The comparison takes the library's place until "back to the replays".
- **Each run read by playing it** (`lab/compare.hpp`: `RunReading`): its level's replay (§13.9, D9) played from the
  checkpoint before it begins to where it was left, a little each frame (about 12 ms of the machine's time), the bar
  saying how far. What is kept of it:
  - its steps: the level's chapters (§13.14), the level begun not counted;
  - its lab as each step begins (before its command) and where the level was left;
  - its lab as its clock runs: a moment each second of the clock it moves (either way: a rollback goes back), at most
    128, every other one let go past that and the rest kept half as often;
  - its notebook where the level was left.
  A lab kept is a copy (Stage 188's cheap copies), shared where two moments are one frame.
- **Their steps aligned**: the two procedures' edit distance (§13.9, `procedure_distance`) as rows, each a step of each
  ("the same", or one for another) or of one alone (`procedure_alignment`). The rows not the same are the distance;
  the first of them is **where they part**, outlined. The line above says each run's steps, how far apart (and the
  share of the longer) and the row they part at.
- **Their plots overlaid**: each notebook's plot (§13.9's pairing: a y with the x written at its moment, or the last
  before it; `plot_pairs`) in its run's colour, A orange and B blue, on one pair of axes; x the clock or any label of
  either notebook, y any label, each a press to the next.
- **Their readings at one moment**, each label of either notebook, as each run's lab read it then (§13 `reading`: by
  instruments where the run's rules say so; "-" where nothing reads it). The moment is either
  - *on the clock*: a slider over the longer run's clock; each run as it was the last time its clock stood at the
    moment or before (the last moment kept so: a rollback undoes what it went back over), each run's clock said; or
  - *as a row of the steps begins*: a row pressed (again: the clock); each run with its steps before that row done.
- **"watch from here"** opens either run's replay (§13.9) at the moment's frame, played on.
- **"watch side by side"** (§13.17) shows the two runs' replays across the screen, on one transport.

### 13.17 Side by side

(Stage 250, `docs/TDD_250_SIDE_BY_SIDE.md`; the roadmap's T-COM-4, R-COM-4.) A comparison's two runs (§13.16), each its
replay's screen (§13.9) at half its size, across the screen, A on the left and B on the right, each with its hand. One
transport under them, theirs alone: play, the speed (1x to 32x), how they keep in step, the track, "back to the
comparison" (or Escape).

- **In step by their steps** (as opened): each step both took (a row of their alignment that is the same step,
  §13.16) is begun by the two together. Between two such, the transport runs as long as the longer run's stretch did
  (its screen's time); the shorter run plays its stretch at its own pace and waits at the next step. The
  track marks where they begin a step together. Its length: each stretch the longer's.
- **By their labs' clocks**: the transport is a lab's clock from where each level began; each run stands at the first
  frame from its level's start where its clock reaches the transport's, or where its level was left. It plays as long
  as the longer run's recording took (its clock's span over its screen time, at 1x). Its length: the longer run's clock.
- Changing the way keeps the first run where it stands (its place read the other way) and brings the second to it.
- Under each screen: the step it is in ("step 3 of 12: pour jar flask"), and its lab's clock from its level's start.
- Seeking goes back from the checkpoint before (§13.9's seek by saves: exact, D2); playing goes forward, at most a
  frame's worth of frames a run each frame (a slow machine plays slower, never skips).
- The screen around them takes every press and key, and records none in the player's journal: a replay of the
  player's own session shows the comparison open under it, as it stayed.
- **Each screen has its own optical pass** (Stage 255, `docs/TDD_255_SIDE_PASSES.md`), beside the lab's: half the
  pixels each way (960 x 540, one to one with the screen's half size), the two together half of one full pass's pixels.
  - Its scene is its screen's at the pass's scale: the room, its bodies, the panels and the wall's shapes at half every
    length of the screen. It is the same room smaller (O18 at 0.5: where the four screen pixels under a pass pixel
    bring one light, that pixel brings it; an edge finer than the pass's pixels is that pixel's whole).
  - What is drawn over and under it, the pointer, the probes and a supply's picture stay the screen's own.
  - Its passes are the lab's, compiled once; every pixel's state, its exposure and its view's anchor are its own. Its
    rays' budget is the lab's governor's, by its share of the pixels; the lab's own pass waits while they are shown.
  - Until the lab's passes are compiled, and with no pass at all (the OFF tier), each screen is painted flat (§12: the
    screen composes its own room).

### 13.18 Accessibility: the element tree and the keyboard

(Stage 262, `docs/TDD_262_ACCESSIBILITY.md`; the roadmap's T-COM-A11Y, R-TEACH-5, `docs/roadmap/TEACHING.md` §6; its
first part: colour named, the drags' remaining twins and larger targets are later stages.) Whatever a pointer does on
the screen, a keyboard and a screen reader do too, and from the same place: the screen's own names (§13.11, D18).

- **The element tree** (`lab/a11y.hpp`, `Ui::elements`): every element on the screen now, in reading order, each with
  - its *name*, the one `Ui::locate` finds (`item:flask`, `menu:packs`, `square:12,7`...);
  - its *role* (button, toggle, tab, text field, slider, list row, item, grid cell, region), from its name's family;
  - its *label*, what the screen draws within it (a button's text; an item's title) or, where it draws none, its name
    in words; its *value* (a field's text, a slider's setting, an item's readout line); its *state* (on, focused,
    held, disabled);
  - its *actions*: "press" (what a click at its centre does) and, where a right-click does something, "menu";
  - its *rectangle* on the screen, and its *group* (the top bar, the cabinet, the bench, Storage, the readout, the
    notebook, an open panel, the list).
  Nothing is declared twice: names come from the screen's names (`names_now`, now with the list's, the panels' and the
  library's), rectangles from `locate`, labels and states from what is painted.
- **The keyboard** (with no text field typed into):
  - *Tab* and *Shift+Tab* move the focus through the groups and the controls in reading order; a grid group (the
    bench, the cabinet's boxes, Storage, the list's rows, the library's rows) is one stop.
  - (Stage 290) *The focus is always on the screen*: moved to a thing of the bench past the view, the view moves at its
    scale to show it, as a page scrolls to what the keys reach. What the view does not show is not in the tree (as a
    list's rows scrolled away); the view's own buttons are a group of their own; the groups' order reads the bench's
    place as at 1x, the same at every view.
  - *The arrows* within a grid group: on the bench a cursor moves square by square (an item under it is said); in
    the others from row to row and box to box by their places. On the clock's speed, Left and Right step it a stop
    (the speed's own `-` and `=`; the other sliders' steps are a later part's, Enter pressing their centre).
  - *Enter* (or *Space*) presses the focused element, as a click at its centre does: on the bench it picks up what is
    under the cursor and, with something in hand, puts it down there. *Shift+Enter* (or the menu key) is a
    right-click: the item's menu, the pour panel over a vessel.
  - A text field focused by Tab takes typed keys as one clicked does; Tab or Escape leaves it.
  - The focus is drawn as a ring over the screen (an overlay, not the room's); an element that goes away leaves Tab to
    begin again at the first stop. What the hand carries is in the tree, held, but no stop: it goes where the focus
    goes.
  - Layers as presses take them: the closing question, side by side's transport (§13.17), the replay bar, the list,
    the lab; the tree is the top one's.
- **Speech**: what to say as the focus moves (its label, role, value and state; on the bench, the square and what
  stands on it) and as the speed is stepped (`Ui::take_spoken`; a focused reading said as it changes is a later part's). The settings' "speak" (§13.13: off, on) has the game say it through the platform's
  text-to-speech; with it off, nothing is said.
- **Screen readers**: the host publishes the tree as the platform's accessibility nodes (Godot's AccessKit: a node an
  element, its role, label, value, state and bounds; its actions call back as presses), so a screen reader reads
  and works the screen. Logic stays native: the host maps roles and forwards actions.
- The lab, its digest and its journal see nothing of this: a press by key is the press a click makes (D28).
- **Plays by keys** (chem-play/1, §13.8): a step's `key` presses one; with `until` it presses it until the focus is on
  a name, in a group, or on a square the name stands on; `arrows_to` presses the arrow towards a name until the
  focus is there; each bounded, and never with a pointer's place, button or text. `data/plays/keyboard.json` plays
  the fizz experiment to its end by keys alone.

**Its second part** (Stage 273, `docs/TDD_273_ACCESSIBILITY_COLOUR.md`; D29): colour is never the only sign, every
slider answers the arrows, and a reading is said once it settles.

- **A colour named**: what the readout shows of a thing (§13.1: the item under the pointer, chosen or carried) says
  its colour as drawn, "colour: bluish green, lightness 62":
  - *what is named*: what reaches the eye from a small disc (the probe's, §12) at the centre of what the thing holds
    (a vessel's contents; a vessel empty: its body's centre; only vessels so far, the TDD's Open; Stage 345: a printed
    vessel's beside its print, halfway between its inside's left and where its scale's lines start, through clear
    glass), read by the probe's own sampling
    through the pass's per-pixel source under the room's light: what the screen shows there, its glass, its depth
    and what lies behind it included;
  - *its name*: the nearest of a fixed list of everyday names (about thirty, from a published system: the TDD and
    `docs/DATA_SOURCES.md`) by the CIEDE2000 difference; *its lightness*: its CIE L* (0 black, 100 the room's
    white), whole;
  - read a few rays a frame (a share of the probes' budget), and named once its name and lightness have held over
    its last reads; until then "colour: reading". It reads again where the thing, its contents or the light change.
- **Values**: a slider's is its setting in its own unit (a valve "40 % open", a wavelength "520 nm", the clock
  "10x"); an item's is its headline reading (what its readout's first measured line says) and its colour.
- **Every slider by the arrows**: on a focused slider Left and Down step it down, Right and Up up, by a stop of its own
  (a share's twentieth; a wavelength's 5 nm, Stage 288: 1 nm; Stage 288: a tap's hundredth, the pour's share a
  millilitre; the clock's stops), each step the click at that value; the value it comes to is said.
- **Readings said as they settle**: the focused element's value is said once it has held what it shows for a second,
  and no more often than every two seconds (the focus's own move is said at once, as before).

**Its third part** (Stage 278, `docs/TDD_278_ACCESSIBILITY_TWINS.md`; D30): every drag has a twin of single presses,
every control on the bench is reached by keys, and every target is at least 24 pixels across (WCAG 2.5.7, 2.5.8).

- **A handle's line by clicks**: a handle (a part's signal port, a monitor's sensing port, a condenser's outlet)
  pressed and let go where it was starts its line, which follows the pointer (and the keyboard's focus, which moves
  it) until the next press: on a target the line ends there, as a drag let go there does; on nothing it is dropped,
  as a drag let go on nothing is; Escape cancels it. A drag from a handle draws as before. (Stage 134's rule, that a
  handle pressed and let go was a click on its item, is replaced: an item is pressed by its body.)
- **What a press takes**: where press areas overlap, the one whose centre is nearest the pointer: an item's body and
  its handles alike (a part's middle picks it up; its port's side draws a wire). Under a tutorial, as it asks.
- **The plunger by keys and by typing**: a syringe's plunger is a slider, "plunger, 12 mL": on its focus the arrows
  move it a graduation of its scale (Right and Up out, Left and Down in), each step the hand holding its handle at
  the new volume, at the hand's pace (§13, a hand at work); the hand lets go when the focus leaves it. A chosen
  syringe's readout has a field, "plunger to ... mL": Enter holds it there, as a hand would.
- **Into a square by Tab** (the grid pattern of WAI-ARIA): on a bench square whose item has controls of its own (a
  valve, a cap, a wavelength, a plunger, a stirrer, a lock, its ports and handles), Tab goes through them in reading
  order and then on past the bench; Shift+Tab goes back through them, to the square before the first; Escape goes back
  to the square; the arrows on a control other than a slider go back to the grid, a square on from the item's.
- **Targets of at least 24 pixels**: every item's and handle's press area is at least 24 by 24 of the screen's
  pixels (its 1920 by 1080, at the view's zoom), centred on what is drawn, wherever what is drawn is smaller; where
  areas overlap, the nearest centre takes the press (above). What is drawn is unchanged.

**Its fourth part** (Stage 288, `docs/TDD_288_ACCESSIBILITY_SPECTRA.md`; D31): a colour beyond its name. What a
liquid absorbs is shown, said and logged, and every tutorial is played to its end by keys alone.

- **A liquid's absorbance**: a vessel holding a liquid is read across its path at the middle of what it holds (where
  that is in its settled solids, at the middle of the liquid over them):
  - *the path*: the vessel's inside width at that height;
  - *the liquid*: the layer there, with what it holds dissolved and the grains its stirring holds up;
  - *the absorbance*: Beer and Lambert at each nanometre from 380 to 780 (the spectrophotometer's own sum, §12, its
    turbidity included).

  The lab works it out, not the screen. It is the same in a play, a replay and a test, whatever is drawn.
- **Its curve and its peak in the readout**: what the readout shows of a vessel holding a liquid (§13.1) has, under
  its colour's name, a small curve of that absorbance from 380 to 780 nm (an overlay, drawn flat) and a line: "absorbs
  most at 510 nm, absorbance 0.42". Where nothing in it reaches 0.01 the line says "absorbs little". The item's value
  in the tree, and what is said of it once its colour has settled, end with the same words.
- **Colour as a quantity**: a vessel holding a liquid reads two quantities more:
  - *lightness*: the CIE L* of daylight (D65) through its path (0 black, 100 the light itself), to a whole;
  - *absorbance at a wavelength*: a whole nanometre from 380 to 780 (the editor offers the liquid's peak, its first,
    and every 50 nm from 450 to 650; a command or a level any); the absorbance is read to 0.001.

  A monitor senses either (§13.3), an alarm rings on it, the notebook records it and a plot draws it: an endpoint
  where a colour comes or goes is a jump on a curve.
- **Every tutorial by keys** (verify's fourth way, "keys", below): each gesture is made by its keyboard twin, at a
  person's pace, with no pointer:
  - *a click*: the focus moved by keys to the thing, then Enter (a field: come to, it is focused, as a click focuses it);
  - *a drag*: the focus to what is taken, Enter, the focus to where it goes, Enter (onto a vessel it pours into, the
    menu key); to a point on an item, the square that point lies in;
  - *a slider* (a valve, a tap, a wavelength, the pour's share, the clock): its arrows, a stop a press, until a press
    more would pass the value; *a plunger*: the arrows to the volume, then the hand let go (Escape);
  - *a point of glass tubing*: its square, then the fine point (below) to it;
  - *a pipette's tip at a height* (Stage 508): its vessel, then "." and "," to the height, Enter;
  - *a typed value*: typed.

  A step that passes stops the presses. The focus is moved as a person moves it: Tab and Shift+Tab between the
  screen's stops, the arrows within a grid, Tab into a square's stops (§13.18, its third part); a supply out of sight,
  the cabinet's arrows down and up (in the tab that holds it). A thing the keys cannot reach fails the run, naming it.
- **What the keys found** (each now the screen's, for a person at the keyboard):
  - *the cabinet*: its arrows skip its own region round its parts; Down past its last row in sight scrolls it a row,
    Up past its first back ("scrolled down", "the cabinet's end");
  - *a hand full*: Tab passes over a field without the click that focuses it while a hand holds what that click
    would put down (a part, an item, a line, a probe, a frame, tubing being laid), and, under a tutorial, over a field
    its step does not ask for (passed over, not refused);
  - *a square*: Enter presses its item at the item's own point (a handle near the square's middle is a stop of its
    own), and what a key took up from a square goes back to the same point; a square no item's body covers, in an
    item's footprint, stands for that item (a burette 3 px wide at its square's edge); every item drawn over a square
    is a stop of that square's, after its item's controls, and its own controls after it (a zinc strip in its beaker,
    its clip); the bench's Tab comes back to a square, and the arrows from
    any of its stops but a slider's go back to the grid;
  - *glass tubing being laid*: on the bench the arrows move a fine point, a quarter of a square a press from the
    square's middle (Stage 265: an eighth in a vessel's hollow, where a click lays its point at the height it is; the
    points on the bench's own centimetres), said in cm ("80.0 cm across, 8.2 cm up, in high"); Enter lays the
    tubing's next point there;
  - *an empty pipette held over a liquid* (Stage 508): "." and "," move its tip a millimetre up and down, from the surface,
    said as it goes ("tip 32 mm over the floor"); Enter draws there;
  - *the stops*: a wavelength's a nanometre (as a click sets it), a tap's a hundredth (a burette opened to a drip),
    the pour's share a millilitre of what the vessel holds (at most a twentieth), said in mL as the panel writes it;
  - *an element's own point*: Enter presses where the element names its point within its area (the cabinet's, clear
    of the supplies its middle is under), not its area's middle.

### 13.19 Physics knobs

(Stages 269-271, `docs/TDD_269_KNOBS.md`, `docs/TDD_270_KNOBS_B.md`, `docs/TDD_271_KNOBS_C.md`; the roadmap's T-KNOB-1, R-KNOB-1..3, `docs/roadmap/FEATURE_KNOBS.md`; the
user, 2026-12-06: after T-CORE-8, rows in the inspector and the settings, held in a published level.) A phenomenon
may be turned off, to see a law in its ideal form or to isolate one effect: a beaker that loses no heat, a mouth that
lets no water out, a pump with no losses, glass that never bursts.

- **Off is an ideal limit, never a deletion**: a valid boundary (an adiabatic outside), a rate's limit (no diffusion
  at a mouth), an ideal model (a pump of efficiency 1). A knob never writes state: off holds a process off along an
  edge (the kernel's masks, §4.7) or sets a rate or a limit the lab already sets each step. Every change of state is
  still the primitives' (§4.3), and every invariant holds with any knob off.
- **The catalogue** (`data/knobs.json`, `chem-knobs/1`, embedded at build; `lab/knobs.hpp`): each knob's id, its code
  in the design's catalogue, its kind, when it may change, what it acts on, its label and what off means. Stage 269's
  six, Stage 270's nine and Stage 271's seven, every one a process knob that may change at any time, on a vessel (a
  thermometer's, a burner's where said):

  | Id | Code | Off |
  |---|---|---|
  | `loss.room` | H1 | an adiabatic outside: the Heat process held off along every edge from the vessel's cells (its column and its rings) to the room or its air: its wall's outside, its mouth, a bare cell's loss |
  | `stir.heat` | H7 | its stirrer's edge held off for Work: the liquid turns (its swirl, its mixing) and none of the stirrer's work warms it |
  | `exchange.diffusion` | M4 | its mouth's diffusion coefficient nought: nothing evaporates to the room by it (bulk flow, a boil's steam, still leaves) |
  | `exchange.buoyancy` | M5 | its mouth's buoyant exchange nought (a pump's draw through a cake on its suction flask is no buoyancy, and stays) |
  | `pump.efficiency` | W2 | a bell jar's pump runs at efficiency 1: its work the gas's compression alone (A bell jar, §13) |
  | `safety.burst` | W3 | its glass never bursts: a sealed vessel holds any pressure; a stopper still pops at its hold |
  | `kinetics.transport` | K2 | transport to a grain infinitely fast: a grain grows or dissolves at its surface's rate alone, stirred or not (the limit `transport`, §4.7) |
  | `kinetics.nucleation` | K3 | no barrier: a supersaturated solution's excess comes out at once, a quantum a crystal (`barrier`): no supersaturation, no supercooling |
  | `kinetics.secondary` | K4 | stirring breeds no crystals: what grows, grows on the crystals there (`secondary`) |
  | `kinetics.bubbling` | K5 | the gas its reactions make stirs nothing as it rises (`bubbling`) |
  | `mixing.column` | M1 | well mixed: its liquids that mix are one layer at one temperature (`mixed`); liquids that do not mix still part |
  | `mixing.diffusion` | M2 | nothing dissolved crosses between its layers, nor its sides, by diffusion (`diffusion`) |
  | `mixing.jet` | M3 | a pour lands on it as a layer, its stream entraining nothing (the speed it lands at nought, as a gentle pour's) |
  | `mixing.settling` | M7 | grains settle at once: what the turning does not hold up lies on its floor |
  | `mixing.sedimentation` | M9 | (Stage 444; in the textbook preset) no field pulls on what is dissolved: a solution stays uniform in any field, its layers come to one strength by their activities (a diffusion potential stays), and what is dissolved weighs nothing in its column's ledger (§6, What is dissolved in a field; the cell's ideal limit `sedimentation`, §4.7) |
  | `mixing.sides` | M8 | a vessel split by its rods keeps its sides apart, alike or not, its rods taken out (a divider holds its own) |
  | `wall.capacity` | H2 | a massless wall: its rings held off for Heat (the glass keeps the temperature it had), each taken out of the network as a star is: an edge from each cell of its column it touches to each cell outside it touches (the room, the vessel it stands in, a flame) of `g_c g_x / G_ring`, made at its first need, nought when on again; the films read at the ring's steady temperature between them |
  | `wall.conduction` | H3 | glass of no resistance: half its glass nought in every film's series, and along it `IDEAL_W_K` (10^6 W/K, a joint no step tells from an infinite one) between rings; on again, as built |
  | `wall.film` | H4 | nothing between its glass and what it touches, inside or in a vessel it stands in (a powder's bed too): the glass's half alone, or with H3, `IDEAL_W_K` |
  | `boil.floor` | H5 | a hot floor passes heat to its liquid by convection alone (`into_water`), however hot: no nucleate boiling at it |
  | `reaction.heat` | H6 | isothermal: every cell of its column joined by `IDEAL_W_K` to the lab's bath, a reservoir at the room's temperature (a cell "(thermostat)", made at its first need), which takes or gives its reactions' heat and its heating's, booked |
  | `probe.capacity` | H8 | a massless thermometer: every cell of it (bulb, glass, stem) held off for Heat; it reads what its bulb and its glass touch outside it, by their conductances, its thread where all its mercury at that temperature puts it |
  | `burner.losses` | H9 | a spirit burner's whole heat to the vessel over it: its plume's and its light's conductances added to its edge to the vessel's floor, their own edges held off for Heat (alone, it loses as it does) |
  | `burner.exhaust` | H10 | (Stage 302) its gases cooled to what it heats before they leave: its air's edge's exhaust (§6) its edge to the vessel's floor, or, the vessel's wall massless (H2), its massless wall's edge from its zone to that vessel's column with the most conductance. With H9 too (no_losses, textbook), all but some tenth of what it releases reaches the vessel: what boils its fuel at its wick and warms the burner. What its steam carries as vapour still leaves (the table's 1367 kJ/mol is to liquid water) |
  | `kinetics.salt_effect` | K6 | (Stage 386) its rates in solution at their concentrations: the activity factor 1 (§7, Instant and inert reactions; the cell's ideal limit `concentrations`, §4.7) |
  | `kinetics.sizes` | K7 | (Stage 509; in the textbook preset) a solid's grains all at their mean size (§9, Sizes; the cell's ideal limit `sizes`, §4.7): turned off, the sizes there are made one; on again, sizes part from then on |
  | `piston.losses` | W1 | (Stage 402) its plunger frictionless, its drag a thousandth of its glass's: a hand's push or pull reversible (its work the gas's and the room's alone, a few parts in 1e4 more at a hand's pace), and a plunger let go stands where its gas is at the room's pressure; not isothermal (with H6 too, Boyle's law) |
  | `conductivity.onsager` | S5 | (Stage 402; group "model" by its letter, a vessel's) its liquid conducting at Kohlrausch's limit, each ion at its own limiting conductivity: no relaxation, no electrophoresis (§10), its meter's reading and a circuit's current through it alike (the cell's ideal limit `kohlrausch`, §4.7) |
  | `pressure.head` | V5 | (Stage 428; group "model" by its letter, a vessel's, as S5 is) one pressure down its column: each layer at its top's, no head over it (§6, Its head; the cell's ideal limit `level`, §4.7): a deep beaker's foot boils at the room's boiling point. Its entropy and its energy stand at its top's either way, so it may change between steps as a process knob does |

- (Stage 362, `docs/TDD_362_MODEL_KNOBS.md`; T-KNOB-2, R-KNOB-1) **Model knobs**: what a state *means*, not a rate.
  Three, the ideal solution (`kind` "model", group "model", code S), and (Stage 370, `docs/TDD_370_IDEAL_VOLUMES.md`)
  the ideal volumes (code V, group "model" too; Stage 413, `docs/TDD_413_INCOMPRESSIBLE.md`: V2; Stage 427, `docs/TDD_427_VOLUMES_THAT_MIX.md`: V4):

  | Id | Code | Off |
  |---|---|---|
  | `activity.electrolyte` | S1 | an ideal electrolyte: every ion's activity its molality (gamma 1), the solvent's Raoult's (phi 1): no Debye-Hückel term, no Pitzer pairs, no mixing of like ions (theta, psi, E-theta), nor the activated complex's Debye-Hückel part (§10) |
  | `activity.liquids` | S2 | ideal mixing: each liquid's activity its mole fraction, no NRTL pair, so none splits (water and cyclohexane one liquid) |
  | `activity.born` | S3 | salts in a solvent of other liquids as in water: no Born term at the mixture's dielectric constant (§10, Salts in mixed solvents) |
  | `volume.expansion` | V1 | every liquid at its 25 C volume at every temperature (§10, Ideal volumes): no warm layer over a cold one, no overflow on warming; a mercury thermometer's thread at its 25 C mark (its glass's own growth aside: it reads about 26 C in ice water, 23 C in hot). No liquid is exempt, mercury included (the user, 2026-12-09) |
  | `volume.compressibility` | V2 | (Stage 413) incompressible liquids, of constant density: each a thousandth of its compressibility (a sealed vessel full of liquid, a tube's slug, a thermometer's bulb a thousand times stiffer, still with a pressure), and V1's densities with it: a liquid that hardly gives but expands has no stable state sealed (§10, Ideal volumes) |
  | `volume.mixing` | V4 | (Stage 427) volumes that add: every liquid and dissolved species at its own molar volume at every strength (an ion's at infinite dilution), no Redlich-Kister excess and no Pitzer volume terms (§10, Volumes that mix): 50 mL of ethanol and 50 of water make 100 |
  | `surface.capillarity` | V3 | no pull at a liquid's end along glass: no capillary rise, no depression of mercury, a meniscus square to the glass |
  | `kinetics.instant` | K1 | (Stage 386; `kind` "process", acting on the world: the whole bench's, as a model knob is, in the kinetics' group) every crystallization and dissolution instant (the surface law with its solid dissolving at transport's pace or nucleating: 20 salts', ice's and copper oxide's from its hydroxide), a fast equilibrium (§7, Instant and inert reactions) |

  A model knob is the whole bench's, never an item's or an area's (refused: `model_knob_bench`; an item's or an
  area's preset leaves them to the bench): an entropy that changed meaning across a pour would fail T2 on an honest
  step, so theory against reality for a model is two labs, a pair's (§13.20). Off, the lab runs on its tables'
  model (`SpeciesTable::idealised`, §10 "Ideal solutions": every species and number else as the table's, made once a
  lab and kept by its copies), the world and the simulation taken to it between steps (`World::set_species`,
  `Simulation::retable`: every cell's kept state worked out again); on again, on the tables it was opened on. A
  bench opened with one off is built and settled on its model. A model may change at any time; since Stage 341 the
  real model's excess carries a heat of dilution the ideal's lacks, so a solution's held energy is another temperature
  in each (Stage 370 warns of a switch that moves one). What a lab is opened on, saves name and its supplies are made on stays the tables given; the study aids
  answer by the model's (`Lab::model_tables`). The preset "ideal solution" holds the three, and "textbook ideal" holds
  them too.

  (Stage 370) A switch of V1 or S1 (their `when` "warns") is never refused. V1 moves nothing in an open vessel, but a
  sealed or pressed vessel's energy holds its volumes' terms; S1 moves a solution's temperature by its heat of dilution
  (since Stage 341, in its energy: 2.5 mol/kg of potassium chloride at 25 C reads 0.63 K colder ideal). In each, so the new model reads its held energy as another
  temperature. The switch is taken, and for each item whose temperature it moved (by over a microkelvin) the lab notes
  a Warning naming it and the shift ("flask: the model's change moved its temperature from 94.70 C by -0.00795 K. ...
  Switch the knob back to undo it"): the person decides whether to take the model's break with their vessel. Switched
  back, its temperature is what it was. A load or an open is never warned of: what was made under a model is read by
  it. (The user's rule, 2026-12-09: warn, and let the player decide, rather than refuse.) A thermometer's mercury fill
  and its marks are facts of its making, the opened tables'. The preset "ideal volumes" holds V1, V2, V3 and (Stage 427) V4,
  and "textbook ideal" holds them too. (Stage 413) V2 off is constant density: each liquid a thousandth of its
  compressibility, and V1's densities with it (§10, Ideal volumes); its `when` "warns", as V1's.
- (Stage 386, `docs/TDD_386_INSTANT_REACTIONS.md`) **A reaction's own law**, over K1 and its table's: a bench's
  `"laws": {"<reaction id>": "rated" | "instant" | "inert"}` and the command `law {reaction, law}` (journalled; "table"
  its table's again, K1's over it). "Rated" holds a crystallization at its rate under K1; a reaction its table makes a
  fast equilibrium has no rate to hold (`law_has_no_rate`); one of no such id (`no_such_reaction`) and an unknown law
  are refused. Inert where a vessel holds every species of one of its sides is taken and warned of, naming the
  vessels ("... held as it is however far from its equilibrium. Set it to \"table\" to undo it"): the user's rule,
  warn and let the player decide. Saved and digested where set (`laws`, since 386): every law set its table's again
  is a lab with none. A level's rules hold them as its knobs. On the screen, the settings' kinetics tab has "each
  reaction's law", a list in the knobs' place: a search typed (each word of its id), a page, a row a reaction
  (those set first, then the rated, then the fast), pressed in turn rated, instant, inert and its table's again (a
  fast equilibrium: instant, inert). The presets: "instant equilibrium" holds K1, "ideal solution" K6, "textbook
  ideal" both. (Stage 402) "reversible mechanics" and "textbook ideal" hold W1, "ideal solution" S5.
- (Stage 405, `docs/TDD_405_READINGS_KNOBS.md`; R-KNOB-1) **The readings' knobs**: what an instrument reads, not
  what is. Six, `kind` "observation", group "readings" (code I, the design's I1 a-f), each an item's, an area's or
  the bench's (resolved on the instrument read: a vessel for its thermometer, pH, conductivity and pressure meters
  and its glass; a balance, a multimeter, a supply, a spectrophotometer for their own; the vessel poured or tipped
  from for a hand's miss):

  | Id | Code | Off |
  |---|---|---|
  | `reading.error` | I1a | each instrument without its offset (its draw from the seed nought): a vessel's thermometer, pH, conductivity and pressure meters, a balance's linearity, a multimeter's volts and amps, a supply's output at its setting and its read-back; each still to its last digit |
  | `reading.resolution` | I1b | every digit: no reading rounded to a display's last digit, a scale's division (a tenth of it, as read) or a beaker's marks; its offset still in it. The readout shows two places more; a balance's and a meter's seven segments stay as their display has them |
  | `reading.lag` | I1c | a vessel's thermometer at its contents' temperature at once (`read_kelvin` its truth each step): no first-order response (§13, Readings; a thermometer item's own heat is H8) |
  | `reading.tolerance` | I1d | every mark and scale true: a pipette's or a volumetric flask's mark at its nominal volume (what it holds filled to it), a burette's and a cylinder's scale and a beaker's marks without their class's error; its print where its readings have it |
  | `reading.wavelength` | I1e | a spectrophotometer measures at the wavelength it is set to: its blank and its sample alike |
  | `reading.hand` | I1f | an amount poured or tipped "about" is the amount aimed at; the hand's count kept, so each later miss is drawn as it was |

  The bench's rule "readings: truth | instruments" is as it was: the screen shows the truth itself, or what the
  instruments read; these knobs make what they read the truth, part by part. Each knob of a reading that is shown
  only by instruments (I1a, I1b, I1c) changes no state but a thermometer's lag (I1c, saved as `read_kelvin`); a mark's
  true volume (I1d), a hand's miss (I1f) and the light measured (I1e) are the world's, whichever rule. A notebook's
  stated uncertainty (§13.7) takes its parts away with them: its error where its offsets are nought (a glass's by
  I1d), its resolution where it is every digit. The preset "perfect instruments" holds the six; "textbook ideal" holds
  them too (the design's "I1 truth"). Repeatability (I1g) joins them once an instrument has a noise of its own
  (T-TOOL-1). On the screen they are the settings' and the inspector's seventh tab, "readings".
- **Where a knob is set**: a bench's `"knobs": {"loss.room": false}` (every item's), an item's own `"knobs"` (over its
  bench's), and the command `knob {id, on, item?}` (journalled). An item's knob is its own, else its bench's, else on.
  What is kept is what differs from on: a bench's only those off; an item's not one on where its bench's is on too (a
  bench's knob set on again takes its items' "on" with it). An unknown id, or a value not true or false, is refused
  with a reason (`no_such_knob`, `knob_is_on_or_off`, `no_such_item_knob`).
- (Stage 360, R-KNOB-4) **An area of the bench**: a rectangle of its squares with knobs of its own, over the bench's
  for what stands in it. A bench's `"areas": [{"at": [col, row], "size": [w, h], "knobs": {...}}]`, and the commands
  `area {at, size, knobs?}` (listed after those there are), `unarea {area}` and `knob`'s and `preset`'s `area` (its
  place in the list, from 0), each journalled. An item's knob is its own, else its area's, else its bench's, else on:
  its area the last listed that holds the square under its footprint's centre and sets that knob (one with no square
  of its own, a bag on a mouth, a vessel in a bath, a burner under a vessel, its host's). An item's and an area's
  "on" is kept where the bench's or any area's is off (over nothing off, it is none), and a bench's knob set on again
  takes the items' and the areas' "on" with it where no area holds it off; an area's "on" over a bench's "off" is a
  real patch on an ideal bench, and a later area's or an item's own "on" over an area's "off" its own. An area off the grid or of no squares is refused
  (`area_off_grid`), as are an area's knob of no such id (`area_knobs`) and an area there is not (`no_such_area`). An item carried across an area's edge takes its new
  knobs at the next step: the masks are resolved again where any item's area changes. Saved and digested where there
  are areas (`areas`, since 360): a lab whose areas are all taken away is a lab with none. Process knobs alone; a model
  knob in an area (a shadow lab for part of the bench) is later.
- **Resolved at the step's head** (`set_knobs`), after every pass that sets the world: the masks each knob makes, on
  the edges as they stand this step (resolved again only when the world's edges or a knob change), and a running
  pump's efficiency; (Stage 270) each vessel's ideal limits, in its cell and its layers (§4.7), and a split vessel's
  sides held where its knob says. The mouth's coefficients, the glass's burst, a pour's landing and the grains held up
  read their knob where they are set. A lab with no knob set, and none set since it was built or loaded, passes by.
- **Saved and digested only when set** (`chem-save/2`: the bench's `knobs`, an item's `knobs`, and the masks they
  make, Stage 266's): every knob set on, at the bench, at an item or by the command, is a lab with none, saved and
  digested as before, so no session or golden record moves for a knob. A knob set on again leaves its masks until the
  next step's head takes them off, in a loaded lab as in the one saved (D2).
- **On the screen**: the author mode's inspector (§13.11) shows the bench's knobs under its rules, a row each, "on"
  or "off: ideal"; a chosen item's "knobs" shows its own in its contents' place ("as the bench", or its own the
  other way). (Stage 270) Each panel shows one group at a time, by a tab a group, the group by its code's letter: heat
  (H), kinetics (K), mixing (M), mechanics (W), (Stage 362) the model (S), (Stage 405) the readings (I: seven tabs with
  the presets', narrower to fit); the settings' tab says how many of its group are off. A model knob's row in an area's scope is the bench's ("(bench)"), and sets the bench's; an item's knobs in the inspector show none. The settings (§13.13) show the lab's knobs under its rules, set as the rules are: from the panel in the
  free lab, a level of the player's own and an open bench (the `knob` command, the screen's bench taking them, a
  level so set an edited copy); held in a published challenge ("(held)"), since they are its rules.
  (Stage 360) Both panels' knobs are "knobs of" a scope: the bench's, or each area's in turn (a button that steps
  through them: "area 1 of 2"); "+ an area" lets go of the settings and takes the next drag over the bench's squares
  as an area, snapped to them, both corners in it (a corner pressed and let go in place is in hand, and the next press
  ends it: the keys' twin, D30, Enter on a square, the arrows, Enter; Esc lets it go), then shows its knobs; "remove"
  takes the scope's area away. An area's row is its own value, or the bench's ("(bench)"); a press sets it the other
  way. In the inspector the area is the file's (`areas`), as its knobs are. On the bench (flat, an overlay under the
  items) each area is a faint outline; where its outline is hovered (within 6 px of it), a tint and its label (the
  preset its knobs off are, else how many off and on, the first named); tinted while its knobs are shown, and as the
  brush draws it.
- **Presets** (Stage 271; `data/knobs.json`'s `presets`, R5 §5): a named set of knobs, set off together, or on again
  where every one is off, by the command `preset {id, on, item?}` (journalled once) and on the screen by its own tab
  beside the groups' ("presets"), in the settings and the inspector. A preset sets knobs and is not one: its members'
  rows say what is off. Each holds the knobs that exist; its note names what the design adds later.
- **Shown where it acts**: a sealed vessel whose glass cannot burst says "sealed: its glass unbreakable" in the readout
  and the report's facts in place of the pressure it gives way past.
- **Convergence**: under each knob that changes a rate (K2-K5), the lab's guided steps read as short ones (§3).
- **Later**: a bath's set point of its own (H6 at another temperature); the readings' repeatability (I1g, with T-TOOL-1); a model knob in an area of the
  bench (a shadow lab for part of it); the reactions' laws in the author mode's inspector (the settings' list sets them
  in an open bench).

### 13.20 The shadow lab: theory beside reality

(Stage 300, `docs/TDD_300_SHADOW_LAB.md`; the roadmap's T-KNOB-3, R-KNOB-3; the user, 2026-12-08: "a live shadow lab
... two modes: toggle, and side by side, the two views in perfect sync".) The same bench run twice at once: the lab as
it is (the real lab) and the same lab with a preset's knobs off (the ideal lab, §13.19), so that what a calculation
assumes and what happens are seen apart on one experiment, gesture for gesture.

- **A pair, one lab**: the ideal lab is the real lab's own (`Lab::ideal`), made by the command
  `shadow {preset?, knobs?}` (journalled) as a copy of the real lab where it stands, the preset's knobs and the knobs
  given set on it as `preset` and `knob` set them; made again by another `shadow` (the ideal from here), ended by
  `shadow {off: true}`. A bench may begin as a pair: its `"shadow": {"preset": ..., "knobs": ...}`, made after its
  setup. A preset or a knob unknown is refused (`no_such_preset`, `shadow_knobs`). An ideal lab has no ideal lab
  of its own (`shadow` is never given to it).
- **One input**: every command the real lab is given, the ideal lab is given after it, the same text, whatever the
  real lab made of it: each lab its own verdict, and the screen says a refusal on its own lab's screen
  (`Lab::ideal_refusal`). Not given it: a wait (`wait`, `wait_until`: each lab's own clock follows the pair's, below),
  `shadow` itself, and a command addressed to one lab by its `"lab": "real"` or `"ideal"` (the `knob` and `preset`
  commands take one: a knob is a lab's own; given to the ideal lab without it, refused with `no_ideal_lab` where
  there is none).
- **One clock**: after every command and every run, the lab behind runs to the other's clock, its last step cut to
  end there: the real lab's run is the frame's (its steps, its rings, its budget, §13.1), and the ideal lab follows it
  tick for tick; a command that took one lab to a step boundary (§13, at most a step) takes the other to the same
  tick. Each lab chooses its own steps (§3): the same time, not the same steps.
- **Saved, copied and digested as one**: a pair's save holds the ideal lab's save and how it was made (its bench's
  `shadow`, since 300); its copy copies both; its digest reads the ideal lab's digest. A lab that never had an ideal
  lab is saved and digested as before. So the journal, a replay, a resume point and a screen replay (§13.9) carry the
  pair with nothing of their own: each command the journal gives is given to the pair, each run run by it.
- **Toggle** (on the screen): while the lab is a pair, the room's corner shows "real | ideal"; the one pressed is the
  one drawn (`shadow:real`, `shadow:ideal`; Stage 301 `shadow:both`; the keyboard's as any button's, §13.18). The other runs on unseen. What is
  drawn, read, poured by hand and said in the readout is the shown lab's; a gesture's command goes to both. The
  tutorial, the notebook's records and the report read the real lab. The choice is the screen's work (a resume point
  holds it). In the settings' presets tab, each preset's "as ideal" makes the pair; "no ideal" ends it; while a pair
  stands, the knobs' rows set the shown lab's.
- **D32** (§18): a pair's clocks are one and its input one: after every command and every run, the ideal lab's clock
  is the real lab's, tick for tick, and it was given every command the real lab was that is not a wait, `shadow` or
  addressed to one lab.
- **Side by side** (Stage 301, `docs/TDD_301_SHADOW_SIDES.md`): the toggle's third button, "both", shows the two labs
  at once, each as a whole screen at half its size across the screen (§13.17's places: the real lab on the left, the
  ideal lab on the right), each with its own optical pass at half the pixels each way (§13.17, O18). They are one
  screen with two faces, not two screens: one selection, one hand, one view (its zoom and its pan), one set of panels;
  each face draws its own lab (its view, its scene, its instruments' displays, its refusal). The pointer over either
  half is the pointer of both: at the same point of each screen, the half it is over drawn with it and the other with
  a ghost of it. A gesture is made in the half the pointer is over (what it takes is read in that half's lab, as the
  toggle's shown lab), and its command goes to both (one input, above); a drag keeps the half it began in. The keys
  act on the half last pointed at, or chosen by the toggle's "real" and "ideal" (each half's corner shows the toggle);
  "both" again shows the one screen, of the half last pointed at. Under the halves, **where they differ**: the readings
  of what the two labs hold (each vessel's temperature, pressure, pH, conductivity and, where the level shows what
  vessels hold, each substance's mass by phase: §13's record readings) that stand a resolution or more apart, the
  farthest first, each with both values; a level's withheld quantities are not shown. While a pair stands, the
  notebook's plot shows both labs' points of its columns, the real lab's and the ideal lab's in their colours (both
  labs keep a notebook: every command to it is given to both). Side by side is the screen's work (a resume point holds
  it); the pass's rays are the governor's by each half's share of the pixels, as §13.17's. The C API and hosts: the
  same as §13.17's (`cg_ui_side_screen`: each half's face; this screen's own draw the frame around them, its optics
  empty).
- **Experiments that compare them** (Stage 302, `docs/TDD_302_SHADOW_EXPERIMENTS.md`):
  - **A bench opens as its pair says**: its `shadow`'s `"show"`, "ideal" or "both" (none: the real lab), the screen as
    the lab opens (a resume point's own after it).
  - **A report reads both labs**: in an expression (§13.7), `ideal.flask.celsius` is the ideal lab's quantity, as the
    real lab's is read (none while there is no pair: "has none now", as a quantity not there yet; an item named
    "ideal" is its own); a notebook function's quantities `ideal.x.y` read the ideal lab's notebook (each call one
    lab's: mixing them is refused). The lab's view holds the ideal lab's (`LabView::ideal`); the report's picker
    (§13.11) offers the ideal lab's items after the real lab's, as `ideal.flask`.
  - **Where the heat went**: a spirit burner's account (§13, A spirit burner), read in each lab; the exhaust's knob
    H10 (§13.19, §6) lets the ideal flame give the flask its gases' heat.
  - The experiments: `combustion_ideal`, `freezing_ideal`, `thermometer_ideal` (§13.7's list), each a pair from the
    start, side by side, its tutorial played by keys alone as any (D30); the experiments they pair are as they were.
- **Each reason's share** (Stage 332): how much of the gap between the real lab and the ideal one each knob makes,
  measured ahead for every experiment (§13.7 Each reason's share; D34).

## 14. C API and hosts

- `native/capi/include/chem_api.h` is the game for any host. Rules: every struct starts with its
  `size`; enums are `int32` and never renumbered; the library owns all memory and returns borrowed
  views; no exception crosses the boundary, a failure is a status with `cg_last_error()`.
- **Hosts:** `chem_tool` (headless: run and replay sessions, reports, benchmarks, reference
  render) and the Godot host (`native/hosts/godot`: one node, `ChemLab`).
- **Layering:** core → lab → C API → hosts. Only `native/hosts/godot` and `engines/godot` name the
  engine (ctest `*_no_engine`); the Godot adapter includes only `chem_api.h`
  (ctest `godot_adapter_includes`); the Godot project holds at most 300 lines of GDScript outside
  tests (ctest `gdscript_budget`).

- **The lab through the C API:** `cg_lab_open` (a bench, as text: the library reads no files),
  `cg_lab_command` (one command; `CG_ERR_REFUSED` or `CG_ERR_INVARIANT` with the reason in
  `cg_last_error`), `cg_lab_advance`, `cg_lab_set_checking`, `cg_lab_step`, `cg_lab_report`,
  `cg_lab_digest`, (Stage 147) `cg_lab_readings` (what a record holds of the lab now: §13, A record's readings).
- **The lab journal through the C API** (Stage 186, §13.9): `cg_ui_record` (from now on), `cg_ui_take_journal` (the
  text since the last take), `cg_ui_mark_journal` (where it ends). **`chem_tool record BENCH PLAY OUT`** records a play
  through the screen; **`chem_tool replay JOURNAL`** replays one (ctest `chem_tool_replay`: the two in turn).
- **The game resumed through the C API** (Stage 196, §13.9): `cg_ui_resume_point` (the lab's save and the screen's
  work, `chem-resume/1`), `cg_ui_resume` (placed: the lab and the screen's work, or refused and left as it was);
  `cg_ui_open` takes a resume point as it takes a bench or a save.
- **The journal kept, and watched again, through the C API** (Stage 200, §13.9): `cg_ui_ask_keep_journal` (the
  closing question over everything), `cg_ui_take_keep_answer` ("keep", "discard", or "" before), `cg_ui_set_journals`
  (the kept ones listed, `[[name, label]]`), `cg_ui_take_replay_asked` (the one chosen). `cg_replay_open` (a journal's
  text and the catalogue the recording screen had; its files read at once and kept for seeks), `cg_replay_ui` (the
  replaying screen, borrowed: the same `cg_ui` throughout, whatever a seek does), `cg_replay_watch` (a host's frame),
  `cg_replay_pointer` (the bar's), `cg_replay_seek`, `cg_replay_set_playing`, `cg_replay_state_of` (frames, clock,
  speed, whether over, "back" asked, the first difference), `cg_replay_add_pictures`, `cg_replay_set_title`,
  `cg_replay_close`. **`chem_tool replay JOURNAL --screen`** replays a screen's journal through a screen and seeks to
  each checkpoint (ctest `chem_tool_replay`).
- **`chem_tool run SESSION`** plays a session through the C API with every invariant checked,
  prints what was measured, and records (`--record`) or checks (`--check`) its digests. (Stage 147) `--record`
  writes the readings beside them; `--check` ends 0 digest for digest, 3 where a digest differs and every reading
  is within its resolution of the record's (the readings that moved printed, the largest first), 1 beyond.
  **`chem_tool bench SESSION`** plays it unchecked and times it.
- **A table set through the C API** (Stage 478, §4.1 "A table set"): `cg_tables_new`, `cg_tables_add` (a file's name
  and its text: the library reads no files), `cg_tables_load` (made, or refused with the reason in `cg_last_error`),
  `cg_tables_species_count`, `cg_tables_reaction_count`, `cg_tables_hash` (the hash a save names its tables by),
  `cg_tables_free`; `cg_lab_open_on` opens a lab on one, and the lab keeps its set while it lives. **`chem_tool
  run|bench SESSION --tables DIR`** plays a session on the set of a folder's files (ctest `chem_tool_tables_in_play`:
  the pressure session against the record the build's tables made).

- **The screen through the C API:** `cg_ui_open`, `cg_ui_pointer`, `cg_ui_frame`, `cg_ui_draw`
  (a draw list of rectangles, lines, polygons, circles and text, as flat arrays), `cg_ui_message`,
  `cg_ui_report`, `cg_ui_locate` (where a named thing is on the screen, for tests and scripts),
  `cg_ui_tutor` and `cg_ui_tutorial` (a tutorial over the screen, §13.2, and how far it is, and
  whether the screen is strict), `cg_ui_set_strict`, `cg_ui_experiments`, `cg_ui_choose` and
  `cg_ui_experiment` (the experiments, §13.7); `cg_ui_progress` and `cg_ui_set_progress` (Stage 55: progress through
  them, kept by the host).
- **The optical pass through the C API:** `cg_ui_optics` (the scene of §12.3: the table, each
  body's spectra, the lines, the room light's energy table, with one revision; Stage 42: the images
  things emit by, with a revision of their own, and the view the scene was made at, the view now and
  whether it is moving, with the room's part of the screen), `cg_ui_zoom`, `cg_ui_pan`, `cg_ui_view`
  and `CG_KEY_VIEW` (the room's view, §13.1),
  `cg_ui_optics_compare` (a host's settled picture of the pass against the truth: `O4`).
- **The Godot host** (`native/hosts/godot`: `ChemLab`, a `Node2D`): it reads the bench file,
  forwards the mouse, calls a frame in `_process`, paints the draw list's first part in `_draw`,
  the optical pass by a compute shader over the screen (`native/hosts/godot/optics_compute.cpp`:
  the per-pixel source of §12.3 in a wrapper that binds the scene's buffers and the pixels' state),
  shown by a child `TextureRect`, and the list's second part on another child. The pass needs a
  `RenderingDevice` (Forward+ or Mobile); headless it is off and says why. Its budget a pixel is a
  property (`optics_budget`, 16). No game logic, and no GDScript in play.

**Status:** Stage 0 implements the build identity, error and log plumbing; Stage 1 the tables;
Stage 7 the lab and the session tools; Stage 9 the screen and the Godot host; Stage 10 the
optical pass.

## 15. Micro-view lens

**Full design.** A lens under the cursor shows a particle picture of the cell: a number of
particles per species that grows with the logarithm of its mole fraction, speed proportional to
temperature, solids on a vibrating lattice, liquids flocking, gases free; a reaction shows as
particles meeting and changing. The lens is an illustration driven by state, and changes nothing.

**Demo subset:** none. **Status:** specified; after the demo.

## 16. Substance identification

**Full design.** The player does not see composition directly. A sample is named by what has been
established about it: unknown, impure, or identified, by mole-fraction thresholds. Identification
propagates along known reactions and transfers. Instruments measure with stated uncertainty:
thermometer, manometer, balance, conductivity meter, pH meter, refractometer, spectrometer (the
spectrum probe of §12).

**Demo subset:** none; the debug panel shows true composition. **Status:** specified; after the demo.
The spectrometer is built as the spectral viewer (Stage 42, §13): it measures the light, exactly,
with no uncertainty stated yet, and identifies nothing. Stage 50 builds the balance, and readings by
instruments (§13, Readings): a thermometer, a pH meter and a vessel's marks, each with its resolution and
an error drawn from the bench's seed, and the readout that shows them and a label in place of what a
vessel holds. A sample is not yet named by what is established about it.

## 17. The demo

Three stages on one bench (`data/benches/demo.json`). The script of `data/sessions/demo.json`
plays them as a player would; the numbers below are what that run measures
(`chem_tool run data/sessions/demo.json`), not targets.

**Stage 1: gas from malachite.** The burner under the flask, the jar's 5 g of malachite tipped
in, the balloon on the mouth, the valve open. The powder decomposes from about 300 °C, green to
black; the balloon takes the flask's air, then CO₂ and water vapour. After 229 s less than 5 mg
of malachite is left: the balloon is taken off, which seals it, and handed in; the valve is
closed. *Measured:* the balloon holds 0.896 g of CO₂ (64.8% of its gas) in 756 mL, with 0.354 g
of water condensed inside. The other 0.099 g of CO₂ stayed in the flask or left through its open
mouth afterwards.

**Stage 2: copper sulfate solution.** Once the flask is below 30 °C, 50 mL of the 1 M sulfuric
acid is poured onto the oxide (about 45 mL would react it all), stirred, over a low flame. The
black solid is gone in 227 s and the liquid is blue.

**Stage 3: water and crystals.** The condenser on the flask, the beaker under its outlet, the
valve open. The solution boils; vapour condenses and runs into the beaker. With 12 g of water
left the valve is closed: with less, the boiling liquor would be saturated above the 93.2 °C
transition, and pale trihydrate would come out first (§9). As the flask cools the solution passes
saturation and blue pentahydrate crystals grow. The liquor is poured off into the waste beaker;
the beaker and the flask are handed in. *Measured (Stage 19):* 38.91 g of water in the beaker and
nothing else but air; 9.274 g of CuSO₄·5H₂O in the flask, in 1,002,347 crystals of 0.20 mm, 82% of
the copper. The flask's solids are 99.977% pentahydrate: the rest is the 2 mg of malachite that
never decomposed.

Heating the crystals too far, or boiling dry, turns them to the white anhydrous salt. Acid
beyond what the oxide needs stays in the liquor, and is the reason to pour it off.

**Done when** the outbox holds a sealed balloon containing CO₂, a beaker of pure water, and a
flask whose only solids and liquids are CuSO₄·5H₂O, with its measured mass, crystal count and
size reported, and the world's totals of every element and of energy are the same integers as at
the start. `lab: the demo session reproduces its golden record, and its results are what was
measured` asserts each of these.

**Status:** Stage 7: done headlessly, through the C API. Stage 9: playable in the Godot host,
in flat colours; `ui: the three stages of the demo, played with the pointer alone` plays it
through the screen. Stages 10 and 11: seen by light, refracted. Stage 12: checked end to end with
the final renderer, headless, through the screen and on the GPU, and made a tutorial (§13.2)
that teaches it step by step and checks each step (`docs/TDD_12_DEMO.md`); signed off by the user
on 2026-11-17.

## 18. Invariant catalogue

Each invariant is a named pure check over a step trace (`chem/invariants.hpp`: `check_<ID>`,
`check_all`), with a self-test proving it fires on a corrupted trace
(`native/tests/test_invariants.cpp`), and is swept over random worlds
(`native/tests/test_sweeps.cpp`). A violation's message starts with its ID.

### Tier 1: player-facing

- **UX1. Nothing appears or vanishes.** Whatever the player does, the world's total of each element
  and of energy is unchanged. **Tested as:** `C1`, `C2`, `C3`, `C4` on every step of
  `sweeps: conservation holds on every step of every random world`.
- **UX2. Results are measurements.** A reported quantity is a pure function of the state.
  **Tested as:** `R1`: the report is computed from the state alone (`Lab::report() const`), and
  the demo's results are asserted from it.
- **UX3. Speed does not change outcomes.** A session gives the same state at any time acceleration
  and frame rate. **Tested as:** `D1`, `lab: the same commands give the same state, however the
  steps are grouped and whether or not they are checked`.
- **UX4. Colour tells the truth.** The displayed colour of a medium is the reference colour of its
  composition and path length within the §12.2 threshold. **Tested as:** `O3`, and `UX4: a
  solution's colour is that of its concentration and of the path through it` (the reference
  renderer's truth against the 1 nm colour, at five concentrations and two chords), the
  renderer's frames settling on the truth, with `O4` holding the GPU's settled picture to it.
- **UX5. A refusal explains itself.** A refused action reports its reason and leaves the state
  untouched. **Tested as:** `L1`, `lab: a refused command says why and changes nothing` (19
  refusals).
- **UX6. Heat goes downhill.** Nothing warms above the hottest thing it touches without a reaction
  releasing heat. **Tested as:** `T1`, and the extremes of temperature on every step of
  `sweeps: heat flows downhill and entropy grows on every step of every random thermal world` (Stage 116, the user's
  approval: within what the energy integers resolve of a cell, a quantum an edge over its heat capacity: conduction is
  a network, and a speck of a billionth of a mole moves 4e-5 K a quantum).

- **UX8. Nothing on the bench changes at once** (Stage 526, §12.8; the user, 2026-12-15: "everything is visually
  smooth in a slow enough time scale"). Played slowly enough, every change of the scene is gradual, a hand's answer
  included. **Tested as:** `SM1`: `smooth: SM1 fires on a colour shown at once and on a ramp counted in frames, and
  passes a ramp of a millisecond and a vessel swept across the screen`; `chem_tool smooth` over an experiment played
  as a person plays it (the experiments are not yet held to it: §12.8's first findings are `docs/TDD_526_SMOOTH.md`'s).

### Tier 2: systemic

- **UX7. The demo is playable with the pointer alone.** Every action of §17 is a drag or a click.
  **Tested as:** `ui: the three stages of the demo, played with the pointer alone`.

The Stage column is where an invariant is implemented; every row is implemented.

| ID | Invariant | Kind | Stage |
|---|---|---|---|
| C1 | World total of each element is constant | exact | 1 |
| C2 | World mass is constant (follows from C1; summed independently, exactly, in 96 bits) | exact | 1 |
| C3 | World energy is constant | exact | 1 |
| C4 | World charge is constant | exact | 1 |
| W1 | A piston's work is its hand's alone (Stage 79; `chem/invariants.hpp`): each piston stands within its stops, its hand's force within its most (none when let go), and the energy along its work edge in the step is that force over its move, to a quantum. It fires on a hand past its most, a piston past its stops, a let-go hand with a force, and a quantum more along the edge than the work | exact | 79 |
| W2 | Work between cells is a sealed vessel's own (Stage 88; `chem/invariants.hpp`): a ledger entry marked work moves energy alone, along a column's edge, to or from a layer that stands at its vessel's pressure | exact | 88 |
| P3 | A column's heads rise down it (Stage 428; `chem/invariants.hpp`): each layer's head is none under nought and none under the head of the layer over it (the weight over a layer is more than any head above it) | a billionth | 428 |
| SD1 | A column settled in its field stands at its sedimentation equilibrium (Stage 444; `chem/invariants.hpp`; a convergence check on a world's state, M4's kind: the gates hold a settled column to it): between each two of its layers that hold liquid, for each liquid and each dissolved species with no charge, and each cation with each anion as a neutral pair, RT d ln a down the gap is its buoyant weight there, (M − v̄ ρ) a dz − P (v̄ₗ − v̄ᵤ) (Stage 452: P the two layers' mean head). It fires on a column spun from uniform before it has settled | a tolerance given, and 1e-3 J/mol | 444 |
| SD2 | A layer's profile is aged from its column's last mixing (Stage 444; `chem/invariants.hpp`): each column's top was last mixed no later than the step's end, and as it ends where the step stirred it or poured into it. It fires on a mixing in the future and on one left behind a stir | exact | 444 |
| CF1 | A held tube's field is its rotor's (Stage 468; `lab::centrifuge::check_CF1`, §13 centrifuge): as each step begins, each tube a centrifuge holds has its column's field (a₀, w₂) the swing-out rotor's at the step's mean ω² over the run's closed form (the exact integral of its piecewise linear speed's square): its bucket's angle the fixed point of g sin θ = ω² (r_tip − l_mid sin θ) cos θ, w₂ = ω² sin² θ, a₀ = g cos θ + ω² R sin θ at its contents' surface radius (Stage 508: solution and solids, not the solvent alone); a vessel held by none, or by a still rotor, g and none exactly. It fires on a tube left at g while its rotor turns, on a surface's field moved by a millionth, and on a gradient of another speed | 1e-9 relative (the angle read back through sin² θ near 90°), and (Stage 508) that read back's rounding, ω² r_tip 4.5e-16 / cos θ: a part in a million of g's at 1e5 × g | 468 |
| SD3 | A column's field's history is in its past (Stage 474; `chem/invariants.hpp`): each column's top's field last moved, and its held field was left, no later than the step's end; a held field is nought or more and its age nought or more. It fires on a field's move in the future and on a negative age | exact | 474 |
| FL1 | A column's solids lie at their bands (Stage 485; `chem/invariants.hpp`; a convergence check on a world's state, SD1's kind: the gates hold a column stratify has settled to it): each solid of a column's cell, with the cell under it holding liquid, lies in liquid and is lighter than the liquid under it (else it sinks through), and with the cell over it holding liquid as its own does, it is no lighter than that liquid (else it floats into it); the kernel's densities, a column whose lower liquid is the lighter (it overturns first) passed over. A layer split in halves (§6) sends its solids where they lie, the lower half taking those no lighter than its liquid. It fires on a bead set in a liquid lighter than it over a denser one, on one lighter than the liquid over it, and on one lying dry over liquid | exact | 485 |
| DR1 | A draw by height takes what is there (Stage 474; `lab::draw::check_DR1`, §13 `fill` at a height): each species drawn from each cell is of a cell the draw crosses, at most what it held, and none of a wall; a draw whose slab is the whole of a vessel's contents takes every quantum of its liquid, dissolved and sinking species. It fires on a draw that takes a quantum more than a cell held, on a wall taken, on a cell the draw does not cross, and on a whole draw that leaves a quantum | exact | 474 |
| P2 | A sealed vessel is at one pressure (Stage 88; `chem/invariants.hpp`): as a step ends, each of its layers that holds anything stands at its top's pressure (its head over that its chemistry's alone, Stage 428), within what the step's last equilibria moved after its last sizing (a hundredth of it, or 200 Pa) | 1 % or 200 Pa | 88 |
| F1 | A crossing between vessels is the closure's (Stage 89; `chem/invariants.hpp`): each crossing of a conduit in the step's trace runs from the higher of the two pressures it was solved at to the lower, at no more than its conduit's law passes there (recomputed from the conduit's pieces), for no longer than the step, moving the phase that stood at its port and carrying those amounts' enthalpy at the giver's temperature and pressure, to a quantum; and each ledger entry marked a crossing is one of them; (Stage 110) none runs along a gel's tube | 1e-9 of the law, a quantum of energy | 89 |
| Z1 | Gravity's work is the weight's fall (Stage 94; `chem/invariants.hpp`): what a cell takes along its edge from gravity's reservoir in a step is the sum of what its crossings were given, each its mass times `g` times the fall from its giver's surface to its taker's, to a quantum; and nothing but energy crosses gravity's edges. (Stage 98) And what fell through a lighter slug in a tube's wide bore: its mass times `g` times its fall, never upward; it fires on a row's weight changed and on a fall upward. (Stage 426) And a column's weight: what its process moved, its potential energy as the process began less as it ended, to a quantum, shared among its cells, each share the way the whole goes; it fires on a row's weight or energies changed, on shares that do not add to it, on a share against it, and on a cell given other than its share | exact (half a quantum a crossing) | 94 |
| Y1 | The surface's work is a liquid's end's pull over the volume moved (Stage 100; `chem/invariants.hpp`; Young and Laplace): each interface's move in the step's trace was given its pull times the volume moved by the surface's reservoir, to the slug it moved toward, to a quantum; the pull is no more than a liquid's end can have in its tube's bore (`4 σ / D` with the greatest surface tension a liquid has, mercury's, under 0.5 N/m); what each cell took along the surface's edge is what its interfaces' moves come to, and nothing but energy crosses it. With it F1's drive of an interface takes the pull. They fire on a row's surface work changed, on a pull of 4 kPa in a bore of 1 mm, on the surface's entry left out of the ledger, and (F1) on the pull left out of a move it alone drove | exact (half a quantum a move) | 100 |
| U1 | A pump moves its sweep and pays its compression (Stage 101; `chem/invariants.hpp`): each pump's row in the step's trace moved its giver's gas alone, no more than its sweep at the pressure it found over its least (`(P - P_least) S dt / R T`, a quantum of each gas beside), left its giver at no more than that pressure, carried those amounts' enthalpy at the giver's temperature, and took from the mains the isothermal compression from the pressure it left its giver at to its taker's over its efficiency (`n R T ln(P_b / P_left) / e`, nought where `P_b` is not over it); the ledger along its edge and its work edge is what it reported, and nothing moved along a pump's edge that it did not report. It fires on a row's work changed, on a sweep past its pressure's, on its giver left above what it found, on its enthalpy changed and on a row left out | exact (half a quantum of work) | 101 |
| WD1 | A wall's face moves its gas down its fraction from the wall's saturation (Stage 425; `chem/invariants.hpp`): each face's row in the step's trace (`Deposited`) moved one gas between its wall's cell and its gas's, made or taken as the wall's solid in the wall's cell (none of the gas left there); to the wall only where the gas's fraction, as the part began or as the face's relaxation left it, was over its saturation over the solid at the wall's temperature (the table's, at the gas's pressure), back only where it was under it and from a deposit the wall held; carrying its enthalpy at the giver's temperature; the ledger along its edge is what it reported, and no matter crossed a face it did not report (its heat is T1's). It fires on the wall read warmer, the direction turned, the amount or the enthalpy's temperature changed, a row left out and the gas left in the wall | sign-exact (1e-9 of the saturation) | 425 |
| L1 | A liquid among liquids is at its NRTL activity, or its hull's (Stage 108; Stage 99; `chem/invariants.hpp`): in a cell of liquids with nothing dissolved, each liquid's activity is its mole fraction times its NRTL γ, the table's pairs worked out apart from the model's sums (none: ideal), where the cell is one liquid; where it stands as two or more (its own composition's Gibbs energy over the plane its activities make), no liquid lies under that plane (Michelsen's stability test, by successive substitution from each of its liquids nearly pure: Σ W ≤ 1), the plane touches two of them, and no activity is over 1. It fires on a γ left out of a liquid's activity, and on NRTL's own activities for a mixture in the gap (water and cyclohexane held as one liquid). It found the first fit of the pairs with mercury wrong: NRTL's third liquid | 1e-9 relative; 1e-7 in Σ W | 108, 99 |
| L2 | Gibbs and Duhem (Stage 108; `chem/invariants.hpp`): between two compositions of a liquid mixture a step δ apart, Σ x_i d ln γ_i is nought to 10 δ²: every γ is a derivative of one excess Gibbs energy. It fires on Margules' two unequal constants | 10 δ² | 108 |
| Q1 | A solution's conductivity lies between nought and Kohlrausch's limit (Stage 65; `chem/invariants.hpp`): no less than nought and no more than the sum of its ions' limiting conductivities, what no atmosphere lowers; nought in a cell with no ion (water's own ions are always there with water). It fires on a reading past the limit, below nought, and one in a cell with no ion | exact | 65 |
| N1 | Electroneutrality (Stage 63; `chem/invariants.hpp`): no step changes a cell's charge. What moves between cells moves as neutral matter and every transform is balanced in charge, so a cell built neutral stays so. It fires on a lone ion carried from one cell to another, though the world's charge is constant. (Stage 110: a `conduct` entry moves charge between cells leg by leg, each half-reaction's ions in a liquid cell and each path's migrating ions; over the whole entry every cell's charge is unchanged, so N1 holds as it was.) | exact | 63 |
| C5 | Ledger closure: the step's primitive calls sum to its state change | exact | 1 |
| C6 | Every amount is non-negative | exact | 1 |
| C7 | A transfer runs along an open edge, between its two cells, and moves only phases the edge passes | exact | 1 |
| C8 | A transform's change is balanced in every element and in charge (Stage 110: a `conduct` entry's half-reactions, all together, balanced in every element and in charge: the electrons one electrode gives the other takes) | exact | 1 |
| C9 | (Stage 61) The world's totals are its start's, plus what was supplied, less what was retired: every element, the mass, the charge and the energy | exact | 61 |
| L0 | A refused primitive call leaves the state bit-identical | exact | 1 |
| T1 | Every process runs down its own driving force, as the cells were when it was applied: heat from the hotter cell to the colder (Stage 2; Stage 116: a conduction's heat, its network solved over the step and its entries marked `conducted`, holds the maximum principle instead: no cell of the run ends past the hottest or the coldest of its network and its reservoirs as the run began, within a quantum an edge and one a cell of the network over the cell's heat capacity and 1e-7 of the temperature); a reaction forward only while its affinity is positive, backward only while it is negative (Stage 3); gas only out of a rigid cell that is over-full or into one that is under-full (Stage 4); between cells sealed together, only from the higher pressure to the lower (Stage 28) (Stage 101: one gas's exchange at a mouth between them, reported in the step's exchanges, down its mole fraction, is E1's; a pump's moves are U1's); a cell settled by its solve (Stage 158: a transform of no one reaction, §4.3) to no less entropy than it had, within 1e-9 J/K and 4e-16 of the two entropies | sign-exact | 2–4, 28 |
| T2 | World entropy does not decrease: over the cells that changed, Σ(S_after − S_before), and what its columns, warmed, lifted of their own weight over their temperature (§6 Its weight, Stage 508), ≥ −(1e-9 J/K + 4e-16 · Σ\|S\|), the bound of the float64 rounding in the sum | tolerance | 2 |
| T3 | In a world with temperatures every cell has one: data for every species it holds, a positive heat capacity, T > 0. An empty cell (Stage 47: a column's spare layer) has none and holds no energy | exact | 2, 47 |
| P1 | Every cell is at its fast equilibria at the end of the step. For each reaction of the equilibrium law: nothing is left to go in the direction of its affinity (liquid absent: vapour at or below saturation), or the affinity is within what rounding leaves: R T Σ\|ν_i\| N (1/n_i + 1/n_gas) over the reaction's gases, n_i each one's quanta and n_gas the cell's (Stage 19: before, 2 N R T / n_gas, which a minor gas exceeds: the steam over a cold condenser drawing dry air), or N quanta of the reaction spend it (N = the table's species + 1, the quanta that moving gas rounds by), (Stage 175) or the direction has no more than N quanta left to go by, whatever its affinity (a film held at the activity model's edge is at a balance its affinities do not show: each reaction that would strengthen it keeps the affinity the edge holds; alum's dish, 31 uL at 19.995 mol/kg, kept 13 quanta of hydrogen ion for its hydroxide's dissolution, four of extent, at 21 kJ/mol, and was named); (Stage 160) an affinity under 1e-10 R T is none (a cell settled by its solve is at its balance to a part in 1e13 of an amount: felt only where every species of a reaction is over 2e12 quanta) | tolerance | 5, 19, 175 |
| V1 | An open rigid cell is exactly full: gas + solids and liquids = its volume, within the volume of one quantum of each gas species plus 1e-9 of the cell's; its solids and liquids over its volume, within its brim, with no gas (Stage 264). Under-full only where the trace marks it starved | tolerance | 4, 264 |
| V2 | No rigid cell holds more solids and liquids than its volume, at its own temperature (Stage 67); an open one, than its volume and its brim (Stage 264). In a world with a spill cell the excess liquid is there (Stage 8), or in the cell's own spill (Stage 264) | exact | 5, 8, 67, 264 |
| V3 | A rigid cell is marked sealed exactly when it has no path, along open gas edges, to an elastic cell, and a sealed one that holds gas leaves it room, so its pressure is defined (Stage 28; until then: no rigid cell is sealed); Stage 67: room at the temperature its energy holds, its liquids grown to it; Stage 88: its liquids give, so only what does not (its solids) can leave its gas no room; and a layer is marked at a sealed vessel's pressure exactly when its column's top is sealed | exact | 4, 28, 67, 88 |
| V4 | A tube's slugs fill it (Stage 95; `chem/invariants.hpp`): as a step ends, the volumes of a tube's cells come to the volume of its bore along its path, none below nought (a span that holds nothing is a void), each cell marked the tube's own | 1e-9 of the tube's volume | 95 |
| X1 | A solid has particles exactly when it is there: count > 0 where its amount is > 0, 0 where it is 0; nothing else has particles | exact | 6 |
| X2 | A cell that holds a dissolved species holds a liquid to hold it | exact | 6 |
| X3 | (Stage 256) No step carries a solution past the activity model's range (§8): a cell's ionic strength after a step is within 20, or no further past it than before, to a part in a million (`chem/invariants.hpp`). It fires on a film's water halved as a step ends, and not on a film past the range before and after alike | 1e-6 relative | 256 |
| X4 | (Stage 509) A solid's sizes come to it: where it has classes there are two at least, the widest first, their counts its particles and what they hold its amount | exact; 1e-9 | 509 |
| D1 | Batching invariance: N steps give the same digest however grouped into frames, and whether or not they are checked and traced | exact | 7 |
| D2 | Save, load, continue equals the uninterrupted run: the demo saved after every command (Stage 69; at six points until then), those in the middle of a step among them, reproduces its record to the next command, every invariant held; (Stage 202) and a lab whose metal fizzes in acid, its bubbles stirring its surface, copied and loaded mid-run goes on as it does, digest for digest (until then the save dropped the stirring and a loaded lab's first step went slower) | exact | 8, 202 |
| D3 | A world at rest is bit-identical, carried remainders included: thermal rest after 1e5 steps (Stage 2), chemical equilibrium after 5e4 (Stage 3) | exact | 2–3 |
| D4 | A session replay reproduces its record: the digest of the whole state after every command (`bench/sessions/demo.jsonl`; ctest `demo_session`). (Stage 147) Where a stage changes a digest, the record's readings say what moved: within each instrument's resolution, or beyond it (§13, A record's readings; `record: a reading moved within its resolution is told as within, one beyond it as beyond`, the self-test on a doctored record; ctest `session_record`) | exact; a reading by its resolution | 7 |
| D5 | (Stage 186) A journal replays to its marks (§13.9): every record a journal holds is reproduced by replaying it, each command's outcome, reason and digest, each run's ticks, each lab placed's, checkpoint's and mark's digest and save, unchecked and checked (`lab_tests.journal`: the demo's bench at two speeds; the cost play through the screen, on its thread and on a thread of the steps' own; an experiment chosen; ctest `chem_tool_replay`). Its self-test: a run a tick too long, a command with a digit changed, a refused command that would run, a mark's save, each found at its record; with a command's digest only now and then, found at the next, after the last that agreed | exact | 186 |
| D6 | (Stage 177) The lab's state is as declared (ctest `lab_state_declared`, `tools/check_lab_state.py` over `chem_tool state`): every member of an item's, a part's, a cell's, an edge's and the lab's own state is a declared field or named derived with what makes it again. Its self-test: a member added and declared nowhere, and a declaration taken away, are each found. A save made from the declarations loads to the same digest (D2). (Stage 181) The digest is made from the same declarations: a field declared digested is read by it, by construction | exact | 177, 181 |
| D7 | (Stage 196) A resumed screen continues as the one it was taken of (§13.9): a screen's resume point opened in another screen, or placed on one that runs, gives the same lab (digest and save), the same tutorial's view and the same screen's work, and frame for frame under the same gestures the same again (`lab_tests.resume`: the demo's tutorial two steps in, the notebook on its calculator, the room zoomed, played on two steps; a report's answers and their export). Its self-test: a resume point with when its tutorial's step began or the notebook's row changed is found by the comparison; one of another tutorial, of a report of another length or with a key its format does not hold, is refused and the screen left as it was | exact | 196 |
| D8 | (Stage 198) A lab written as a bench opens to it (§13, A bench written back): the same digest, the same save but for the notices' detector (what is news), the same bench written again, and both go on alike (`lab_tests.bench_of`: every bench of `data/benches`; the demo's arranged by four commands and stepped on; the free lab with supplies taken out and refused commands among them, stepped on; ctest `chem_tool_bench_out`). Its self-test: the arranged bench with its last command taken away opens to another digest | exact | 198 |
| D9 | (Stage 200) A screen replay reproduces its lab layer (§13.9): a journal a screen recorded, replayed through a screen of its own from its inputs and frames (the cut ones to the ticks they ran, every budget off, the wall clock its own), writes the recorded lab records line for line (commands, runs, labs placed, checkpoints, the mark); and so again after a seek back to any checkpoint (from the replay's copy of its lab there) and on (`lab_tests.screen_replay`: the cost play, threaded under a budget with frames of varied lengths, the experiments' list; ctest `chem_tool_replay`). Its self-test: the hand's inputs moved, a frame longer and a budget-cut frame's ticks changed are each found at the first lab record that differs | exact | 200 |
| D10 | (Stage 205) A submission verified by replay. Retired in Stage 231 with the submission (§13.9; `docs/TDD_231_COMMUNITY_PIVOT.md`) | retired | 205, 231 |
| D11 | (Stage 211) The class's analytics were a replay's. Retired in Stage 231 with the analytics (§13.9) | retired | 211, 231 |
| D12 | (Stage 214) A file's limits (a level's rules) hold while it is open and no longer (§13.10): a limited experiment chosen, then an unlimited one, leaves the screen as one that never saw the first, every limit at its default; the limited one chosen again is the same lab digest for digest (`lab_tests.limits`; self-test: a screen that kept a limit past its file is caught). (Its seed per student: retired in Stage 231) | exact | 214, 231 |
| D13 | (Stage 218) Watching a class's student was the analysis's moment. Retired in Stage 231 with the class panel (§13.9) | retired | 218, 231 |
| D14 | (Stage 220) A bench written as items opens to the lab it was written from (§13.11): the same items at the same squares, each holding the same (its temperature and every species' amount), and written as items again the same text (a fixed point); where only moves were folded, the same digest (a copy taken out is made after the bench's own tray and is in the ledger of what came out of supplies, where a bench makes its items before its tray); the author mode's file, opened, is the lab on its screen after every gesture (`lab_tests.author`: every bench of `data/benches` with its supplies taken and its items moved; copies taken into the hand and put down; the palette as a bench's supplies; a person-paced play of the author mode, `data/plays/author.json`). Its self-test: a fold that drops a `move` writes another text and opens to an item on another square. (Stage 227) The inspector's edits are the file's: after each, the file is the lab on the screen, the item's label, temperature and every species' amount as typed (`lab_tests.inspector`; a person-paced play, `data/plays/inspector.json`); an overfilling amount is refused and the file is as before. (Stage 230) An unknown's rolled value shown is the lab's: a range's within its low and high and the amount the opened lab holds, an alternative marked the one it holds; a range turned back is its middle (`lab_tests.unknowns`; `data/plays/unknowns.json`) | exact | 220, 227, 230 |
| D15 | (Stage 222) The class's figures were its students'. Retired in Stage 231 with the class's mistakes (§13.9); a procedure's edit distance is kept (`lab_tests.procedure`: a step dropped, added or changed, named) | retired | 222, 231 |
| D16 | (Stage 223) The trust page is the data's (§13.7): every experiment of the catalogue has a page, its six sections in order and each filled; every simplification on it touches one of the experiment's facts, and every one touching one is on it; every fact a simplification names is one the data knows, its ids unique; §20 is the data's table word for word (`lab_tests.trust`; ctests `simplifications_drift`, `chem_tool_trust`). Its self-test: a row's touch changed to a scene drops it from the pages it was on; a fact unknown to the data is named; §20 edited by hand fails the drift | exact | 223 |
| D17 | (Stage 229) A group was one bench. Retired in Stage 231 with the seeds per group and the merged notebook (§13.10) | retired | 229, 231 |
| D18 | (Stage 234) A recording is its play (§13.11): every name a tutorial's gesture uses, where it is on the screen, is the name found there (`name_at(locate(n))` locates where `n` does); every tutorial of the game, played while recorded, records its own gestures; every check proposed at a step's end is false as the step began and true as it ends; a recording kept plays back strictly to its end (`lab_tests.recorder`; `data/plays/recorder.json`) | exact | 234 |
| D19 | (Stage 237) A text panel edits text and order only (§13.11): every edit of a tutorial's title, a step's part, title, text or why, or a check's text leaves every step's gestures and conditions as they were, and a step moved or taken out moves or takes out its gestures and checks with it; the tutorial kept is the one edited, and "test" says what `verify` says of the same bench and tutorial (`lab_tests.text_panels`; `data/plays/text_panels.json`) | exact | 237 |
| D20 | (Stage 236) A level's identity is its files' (§13.12): the same bench and tutorial give the same identity, made again from a journal's screen work on any machine, and the one it recorded; a rule, the seed, an item or the tutorial changed gives another; a replay of a published level played says "the published challenge", of a kept copy "an edited copy of" its source, and of a level not in the viewer's catalogue "a level you do not have" (`lab_tests.level`). Its self-test: a journal whose bench had a rule taken out by hand, its recorded identity left, is not the published challenge and its recorded identity is said not to be its files' | exact | 236 |
| D21 | (Stage 240) What the report's, the results' and the goals' panels author is the file's (§13.11): every question, choice and results line made in them opens with its tutorial; every quantity the picker offers on a bench reads there (its expression evaluates); every truth and results quantity of the game's tutorials that names a single quantity is one the picker offers on its bench; a goal written by the outbox's editor in the author mode is the bench's own, and the screen's lab is its file opened (D14) (`lab_tests.report_goals`; `data/plays/report_goals.json`) | exact | 240 |
| D22 | (Stage 238) A rule set in the settings is the lab's and its journal's (§13.13): set in the free lab, the lab holds it (its view and save, `sensing` in its digest), the screen's bench takes it, and the journal replayed sets it again, digest for digest; in a published level the panel changes no rule and the level stays the published challenge (`lab_tests.settings`). Its self-test: a journal whose `rules` command was taken out by hand replays to another digest where `sensing` was set | exact | 238 |
| D23 | (Stage 243) A journal's summary is its journal's (§13.14): as a replay of it plays, its frames are the replay's, and where each level it names was left the replaying screen shows that level, of that identity, its tutorial at that state and step (`lab_tests.library`: a level played to its end, another begun, the free lab). The screen's work the library reads is written only beside a record the journal flushes already (a lab placed, the mark), so a journal kept before still replays. Its self-test: a summary with a level's outcome, its frames or a level's identity changed, and a journal whose last screen's work was edited by hand to say "complete", each found | exact | 243 |
| D24 | (Stage 245) A pack is its levels (§13.15): a pack made of levels reads back as those levels, each with the identity it was made from (its bench and tutorial the same files) and its `from`; made twice from the same files, the same bytes; every level a pack lists opens; a pack with a path outside it, an entry it lacks, a compressed entry or a level that does not open is refused whole, saying why; a pack's ids, named by it, meet none of the game's or another pack's (`lab_tests.packs`: every level of the game made into one pack and read back; `data/plays/packs.json`). Its self-test: a pack whose bench is changed after it was made reads back with another identity, and one missing a tutorial is refused | exact | 245 |
| D25 | (Stage 249) A run read for a comparison is its journal's (§13.16): each moment it kept is the lab a replay played straight from the journal's start to that moment's frame holds (its digest and its clock), the moments are in the order played, and each step's moment is at the frame its chapter begins (`lab_tests.compare`: the dilution played twice, one with a step of its own, each read from the checkpoint before its level and its copies thinned). Its self-test: a moment given another's lab, its clock moved by a tick, a step's moment a frame late, two moments out of order: each found | exact | 249 |
| D26 | (Stage 250) Two runs side by side are where their transport says (§13.17): in step by their steps, each at the frame its stretch maps the transport's time to (where they begin a step together, each at that step's frame); by their labs' clocks, each at the first frame from its level's start where its clock reaches the transport's, or where its level was left; and each screen's lab is the one a replay of its journal sought there holds (their digests), however it got there: sought ahead or back, played a frame at a time, the other way of keeping in step taken (`lab_tests.side_by_side`: the comparison's two runs of the dilution, one with a step of its own). Its self-test: a run a frame off where the transport says, in step and by clock, each found | exact | 250 |
| D28 | (Stage 262) The element tree is the screen's (§13.18): every element it lists is found by `Ui::locate` under its name at its rectangle, with a label; every name the screen shows is in it; Tab and the arrows reach every element; an element pressed by the keyboard does what a click at its centre does, digest for digest and to the screen's next state (`lab_tests.a11y`: on the free lab, a bench of every kind, the list, its panels and the library; a tutorial played to its end by keys alone, `data/plays/keyboard.json`). Its self-test: a tree with an element's rectangle moved, a name left out, or a press sent elsewhere, each found | exact | 262 |
| D29 | (Stage 273) A colour named is the colour drawn (§13.18): once the reader has settled on a thing, its L*a*b* is within the eye metric's visible difference (§12.2, `EYE_VISIBLE`) of the disc's truth (the probe's truth, O19, through the observer under the room's light), and its name is the truth's, or where the truth lies nearer than that difference to another name's border, that name; every centroid of the list is named by its own name (the source's own conditions); a slider stepped by the arrows comes to the value one stop on, as a click there does (`lab_tests.a11y_colour`). Its self-test: a reader aimed beside the thing, a list with two names swapped, a step sent to the wrong value, each found | eye metric | 273 |
| D30 | (Stage 278) Every drag has a twin and every control a key (§13.18): on every bench, every item's and handle's press area holds a 24-pixel square about its centre where no nearer centre takes the press; Tab from each square reaches every control of its item; a line drawn by two clicks, and a plunger moved by the arrows, leave the lab as the drag that does the same does, digest for digest (`lab_tests.a11y_twins`). Its self-test: a press area left at 12 pixels, a control left out of a square's Tab, a click's line ended a square off, each found | exact | 278 |
| D31 | (Stage 288) A colour beyond its name is the liquid's (§13.18): on every bench, a vessel's absorbance curve in the readout, its peak's words, its lightness and its absorbance at a wavelength (as a monitor senses them) are Beer and Lambert's for what its liquid holds across its path at the middle of what it holds, and the lightness the L* of daylight through it; every experiment's tutorial played by keys alone reaches its end (`lab_tests.a11y_spectra`, `verify_keys.*`). Its self-test: a curve read across a path a centimetre off, a peak a nanometre off, a twin that presses a pointer, each found | exact | 288 |
| D32 | (Stage 300) A pair's clocks are one and its input one (§13.20): after every command and every run of a lab with an ideal lab, the ideal lab's clock is the real lab's, tick for tick, and the ideal lab was given every command the real lab was but a wait, `shadow` and one addressed to one lab (`lab::check_D32`; its self-test a pair whose ideal lab ran alone, and one given a command alone) | exact | 300 |
| D34 | (Stage 332) Each reason's share adds up (§13.7 Each reason's share): for each measured item of each experiment of `data/shares.json`, its shares and the method's own add to its real value (`f(∅)`, to a millionth of its largest term); each knob of its reasons is named once, a player's, a group's, a subject or untouched, and is a knob of the catalogue; each experiment has a player for each share (`lab::shares::check_D34`; ctest `shares_drift`; its self-test a share changed, and a knob named twice) | exact | 332 |
| A1 | (Stage 205) Each writer is its format's (§13.9): a lab report written as HTML has its tags closed in order, its attributes quoted and `&` only as an entity; as LaTeX, its braces and environments balance, no special is bare and a table's rows have its columns; as Markdown, every table row has its header's columns (`lab_tests.report_doc`, `lab_tests.lab_report`: a document of every block holding every special; Beer and Lambert's experiment followed through; the cost play). A zip reads back to its entries, each CRC-32 checked (`lab_tests.zip`). (Stage 206) As Word, the package is whole: every part well-formed XML, every part of a content type and every override's part there, every relationship's target a part, an embedded workbook the same; its body holds each heading's, cell's and item's text, and each chart's cached numbers and its workbook's are the plot's points (`lab_tests.report_docx`). Its self-test: each special left unescaped in turn is found; a zip with a byte changed or an entry compressed is refused; a Word part with a bare `&`, a relationship to a missing part, a part of no content type, a chart's cached point changed, a workbook broken: each found. (The LaTeX and the Word are checked by their structure: neither TeX nor Word runs in a gate) | exact | 205, 206 |
| M1 | Shifting `Hf` by a per-element constant leaves `T` and `n` trajectories unchanged | metamorphic | 3 |
| M2 | Doubling every extensive quantity leaves intensive trajectories unchanged | metamorphic | 3 |
| M3 | Halving the step halves the error (first order), within 25% | convergence | 3 |
| M4 | (Stage 116, 117; the user's contract, "converged") A session played in guided steps (§3, The step's length) reads as at short steps: every converge scenario (`data/converge/`), after each command, what an instrument reads of each vessel within its resolution (or the model's own spread at short steps) of its run at 1/120 s; the gate holds a set of them (`converge` cases), `chem_tool converge SESSION 1/120 0` every one. It fires on a guide whose limits are a hundredfold. (Stage 173, `docs/TDD_173_CONVERGED_AT_100X.md`) The same is measured, not held, of every experiment: ten seconds from each of its points at the 100x step's cap against short steps and their own spread (`chem_tool pace --converge`, `tools/converge_survey.py`); a stage that changes the guide shows that table before and after | convergence | 116–117, 173 |
| K1 | Table-derived values agree with literature within stated tolerances. Stage 2: water's heat of vaporisation at 25 °C. Stage 3: malachite's decomposition is endothermic and becomes spontaneous between 25 and 127 °C. Stage 5: water's saturation pressure within 2% and heat of vaporisation within 0.6% of NIST from 25 to 100 °C; boiling point within 0.5 K. Stage 6: copper sulfate's solubility within 1.5% of the handbook from 0 to 100 °C (the dissolved salt's two numbers were fitted to those five points); water's ebullioscopic constant within 3%. Stage 19: the solubility within 3% of the handbook from 0 to 100 °C (three numbers fitted to the eleven points from 0 to 90 °C); copper sulfate's mean activity coefficient at saturation (1.41 mol/kg, 25 °C) within 4% of the two measurements; the acid's osmotic coefficient and water activity within 2% of Staples to 5 mol/kg; the pentahydrate giving way to the trihydrate under its saturated solution within 3 K of the measured 95.9 °C; the acid lowering the salt's solubility; a neutral solute's ebullioscopic constant still within 3% | data oracle | 2–6, 19 |
| R1 | Reports are pure functions of state | exact | 7 |
| L1 | A refused command leaves the lab as it was, apart from the at most one step that takes it to a step boundary | exact | 7 |
| O1 | Transmittance is within [0, 1]: in the renderer's scene every optical depth is at least 0, every reflectance within [0, 1], every line has a width | exact | 10 |
| O2 | No wavelength of a pixel (each nanometre from 380 to 780, the spectra's own points; Stage 40) comes out brighter than the brightest of the backdrop, what is drawn on it, the room in front and the room's white, and what the scene's bodies emit there (a glowing solid's or a lamp's light where it is seen, glowing gas's for each pixel of the longest path through it, a flame's field's its most column; Stage 22: emission is in the pass; Stage 313: and what each gives off by heat, Planck's law at its temperature or its parts' hottest) | exact | 10, 22, 40, 313 |
| O3 | Random spectra of every shape (§12.2's test set, 1,500, deterministic) are shown within the eye's threshold: settled, none visible and a mean of at most 0.25; the first frame after a change, at most 1 in 200 visible. It fires on batches of 2 points | tolerance | 10 |
| O4 | The GPU's settled picture of the optical pass is the truth: wherever a body covers at least a fiftieth of a pixel, no pixel is visibly different (eye metric above 8). It needs a GPU, so it is checked by `make screenshots`, not by the commit gate. (Open: none to twelve pixels a picture of 28,000 to 73,000 are visibly off once settled; `docs/TDD_37_RIGHT.md`, `docs/TDD_42_VIEWER.md`. Stage 442: those that stand are recorded, a count a shot, `bench/o4/screenshots.json`, and a run fails on a shot with more, `tools/o4_record.py`) | tolerance | 10 |
| O5 | Where every index is 1, refraction changes nothing: each pixel's light is the average of its straight rays, with nothing reflected, at a rim too, where some miss the vessel (Stage 20: until then, its centre's ray, exactly); it fires on water's own index | tolerance (0.002 of the room's white against the truth's rays; 0.0002 against the straight path in the vessel's middle half) | 11, 20 |
| O6 | Fresnel conserves light: at each surface what is reflected, what gets through and (at a metal) what is absorbed sum to what arrives, for a complex index too (Stage 78); so in a room as bright in front as behind, clear glass and water change nothing; and no wavelength comes out brighter than the brightest of the wall, its drawn shapes and the room in front (`check_O2`) | tolerance (the scene's float32 radiances) | 11, 78 |
| O7 | A uniform wall seen through any clear geometry is the wall's radiance: with absorption and reflection turned off, every pixel a body covers shows the wall's radiance (the radiance theorem). It fires on a renderer that weights the wall by the area its rays land on | tolerance (float32) | 20 |
| O8 | A thin line keeps its light: what a line drawn on the wall adds to a row of pixels seen through a vessel, summed, is what its rays bring (its radiance step, times what each ray's path lets through, over the width of screen whose rays land on it: wider where the glass magnifies), wherever it lands; the ends of the line's image are found by halving, on rays traced exactly. It fires on centre sampling, which loses a line between two pixels' centres or counts it whole. Through two layers likewise (Stage 21); a line seen only in the rims of what is held, where rays part ways within a pixel, keeps its light to 3%. The check's own rays are found wherever a landing moves more than a twentieth of a pixel between two of them: through two vessels an image can be far thinner than any even step | tolerance (1% of the line's light) | 20–21 |
| O9 | The pass's rays are the truth's (Stage 29: the pass traces a pixel's rays itself). The tracer of the per-pixel source and the truth's own tracer, one method written twice on the same surfaces, land a ray from any place of the screen at the same place of the wall, having met the same bodies with the same passing and the same chords: to a millionth of a pixel of the screen (on the wall, that times how fast the landing moves there) for all but one ray in fifty, and to a thousandth for every ray that goes the same way; a ray its vessel magnifies between a pixel's two sides, where that reads no slope (guided round a glass and the crushed ice in it, Stage 530), to a millionth by the truth's own ray started that far to a side; rays the two send different ways (a ray that grazes a surface) are fewer than one in a hundred. It fires on a tracer whose glass bends the light as another wavelength's | tolerance | 29 |
| O10 | A pixel's four nodes speak for each stretch of the spectrum it is read in (Stage 29: a pixel's rays are traced at four wavelengths of a stretch, and its bands read the cubic through them; where the ray traced between them is not where the cubic puts it, the stretch is halved). Where a pixel's middle ray goes one way at a stretch's four nodes, the cubic puts the ray at the wavelengths between where the ray traced there lands (to the sweep's tolerance, 0.02 of a pixel of the screen, and a hundredth of how far the landing sweeps along the stretch), passing as much through as much liquid, for all but one ray in fifty and to twenty times that for every ray; fewer than one in a hundred go another way between nodes that agree. It holds through a prism as through a vessel, and fires on a reading that never halves a stretch | tolerance | 29 |
| O11 | A pixel's parts make it whole (Stage 29). However a pixel is cut to be read (in four where its rays part or do not land straight, at where they part, along the spectrum where its middle ray's way changes), what it is read from adds up to all of it, once, over the whole spectrum. With it, O7 is held over bands of the light as the pass reads them, not at single wavelengths alone: found so, the two sides of a cut were read at different wavelengths, and a sliver between them not at all. It fires on a reading that loses a millionth of a pixel | exact (1e-9) | 29 |
| O12 | A kept beam is the beam (Stage 33). A pixel's beams are traced when its shape key moves (the shape tags of the bodies over it and of those its rays can reach behind them) and read from its record while it is the same. Every pixel whose record is for what it looks through now holds, value for value, the beams traced afresh, at every frame of scripted play (a vessel carried, turned and poured by hand, stirred); and the picture is, value for value, the picture with nothing kept and with each pixel's own corners. A record stands through a change of what lies in a vessel where the change is on rows of the screen its rays do not pass (each body's content tag, now and at the scene before, and the rows between which they differ; each ray the rows between which it met such a body): held frame after frame while a bottle pours into a flask and a flask is stirred. (Stage 248) A beam whose rays part keeps its corner rays' rows and every correction's ray's, taken in as they are traced, and is held as one whose rays go one way (taken as traced: its history starts again, the picture as it was); the rows kept hold at least the rows its rays pass now. It fires where a liquid's level is moved under the same tags, and where a record's rows are said narrower than its rays'. (Stage 518) A beam stands too while nothing moved where its rays flew, though the places of what they may reach did: held at every move of a vessel carried across a bench of others; what is kept of their flights holds at least what its rays fly now, and it fires where they are said to have flown nowhere. (Stage 281) A record is for what the pixel looks through while its beams' guards hold too (the tags of the lights of the bodies their legs brought as light); held through Le Chatelier's tubes in their bath, played on, and where every body's colour changes alone; it fires where those tags are left as they were | exact | 33, 248, 281, 518 |
| O13 | A frame's rays are bounded (Stage 33). No pixel follows more than 96 rays in a frame (its beam's middle, and a correction a band of the most a frame reads, each cut at its lines); a bench left alone comes to follow none; through the play a frame's rays stay under what each mark's did. What a frame costs on the GPU is the rays it follows: with this the cost is held where no GPU runs. It fires on a bound a beam alone passes | exact (a count) | 33 |
| O14 | (Not used: the number was set aside in Stage 33's plan for the corrections' mean, which was never built as a check) | — | — |
| O15 | The pass's rays in single precision are its rays in double (Stage 33). The tracer of a shape's surfaces, the same text the GPU runs, compiled with a float's arithmetic and the GPU's tolerances: over every body that bends, rays across it straight in and aslant, fewer than one in two hundred go another way, and of the rest all but one in a hundred leave within a thousandth of a centimetre and of a heading of where they leave in double. It fires on another glass. (Stage 96) Over a shape made from a path: the rays over its box that meet it in either arithmetic (a tube is a twentieth of its box as seen); it fires on a tracer begun a hundredth of a centimetre aside | tolerance | 33 |
| O16 | The pass in single precision is the pass (Stage 35). The whole per-pixel source, the same text the GPU runs, compiled with a float's arithmetic, the GPU's tolerances and the scene's numbers as the GPU is sent them, and stepped frame by frame beside itself in double until neither asks for more: over the pixels bodies cover, the colours the two come to are a mean of under 1 apart on the eye metric, and fewer than one pixel in two hundred visibly apart (a pixel whose rays are chaotic is another draw in each). It fires on another picture. What it found: `docs/TDD_35_ONE.md` | tolerance | 35 |
| O17 | A screen emits what its picture says (Stage 42). Over samples of every screen of a scene, from a ray's point to many of its pixels, on it and over its edges, at three wavelengths, what the pass reads of it (from each row's running sums) is what its pixels' subpixels give, read one by one from its weights by the truth, to a float's precision (1e-4); O1 holds its channels no less than nothing, its weights within [0, 1] and its sums its pixels', and O2 bounds it by its channels full. It fires on sums a pixel along, and on two channels swapped | tolerance (float32) | 42 |
| O18 | The view is a similarity (Stage 42; Stage 109: a point whose first reflection reads the wall past the view's screen is left out, as a ray landing there). At points 0.47 into the layout's pixels about a vessel of liquid, at three wavelengths, a ray through the view's place of a point (at 4×) brings what a ray through the point brings laid out, but for one in a hundred that graze a surface; of the rays the view lands on its own screen (past it, its wall is the far wall's mean: §20). It fires on a view whose wall stands as far behind as at 1×. (Stage 255) At a scale below 1 (a side screen's pass at 0.5): a pass pixel whose n × n pixels of the screen each bring one light (0.47 into each) brings it, an edge finer than the pass's pixels left out; at least half its pixels so whole. It fires on a pass whose wall stands as far behind as at the screen's own pixels. (Stage 294) At the view's edge: a vessel of liquid there (at 2× and 4×), its rays landing past the view's part of the screen, on the screen, bring what they bring laid out; it fires where they read the screen's own wall | tolerance (0.002 of a ray's light) | 42, 255, 294 |
| O19 | The probe settles to its disc (Stage 42). A spectral viewer's probe that has read every nanometre N times holds, at each of five, a mean within four standard errors (and 1e-4) of the disc's truth: the uniform integral over the disc by the truth's own tracer, on a polar grid of rings of equal area; across a part's edge, in a flame, through water and at a vessel's rim. It fires on sampling the centre alone, the disc's square, points crowded to its middle (by radius, not its square root), and on a disc moved without starting again | tolerance (statistical) | 42 |
| O20 | A view's change resamples, then settles once (Stage 42). A tenth closer, carried from the settled anchor: at least 90% of the pixels of bodies keep their history at the first frame; those nothing bends read at most a quarter of a fresh start's points over three frames; at no frame are more of them visibly off the settled picture than a fresh start's; settled it is a fresh start's picture (1 in 200 visibly apart at most); and while the view moves the scene is not made again. It fires on a prior given the scene's whole key, which reads no estimate again (it keeps a tinted picture) | tolerance | 42 |
| O21 | The thermal radiance theorem (Stage 46): in a room at one temperature, every body and the room at it, every pixel's long-wave reading is the room's signal, 1, at every point, through any geometry (refraction, reflection, absorption, a flame) and through a sensor's mapping: to 1e-12 in double and 1e-5 in single precision. It fires on glass that emits nothing, and on emission `1 − a` that forgets what is reflected | tolerance | 46 |
| O22 | Kirchhoff per layer and per traced ray (Stage 46): at θ = 1 what a layer passes, turns away and emits sum to 1; a traced ray's turned, passed and absorbed shares sum to 1. It fires on emission times 0.9, and on `1 − pass` taken as reflection through absorbing glass | 1e-12 | 46 |
| O23 | The long-wave light's table is its integral (Stage 46): its whole is the closed-form series of the band's Planck integral at the room's temperature, and a camera's temperature from a signal round-trips to a millikelvin from 230 to 2500 K at any emissivity from 0.1 to 1. It fires on a table built a kelvin off | 1 mK; 1e-9 | 46 |
| O24 | The long-wave range changes nothing in the visible (Stage 46): with every body below 500 K, the visible picture with the range present is the picture without it, bit for bit. It fires on a visible θ that is not exactly zero below 500 K | exact | 46 |
| O25 | A sensor's pixel is its truth (Stage 46): a settled pixel over a sensor's screen is within 8 on the eye metric of the front's filter times the palette of the temperature from its sensor pixel's band signal (the truth's own tracer, integrated over the band) plus the front's own light. It fires on a frame a pixel off, a continuation read in the visible, the palette applied per point rather than to the mean, and a key without what lies beyond | 8 (eye metric) | 46 |
| O26 | A camera's search finds every pixel's hottest and coldest (Stage 48): a step at a time (every second sensor pixel, each a 2 × 2 square of them, at 8 bands; then the 3 × 3 squares about the four hottest and coldest at 16; its centre's spot), the hottest and coldest within 0.05 K of brute force over every sensor pixel at 16 bands, a one-pixel hot stream too. It fires on the first pass alone, which misses the stream's own pixel | 0.05 K | 48 |
| O27 | (Reserved for the stage of clear surfaces' branches, after Stage 78; built on branch `reflection-branches-wip`.) A reflection is a branch, fairly drawn: a pass ray with a given branch seed takes, at each surface, the branch the truth's Fresnel weights choose for the same uniform (the same events, reflected or through, in the same order); and over 4,096 seeds the share of rays turned back at a surface is its `R` within four binomial standard errors. It fires on a roulette that compares against `T` instead of `R`, and on a seed that changes from frame to frame inside a kept beam | exact (branches); 4 σ (shares) | — |
| O28 | A mirror shows its image (Stage 78): a level surface of liquid mercury seen aslant shows the room's ruled cells at their mirrored places, each cell's edge where the truth's reflected ray puts it to a pixel, at the reflectance of mercury's measured index. It fires on a reflection read in the unmirrored direction | 1 px; tolerance (float32) | 78 |
| O29 | A ray goes through what stands in a body (Stage 83): straight along a diameter of a test tube of copper sulfate solution standing at the axis of a beaker of water, a ray passes the product of the eight surfaces' normal Fresnel transmittances by each pair of media there (air and glass, glass and water, water and glass, glass and solution, and back), each body its own four, and the tube's solution and the beaker's water each take their own chord, the inner diameter of each less what stands in it, in the pass's tracer and in the truth's. It fires on a body standing in another traced with air around it, and on a chord of the outer one's liquid counted inside the inner one | 1e-6 (pass), 1e-7 of a chord (a body's rectangle is the scene's in single precision) | 83 |
| O30 | A bent cylinder's closed forms (Stage 96), in the truth's tracer and the pass's. (a) A piece's frame: a ray through a straight tube lying along any direction in space is the same ray, turned with it, through the tube upright: where it leaves, what it passes, its chords. (b) A tube seen across: a ray in the plane across a straight tube of water, a distance b from its axis, keeps `n r sin i = b` at each of its four circles (Bouguer), so it is turned through twice the sum of `asin(b / (n_out r)) - asin(b / (n_in r))` over the outer and the inner circle, and along a diameter it passes the four normal Fresnel transmittances and the water's absorption over the bore. (c) A turn: a ray in the plane of an arc through its centre meets the four surfaces of its crossing head on (the same product), and so does a ray along the arc's axis through the bore's middle; a ray past the arc's sweep meets nothing. (d) An interface: along a straight tube's axis from air into water a ray passes `1 - ((n - 1) / (n + 1))^2` there, and a ray aslant in the bore leaves the interface at Snell's angle. It fires on a normal left in the piece's frame, on a ring of a torus read about the shape's axis and not its own, and on an interface read with the wall's glass on one side | 1e-9 (truth), 1e-6 (pass) | 96 |
| O31 | A path's shape is closed (Stage 96; `trace::tube`). Along any ray through a tube made from any path (random runs and fillets, in space), no surface is met from a medium it does not bound, and none with one medium on both its sides (rays bent by real indices, from every side, each aimed at a place taken evenly along the tube's centre-line); and what straight rays across its box go through of its inside comes to the bore's section times the path's length, of its glass to the wall's section times it (Pappus). It fires on a piece turned a degree off its neighbour's tangent (a gap between them), on an arc swept short, and on a bore that is not its surfaces' | exact (the media), three standard errors of the rays' mean (the volumes) | 96 |
| O32 | A vessel's strata, each its own medium (Stage 127), in the truth's tracer and the pass's. (a) A boundary bends: a ray going down a beaker of dodecane over water, aslant, leaves the boundary at Snell's angle by the two liquids' indices and has passed what Fresnel leaves by them. (b) A stratum's own lens: a ray across the beaker a distance b from its axis keeps `n r sin i = b` (Bouguer) with the index of the stratum at its height, so its chord in the liquid is `2 sqrt(r² - (b / n)²)`, another over the boundary than under it. (c) A mirror under a liquid: a ray going down through water onto mercury under it is turned back with `((n1 - n2)² + k²) / ((n1 + n2)² + k²)` head on, n1 water's, its chord in the water twice its depth; and a ray across the beaker at the mercury's height is turned back at the glass by glass against mercury, its chord in the liquid nought. It fires on strata read with their mean index (the layers not said to stand apart); the reflectance it holds both tracers to is 0.05 under the one from air | 1e-9 (truth), 1e-5 (pass) | 127 |
| O33 | (Reserved for Stage 170's routes, re-colouring from stored geometry: built on branch `stage-170`, not landed.) | | 170 |
| O34 | The frame's ray budget is held to what a frame costs (Stage 187; `lab::check_governor`). On a GPU whose frame costs a fixed part and a part in proportion to the rays' budget, run from the ceiling: (a) where the floor's budget keeps the target (a refresh at 120 Hz, a tenth over), nine frames in ten keep it once it has settled; (b) its mean budget is at least six tenths of the most that keeps the target, its ceiling where that does (it does not starve the pass); (c) the budget stays within its floor (15,000 points) and its ceiling, and a frame its CPU's part explains (that part over the target, the GPU's under it) lowers nothing. The same under a load heavy one frame in two or three and light between, whatever the budget (Stage 216: a zoomed bath re-coloured at each lab step). (Stage 293) Where the CPU's part is over the target, the target in (a) and (b) is that part; and (d) a steady load whose rays cost something and whose ceiling misses: its mean frame within a quarter of the frame at the most budget that keeps the target, the floor's where none does (the stood tubes seen close, measured: 28 ms + 0.155 ms a thousand points, the scene 10 ms). (Stage 303) (e) After a heavy spell whatever the budget that ends by itself (the room's view come to rest, measured: five frames of 26 to 44 ms, then 13 at a CPU's 10), its mean budget over the next 60 frames is at least eight tenths of the most that keeps the load that follows. (Stage 496) (f) A view come closer (a load grown two and a half times, every pixel asking, after one that kept the whole budget): its first 24 frames are under 0.85 of what they are from the whole budget, and a light bench's budget is whole again within 120 frames. (Stage 511) (g) Frames whose pixels ask little leave the budget where it was: the next view's first 24 frames are under 0.6 of what they are where it was raised unasked; and a cut made in a view's last arriving frames is not judged by the settling after it (the settling's mean frame under 0.9 of what it is judged across the two). It fires on a governor that raises at every frame it keeps (frames missed two in three), on one that lowers for a CPU's frame, on one that counts misses only in a row under a load that misses every other frame, on Stage 187's rule (a CPU's part over the target lowers nothing) under the tubes, and on one that credits a cut with the frames' own fall after the view's rest | exact (the budget's bounds), a tenth of the frames (the target), a quarter (the mean frame), two tenths (after a spell) | 187, 216, 293, 303, 496, 511 |
| O35 | The wall under a kept beam is the wall (Stage 201; `lab::check_O35`). At every pixel whose kept beam is held (re-coloured, nothing traced), the fixed estimate read with the walls its record keeps is, value for value, the estimate with every wall found afresh: through a change of colour alone (no wall found again) and a change of the light's energy table (the walls written again for the new steps). It fires on a wall changed in a record and on walls kept for other steps taken for those read now | exact | 201 |
| O36 | A lean step is the full step (Stage 201; `lab::check_O36`). Frames whose beams' pixels are stepped first by the lean pass, and in full where it missed, are, pixel for pixel, state and colour, value for value, the frames stepped in full alone: settled, at a change of colour alone, at a change of the light, and through a play in motion. With the kept beams' parts read apart on both sides (Stage 407), the same, value for value. It fires on a lean pass whose stub for the wall under a beam does not say the step missed | exact | 201 |
| O37 | A kept beam's parts read apart are its parts read in place (Stage 221; `lab::check_O37`). Frames whose kept beams' band parts are put apart, read a part at a time and summed in a finish are, pixel for pixel, state and colour, the frames read with the parts in place, to a relative 1e-12 (Stage 473: its colour shown to a millionth, its bubbles at the display's phase turning a tap's rounding at a bubble's edge into more): settled, at a change of colour alone, and through a play in motion, with the lean pass first. It fires on parts read apart without their corrections' rays. (Stage 352) Frames that read parts apart read no correction in place (the GPU's full passes have no corrections' tracing of their own): a beam kept this frame is read apart from its record too, and a part that cannot be put apart has no correction, so the frames through the play read so are the frames read in place only where none is lost | 1e-12 relative (colour shown 1e-6) | 221, 352, 473 |
| O38 | Every body is seen while the pass compiles (Stage 349; `lab::check_O38`, §12.7 "Seen while compiling"). With the host's passes over the bodies read by their own rays ready or not (without groups, with them), where a rectangle's are not, by its groups as the host's pass decides it (every rectangle then left to the screen's pass, where clear glass shows nothing), every body with a rectangle has a command of its own painted flat over the pass, and where they all are ready none is: on every bench, with every combination of the two ready or not, and at every fifth frame of a person-paced play that fills, carries, pours into (a stream standing in a flask: a group) and stirs a flask. And with no pass at all, every body composed is painted flat. It fires on a rectangle's body left unpainted and on bodies painted over passes that are ready | exact | 349 |
| O39 | A gradient bends a ray as the ray equation does (Stage 460; §12.3 "A gradient bends light"). In a liquid whose n² is linear in the level the truth's ray goes along its parabola, r(τ) = o + p τ + (B/4) up τ², its along-level momentum kept, and turns back at the height where n is that momentum, within the sag of a chord; through a step of index it passes or is turned back as Snell's law has it. A graded column's level ray is bent toward its denser liquid, the per-pixel source's ray the truth's. It fires on a way taken as its chord's, and on the column read as not graded | 1e-9 cm (the parabola), 2e-3 cm (the turn), 1e-6 (pass and truth) | 460 |
| O40 | The level of the rays' limits is held to the frame (Stage 484; §12.3 "Lifted while the frame holds"; `lab::check_detail`). On a GPU whose frame at each level costs a fixed part and its rays' part times the level's own factor, handed out in whole refreshes or not, run from level 0, over two minutes of frames and judged after the first half minute of the last load: (a) where level 0 keeps the target (a refresh at 120 Hz, a tenth over; the CPU's part where that is longer), nine frames in ten keep it; (b) the mean level is within half a level of the highest that keeps it; (c) no more than two lifts are made there (a steady load is not tried again and again); (d) the level stays in its range. A load that changes on the way (a view zoomed into, one zoomed out of) is judged on what follows the change, and a host's own slow frame now and then (one in 36, a refresh more) changes none of it. (e) (Stage 521; `lab::check_lifts`) Run with the rays' governor on a GPU that also pays for what a lift asks (its pixels traced again in turns, then their corrections under the budget), the mean level comes to no more than half a level under the highest that keeps the target with corrections at the rays' least budget, nor over the highest whose settled frames keep it, and the lifts' own frames are within 1.3 of the target on the mean, no more than 24 in a row a quarter over it where level 0 keeps it. **Self-test:** fires on a Detail that judges a lift by the frames that trace it, on one that waits for a budget with no answer, on one that tries a failed lift again at once (156 lifts), on one that never lifts (level 0 where the picture with none keeps the target), and on one that keeps its level under a load come by itself (level 4 where only level 0 keeps it). |
| O41 | A step not taken was no step (Stage 495; §12.3 "A frame's work under one budget"; `lab::check_O41`). Frames whose idle steps are skipped (a pixel's content as it was, what it asks under a batch at the budget's scale, the frame not its tile's turn, no batch come since its last step), stepped through the same scenes as frames with every step taken, are those frames pixel for pixel and value for value (history, estimate, what is asked, what is shown): settling under a budget a fifth of what is asked, through a change of colour, and through a play carried, poured and stirred. **Self-test:** fires on steps skipped whether a batch came since the pixel's last step or not (what it asks is from before the batch) | exact | 495 |
| O42 | What waits its turn is coloured in time and within the budget (Stage 495; §12.3; `lab::check_O42`). With changed pixels coloured again in turns, after every frame: no pixel has waited the longest stride's eight frames; and where the stride for the count kept before the frame is under the longest, the pixels coloured are within half as much again of the budget's room and an eighth of those the stride had no room for (and four tiles' pixels), in the first frame of a change too, of which the count kept knew nothing (Stage 534). So too the pixels whose own record's rays moved, traced again, 4,096 a frame their room (Stage 537). At rest none waits within eight frames, and every pixel's estimate is the one it has with no turns. **Self-test:** fires on turns that never move on (a pixel waits eight frames); on the stride by the count kept alone (a change after a quiet time coloured in one frame) | exact (the wait, the estimates); 1.5 of the room | 495, 534, 537 |
| O43 | What is drawn held is near what is there (Stage 496; §12.3 "Drawn as it was until it moves visibly"; `lab::check_O43`). A scene composed again and again with its colours and its liquids' surfaces held, against one composed afresh from the same room and bodies: every body's colours move the cube root of the light through its width by a 200th at most at every wavelength, every other row of its sets (its glass, its glow) the same to the bit, its liquid's index within what moves a ray's landing by a quarter of a pixel (Stage 537), and every part of its liquid's surface, and of a bed seen through (Stage 536), lies within a 16th of a pixel; over a drift of 1,200 steps, at each. A scene that asks for nothing held is the fresh one to the bit. **Self-test:** fires on a colour a tenth stronger, on a level a millilitre higher, on a bed 0.07 of a pixel off and on an index twice as far as it may stand | a 200th; a 16th of a pixel; a quarter for a ray's landing | 496, 536, 537 |
| O44 | A pixel has one kept record (Stage 511; §12.3 "A pixel has one kept record"; `test_kept_tiles.cpp`). Over random rectangles coming, going and moving, on screens of even and odd size: every pixel a rectangle lies over has a record no other pixel has, within the pool, or is counted among those with none; a rectangle that grows moves no other pixel's record; and the shader's tile is the table's. **Self-test:** fires on a table made of other rectangles | exact | 511 |
| O45 | No pixel shows less than no light (Stage 517; §12.3 "The wall is a table", "A pixel has one kept record"; `lab::check_O45`). Every pixel whose history has 64 points or more has no part of its light, X, Y or Z, under -0.05 of the room's white (a few rays' mean may overshoot; a colour off the display's range is allowed, its light is not negative). Held by `study pass` at every mark of every play, over a strip of the glass seams of three tubes in a bath at 6x pixel by pixel (ctest `pass_limits`), and by the Godot host at every picture a play takes, from the GPU's own history. **Self-test:** fires on one settled pixel of a colour no light has, and on a value that is no number | -0.05 of white | 517 |
| O47 | What an open panel hides is stepped by no pass, and nothing else is left out (Stage 549; §12.3 "What a panel hides is not drawn"; `test_covers.cpp`). Over random rectangles and boxes: no pixel in a box is in a rectangle, and every other is stepped by the rectangle that stepped it, its body's and its group's. On the screen: each panel's box is in the scene of the frame it opens in and in none from the frame it shuts in, and lies under a box painted opaque over the pass | exact | 549 |
| SM1 | Nothing on the bench changes at once (Stage 526; §12.8; `lab::check_SM1`, `lab/smooth.hpp`; R-SMOOTH-1). A play is walked frame by frame; a frame that moves the picture by much (more than 4 samples of a tile of 32 pixels, each by more than 4 on the eye metric and as far outside what the other picture shows about it) is played again from before it in halves, the tiles that moved most first, to a tick of the lab's clock; a frame of a tick that still moves it by much, by the truth's reading, is a change at once, but where it shows a cause `data/smooth.json` declares. Frames like one found, with no act of the hand between, are counted with it (Stage 529). A frame whose halving spends its budget is neither held nor broken, and fails the check as unresolved. **Self-test:** fires on a colour shown at once and on a ramp three frames long at any frame's length; passes a ramp of a millisecond and a vessel swept across the screen; a declared cause is reported as excluded | 4 on the eye metric, 4 samples of a tile | 526 |
| H1 | What lies in a vessel adds up (Stage 30; `lab/contents.hpp`): the inside under the liquid's surface, less the powder in the part of the pile under it and less the vortex, holds the liquid (Stage 165: with what its surface's edge adds, `surface::band`; Stage 215: upright, the glass under the edge's foot, the column from the foot to the middle and the edge's band); the sediment's flat section and its pile hold the powder's bulk. At any turn, for any vessel | 1e-6 of the vessel | 30 |
| B1 | A vessel's bubbles lie in its liquid: they end from its floor to its surface, their extinction and holdup are no less than nothing and the holdup under one, and the heat its steam bubbles take is no more than its floor took (Stage 45) | exact | 45 |
| L1 | A vessel's column holds together: the layers in use are one run under its top (each side's, Stage 112) (nothing under an empty layer), its top is no larger than the vessel, and the column holds no more than fits in it, each layer's at its temperature (Stage 47; 67) | exact | 47, 67 |
| L2 | A vessel split side by side is a left and a right column under its one top, every layer of each on its column's side at its share, the two shares the whole; neither side holds more than its share of the vessel while the other holds anything; a side edge joins two layers of one vessel on its two sides (Stage 112) | exact | 112 |
| H3 | A liquid's surface does not jump (Stage 165; `lab/surface.hpp`, `lab/contents.hpp`; R-LIQ-8). As a vessel fills, a hundredth of its volume at a step, where its surface stands at its middle and at its edge and how far it reaches each move by no more than half again what a level surface's moves and a little (0.01 cm, 0.02 cm, 0.04 cm and a hundredth of its reach); a pool comes to its floor's end and goes over to the level surface with no step (Stage 215: upright, one surface whose foot slides along the glass, as a round-bottomed flask, a test tube and a beaker fill from a drop: each step within half again what a level surface's middle and its cut's half width move, and a little); as a vessel turns, 0.004 rad at a step, each end's edge moves by under 0.02 cm. For water, mercury and a liquid that spreads | as stated | 165 |
| H2 | A pile is no steeper than the angle of repose and stands on its flat section; a vortex is no wider than the liquid's surface and no deeper than the liquid under its middle (Stage 30) | exact | 30 |
| G1 | Every control of the lab is as its last setting left it, a rig's or the player's (§13.3): a vessel's stirring, a burner's valve | exact | 13 |
| G2 | Every part's signal is its own condition while its inputs, as they were at the end of the step before, let it; an alarm sends none | exact | 13 |
| G3 | A controller's level is within 0 and 1, and 0 while its inputs do not let it or it is untuned; its signal is its level above 0 | exact | 26 |
| G4 | A control following a controller by PWM is on, over each whole period, for the steps the level at the period's start gives (its share of the period, rounded to a whole step) | exact | 26 |
| E1 | A gas exchanged at an open mouth moves only down its mole fraction's difference (Stage 50; `chem/invariants.hpp`): along an open edge that exchanges gas (by diffusion or, Stage 111, by buoyancy) and joins the two cells, no further than to equal fractions; every other gas transfer still bulk flow (T1). It fires on a gas moved against its fraction, a move a thousand times what equalises, and an exchange along an edge that does not exchange | exact | 50 |
| J1 | A circuit's step is whole (Stage 110; `chem/invariants.hpp`): each `conduct` entry's legs are its cells' changes; each electrode's half-reaction is balanced in its elements and carries the charge of its electrons; at every metal node of the circuit the electrons in are the electrons out (Kirchhoff's current law, in whole quanta); each liquid cell's charge in is its charge out; each leg runs along an open edge of the circuit's own (an electrode's contact, a side, column or tube edge between its liquid cells, or its supplies' and loads' edges) | exact | 110 |
| J2 | A circuit runs downhill (Stage 110): each interface's extent has the sign of its electrochemical affinity, A + nF(V_metal − φ_solution), as the cells were when the step began; each ionic segment's charge goes the way of its potential's fall less its diffusion potential; every passive element (a lead, a meter, a resistor, an LED) takes energy (V Q ≥ 0); only a supply takes work from the mains | exact (Stage 155: a segment's ions against its current past two quanta and the electrons of the circuit's interfaces together, its spanning tree's rounding) | 110 |
| J3 | A circuit's current is its law's (Stage 110): each interface's the Butler–Volmer law capped by its limiting current (§9) recomputed from its data and its recorded overpotential, each segment's its potential's fall less its diffusion potential over its resistance recomputed from the conductivity and the geometry, each ion's share of a segment's charge its transport number in the cell it leaves, every node's currents summing to nought; within the rounding of whole quanta and the solve's tolerance | tolerance (Stage 155: a monovalent ion within two wholes where a divalent one takes part: it closes the odd unit) | 110 |
| J4 | A circuit's energy is its work and its heats (Stage 110): the mains gives each supply's V Q (Stage 139: held to it) and the room takes each load's V Q, to a quantum a leg; each liquid cell takes, besides the enthalpy of what it gained and lost, its interfaces' η Q and reversible heat and its share of each segment's I² R dt | tolerance | 110, 139 |
| K0 | A part held off moves nothing (Stage 266, §4.7): no ledger entry a step's process made (`LedgerEntry::process`) crosses an edge that process is held off along (the edge's bit or either end's), changes a cell it is held off in (a transform, a resize), or runs a circuit's leg through one; the settling's mask holds its equilibria alone. It fires on a heat transfer along an edge, or into a cell, held off for heat, and on a transform in a cell held off for the process that made it; not on another process's bit, nor on an entry made outside the step's parts | exact | 266 |
| I1 | A reading is its truth within its stated error (Stage 50; `lab/instruments.hpp`): every vessel's thermometer, pH meter and (Stage 65) conductivity meter within its accuracy and half its resolution of the truth; its marks within their error of the liquid's volume and half a mark; every balance's display within its linearity and half its readability of its load's conventional mass less its tare. It fires on an offset drawn past its accuracy, and on a reading rounded to the wrong resolution | the instrument's error | 50 |
| S1 | No NaN or infinity in any output | exact | 2 |

Full-model additions (§6): mechanical equilibrium at rest, booked work equals `∫P dV`.

## 19. Performance budget

- 120 frames a second at 1920×1080 on the machine it is measured on (the user's decision, Stage 33): a frame
  of 8.3 ms, of it the lab's steps no more than their budget (3 ms; Stage 36, §13.1). Until Stage 33: 60.
  With a second core (Stage 164, §13.1) the steps are on a thread of their own beside the frame: the 3 ms, and
  to 6.2 ms of it while the screen does not wait for its lab.
- **A checked step within the budget** (Stage 113, `docs/TDD_113_CHECKED_STEP.md`): the screen checks every invariant
  on a frame's first step (Stage 36), so that step's check is paid every frame; a check that costs the whole budget
  holds the clock to a step a frame, slower than real time at every speed (the user's report: Le Chatelier's bench,
  3.4 ms a checked step). P1 asks of each fast equilibrium first whether it can go at all, and makes a cell's mixtures
  once, for those that can (held by `test_checked.cpp`: a checked step at most eight unchecked ones; Le Chatelier's
  bench 0.7 ms checked, 0.17 unchecked).
- Simulation: one step under 5 µs for the demo's world, so 600× acceleration costs under 3 ms per
  frame. Measured by `chem_tool study` (Stage 2: 0.27 µs for one cell and a reservoir; Stage 3:
  0.43 µs for one cell, two reservoirs and the reaction table; Stage 4: 0.67 µs for a flask, a
  balloon and two reservoirs; Stage 5: 2.5 µs for the distillation's four cells and three
  reservoirs; trace built, checks off).
- **Measured** (`chem_tool bench data/sessions/demo.json`): the whole demo. Stage 7: eight cells
  and three reservoirs, 4.5 µs a step. Stage 8: the gas tree cached per topology and a cell's
  thermal state derived once, 3.8 µs; with the tray, the bursting check and overflow added,
  4.1 µs: 4050 times real time, 2.5 ms a frame at 600 steps a frame. The time is in the phase
  equilibria themselves (the logarithms of each affinity).
- Rendering: the optical pass under 2 ms on an integrated GPU. **Measured** (Stage 11, `make
  screenshots`, Apple M3 Pro, 1920×1080, refraction on, as the slope of the frame time over extra
  passes, each with its barrier; three runs): a settled pass about 0.1 ms, within the measurement's
  noise; a pass in which every covered pixel's history starts at once (66,726 pixels, the fixed
  estimate and 64 points each) 0.93 to 0.98 ms. Stage 10 recorded 1.9 and 11 ms: its runs' whole
  frames took 70 ms against about 3 ms since, so the machine was busy with something else then, and
  those numbers are withdrawn. The first fixed-band pass was 0.21 ms.
- **Stage 19:**
  - Electrolytes cost the demo 6.67 µs a step, against 4.27 µs on the same machine before: 4.0 ms
    a frame at 600 steps a frame.
  - The time is the boiling equilibrium's search through Pitzer's excess, and the three more
    crystallisations.
- **Stage 20** (`make pass-cost`, Apple M3 Pro, 1920×1080; a restarting pass read between 8 and
  24 extra passes, since 2 and 6 sat under a display refresh and read cheap passes as free):
  - A pass in which every history starts again: 1.77 ms, against 1.07 ms before the stage by the
    same protocol. Accepted by the user: it is the worst frame only. A settled pass: 0.001 ms.
  - What is over the old cost is the rims: six pixels each side of a vessel read in four parts.
    With one part a pixel everywhere the pass is 1.04 ms; with no bodies, 0.53 ms.
  - A vessel's map: about 3,000 rays, 0.6 ms on the CPU, once. A prism's, while it is turned:
    3 to 6 ms a frame.
- **Stage 21** (`make screenshots`, the same machine and protocol; with a vessel held, one pass
  against two):
  - Nothing held: a restarting pass 1.54 ms (1.77 before the stage: the general reading is no
    longer in the pass over the screen); a settled pass nothing a frame could show.
  - A 250 mL vessel held over another, every history starting again (as while it is carried):
    7.2 ms a pass; held still, nothing. On the CPU, following its rays: 1.4 ms a frame (about
    11,000 rays) while it is carried across two standing vessels.
  - What it cost on the way: a ray followed in the pass for every band, the GPU's fence timed
    out; followed once a pixel at four wavelengths, 344 ms; the same with nothing but arithmetic
    in a band's loop, still too slow to time; followed on the CPU and read as a table, 14 ms; a
    stack's pixel starting with 16 points, 9.9; its bodies read once a band, 6.9. On this GPU
    the code of per-ray arrays runs a hundred times below its arithmetic.
- **Stage 33, Stage 35** (`make pass-cost`, Apple M3 Pro, 1920×1080, a 120 Hz display; a play,
  `data/plays/cost.json`, timed mark by mark; the renderer that traces a pixel's own rays, the only
  one from Stage 35, so the figures of Stages 20 and 21 above are of a renderer that is gone):
  - A frame, the median of each mark: settled 8.4 ms, a vessel carried 8.4, poured by hand 8.4,
    at rest after 8.3, stirred 8.4: the display's rate. The worst single frames, 15 to 24 ms, are
    those in which the simulation steps while a stream runs or a vortex forms. Ten frames in which
    every history starts again: 19 ms each.
  - Before Stage 33 the same reading took 42 ms a frame carrying a vessel, 69 pouring and 97 with
    every history starting again; the maps' renderer on this play, 15 ms carrying and 144 pouring.
  - A pour by hand at 600 times real time: 1.4 to 2.6 ms of a frame on the CPU (100 to 135 before:
    the liquid's level searched at every step).
  - The measurements, and what each mechanism gave: `docs/TDD_33_FAST.md`.
- **Stage 36** (`chem_tool study speed`: the screen's frame on the CPU, scene by scene, at 1×, 60× and 600×,
  and at 600× under the host's budget of 3 ms; `docs/TDD_36_SPEED.md`). At 600× with no budget, before
  the stage and after: the bench still 0.7 ms a frame; decomposing 0.9; dissolving stirred 2.1 (its
  worst 8.6) and 2.0 (3.6); with three monitors and a controller 11 (its worst 1.2 s, a controller's
  trial) and 3.4 (4.3); boiling into the condenser 2.0; a vessel of water and sediment poured by hand
  2.8 and 0.55; the same stirred 140 (its worst 9.7 s) and 4.7. Under the budget every scene's frame
  is 3 ms of steps and the scene composed (under 1 ms), and every one keeps 600× but the monitored
  dissolving (553×) and the stirred pour, which keeps 600× over its frames but has single steps of up
  to 18 ms while it pours. `make pass-cost`'s play runs on at 600× (its mark `fast`): 8.3 ms a frame,
  the worst 13.4. At 1× the frames of the lab's steps while a vessel is stirred or poured into run to 18
  and 23 ms (open: `docs/TDD_36_SPEED.md`).
- **Stage 39** (`docs/TDD_39_TRIAL.md`): a controller's trial runs beside the lab, two of its seconds a
  step (2.3 ms); with the three monitors and a controller under the budget the worst frame is 4.9 ms
  (54 ms with the trial in one step). The budget sizes its second piece from what the first step cost
  (it ran eight at once: the stirred pour's 18 ms frames were eight of its 2.2 ms steps); that scene's
  worst frame under the budget is 6.0 ms.

- **Stage 42** (`make pass-cost PLAY=data/plays/viewer.json`, Apple M3 Pro, 1920×1080, a machine busy with
  another stage's builds; `docs/TDD_42_VIEWER.md`):
  - A probe's ray costs 0.16 to 0.46 µs on the CPU (on a part, in a flame, through water): its 2 ms a
    frame read about ten sweeps of every nanometre, and a probe settles in about three seconds.
  - A frame with the viewer on the bench and its probe carried: 8.3 ms, as with it still (26 ms until the
    panel's drive was worked out once a colour). The scene the probes read is made again whenever a probe
    moves: about 4 ms of the CPU.
  - While the view moves a frame costs what a settled one does (nothing is traced). The first frame of a
    view at rest where a screen fills the room's part starts every pixel's history again (its subpixels'
    stripes have moved under them): 250 ms on the GPU, the frames after 8 ms; elsewhere 40 to 60 ms
    (Open: `docs/TDD_42_VIEWER.md`).
- **Stage 311** (`make census`, Apple M3 Pro, 1920×1080; `docs/TDD_311_CENSUS.md`): every experiment with a tutorial
  opened from the menu and played by a person (a play's `person` step, chem-play/1: the open tutorial played by
  `verify`'s pupil at a person's pace on the play's own frames, each frame "acting" or "waiting"), up to 120 s, the
  governor on. Of 785,302 frames 34 % are over 8.33 ms and 27 % past the governor's 9.17; 21 of 74 experiments keep
  90 % of their frames within it. The scene composed is 3.1 ms of a frame (4 to 12 in eight experiments, where the
  CPU's part alone is over); elsewhere the frames over are the GPU's, work the rays' budget does not reach.
- **Stage 312** (`make compose-study`; `docs/TDD_312_COMPOSED_ONCE.md`): the scene is composed without making again
  what did not change, the same to the bit: what lies in each vessel, its widest and its level kept or their searches
  replayed, a long run's hash kept with its bytes, the images made once; the colour a screen reader is told (Stage 273)
  read within its millisecond a frame and at rest once it has settled. In the eight experiments the census found
  CPU-bound, composing a frame is 0.85 to 2.0 ms on the mean, from 5.1 to 8.4 (ksp 8.4 → 1.9).
- **Cost by what a cell holds** (Stage 525, `docs/TDD_525_COST_BY_WHAT_IS_HELD.md`). A step costs what its cells hold, not
  what the species table knows. A cell stores only the species it has, each loop over a cell walks those, and a reaction is
  asked only where a species it cannot go without is held. The order is the table's, so the bits are the same. At ten times
  the species and the reactions a step costs 1.07 to 1.15 times as much (2.8 to 4.2 before), and composing a frame the same.
  Held by ctest `table_cost`: at most 1.25 and 1.05 times, in instructions.
## 20. Declared simplifications of the demo

(Written from `data/simplifications.json` by `tools/simplifications.py --write`: edit the data, where each row also says what it is about and which experiments it touches; Stage 223, an experiment's trust page.)

| Simplification | Size of the error |
|---|---|
| Liquids that do not mix (Stage 99): τ held at every temperature, so a pair's solubilities are its 25 C ones; a salt does not change what one liquid dissolves of another (the flash reads the liquids alone); what is dissolved does not cross a boundary; a stirrer stirs each liquid in itself and makes no drops of one in the other; in a tube such liquids stay in the order they came; dodecane mixes ideally with ethanol and with acetone; a cell's surface tension is its liquids' mean by volume | Water dissolves as much oil hot as cold; iodine cannot be extracted from water into an oil; a stirred beaker of oil and water shows two clear layers, never a cloudy emulsion; mercury over water in a wide tube would not fall through it (Stage 102) |
| The picture of liquids that do not mix (Stage 99; Stage 127: each stratum its own index, mercury under water a mirror, §12.3): layers that mix are one medium whose index runs through its bands (Stage 460: n² linear in each half of a band, by the colour's shares; a ray bent along its parabola in chords, 24 a shape at most, then straight); a ray's way in the liquid is coloured by the band where the pixel looks, at that height (Stage 455: a band's colour linear about its middle, its slope its neighbours' differences limited, so a gradient the column has resolved is drawn graded, a step it holds a step, a column's ends flat); a boundary is flat, with no meniscus; four strata a vessel at most, a split vessel's its left side's (its bands too: the right side's gradient bends as the left's); two liquids in one layer before they part bend by the clear ones' mean, a metal among them taking light by its extinction (4πk/λ); a tube's liquids bend by one index | Ethanol laid on water shows no reflection where they meet, only their gradient's bending; a ray slanting or bent through a graded column takes the colour of the height its pixel looks at for all its way; a ray bent past 24 chords in one vessel goes on straight; a thick layer beside a thin step the column holds is drawn flat to it, though its true profile reaches into it; a ray that goes down from clear oil into a blue solution and back shows the oil's colour for all its way; mercury's top under water is level, not domed, and wets the glass; a fifth liquid would bend as the fourth; for a step or two after mercury is poured into water the liquid is dark all through; water against mercury in one tube meet with no interface to a ray (Stage 102) |
| A solution's index (Stage 460, §12.3): Lorentz and Lorenz, its liquids' (n² − 1)/(n² + 2) by their share of its volume and each solute's molar refraction a mole over its volume, additive at every concentration; the refractions the D line's at infinite dilution, at 25 C (Heydweiller's ions at 18 C; copper's fitted to its sulfate at a few tenths molar), each running across the visible as water's (n² − 1)/(n² + 2) does; in the long wave a solution is water; a solute with no refraction found (HSO₄⁻, HCO₃⁻, the phosphates, MnO₄⁻, S₂O₃²⁻, the complexes) is left out, its volume too; the index is not a temperature's | Strong salt water's index is a little off its measured: sodium chloride's rise within about 1 %, copper sulfate's too, potassium nitrate's 3 to 7 % over; a coloured solution's index near its absorption band runs smooth where a real one swings; a bisulfate or permanganate solution bends light as water does; a warm solution bends as a cool one |
| Flexible tubing (Stage 98): drawn as glass tubing is (silicone's index is 1.41 for glass's 1.47); a nozzle's own bore (2 mm over 1 cm) is not in its law; it hangs as two straight legs and a bend, or along the floor, not as a chain's curve; it does not stretch, and comes off where it would have to | The hose a little brighter-edged than silicone; a syringe's water into its hose a little too easily; its shape a V where a chain's is a curve; a syringe moved 30 cm off loses its hose |
| Glass tubing on the bench (Stage 97): the core's tube keeps the path as laid in the bench's plane, whatever layer the picture draws it in; a tubing is held where it was laid, as by a clamp; what closes a mouth is tight about a tubing whatever it is; a tubing's glass takes and gives no heat; what runs out of an open end lies in the room's air cell | A bridge's slant is in the picture's length, not the tube's (the drawn tube up to half again as long as the tube that flows); a slug keeps its temperature but for what it gives along the tube; a spill wets nothing and dries into the room's air |
| A liquid's end in a tube (Stage 100): a meniscus is a cap of a sphere whatever the bore (right under a capillary length across, 2.7 mm for water; in a wider tube it flattens and pulls less); one angle of contact a liquid, its equilibrium one at 25 C, on glass whatever the tube is said to be made of; no hysteresis (mercury's advancing angle is 147° and its receding one 122°: NASA CR-54708); the same angle at every temperature (mercury's rises 6.5° to 150 C); what is dissolved does not change a liquid's tension; no step between two liquids; a vessel's own liquid lies level, with no meniscus at its wall | A wide tube's water stands a little too high (a bore of 12 mm: 2.4 mm, where a flattened meniscus gives about half); a real thread of mercury sticks and jumps as it falls back; soapy water climbs as high as clean; a burette's reading has no meniscus to read the bottom of |
| A fine tube's picture (Stage 100): a bore under a pixel across (0.5 mm is 0.6 of one) is drawn as the truth has it once its liquid stands; while its thread's end moves, every pixel across it is traced again at each frame (its rays part, so its record holds for no change of what lies in the tube) and shows its fixed estimate alone, which has neither the glass's shade nor the thread (`docs/TDD_100_LIQUID_IN_GLASS.md`, Open) | A thread of water in a 0.5 mm tube is not seen while it climbs or runs out (five seconds after its beaker is taken away), and is there again when it stands; its readout says where it is throughout |
| A thermometer of mercury in glass (Stage 100): its glass's expansion is one number, the mean from 20 to 300 °C, the same at every temperature; the stem's bore does not grow; the stem's glass holds no heat of its own (the bulb's does); it has no chamber at its top; its divisions are not drawn | Its even scale reads 49.84 at 50 °C, the mercury's own bend, where a real one's error there is by its glass's bend as well; 0.03 °C at mid-scale for the bore; its thread answers a change about its stem in a twentieth of a second, where a real stem takes a minute |
| A thermometer's picture (Stage 100): a metal in a tube is not drawn as one (a tube's slugs are media that light crosses: the thread of mercury is not seen, in the truth as in the pass), and a vessel whose liquid is a metal, standing in another vessel's liquid, is not traced (a test tube of mercury in a beaker of water is not seen either: the truth and the pass alike); both are Stage 102's, whose columns of mercury need them (`docs/TDD_100_LIQUID_IN_GLASS.md`, Open) | A mercury thermometer shows its glass and, on the bench, its bulb; its thread is read from its readout, not seen; stood in a bath its bulb is not seen |
| The room's pressure (Stage 101): one for a world, fixed for its life; a liquid's density and compressibility are taken as its room's (measured at one atmosphere); the air's properties (a wall's convection, a flame's) stay at one atmosphere; a balloon and the tray are held at the room's pressure wherever they are (in a bell jar too) | A barometer reads one pressure all day; water at 70 kPa is 1.4e-5 too large; a wall loses heat to thinner air as to air at sea level; a balloon in a pumped jar does not swell |
| Columns of mercury (Stage 102): a column settles without swinging (no inertia); a tube's picture takes its largest liquid's medium alone; the instruments start in balance | A manometer jolted does not oscillate about its rest; water over mercury in one tube is drawn as one medium; a column let fall from rest over the air under it, all in one upright leg, stalls the solver (docs/TDD_102_COLUMNS.md, Open) |
| A tube as drawn (Stage 96): an interface flat and across the bore, no meniscus; a droplet riding in a gas and a bubble in a liquid not drawn; the pass keeps one chord of a tube a ray and reads its colour where the tube is nearest the pixel as seen; a tube's liquids bend light by one index, the item's liquid's; one bore and one wall a tube, of glass; a bridge between layers is found by its place on the screen and a depth about its plane | Within a bore's length of an interface a ray shows one slug's colour, not both; where a tube lies over itself on the screen (a bridge seen end on) the nearer length's colour; water and mercury in one tube would meet with no interface to a ray (Stage 102); a ray bent far by what stands in front of a bridge may pass it by |
| Every open cell at 1 atm; balloon is a slack membrane; gas between connected cells flows at once (infinite conductance); a sealed cell's solids and liquids are incompressible, their Gibbs energy `G0(T) + V(T) (P - P_atm)` (Stage 67: their enthalpy depends on the pressure only through their expansion); solids do not expand, and a solute's volume grows with the solvent's | Ignores about 2 J of elastic energy against 2.35 kJ of reaction heat; a sealed cell opened is at 1 atm within the step, its gas mixed as one (the gas left in a real vessel cools more, the gas let out less) |
| No gravitational energy for what falls through the room (a pour's stream, a drop, a rivulet: kinematic); a column's in its own process alone (Stage 426), and what joins vessels (Stage 94) | About 0.2 J per pour, not taken from the stream's fall into the liquid's heat |
| A column's potential energy booked over its own process alone (Stage 426): what a reaction, a heating or a sizing at its pressure does to its heights between two of those is not | Under a microjoule a step in a beaker (a millionth of a kelvin); a cell's gas has no weight in it |
| A layer's head (Stage 428) is in what its chemistry stands at alone (a gas's activity, a condensed species' potential): its energy, its entropy and its volume stand at its top's pressure, and its head is weighed as a step begins and before its settling, not as each process moves the column | A layer's volume squeezed by its head, k rho g h: under a millionth at 1 g, a ten-thousandth in a 5 cm tube at 4,000 g; its enthalpy's V (1 - alpha T) dp a few millijoules a litre at 1 g; a head a step stale, a few pascals in a pour |
| What is dissolved drifts in a field (Stage 444) each species down its own total potential at its own diffusion coefficient (Fick's diagonal, Nernst and Planck's for ions): the cross terms between species (Maxwell and Stefan's) are neglected; between a split vessel's sides and along a tube's slugs its activity alone drives it | Where it rests is exact (each species' total potential, its activity included); how fast it gets there, in a concentrated salt or a mixed liquid, some tens of percent |
| A column's exchange of what is dissolved and its liquids that mix is one backward Euler step (Stage 452): each gap's drift, each layer's volume and temperature and the column's geometry as the step begins, read again at its end twice at most where the step moves far; a split vessel's sides and a tube's slugs exchange explicitly, each gap capped half the way to its rest (Stage 444) | First order in the step: a mode faster than the step lands on its rest at once, its way there not followed (at the game's speeds a layer's own relaxation); the salt's mean height at steps ten times a layer's dz²/D within 7 % of Mason and Weaver's early, 3 % late |
| A layer's profile (Stage 444) is Mason and Weaver's: ideal within the layer, the layer closed at its ends, uniform from its column's last mixing (a stir, a pour landing, an overturn), in the field at its middle and at its mean diffusion coefficient (Stokes and Einstein's for a liquid) | Under a step's worth (a thousandth of its mass share) from its top to its floor, or the layer splits; what crosses its ends between layers is read from the layers' means, not the profile's ends |
| A profile keeps its field (Stage 474): a column holds the field its profiles formed in now and one before it, the stronger by its field times its age (to 1e6 s), faded by e^(-t/1e6 s); the profile held fades at its slowest mode's rate in the field now; a field that moves by under a hundredth is the same field | A rotor run up and down several times holds the strongest of its runs, not their sum; the held profile's higher modes fade faster than the first's (its shape at the ends rounds sooner): under a tenth of its contrast once a fifth of the slowest time has passed |
| A pipette's draw by height (Stage 474) takes a slab of the vessel's contents centred on its tip, each layer's share of it by its profile there, its sinking solids by the cloud's and the bed's shares; the liquid around the slab closes over it unmixed, and its layer's profile stays as it was | A real tip draws a sphere's worth, not a slab, and stirs what is about it a little: a strong gradient's draw reads its mean over a few mm more |
| An Abbe refractometer (Stage 474) reads its drops' liquid at its prisms' 20 °C, whatever the drops' own temperature: the index's model is the table's at 20 °C (Stage 460's); what is suspended in the drops is not seen; the room's air is Ciddor's dry air at the room's density | A cloudy drop blurs a real Abbe's line, a sample far from 20 °C settles to it in a minute on a bath's prisms; the air's moisture moves its index by some 1e-6 |
| A density meter (Stage 474) reads its 2 mL's whole density, solids in it too, at its U-tube's own temperature, which comes to the room's through a heat conductance chosen to settle it in some 20 s | A real U-tube with a bubble or a solid in it reads wrongly and says so; its cell's temperature follows its own Peltier-free housing, not a fixed conductance |
| A single ion's partial molar volume is the table's conventional one (H⁺'s nought): the sedimentation potential (Stage 444) is read on it | A salt's own rest is the same on any convention (its ions' together); the potential's size, and for NaCl its sign, rests on it: the proton's absolute volume, some −5 cm³/mol, moves NaCl's buoyant difference by more than itself |
| A liquid's surface's shape (Stage 165, §11): its edge an arc of a circle of the law's height and inclination; around a turned vessel's surface, between its two ends' by a cosine; the glass taken upright over the edge's height; its footprint an ellipse of the cut's area; at every turn (Stage 215 upright, Stage 226 turned), one surface whose two feet slide apart along the inside's outline (a loop round the glass and across the mouth) from a mean of its lowest place weighted by the rise, its angle between dry glass's and wetted glass's by the glass's slope, a corner turned through by half a degree at a time, its middle held where Laplace's would fall (rising by half what its foot does), a mouth leaning over the liquid holding a foot at its lip and a mouth facing down a floor; one advancing angle and one at wetted glass, no hysteresis; a layered vessel's top takes the whole column's liquid; within 0.005 mm of the glass an edge stands as at that distance (the wedge it makes there is never thinner than single precision tells apart); the simulation reads the level surface (a pour's head, the wetted floor, the evaporating surface); the tray's liquid is not drawn | The true profile is longer than the arc (a tenth of its height is left two capillary lengths from a wall; the arc ends at 1.4) and overhangs for mercury on a floor; what stands beyond the cut over a leaning wall is some h² cot β; a real pool lies where it was put and runs to the low side when its floor tips past a degree or so (here it creeps from the first milliradian, Stage 226), past its side a real liquid stays in its hollow of the glass until it flows over the ridge (here it moves to the lowest hollow at once, as the level the simulation reads does), and water reaching a beaker's corner wicks up it at once (the middle falls, here it is held: Stage 215), a drop hangs on a washed wall at 12° receding; a pool wets less of its floor and shows less surface than the level film the simulation reads, so a few millilitres warm and dry faster here than they would (`docs/TDD_165_SURFACE.md`, `docs/TDD_226_ONE_SHAPE_TURNED.md`, Open) |
| A pile and a vortex are cones, each centred on its own level surface; no sloshing; a liquid's surface is level at once as its vessel turns | A real vortex is a paraboloid in a rigid turning and flatter beyond it: the cone has its volume and its depth's order, not its outline; a carried liquid does not swing |
| A stirrer's work (0.01 W) and a liquid's turning time (1.5 s) are the game's choices; the work is heat in the liquid at once, not when the turning dies | 0.015 J of a liquid's turning, against the joules a minute of stirring adds |
| Floating and banding (Stage 485): a vessel's sinking solids settle as one set and its rising ones as another; a set whose solids band at several interfaces rests at their mean, by volume; a lump rests at once at its band, its fall or rise through the liquid not drawn; a solid lighter than its layer's liquid rests at that layer's top | Two powders of different densities sinking to two interfaces settle at one mean front and one bed between them; a 4 mm bead falls through 10 cm of water in a few seconds, here at once |
| Grains settle at Ferguson and Church's speed (Stokes' where it is slow), through their liquid's viscosity at its temperature (Stage 316; Stokes' through water's at 20 °C before it); each size of them by itself where they do not clump (Stage 513), a size's solids in a narrowing vessel over the widest section they fill, what lands on its wall sliding to the bed at once (Stage 522) | Ferguson and Church's drag is fitted to natural sands (C2 1.0 for smooth grains): within some 10 % of a sphere's fall to a Reynolds number of 1000; each size is slowed by all the solids there are, which runs fast for a crowded mixture; no grain takes time to slide down a wall, and no tilted tube clears faster |
| A precipitate is born held up through its liquid, and its fine grains clump into one floc size a vessel: fractal (D 2.2), grown by Smoluchowski's three rates for like flocs to a cap of the shear (0.995 mm up to 30 s⁻¹) or of a gel; crowded, they settle together, hindered (Richardson and Zaki) or as their network drains (Kozeny and Carman), onto a sludge at their gel point that packs as it drains; a vessel's suspension is Kynch's three zones in its one liquid cell, a clear top, a cloud at one share and a bed, their fronts moving at the shocks' speeds (Stage 513: grains that fall alone a front a size, every one hindered by all there are, over the vessel's mean section), and a stirrer lifts what its work pays for at the mixing efficiency (Stage 316) | Real flocs span a range of sizes and the large sweep the small (here one size, like meeting like); the cloud has one share from the bed to its top (no profile inside it: Kynch's rarefaction under it, a blurred top), and each deposit in its bed one share (the mean of a sludge packed more deeply than at its top; Stage 500: each its own); the solids' weight settling within one cell is not booked (Stage 426 books what crosses between cells: a precipitate's settling, some microjoules); a few grains are a lump that lies at once; a filter cake keeps its pores' liquor; the sludge's bulk is drawn but the lab reads its solids as a heap's; D and the cap are calibrated together to one measurement, Guerra et al.'s iron(III) hydroxide flocs at 1.42 mm/s, and other solids' flocs may fall at half or twice that (docs/TDD_316_FLOCS.md) |
| What lies is kept as the deposits it arrived in (Stage 473), drawn as one level and one pile on it: a tip falls as a clump onto a point where its grains are coarse or the vessel is dry, a cloud rains over the floor, a pile is draped by rain at a slope and buried by a sludge's; a pile stands its own size at its repose, its apex where it arrived along the level's line; as a liquid spins down, what lies with a slope gathers to the middle (tea leaves); each deposit holds its own solids and is drawn in their colour, the level's as bands by height and the pile its points' (Stage 476); a hand's pour runs the top deposit first, and what settles out of a liquid arrives graded by each solid's fall (Stage 482); what is held up is drawn in its own solids' colour, each solid less what the deposits hold (Stage 487); each deposit packs at its own share, by its own grains under the weight on it, and the cloud clumps, falls and shades by its own grains (Stage 500) | Points at two places are one pile at their volumes' mean place; a burial counts the pile a free cone (the walls not); a powder poured from a tilted mouth rains; tea leaves gather at a design rate (all of what lies loose a turn of the liquid, its speed a solid body's), not by the floor's boundary layer's flow, and only as it slows; the strata are what is seen: the lab's pour reads its solids' head as a heap at the middle whatever their strata (a hand's pour takes its top deposit's solids first, Stage 482), and no reading reads them (docs/TDD_473_SEDIMENT_STRATA.md); a deposit's solids are one mix through it (one colour), graded only from one step's arrival to the next (a deposit of the same solids in shares within a quarter one), a rain that buries the pile hides it whole behind its own colour, however thin or clear the sludge (docs/TDD_476_STRATA_COLOURS.md); a reaction on a solid sees one mean grain of it in a vessel, its heap's and its cloud's together, and the vessel's heat crosses its bed as a heap's whatever its packing (docs/TDD_500_EACH_DEPOSIT.md) |
| A lip's hold and a stream as drawn (Stage 172): a lip holds a puddle's thickness whatever its turn and its shape, dry again the moment none stands over it, and lets go at once along its whole wet width; a stream's middle falls straight from its shoulder, which is a quarter of a circle of constant thickness, 1.5 cm at most; an outlet's stream is a thread at once, whatever its rate (no drops: T-LIQ-3) | A real lip's edge pins more than a puddle's thickness (some 3 to 5 mm of water over a sharp rim) and stays wet (the next pour starts at once, a drop hangs); a real stream keeps its sideways speed (an arc: 4 cm out in a fall of 10 cm from a head of 5 mm), clings under a lip at a trickle, and is a sheet as wide as the wet lip before it draws into a thread |
| A puddle on the floor evaporates by diffusion through still air (Stage 350: a sessile drop's rate, Hu and Larson's), at one temperature through it, its shape its pool's as it dries; the heat of its evaporation in a step past what cools it by 1 K is the room's air's | Right for a drop of a few millimetres in still air; a puddle of centimetres in a room's air evaporates faster, by a factor of up to a few, by its own convection and the room's draughts; a real drop's edge is cooler than its middle and its contact line stays pinned before it recedes |
| A pour by hand is an ideal jet's: no air coming in against the liquid (a full mouth does not glug), the last of it dribbles as the head falls, the stream falls straight (Stage 172: a dry lip holds, above) | A bottle turned right over empties in about 2 s where a real one takes 5 to 10 |
| Sediment runs over a lip by the liquid's law | A powder really slides at once past its angle of repose, and not at all before it |
| A vessel's settled solids are one bed, and run over its lip only once none of its liquid does (Stage 475) | Two powders put in one after the other lie as strata (Stage 473) and a hand pours the top one first (Stage 482), but the bed's head and volume are the whole bed's; a real wet bed slides with liquid still running over it |
| Boiling's bubbles are derived each step from a vessel's floor and its bulk, over the floor's whole area, as a haze (Stage 45) | A bulk that superheats, bumping and boiling chips are not modelled (the floor's onset has its hysteresis, Stage 53); bubbles rise in a column the floor's width, not narrowing with the vessel; at a strong flame the floor boils from the start (450 W through 34 cm² is more than convection carries at any bulk temperature); a bubble does not grow as the pressure falls up the column, nor merge |
| Steam over a mouth (Stage 369): what the mouth sends out rises in one Heskestad plume with all the heat that rises over it (the heater's gas past the vessel, fully mixed in at once; water's buoyancy at its measured β), a fire plume's spread, wider than a steam plume's; it mixes with the room's air on a straight line, condensing at equilibrium where that passes saturation, one droplet on each of the room's nuclei (one count, 6.4e9 a cubic metre), scattering the room's light once, white; its puffs a fluctuation of 0.4 about the mean in three harmonics; the long-wave sees none of it. The plume over a mouth at the source's conditions now, not as it left the mouth some seconds before. Below a boil an open vessel's vapour leaves by diffusion alone (Stage 111's choice), so its steam is far thinner than a real one's | A pure steam plume's cloud some 0.63 of its measured length; over a burning burner none, where a real beaker shows wisps at its rim before the burner's gas mixes in; a burner shut clears its hot gas at once; a hot but not boiling vessel shows no steam where a real one shows faint wisps; steam drawn white over a dark ground and faint over a light one, without the bright rim real backlit steam has |
| Iodine (Stage 382): its crystals and its vapour ideal, each with a constant heat capacity (NIST-JANAF's at 25 C); the crystals equal spheres giving their vapour as it diffuses from each through still air (Maxwell's law), their surface's own step with a sticking coefficient of one; the cell's gas one mixture, as rich at the crystals as at the mouth; no liquid iodine and no iodine in water | Its vapour pressure within 0.5 % of JANAF's from 25 to 77 C and 3 % of the triple point's 12.07 kPa; real crystals, flat and clumped, a share slower or faster than spheres of their mass, and stirred or warm air faster than still; crystals heated past 113.6 C stay crystals; crystals in water neither dissolve (0.33 g/L) nor give the water a colour |
| A liquid's solid that no row lists is made from its melting point and heat of fusion (Stage 532): one solid form, a constant heat capacity (Kopp's sum where none was read), a density of 1.12 of the liquid's where none was read; a liquid whose supercooling was not read supercools by dodecane's share of its melting point (1.1 %); it freezes as ice does, a mush of 100 µm grains, white; a solid does not melt to a liquid the table lacks (iodine, the metals) | The melting point and heat of fusion are the measured ones, so a mixture's freezing point is as good as its activities; a solid's volume within some 6 % and its heat capacity some 10 to 20 % off; a first crystal some kelvins early or late: real ones depend on the glass and the dust; cyclohexane's change of crystal form at -87 C is not made |
| A vapour on a cold wall (Stage 425): each ring of a vessel's wall that faces a gas takes the gas's vapour down its fraction from its saturation at the ring's temperature, at the mass-transfer coefficient Chilton and Colburn's analogy gives from the ring's own heat coefficient (Lienhard eq. 11.73); bare glass takes the first molecule (no barrier to nucleating); a deposit adds nothing to the wall's resistance to heat; the vapour's own weight drives no flow at the wall; iodine's alone (every other vapour, water's dew too, with a later stage) | The analogy at natural convection within some 30 % for iodine in air (a Lewis number of 2.7, not near one); a real deposit starts at a small supersaturation, so a wall barely under the gas's saturation takes a little too soon; water's dew on an ice-cold flask is not made |
| A vessel resting on another's mouth (Stage 437): it sinks till its outside meets the mouth and stays there, its weight and the gas's pressure under it never lifting or tipping it; the rim it rests on passes no heat between the two glasses (they meet along a line); the gap round the rim one width all round (0.2 mm, design), its buoyant exchange that of a round hole of its area; its outside under the rim faces the gas there as a cold or warm disc facing down over the mouth's width | A real flask rocks on a rim and leaves a gap that varies from a contact to half a millimetre, so what leaves the mouth may be some times more or less; a slit's buoyant exchange is smaller than a hole's of its area, so a little too much escapes; the rim's contact passes a few milliwatts a kelvin, nothing beside the faces' convection |
| A gas's colour (Stage 382): a vessel's headspace drawn uniform, the cell's gas at its mean; what a mouth sends out a tracer on Stage 369's plume, its rise counting the mouth's buoyant exchange whole; a heavy gas's tint weighed by the square of the plume's net buoyancy over its gross, and none drawn where the plume would sink; a vapour cooled on its mixing line stays a vapour | An open beaker's headspace drawn as dark at its mouth as over its crystals; a plume that barely rises shown fainter than its mouth's gas, and one that sinks not at all, where real iodine vapour pours down a vessel's side; no smoke of fine crystals where the plume cools past saturation |
| Bubbles are drawn as a texture on their haze (Stage 233): each a soft disc at its true size, born on a lattice of lanes and birth times fixed in the vessel, through its volume (more seen through its middle than at its sides), rising at the model's speed and shrinking as it says, as many as it counts on average; the picture's phase the lab's clock, wrapped at 64 s | A real bubble is a sphere that refracts and glints (here a disc of haze, white where it is dense; TDD_159's glints still Open); real bubbles come from nucleation sites fixed in the floor and wobble as they rise (here hashed places on lanes, rising straight); two vessels boiling alike show the same bubbles at the same places, and the pattern repeats every 64 s; a bubble slower than some 2 cm/s is drawn from fewer birth times than reach it (none of the model's are); a vessel's own bubbles are drawn where the pixel looks into it, not magnified by its curved wall; seen through another vessel that bends the light, they are placed by where its beams meet them, not by every ray (up to half of what an eye tells apart); instruments read the mean haze, not the bubbles in front of them at a moment (docs/TDD_233_BUBBLE_TEXTURE.md) |
| A settling precipitate is seen hazy by height, its held-up solids drawn at 64 heights from its floor to its level as its zones hold them; its flocs drawn falling on the bubbles' lattice, at their true size, their clock 256 times slower than the bubbles' (Stage 316) | The haze by height is its zones', a sharp front at each, not the blurred edge a range of floc sizes gives; the haze thins as its grains clump, but the instruments read the grains; flocs are drawn only where the cohesive share is past half and they are more than twice their grains, so a coarse powder settles as a haze that clears from the top (docs/TDD_316_FLOCS.md) |
| A haze in a liquid sends the room's light by Kubelka and Munk's two fluxes over its depth, its grains' deep reflectance their row (a thin haze its grains' own light, paler; a deep one the row), its depth their Mie extinction at 550 nm δ-scaled for what they throw forward; a powder under a liquid is darker, its grains' absorption from its dry row and their scattering against the liquid's index by Mie (Stage 457) | The room's light a haze diffuses is the room's, not a blurred picture of what lies behind it, and within 0.11 of a Monte Carlo slab's; a haze is grey in its depth; grains are spheres of one size, their index one number; a solid with no sourced index keeps its dry row, and an opaque grain's wet brightening (Zhang and Voss) is not drawn; a heap partly out of its liquid is its wet colour throughout (docs/TDD_457_THIN_HAZE.md) |
| A bed of grains seen through where its grains turn aside little (Stage 490): a haze of them along the line of sight's chord through its heap, by Kubelka and Munk's two fluxes, its transport scattering 1.5 φ t / D (each grain's surface by Mie and its inner bubbles; one size, the grains' mean by count); its grains' absorption from their k where sourced (ice), else their dry row; its pores wet to the level its liquid fills them to, dry over it (no capillary fringe over that: a vessel does not drain) | A bed's grains are a haze, not lenses: no glint or edge of a single piece of ice is drawn, and what lies behind a bed is seen as through a haze, not bent by each piece; the line of sight's chord is the pixel's straight one, not the ray's bent one; light trapped under a damp bed's free surface (Lekner and Dorf) is not drawn, as no bed is seen from above; a floating solid lies as a bed on the floor |
| The long-wave range (Stage 46): the room one temperature, its wall, cube and room in front a black body; fused silica for the lab's glass; grey emissivities; a flame a grey gas and its soot, calibrated; the sensor's response flat over 8–14 µm | A camera sees no hot thing in a glass's reflection; borosilicate's weaker Reststrahlen band reads a few per cent more emissive than silica's 0.79; a real flame's CO₂ and H₂O bands are lines, not grey |
| A thermal camera (Stage 48): one sensor pixel a layout pixel, every frame; no noise of its own, no lens's blur, no frame rate; its search a few times a second; its overlay a 3 × 5 font | A real camera's 160 × 120 or 320 × 240 pixels, its NETD of about 0.05 K and its 9 Hz are a better experience left out (the user's word: "same resolution and frame rate as the rest of the rendered lab") |
| A vessel's column (Stage 47): layers homogeneous in their chemistry (Stage 444: a profile within one is read by height, never stepped), its volumes the table's at 25 °C; a layer's middle by volume (Stage 51) | A layer's buoyancy reads the solvent's measured expansion, but its volume does not change with it (roadmap area 8c); an overturn mixes the two layers whole (no plume); water does not diffuse back against a solute; a band ignores the narrow lines of its liquid; in a narrowing column a layer's centre of mass is a little under its middle by volume |
| A vessel side by side (Stage 112): two columns, each at its share of the cross-section at every height | Its partition is no surface (nothing is drawn at it, nothing reflects there; a porous divider is not drawn either: the colours either side of it show where it stands); a gradient across is a profile between the two columns, not cells (an error function of its age: exact for plain diffusion between two uniform liquids; a reaction where two reagents meet across, or a zone turning unstable, is not resolved within it, the user's choice); the exchange by height's speed at a height is its own pressure difference's (no shear between the currents); the sides' levels in a tipped vessel are an upright one's at their shares; a place's side drawn by the vessel's half-width at a share other than a half; a pour's stream lands on the film (no jet into a split vessel); a drain leaves from one side |
| A vessel's wall in rings (Stage 53): rings of fixed heights; each one's contact by overlap, the wall's slope within a ring aside; a vertical wall's correlation for a flask's sloping sides, inside and out; each ring's outside convects as a part of the whole wall's (its average over the vessel's height, at its own temperature); a floor's base faces free air (the bench or the burner under it not modelled); each radiates to a black room (no ring sees another, nor another vessel); the inside's rings do not radiate to each other; a bed's grains by mineral analogues; a bed with no grain of known conductivity conducts as its fluid | A conical flask's sloping wall convects as a vertical one; the controller's trial fits a flask as an integrator, and its gentle speed overshoots a step by about a tenth; the pass reads a ring's temperature along its axis at the place a ray crosses its silhouette (front and back walls alike) |
| A pour's stream (Stage 51): a free round jet's entrainment (Ricou and Spalding's, from gas jets far from their nozzle) and a forced fountain's reach, from where it lands; all of its kinetic energy work on the column at Linden's 0.2 | A stream a few centimetres long in a beaker is near its nozzle and confined, ± 30%; the energy that stays in the layer it lands in is counted as if it reached the interfaces below, so a pour mixes at most as much as it could |
| Stirring a column (Stage 49): the mixing efficiency a constant, Linden's maximum (0.2); the stirring's work spent from the bottom up, at the interfaces alone | A weakly stratified column mixes faster than it would (its efficiency would be lower); the layer the stirrer stirs deepens up the column, the top's mixed last |
| One temperature per vessel (a vessel of no standard shape; any vessel while it is mixed) | The whole flask reaches the solid's temperature in stage 1; heat losses are overstated |
| Constant heat capacities | A few percent over the demo's temperature range |
| Activity coefficients change with temperature to second order about 25 °C, fitted from 0 to 100 °C; pairs with no source keep their 25 °C values; CuSO₄(aq)'s `Hf`, `S°` and `Cp` are fitted to its solubility | NaCl's ln γ± is within 0.012 (1 % in γ±) of PHREEQC's pitzer.dat from 0 to 100 °C up to 6 mol/kg. The heat of dilution's own heat capacity is constant at a composition. Past an ionic strength of 10 the temperature terms are the edge's. Some twenty pairs (NiSO₄, ZnSO₄, (NH₄)₂SO₄, the acetates, most phosphates, the ammines) have no temperature source. CuSO₄'s solubility is within 3 % of the handbook from 0 to 100 °C in water alone (rms 1.9 %) |
| The activity coefficients are extrapolated beyond their data: CuSO₄'s to 1.4 mol/kg, the acid's to 5 | In a solution boiled down past them only the trend is right; the lower hydrates crystallise there. CuSO₄'s C^φ is left out so that the water's activity falls at every strength |
| Between the acid's and the salt's ions one term alone, copper's with the bisulfate (Stage 63: its β0 calibrated to one old measurement; no θ or ψ) | The acid lowers the salt's solubility to 0.54 of it at 15 °C with 1 mol/kg of acid, as that measurement (Holler and Peffer, on an unclear basis); elsewhere the trend only |
| Sulfuric acid by Pitzer, Roy and Silvester with its bisulfate at PHREEQC's constant (Stage 63); no vapour of its own | Its stoichiometric activity within 1.1% of Staples to 3 mol/kg, 3.2% at 5; its osmotic coefficient within 2% to 5 (Stage 129: at 25 °C). (Stage 64: its heat capacity NBS's at infinite dilution, −293.8 J/K mol, no longer the pure liquid's; water's ionisation −223.8, pKw from the tables 12.31 at 100 °C against IAPWS's 12.25, its heat capacity held constant) |
| Metals and precipitates (Stage 76): a precipitate forms and dissolves at once (a fast equilibrium), as one form (the fresh precipitate's, not its aged one), its grains of one size; no complex (zincate and aluminate in a strong base, silver's and copper's with ammonia: step E's next stage); silver chloride does not grey in light; FeOH²⁺'s absorption past 390 nm its band's tail, not measured; iron(III) hydroxide's heat capacity Kopp's; the activity model's pairs 25 °C's | Calcite's and gypsum's solubility products within 0.08 of wateq4f's to 50 °C, 0.16 at 80; saturated calcium hydroxide 0.07 low in pH at 50 °C; zinc and aluminium hydroxides do not redissolve in excess base |
| Conductivity (Stage 65): one ion size for every ion; the per-ion Onsager form exact only for a 1:1 electrolyte's pair; no ion association; no viscosity of the solution itself; Walden's exponent one for all ions but H⁺, from KCl and HCl (OH⁻ and the rest assumed as K⁺ and Cl⁻); a meter reads at the solution's temperature, uncompensated | Within 0.5 % of the measured to 0.1 mol/L; past it HCl reads high (2.5 % at 0.5 mol/L, 8 % at 1) and 1 M KCl low (1.5 % at 25 °C, 6 % at 0 °C); a doubly charged ion's conductivity is less exact |
| The weak acids' and indicators' activity (Stage 64): neutral solutes ideal (no λ); no Pitzer pair for K⁺ with hydrogen phthalate, for the indicators' ions or NH₄⁺ with acetate; no mixing terms (θ, ψ) | IUPAC's phosphate and carbonate standards within 0.03, KHP's 0.02 low; bromothymol blue's apparent pKa at I = 0.1 within 0.02 of the measured; no salting out of a neutral solute |
| The indicators' ionisation has no heat (none read) and phenolphthalein does not fade in strong base (Stage 64) | Their colours do not move with temperature; phenolphthalein in 1 mol/kg NaOH stays pink, where a real one fades over minutes |
| The salts grow at copper sulfate's pentahydrate's rate (Stage 64, a stand-in); sodium acetate's trihydrate and the phosphates' hydrates are not in the tables | A solution boiled down or cooled crystallises them at a rate no measurement gave; saturated sodium acetate comes out anhydrous |
| Ammonia and carbon dioxide at Henry's equilibrium with the gas in their cell (Stage 64) | An open vessel's headspace trades with the room at its mouth (Stage 50); what is dissolved meets the headspace at once, where a real surface takes minutes |
| Copper's hydrolysis to CuOH⁺ alone (Stage 63); no dimer Cu₂(OH)₂²⁺; one basic copper sulfate, brochantite (Stage 256) | 0.5 mol/kg copper sulfate reads pH 4.8, a real one about 4. The dimer, at MINTEQ's constant with no interaction parameters, held most of the copper in a solution boiled down, so it is left out. Brochantite, Cu₄SO₄(OH)₆ (Stage 256), grows only on crystals of its own, which a solution dried out gives it: a solution with too little base gives the hydroxide, where a real one gives the basic salt; antlerite and the other basic salts are not in the tables |
| Past an ionic strength of 20 mol/kg the equilibria among dissolved species alone stand (Stage 63); no reaction takes a solution past it (Stage 85, Stage 256); at it, a solution's crystallizations are at their balance (Stage 256) | A solution boiled nearly dry gives up its salts as the tables' solids and its water leaves, a few passes a step, down to a film of picograms; a very soluble salt with no solid in the tables (lithium chloride) is boiled down to a syrup at that strength and no drier, heating on with its water held |
| Copper hydroxide turns to oxide at the dry solid's rate, in water too (Stage 44) | In a strong base the real one dissolves as Cu(OH)₄²⁻ and comes back as the oxide in minutes; here a boiled suspension takes half an hour, as in water |
| A solution's pH only to 6 mol/kg of acid or base left over (Stage 44) | Beyond the activity model's fits a boiled-down base reads no pH, where a real one reads about 15 |
| Sodium hydroxide and sodium sulfate exist only in solution, and take no room (Stage 43) | No solid NaOH to dissolve, no salt crystallising from a boiled-down solution: it stays dissolved at any strength; their volumes are left out (NaOH's is near zero) |
| (Stage 427) Volumes that mix at 25 °C: the volume of mixing (the liquids' Redlich–Kister excess, the electrolyte's Pitzer volume terms) taken at 25 °C and grown with each liquid group's own expansion, given to pressure as its group's liquid; a mixture of three or more liquids as the sum of its pairs at the mixture's mole fractions; no volume for the mixing of like ions (θ, ψ, Eθ's) nor for a neutral solute's concentration; a pair of ions without Krumgalz's terms (the acid's H⁺ with sulfate and bisulfate, chlorides of copper, nickel, iron, zinc) has Debye and Hückel's term alone; the hydroxide's volume keeps NaOH's at nought and the bisulfate's is its stand-in 35.7; the complexes' volumes are their parts' (a hydrolysis's ΔV nought); what crosses between vessels is added at its own volume until its cell's next state | Krumgalz's sets reproduce measured densities within 1e-4 to 6e-4 g/mL to each salt's saturation; ethanol–water's fit within 1.5e-4 g/mL at 25 °C, its excess at 80 °C about a tenth larger than 25 °C's (so a hot mixture's volume is off by about 0.3 mL in 100); sulfuric acid at 1 mol/kg takes about 30 cm³/mol where it is about 35 (0.5 % of its volume); NaOH's own V° is about −5 cm³/mol |
| The hydrates lose their water in three first-order steps | Each step's activation energy is Cheng's (n-th order fits, abstract only), its prefactor put where the fastest rate falls at Yu's thermogravimetric peak (90, 120 and 256 °C at 10 °C/min); the two sources' own prefactors agree within a factor of 1.3 to 5 |
| Ice (Stage 71): its growth into a supercooled liquid a mush of 100 µm grains, not dendrites; a floating solid drawn as a sediment on the floor and counted whole in its vessel; (Stage 532) its vapour given off as it diffuses from each piece through still air, and none from a piece wet with its own melt, however little (the melt evaporates); no hydrohalite; (Stage 341) Pitzer's parameters below 0 °C as their fit over 0 to 100 °C extends; (Stage 490) its pieces melting at rest by the heat each takes from its own share of the liquid, a sphere in a concentric sphere | A tube's recalescence takes seconds where a dendrite's takes less; a brim-full glass with ice spills 9 % of the ice's volume more than it would; ice and salt meet at −26 °C, not −21.1 (with no hydrohalite, the anhydrous salt's own eutectic, near 6 mol/kg); sodium chloride's freezing points 1 % off to 2 mol/kg, 1.4 % at 4 (Stage 341; 3 % and 9 % before); pieces that touch, and the water's natural convection about them, are not counted |
| A solid's grains are spheres, of eight sizes at most in a cell (Stage 509); a solid that forms by a fast equilibrium, and one that grows as a mush (ice), is of one size | A crystal's shape and its faces' own rates are not kept; grains neither break nor grow together, and fine ones do not go to feed coarse ones (Ostwald ripening by curvature: under a micrometre); past eight sizes two neighbours are one, the area within a per cent |
| A crystal nucleus is one quantum, about 6 µm | Real nuclei are a thousand times smaller |
| Complete decanting | Real crystals keep a film of liquid |
| Tipping is instantaneous; a pour's stream falls straight, with no splash; a held pour's tilt is the player's, not its liquid's | A stream lands where it falls; the rate is not the lip's flow, but the vessel's calibrated pouring rate by its tilt |
| The bench opens out of equilibrium | The acid's water wets the air above it and the condenser cools to its coolant in the first seconds |
| Kinetic parameters measured, some second-hand or extrapolated (Stage 23) | Malachite: Koga's main step, first order. The oxide's rate is second-hand (one table citing Majima), its activation energy the middle of the four acids' range, 52–86 kJ/mol; its order is in the acid's concentration, Majima's in the hydrogen ion's activity. Growth: Tanimoto's surface step from 20 to 40 °C, used at every temperature, and for the other hydrates too. Nucleation: fitted to Sheng's induction times as one nucleus each, at supersaturations under 1.09, extrapolated far beyond them; a lower bound, since a nucleus must grow to be seen (`docs/DATA_SOURCES.md`). Secondary nucleation (Stage 66) calibrated, not measured: its form the textbook's, its order Lyall's, its rate a seed's minutes |
| Transport is diffusion to a sphere, `Sh = 2`, times the stirring | No convection from settling crystals or a warm flask; ions diffuse as at infinite dilution |
| A reverse reaction's rate is proportional to the same reactant as the forward one | Malachite reforms from CuO, CO₂ and steam only where some malachite is left; fully decomposed, it never does |
| Processes applied in sequence | A time shift of about one step |
| No pressure below 1 atm: a rigid cell that cannot draw enough gas is left under-full and flagged | Arises only when a closed flask cools below the temperature at which it was closed with nothing to draw from |
| Gas moves by bulk flow, and at an open vessel's mouth by diffusion (Stage 50: Stefan's tube) and by buoyancy where its gas is lighter than the room's (Stage 111: Epstein's exchange through a thin opening); none between cells joined otherwise | A flask and its balloon keep different compositions until gas flows between them; a vessel's mouth exchanges as a thin opening in a still room, measured for density differences a fifth of a hot crucible's |
| Air is 79% N₂ and 21% O₂ | Argon (0.9%) and the rest are left out |
| Steam is an ideal gas with a constant heat capacity | Water boils at 100.44 °C at 1 atm (373.124 K is 99.97 °C); its saturation pressure is within 2% from 25 to 100 °C |
| Fast phase change has no barrier | No superheating, no supercooling, no fog: vapour condenses the moment it is saturated |
| A drain is instantaneous and takes all the liquid | A condenser never holds a film of liquid for more than a step |
| A stopper holds by a calibrated force over its neck's bore; glass bursts at a calibrated pressure over the room's; a vacuum never implodes glass nor draws a stopper in; a burst is at once, its contents split between the room's air (gas) and the tray (the rest) (Stage 28) | A stopper pops at +37 kPa in the flask, where a real one pops anywhere from a few kPa to a bar by how hard it was pushed; a bottle bursts at +300 kPa, where a real one may hold several times that or fail far below at a flaw (`docs/DATA_SOURCES.md`, low confidence) |
| A sealed vessel boils while its water goes to steam under a gas that is nearly all steam; a vessel is sealed only at the room's pressure (Stage 28) | No superheating, no bumping; a flask stoppered while starved (its gas short of an atmosphere) is refused rather than given the vacuum it would have |
| A burst balloon's gas is the room's at once | No bang, no jet |
| One item to a grid cell, and position decides nothing | A beaker "under" a condenser is a connection, not a place |
| A vessel's wall is at its contents' temperature | The balloon's rubber and the flask's glass add heat capacity and nothing else |
| Every optical spectrum is calibrated to the substance's known colour, not measured | Colours are right in kind (the blue of copper sulfate deepens as it should with concentration and depth); the exact hue is the calibration's. `docs/DATA_SOURCES.md` |
| A balloon is a ball, whatever it is drawn as; a vessel is its glassware turned about its axis, with no spout, no thread and no cap; its floor is a slab of calibrated thickness, and what a standard leaves open of its curves is calibrated (Stage 24; until then every vessel was a cylinder) | A beaker pours over its whole brim; a bottle stands open |
| Glass, the acid and gases are perfectly clear; water absorbs as measured, and what it scatters is counted only as lost from the beam; nothing refracts (until Stage 11) | A clear liquid is seen by what it does to the light: it bends the view behind it otherwise than the air above it (until Stage 21 a line was drawn at its surface); metres of water would be blue, but the in-scattered light that makes a pool glow is not added |
| A heap of mixed powders has the mass-weighted mean of their reflectances | Real powders mix darker than that |
| Haze is single scattering, the light it turns back crossing its liquid to the mean depth of a first scattering: half a chord where it is thin, a scattering length where it is thick (Stage 316; its optical depth read to 16 at most) | A stirred suspension's colour is approximate (light scattered many times in a cloud is taken by its liquid more than once); its opacity follows the particles' count and size; a cloud thicker than an optical depth of 16 shows its liquid's colour through a sixteenth of its chord, not less |
| A balloon is seen only by the light through it; a flame's shape is solved ahead of time, not by the lab (Stage 313): a jet without chemistry burnt as Burke and Schumann's sheet, its mean and its cycle's first three harmonics (Stage 314), its soot calibrated by eye; under what stands over it a Bunsen's flame is solved again against a cold, endless floor at four gaps and read between them (Stage 320) | No sheen on the rubber; the burner is a hot reservoir with no chemistry; a flame is some quarter shorter than Roper's height (a lazy Bunsen's at a laboratory burner's gas up to a third, a spirit burner's up to two fifths); a flame puffs at its bore's frequency where its solved fluctuation is near it, and draws only what of it repeats (Stage 336), a spirit burner's at a third of its rate standing still (its fluctuation noise), and where soot and mantle mix as it puffs their hue is off by a few units; a floor is as wide as the flame spreads (a narrow crucible's flame does not curl up its sides), cold whatever its temperature, and solid (a gauze's mesh lets no flame through); its quench layer is below the solver's cell (only the wall's cell faded); a spirit burner's flame is not spread by a floor, only cut at it |
| What is seen past a flame's hot gas, or a warm or cold vessel's air (Stage 380), is bent by it at its true size (Stage 319): Gladstone and Dale's index from its field's hot column, then a plume carrying the heat its flame gives the air, its energy kept at every height (Heskestad's speed and widths, its contrast solved from its heat, so it falls as it spreads), turbulent as waves about its eddies' frequency carried up with it, standing upright in still air, drawn while it bends light by more than 1e-5 rad, as a pixel is shown, a closed form of the time; a vessel's sides' laminar boundary layer (Squire's integral solution) and a plume carrying the heat its outside gives the air by convection, rising from its top or sinking from a cold one's floor | Only the bare wall, and the wall through the flame, are moved (a vessel or the burner at the flame's layer, or glass past it, are not); over a vessel its plume rises from the floor as wide as the vessel, not round its sides; Heskestad's far-field laws are taken near a small flame (begun where its light ends, no hotter than 900 K over the room), its mean carrying all its heat (his profiles some 0.75, the rest turbulent); a Bunsen's radiant fraction is a diffusion and a premixed flame's, not measured on one; the turbulence is a band of waves, not eddies of every size; no draught (the room's air still); a vessel's outside a frustum from its foot to its top (a flask's neck and shoulder not followed), its layer laminar and Squire's (some 8 % from the exact solution), its plume Heskestad's turbulent one from its top however weak, its mouth's outflow not yet its own (Stage 369's cloud), a flame's plume and its vessel's added, not merged; at most eight sources drawn; one index for every wavelength (589.3 nm); the flat tier draws none |
| A flame's blue is three molecules' light mixed by its mixture alone (Stage 498): C2* against CH* by the equivalence ratio, CO2*'s continuum against CH* as one measured flame had it | CO2* against CH* does move with the mixture (no source read gives it on an absolute scale); a spirit flame's blue is methane's; the OH* and H2O bands outside 380 to 780 nm are not seen |
| A flame test's drop is the burner's display state, not matter (Stage 82): its atoms' lines and their molecules' bands by a Boltzmann sum and calibrated shares, the partition function a ground level's g | The drop is not taken from the vessel (0.02 mL, under the hand's resolution); no self-absorption by amount (a strong sodium flame's lines do not reverse; potassium's red against its violet at one measured flame's ratio, Stage 498); of the chlorides' own bands copper's alone, in proportion to the chloride (the others' are not seen from a watery drop); potassium's faint continuum is not modelled; a solid's grains on the loop are not taken (a solution only) |
| A discharge lamp's lines are their sources' relative intensities, not a radiometric calibration: mercury's from an arc, hydrogen's calculated (Stage 520); a lamp and a drying oven are burners (Stage 85) | A lamp's lines against each other as their sources saw them; no lamp lights the room (its light is seen where it is, as a flame's); an oven is a reservoir with a conductance to what stands in it, drawn as its shelf, not a box around it |
| A filter crucible's suction is its frit's flow law, not a pressure in its flask; its wet cake's porosity one value (Stage 85) | The flask is not evacuated; the cake holds half its bulk of water, whatever its grains; a funnel's paper residue is still scraped dry as drained (Stage 59) |
| A tube stands on the bench's squares by itself (Stage 85); a rack holds one where it is loaded (Stage 423) | A round- or cone-floored tube stands upright on the bench out of a rack, where a real one falls over |
| A rack (Stage 423) carries no heat and holds no matter: what it holds stands on the bench, its foot plate not under it | A hot tube in a steel rack loses a little more heat by its wires than standing alone; its foot stands some millimetres over the bench |
| A centrifuge is a swing-out rotor alone (Stage 468): each bucket hangs at once along the resultant of g and omega^2 r at its tube's middle (no swing of its own); its field along the tube's axis, linear in depth, at the step's mean omega^2; no Coriolis or Euler force (its ramps stir nothing); its imbalance's thresholds, its trip on the way up and its unbraked coast are designs, the maker states none | The field points out from the axis: across a tube's 1.7 cm its direction turns some 3° either side of the tube's axis (its size by 0.2 %), so a real tube's grains drift onto its wall and slide down it, here none; a fast ramp's swirl can lift a soft pellet that here stays packed |
| An ultracentrifuge (Stage 508): its chamber's vacuum is there as soon as a tube is in it, its temperature its bench's and never changed; a tube's heat goes to the chamber at 0.05 W/K; the limits of its balance and its coast down are designs; its tube is taken as glass, where the maker's are clear plastics; its rotor never breaks: past its rated speed, or with a salt's crystals at a tube's foot, it warns at most | A real chamber takes some minutes to evacuate and to come to its temperature; crystals at a tube's foot, 4 g/cm3, can break a rotor (its maker's own warning), here they only lie there; light bends and reflects on the tube's wall as on glass (n 1.47), where a polypropylene or polycarbonate tube's is 1.49 or 1.58 |
| A gradient under an ultracentrifuge's pressure (Stage 508, some 1000 atm at a tube's foot): each layer's volume stands at its top's pressure, not at its own depth's, the salt's own compression against its solution's is left out of its potential, and a column is at most 32 layers, a band placed inside one by a straight line between its neighbours' densities | A real gradient's density rises 8 to 11 % faster than its salt's alone, its liquid squeezed, and a real salt's lies some 3 % flatter at the foot; against the maker's curves a tube at rest is within 0.008 g/cm3, a band within a fraction of a millimetre of where its density is |
| A centrifuge's windage (Stage 468) is work from the mains into each tube it holds, (rpm / 4000)^3 of 0.52 W, calibrated to the maker's 10 K in an hour for a 15 mL tube of water; a held tube loses heat as a tube standing in the room's still air (its wall's convection at g, Stage 420) | A real rotor's chamber warms with its tubes, and they lose heat to its moving air: the hour's rise is the maker's, its shape over the hour not; the hour in some fifty steps of a minute or more reads within 3 % of a finer run's (docs/TDD_468_BENCH_CENTRIFUGE.md) |
| In a field that rises with depth (Stage 468: a centrifuge's) each of Kynch's fronts moves at the field where it stands: the settling law tabulated at the liquid's surface's field and at its foot's, read between them on a straight line of log speed against log field; a floc's growth and a bed's packing at the field at the bed's top; a capped tube settles as an open one | Exact where the speed is a power of the field (Stokes' a^1, Newton's a^1/2, a network draining a^1); between regimes some percent; a bed packed under a field that rises through it reads one packing, at its top's |
| The display's exposure is a display transform, metered over 16 x 9 blocks, its time constants a design (Stage 90) | A view moving carries the picture at the exposure it was shown at; a lamp's lines in eleven stretches of the spectrum, each read at one point a frame: a neon tube's 158 lines at the room's dimmest steps settle within 17 on the eye metric of the truth (TDD 90, Open) |
| FeSCN2+'s pair with nitrate is calibrated to two quotients in perchlorate, nitrate in perchlorate's place (Stage 85) | Past an ionic strength of 1.0, and in a medium of iron(III) nitrate itself, the quotient is the model's alone: a textbook standard of 0.2 M iron(III) nitrate takes up 84 % of its thiocyanate, not about 95 % |
| A colour outside sRGB keeps its lightness and hue and loses chroma (OKLCh, onto sRGB, not the display's own gamut); light brighter than the display scaled down by its brightest channel (Stage 82); exposure is fixed | Deep copper blue is drawn as a less saturated blue of the same lightness; a bright flame or a hot body is drawn at the display's brightest of its own colour, no brighter than a white wall |
| What a vessel's clear surfaces reflect: the first one's is a ray walked as a mirror's (Stage 109: it shows what is held in front, the room's faces, the wall), the rest the room in front, one radiance, not traced (a metal's is traced, Stage 78); only a first reflection or a mirror shows another thing; a ray meets each layer once and at most one complex in it, nothing of its own layer: vessels side by side do not see each other, a mirror shows only the layers in front of it (Stage 114, the user's rules); a body of a complex is traced inside it, but what its own surfaces turn away, its haze and its heap send toward the eye through all of the outer one's liquid and surfaces, the half behind it too (Stage 83: each body's light is gathered as one, the outer first); a complex holds four bodies at most; a pixel's rays are its corners' and its middle's at four wavelengths, a ray between them the cubic through them, and what that leaves out comes by the mean of a few traced rays a frame; a ray is followed through sixteen surfaces and four turnings back in one body, then goes straight on | A glass rim's inner glints show the room's mean, not a reflected image; a tube in a coloured bath shows its own glints a little darker than they are (the bath's back wall and liquid between); a pixel on a rim, a liquid's surface or a fold is grainy for some frames after what it looks through moves, and right once it rests (`O4`); light held in the glass of a rim is not followed to its end (1 to 2% of the pixels read by rays differ visibly from rays followed without limit) |
| The picture is drawn with limits on a ray where its frame cannot afford none (Stage 465, the user's choice; Stage 484; §12.3). It starts with five: no reflection inside a vessel past its first clear surface's is followed (its share crosses its vessel as the ray did and shows the wall's light at the pixel); a ray is traced at one wavelength, 550 nm, and every colour lands where it does (a prism's and a grating's rays at four); a ray turned back inside a body, or one that has met four of its surfaces, goes straight on; a pixel whose rays all go one way shows its beam's estimate, with no chance rays to correct it. While frames keep the display's refresh they are lifted to the picture with none, as far as the frame affords; frames missed bring them back. The truth, the CPU's frames and `make run FULL=1` are the picture with none | With the five, under 1 % of a picture's pixels differ visibly from the picture with no limit (the most, of thirteen scenes: 0.7 %, tubes in a bath carried): faint second reflections in glass are a share of the wall's light, a rim's colour fringes are gone, the light held in a rim ends sooner. A bench whose frame has room shows the picture with none half a second after its frames keep the refresh; a view whose frame is missed (vessels seen close and changing) keeps the five |
| On the GPU, pixels whose work a frame cannot hold wait their turn as they are (Stage 382, 464, 495, 511; §12.3): one with no kept rays and one whose rays moved are traced again in turns, a view just come to rest shows the picture carried until each pixel's turn, 32 frames at most, and one whose content alone changed (a liquid's colour, a bath's temperature at each step) is coloured again on its tile's turn, the stride set by the rays' budget, eight frames at most | A changing vessel seen close shows its content up to seven frames (a twentieth of a second) behind, tile by tile (2 by 32 pixels); at the fitted view, and whenever the changed pixels fit the budget, none waits |
| On the screen, what a vessel holds is drawn as it was last drawn until it has moved visibly (Stage 496; §12.3): its colours until the cube root of the light through its width would move by a 200th, its liquid's surface until some part of it has moved a 16th of a pixel. What an instrument reads is what is there | A colour at most 0.2 of L* from what it is (some 0.4 on the eye metric, where 8 is visible), a liquid's surface at most a 16th of a pixel: at a rim, where a ray lands far away for a hair's move of a level, some one pixel in 2,000 visibly otherwise, as near the truth as without |
| A solution's index is its liquids' by volume (water's; from Stage 78 a metal's own, complex); the solutes' share (about 0.01 for 1 mol/L of copper sulfate) is not modelled; a heap of solid, the balloon and anything up and down (a liquid's surface, a vessel's floor) bend nothing | A strong solution bends as water does; a pool in a balloon is seen straight |
| The room is a cube with black cells along its edges (twice the screen's width, sixteen cells across a face), what glass reflects is its faces' mean as one radiance (a metal's reflection is traced to them, ruled: Stage 78), the ruling of its faces is not drawn off the screen, and the wall is 20 cm behind the vessels: all design, not measured | Rims are darker than the wall, as on a lit bench; how much is the room's own |
| The screen is one world in pixels: the wall behind the bench's plane at half a laboratory bench's 750 mm (Stage 319: 220 px at 1x) for every body, the hand's plane 120 px in front of it (calibrated); a body's own scale gives only its lengths in centimetres | A small vessel sees the wall from nearer, in its own centimetres, than a large one; a vessel picked up magnifies a little more |
| Where a ray at one end of the spectrum is turned back inside a prism and at the other is not, the piece of the spectrum between is read by chance rays alone (open: `docs/TDD_35_ONE.md`); a pixel stops asking for rays when its own estimate of its error is 2 on the eye metric (8 is visible), from its last sixteen batches: about one pixel in ten thousand, where rays are chaotic (a vessel's floor near its axis), stops visibly off the truth, on the CPU in double as in single precision, and on the GPU by a cause not found (open: `docs/TDD_35_ONE.md`, `docs/TDD_37_RIGHT.md`) | A few pixels of a prism's spectrum beside the slit's image stay dark or dim; none to eight pixels of a bench's picture, of 30,000 to 69,000, are tinted where the truth is grey |
| A vessel's glass is one thickness all round, the standard's least for a beaker of its capacity, and its floor glass all through, flat and square-cornered (calibrated: 2.6 mm at 250 mL); its lip, its flare and spout, the rounded corner of its floor and the curve of a liquid's surface against the glass are not modelled, and nothing is drawn in their place | Through an empty 250 mL vessel the wall behind is seen 1.15 times its size, as through a thin shell; a real beaker's rim distorts a little more |
| The room's is the only light besides what glows; a hot solid's glow is seen through half a chord of the liquid it lies in | No lamp or glowing gas lights the scene yet (§12.2 is built for them); a glowing solid lights nothing else |
| The spectral viewer's screen is an LED panel of three smooth primaries (Gaussians of 30 nm at 620, 530 and 450 nm, design), its pixels' subpixels side by side, each 0.8 of its third lit across and the pixel 0.9 lit down; its colour management is the panel's own, toward grey of a colour's luminance where its primaries cannot reach (Stage 42) | Its rainbow is each wavelength as the game shows a spike of it, seen through the pass within 3 on the eye metric (8 is visible); a real panel's primaries are narrower and its maker's colour management its own |
| A probe's disc is 4 px of the layout across its radius, and reads the light that reaches the eye from it (the probe's own head and cable are not in its reading), at 1 nm with no noise of its own (Stage 42) | A real fibre probe sees a cone and adds its own noise and stray light |
| A view of the room is the room laid out anew at it; past the view's own screen its wall is the far wall's mean, not the wall drawn (Stage 42), for a ray and for what a clear surface reflects (Stage 109) | A ray that a vessel bends past the view's screen (at its rims, zoomed in) reads about 1% other light than it would laid out |
| By instruments (Stage 50), every vessel has a thermometer and a pH meter in it that read at once, with no lag, and are not bodies of the pass; each instrument's error is a fixed offset, with no noise and no drift; marks are read to the nearest one, as by an eye level with them | A real thermometer lags by seconds (the calorimeter's extrapolation is the next stage's), a reading flickers in its last digit, and a student misreads a meniscus |
| By instruments, the tutorial's checks still read the truth (Stage 50; monitors, controllers and goals read instruments where a file's `sensing` asks, Stage 214) | A real monitor reads its sensor; until sensing parts read instruments, a lesson that hides composition can be read around through them |
| A balance (Stage 50) reads a conventional mass with no drift, no noise, no warm-up, no draught and no convection over a hot load; its tare and its zero are exact | A hot vessel on a real balance reads light by its convection too (several mg on an analytical one); here only by its air's buoyancy |
| A burette and a pipette (Stage 52) drain as a sharp-edged orifice under their head, with no viscosity's own pull; a pipette delivers all it holds (no drop left in its tip, no drainage of its wall); a meniscus is set on its mark exactly; marks stand at their true volume at any temperature (no glass's expansion) | A real tip is a capillary whose flow viscosity slows; a real pipette's calibrated "to deliver" leaves its last drop and a film; a student sets a meniscus within about 0.01 mL |
| A thermometer (Stage 52) follows its vessel with one time constant, stirred or not | A probe in still water lags several times as long as in stirred (NBS: 4.3 s against 14.5 s) |
| Grains held up in a cuvette (Stage 56) take twice their cross-section out of the beam, at every wavelength, all of them alike | A detector takes in some light scattered forward, so a real suspension reads a little less; small grains scatter blue more than red |
| A filter paper (Stage 59) keeps every grain, adds no resistance as its cake grows, and holds no water once drained: a residue is dry and clean | Whatman grade 1 keeps grains over 11 µm and a fresh precipitate's 0.3 µm grains would pass it but for their flocs; a cake slows a filtration; a residue is washed and dried in an oven |
| A sintered crucible's frit (Stage 85) keeps every grain however fine, and a precipitate (Stage 282's barium sulfate, Stage 85's silver chloride) carries nothing down with it: no digestion is needed before it is filtered, and what is weighed is the pure salt | Barium sulfate comes down in crystals of about a micrometre that pass a coarse frit until a hot digestion grows them, and it occludes chloride and barium chloride, weighing up to a few tenths of a percent high; a real procedure digests it for an hour, filters it on a fine frit or ashless paper, and ignites it |
| A grain's transport (Stage 57) is one correlation for every grain, crystal or oxide, its slip in the liquid set by the stirring's dissipation alone; a crystal's dissolving surface a fixed thousand times its growth's | Sano's correlation holds within 31 %; a crystal resting on a floor, unstirred, has natural convection about it; real faces dissolve at their own rates |
| A cell holder (Stage 56) heats in proportion, a little under its set temperature (0.3 K at 50 C), and never cools; its heat goes into the cuvette's lowest layer at once | A real holder is a Peltier under a PID controller: it settles on its set point, cools as well as heats, and warms the cell through its walls in a minute or two |
| A spectrophotometer (Stage 55) has no noise and no drift: a reading is the same each time; its cuvette's glass is not in the beam (a blank in the same kind of cell takes it off); its lamp's light is Planck's at one temperature, its detector equally sensitive at every wavelength; stray light a fixed share | A real instrument's last digit flickers, its lamp warms and drifts (it is blanked again every few minutes), cells are matched within a few thousandths of an absorbance, and a silicon detector is weak in the blue |
| A logger (Stage 54) reads at the end of the step that reaches its time, every reading at once; the plot's fit is an unweighted least squares | A student reads a thermometer and a burette a second or so apart, and weighs points by their errors |
| A foam cup (Stage 52) loses heat at one calibrated conductance, with no lid to lift; its light a flat translucent white | Its loss is of the right order (a double cup with a lid loses about 24 C in 40 minutes); a real cup's foam scatters white and lets little through |
| The hand (Stage 50) misses a typed amount by a share uniform within ±10 %, whatever it pours or scoops, and never spills | A practised hand pours closer, and a scoop of a coarse solid misses by more |
| A circuit is quasi-static (Stage 110): its potentials balance at each step's start and hold over the step; no electrical double layer charges, no wire or cell has an inductance or a capacitance | A double layer charges in micro- to milliseconds, a lab step is 1/240 s at least: a reading after a switch is the step's, not the microseconds' |
| How a cell's reversible heat divides between its two electrodes (Stage 110): each half-reaction's −T ΔS from the tables' ion entropies (S°(H⁺) = 0), an electron on the hydrogen scale (half a hydrogen molecule less a hydrogen ion: 65.3 J/(K mol)); an ion's transported entropy (thermal diffusion) not reckoned | The cell's whole reversible heat is exact; a single electrode's Peltier heat is not measurable, so its share is a convention (some tens of millikelvin a coulomb in a beaker) |
| A segment's diffusion potential (Stage 110) is Henderson's: over its ions' concentrations, not their activities, with a linear mixing between its two solutions; a liquid's ions in a layer are uniform (no diffusion layer at an electrode but its limiting current's) | A single ion's activity is not measurable (its convention, MacInnes', is a choice); a junction's potential is some millivolts (Buckbee et al.'s KCl bridge: −0.4 mV; zinc sulfate against copper sulfate 0.2 mV), and its activity term a fraction of that |
| An ion's transport number (Stage 110) is its share of the limiting terms, `c λ°` (Kohlrausch's), not of the conductivity's corrected ones; the conductivity itself is §10's | Stage 65's corrections for the ion atmosphere hold to some 0.1 mol/L; beyond, in a strong 2:2 salt (1 mol/kg zinc sulfate, ionic strength 4), they would leave the cations no share. At infinite dilution KCl's t+ is 0.491, KNO3's 0.507, CuSO4's 0.40: measured ones at 0.01 to 0.1 mol/L differ by some 0.01 |
| An electrode's limiting current (Stage 110) is Wilke, Eisenberg and Tobias's free convection with the reacting ion's own diffusion coefficient and the solution's density against its solvent's: no migration factor | In an unsupported salt (copper sulfate alone) migration raises the limit up to about twice (Hsueh and Newman 1970); a galvanic cell runs far below its limit, plating with acid has the support the correlation was measured in |
| A gel obstructs nothing (Stage 110): what is dissolved in agar moves as in its water, its conductivity the water's | Agar at a few per cent slows small ions by some per cent (its fibres' volume and tortuosity); a bridge's resistance and its leak into a beaker by that much |
| No gas is dissolved at an electrode (Stage 139): a gas a couple makes forms as a bubble of itself at the layer's pressure and rises off; a couple that would use a gas (hydrogen oxidised, oxygen reduced) runs nothing that way | Hydrogen and oxygen dissolve a little, supersaturate the film at an electrode before bubbles form (some tens of millivolts more), and a dissolved gas carried to the other electrode is used there |
| Copper's exchange current in acid (Stage 139, the user's choice): two paths, Parsons' (neutral) and Mattsson and Bockris's first order in H⁺, calibrated so their sum meets each source in its own solution | What acid does to copper's kinetics is its anions' and the surface's (Cu⁺ adsorbed, sulfate's complexes), not a simple order in H⁺; between neutral and 1 N acid the model's i₀ is an interpolation |
| No oxygen on graphite (Stage 139): its couple is not listed; an anode in iodide oxidises the iodide | Graphite gives oxygen in a solution without iodide (with its own corrosion to CO₂), some 0.4 V over water's potential |
| The gas an electrode makes bubbles up through its vessel's liquid as a reaction's does (Stage 151), not as a plume at the rod | Hydrogen leaves a cathode as a column of fine bubbles rising from the rod, stirring the liquid beside it |
| The electrons' enthalpy is taken at 25 C at every electrode (Stage 151) | Each electrode is at its own liquid's temperature; the difference (a Thomson-like heat of microjoules) is a convention's |
| An LED's light (Stage 140): its spectrum by its current, as bright against the room as a lamp at its full power at its test current (judged by eye); its V I all to the room | Its luminous flux is some 12 mlm at 10 mA, its wall-plug efficiency about 0.3 %: nearly all of its V I is heat in its junction |
| A porous pot's cell (Stage 140) holds some hundreds of ohms inside (its divider's slab and its liquid's paths): two light an LED at a couple of milliamperes | A telegraph's Daniell cell was 3 ohms (1911 Britannica); a beaker's school cell is tens to hundreds |
| A salt bridge is one slug of gel (Stage 110, the user's choice): what crosses at one end mixes through its whole length at once | A real bridge's ions take weeks to cross 10 cm (L²/D); a beaker's ions reach the other only after the bridge has taken up a share of them comparable to their trace: below a reading's last digit over a lab's hours |
| An electrode is a rod (Stage 110, the user's choice), a uniform surface over its immersed height in each layer: no edge effects, no roughness, no deposit's own area | A strip's edges and a rough deposit carry more current where the field crowds; the cell's total and its EMF are unchanged |
| A metal in a solution of a more noble metal's ions both cements by its grains' surface law (§7) and, as an electrode, by its mixed potential: the two are separate models of one reaction (Stage 110) | A zinc rod in copper sulfate corrodes by the first alone while no circuit joins it; joined, the circuit's current adds the second |
