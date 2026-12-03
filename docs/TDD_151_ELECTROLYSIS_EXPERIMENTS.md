# TDD 151: Electrolysis's lab and experiments (Stage 151)

## The request

Stage 139's lab half. The user chose, 2026-12-03, to land Stage 139's core alone ("Land the core now", for the
refactor session's core lane waited on it), and its lab and experiments became this stage (`docs/TDD_139_ELECTROLYSIS.md`,
phases 139.5 to 139.7). Curriculum experiment 49 (copper plated, Faraday's constant) and the visible experiment of the
2026-12-02 plan: potassium iodide with phenolphthalein, the two sides of a beaker coloured differently by the current.
The supply is built as the electrode and the meter were; the refactor's T-LAB-5 takes the three kinds together later
(agreed with the refactor session).

## Phases

| Phase | Work | State |
|-------|------|-------|
| 151.1 | A bench supply (`kind: supply`, a Korad KA3003) and the multimeter's mA input (a Fluke 177); `supply` command; readings, report, save, conditions, notebook; a rod weighed on a balance; a rod's circuit energy to the room | done |
| 151.2 | The screen: jacks as a list an instrument draws (the meter's com, mA and v; the supply's + and -), leads from jack to jack, the supply's displays and typed settings | done |
| 151.3 | `electroplating`: bench, tutorial, a tutorial's `step_s`, a supply's settings as quantities; strict, as a person, free | done |
| 151.4 | `iodide_electrolysis`: graphite rods, the circuit with several couples on a rod and thin layers (below), graphite drawn, an electrode's gas as bubbles; strict, as a person, free | done |
| 151.5 | Docs, the commit gate and the pre-land, the user's sign-off | done (2026-12-03) |

## What the iodide experiment found in the circuit (Stage 110's, fixed here)

Graphite in potassium iodide runs three couples on one rod (water's hydrogen, the acid's, iodine's), and its current
passes through thin layers of a split vessel's columns. Each was found by an invariant, the cause read, and the rule
made general:

- **J1** compared each electrode leg with every record on its contact: with two couples' legs on one contact it fired.
  Now each contact's legs together against its records together.
- **The Newton step** failed where no branch gave a node a slope (every couple at it blocked that way, a supply at its
  current's limit): a singular Jacobian, so no current that step. A floor of 10⁻⁹ S on each node's diagonal sets the
  step's direction; the residual is the law's own.
- **Heat**: a couple whose current was under a quantum this step (hydrogen from the trace of H⁺) lost η Q that the
  solver did not book (J4 per cell). Every interface's heat is booked now.
- **The room** took 27 quanta less than the loads' V Q (J4): each interface's reversible heat held its electrons'
  enthalpy at its own liquid's temperature, and the electrons cancel over the circuit only at one. Taken at 25 C (nought
  on the hydrogen scale): §20.
- **An ion's enthalpy** moving between cells at different temperatures was reckoned at each cell's own, the difference
  to the room. It is carried now from the cell it leaves, the cell it enters taking the difference as heat.
- **Shares** (J3): a thin layer between two others (1,319 quanta of potassium) passes the whole current, but each
  segment's ions were capped at half of what the cell giving them held, the rest put on whichever ion had room
  (phenolphthalein's, 24,171 quanta against its share of 1). Placed by transport number alone now: what a layer gives
  on it takes in at once (the entry refuses any cell left short).
- **Against its current** (J2): a couple that would take more than half of its reactant (hydrogen's H⁺) zeroed every
  interface's extent but not the segments', which then carried the balance against their currents. That interface
  alone is held to it now, before the electrons are balanced.

## Measured

- Fluke 175/177/179 User's Manual (read): the 177's DC volts ±(0.09 % + 2) on 6.000 V and 60.00 V; DC amps 60.00 mA
  and 400.0 mA, ±(1.0 % + 3); burden 2 mV/mA. Gated: `measured: the multimeter's mA input reads within a Fluke 177's
  stated accuracy, and the supply's within a Korad KA3003's`.
- Korad KA3000 series datasheet (read): set and read to 10 mV and 1 mA, ±(0.5 % + 20 mV), ±(0.5 % + 5 mA). Same gate.
- Djurišić and Li 1999 (refractiveindex.info, Djurisic-o): graphite's normal reflectance 0.285 to 0.370. Gated:
  `measured: graphite's normal reflectance is Djurisic and Li's`.
- The plating: ten minutes at 0.2015 A plates 39.8 mg, Faraday's 39.82 (`supply lab: the cathode weighed before and
  after...`).

## Open

- **A plume at the rod**: an electrode's gas bubbles up through the whole liquid, as a reaction's does; a column of
  bubbles at the rod's x (the plan's closed-form chord beside `bubbles_at`) is not drawn.
- **(Stage 155: fixed, `docs/TDD_155_ELECTROCHEMISTRY_FOLLOWUPS.md`)** 0.3 A through potassium iodide left, after some 500 steps, a thin layer 0.013 K past its network's warmest
  cell after heat conduction (T1). `conduct_heat` solves its network implicitly from each cell's heat capacity at the
  step's start; a thin layer of little liquid heated by the current is far from linear there. The experiment runs at
  0.1 A (a classroom's pencil-lead current), where three minutes hold every invariant.
- **(Stage 155: the experiment lays a divider)** The two sides mix within minutes (Stage 112's exchange by their densities, no divider): the colours are a few
  times apart while the current runs, not kept apart as in a U-tube. A divider (a porous pot) would keep them.
- Graphite as a rod's polycrystalline (rougher, the extraordinary ray mixed in) not read.
- A supply's or a meter's settings rigged to a controller (the plan's "a controller can hold a current"): not yet.
