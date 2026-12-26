# The redesign: one equation of state, shared networks, a lab made of declared parts

**Requirements:** R-CORE-1 to R-CORE-3, R-LAB-1, R-DEV-1 (`REQUIREMENTS.md`).
**Status:** design, approved by the user on 2026-12-03. Built in part since: each row of §4 says what has landed (2026-12-21).
**Stage:** 146 (2026-12-03). It describes main at 45b6f40 (GAME_SPEC 0.145.0).

The user, 2026-12-02:
> "I want to refactor and optimize this repo in a way which will make it more sustainable and scalable for its long
> term ambitious goals. This includes making the simulation more efficient, generalized and flexible, the rendering
> more efficient, generalized and flexible, and anything else you think could be better about this."

This document says what the redesign changes, the stages that do it (tracks T-CORE, T-LAB, T-REN and T-DEV in
`ROADMAP.md`), what every one of them must keep, and how they fit the rest of the roadmap.

## 1. What is wrong today

The game grew as 140 stages in 18 days. A stage added its physics as a flag on `Edge` or `CellMeta`, a pass over
every cell or edge, and often an iterative solver of its own.

| Area | Found | Where |
|---|---|---|
| Speed | The target is 100x in every experiment (the user, 2026-12-03). In the worst ten seconds of each of 71, with the steps given 3 ms of a frame: 6 are under 10x, 33 at 10 to 30x, 22 at 30 to 100x, 10 at 100x or more (`data/pace.json` after Stage 154). Five stand at the guide's least step, 1/240 s (2,400 steps in ten seconds); about 38 are held by the guide at 200 to 1,000 steps; 18 stand at the survey's own cap, the 10x step. 100x is ten of the lab's seconds in 36 ms of the CPU | `docs/TDD_132_SPEED.md`, `data/pace.json` |
| Fast equilibria | A sweep reaction by reaction over 91 equilibria (155 over 182 species on 2026-12-25), up to 1024 rounds, beside a Newton in the reactions' extents. Stage 132 found two more failures of it from a reaction set that is not independent (alum: 1,024 rounds; the ammine salt: 805,630) | `Simulation::project` in `sim.cpp` (open cells by the solve since Stage 160; this is what sealed and pressed cells still take) |
| Three primitives | `World::conduct` came with a circuit solve of its own (dense, no current above 256 unknowns), contacts and ports made in the step by scans of every edge, and leads that join vessels without an edge | `world.cpp:976`, `circuit.cpp:204` |
| No active set | Every process scans every cell or edge. About 70 loops scan all 211 species. A checked step costs about 4.3 unchecked ones, and the screen checks one every frame | `sim.cpp`, `invariants.cpp` |
| The lab | One chain of 78 commands in one function; 11 item kinds as an enum and flags, and Stage 110's two new kinds touched about 27 files; save, load, digest, report and view each written by hand, with 28 "as before" clauses | `lab_commands.cpp:7-2583`, `lab_impl.hpp:129` |
| The renderer | A shader of 7,180 lines in 8 pipelines, a packed table read at written-out offsets by four readers, 1080p and the caps built in | `optics_pixel.glsl`, `optics_scene.cpp` |
| The repository | Session records compared by exact equality, re-recorded 44 times in 17 days; documents ordered by stage, not by what the code is now; 95 "Open" sections in as many documents | `bench/sessions/`, `docs/` |

On this base each roadmap track adds to the pile: a knob is a bit read in four functions, a membrane a new flag and
pass, UNIFAC a fourth activity model inside fixed 8 by 8 arrays, each new instrument another 27 files.

## 2. The conception

The game's model has a name in thermodynamics: **rate-controlled constrained equilibrium**. Slow processes with a
rate move a state that is always at equilibrium for its fast reactions. The redesign builds that statement directly.

1. **One equation of state for a cell.** One solve gives a cell's temperature, pressure, speciation, chemical
   potentials and how each answers a change, from its conserved state, in each of its four standings (open; open
   and rigid, drawing gas; sealed; pressed).
   - **Its unknowns are few.** They are the potentials of the cell's *components* (what its fast reactions conserve),
     the amounts of the phases that are there, the temperature and what gas comes in: about ten, where the sweep
     had 91 reactions.
   - **The data allow it.** Computed from `data/reactions.json`: the 91 equilibria have rank 72 and leave 35
     components (155, 133 and 49 on 2026-12-25), and they generate every whole-number point of what they conserve. So the solve's answer always
     rounds to whole extents of the reactions.
   - **The state stays whole numbers.** Species amounts stay `int64` quanta. The rounded answer is applied as one
     `transform`, and only if the cell's entropy rises. A state can then never come back, so there are no cycles,
     and the second law holds by how the step is made. (As built, Stage 160: the answer is taken unless the cell stands
     there already; its entropy is asked only at the activities' edge and of a cell tried dry, and invariant T1 holds the rest.)
   - **Traces are read as they are.** What reads a trace (pH, an indicator's forms, a rate's driver, conductivity,
     an electrode's potential and its exchange current, a junction's potential) reads `speciation(cell)`, real
     numbers worked out from the stored state alone.
   - **Models and phases are data.** An activity model gives one function, the excess Gibbs energy; its
     coefficients and their slopes follow from it. A cell's phases are a list: any number of liquids, a surface's
     sites (Langmuir, an ion-exchange resin), a gas inside a layer.
2. **Rates on the equilibrium's surface.** A step of a rated reaction is integrated with the fast equilibria
   answering inside it. The guide measures what a rate controls, not a trace the equilibria hold.
3. **Three solves on one frame.** The *diffusive network* (heat as enthalpy, so a phase change's heat is seen;
   later what is dissolved), the *flow closure* (the pressures of joined vessels) and the *circuit* stay three
   solves, because they are three kinds of problem. They share typed links, cell roles, islands and one sparse
   factorisation. `conduct` stays the third primitive.
4. **Work only where something changes.** Each process holds its own links; each cell lists the species it has;
   an island of joined cells steps by its own guide and sleeps at rest; a check costs a part of a step.
5. **A lab of declared parts.** A state field is declared once; a command is an entry with its handler; an item
   kind is a list of components.
6. **One description of the scene** for the pass, the truth and the host.

**Considered and turned down:**

| Idea | Why not |
|---|---|
| Speciation derived only, never stored | Transfers go by phase and a solid's grains are counted: both need whole amounts by species. The real-number view gives the gain |
| One network for heat, flow and matter | A flow is driven and takes what stands at the giver's port; it has no potential to descend |
| Starting a solve from saved solver state | That is state the save and the digest do not hold |
| Equilibria from tables made in play | The answer would depend on what was played before |
| Layer cells replaced by profiles, or more columns across | The user's choice at Stage 112: a profile on the link between two cells. Ports, electrodes, walls and the picture address layers |
| A stage for the pass's barriers | Batched since Stage 96; the stood tubes' 46 ms is the group tracer's work (`docs/TDD_114_PASS_COST.md`) |
| A vessel's beams kept in its own frame | A carried vessel already costs what a settled one does |

## 3. What every stage keeps

- **GAME_SPEC's principles:** conservation as an equality of whole numbers through the three primitives; one table
  of truth; every process reversible in form; every number with its source and its licence (T-LIC-1); layers and
  rings as full cells; the engine a host.
- **Cells and profiles: one model, everywhere** (the user, 2026-12-23; Stage 1048; GAME_SPEC §6 "Cells and profiles"
  in the user's words). Its governing principle, the user's: "I do believe that layers, cells and profiles should be
  minimal and have minimal representations. I just don't want to overcomplicate any of them while being nonrealistic."
  The fewest cells, parameters and the simplest connection that stay realistic; one is added only where a measurement
  shows the simpler form misses a limit written first. A cell is its bounds, its whole numbers, and a few-parameter
  internal profile of a known shape; a link carries the gradient between two cells; transport, readings and reactions
  are computed on the shape (closed form, or quadrature whose points hold no state). No stored fine grid (cells under
  another name), no path special to a field or a device. A cell splits only where its shape cannot hold its state, by a
  measured test: a new phase, a packing at a sourced fraction, a parting by miscibility, or the shape's fit residual
  past a bound written first. It merges where one shape fits both, and never splits by steepness alone. Each kernel
  design names its profile family, its number of parameters, and its split and merge tests with their bounds.
  The stored grids still to fold into it (2026-12-23; each its owner):
  - Stage 444's and 508's field split (cells by a field) and Stage 546's 512-part Lamm grid (`lamm::PARTS`, saved): Sep,
    Stage 1041.
  - Stage 591's 32 wall knots for dew and deposit (`walls::KNOTS`: `Item::lying`, `FaceKnots`, saved): Wall, Stage 1049.
  - Stage 1045's link grid: withdrawn before it was built (Chem: one number per reaction on the link).
  - Stage 265's rivulet way, 32 cells of liquid on a wall (`rivulet::WAY_CELLS`, `Way::m3`, likely not saved): Wall, Stage 1049 (with the knots: one front position and one film thickness).
  - Stage 473's sediment strata (`Item::strata`, at most `STRATA_MOST`, 4): measured in Stage 1286, and they ARE the one
    model: each stratum is a few-parameter shape (its solids, volume, apex, slope, packing, grains). A new one splits off
    only where a deposit arrives that its neighbour cannot hold: other solids, other grains (Stage 500's
    `grains_apart`), another arrival (a point or rain), or another slope. Like neighbours merge (`alike`), and past the cap
    the two thinnest join. No fold is needed; the test "the same solid tipped twice onto the same point is one stratum"
    holds it.
  - GAME_SPEC §6 "Grown as it needs" (Stage 47): layers grown where a steep step wants one, a split by steepness: Sep,
    Stage 909 (its step-splitting removed); the bullet marked superseded once 909 lands.
- **The same bits on arm64, x86-64 and wasm, on one thread and on several.** The build has forbidden fused
  multiply-adds since Stage 0 (`native/cmake/fp.cmake`). Another player's journal replayed on any machine (T-COM-3;
  the server of T-EXP-7 dropped in Stage 231) and a shadow lab "on one thread and on
  two" (`FEATURE_KNOBS.md` §6) rest on it. A new solver has a fixed order of elimination, a
  fixed most of rounds, and the core's own `exp` and `log`. Threads are a choice: the web build has one. The
  target of 100x is with the steps on a thread of their own where there is one (T-CORE-14); on one thread they have
  their share of a frame.
- **What each process moved.** `StepFlows`' sums by process, and the process on each ledger entry, come through
  every solve that joins processes. The knobs' K0 ("an off process moves nothing"), the theory view's shares and
  the micro-view's rates read them.
- **A lab with every knob on is unchanged**, and off is a limit (a conductance of nought or without end, an
  activity coefficient of one), never a part taken out (`FEATURE_KNOBS.md` §2).
- **A reading is what (state, seed, key, index) make it** (R-SEED-1), the same with the pass and without.
- **Ids are an interface.** A species', a reaction's and an item kind's id is kept or aliased (packs); a format's
  change comes with its migration; `data/schema/*.json` are held as records are.
- **`LabView` stays whole:** the exports, the analytics and the accessibility tree read it. The core touches no
  file.
- **Since Stage 466** (`PACKS.md` §11, `GENERAL_LAWS.md` §6): the engine builds and passes its tests with no pack; a
  measured value outranks every estimate; a step never estimates (what it reads was resolved at the bake); a plugin
  proposes and the engine disposes. T-CORE-5's and T-CORE-7's interfaces are T-FND-6 there, T-CORE-2's rest T-FND-5.

## 4. The stages

**Bit:** every digest stays. **Δ:** measured results move, shown result by result for the user's approval.

### T-DEV: the development loop

| Label | Scope | Bit/Δ | Size |
|---|---|---|---|
| T-DEV-1 | **Records in two kinds.** A session's measured results are held within each instrument's resolution, by what exists: the `.results.txt` beside each record, `tools/land.py rerecord`, `lab/converge.hpp`'s comparison, Stage 145's `lab::stated`. Digests stay, to prove determinism alone. A table of every result before and after, for each Δ stage. **Done: Stage 147.** | Bit | M |
| T-DEV-2 | **Documents of the present.** A stage that rebuilds a part writes `docs/design/<part>.md` and takes the stages' history out of that code's comments; `docs/ARCHITECTURE.md` becomes their index; one made list of every TDD's Open; R-DOC-1's stale sections. **Open:** no `docs/design/` and no list of the Opens is made; `docs/ARCHITECTURE.md` is kept stage by stage. | with each stage | — |
| T-DEV-3 | Test ids that do not move when a case is added; the tests' `read` (35 copies) and `must` (21) shared; properties of the solver tested over random states in place of long plays that hold the same ground. **Open:** `read` is still copied in some 65 test files, and a test's id still follows its place in its file. | Bit | M |
| T-DEV-4 | **The pace at 100x.** The survey's samples also at the 100x step's cap (1.67 s): what each experiment can do at the target, not at a tenth of it. Its record beside the 10x one. **Done: Stage 157.** | Bit | S |
| T-DEV-5 | **A quiet machine** (the user, 2026-12-04: why is the cycle slow again?). Long runs in the scheduler's utility class (`tools/qos.sh`): main's verification's sanitizers, the impact map, the convergence survey; the verifier waits for the machine's load to fall under its cores (two hours at most) and leaves its longest sanitizer entries (over 600 s) to the week's uncached run. **Done: Stage 189.** | Bit | S |
| T-DEV-6 | **Cheaper rebuilds.** The tests' translation units at -O1 with line tables (62 % of the compile), `make core` configuring only when it must, single-target builds, `RENDERER_KEY` out of `ui_impl.hpp`. **Done: Stage 190.** | Bit | S |
| T-DEV-7 | **The gates on GitHub Actions** (the user's decisions, 2026-12-04: macOS arm64 runners gate, a Linux x64 probe of the digests never blocks): one build, its kit sharded by measured cost (`gate_cache.py` plan and shard), the result cache and costs carried between runs, `CHEM_PACE_CPU` for the pace floors (the Mac's); of the clock's checks only the monitors' cost failed on a runner (its virtual Mac counts no instructions: held where they are counted), so no `CHEM_TIMING`. Every entry of both trees passes on the runners; the Linux probe finds drift within every resolution (the lab's libm). **Done: Stage 191.** | Bit | M |
| T-DEV-8 | **CI in shadow**: every push gated on CI beside the local gates, the verdicts compared over ten lands or a week. **Done: Stage 192:** the workflows on every push, land/<branch> and main; `make ci-compare` | Bit | S |
| T-DEV-9 | **The switch**: a pre-land pushes its merge and waits for CI's full release suite; main's sanitizers on CI; the local verifier retired, the banner read from CI; `LAND_CI=0` the local path. **Done: Stage 193:** a pre-land waits for CI's full gate after its local tier, a land takes only a merge CI passed (or its sign-off's twin); main's verification had moved to CI in Stage 210 | Bit | M |
| T-DEV-10 | **The CPU studies on CI**: `converge_survey` as a matrix, the truth's pictures, the recolour frames; artifacts into `wip/`. **Done: Stage 194:** `converge_survey.py --remote` (a group of experiments a shard, merged into its table) and `--compare`; the pictures and frames through Stage 210's `make remote`; Linux's survey alike to the Mac's in 67 of 73 experiments, none judged otherwise | Bit | S |
| T-DEV-11 | **`make run` opens the game at once** (the user, 2026-12-04): the launch measured (the play-ready stamp, the extension and the lab's open, the optical pass's pipelines); the pipelines warmed by `make play-ready`, built off the main thread, in parallel and only when a scene needs them (Metal's compile is cold whenever the per-pixel source changes: minutes; over 10 under a load of 100). **Done: Stage 197:** measured, Metal's own cache keeps a pass minutes at most here and Godot 4.7's Metal driver keeps none, so not warmed ahead: the window and the lab at once, the passes compiled behind them, a card meanwhile | Bit | M |
| T-DEV-12 | **No session waits over five minutes for this machine** (the user, 2026-12-05; the GPU and what reads this machine excepted): the machine's slots for every build and test run, a run refused past `LOCAL_MOST_S` with its remote run said; remote runs on GitHub's runners (Linux for what checks, macOS for what writes a record or holds the Mac's digests), the local verifier retired, the map made on CI. **Done: Stage 210.** | Bit | M |
| T-DEV-13 | **The game on Windows and Linux** (the user, 2026-12-05: "Linux/macOS as the default for tests, and a smaller smoke test for each of the other possible OSs"): the first Windows build (LLVM's clang, the Mac's flags), its fixes (includes, the C library's names, the stepper's stack, the build's commands), `smoke.yml` after every land: Windows's engine-free smoke and the demo, the Godot host on Windows and Linux. **Done: Stage 212.** | Bit | S |
| T-DEV-14 | **The CI gates on Linux** (the user, 2026-12-05: most of CI on one OS, the more abundant and faster, a smoke for macOS): the release tree built and sharded on Linux, the Mac's records' entries in one macOS job, the Godot suite on Linux; a macOS smoke after every land; the GPU one run's at a time (`tools/slots.py gpu`). **Done: Stage 224.** | Bit | S |
| T-DEV-15 | **The sanitizers on Linux** (the user, 2026-12-06): main's sanitizer runs built and sharded on Linux like the release tree's, the Mac share in the one macOS job, a Linux compiler cache of their own; macOS's five runners left to a land's Mac share. **Done: Stage 235.** | Bit | S |

### T-CORE, lane A: equilibrium and rates

| Label | Scope | Bit/Δ | Aimed at | Size |
|---|---|---|---|---|
| T-CORE-1 | **The corpus and the costs.** Every scene's cells as each settling found and left them, gathered through `chem_tool pace`; Stage 132's three cases of a dependent reaction set among them; a step's cost by process in the pace table; one body for `step()` and `advance()`. **Done: Stage 149.** | Bit | The solver's oracle | S |
| T-CORE-4 | **Components.** A whole-number routine that derives the components of a set of fast reactions, run where a `Simulation` is made and by datagen (a bench's reaction subset, a pack's reactions and the "instant" knob need it in play); ctests on the rank and the lattice; water's ionisation from one source (pH moves about 0.01). **The guide watches components:** a species the equilibria hold is measured only where a rate reads it, kept only if every converge case holds. **Partly: Stage 150 (the components), Stages 161, 166 and 195 (the guide, by what a rate reads); left: water's ionisation from one source.** | Δ | A titration's end point | M |
| T-CORE-5 | **The solver, alone.** `chem/equilibrium.hpp`: the four standings; phases as data, the fixed arrays of 8 liquids and 128 particles sized in play; the activity models behind one interface; temperature an unknown, so a heat capacity that varies costs nothing later; the answers' slopes. Its open cell is in the step (Stage 160). **Partly: Stage 152 (the open cell), Stages 552 and 575 (the activity models behind one interface, the arrays sized in play: T-FND-6), Stage 1589 (`docs/TDD_1589_THE_SOLVER_ALONE.md`: the exact slope, mixtures that can come to nought, the sealed and pressed standings); left: the rigid cell's draw, the answers' slopes, what holds past the range (a liquid born at its own composition: Stage 1593).** | Bit | Held to the corpus, to `test_measured.cpp` and to its properties | L |
| T-CORE-6 | **In the step.** Settling uses it; rounding on the lattice with the entropy rule; the `speciation` view in place of the side computations of hydrogen ions and the circuit's one-quantum probes; the joint solve and its cycle detector retired; P1 restated cell by cell; each reaction's extent still reported. **Partly: Stages 158 and 160 (open cells settled by the solve; P1 kept, with a floor), Stage 161 (`speciation` for pH and conductivity); left: what else reads whole amounts (indicators, electrodes, rates), and the old settling's retirement (after T-CORE-5's standings).** | Δ | The equilibria's share of a step to a few parts in a hundred; no dependent-set failures | L |
| T-CORE-7 | **Rates on the surface.** A rated step with the equilibria answering inside it; one interface for a rate law (today's five; Michaelis and Menten's, a solvent's modifier and a liquid mixture's law fit it); Stage 125's rule and its amendment retired. **Partly: Stage 175 (a rate read at both ends of its step), Stage 463 (a take through its solution's own balance), Stage 574 (one interface for the laws: T-FND-6); left: gas and solid balances inside the step, a chain of rated reactions solved together, Stage 125's rule retired.** | Δ | The ammine salt, alum, the copper cycle, the precipitate, the quota: the survey's largest group | M |

### T-CORE, lane B: structure

Lane B starts once Stage 139's changes to the core are on main, and its `world.hpp` stages are agreed with the
session that holds Stages 139 and 140.

| Label | Scope | Bit/Δ | Aimed at | Size |
|---|---|---|---|---|
| T-CORE-2 | **Cheap checks, short lists.** Running sums for conservation; a trace of the cells a step touched; each cell's list of the species it has and its sums by phase, kept by all three primitives; the species' hot columns apart; a slot of state beside each species, as `particles` is (a polymer's moments later); J3's and J4's replays of a whole state made step by step. **Partly: Stage 168 (what a cell holds, kept), Stage 525 (cost by what is held: T-FND-5); left: the checks' running sums, a slot of state beside a species.** | Bit | A checked step from 4.3 toward 1.5; cost by what a cell holds, before 150 to 400 more species | M |
| T-CORE-8 | **Typed links, cell roles, a list of processes.** `Edge` and `CellMeta` split into arrays by kind behind the names they have now; contacts, ports and gel runs kinds of their own, made when the bench changes; a circuit's elements in the graph; each process with its links and its row of what it moved; a mask by process on cells and links. **Done: Stages 266, 267, 268** (`Edge`'s and `CellMeta`'s fields kept, their lists by kind and role beside them: the user's choice). | Bit | The base of knobs, membranes, Knudsen's flow, partition | L |
| T-CORE-3 | **Heat sees its sources.** A reaction's, a carried stream's and a circuit's heat enter the heat network as sources (a circuit's is unseen by the guide today). First, which of the scenes still held by hidden heat are sources. **Partly: Stage 213 (what the hidden heat held), Stages 483 and 615 (a rated reaction far from its balance a source in the solve); left: a carried stream's and a circuit's heat.** | Δ | A wick, a lit lamp, a working cell | S |
| T-CORE-9 | **Heat as enthalpy.** The network solved in enthalpy, a cell's temperature from the solver, so a boiling's plateau is seen; one sparse factor in a fixed order for heat and the circuit. After T-CORE-6. **Partly: Stage 168 (the heat network's sparse elimination), Stage 178 (a fast equilibrium's heat foretold); left: the network in enthalpy, a rated phase change's heat (tried in Stages 213 and 576, not kept), the circuit on the same factor.** | Δ | Alum's crucible, the bell jar, the demo's condenser | M |
| T-CORE-11 | **Profiles on links, solved over the step.** A column's interfaces, a tube's runs and its ports each a profile on its link; the form a voltammogram and a chromatogram's band want. **Partly: Stage 452 (what is dissolved in a column, solved over the step); left: heat across interfaces, a tube's runs, its ports.** | Δ | Long steps through layers and tubes | M |
| T-CORE-12 | **Islands.** The parts of the bench that are joined (by edges and by circuits) each step by their own guide and sleep at rest; the room's air a boundary within a step; a run records the clock, not a count of steps. **Open** (`World::joined`, Stage 267, names an island's cells; nothing steps by it). | Δ | One fast cell no longer holds the bench | L |
| T-CORE-13 | **Threads, as a choice.** First beside the lab (shadow labs, trials, the replays that measure each reason's share), then islands. **Partly: Stage 332 (the replays that measure the shares, on several threads); left: a shadow lab and trials on threads of their own, islands.** | Bit | Shadows and trials off the frame | M |
| T-CORE-14 | **The steps on a thread of their own.** The lab's steps leave the frame: a thread runs them, the screen reads the lab between steps. A whole core in place of 3 ms of a frame of 8.3: 2.8 times the steps, the same steps (D1: a run in frames is the run straight through). Stage 164 is its first form: the frame's steps beside the frame's painting, collected before anything else touches the lab, three quarters of a frame (2.1 times at 120 Hz); the whole core wants the thread to run through the frame's boundary. **Partly: Stage 164, Stage 512 (no frame waits for the steps), Stage 527 (the pour panel's pour run beside the frame), Stage 586 (steps longer than a frame run on, while nothing on the screen moves); left: the whole core at all times.** | Bit | Every experiment, by 2.8 (2.1 with Stage 164) | M |
| T-CORE-15 | **A step of higher order that knows its error.** The guide's calibrated limits (2 % of an amount a step, 0.5 K) cost about 35 steps for each power of e a real change makes. A second-order step with an estimate of its own error takes the steps the error allows. It changes how the convergence contract is kept: the user's decision at the stage. **Partly: Stage 173 (its measure, `tools/converge_survey.py`), Stages 175 and 585 (rates and nuclei by the trapezoid); left: an estimate of the whole step's error in place of the guide's other limits.** | Δ | The scenes held by a real, fast change: a gas filling a syringe, a precipitate, a boil-off | L |
| T-CORE-10 | **The closure, if it is still asked for.** Measured again once Stage 132 has closed (its halvings, its misses, the `syringes` converge case). If it binds, or when a membrane, a regulator or a bag that stretches joins it: a complementarity solve with slopes from T-CORE-6, the old solver beside it for a stage. **Open:** not asked for yet; the solver kept and made cheaper (Stages 438, 561, 571). | Δ | Robustness; and its cost: about 70 % of an unchecked step in the thermometer's and the syringes' scenes (Stage 149) | L |

### T-LAB: the lab

| Label | Scope | Bit/Δ | Size |
|---|---|---|---|
| T-LAB-0 | **The lab holds its tables**. The 52 places that named `builtin_species()` or `builtin_reactions()` read the lab's own: the base of model knobs (`FEATURE_KNOBS.md` §5) and of a pack's species. **Done: Stage 148.** | Bit | S |
| T-LAB-1 | **State declared once**, beside Stage 143's tables: each field of an item and a part with its member, its encoding and its default, from which save, load and the digest are made (an "as before" clause becomes "written when not its default"); saves by species id with the table's hash; a migration with each format's change. The loaders of authored files stay as Stage 143 left them. `EDITOR.md` §2.3 chose against binding fields for those loaders; whether state may be bound is the user's choice at this stage. `Lab::bench()` (T-ED-2) and `chem-screen/1` (T-EXP-2) are written from the same declarations. **Done: Stage 177** (the digest from the records with T-LAB-2, Stage 181; `Lab::bench()` Stage 198, `chem-screen/1` Stage 196). | Bit | L |
| T-LAB-2 | **Commands as entries.** A handler on each command of Stage 143's table, in place of the chain (the names are then written once: TDD 143's Open); a refusal's reason an id with its values (localisation, the analytics' grouping); a digest made from each cell's hash by its revision. **Done: Stages 180, 181** (a digest cached by revision not needed at its cost: TDD 181). | Bit | M |
| T-LAB-5 | **Items as components.** An item kind is a list of components (a container, a heater, an electrode, a display, a sensor, a port), each with its state, its commands, its part of a step, its bodies in the picture and its readout in one place. Kind by kind, the electrode, the meter and the supply first. **Partly: Stages 182 to 185 (the circuit's kinds and four instruments, the lab's side and the screen's); left: the vessel, bag, burner, tray and stopper.** | Bit | L |
| T-LAB-4 | **A lab copied cheaply;** supplies as patterns, not a lab each. Shadow labs and a replay's seeking begin on today's copy (0.7 ms) and get cheaper here. **Done: Stage 188.** | Bit | M |

What Stage 143's and 145's session asks T-LAB-1 and T-LAB-5 to mind: the test "a key declared is a key a loader
reads" scans only `native/game/src`'s own files for each key as a quoted word, so declarations elsewhere need it
widened; saves are rebuilt through the unchecked `Lab::build` and must keep loading; and `lab::stated` repeats
`lab::reading`'s order of precedence by hand, so an instrument's stated error should come from the same
declaration as its reading.

### T-REN: the renderer, inside T-GPU's order

| Label | Scope | Size |
|---|---|---|
| T-REN-1 | **The scene from one description.** The packing, the shader's offsets, the host's reader and the truth's are made from it; only what changed is sent; the caps are values. After T-GPU-1 and before T-GPU-2, whose quality block is a new part of the same description. **Open** (also T-PACK-11's first part, `PACKS.md`). | L |
| T-REN-2 | Answers known in closed form (cylinders one inside another, a slab, a prism) and what any tracer must keep (a path read backwards, reflection and transmission summing to one); the shader in modules; a body's key from its revisions, in steps with a hold, as the form of T-GPU-4. The truth's tracer stays its own. **Open** (Stage 496 holds what a key reads until it moves visibly; the closed forms, the tracer's invariants, the shader in modules (T-REN-LEAN-1) and keys from revisions are not built). | M |
| T-REN-3 | **Re-colouring from stored geometry** (Stage 167, the user's 2026-12-03). The pass keeps its beams' geometry already (Stage 33); its corrections and its branches' light it keeps as light, so a pixel whose rays part starts again whenever a colour changes. A pixel's history becomes its rays' geometry, binned by route and chord, coloured anew each frame: only a change of geometry traces. Phase 0 measures what binning loses; Phase 1 the branches' light as geometry; Phase 2 the corrections; Phase 3 the restart rule (the 'plain' rule, Stage 137's hysteresis and T-GPU-4's throttle retired where it reaches). **Partly: Phase 0 (Stage 167), Phase 1 (Stages 169, 281), Phase 3's first part (Stage 171); left: Phase 2, the corrections (built as Stage 170, not landed: no gain), and the rest of Phase 3.** | L |

The CPU's part of a frame (6.9 ms settled) is **T-GPU-5** (partly done, Stages 311 to 586;
`ROADMAP.md`). Its first task was the profile it asks for. A view, a
draw list and a scene made again only where something changed are the likely remedy.

## 5. The order, with the rest of the roadmap

The user's rule, 2026-12-02: a roadmap stage **that touches the kernel** waits for the redesign stage it stands on.
Every other stage keeps `ROADMAP.md`'s own order.

1. **First:** T-DEV-1, T-LAB-0, T-CORE-1 (Stages 147 to 149).
2. **Lane A** after them: T-CORE-4, 5, 6, 7, then T-CORE-15.
3. **Lane B** beside it, once Stage 139's core is on main: T-CORE-2, then T-CORE-8, then the rest. T-CORE-14 early, by
   whoever is free: it stands on nothing else here.
4. **The lab** beside both: T-LAB-1, 2, 5, 4.
5. **The renderer**, by the session that holds it: T-GPU-1, T-REN-1, T-GPU-2, T-GPU-3.

| Roadmap stage | Stands on | Why |
|---|---|---|
| T-KNOB-1 | T-CORE-8 | A process knob is the mask on a process's cells and links, and K0 reads that process's row. **Done: Stages 269 to 271.** |
| T-KNOB-2 | T-KNOB-1, T-LAB-0 | The variant table as designed; no solver is needed. **Done: Stages 362, 370, 386, 402, 405, 413**, but repeatability (I1g), with T-TOOL-1. |
| T-Y1-3, T-Y1-4 | T-CORE-8 (T-CORE-6 for water's potential) | A membrane and a Knudsen conductance are each a kind of link |
| T-ORG-4 | T-CORE-5, T-CORE-6 | 32 to 64 liquids, UNIFAC and a varying heat capacity are phases and models as data |
| T-ORG-5 | T-CORE-6 | Partition is several liquids in one solve |
| T-AP-2 | T-CORE-6, T-CORE-11 | A fast solve in each plate; bands as profiles |
| T-AP-3's Langmuir term, T-Y1-8's ion exchange | T-CORE-5, T-CORE-6 | A surface's sites are a phase |
| T-ED-6 | T-CORE-4, T-ORG-1, T-LAB-1 | Components derived in play; saves by id |
| T-ORG-7 | T-CORE-2 | The moments' slot of state |
| T-Y1-7 | T-ORG-1 | Its isomers need species by id |

**What this costs.** M1's last experiments (53 by T-ORG-4 and T-ORG-5, 31 by T-Y1-4, osmosis by T-Y1-3) and M2's
knobs come after T-CORE-6 and T-CORE-8. The two lanes are there to bring those two stages early.

**A journal across builds** is advisory by `EXPORTS_AND_REPLAY.md` §2.4. The Δ stages (T-CORE-3, 4, 6, 7, 9, 11, 12)
should land before a class first keeps journals.

## 6. Decisions that come at their stages

Each is the user's, on the evidence the stage brings.

| Stage | Decision |
|---|---|
| T-CORE-4 | pH readings move by about 0.01; the guide's rule for a species the equilibria hold |
| T-CORE-6 | P1 from "each reaction within a quantum of its balance" to "the cell within its rounding of its components' equilibrium" (GAME_SPEC §8, §18) (Stage 160: P1 kept as it stood, with a floor) |
| T-CORE-7, 3, 9 | The guide's limits, calibrated again against `chem_tool converge` |
| T-CORE-12 | GAME_SPEC §3's "no threads inside a step" and §4.5's words for the room's air |
| T-CORE-10 | Whether it is done at all |
| T-CORE-15 | The convergence contract kept by an error estimate in place of calibrated limits |
| T-LAB-1 | Whether state fields are bound to their declarations (Stage 177: they are) |

The set's open questions that would change a stage here: 18 (the pass as a fragment shader), 20 (a language first:
message ids in T-LAB-2), 22 (particles that scatter: their size in T-REN-1's description), 28 (a membrane that
stretches: T-CORE-10), 9 (packs kept to built-in species: T-LAB-1's saves by id).

## 7. How a stage is shown right

Beside the stage workflow (`CLAUDE.md`):

- **Bit:** every session's digest and every digest written in a test unchanged; the printed schemas unchanged.
- **Δ:** T-DEV-1's table; every converge case; `native/tests/test_measured.cpp`; a restated invariant's self-test
  on a corrupted trace; `make gates` before T-CORE-6, 8, 12 and 13 land.
- **What is kept (§3):** the sums by process equal across a solve that joined processes; one build's digests equal
  on arm64 and x86-64, and on one thread and several; a lab with no knob set digesting as before; a reading equal
  with the pass and without.
- **Speed:** `tools/pace_survey.py` before and after, alone and side by side, on one thread; the pace floors
  raised to what the stage reached.
- **The solver:** the corpus by standing; its residuals and the phase rule over random states; Stage 132's three
  cases; the same bits run to run and across a save.
- **By hand:** the user plays the scenes the stage names from the pace table, at 10x.

## 8. Open

- **100x in every experiment is the target, not yet a forecast.** What the stages here are expected to bring: the
  experiments held by creeping equilibria and by the guide watching traces (T-CORE-4, 6, 7), by hidden heat
  (T-CORE-3, 9), and every one by 2.8 (T-CORE-14; 2.1 as Stage 164 has it). What is least sure: the flame's scenes (`combustion`,
  `magnesium_oxide`: a lit burner holds the step to 1/60 s, Stage 124's design), `bell_jar` (a pump over boiling
  water), `ammine` (0.6x today). A hand at work holds the clock to 1x (the user's rule): "every experiment" is while
  no gesture runs. Once the solver is in the step the user is owed a list, experiment by experiment: reached,
  reachable by a named stage, or needing a decision.

- **Lane B waits for Stage 139.4.** (Past: lane B began with Stage 168.) Stage 139 was paused at 139.2 for this work; the user chose on 2026-12-03 that it
  goes on to 139.4 (rods that split a vessel, ports in a split vessel). Its session says when that is on main.
- **The 6.9 ms of the CPU's frame is not profiled.** (Since: Stages 311 and 312, `docs/TDD_312_COMPOSED_ONCE.md`.) That a view, a draw list and a scene made again each frame
  are its cause is a reading of the code, not a measurement.
- **T-CORE-3's set of scenes** is not known until its first task: Stage 132's 0.1 J floor moved most hidden-heat
  scenes past 10x.
- **The component shape** for T-LAB-5 is owed to Stage 139.5 (the supply) before it is built.
- **MSVC's `/fp:precise`** is taken to forbid a fused multiply-add as clang's flag does; no MSVC build has checked
  it. (Stage 212: Windows builds with LLVM's clang and the Mac's `-ffp-contract=off`, not MSVC.)
