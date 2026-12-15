# TDD 514: A Bunsen that burns its gas (Stage 514; T-BURN-3)

## 1. The request

`docs/roadmap/BURNERS.md` T-BURN-3 (R-BURN-2; the track approved 2026-12-14, this stage taken 2026-12-15: "start
T-BURN-3"). The lab's Bunsen was a reservoir at 1927 C through 0.25 W/K times its valve: it used no gas, took no oxygen,
made no carbon dioxide and no water, and gave a crucible as much heat as a litre beaker. The user's decision 2: the
Bunsen benches' records move, with the reservoir kept as a knob's ideal limit and the evidence brought before any record
is made again.

## 2. What was read (2026-12-15)

| What | Source | Read as |
|---|---|---|
| Methane's hf, S, cp | NIST Chemistry WebBook (Chase 1998) | the table |
| Methane's diffusion in nitrogen | NIST TN 2279 (2024), Table 1a | the table |
| Methane's overall burning rate | Dryer and Glassman 1973 | its abstract, as the US EPA's HERO record prints it |
| A natural gas flame's stagnation-point heat over the laminar law, 1.2 to 1.8 | Horsley, Purvis and Tariq 1982 | cited in Remie's thesis (TU Eindhoven 2007) |
| A flame's heat into a pot, 250 to 600 W | Laguillo, Ochoa and others 2021, Fig. 12 | the figure's points (the University of Cantabria's open copy) |

Not used:
- Westbrook and Dryer's 1981 row for methane: papers that cite it print different factors and orders, one of them a
  negative order in the fuel, which has no limit as the gas runs out.
- A thesis's wall fluxes under premixed impinging flames: integrated over its plate they are more than its flame's power.
  A published wall flux is held to its own flame's power before it is taken.

## 3. The design

- **The flame is a flow.** A zone whose gas comes, burns and leaves by rates holds some milliseconds of gas, so what it
  holds is the step's, and a step short enough to follow it would stop the clock (the spirit burner holds the step to
  1/60 s). `Simulation::feed_flames` burns a step's gas as it comes, before the heat solve: the main's gas in, its oxygen
  from the air, the reaction to the end of the one or the other, the products out at the air's temperature. All the heat
  stays in the zone and the heat solve passes it on over the step. The pot of `test_gas_burner.cpp` takes 28,787.35 to
  28,787.48 J at steps of 1/60 to 10 s.
- **Conservation is the ledger's**: transfers and one transform, as any process; invariant BF1 reads them back.
- **Three conductances** (`lab_burner.cpp`), set each step from what the burnt gas carries a kelvin: into the vessel, the
  plume, the light. The vessel's share is an exchanger's, `1 - exp(-UA / C)`: it cannot take more than the gas carries.
- **The valve** is Stage 313's: a fifth of the gas at its least, all of it wide open, the primary air with it.
- **A weaker burner** is a bench's `gas_ml_min`.
- **The knob H11** (`burner.gas`) off is the reservoir as it was: 224.6 W at half valve, 1927 C. It is in the textbook
  preset. H9 (its losses off) sends all its heat into the vessel (570.1 of 570.3 W).
- **A flame's metals shine at its own 1927 C**, not at the zone's temperature: a bench whose clock is held (a tutorial
  waiting for a gesture) has burned nothing yet, and its drawn flame had no sodium in it.

## 4. What it gives

A vessel holding water, cold, W into it (and its part of what is released):

| | a fifth open (342 W) | wide open (951 W) | before, wide open |
|---|---|---|---|
| a crucible, 30 mL | 123 (36 %) | 180 (19 %) | 475 |
| a beaker, 250 mL | 219 (64 %) | 408 (43 %) | 475 |
| a conical flask, 250 mL | 229 (67 %) | 440 (46 %) | 475 |
| a beaker, 1 L | 260 (76 %) | 557 (59 %) | 475 |

A fifth open gave 95 W before. So a small thing heats more slowly, a wide one faster, and a low flame is livelier: a
real Bunsen cannot be turned down to a few watts.

## 5. What moved

@@EVIDENCE@@

## 6. Phases

| Phase | What | State |
|---|---|---|
| 1 | The sources read, methane and its reaction in the data | done |
| 2 | The kernel's feed, BF1, its tests | done |
| 3 | The lab's burner, its knob, its account, its tests | done |
| 4 | The evidence: every Bunsen experiment, both sessions, the speed | @@P4@@ |
| 5 | The records, with the user's approval | |
| 6 | The user's look | |

## Open

- All the heat enters the glass at its lowest ring; a real flame warms the sides it runs up.
- A low flame's heat into a pot is over-read by some 7 % and a full one's under-read by some 5 %, against the one source
  found. No measurement of a Bunsen under a beaker was found.
- A weaker burner is drawn as large as a Bunsen's flame, as it was: `cold_flask`, `cold_finger` and `solubility`
  (T-BURN-4 parts gas and air, T-BURN-8 brings smaller burners).
- With the clock held, the readout says the flame's zone is as cold as it was: it burns once the clock runs.
- A flame that runs out of oxygen sends its gas out unburned and is still drawn (T-BURN-5).
