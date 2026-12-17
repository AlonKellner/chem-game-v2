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

Every experiment on a Bunsen's bench (29) and both sessions, against the records of main. 23 have a tutorial; each
completes strict, at a person's pace and free.

**No answer of a report leaves its tolerance.** Those that moved by more than a thousandth:

| Experiment | What | before | now | tolerance |
|---|---|---|---|---|
| dumas | the unknown's molar mass, g/mol | 45.49 | 45.57 | 25 % |
| specific_heat | the metal's, J/(g K) | 0.972 | 0.996 | 20 % |
| manometer | the mercury, mm | 40.38 | 41.17 | 1.5 |
| quota | the share that crystallized, % | 60.43 | 60.31 | 3 |
| boiling_point | how much higher the solution boils, K | 0.969 | 0.968 | 0.25 |

**What moved most in a vessel** (at the same step of each):

| Experiment | What | before | now |
|---|---|---|---|
| alum | the dish when the alum is burnt, C | 495 | 471 |
| magnesium_oxide | the crucible off the heat, C | 1661 | 1596 |
| carbonate | the dish when the malachite is black, C | 458 | 438 |
| hydrate | the dish when the salt is white, C | 394 | 381 |
| rate | the warm beaker past 60 C, by its glass's heat, C | 60.8 | 65.6 |
| boiling | the water left in the beaker, g | 198.6 | 195.2 |
| demo | the distilled water handed in, g | 27.9 | 38.9 |

`qualitative`, `flames` and `vapour` keep their readings within a few resolutions.

**Three experiments were changed**, each because it counted on a flame no Bunsen has:
- `demo` (tutorial and session): its acid boiled in an open flask over a flame a fifth open, 92 W then and 219 W now,
  which left too little water to distil. It is warmed to 95 C and the flame put out: the oxide is gone in minutes and
  50 g of water are kept, not 39. Two steps more (38).
- `solubility`: a valve at 0.46 to 0.97 % was a flame of 2 to 5 W. A Bunsen's least is 340 W, so the crystals went at 83
  to 93 C, not 40 to 61. Its burner is a micro-burner now (10 mL of gas a minute, some 5 W), 30 to 90 % open: 40.2, 48.4,
  55.7 and 60.5 C, against 40.4, 48.6, 55.5 and 60.6. `chem_tool verify` passed it while it was wrong: its answers are
  read by hand, and only its test in `test_experiments.cpp` works them out.
- `boiling_point`: its solution boils away twice as fast, so "it holds still" is within 0.01 K a reading, not 0.005.
- `cold_flask` and `cold_finger` had a weak burner as a small conductance; it is a small flame now, 35 mL a minute.

**What the tests found**, beyond the experiments:
- A vessel with no `glassware` was read as one of no size (its capacity is only a balloon's) and took almost no heat. It
  is the cylinder its nominal volume makes now, near the beaker's (`test_bunsen`).
- A flame's metals shone at its zone's temperature: 20 C while a tutorial held the clock, so a wire showed no lines.
  They shine at the flame's own 1927 C (`flame_c`).
- A burner just shut still said it heated the room.
- The tutorial recorder proposed "the burner is above 736 C" beside its valve: it leaves a burner's temperature out.
- Magnesium in a lidded crucible used to be past 1000 C in two minutes. Now its floor stands near 800 C: shut, the ribbon
  smoulders, half of it oxide in a quarter of an hour; its lid lifted at four minutes (708 C), it flares to 2400 C.
- Water under 70 kPa boils at 89.98 C (the table: 89.95), not the 90.27 the reservoir's greater heat held it at.
- The room's air settles 0.7 K warmer and 0.25 % thinner with a burner wide open, which a balance reads as a milligram
  on an empty 250 mL beaker.
- A controller that holds a flask at 60 C needs some 7 W, and a Bunsen's least flame gives many times that: it opens and
  shuts the valve. Settled within 0.04 C in an hour's run of sixtieths; a swing of 0.4 C at 60x and 1.5 C at 600x, where
  a burst lasts a step. It overshoots by 4.8 to 6.8 C on the way (under 5 before).
- A flask warming 2 K a second is 0.12 K off at steps of half a second against a sixtieth (0.1 K is its thermometer's
  resolution); within it at a quarter. The convergence test holds a quarter of a second now.

**The speed.** The steps of each experiment are as many or fewer (malachite 1,983 to 1,272, hydrate 1,385 to 1,147,
magnesium 6,450 to 5,535), and the time of the CPU is the same.

## 6. Phases

| Phase | What | State |
|---|---|---|
| 1 | The sources read, methane and its reaction in the data | done |
| 2 | The kernel's feed, BF1, its tests | done |
| 3 | The lab's burner, its knob, its account, its tests | done |
| 4 | The evidence: every Bunsen experiment, both sessions, the speed | done |
| 5 | The records, with the user's approval | done |
| 6 | The user's look | signed off 2026-12-16 |

**Their pace** (2026-12-16): four experiments take more steps than their record of before the gas burned, and were recorded again. `boiling` and `mountain` heat a sample longer at 10x (566 steps for 501, 369 for 309). At the 100x setting the burner under the vessel is followed closer: `manometer` 83 steps for 48 (its air heats faster), `boiling` 136 for 116, `mountain` 89 for 66, `rate` 39 in its most for 32. Each still runs past 100x there (the slowest of three surveys 138x, the machine shared).

**On main's of 2026-12-16** (Stages 508, 509, 513, 522, 532, 533, 539 merged): the records made again, every experiment done as
before, approved by the user (2026-12-17). Where a reading's shift by this stage differs from the approved one by over its instrument's resolution:

| Experiment | Reading | Approved | Now |
|---|---|---|---|
| `copper_cycle` | the funnel cooling, C | 36.36 to 36.58 | 36.36 to 34.67 |
| `heating_curve` | the ice as the last of it goes, C | 6.14 to 7.08 | 4.70 to 4.50 |
| `magnesium_oxide` | the crucible, dry, C | 423.8 to 405.9 | 418.6 to 405.9 |
| `precipitate` | the beaker's water, g | 70.76 to 71.22 | 70.73 to 71.23 |
| `quota` | the flask's water, g | 5.96 to 5.80 | 5.96 to 5.72 |
| `demo` | the flask's water, g | 7.73 to 7.79 | 7.71 to 7.75 |
| `alum` | its ice bath, C | 0.26 to 0.31 | 0.48 to 0.67 |

The first two are read as something ends (a filter drained, the last ice gone), and that moment moved: what stands over
the flame reads as approved (the copper cycle's beaker 100.63 C, the boiling plateau 100.19 C). Magnesium whose lid is lifted
once, for ten seconds, keeps 5 mg of its 250 ten minutes on: Stage 533's flare ends cooler (`test_crucible_lab.cpp`).

On Stages 547 to 552 (2026-12-17), made once more, approved by the user: `magnesium_oxide`'s crucible 401.5 C, not 405.9, at
its step "dry, all oxide" (the moment it is dry and over 400 C: Stage 548's wetted wall; its oxide the same), and
`heating_curve`'s ice 4.60 C, not 4.50. Every other reading is the approved one, within its resolution.

Their pace on it: 14 of the 20 take fewer steps in all (`dumas` 4,158 for 4,865, `hydrate` 3,100 for 4,671), none is under 10x. Over the margin, so
their floors recorded again: `boiling`, `mountain` and `manometer` as before, and the busiest ten seconds of `dumas` (594 steps
for 459) and `quota` (215 for 195). On Stages 547 to 552 `heating_curve` too: 2,994 steps in all for 2,768, 2,126 for 1,892 at the 100x setting.

**The train's first gate failed** (2026-12-17), on four things. The save's schema and `heating_curve`'s pace floor were old, and
the shares of `mixtures`, `mountain` and `specific_heat` were not marked pending: their records moved. The fourth was a fault of
the lab's notices, older than this stage: the demo's flask said its crystals stopped growing, and one step later that they
grow, though they grew throughout. A step that a command's end cuts short can be a whole reading of the detectors. Next to
nothing moves in it: it is short, and while a growth slows, what the long step before it took too much (Stage 175's correction,
some 10⁻⁷ mol) is paid back from it first. The demo's new cue ended a command there. "Stopped" is now said once two readings in
a row saw nothing (`test_notices.cpp`: a crystal dissolving at 50 s a step, its commands ended ten ticks past a reading).

## Open

- All the heat enters the glass at its lowest ring; a real flame warms the sides it runs up.
- A low flame's heat into a pot is over-read by some 7 % and a full one's under-read by some 5 %, against the one source
  found. No measurement of a Bunsen under a beaker was found.
- A weaker burner is drawn as large as a Bunsen's flame, as it was: `cold_flask`, `cold_finger` and `solubility`
  (T-BURN-4 parts gas and air, T-BURN-8 brings smaller burners).
- With the clock held, the readout says the flame's zone is as cold as it was: it burns once the clock runs.
- The room is closed: an hour of a burner wide open leaves some 3 mol of carbon dioxide and 7 of steam in its 1000 of air
  (a lab changes its air several times an hour). No experiment reads it.
- A flame that runs out of oxygen sends its gas out unburned and is still drawn (T-BURN-5).
