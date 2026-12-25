# TDD 1503: heat sees its sources: a circuit's and a carried stream's heat in the heat solve (Stage 1503)

GAME_SPEC §5 (Conduction), §9 (Cells and circuits), §6 (Drains), §3 (The step's length); REDESIGN T-CORE-3, its open
rest (`docs/roadmap/REDESIGN.md` §4 lane B, ROADMAP row T-CORE-3); R-CORE-1. On main e88ed68ff9.

**State: designed 2026-12-25, not built.** What lands with this document: the design, and the failing tests
(`native/tests/test_heat_sources.cpp`, every case `* doctest::skip()` until its phase takes the skip off). The design
keeps every clause of REDESIGN §3; it touches the kernel's heat solve, the circuit, the transfer primitive's wrapper and
the guide.

## 1. Why

REDESIGN's row: "A reaction's, a carried stream's and a circuit's heat enter the heat network as sources (a circuit's
is unseen by the guide today). First, which of the scenes still held by hidden heat are sources." Stage 483 made a
flame's zone's reactions a source in the solve, Stage 514 a burner's feed, Stage 615 every rated reaction far from its
balance (`docs/TDD_615_A_SOURCE_IN_THE_SOLVE.md`). Left: a carried stream's heat and a circuit's. REDESIGN §8 warns the
set of scenes is not known until this first task: Stage 132's 0.1 J floor (`GUIDE_HIDDEN_JOULES`) moved most hidden-heat
scenes past 10x.

## 2. What the code does today

### 2.1 The heat solve and its sources

- `Simulation::conduct_heat_once` (`native/core/src/sim.cpp:1405`): the network over the step, `C dT/dt = -K T + r`:
  one or two nodes in closed form (`psi`, `phi`), up to 64 by backward Euler over the step and its halves, extrapolated,
  on a sparse elimination (`Factors`, `factor`, `solve_with`, sim.cpp:1726-1812, Stage 168); more than 64 edge by edge.
- A source (Stage 483): heat already in a cell's integers, put there by a primitive earlier in the step. The solve starts
  the cell without it (`ts[u] = t0[u] - q / C`, sim.cpp:1572, 1612), takes `q / h` in `f0` (sim.cpp:1627), and
  subtracts it from the cell's change by its links (sim.cpp:1922). No energy moves but the links' conduction: the source
  is a matter of when, within the step, the heat is released, never of how much there is.
- Who may be a source (sim.cpp:1563-1625): a burner's feed (`fed_`, Stage 514), a passing cell's rated reactions
  (Stage 483), a measured cell's rated reactions far from their balance (`FAR_FROM_BALANCE`, 4.6 RT; Stage 615). The
  whole block is gated by `flows_.reactions > 0 && !reactions_.empty()` (sim.cpp:1563), and skipped in a network of
  more than 64 nodes or for a cell whose hidden share is foretold (sim.cpp:1588).
- What it leaves: `sources_` (every source, for T1: `StepTrace::sourced`, `native/core/include/chem/world.hpp:906`),
  `sourced_` (a measured cell's far reactions' heat, for the guide, `sim.hpp:1130`). T1 takes a sourced cell's
  temperature with and without its source among its network's extremes (`native/core/src/invariants.cpp:911-921`).

### 2.2 A circuit's heat

- The step's order (`STEP_PARTS`, sim.cpp:6408-6430): `react_first`, then `conduct` (the circuit, booked under
  `Process::Reaction`), `feed_flames`, `burn_soot`, then `conduct_heat`. The circuit runs before the heat solve.
- `Simulation::conduct` (`native/core/src/circuit.cpp:376`) gathers each liquid cell's heat in `heat[]`: a migrating
  ion's sensible heat between cells at two temperatures (circuit.cpp:905), each interface's `|eta I| dt` and reversible
  heat (circuit.cpp:1039), each access's and segment's `I (I R + emf) dt` (circuit.cpp:1073-1081). Each cell's energy is
  that heat plus the enthalpy of what it gained and lost (circuit.cpp:1093-1104), reached from the room along a tree of
  `Energy` legs (circuit.cpp:1113-1178), applied at once by `World::conduct` (circuit.cpp:1186), primitive 3.
- Since Stage 1016 (`docs/TDD_1016_THE_CURRENTS_HEAT_IS_SEEN.md`) the circuit's cells are derived again
  (circuit.cpp:1190-1200), so the heat solve starts from the temperature the current's heat brought them to: **a lump at
  the step's start**. It is in no source: the solve conducts it as a difference that stood from the step's first instant.
- **Unseen by the guide.** `World::conduct` writes the ledger only; `Simulation::transfer` (sim.cpp:5364-5383) is the
  only writer of `flows_.energy`, so the circuit's heat is in no flow. The guide's foretelling counts what came into a
  cell by `Process::Heat` alone (`foretell_hidden`, sim.cpp:5452-5465), so a phase change the current feeds is never
  foretold (sim.cpp:5492-5494); its hidden-heat note subtracts only the far reactions' sources (sim.cpp:6140); its
  `drive` is the conducted heat's (sim.cpp:6126). The rods' and liquids' cells are marked `guide_conducted_` only for
  legs that move matter (circuit.cpp:1198), not for the heat.

### 2.3 A carried stream's heat

- Every stream goes through `Simulation::transfer` (sim.cpp:5364) with the enthalpy of what it moves at the giver's
  temperature (`enthalpy_carried`): a drain (sim.cpp:2628), a spill (sim.cpp:2697), a mouth's exchange (sim.cpp:3132, `exhaust`, Stage
  302), a pump (sim.cpp:3720), a tube's slugs (`native/core/src/tube.cpp:216`), a tube's ports
  (`native/core/src/strata.cpp:6354-6358`), the columns' own moves (`stratify`), a wall's run-off.
- Every one of those parts runs **after** `conduct_heat` (STEP_PARTS, sim.cpp:6417-6428). What a stream brings past what
  its matter holds at the taker's temperature arrives as **a lump at the step's end**: the step's conduction never saw
  it, and the next step's solve starts from it as a difference that stood from that step's first instant.
- Booked under `Drain`, `Column`, `Exchange`, `Overflow`, `Work`: `came` (Heat alone) never counts it, so a phase change
  a stream feeds (steam into a syringe's or a jar's gas, hot liquor onto ice, condensate into a cold beaker) is never
  foretold. The guide sees a stream only through its temperature limit (`GUIDE_KELVIN`, 0.5 K, where the cell's matter
  changed: sim.cpp:6085-6097), which a source does not change.

## 3. The scenes: where a stream's or a circuit's heat arrives outside the solve

### 3.1 How such heat can hold a step

The guide's hidden-heat note (sim.cpp:6104-6145) counts the heat of a cell's **transforms** (`taken`: each extent times
its enthalpy). A circuit's or a stream's heat is never in `taken`. So neither holds a step by itself; each holds steps in
two ways:

1. **By the phase change it feeds** (the hidden heat it causes, never foretold, §2.2, §2.3): the note then holds the
   step to `max(0.03 K, 1 % of the drive, 0.1 J / C)` of the cell's temperature. Large cells are not held (100 g of
   water: 12.5 J a step allowed); specks are (a jar's gas of 0.23 J/K, a syringe's, a condenser's vapour of 0.01 J/K).
2. **By the temperature's limit**, 0.5 K a step where the matter changed. A source leaves this as it is (the cell's
   change over the step is the same heat); it is not this stage's to mend.

And each costs **accuracy** wherever `x = G h / C` (a cell's links over its capacity, times the step) is not small. For
heat `Q` released steadily over a step into a cell joined to a fixed temperature:

| Form | What the step's conduction carries of `Q` | at x = 0.1 | at x = 1 |
|---|---|---|---|
| a source over the step (truth for a steady release) | `Q (1 - (1 - e^-x) / x)` | 0.048 Q | 0.37 Q |
| a lump at the step's start (the circuit, today) | `Q (1 - e^-x)` | 0.095 Q | 0.63 Q |
| a lump at the step's end (a stream, today) | 0 | 0 | 0 |

The circuit's heat is conducted twice as fast as it should be at short steps; a stream's a whole step late, at any step.
Both are first order in the step (Stage 615 found the same of a reaction's heat: its splitting with conduction second
order once a source, `test_kinetics.cpp`, Stage 615's M3 case).

### 3.2 The candidates, from the code and the records

The probe this task asks for (`CHEM_GUIDE_TRACE=1 chem_tool pace ID`: each step's holder, `"hidden"` for the note,
`native/game/src/lab_step.cpp:541-549`; and `CHEM_DEBUG_CELL=name` for a cell's energy by process) **could not run on
2026-12-25**: `tools/slots.py` refused it three times, the machine full (a wait of 427 to 591 s for one slot, past
LOCAL_MOST_S), and runner jobs were out of this session's scope. What follows is read from the code, from the pace
records (`data/pace.json`: steps in each experiment's slowest 10 s sample, at 10x and at the 100x cap) and from earlier
stages' probes. Phase A's first act is the probe (§11), and the table is rewritten from it.

| Experiment | Source | Slowest 10 s at 100x (steps) | What the earlier probes found | Expected of this stage |
|---|---|---|---|---|
| iodide_electrolysis | circuit | 132 | none recorded | the current's heat a source; whether 132 is its holder is Phase A's |
| galvanic_cell | circuit | 100 | none recorded | the same |
| nernst | circuit | 110 | none recorded | the same |
| battery | circuit | 40 | its cost, not its steps (TDD 1094) | accuracy alone |
| electroplating | circuit | 16 | none | accuracy alone |
| specific_heat | circuit (an immersion heater) | 22 | Stage 1016: a step late before it | the heater's watts a source; the water's in-step loss right (§3.1's table) |
| bell_jar | stream (steam into the jar's gas, by the exchange) | 373 | Stage 471: the jar's gas, 0.23 J/K, held at the least step for 15 s by the steam's condensing (31 W); Stage 132: "the jar's hidden heat" | the condensing foretold once the stream's heat counts as come (§4.4) |
| molar_volume, hydrogen_volume, peroxide, siphon, torricelli | stream (gas into a syringe, by the closure and the exchange) | 452, 288, 34, 87, 279 | Stage 132: "the syringe's hidden heat", each its holder then | the vapour's condensing in the syringe foretold; Phase A says which still hold |
| demo | stream (condensate into the receiving beaker) | 374 | Stage 178 §4: the record's beaker 0.4 K warm at any step main could take; its holder the condenser (foretold since 178) | the beaker's reading nearer short steps' |
| extraction, separating_funnel, titration, vinegar | stream (a burette's or a funnel's drain) | 655, 670, 77, 73 | TDD 576 §3: vinegar's flask after the end point (a heat foretold from the last step misled) | accuracy; nothing foretold of the stream's size (§4.3) |
| combustion, candle | a wick's fuel (Stage 514's feed: already a source) | 655 | Stage 132: "the wick's hidden heat" | none: the feed is a source since 514 |

### 3.3 What it costs today, in sum

- **Steps**: only where (1) of §3.1 holds: a speck at a phase change its stream or current feeds. bell_jar's jar is the
  one measured case (Stage 471). The syringes are Stage 132's list, before Stages 178 and 471 changed the note.
- **Accuracy**: every scene with a current (6 experiments) and every stream across a temperature difference: the
  in-step conduction of their heat off by the table's factors. demo's receiving beaker is the one measured case.
- **The guide not seeing it**: a phase change fed by a current or a stream is never foretold, however steady; and the
  circuit's heat is in no flow, so nothing that reads `StepFlows` (the knobs' K0, the theory view's shares, the
  micro-view's rates: REDESIGN §3 "What each process moved") sees the current's heat as the current's.

## 4. The design

### 4.1 One rule

A source is heat **this step's own**, already in a cell's whole numbers through a primitive earlier in the step, which
the solve releases over the step: it starts the cell without it and takes it as `r = q / h`. Nothing is foretold of its
size (TDD 576 §3: a heat foretold from the last step misjudged vinegar's flask by 4.33 resolutions). The size of a source
changes only *when* the heat is conducted on within the step; every joule is moved by `transfer`, `transform` and
`conduct`, as whole quanta, whatever the size taken. No path is special to a device: a source is named by the primitive
that put it there (a circuit's legs, a stream's transfer, a rated reaction's transform).

### 4.2 C: a circuit's heat, a source in the same solve

- `Simulation::conduct` keeps each liquid cell's `heat[k]` (§2.2, the three terms, signed: an interface's reversible
  heat may cool) as `circuited_` (J by cell, the step's own: no state), as Stage 514's `fed_` is kept.
- `conduct_heat_once` takes it beside `fed_` and the far reactions: `source[u] += q`, `ts[u] -= q / C` (the cell's own
  capacity, as Stage 615's), guarded as theirs (`ts > 0`). The gate `flows_.reactions > 0 && !reactions_.empty()`
  (sim.cpp:1563) covers the reactions' sources alone: a circuit's needs no reaction (test 4 builds a world of the
  equilibria alone).
- A cell whose hidden share is foretold (`hides_ > 0`) takes its circuit's heat too, into its capacity `C / (1 - s)`:
  what its phase change takes of conducted heat it takes of the current's. (Stage 615 skipped foretold cells because a
  far reaction's own heat is not what the share foretells; a current's heat is heat that comes, as conducted heat is.)
- A network of more than 64 nodes: no source (as Stage 615's); the lump stays, as today.
- `sources_` gains it (T1); the guide's account gains it as `heated_` (§4.4), not as `sourced_`: `sourced_` stays the
  far reactions' heat, which is in `taken`; a current's heat is not.

### 4.3 S: a carried stream's heat, answered on the step's own factor

The streams run after the heat solve, and some cannot run before it (the exchange's walls are planned by the solve,
Stage 692; a tube's slugs are the closure's solve over the step). So the stream's heat is answered after the streams, by
the same network and the same factor, as a second right-hand side:

- **Measured at the one gate.** While a stream part runs (`pump_gases`, `drain_liquids`, `exchange_gases` less the
  walls' faces, `stratify`, `tend_tubes`, `cross_tubes`, `run_off`: a flag `answering_` set by `run_processes` around
  them, the parts listed beside `STEP_PARTS`), `Simulation::transfer` adds to `streamed_` at each end of every transfer
  that carries matter: the energy that end took less the enthalpy of the matter it took at its own temperature as the
  transfer found it (`enthalpy_carried(table, amounts, T_end)`). The giver's term is nought where the stream carries
  the giver's own enthalpy (most do) and not nought where it does not (an exhaust at another temperature, Stage 302). A
  transfer of energy alone (gravity's work, tube.cpp:381; the heat solve's own) is no stream. The walls' faces'
  vapour (Stage 692's `vapour_heat`) is already the solve's: not counted again.
- **Answered.** A new part, `answer_streams`, after `run_off` and before `weigh_heads` and `settle` (the settling then
  reads the answered temperatures), booked under `Process::Heat`: for each network the heat solve met, the response of
  the linear network to `r = streamed / h` from no difference at all, on the factor `conduct_heat_once` made for it
  (kept for the step: `HeatFactors`, one per network of 3 to 64 nodes, the scratch of the step, no state); one and two
  nodes in their closed forms (`psi`, `phi` of the same eigenvalues). By superposition the network then ends as if the
  stream had come in over the step, at the capacities the step began with. Each link moves `g (its ends' integrals of the
  response)` as whole quanta through the same legs the solve uses, the remainder carried as the solve's is
  (`heat_remainder_`).
- **Its bound.** The answer's run is held as the solve's is: no cell past its network's extremes as the answer began,
  each sourced cell taken with and without its stream's heat; the halves where the extrapolation would pass them; no
  less entropy than nothing.
- **What it does not answer**: `overflow` and `settle_layers`, which run after the settling (their moves stay a lump, as
  today: a spill to the bench's floor and the layers' own levelling); a network of more than 64 nodes.

Considered and not chosen:

| Form | Why not |
|---|---|
| S1: each stream planned before the heat (read at the step's start, applied after) | every stream part split in two; a tube's slugs are the closure's solve over the step and cannot be planned |
| S2: the stream parts moved before `conduct_heat` | the exchange cannot move (Stage 692 plans its walls' vapour in the solve); drains and tubes could, but the order of every scene with a stream changes, its rates read hotter or colder cells, and every such digest moves: the user's choice if wanted (§12, Q1) |
| S3: the last step's stream heat taken as this step's source | foretold from the last step: TDD 576's rule 1 failed so (vinegar 4.33 resolutions) |

S4 (chosen) is this step's own heat, leaves every scene without a stream across a temperature difference to the bit,
and uses the solve's own factor a second time: T-CORE-9's "one factor" begun (§10).

### 4.4 G: the guide sees them

- **`StepFlows::heated`**: per cell, the quanta the step's solve took as a circuit's or a stream's source (§4.2,
  §4.3). Kept with the flows, in a save and the digest beside `extent` (Stage 181), so a loaded lab foretells as the
  saved one did; hashed only where not empty, so a lab with no circuit and no stream across a temperature difference
  digests as before. A save from before this stage loads with none (its first step foretells as main did).
- **Foretold** (`foretell_hidden`): `came[c]` is what was conducted in **and what was heated in**: a boil a current feeds,
  steam a stream brings to condense, is foretold from its second step as a boil over a burner is.
- **Counted** (`guide_after`, sim.cpp:6140): `unforetold = taken + sourced - foretold * (guide_heat + heated)`; `drive`
  stays the conducted heat's (a source drives no difference).
- **Read by process**: the circuit's heat, now in `heated`, is the Circuit's in the sums by process (REDESIGN §3); the
  answer's moves are the Heat's. K0 holds: a circuit held off makes no source; Heat held off answers nothing (the
  stream's lump stays, as main's).

## 5. Invariants (GAME_SPEC §18)

| ID | Statement | Tier | Self-test (a corrupted trace) |
|---|---|---|---|
| HS1 | A circuit's sources are its heat: each cell the circuit reached is in `StepTrace::sourced` with the heat J4 gives it (its interfaces' `eta Q` and reversible heat, its share of each segment's `I^2 R dt`, its migrating ions' sensible heat), to a quantum a term; no circuit cell is sourced past it | tolerance | the source doubled; the source dropped (test 3 of `test_heat_sources.cpp`) |
| HS2 | A stream's answered heat is its own: each cell in `StepTrace::answered` took matter in the step's stream parts, and its entry is the energy it took less that matter's enthalpy at its temperature as the transfer found it (the ledger's transfers replayed), to a quantum a transfer | tolerance | an answered entry on a cell no stream reached; an entry twice its stream's |
| T1 (restated) | The answer is a run of conduction of its own: its cells end within their network's extremes as the answer began, each answered cell taken with and without its stream's heat (`answered`, as Stage 615's `sourced` for the solve's run) | sign-exact | the answer's moves doubled (a cell carried past its network's coldest) |
| HS3 | A source is of the step: no cell is sourced or answered without a primitive's entry for it earlier in the step (a circuit's leg, a stream's transfer, a transform, a feed) | exact | a source on a cell nothing touched |

C1 to C4, E1 and T2 are unchanged: no source moves a quantum but through a primitive.

## 6. Digests and records expected to move

- **The circuit (Phase B)**: the six experiments with a circuit (battery, electroplating, galvanic_cell,
  iodide_electrolysis, nernst, specific_heat), their sessions and verify records. Readings expected within resolution:
  Stage 1016, which moved the current's heat by a whole step, moved none past 0.036 of one.
- **The stream (Phase C)**: every experiment with a stream across a temperature difference: most with a burette, a
  drain, a tube, a syringe, a mouth over a warm liquid. Likeliest beyond a resolution: demo's receiving beaker (Stage 178
  §4: 0.4 K warm at main's every step), the titrations' flasks near their end points, bell_jar's jar.
- **The guide (Phase D)**: the steps of the scenes in §3.2's "foretold" rows; `data/pace.json` raised where they gain.
- **Saves**: `StepFlows::heated`, a field of the flows (`data/schema/*.json`'s save schema, its migration: absent is
  none; `chem_tool state` holds it).

Each moved reading is listed in this document; one beyond its resolution goes to `make approvals` (land first, approve
after).

## 7. Cost

- **C**: a few operations a circuit cell a step; no solve more.
- **S**: where a stream crossed a temperature difference, one more right-hand side a network: three triangular solves
  on factors already made (O(the network's non-zeros), against O(n x non-zeros) to make them), or the closed forms;
  memory, the factors kept for the step (at most 2 x 64 x 64 doubles a network). Where none did, nothing.
- **G**: one more sum a cell in `foretell_hidden` and `guide_after`; the flows' row a cell where not empty.
- **Steps**: fewer where a speck's phase change was held by its stream's or current's heat; the same elsewhere.
  `tools/pace_survey.py` before and after (REDESIGN §7), the pace floors raised to what is reached.

## 8. The test plan

`native/tests/test_heat_sources.cpp` (written, skipped, syntax-checked against the build's flags; not yet run: the
machine was full):

| Case | On main | Planned |
|---|---|---|
| 1. a current's heat in its liquid is a source, in the step's trace with its joules | no beaker cell in `sourced` (0 J) | the beaker's sourced J = the supply's work less the leads', within 1 % |
| 2. what a current's heat loses to the room in one long step is what short steps lose | about 1.7 times (0.63 Q against 0.37 Q at x of about 1) | within 5 % |
| 3. HS1 fires on a doubled and on a dropped source | no source to corrupt (REQUIRE fails) | both fire |
| 4. a circuit's heat is a source in a world of the equilibria alone | gated off (sim.cpp:1563) | sourced = the current's heat |
| 5. a hot stream's heat into a cold vessel is a source of its step | no lower cell in `sourced` | the heat brought past the vessel's own (`n cp dT`), within 5 % (see §9: `answered` or `sourced`) |
| 6. what a hot stream's heat loses to the room in one long step is what short steps lose | none of it in the step (its heat arrives after the solve) | within 15 % (the vessel's capacity grows by a tenth over the minute: the answer's capacities are the step's start's) |

Owed by the build, beside these (each written first, failing):

- **The guide**: a speck boiled by a current (a few grams of electrolyte, a strong supply) and steam streamed into a
  small cold gas: the hidden-heat note (`changed().species == -2`) holds the first step and not the second (foretold).
- **Order**: as Stage 615's M3 case: a current-heated cell against short steps, the error at least quartered at half the
  step (`test_kinetics.cpp`'s form).
- **Sweeps**: the random Daniell cells (`test_circuit.cpp`, Stage 110) and random worlds with drains between cells of two
  temperatures hold T1, HS1 to HS3 every step.
- **Converge**: `chem_tool converge` on the six circuit sessions and on demo, bell_jar, vinegar (REDESIGN §6: the guide's
  limits calibrated again against it, the user's decision).
- **Saves**: a lab saved mid-stream loads and foretells as the saved one (`chem_tool state SAVE`; a test of the flows'
  new row round-tripped).

## 9. Risks

- **Test 5 names the stream's source in `sourced`**; the design puts it in a field of its own (`answered`) so T1 takes
  each run with its own sources. If `answered` is chosen, test 5 reads it (a one-line change when its skip comes off).
- **The answer's capacities** are the step's start's; a stream that fills a vessel by a large share in one step (a pour
  of half its volume) is answered at the old capacity. The integers are right whatever; the timing is off by that share.
  Bound it: past a share written first (a quarter), the answer takes the cell's capacity at the step's end.
- **Double counting**: a stream's heat answered and also foretold as hidden: `heated` enters `came` (what came), never
  `taken`. The walls' faces' vapour already in the solve (Stage 692) is excluded by part, not by device.
- **Interfaces' reversible heat is signed** (an endothermic couple cools its layer): `ts = t0 - q / C` then rises; the
  solve's guard (`ts > 0`) and T1's two extremes hold it, as Stage 615's endothermic far reactions.
- **The 64-node cut**: a bench whose network passes 64 nodes keeps today's lumps there. The demo's bench is under it;
  Phase A lists any that is not.
- **Every stream scene's digest moves** with Phase C. If the records move too much for one stage, Phase C lands as a
  stage of its own after B and D (§11).
- **T-CORE-18** (the circuit's cells derived again, Stage 1016) stays: the source is taken from what the current wrote,
  on cells derived after it.

## 10. T-CORE-9 (heat as enthalpy; one sparse factor for heat and the circuit), as far as it constrains this

T-CORE-9 waits for Chem's T-CORE-6. What it will be: the network solved in each cell's enthalpy, its temperature the
solver's (`H(T)` with a phase change's plateau inside, so a boil is seen, not foretold), and one sparse factor, in a
fixed order, shared by the heat network and the circuit's nodes (the current's heat a function of the temperatures the
same solve finds: conductivity's and the couples' temperature terms).

What this stage keeps for it:

1. **A source is a right-hand side.** C's and S's heat enter as `r` in `C dT/dt = -K T + r`, never as a change to the
   matrix. In enthalpy form they are the same `r` in `dH/dt = -K T(H) + r`: nothing to undo.
2. **The factor lives for the step** (`HeatFactors`, §4.3): made once by the solve, used again by the answer. T-CORE-9's
   circuit on the same factor is a third user of it; its order of elimination stays the network's fixed order (REDESIGN
   §3: the same bits on every machine).
3. **`StepFlows::heated`** is the account T-CORE-9's enthalpy solve will read in place of `hides_`: what came into a
   cell by every way, not by conduction alone. When the solve sees the plateau itself, `foretell_hidden` and the
   guide's hidden-heat note go; `heated` stays as the circuit's and the streams' row of what they moved.
4. **The circuit's heat is computed at the step's start temperatures** (as today). In T-CORE-9 the current and the heat
   are one solve; until then the current reads the cells as the step began, and its heat is a source over the step,
   which is the first-order form of the same thing.

## 11. Phases

| Phase | What | State |
|---|---|---|
| A | The probe: `CHEM_GUIDE_TRACE=1 chem_tool pace ID` (and `CHEM_DEBUG_CELL`) on §3.2's experiments, each step's holder; §3.2 rewritten from it | owed (the machine full on 2026-12-25) |
| B | C: the circuit's heat a source; tests 1 to 4 unskipped; HS1, HS3 | designed |
| C | S: the streams' heat answered; tests 5, 6; HS2; T1 restated | designed |
| D | G: `StepFlows::heated`, foretold and counted; the guide's tests; the save's migration | designed |
| E | Every experiment on the runners; converge; the pace; records; `make approvals` for any reading past its resolution | owed |
| F | The inbox's sign-off | owed |

## 12. Open questions (for the inbox, with a provisional recommendation each)

1. **The streams: answered after them (S4), or the drains and tubes moved before the heat (S2)?** S4 keeps the order
   and every scene without a stream; S2 is simpler to state and moves every stream scene's digest. Recommendation: S4.
2. **A foretold cell's current**: take a current's heat into a cell at a phase change through its foretold capacity
   (§4.2), or leave such cells' current as a lump, as Stage 615 left their far reactions? Recommendation: through the
   capacity (the current's heat is heat that comes).
3. **The far reactions' heat in `came`**: a far reaction's heat that feeds a boil in its own cell (a crucible's burning
   magnesium under a film of water) is still never foretold. In or out of this stage? Recommendation: out (its own
   stage, after Phase A shows a scene held by it).
4. **One stage or two**: if Phase C's records move past what one sign-off can read, land B and D as 1503 and C as its
   own stage. Recommendation: decide at Phase A's probe.
