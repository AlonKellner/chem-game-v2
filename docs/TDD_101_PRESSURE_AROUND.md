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
  product does not depend on the pressure), the air's properties in a wall's convection and a flame. A liquid's data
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

(Phase 101.3: to be written as it is built.)

## Phases

| Phase | Topic | Status |
|---|---|---|
| 101.1 | The core: a world's room pressure, each cell's record, every ambient use of P_ATMOSPHERE; bit-identity at 1 atm; closed forms at 70 kPa | Done |
| 101.2 | The lab: a bench's `room.kpa`, saved and loaded, readouts and gauges; an experiment of boiling up a mountain | Done |
| 101.3 | The bell jar, its stopcock, the vacuum pump (a core process with its work and its entropy), its gauge; experiments | |
| 101.4 | Documents, the commit gate and the pre-land, the user's sign-off | |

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
## Found

- **An open cell's fullness was judged at one atmosphere in three places** that gave no cell's record: the expelled
  gas's check (`gas_excess`, T1's "not over-full"), the settling's fill, and F1's enthalpy of a crossing. Each now
  reads the world's room.
## Open
