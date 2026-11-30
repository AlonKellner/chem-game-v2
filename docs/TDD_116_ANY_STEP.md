# TDD 116: Every process at any step's length (Stage 116)

## The request

The second of three stages toward the user's speeds (2026-11-29: 600x truly, a ceiling of 1,000,000x or more, slowed
to a millionth; the contract "converged": halving every step changes each measured result by less than its
instrument's resolution, conserved quantities exact). Stage 115 gave the lab a clock in ticks and steps of any length;
this stage makes each process right at any length, so that Stage 117 can choose the length by what is happening.

The user's decisions on the way (2026-11-29, "I approved, proceed to follow your recommended approach"):

- **The contract, refined**: each scenario is held to its own small-step limit (a step of 1/240 s or less), within the
  larger of the instrument's resolution and the model's own spread there: some of the model's choices are discrete (a
  column's layers split and merged, grains counted) and move a result between neighbouring small steps.
- **The order**: the couplings that a step's length shows, one by one: a gas at a mouth with its dissolving, boiling's
  latent heat in the heat solve, the plungers' and the closure's pressures.
- **The Stage 2 sweep's extremes** (UX6) within what the energy integers resolve of a cell: a quantum an edge over its
  heat capacity (a speck of a billionth of a mole cannot be held closer).

## The measurement: `chem_tool converge SESSION [STEP_S...]`

A session (`data/converge/*.json`, a bench and a script of commands and waits) played at steps of each length; every
wait to its seconds exactly (its whole steps, then one of what is left), every other command's own steps at 1/60 s, and
after each command what an instrument reads of each vessel (temperature 0.1 C, pH 0.01, pressure 0.1 kPa,
conductivity 0.5 %, each substance in each phase 0.01 g) against the first length's run: the largest difference in
resolutions, and where. `CHEM_CONVERGE_SHOW=<item>` prints an item's every reading. Eleven scenarios: the demo's three
stages, ice melting and in water, the salts' heats, copper oxide in acid, a seed, the freezing bath, Le Chatelier's
tubes, the iodine clock, a split vessel, hydrogen into a syringe, the syringes.

## What was found, and done

- **Heat conduction was edge by edge.** Each edge relaxed its two cells exactly, one after another: over a long step the
  last edge won (a flask between a flame and the room came out 250 K colder at steps of 10 s). Now (GAME_SPEC §5) each
  network of cells joined by conducting edges is solved at once over the step, its capacities and conductances as the
  step begins: one or two cells in closed form (exactly); up to 64 by backward Euler over the step and over its two
  halves, extrapolated (second order), each solve direct by an elimination kept in the network's own terms (Grassmann,
  Taksar and Heyman's: every pivot a sum of positive terms, nothing lost to a difference however stiff); a larger
  network, or one whose solution would take a cell past the network's extremes or make less entropy than nothing, edge
  by edge as before. A link's heat on the tree of each network's strongest links is what the cells' balances leave it
  (an edge of 1e9 W/K at a speck: a difference of large terms lost a microjoule); each link whole with its remainder;
  a network at rest moves nothing. The step's cost +29 % against main's (Jacobi's eigenvalues, tried first for
  exactness to 64 cells, cost +132 %).
- **T1's heat by the maximum principle.** A network passes heat through a cell across a difference too small to see
  (a 114 K cell between a 114 K reservoir and a 373 K cell through 1e9 W/K): no reading of an entry's ends can judge
  it. A conduction's entries are marked (`LedgerEntry::conducted`); their run holds that no cell ends past the hottest
  or the coldest of its network and its reservoirs as the run began, within a quantum an edge and one a cell of the
  network over the cell's capacity; any other heat as before.
- **What is under a quantum was lost.** A gas crossing a mouth a few quanta a step, a solute across a layer, were
  rounded toward nought each step: the shorter the step, the more lost. Now carried (`Simulation::carry_over`, keyed
  by process, edge and species: saved, digested, dropped in a step that does not carry the flow).
- **An expulsion took a quantum of every gas a step.** A rigid cell over-full expels its gas rounded up, so it is never
  left over-full: a gas a few quanta of the mixture's (CO2 in a cuvette's headspace, a share of 0.04 of a quantum a
  step) left a whole quantum every step, 44,400 of them at steps of 1/120 s. What the rounding took past the share is
  now credited to the next step's. Pure water's conductivity in the iodine clock: 0.73 to 0.90 uS/cm across steps of
  1/120 to 1/10 s before, within 0.006 of a resolution now.
- **The apparent heat capacity, tried and withdrawn.** A cell standing at an equilibrium (or a fast surface reaction,
  water_freezing) given its latent heat as capacity in the heat solve brought ice's melting to agree at every length,
  but gave a cell the heat before the equilibrium that would take it had run: where the probe misjudged what a phase
  change can take (a liquid near a vacuum in a tube), 14,000 K. Withdrawn; Stage 117 shortens the steps while a cell
  stands at a phase change instead.

## Phases

| Phase | Topic | Status |
|---|---|---|
| 116.1 | `chem_tool converge`, the scenarios, the first map | done |
| 116.2 | Heat conduction as a network; T1 by the maximum principle; the sweep's extremes | done |
| 116.3 | What is under a quantum carried; an expulsion's rounding credited | done |
| 116.4 | A split vessel's column capped at 32 layers a side (it grew without end at steps of 0.1 s) | done |
| 116.5 | The closure's halving floor a time, a tube's evaporating top a rate (the tubing session's notes) | done |
| 116.6 | `lab/converge` shared by the tool and the gate's test (the iodine clock, a flask heated, copper oxide in acid) | done |
| 116.7 | Spec, CHANGELOG, goldens re-recorded with the user's approval (2026-11-30), `make gates` | done |

## The map at the close

Each scenario's largest difference from its run at 1/120 s, in resolutions (the model's spread at 1/60 s in brackets
where it is over one):

| Scenario | 1/60 s | 0.1 s | 1 s | 10 s |
|---|---|---|---|---|
| demo | 0.21 | 2.2 | 59 | 536 |
| heating_curve (spread 20) | 20 | 21 | 19 | 3.2 |
| solution_heat | 0.003 | 0.016 | 0.06 | 1.1 |
| rate | 0.00004 | 0.0005 | 0.005 | 0.05 |
| seed | 0.0003 | 0.004 | 0.06 | 0.73 |
| freezing_point | 0.07 | 0.75 | 2.3 | 64 |
| lechatelier | 0.003 | 0.017 | 0.19 | 1.8 |
| iodine_clock | 0.003 | 0.006 | 0.06 | 0.75 |
| sides | 0.75 | 8.5 | 0.72 | 0.55 |
| hydrogen_volume | 0.003 | 0.02 | 0.38 | 26 |
| syringes | 0.013 | 0.82 | 6.0 | 8.1 |

## Open

- **The coupling errors at long steps** (Stage 117): the demo's distillation from 1 s (the condenser's latent heat
  against its conduction), the freezing bath and the hydrogen flask at 10 s, the syringes' pressures from 1 s: each
  where a state changes fast within a step. Stage 117's controller shortens the step there.
- **The split vessel at 0.1 s**: 8.5 resolutions (the sides' join a little later; it agrees at 1 s and 10 s). Not
  found.
- **The step's cost** +29 % against main's (the network's solve).
