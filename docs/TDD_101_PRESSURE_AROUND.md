# TDD 101: The pressure around (Stage 101)

GAME_SPEC §6 ("The room's pressure"), §13 ("A bell jar"). Of the plan the user approved on 2026-11-28 ("Stage 101:
the pressure around"): the room's pressure a world's own, not a constant; a pressure and vacuum chamber, as the
user asked ("that's the way these kinds of experiments would have happened in real life, where you can't change the
pressure of a room on command").

## Design

### The room's pressure (the core)

`P_ATMOSPHERE` (101 325 Pa) does three jobs today, and the code relies on their being equal (mapped in phase 101.1,
below): the reference of a sealed cell's energy (`E = U + P_atm V`, and a pressed layer's, a void's, an interface's
work, a plunger's back), the pressure an open cell stands at (its gas's volume, its gas's activity, boiling, a
conduit's open end), and the pressure the data are measured at (a liquid's density and compressibility, a gas's
diffusivity, the air's properties). An open cell stores its enthalpy, `E = H`, which is `U + P V` at the reference
only while the reference is the open pressure: the first two cannot be parted. So:

- **A world's room pressure** (`World::room_pressure()`, set by `World::Builder::set_room_pressure`, saved) is the
  first two, everywhere. **`P_ATMOSPHERE`** is the third alone.
- **Each cell's record carries it** (`CellMeta::room`, set by the world for every cell it makes): every function of a
  state that is given a cell's record reads its room from it. Given none (`nullptr`), a function reads one
  atmosphere: the open cell of a room at one atmosphere, as before. In the world every call is given its cell's
  record, or, for "as an open cell", the world's open record (`World::open_meta()`).
- **What stays at one atmosphere**: a gas's diffusivity and its molar density in the open mouth's exchange (their
  product does not depend on the pressure), the air's properties in a wall's convection and a flame. Not the
  buoyant exchange's (Stage 111's, merged in): a volume a second carries the moles of the pressure it is at, the two
  cells' mean as the exchange began (chem-game-v2-67's point). Stage 111's gas driver at a surface, its report, and
  the lab's gas density read the room's (or the cell's own). A liquid's data
  are taken as the room's (its volume at 70 kPa is 1.4e-5 too large; §20).
- **The functions that take a pressure** (`at_pressure`, `held_at`, `volume_at`, `piston_move`) take the room beside
  it (the closure's `Closing::room`; an open end's node stands at it). The probe of an affinity (`AffinityProbe`), a
  mixture's gas ratio and an open cell's `Thermal::pressure` read the cell's room.
- **The gate**: at 101.325 kPa every state to the bit (every golden record unchanged); at 70 kPa an open beaker boils
  at the model's own saturation temperature for 70 kPa, a sealed flask opened there is at 70 kPa, every invariant on
  every step under the random hands.

### The room's pressure in the lab (phase 101.2)

- A bench's `room.kpa` (1 to 1000, one atmosphere unless it says) is the world's (`World::Builder::set_room_pressure`);
  a save keeps it (`bench.room_pa`, only where it is not one atmosphere: a save of a room at one atmosphere as
  before). The lab's air in a vessel, a tubing's air, a stem's void, the burst and the pop, a sealed vessel's gauge,
  the balance's air (its buoyancy), the readouts' gas volumes and the debug facts read it. What the lab reads as an
  open cell is given the world's open record.
- The experiment `mountain` (`data/benches/mountain.json`, `data/tutorials/mountain.json`).

### The bell jar and its pump (the lab, and a process of the core)

**The pump, a process of the core** (`Simulation::pump_gases`, after the work of a step):

- A pump is an edge from the vessel it empties (a) to where it blows (b), made one by `World::set_pump(edge, sweep,
  least, efficiency, work)`: its sweep (m^3/s), the least pressure it draws to, its isothermal efficiency, and an
  edge from a reservoir of work (the mains) to b. Its edge takes no phase (it is no gas path: the vessel stays
  sealed) and only it moves gas along it.
- Each step it moves `(P_a - P_least) S dt / R T_a` moles of a's gas at a's composition (a displacement pump: its sweep
  at the inlet's pressure, less what leaks back past it; at most half a's gas a step), its quanta carried over
  between steps, carrying their enthalpy at a's temperature (what stays expands and cools, as a gas let out does).
- **Its work** is the isothermal compression from the pressure a is left at to b's, over its efficiency, `n R T ln(P_b
  / P_left) / e`, from the mains, heat in b. From the pressure a began the step at (the first trial), a step's sweep
  came up to b's pressure from a's falling one unpaid: at `P_a = P_b` the first step's work was none and the world's
  entropy fell by `n R (P_a - P_left) / 2 P_a` (5.5e-6 J/K: worked by hand to 2e-3 before the fix). From `P_left` it
  is paid at least, at any efficiency.
- **Invariant U1** (GAME_SPEC §18): a pump moved its giver's gas alone, within its sweep at the pressure it found, left
  it at no more than that, carried its gas's enthalpy at the giver's temperature, did the work its compression over
  its efficiency is, and the ledger along its two edges is what it reported; nothing else moved along its edge. T1
  does not hold a pump's edge to "over-full".

**The bell jar in the lab** (`data/glassware.json` `bell_jar`):

- A tubulated bell jar on its ground plate: a vessel of the glassware (its profile a bottle's: a straight wall, a dome
  to a short neck), filled with the room's air, given no open mouth. Its neck's stopper holds a **stopcock**, its
  `cap` control (the screen's slider, as a burette's stopcock is): open, a conduit of its bore from the jar to the
  room's air (no gas path: the jar a node of the closure, the air coming in as fast as its bore lets it); shut, none.
- Its plate's port is the **vacuum pump**'s inlet, a control of its own (`pump`: on or off), blowing into the room's
  air; its work from the mains. Its sweep, its least pressure and its efficiency are the jar's data (design).
- **What stands in it** (`stand`, Stage 71) stands in its air: an open vessel's mouth is joined to the jar's cell, not
  the room's air, so it is sealed with the jar, its gas the jar's. Taken out, its mouth opens to the room again. A
  jar is lifted (to stand a thing in it or take one out) only at the room's pressure, as the air holds a pumped jar
  down on its plate; a vessel under it is reached by nothing else (no pouring, no burner).
- **Its gauge**: the jar's pressure, read as a sealed vessel's (the readout's kPa).

## Phases

| Phase | Topic | Status |
|---|---|---|
| 101.1 | The core: a world's room pressure, each cell's record, every ambient use of P_ATMOSPHERE; bit-identity at 1 atm; closed forms at 70 kPa | Done |
| 101.2 | The lab: a bench's `room.kpa`, saved and loaded, readouts and gauges; an experiment of boiling up a mountain | Done |
| 101.3 | The bell jar, its stopcock, the vacuum pump (a core process with its work and its entropy), its gauge; experiments | Done |
| 101.4 | Documents, the commit gate and the pre-land, the user's sign-off ("Let's land this and proceed", 2026-12-01; Stage 132 documented at their request) | Done |

## Measured

- At one atmosphere: every golden record and every ctest entry unchanged (the commit gate's 1149 entries).
- At 70 kPa (`native/tests/test_room.cpp`, and in `test_tube.cpp`, `test_closure.cpp`): the table boils water at 90.27
  C (the steam tables' 89.95: the table's saturation is within 2 % of NIST's, Stage 5's K1), 100.44 C at one
  atmosphere; an open flask over a flame comes to it and stays within 1e-5 K while it boils away; a litre left
  open holds 0.0282377 mol of air at 25 C (`P V / R T`: the same to 1e-10); sealed there it stands at 70 000 Pa and
  warmed rises as a gas at a volume; a syringe of 40 mL of air sealed at one atmosphere, its plunger free, goes out
  to 56.9 mL (Boyle's 57.9: its friction holds it 1.2 kPa over); a barometer of mercury stands 525.408 mm (`(P_room -
  its depression) / rho g`: 525.415); hands at random on three syringes of water and air, 2400 steps twice: every
  invariant on every step, no solve nested.
- In the lab at 70 kPa: a 250 mL beaker of 200 g of water at full flame boils at 90.00 C (its column's mean: the
  table's 90.27 at its surface), 90.02 C a minute on; saved boiling and loaded, the same digest. The experiment
  `mountain` completes strict, followed and played as a person; its water boils at 89.7 C as it records.
- The pump (`native/tests/test_room.cpp`): a 3 L jar of air held at 25 C, 0.5 L/s to 200 Pa, at 10 s stands at 19 122
  Pa (the displacement law's 19 300: its gas let out cools by up to 2 K before the glass warms it back), its work 306
  J, between the isothermal compression's bounds over its efficiency; switched off, warmed back, it holds to 1e-5. Its
  first step from one atmosphere: the world's entropy rises by 1.6e-5 J/K (it fell by 5.5e-6 with the work reckoned
  from the step's start). 50 g of water at 60 C in the jar, pumped 40 s: 38.3 C, the jar at 6.66 kPa against its
  steam's 6.72.
- The bell jar in the lab (`native/tests/game/test_room_lab.cpp`): its stopcock open, its pump holds it at 99.7 kPa;
  shut, 2.90 kPa in 20 s; pumped, it is not lifted ("the air holds it down"); let in, 101.325 kPa in 30 s; saved
  pumping and loaded, the same digest. 30 g of water at 40 C under it, pumped 60 s: 0.90 g boiled away, the water
  at 23.3 C (16.7 K cooler; its latent heat over its own heat capacity and its glass's: 15.5 K), the jar at 2.839 kPa
  against its steam's 2.850 (Magnus). The experiment `bell_jar` completes strict, followed and played as a person:
  recorded at 29.7 C and 4.13 kPa (steam's 4.17).
## Found

- **An open cell's fullness was judged at one atmosphere in three places** that gave no cell's record: the expelled
  gas's check (`gas_excess`, T1's "not over-full"), the settling's fill, and F1's enthalpy of a crossing. Each now
  reads the world's room.
- **A pump's work reckoned from the pressure its jar began the step at** let the world's entropy fall (T2, by `n R
  dP / 2 P`): reckoned from the pressure it leaves behind.
- **A vessel's mouth under a bell jar exchanges gas with the jar's air** (Stage 50's exchange, down a mole fraction),
  both cells sealed: T1 held that move to the pair's pressures. T1 now leaves a move that is one of the step's
  reported exchanges, matched row by row, to E1; the pair's equalising along the same edge is held to the pressures
  still.
- **A vessel stood under a jar displaces the jar's air**: its mouth is joined to the jar once the jar is reshaped, and
  taken off the room's air first (sealed alone at the room's pressure), so what then crosses runs down the pressures.
- **The bell jar ran at real time at any speed** (the user, at the playtest): 20 s of it pumped down with water
  boiling under it took 4077 guided steps of some 5 ms, at 4.7 ms of computing each. The guide read the cooling of
  the gas a pump leaves behind (its flow work, `n R T`) and the warming of what steam the jar takes in as heat hidden
  by a phase change, and held every step to its least. Read as work on a sealed rigid cell: 1672 steps (a test holds
  it under 2000). What is left (steam through the jar's few millimoles of gas, condensing on its walls; a step's
  cost: settling's equilibria 60 %, the bath's displacement 14 %, the walls 15 %) is Stage 132's (GAME_SPEC §3).
  Tried and taken back: each transfer telling the guide what its matter's mixing did (1636 steps, at twice a step's
  cost). The flow work is the gas transfers moved (each transfer tallies it, `guide_gas_in_`), not a cell's change of
  gas: read from the change, the oxygen a reaction makes in the peroxide's flask counted too, and its steps changed.
  That showed three experiment tests reading a logged entry's time as its step over 60 (true only at 1/60 s steps):
  they read its clock (`ticks`) now.
- A tutorial step offers its gestures only while one of its checks that is not waited on is unmet: the jar's step
  checks its stopcock shut and its pump running (new item conditions `capped`, `pumping`).
## Open

- **Water boiling under a pumped jar shows no bubbles.** Its thermodynamics are the model's (it boils away at its
  steam's pressure, cooling), but the bubbles' model (`bubbles::boil`) boils from a heated floor's superheat, and a
  vessel standing in another is not given bubbles at all. A flash boil (the bulk superheated over a falling
  pressure, its vapour made in the liquid) is a model of its own: a later stage.
- Not yet (GAME_SPEC §13, A bell jar): a balloon in a jar, pressurising, the jar giving way inward.
