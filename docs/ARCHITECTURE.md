# Architecture, layer by layer

What each directory holds, stage by stage (Stage 118: moved here from CLAUDE.md, which keeps the map). Read the
section of the layer you work in. A clause a line: a stage adds its own lines (`(Stage N) ...`) where its subject is,
and a merge of two stages touches different lines (docs/WORKFLOW.md, "Merging main"). The lines of an item are one
paragraph: a line break inside one reads as a space.

## `native/core/include/chem/`

- The simulation kernel, namespace `chem` (GAME_SPEC §3–§12).
  `quantity.hpp`: integer amounts (1e-12 mol) and energy (1e-9 J).
  (Stage 150) `components.hpp`: `components_of` a set of reactions (or a matrix of whole numbers): the independent ones, the sums they conserve (a cell's components), their invariant factors and whether whole extents reach every point (`whole`); whole-number elimination, an overflow refused (GAME_SPEC §8, Components).
  (Stage 152) `equilibrium.hpp`: `equilibrium_open` (an open cell's fast equilibrium as one solve in its components' potentials: `Equilibrium`, its amounts in real numbers, its temperature, what is left of affinity and balance, `bounded` at the activity model's range); `src/thermo_detail.hpp` (`detail::activities`: a composition's ln activities in real amounts, the step's own mixture and excess). Nothing in the step reads it.
  (Stage 158) `equilibrium.hpp`: `settle_open` and `Settling` (the solve's answer as whole amounts that keep every conserved sum, its change as extents of the cell's reactions), `EquilibriumSolver` (a set of fast reactions' solver, a plan kept for each holding: which species are there); `world.hpp`'s `World::settle` (transform's second form: a balanced change of no one reaction, one ledger entry of extent 0); `sim.hpp`'s `Simulation::set_solving`, `solved`, `unsolved` (an open cell settled by its solve; off as a simulation is made); `components.hpp`'s `components_of(..., factors)` (the invariant factors left unfound); `src/thermo_detail.hpp`'s `detail::activities` of listed species; invariant T1's clause for a settling. The lab: `LAB_SOLVE=1` turns solving on in every lab of the process (`lab_impl.hpp`'s `solve_asked`), for measuring; ctest `pressure_session_solved`.
  (Stage 160) the solve in the step: `Simulation`'s solving on as it is made (`sim.hpp`); `equilibrium.cpp`'s whole state by each sum's largest species, a divisor a sum, a solvent's last quantum, 64 rounds and the crawl; `invariants.cpp`'s P1 with a floor (an affinity under 1e-10 RT); the lab: `lab_impl.hpp`'s `solve_asked` (on; `LAB_SOLVE=0` off), `lab_vessels.cpp`'s `set_walls` (a floor the liquid's by how much of it the liquid covers); `tools/corpus.py` harvests with the solve off; ctest `pressure_session_unsolved`.
  (Stage 168) `sim.hpp`: `Simulation::present` (`KeptPresent`: a cell's species that are not nought and whether it holds matter, by its matter revision), `flowed_` (the cells a step's reaction extents were told of), `react_idle_`; `conduct_heat`'s elimination over a row's entries as bits (`Factors::has`); `thermo.hpp`: `Thermal::plain`, `Thermal::formation` (a cell neither sealed nor pressed, and the sum its temperature's line is made with).
  (Stage 166) `sim.hpp`: `GuideLimits::gas_of_whole` (a gas held by who reads it, `Simulation::guide_after`: its fraction of the gas in a vessel open to its parent; its share of the whole gas in one no mouth exchanges with, `guide_mouthed_`; of itself where a rated reaction with a gas had a rate, `guide_rated_gas_`); `Lab::set_guide_limits`' last argument.
  (Stage 195) `sim.hpp`: `GUIDE_GAS`, `GuideLimits::gas` (a gas's share a step, 6 %; `share` in a vessel a pump draws on and within it, and for a vapour over its own liquid: `guide_vapour_bit_`, `guide_liquid_under_`); `Lab::set_guide_limits`' `gas`, the journal's `guide` record's `gas`.
  (Stage 178) `sim.hpp`: `Simulation::foretell_hidden` and `hides_` (each cell's share of the last step's conducted heat its fast equilibria hid, from that step's flows: the heat solve's capacity `C / (1 - share)`), `react(again)` (the rated reactions that took nothing before the step's heat, or were cut at their end, asked once more after it), `GuideLimits::pinned` (`GUIDE_PINNED`: a foretold cell's warming a step; 0: nothing foretold, no second pass), `MOST_HIDDEN_SHARE`.
  (Stage 175) `sim.hpp`: `Simulation::rate_driver` (what a rated law holds over a step: its rate but for its own species), `close_rates` (each read again as the step ends: the trapezoid's correction into the reaction's remainder), `GuideLimits::rate` and `measured` (`GUIDE_RATE`, `GUIDE_MEASURED`: a driver's share of itself a step; the share of what is condensed in a cell whose rates are measured). `invariants.cpp`: P1 takes a direction with no more left than its slack as spent.
  (Stage 161) `sim.hpp`: `Simulation::speciation` (a cell's species in real numbers: the solve's answer, or its whole amounts), `GUIDE_APART` and `GuideLimits::apart` (the share of what is condensed in a cell that took it from an outlet and that no rate read: `guide_after`), hidden heat by the cell's transforms; `thermo.hpp`: `ph` and `conductivity` of real amounts; the lab: `lab_impl.hpp`'s `Impl::speciation` (a vessel's, kept by its cells' revisions: its pH and conductivity are read of it), `guide_scale` (`LAB_GUIDE_SCALE`: a session against its converged run); `pace.cpp` waits on a step as long as the tests do.
  `species.hpp`: species tables and `Reaction`, which cannot be constructed unbalanced;
  Stage 63: dissolved matter is its ions, each a species, the old formula units `retired` (taken as their ions: `as_species`, `World::Builder::set_amount`, `put_amount`;
  read as what their ions make, `formula_units`), each reaction's `builtin_written` equation in formula units (the calculator's, the planner's), `written` a formula as a reader writes it (Cu2+);
  Stage 64: a dissolved species' masters (`basis`: HCO3- is CO3 2- and H+), by which `formula_units` reads a unit back.
  `world.hpp`: cells with private state, edges, the primitives `transfer` and `transform` (and, Stage 110, `conduct`);
  Stage 90: the display's exposure (metered on the GPU over 16 x 9 blocks, adapted as a pupil;
  `display_exposure`, `OpticsScene::exposure`, `optics_exposure_*`) and the room's lights (`OpticsRoom::level`, the top bar's "lights").
  Stage 79: a piston (`Piston`, `set_piston`: a plunger moving a rigid cell's or a column's volume by the forces on it, W1;
  Stage 89: a sealed vessel's with its pressure, as the step settles, an open one's first in the step);
  Stage 89: an edge's conduit (`Edge::conduit`, `set_conduit`: round pieces in series that hold back what crosses, no gas path), a crossing's mark in the ledger and its row in the trace (`StepTrace::crossed`);
  Stage 94: heights (`CellMeta::height`, a conduit's ports `Edge::port_a`, `port_b` over each vessel's floor, `set_ports`, `set_height`), gravity's reservoir of work (`gravity_cell`, `gravity_edge`: made with the first conduit), a column's heights (`column_height`, `column_area`);
  Stage 98: a tube's path changed for another of its length (`bend_tube`); a saved tube's cell built with its span as saved (`Builder::set_slug`); what fell through a lighter slug in a wide bore (`Fell`, the step's trace);
  Stage 97: a tube's end parted whatever its edge's state (`part_tube`), a tube taken off for good (`retire_tube`, `Tube::off`: the step, the closure and V4 pass it by), a saved world's tube made again of its cells and edges (`adopt_tube`);
  Stage 95: a tube (`Tube`: a path, a bore, a row of cells joined by runs, an edge at each end to a vessel's cell;
  `add_tube`, `span_tube`, `join_tube`, `resize_slug`, `tubes()`;
  `CellMeta::tube`, `Edge::tube`;
  its cells with a span its slugs, sealed, each its own pressure), an interface's row in the trace (`StepTrace::slid`) (Stage 63: a transfer moves ions only as neutral matter, `neutral_part`;
  a world is built neutral), refusals, the ledger and `StepTrace`;
  a rigid cell with no gas path to an elastic one is sealed (`CellMeta::sealed`, kept by the world);
  a drain's rate, the share of the solids its liquid carries and the solids' own rate (`set_drain`);
  work along an edge (`set_power`: its source a reservoir so hot its energy carries no entropy).
  Gas exchanged by diffusion along an edge (`set_exchange`, Stage 50: an open vessel's mouth, its area over length;
  each gas down its mole fraction at its diffusion in air, `gas_diffusion`).
  `thermo.hpp`: what state implies (heat capacity, temperature, entropy, volume, activity from ions with Pitzer's excess, molality, affinity;
  a sealed cell's pressure, its energy `U + P_atm V`;
  Kw and the pH, Stage 43, read within the activity model's range, Stage 44;
  Stage 67: a liquid's and a solute's volume at its temperature, `expansion` from Kell's density, `molar_volume_at`, every volume of a liquid read at its cell's temperature, a sealed cell's energy, entropy and potentials from one Gibbs energy, its temperature its energy's root, `energy_at`;
  Stage 88: a sealed cell's liquids compressible, `compressibility` from Kell's, one potential `G0 + V_s p + V_l (p - k p^2/2)`, every sealed state one pressure: gas over liquid, liquid alone, or nought with a void;
  a sealed vessel's layers at its pressure (`CellMeta::pressed`, `over`, and `cushion`: its share of the vessel's free volume, which it feels as it grows), sized each step (`size_vessels`), the work between its cells work (`World::work`, W2), a cell's resizing a ledger entry, what moves in it with its volume, P2;
  Stage 65: a solution's conductivity, `conductivity`, each ion's Nernst–Einstein conductivity lowered by Debye, Hückel and Onsager's atmosphere over one ion size, and each ion's mobility by Walden's rule with its own exponent, `ion_diffusion`).
  The tables grow only at their end: a new element, species or reaction is appended (a save made with fewer species still loads).
  `conduit.hpp` (Stage 89, GAME_SPEC §6, Flow between vessels): a conduit's flow law from its geometry, pure (`data/flow.json`: Churchill's friction, Shah's developing flow, a contraction's and an expansion's losses, a gas's choked rate;
  `conduit_drive`, `conduit_rate`, `liquid_rate`, `gas_rate`;
  Stage 98: a long bubble's rise past a liquid in a tube (`bubble_rise`, `bubble_froude`, `bubble_least`, `surface_tension`: Viana et al., Bretherton, Marcotte et al., Zukoski, IAPWS; its numbers in `data/flow.json`); in `tube.cpp` the liquid over a gas falling through it at that rate (Z1);
  Stage 95: a tube's law by stretches, `Stretch`, `stretch_drive`, `stretch_rate`, `interface_rate`, and a turn's, White's laminar and Ito's turbulent curved-pipe friction, `curved_friction`, `turn_heads`).
  `math.hpp`: the core's own `exp` and `log` (Stage 95: `sin`, `cos`, `atan`, `atan2`).
  `path.hpp` (Stage 95, GAME_SPEC §6, Tubes): a tube's path in space, pure: straight runs joined by arcs at its vertices' fillets, the place, tangent and height at a length along it, a stretch's mean height, highest and lowest points and the angle it turns through.
  Stage 46 (GAME_SPEC §12.4), `optics.hpp`'s long-wave range: water's and glass's n + ik over 8–14 µm at 20 nm, grey emissivities, a flame's absorption, Planck's law, the band's signal in closed form, a camera's temperature from it (`brightness_kelvin`), the room's long-wave light (`lwir_energy_table`).
  `optics.hpp`: spectra at 1 nm (the CIE observer, D65, each species' medium, pure water as measured;
  Stage 78: a species' complex index, `extinction_index`, a metal's measured n + ik, and Fresnel with it, `fresnel_reflectance`), narrow lines beside them, the reference colour, each light's energy table and the estimate by energy bands with moving points (GAME_SPEC §12.2);
  the first measurement's fixed bands (`game_bands()`, for `chem_tool study spectrum`).
  `sim.hpp`: `Simulation`, the fixed-step loop and its processes, applied in sequence (reactions with first-order, surface and (Stage 87) solution kinetics: a rate in molalities to their orders with Brønsted and Bjerrum's activity factor, catalysts any ordered species in none of its terms, `solution_rate`, `solution_extent`, thermo's `rate_activity`;
  crystal nucleation (Stage 66: and a stirred crop's breeding, `Kinetics::secondary`), heat conduction, work, liquid and solids down the drains, a vessel's column of layers (`src/strata.cpp`, Stage 47: gas up, solids down, overturning, alike layers merged, Fick's diffusion and conduction between stable ones, a steep step split into thinner layers;
  grown four layers at a time as it needs, `World::add_layer_under`;
  Stage 49: stirred as far as the turning's dissipation pays, `CellMeta::stirring`, Linden's mixing efficiency 0.2;
  Stage 51: a pour's stream, `CellMeta::landing`, its energy and its entrainment, `jet_entrains`, `fountain_reach`;
  the column's shape, `CellMeta::column_shape`), then settling: (Stage 89) the closure first (`src/closure.cpp`: every sealed vessel with a plunger or a conduit, with those it is joined to, at the pressure it is exactly full at as the step ends, each conduit's crossing and each plunger's move found together there;
  one vessel regula falsi, several Newton with a nested solve for what it leaves;
  `closure_misses`;
  Stage 95: a span that cannot be closed taken in halves, `closure_halved`, a jerked plunger's move taken on by degrees, `closure_loaded`;
  Stage 94: a liquid's head at a port, what stands at a port by the column's levels, a crossing met with what it does to the levels, gravity's work to the taker, vessels open to the room run by their heads;
  Stage 95: a tube's slugs nodes of it, an interface between two moved by their pressures, each half's friction and weight (`slide`), a tube's end by the tube's law over its end slug's half, the work across an interface and gravity's on each half, what comes in unlike the end slug to a node of its own at the tube's end;
  `src/tube.cpp`: a tube's own pass each step, alike neighbours merged, droplets and bubbles riding, a two-phase slug parted, a liquid's top evaporating into the gas over it or split off where its own weight takes it under its boiling pressure, `boil_pressure`), then every cell to its fast equilibria such as boiling and condensation (Stage 63: those that trade a species solved together, `solve_together`;
  past the activity model's range, `stands`, the ions' own stand), every rigid cell exactly full;
  each fast equilibrium probed again only once its cell has changed, and a solid that comes out of a solution by one comes as its grains, `grain_um`: a precipitate, Stage 44);
  the last step's flows by process (`flows()`, GAME_SPEC §13.6);
  `build_settled` (Stage 64): a builder's world at its fast equilibria at the temperatures it states, as a bench opens.
  Stage 112 (GAME_SPEC §6, Side by side): a vessel's liquid as a left and a right column under its one top (`CellMeta::share`, `side`, `held`;
  `Edge::side` between every two of their layers), `split_vessel`, `join_vessel`, `hold_sides`;
  the top's surface film shared out by share;
  `sideways`: one level, a lock exchange at Rotunno et al.'s rate, stirring, diffusion and conduction across;
  the lab's `chains_of`, a view's `split` and `layers_right`, a bench's `sides`;
  each side's bands in the optics (`side_rows`).
  Stage 116 (GAME_SPEC §3, §5): heat conduction as a network solved over the step (`conduct_heat`: closed form to two cells, backward Euler over the step and its halves extrapolated to 64, by elimination in the network's own terms; edge by edge past that, or where a solution would pass its extremes or make less entropy), a strong edge's heat from its cells' balances, `LedgerEntry::conducted` and T1's maximum principle;
  what is under a quantum of a flow carried (`Simulation::carry_over`, `carried`, keyed by `carry_key`: process, edge, species; an expulsion's rounding credited); a column to `MOST_LAYERS` (32).
  Stage 117 (GAME_SPEC §3, The step's length): the guide (`Simulation::set_guiding`, `changed`, `GuideLimits`; `GUIDE_*`): what a step changed of each cell's temperature and amounts, and the heat a phase change hid, against what a step may.
  Stage 125 (GAME_SPEC §9): a nucleus a count in `react()` (particles alone; a solid's first nuclei its first quantum).
  `invariants.hpp`: the invariant kernel (`check_C1`…`check_C8`, `check_T1`…`check_T3`, `check_S1`, `check_V1`…`check_V3`, `check_P1`, `check_X1`, `check_X2`, `check_E1`, `check_N1` (Stage 63: electroneutrality), `check_Q1` (Stage 65: a conductivity within Kohlrausch's limit), `check_W1` (Stage 79: a piston's work its hand's alone), `check_F1` (Stage 89: a crossing down the pressures it was solved at, within its conduit's law, carrying its enthalpy), `check_Z1` (Stage 94: gravity's work the weight's fall), `check_V4` (Stage 95: a tube's slugs fill it), `check_L2` (Stage 112: a split vessel's two sides), `check_all`, `Totals`).
  No engine, no C-library transcendentals (ctest `core_no_libm`).
  Stage 108: other liquids. `species.hpp`: a liquid's group (`SpeciesDef::liquid`), each liquid's own (`LiquidDef`: its density in Kell's form, viscosity, rows) and two liquids' NRTL (`LiquidPairDef`, `splits`) in the solution model;
  a rated law among gases (`Kinetics::Law::Gas`, Westbrook and Dryer's global form).
  `thermo.hpp`: each liquid's own (`liquid_density_at`, `expansion(table, liquid, T)`, `liquid_viscosity`, `liquid_at`) and a cell's mixture's (`cell_liquid_viscosity`, Grunberg and Nissan; `cell_liquid_at`; `cell_liquid_volume`; `liquid_viscosity_of` amounts);
  a cell's expanding volume one group per liquid (`Expanding`: Sealed, Pressed, Content, `AffinityProbe`; water alone to the bit);
  NRTL among a cell's liquids in a liquid's activity (`Mix::liquid_*`, `nrtl()` in `complete()`; `CellMixtures::liquid_*`).
  Stage 111: the surface law's gas driver (`surface_steps`' pressure: its partial pressure, its diffusion to the grains); an edge's buoyant exchange (`Edge::convection`,
  `World::set_convection`, in `exchange_gases`; E1 admits it).
  `sim.hpp`: `gas_rate`, `gas_extent` (exact in the first ordered reactant over a step).
  `invariants.hpp`: L1 (a liquid's activity is x gamma by NRTL, worked out apart), L2 (Gibbs and Duhem).
  Stage 130: salts in mixed solvents. `species.hpp`: `SpeciesDef::solvent_weight` (molality per kg of the liquids), `IonDef::born_radius`,
  `LiquidDef::dielectric`, `LiquidPairDef::dielectric` (a pair's measured table), `SolutionDef::water_dielectric`; `thermo.cpp`: `mixture_dielectric`
  (and its exact slopes), `born()` in `complete()` (each ion's Born term, each liquid's share); `sim.cpp`'s `surface_steps`: a solid dissolves only into a liquid that is there.
  Stage 99: liquids of their own, and liquids that do not mix. `species.hpp`: a liquid's own compressibility, surface tension and whether it holds what is dissolved (`LiquidDef`, `SpeciesDef::dissolves`).
  Stage 127: `sim.hpp`'s `liquids_apart` (two layers' liquids meet at a boundary: the column's own test, for the lab's view).
  Stage 100 (a liquid's end pulls): `species.hpp`'s `LiquidDef::contact_cos` (a liquid's angle of contact with glass), `thermo.hpp`'s `liquid_wetting` and `cell_liquid_wetting`; `world.hpp`: the surface's reservoir of work (`CellMeta::surface`, `surface_cell`, `surface_edge`; made with a world's first tube), `Slid::pull` and `Slid::surface`; `src/closure.cpp`: an interface's pull, a tube's mouth's meniscus, an open end's port at the tube's end, Newton's step turned away from a crossing's turn; `invariants.hpp`: `check_Y1`.
  Stage 101 (the room's pressure): `world.hpp`'s `CellMeta::room`, `World::room_pressure`, `World::open_meta`, `World::Builder::set_room_pressure` (P_ATMOSPHERE moved there: one standard atmosphere); `thermo.hpp`'s `at_pressure`, `held_at`, `volume_at` and `sim.hpp`'s `piston_move` take the room; `src/closure.cpp`'s `Closing::room`.
  Stage 101 (the room's pressure, the lab): a bench's `room.kpa` (`lab.cpp`), saved as `bench.room_pa` (`lab_save.cpp`); every lab use of the room's pressure the world's; what the lab reads as an open cell given `World::open_meta`.
  Stage 101 (the pump): `world.hpp`'s `Edge::pumps` and its fields, `World::set_pump`, `Pumped` and `StepTrace::pumped`; `src/sim.cpp`'s `Simulation::pump_gases` (after the step's work); invariant U1 (`invariants.hpp`); T1 leaves an exchange between cells sealed together to E1.
  Stage 132 (speed): `world.hpp`'s `World::Builder::set_saved` (a saved world: an open rigid cell over-full where the world can spill, as the running lab held it); `sim.hpp`'s `GUIDE_HIDDEN_JOULES` and `GuideLimits::hidden_joules` (a small cell's hidden heat at 0.1 J), `HALVINGS_MOST` (a step's closure halved at most 32 times, `src/closure.cpp`); `src/sim.cpp`'s `solve_together` by each reaction's own terms.
  Stage 132 (the costly steps): `src/conduit.cpp`'s rate roots kept by their arguments (`kept_root`, a table on each thread), a stretch's friction factor once (`heads_with`); `src/closure.cpp`'s `root_of` bracketed by the secant (`further`) and begun from a node's last slope (`Node::slope`); `src/sim.cpp`'s `solve_together`: which reaction is a combination told on the slopes scaled by their diagonal, one left out taken back once those it combined leave, its loops over its reactions' species; `src/thermo.cpp`'s `pair_weight` (NRTL's G kept) and a mixed solvent's dielectric constant once.
  Stage 149 (the corpus and the costs): `sim.hpp`'s `Settled` and `Simulation::set_settle_observer` (each settling that moved its cell, as `project` met it and left it, its rounds and whether the joint solve took part; the state before copied only while an observer is set), `settle_cell` (one cell to its fast equilibria alone, for tools and tests), `Cost`, `cost_name`, `set_cost_clock`, `costs` and `clear_costs` (a step's cost by its parts on a host's clock: the processes, the closure and the equilibria apart, the guide, the step's start and close); `src/sim.cpp`'s `run_processes`, the one body of `step` and `advance`. None of it state.
  Stage 101 (the bell jar, the lab): `glassware.hpp`'s `Vessel::chamber` and its stopcock's and pump's fields (`glass::make`, `chem_glassgen`); `lab_impl.hpp`'s `chamber_of`, `stopcock_of`, `Item::pump`, `pump_work`, `pumping`; `lab_vessels.cpp`'s `gas_around`, `repoint_mouths`, `lifts`, `set_pumping` (a mouth under a jar opens to the jar's air); the `pump` command and control; the stopcock the `cap` control; `ui_controls.cpp`'s `pump_rect`; `conditions.hpp`'s `capped`, `pumping`.
  Stage 102 (columns of mercury, the lab): `lab_impl.hpp`'s `TubingFill`, `Tubing::closed_a`/`closed_b`; `lab_tubing.cpp`'s `fill_tubing` (a tubing laid holding a liquid), a closed end joined to nothing, `standing()` with a vessel standing in another and a bell jar; `tubing.cpp`'s `end_in` (the deepest vessel); `TubingView::head_cm` and the quantity `head_mm`; `play.cpp`'s `scroll_to` (the cabinet), `cg_ui_reveal`, `ChemLab.reveal`; `ui_impl.hpp`'s `px_scale`, `glass_px_per_cm` (the scale follows the bench).
  Stage 134 (a taller bench): `lab_impl.hpp`'s default grid 56 x 30; `ui_impl.hpp`'s `bench_px_x/y`, `bench_cm_x/z` and the plunger's handle at the bench's scale (`ui_geometry.cpp`'s `plunger_ml_at` too); `ui_compose.cpp`'s small fixed sizes times `ks` (the fit and `px_scale`); `ui_input.cpp`'s `begin_signal_drag` (the handle nearest the press; what is in hand has none), `ui.cpp`'s release (a handle let go where it was pressed: a click on the item under it), `ui_press.cpp`'s `grab`.
  `thermo.hpp`: `compressibility(table, liquid, T)`, `liquid_tension`, `cell_liquid_tension`; a sealed cell's and a pressed layer's liquids each giving by its own (`Sealed::at`, `Pressed::at`: sums over the liquids, one liquid's Stage 88's to the bit);
  the hull (`thermo.cpp`: `nrtl_at`, `flash`: Michelsen's shares and successive substitution; `nrtl()` gives each species the activity it has in the liquids the cell stands as); `liquids_of` (those liquids, each species' share in each); molality per the liquids that dissolve (`Mix::solvent`, `CellMixtures::solvent`).
  `strata.cpp`: alikeness counts liquids (`contrast`), a boundary between two layers whose liquids together would be two (`apart`), a layer of two liquids parted, each liquid species crossing between layers down its activity (`liquids_cross`); `tube.cpp`: a gas under a pascal stays with its liquid when a slug parts.
  `invariants.hpp`: L1 for the hull (Michelsen's stability test, worked out apart from the model).

  Stage 110 (cells and circuits): the third primitive `World::conduct` (`world.hpp`'s `Leg`, `LedgerEntry::Kind::Conduct`, `Circuit`, `World::set_circuit`, `Conducted` and `StepTrace::conducted`; `Tube::gel`, `World::set_tube_gel`); `species.hpp`'s `HalfReaction` and `builtin_half_reactions`; `circuit.hpp` (an electrode's materials and their couples' kinetics, `builtin_materials`, `material_of`, `electron_gibbs`, `interface_current`); `src/circuit.cpp`'s `Simulation::conduct` (after the reactions: the circuit's nodal solve, its whole quanta, its energy) and `touch_layers`; `src/strata.cpp`'s `wet_spans` (a column's liquid, its top's own too), `touch_ports` and `cross_tubes` (what is dissolved across a tube's ends and runs); `thermo.hpp`'s `ion_terms` (each ion's conductivity term and its limiting one); `invariants.hpp`: J1 to J4, F1 a gel's tube.
  Stage 139 (electrolysis's core): `world.hpp`'s `Circuit::Element::Kind::Supply` (`volts`, `amps`), `Circuit::mains`, `Conducted::supplied` and `mains`, an interface's `limit_a` and `alpha_a`, `Tube::side_a` and `side_b` with `World::set_tube_sides`; `circuit.hpp`'s `CouplePath` (a couple's exchange current the sum of its paths), `CoupleKinetics::alpha_a`, `interface_current` capped both ways (`NO_LIMIT`); `species.cpp`'s `HalfReaction::make` takes a gas and a couple without a solid; `src/circuit.cpp`: the supply's branch, a gas probed as a bubble, each way's limit, the mains in the energy tree, each liquid edge walked once; `src/strata.cpp`'s `touch_ports` by a split vessel's side; the lab's `stand_side` and `split_for_rods` (`lab_circuit.cpp`, `leave_bath`), its circuit set first in a step.
  Stage 151 (electrolysis's lab): `Kind::Supply` (`lab_impl.hpp`, `lab.cpp`'s bench, `lab_circuit.cpp`'s `supply_output`, `supply_now`, `supply_reading`, `meter_amps`, the `supply` command), `instruments.hpp`'s `Supply` and `amps_reading` (the meter a Fluke 177's), `ui_impl.hpp`'s `Jack` and `jacks_of` (every instrument's jacks, the leads', `press_lead`'s and `locate`'s), `supply_rects` and `type_supply`; `tutorial.cpp`'s `step_s`; `conditions.cpp`'s `amps`, `set_volts`, `set_amps`; `lab_views.cpp`'s electrode gas into a vessel's bubbles; benches and tutorials `electroplating`, `iodide_electrolysis`.
  Stage 140 (a battery): `world.hpp`'s `Circuit::Element::Kind::Diode` (`saturation`, `ideality`); `src/circuit.cpp`'s diode branch and its inner node; `Kind::Led` and `Kind::Resistor` (`lab_circuit.cpp`'s `element_amps`), `instruments.hpp`'s `Led`, `led_amps` and `led_glow`; `ui_impl.hpp`'s LED and resistor jacks; `ui_leads.cpp`'s lead from a rod's clip; `conditions`' `lead`; the bench and tutorial `battery`.
  Stage 155 (electrochemistry's follow-ups): `src/sim.cpp`'s `conduct_heat` holds a network back for every cell by its own state; `src/circuit.cpp`'s tolerances (`CURRENT_SHARE`, `CURRENT_STALLED`) and a segment's remainders; `invariants.cpp`'s J2 and J3 allowances; the benches and tutorials `iodide_electrolysis` (a divider) and `battery` (a resistor, a meter, a balance: the discharge).
  Stage 159 (a plume): `optics_pixel.glsl`'s `BODY_VECS` 9 and `bubbles_at(body, x, y, chord)` (a plume's chord through its column), `optics_scene.hpp`'s `OpticsBody::plume_x`, `ItemView::plume_*` (`lab_views.cpp`'s `bubbles_into`).

## `native/datagen/`

- `chem_datagen`: embeds `data/elements.json`, `species.json` (with each dissolved species' ions), `reactions.json`, `solutions.json` (Pitzer's parameters), `flow.json` (Stage 89: a conduit's law) and `data/optics/` in the core at build time, deriving atoms from formulas (`formula.hpp`) and refusing an unbalanced reaction (ctest `datagen_refuses_*`).
  Generated: `chem/builtin_ids.hpp` (species and reactions by name).

## `native/game/include/lab/`

- The engine-free lab layer, namespace `lab` (GAME_SPEC §13).
  `lab.hpp`: `Lab`, a bench of equipment over one closed world, on a grid of squares (each item on a footprint), writing notices in levels of what happened (GAME_SPEC §13.4), with goals on Storage's slots (GAME_SPEC §13.5;
  Stage 61: the outbox, as many slots as it needs), and an item from the inside for the debug panel (`Lab::debug`: composition, flows, each reaction's rate, affinity and what limits it;
  GAME_SPEC §13.6), a `viewer` (Stage 42: the spectral viewer, no matter, its probe's link saved and not digested), Supplies (Stage 61: a bench item without a square is a template in a world of its own, no part of the room's, a copy grafted in by `take` or by a command naming it;
  the trash freezes and, emptied, retires;
  the world's boundary and C9 in the core), driven by JSON commands (`take`, `place`, `move`, `stow`, `trash`, `restore`, `empty_trash`, `heat`, `unheat`, `valve`, `stir`, `pour`, `tip`, `attach`, `detach`, `under`, `undrain`, `submit` (to a slot of the outbox), `goal`, `ungoal`, `wait`, `wait_until`, `probe` (Stage 42);
  `record`, `log`, `unlog`, `erase` (Stage 54);
  `insert`, `remove`, `tune`, `blank`, `note` (Stage 55);
  `holder` (Stage 56);
  `divider` (Stage 112);
  `hold`, `invert`, `unpour`, `cap` (pouring as a control: a held pour's `pour {from, rate}`, a placed pour's cap);
  signals: `part`, `scrap`, `sense`, `unsense`, `set`, `wire`, `unwire`, `rig`, `unrig`, `reset`, `ack`, `circuit`, `uncircuit`), with reports, events, a SHA-256 digest of the whole state (`sha256.hpp`), and save/load.
  `ui.hpp`: `Ui`, the screen (GAME_SPEC §13.1): a pointer in, lab commands (a frame's steps under a budget of the CPU's time, `set_budget`: the same cost at any speed, Stage 36), a draw list in two parts and the optical pass's scene out;
  (Stage 164) `Ui::set_threaded(on, most_ms)`, `threaded`, `waits`: a frame's steps on one thread of the screen's own, the stepper (`ui.cpp`: `Impl::work`, `launch`, `step_batch`, `collect`, `finish_batch`; `ui_impl.hpp`: `Impl::Batch`, `Impl::Held`, the lab's handle that collects first, `Impl::Painting`, under which a view stands), collected by whatever is next asked of the screen but its painting (`draw`, `optics`, `view`, `scene_view`, `view_moving`); `LAB_THREADED=1` for every screen of a process; `tutorial.hpp`: `Tutorial::settled`, `sampled`, `merge` (what the stepper asks of a tutorial after each second, and keeps for it); `native/tests/game/test_threaded.cpp`.
  every gesture is decided here, not in a host: the selection, the drawer of signal parts, wiring from ports, the part editor, the viewer's probe;
  and the view of the room (Stage 42: 1x to 16x, the room laid out anew at it;
  while it moves the scene stands, `view_moving`).
  `walls.hpp` (GAME_SPEC §6, Stage 53): a vessel's wall in rings, pure: its floor and rings from its shape, Churchill and Chu's vertical wall into water or air (`data/walls.json`), Zehner and Schlünder's powder bed, a floor's base facing down and radiation by a wall's emittance;
  the lab's `set_walls` sets each ring's contacts and its own outside each step, a burner heats the floor;
  the pass reads each ring's and each layer's temperature from a set's `TEMPS_ROW` (`heat_of`).
  `bubbles.hpp` (GAME_SPEC §11, Stage 45): boiling's bubbles, pure: a heated floor's convection and its onset, Rohsenow's boiling, a bubble's size, rise and condensing up the column, derived each step from the burner's flow (`data/boiling.json`), not state;
  `check_B1`.
  `surface.hpp` (GAME_SPEC §11, Stage 165): a liquid's surface as a shape, pure: the edge's height by Laplace's first integral (`edge_height`, `puddle`), its arc (`Arc`, `arc`, `between`), what it adds under a surface (`band`, `over`), a pool on a level floor (`pool`), and a cell's liquid's length and angles (`of`; `data/surface.json`);
  Stage 165 in `contents.hpp`: `lying` takes the liquid's surface and gives its footprint, its edge's arcs, a pool and its going over to the level surface (`Lying::pooled`, `to_wall`); in `optics_scene.hpp` the shapes' head grown to 15 vec4s (`SURFACE_LIE`), in `optics_trace.hpp` `Inside::edge` and its footprint, in `shader/optics_pixel.glsl` `edge_over`, `edge_crossing` (surfaces 7 and 8 of a core); ctest `shader_words` (`tools/check_shader_words.py`: the per-pixel source names nothing by a word GLSL reserves); `LAB_O15_PRINT=1` (O15's counts body by body);
  Stage 172 (a lip holds, a stream as drawn): `lab_pouring.cpp`'s `lip_hold_cm` and `Item::runs` (a dry lip holds a puddle's thickness; one flag a pour, saved); `contents.hpp`'s `lying` gives a turned vessel's lip-side edge (down to the lip from what stands over it); `ItemView::drains_ml_s` (an outlet's rate); `ui_compose.cpp`'s streams (a shoulder as a path's body with no glass, `stream_tubes`; a column onto the middle of the first surface under it, `lands_at`; an outlet's), `ui_controls.cpp`'s `stream_reach` and `drawn` (a pouring vessel stands so its stream is on the middle);
  its rework: `ui_controls.cpp`'s `tilt_pace` (a hand's pace) and `poured` (a stream's form from its vessel's mouth, head and rate); `optics_trace.hpp`'s `trace::stream`, `trace::Stream` and `Patch::stream` (a path's shape with no glass, its section an ellipse changing along it, met by stepping; `stream_radii`), the pass's `stream_radii`, `stream_at`, `stream_meet` and `stream_normal` in `optics_pixel.glsl`; `OpticsTube::stream` and `OpticsSection::stream` (a stream's body is a path's, of its vessel's complex); `contents.hpp`'s `Lying::gathered` (a little liquid on glass that is no level floor: a pool where the glass is lowest, `gathered_holds`) and `surface::Liquid::runs` (a lip a stream runs over: the liquid level to it);
  `drops.hpp` (GAME_SPEC §11 Drops, Stage 174): a tip's drop (`drop_cm3`, `weight_factor`), dripping or a stream (`jets_weber`, `jets_ml_s`), a stream's length before it breaks (`breaks_cm`), a thread's breaking (`growth`, `fastest_ka`, `thread_drop_cm`), pure, from a liquid's tension, density and viscosity (`drops::of`); its data `data/drops.json`, embedded (`drops_data.hpp.in`);
  Stage 174, one model of what leaves a lip or a tip (GAME_SPEC §11, The air between): `lab/stream.hpp` and `stream.cpp` (pure: `Exit`, how a stream leaves a lip or a tip; `along`, `seconds_to`, `along_to`, `fallen`: where each bit is a time after; the lab's for when it lands, the screen's for where it is); `lab_pouring.cpp`'s `aired` (a tip's or a lip's law owed to a drop or let go as a stream; `Item::aloft`, the one account of what is in the air; the air's own cell `<id>~aloft`, a passing cell, made when first needed, and its drains `exits` and `lands`), called by `set_pours` (a hand's and an upside-down pour; a script's is direct) and `set_outlets` (`lab_vessels.cpp`), with `air_lands` for a vessel no longer at a tip; `Lab::pour_tilt` (the tilt a held vessel's law gives a rate at), `Lab::pour_starts` (the least tilt at which something leaves it); `LIP_HOLDS_S`, `LIP_BACK_S`, `film_holds` (the lip's film, the pour's rule and `pour_starts`'); saved as an item's `air` (`state_tables.cpp`'s `aloft_record`);
  Stage 174 in the kernel: `CellMeta::passing` (a cell its liquid only passes through: the step's guide leaves it out, `sim.cpp`), `World::Builder::set_passing`;
  Stage 174 in the stream's shape: `trace::stream(path, form, out, why, ends, begins)` and `trace::Stream::profile` (its section's area along it at eight places), held in the patch after each piece's surface's (`optics_trace.cpp`'s `path_shape`, `stream_radii`; the pass's `stream_radii` reads `shape_vec(at + 9..11)`); the step by the section as it is (`stream_hit`, `stream_meet`);
  Stage 208, layered pours: `Item::Aloft::made` (what left, of the cell it left from; saved, not digested), `ItemView::Aloft::made` and `ItemView::leaving`; `ui_compose.cpp`'s stretches a slug of each alike run (`Ui::Impl::ALIKE`) and in-air times moved by `owed` (the frame's clock); `optics_scene.cpp` `bands_of` at the surface's shape;
  Stage 207, a hand's search for its tilt: `Lab::pour_tilt(id, ml_s, near)` (from `near`, by false position), `Lab::pour_starts` (sixteen halvings), `Ui::Impl::aim_tilt`; `contents::pour_tables_built()` (`plain_pour`'s tables, eight kept);
  Stage 174 on the screen: `ui_compose.cpp` draws only `ItemView::aloft` (`run_of`: a stretch of a stream along its path, with its profile; `blob`: a drop, an ellipsoid along a way; `broken_from`; `drawn_along`: the lab's account of a bit's fall set on the drawn path); a hand's four moves (`ui_controls.cpp`'s `Ui::Impl::hand_frame` and `begin_move`, `Hand`: to its pouring place and back by the screen's clock, on curves that start from the speed the last move left; pouring and let go by the lab's: `pour_since`, `pour_ml`, `pour_means`, five seconds from the press, the tilt and the stream's reach (`reach_cm`, `lead_cm`) followed at `FOLLOW_RATE`; `back_since`, `back_ml_s`), the clock's speed by keys (`step_speed`, `ui_input.cpp`), the kept beams' look at a heap (`optics_scene.cpp`: a body's content tag and its rows), `Ui::Impl::breaks_of`, `stream_reach` by `stream::lip`;
  `contents.hpp` (GAME_SPEC §11, Stages 30 to 32): what lies in a vessel at any turn, pure: the volume under a level, the liquid's surface, the sediment's flat section and pile, a vortex's cone and the energy it stands for (`swirl`), the lip and what runs out of a round mouth (`over_brim`);
  one model for the lab's pour by hand, its stirring and the picture;
  `check_H1`, `check_H2`.
  `tutorial.hpp`: `Tutorial` (GAME_SPEC §13.2): steps with checks read from the lab's view and the screen (the selection, the part editor), failures, a goal, results (a species', or any quantity's start, least and most);
  drawn by the screen as a card and a pointer at the next gesture;
  strict (the card's switch, as opened: Stage 41) the screen takes only its step's gestures and holds the clock for them, free it only points.
  The experiments (§13.7, Stage 41): `data/experiments.json`, each a bench and its tutorial, listed by the top bar's "experiments" (`Ui::experiments`, `Ui::choose`) (Stage 78: one scrolled column under a search field, `experiments:search`, by `search.hpp`'s matching;
  a play scrolls to a row out of sight, `lab::scroll_to`);
  the roadmap of those to come, `docs/EXPERIMENTS_ROADMAP.md`.
  `conditions.hpp`: a quantity of an item measured from the lab's view (purity included), comparisons, the guided lists a sensing part's editor offers (kinds, materials, measures: what the item has now), and the conditions tutorials are written in (read from JSON by `src/conditions_json.cpp`).
  `signals.hpp` (GAME_SPEC §13.3): timers, monitors, controllers, alarms and notice parts, circuits that hold them, wires, rigs (a controller's follow its level, a valve to it, stirring by PWM) and what a monitor or a controller senses;
  `evaluate`, one step's signals, synchronous;
  `check_G1` to `check_G4`.
  `control.hpp`: a controller's tuning, pure: a step's response fitted (first order with a delay, or an integrator), SIMC's PI gains (Skogestad 2003) for a speed, the loop's margins;
  the lab tries what a controller controls on two copies of itself to get the response, two of the copies' seconds at each of its own steps (Stage 39: the trial in the save and the digest).
  `colour.hpp`: CIE L\*a\*b\*, CIEDE2000, the eye metric fitted to the user's marks (`eye_difference`, visible above 8), OKLCh gamut mapping, what the screen shows, sRGB, and the fixed bands' measured error.
  `optics_trace.hpp` (GAME_SPEC §12.3): the truth's tracer (bodies as surface patches, 3D rays, float64, on the CPU;
  written apart from the pass's own, which is in the per-pixel source).
  Stage 96 (Bent cylinders): a shape's pieces, each a frame of its own for some of its patches (`Piece`), a torus's ring swept about its own axis (`Patch::sweep`), a tube's shape from its path or a stretch of it (`trace::tube`), what lies in it along it (`Inside::slugs`, `place_along`), a tube as seen (`tube_over`, `tube_footprints`), `check_O31` (a path's shape is closed), a group's member not there for a ray (`Member::gone`: a bridge met in another layer);
  Stage 127: a vessel's liquid strata as an `Inside`'s slugs with no tube (`STRATA_MOST`): the stratum that holds a place, the boundaries between them level surfaces;
  `optics_scene.hpp`: the renderer's scene from live state (`optics_compose`: bodies, spectra at 1 nm, lines, the room light's energy table, each body's shape as surfaces with how it lies and what lies in it, the wall as a table of exact integrals;
  a screen, a slab that emits its image through three primaries (Stage 42: the images' buffer, `check_O17`;
  `optics_point`, one ray's light at a point, and `check_O18`, the view a similarity);
  `OpticsBody::layer`: what is held stands a gap nearer the eye, in one world of the screen's pixels;
  Stage 96: a tube's section is a body (`OpticsTube`, `OpticsBody::tubing` with its stretch; `OpticsScene::sections`), its shape with its pieces and its slugs in the shapes' buffer, its tags by its path and its slugs, its footprints the tracing passes' rectangles and the grid's squares; a bridge, a member of every layer it goes through and met by a ray once (`OpticsBody::layer_to`; GAME_SPEC §12.3, Tubing layers);
  Stage 96: a tube's slug its own liquid's colour (`OpticsTube::Slug::layer`: a band of the body along the path, read by `tube_along` in the per-pixel source); a torus met by a ray along its axis solved from where the ray is level with its tube's circle;
  Stage 127 (A vessel's liquids, each its own medium): `LayerView::apart` (`lab.hpp`: a layer meets the liquid under it at a boundary); the scene's strata in the shapes' head (`SHAPE_BLOCK` 12: `STRATA_LIE`, `STRATA_SETS`), each one's index and k in its lowest band's set, in the body's tags; the per-pixel source's `liquid_media` and `inside_between`; `check` O32 in `test_reflection.cpp`;
  Stage 98: `tubing.hpp`: how flexible tubing hangs (`hanging`); the lab's hose between two syringes (`lab_tubing.cpp`: `lay_hose`, `take_hose`, `follow_hoses`), a tubing's bore a choice (`glass::tubing_of`), the screen's 12 mm (`ui_tubing.cpp`);
  Stage 100 (capillary tubing): `glassware.hpp`'s `tubing_bores_offered` (a bore from 0.5 mm; a bend no tighter than the tube's outer diameter); `lab.hpp`'s `TubingView::column_cm`, `rise_cm` and `dips`; a tubing's own quantities `column_mm` and `rise_mm` (`conditions.cpp`; a tubing's id an item to a condition: `conditions_json.cpp`); a vessel's height for a tube's end its inside floor's (`lab_vessels.cpp`: `set_heights`); a tubing's readout (`ui_readout.cpp`) and its button's bores in turn (`ui_tubing.cpp`); `tubing.cpp`'s `pictured`: a vessel's stretch at most half the tubing only where both ends are in vessels.
  Stage 100 (a thermometer of mercury in glass): `glassware.hpp`'s `Vessel::thermometer` and its stem's numbers (`stem_tall`, `stem_across`, `stem_bore`, `ice_mark`, `glass_grows`, `glass_conducts`); `src/lab_thermometer.cpp`: `thermometer_of`, the stem laid and followed (`lay_stem`, `stem_points`, `follow_stems`; `Tubing::stem`), the glass fitted and the stem's heat set each step (`fit_glass`, `set_stems`), the scale and the reading (`thread_at`, `marks_of`, `thread_cm`, `reads_c`); `ItemView::thermometer`, `reads_c`, `thread_cm` and `TubingView::stem` (`lab.hpp`); the quantity `reading_c` (`conditions.cpp`, `notebook.cpp`).
  `tubing.hpp` (Stage 97, GAME_SPEC §13, Glass tubing): where a tubing laid on the bench lies, pure: the core's path from its points, the vessel an end is in (`end_in`), a path crossing itself, the tubing layers (`layers`), the picture's path with its bridges and its cuts (`pictured`);
  Stage 97: `lab.hpp`: `TubingView`, `LabView::tubings`; the lab's `tubing` and `untube {tubing}`, ends that follow the bench, a tubing in the report, the save and the digest; `glassware.hpp`: `glass_tubing()`; `conditions`: a vessel's `tubes`;
  Stage 97: `ui`: glass tubing's sections among the scene's bodies (`compose`), laid by clicks from the parts' drawer (`tubing_press`, `lay_press`), `tubing:*` and `tubing-point:*` located; `optics_scene.hpp`: `OpticsRoom::px_per_cm` (a tube's scale), a vessel's tube of its vessel's complex alone;
  `bent_demo.hpp` (Stage 96): the tubes' scene, optics alone, beside the prism's (`OpticsDemo`): a siphon in the three kinds of section, an arch, an S in depth;
  Stage 46: every row a long-wave segment after the visible rows, two lights, each body's temperature (Kirchhoff in every shading, glass absorbing in both tracers), the grid on the room's own squares at any view (no body left out), bodies hidden from a sensor's rays, a sensor's display (`OpticsBody::Sensor`, `OpticsRelay`: the long-wave light at its frame, a record a pixel in a pool, `check_O21` to `check_O25`, `optics_relay_truth`), the debug infrared view (`Ui::set_infrared`);
  Stage 78: a liquid metal (mercury) a mirror in both tracers, its k a row of each set (`LIQUID_K_ROW`), and the room's faces ruled as the wall is, a ray put at its place on a face (`FACE_X`, `FACE_Y`;
  the header's ninth vector);
  the rectangles of the bodies that bend, where the passes that trace run), the reference renderer (the truth at a pixel, and `OpticsFrames`: the renderer's own frames, each pixel's history), `optics_compare` (O4), the truth of a pixel's area by its own tracer (`optics_area_truth`), `check_O1`, `check_O2`, `check_O7`, `check_O8`;
  the one reading (Stage 29, the only one from Stage 35: `docs/TDD_35_ONE.md`), a pixel's own rays traced in the pass, a pixel its beam's reading and the mean of its rays' corrections: `check_O9`, `check_O10`, `check_O11`;
  and (Stage 33, the pass made fast: `docs/TDD_33_FAST.md`) a pixel's beams kept while its shape key is the same and the corners of neighbouring pixels shared (`OpticsFrames::keep`, `share`), `check_O12`, `check_O13`;
  and the same source in single precision on the CPU (`src/optics_single.cpp`: every sum a float's, the GPU's tolerances;
  `src/optics_pixel_host.inc` is what each arithmetic wraps the source in, `src/optics_frames.hpp` the frames behind `OpticsFrames`, which takes `single`): `check_O15` (a ray), `check_O16` (a pixel's settled colour;
  Stage 35).
  Stage 167 (T-REN-3's Phase 0, `docs/TDD_167_RECOLOUR.md`): `src/optics_recolour.inc`, included by the reference after the source, `optics_recolour_study` (what a pixel that bends light would lose keeping its correction rays' geometry, by route at nodes of the spectrum, and colouring it anew; nothing in the pass reads it); `OpticsFrames::corrections` (of a frame's rays, the corrections').
  Stage 169 (T-REN-3's Phase 1, `docs/TDD_169_BRANCH_GEOMETRY.md`): a later branch kept as geometry in `RayMet` and a kept beam's record (42 vec4s), coloured where it is read (`branch_light`, `slot_does`, `ray_shade_from`); a bending body's colours out of its shape tag; `OPTICS_BRANCH_HOOK` (the CPU's: what a reflection's legs meet, `LAB_RECOLOUR_LEGS`).
  Stage 176 (`docs/TDD_176_BRANCH_BETWEEN_NODES.md`): a kept beam's later branch keeps its geometry times its share at each node, and `beam_shade` reads its light linearly in its share between the nodes, as the mirror's share is read (O7).
  Stage 171 (T-REN-3's Phase 3, its first part, `docs/TDD_171_SURFACE_GRAIN.md`): `optics_compose` draws a liquid's surface row (`FORM` z) to a sixty-fourth of a pixel, as Stage 33 draws what lies in a vessel.
  Stage 201 (`docs/TDD_201_LEAN_PASS.md`): a kept beam's record keeps the wall under its fixed estimate's steps (`KEPT_WALLS`, `wall_step`, `wall_signature`, `walls_begin`, `walls_end`; `KEPT_VECS` 59), `check_O35`, `OpticsFrames::walls`, `walls_fresh`, `corrupt_walls`; the lean pass (`lean_pass`, `lean_missed`, the stubs in `ray_met`, `beam_trace`, `beam_cut`, `beam_correction`, `beam_fan`; on the CPU `OPTICS_LEAN_ASKED`, `OpticsFrames::split`, `lean`, `state`), `check_O36`.
  `play.hpp`: a play, gestures as data a frame at a time (`data/plays/`), what `make pass-cost` times and the tests count (Stage 42: a step may set the bench out, turn the wheel, and ask the host for a picture).
  `spectrometer.hpp` (Stage 42): the spectral viewer's probe, pure: a disc's light at every nanometre, rays through points uniform over it, coarse first, settling to the disc's integral (`check_O19`);
  its screen's picture (an RGB8 image: a column a nanometre, the rainbow of each wavelength as the game shows a spike of it).
  `thermal.hpp` (Stage 48): a thermal camera, pure: its palettes (`data/thermal.json`), its span and auto gain, the search for its hottest and coldest a step at a time (`ThermalSearch`, `check_O26`), what its screen shows over its picture (`thermal_overlay`);
  the lab's `thermal` kind (`frame`, `thermal` commands), the screen's camera (its frame by its handle, `Ui::thermal`) and the scrolling cabinet of square boxes are in `lab.cpp` and `ui.cpp`.
  `instruments.hpp` (Stage 50): the lab's instruments, pure: what each states of itself (`data/instruments.json`: balances, a thermometer, a pH meter, the hand), offsets drawn from a bench's seed (`share`), a reading to its resolution, a balance's conventional mass (OIML D 28) and its display in seven segments, `check_I1`;
  the lab's `balance` kind (`weigh`, `weigh` onto, `unweigh`, `tare`), a bench's `readings` (truth or instruments) and `seed`, a vessel's `label`, the hand's `about` on `pour` and `tip`, and the screen's readout by instruments and typed amounts are in `lab.cpp` and `ui.cpp`.
  Stage 52: volumetric glassware (`glassware.hpp`: a burette, a pipette, volumetric flasks, measuring cylinders, a foam cup;
  an `outlet` at a foot and its tip's bore from the delivery time, a `mark`, tolerances);
  in the lab an outlet vessel `attach`ed on a mouth drains through its stopcock (`set_outlets`), `fill` to the mark, a thermometer's lag (`follow_thermometers`).
  Stage 54: the notebook (`notebook.hpp`: what an instrument reads of a quantity, `fit_line`, an axis's transform, `evaluate`, a report's expression);
  the lab's `record`, `log`, `unlog`, `erase` (saved, not digested), a gauge's `read_kpa`, an unknown amount drawn from a range;
  a tutorial's `report`, checked on the card;
  the screen's notebook panel and its plot.
  Stage 55: a spectrophotometer (`spectro.hpp`: its lamp, slit, stray light;
  a sample's absorbance from the pass's spectra;
  the lab's `spectrophotometer` kind, `insert`, `remove`, `tune`, `blank`, the cuvette read at the beam's height), a cuvette, a number written in the notebook (`note`), a report's predictions, progress through the experiments (`Ui::progress`, kept by the Godot host).
  Stage 56: the spectrophotometer's heated cell holder (`holder`, `set_holders`: a heater from the mains into the cuvette's lowest layer), the experiment `rates`.
  Stage 57: transport to a grain by Sano's measured Sherwood number from the stirring's dissipation (`surface_steps`' `dissipation`, `dissipation_per_kg`), crystals that dissolve at transport's pace (`Kinetics::dissolves_by_transport`), the experiment `solubility`.
  Stage 58: the calculator and the reference (`calculator.hpp`: molar mass from `chem/formula.hpp`, moles, solution, dilution, a reaction's stoichiometry and yield, the model's solubility), in the notebook's panel as tabs;
  the check `calculated`;
  a play's `type`;
  the experiment `prepare`.
  Stage 59: a filter funnel (`filter_funnel`: an outlet vessel draining through its paper by Darcy's law from its Herzberg time, `set_outlets`;
  a residue scraped out), the experiment `separate`.
  Stage 60: the planner (`planner.hpp`: a target worked back along a chosen route;
  the notebook's fourth tab;
  a goal set from it), the experiment `yield`.
  Stage 62: the experiment `quota` (crystals from malachite to a quota, on the planner).
  Stage 66: the experiment `seed` (a stirred seed breeds, a still one grows).
  Stage 71: ice (`ice`, `water_freezing`, supercooling), a vessel in a vessel (`stand`: the other's volume integral less what stands in it, `World::reshape_column`;
  ring-by-layer contacts, `set_facings`), a test tube, a bench vessel's `celsius`;
  the experiments `freezing_point` and `heating_curve`.
  Stage 65: a conductivity meter (`instruments.json`;
  a vessel's `us_cm`), a room's carbon dioxide (420 ppm unless a bench's `co2_ppm` says), a report's log10, ln and sqrt;
  the experiments `standardise`, `vinegar`, `carbonate_curve`, `buffer`, `salts_ph`, `antacid` and `conductivity` (curriculum 14 to 20).
  Stage 76: eight metals (Ca, Mg, Ba, Ag, Fe, Zn, Al, Co), their salts, hydrolysis and thirteen precipitates, in the free lab's supplies.
  Stage 81: complexes (ammines, hydroxo complexes, thiocyanates, CoCl4 2-, chromate and dichromate, EDTA and Eriochrome Black T), their colours, their reagents in the free lab's supplies.
  Stage 82: a flame's light (`flame.hpp`, `data/flame.json`: NIST's atomic lines by Boltzmann's populations, the monohydroxides' bands;
  `flame::glow` a cone's `OpticsBody::glow_add`, its lines' band cuts `glow_spikes`), the `flame_test` command (a loop's drop in a lit burner's flame, its `flame_load` fading), lithium and strontium;
  light brighter than the display keeps its hue.
  Stage 91: redox in solution (manganese, iodine's forms, the sulfur oxyanions;
  triiodide, iodine with thiosulfate and permanganate with iron(II) fast equilibria, persulfate oxidising iodide the solution law;
  `test_redox.cpp`), the experiments `iodine_clock` and `redox_titration`.
  Stage 92: the metals as solids and hydrogen;
  displacement and metals in acid by the surface law;
  bubbles stir (`Simulation::bubbling_`, g u);
  a solid a surface reaction makes comes as its own grains;
  copper's hydroxo complexes and the base route to copper oxide;
  each metal's colour by Fresnel from its measured n + k (`data/optics/metal_*.csv`, media `nk` and `fine`, `optics::fine`);
  `test_displacement.cpp`;
  the experiments `activity_series`, `copper_cycle` and `hydrogen_volume`.
  Stage 85: a report's choices and unknowns from a list (`one_of`), discharge lamps (`lamps.hpp`, `data/lamps.json`) and the viewer's lines, a filter crucible and its wet cake, a drying oven, the experiments `gravimetric`, `qualitative`, `lechatelier`, `kc`, `ksp`, `hardness` and `spectra`;
  iron(III)'s Pitzer pairs;
  no fast equilibrium past the activity model's range (`within_range`).
  Stage 79: the gas syringe (`gas_syringe`: its plunger a piston, `plunger {item, ml | free | lock}`, `tube`, `untube`, its nozzle's `cap`, on a mouth by `attach`;
  its handle a physical control dragged on the bench, the clock running while a hand works it), a bench's `setup` (commands before anyone acts);
  the experiments `syringes`, `boyle`, `charles` and `molar_volume`.
  Stage 61: `search.hpp` (an item's keywords and a query's match, for Supplies' and Storage's search fields), the supplies' pictures captured ahead (`Ui::capture_pictures`, `add_pictures`;
  `chem_tool capture`, `make pictures`, kept by the Godot host;
  Stage 86: keyed by the renderer's files too, `RENDERER_KEY`, made at build time by `native/cmake/renderer_key.cmake`;
  Stage 93: kept by key in a store every worktree shares, `tools/pictures.py`, each missing one captured alone, side by side, `Ui::picture_keys`, `capture_picture`).
  `view.hpp` (Stage 42): the view of the room, pure: a scale and the layout's point at the room's corner, zoomed about a point, moved, clamped.
  `native/game/shader/optics_pixel.glsl`: the per-pixel method (GAME_SPEC §12.2), one source compiled as the Godot host's compute shaders and, on the CPU, as the reference in float64 (`src/optics_reference.cpp`) and whole in single precision (`src/optics_single.cpp`);
  it keeps to what GLSL and C++ read alike.
  A pixel is the light of all its rays (§12.3): it traces its beam (its corners and its middle at four wavelengths) through the bodies' surfaces, reads the wall's table exactly over the beam's footprint, and adds the mean of a few traced rays' corrections.
  On the GPU a pass costs what its shader could do, done or not, so the host compiles the source four times: the pass over the whole screen without the tracing (`OPTICS_SCREEN_PASS`), over the rectangles of the bodies that bend a pass for the corners pixels share (`OPTICS_CORNER_PASS`) and one for the pixels' beams (`OPTICS_BEAM_PASS`), and (Stage 42) a view's change (`OPTICS_RESAMPLE_PASS`: while the view moves the pixels carried from the settled ones, at rest each pixel's state carried once;
  the reference's `OpticsFrames::resample`, `O20`).

- (Stage 116) `converge.hpp`: a session at steps of a length (`converge_play`: every wait to its seconds exactly), what instruments read of each vessel after each command (`converge_readings`), two runs compared in the resolutions (`converge_compare`); `chem_tool converge` and the gate's `converge` cases.
- (Stage 190) `src/renderer_key.cpp`: the renderer's key (`ui_impl.hpp`'s `renderer_key()`) from one translation unit; the generated `lab/renderer_key.hpp` written only when the key changes (`cmake/renderer_key.cmake`). The test binaries' own code at `CHEM_TEST_OPT` (-O1) and `CHEM_TEST_DEBUG` (-gline-tables-only), the libraries at -O3 -g (`cmake/fp.cmake`'s `chem_test_flags`).
- (Stage 199) `verify.hpp` (GAME_SPEC §13.7, Verified by playing): `Pupil` (a screen played by a tutorial's own gestures, moved from `tests/support/pupil.hpp`, now its doctest face), `follow_through`, `play_as_person`, `verify` (a catalogue's experiments: files opened, tutorials played strict, at a person's pace and free, the end's truths worked out), `verified_json`; `test_verify.cpp`.
- (Stage 203) `verify.hpp`: at a run's end each report answer held to its truth and a single choice to one holding; the lints before playing (a label on what a vessel holds by instruments, the items gestures name), `Verified::warnings` (a tolerance tighter than the readings support); `VerifyOptions::unknowns`, the sweep (each range at its ends and middle, each `one_of` entry, played strict; `VerifyRun::point`). `notebook.hpp`'s `evaluate`: a report's `answer` from the notebook (`first`, `last`, `entry`, `least`, `most`, `count`, `endpoint`, `x_at_least`, `x_at_most`, `at`), the entries it read; `test_notebook_answer.cpp`.
- (Stage 204) `verify.hpp`: `VerifyOptions::record`, the strict run's golden record (`VerifyRun::digests`, `readings`: a line a step, the report's last), `golden_compare` (0 the same, 3 its readings within resolution, 1 moved), `golden_text`; `follow_through`'s `passed`. `bench/verify/ID.jsonl` and `.readings.jsonl`.
- (Stage 198) A lab written back as a bench (GAME_SPEC §13; D8): `Lab::bench` (`lab_save.cpp`) from `Lab::Impl::opened` (the bench as opened, its setup run; `Lab::build`) and `arranged` (the commands taken while no time had passed; `Lab::command_run`), both derived; `test_bench_of.cpp`.
- (Stage 202) `sim.hpp`: `Simulation::bubbling`, `restore_bubbling` (what each cell's bubbles stir it by on the next step: state, saved); `state_tables`: `SavedLab::bubbling`, the save's `remainders.bubbling`.
- (Stage 188) A lab copied cheaply (GAME_SPEC §13): `Lab::copy` (`lab_save.cpp`, `Lab::Impl::copied`; `Trial`'s copy; `Simulation::clear_counts`); a supply's template a shared `Lab::Impl::Pattern` from the process's cache (`pattern_of`, `tables_key`, `lab_items.cpp`; `lab::supply_templates_built`); the trial's, the rollbacks', the menu's and `chem_tool pace`'s copies.
- (Stage 185) The instruments' screen entries (`ui_kinds.cpp`): `UiKind`'s `stand` (`KindStand`), `slider` (`KindSlider`), `screen`, `bare`, `record`, `KindBody::index`; `kind_takes`, `stand_kind`, `slider_kind`, `bare_kind`; the viewer's, camera's, balance's and spectrophotometer's rects and sizes moved there; ctest `lab_kinds` with no screen allowance.
- (Stage 184) The instruments as entries (`kinds.cpp`): `KindDef`'s `under`, `lift_cm`, `matter`, `a`, `commands`, `words`; `measure`, `step`, `release`; `kind_taking`, `Lab::Impl::instrument`, `step_kinds`, `lift_on`; `stands_under` and `holds_matter` moved to `kinds.cpp`; `kind_def(Kind)` by the enum.
- (Stage 183) The screen's side of a kind as its components: `src/ui_kinds.hpp`/`ui_kinds.cpp` (`UiKind`: drawn size, `jacks`, `body` (`KindBody`), `readout` (`KindReadout`), `drop`; `ui_kind`, `ui_kinds`, `rod_kind`, `settable_kind`; `Jack`, `jacks_of` at namespace level); `Ui::Impl` named publicly, incomplete outside `src`; ctest `lab_kinds` without the screen's allowance.
- (Stage 182) An item kind as its components (GAME_SPEC §13): `src/kinds.hpp`/`kinds.cpp` (`KindDef`: name, footprint, `cell`, `rod`, `ports`, `reads`, `settings`; `build`, `circuit`, `view`, `report`, `stated`; `kind_def`, `kind_defs`, `is_rod`, `kind_size`), the circuit's five kinds; `tools/check_lab_kinds.py` (ctest `lab_kinds`).
- (Stage 181) The digest made from the records (GAME_SPEC §13, The digest): `Lab::digest` (`lab_save.cpp`) the SHA-256 of the records written with `state::Ctx::digest` (only the fields declared digested; `nums` and whole-number lists by their places not nought; the signals' parts but circuits, a trial's copies by their digests). `lab_report.cpp`'s hand-written digest gone; `tools/check_lab_state.py` keeps the members' check alone.
- (Stage 180) Commands as entries (GAME_SPEC §13): `lab_commands.cpp`'s `COMMANDS` (each command's name once, its handler, its marks: `TRASH_OK`, `WAITS`), `run` by lookup, `Lab::Impl::cmd_*` (56 handlers for 70 names; the chain's branches as they were); `lab::command_names()` (lab_tests holds the command format's variants to it). `reasons.hpp`: a refusal as a reason (`Reason`: id, values, words; `refuse`, `say`, `say_of`, `last_reason`), `Lab::refusal()`; `tools/check_lab_reasons.py` (ctest `lab_reasons`).
- (Stage 177) The lab's state declared once (GAME_SPEC §13 Save and load, §18 D6): `declared.hpp`'s `declared_state` (every record's fields: key, members, digest class, stage; `chem_tool state`). `src/state.hpp`: a record of a struct (`state::Record`, `Field`: a member bound with its codec, default, kinds and digest class; `num`, `whole`, `truth`, `text`, `ref`, `named`, `word`, `time`, `maybe`, `nums`, `plain`, `list`, `object`, `some`, `tuple`, `custom`, `derived`; `schema()` the record as a Stage 143 format); `bits`/`from_bits` moved there. `src/state_tables.cpp`: every record (an item, a part, a wire, a rig, a control's setting, the bench's moments, a cell, an edge, the save's head and world, a trial, a supply, a tubing, the bench over `Lab::Impl`), what the digest does not read (`unread_by_digest`), `save_format()` (chem-save/2), `migrate_save` (from /1). `lab_save.cpp`: the order a save is built in (records read, a staging for what is made after the world, `to_tables`: lists by species laid in the lab's tables by id). `tables.hpp`'s `table_ids` (the species' and reactions' ids as a save names them, their hash). `Lab::Impl` named publicly, incomplete.
- (Stage 178) `lab.hpp`: `Lab::set_guide_limits`' `pinned`; `LAB_GUIDE_PINNED` beside `LAB_GUIDE_SCALE`.
- (Stage 175) `lab.hpp`: `Lab::set_guide_limits`' `rate` and `measured`; `lab_step.cpp`: the refill rule (Stage 125) only where a reaction took `GUIDE_QUANTA` or more; `LAB_GUIDE_RATE`, `LAB_GUIDE_MEASURED` beside `LAB_GUIDE_SCALE`.
- (Stage 173) `converge.hpp`: `converge_apart` (two sets of readings: the farthest in its resolutions, and which; an absent mass nought, an absent pH not read). `ui_notebook.cpp`: `Ui::Impl::composed` asks no supply its search keywords while the search asks no word.
- (Stage 117) `lab.hpp`: `Lab::run`, the clock on by a span in steps the lab chooses (the guide's, cut at a timer's zero, a logger's moment, a PWM edge; 1/60 s while a hand pours), `guide` (state: saved, digested, 1/60 s again after a command), `set_guide_limits`; a wait in guided steps; `ui.cpp`'s frame runs its span so. `converge_play`'s length 0: guided.
- (Stage 132) `play.hpp`: the pupil's gestures in the game layer (`tap`, `drag`, `perform`: a tutorial step done as a person does it; the tests' pupil and `chem_tool pace` share them); `lab.hpp`'s `guide_reason` (what the guide's last step measured) and `closure_halvings`; `set_guide_limits`' hidden joules; `lab_step.cpp`: the step after a closure's miss an eighth as long, Stage 125's shortening only where a reaction took something.
- (Stage 132) `lab_impl.hpp`'s `shaped_with`: a vessel's shape less what stands in it, kept by the glass of each (`lab_vessels.cpp`'s `shape_with`; the walls, the facings and the stems asked it three times a step).
- (Stage 149) `lab.hpp`'s `set_cost_clock`, `costs` and `clear_costs` (the core's parts by name, then `check`, the invariants on a checked step's trace, and `lab`, the lab's own passes around the core's step: `lab_step.cpp`'s `step_once`) and `set_settle_observer` (the core's, passed through). Not state: a copy and a save hold none.

- (Stage 120) `native/game/src/`: the lab's own code in translation units by area, `lab_impl.hpp` (internal: the
  helpers in `inline namespace lab_impl`, `struct Lab::Impl` with every member's declaration; a member of more than
  five lines defined out of the class, `auto Lab::Impl::name(...) -> Ret`, in its area's unit):
  `lab.cpp`: Lab: opening a bench, the small API (advance, stamps, steps and ticks), the view; build_name, levels;
  `lab_commands.cpp`: Lab::Impl::run (every command a bench takes), Lab::command;
  `lab_controls.cpp`: caps, controllers, trials, signals, links;
  `lab_items.cpp`: supplies, taking, finding, readings, notes, loggers, goals;
  `lab_pouring.cpp`: amounts, pours, stirring, swirls, landings, surfaces, flames, thermometers;
  `lab_report.cpp`: Lab::debug, report, last_taken, digest;
  `lab_save.cpp`: Lab::Impl::save, Lab::save, Lab::load (Stage 177: from the records of `state_tables.cpp`);
  `lab_step.cpp`: detection, notices, step_once, pressure, shattering, balloons, probes, balances;
  `lab_trash.cpp`: the trash: binning, freezing, retiring, its JSON;
  `lab_vessels.cpp`: outlets, shapes, baths, heights, walls, facings, contacts, exchanges, drains, columns;
  `lab_views.cpp`: spectro, holders, item_view, bubbles, pistons, layers, item, move.
- (Stage 121) the screen's own code the same way: `ui_impl.hpp` (internal: the helpers in `inline namespace ui_impl`,
  `struct Ui::Impl` with every member's declaration; a member of more than five lines defined in its area's unit):
  `ui.cpp`: Ui: opening, the pointer, keys, the frame, the draw list and every query of the screen;
  `ui_aids.cpp`: search, notes, the calculator, the reference, the planner, the notebook's paint;
  `ui_compose.cpp`: compose (the room as bodies);
  `ui_controls.cpp`: the cabinet, rectangles, buttons, choosing, circuits' panel, pouring's stop;
  `ui_editor.cpp`: parts, storage, goals, the editor;
  `ui_geometry.cpp`: squares, sizes, viewers, probes, flames, cameras, plungers, frames;
  `ui_input.cpp`: signals' drags, typing, the ring, slides, drawing's primitives;
  `ui_menu.cpp`: the experiments' menu, guidance;
  `ui_notebook.cpp`: the view, the circuit's press, notices, the notebook, pictures;
  `ui_paint.cpp`: painting: parts, circuits, signals, slots, items, the room's overlays, the tutorial, the guide;
  `ui_press.cpp`: drop, press;
  `ui_readout.cpp`: the view's mapping, probes' readings, the readout, the editor's and the panel's paint;
  `ui_reports.cpp`: predictions, reports, records, the debug panel, a step, lessons;
  `ui_tubing.cpp`: the tubing gesture (Stage 97): laying a tube, its menu, its paint.
  Stage 108: a stopper with a bore (`bore_mm`, `bore_length_mm`: the mouth open, its gas exchange through the bore in series), a stoppered vessel moved with its stopper (`Lab::Impl::joined`), one vessel standing in another wherever its profile fits;
  each liquid's own in the walls' film (`walls::into_water`'s `liquid`), filtration's viscosity, the floor's bed and a pour's volume;
  the experiments `mixtures` and `dumas`.
  Stage 111: a porcelain crucible (`glassware.cpp`'s `crucible`) and its lid (a stopper's `lid_mm`), a pipeclay triangle (`ui_compose.cpp`);
  each vessel's mouth's buoyant exchange (`set_exchanges`, `walls::exchange_flow`: Epstein's), `gas_density`; a thermometer's `caught_up` condition;
  the experiments `magnesium_oxide` and `specific_heat`.
  Stage 124: the spirit burner (`lab_spirit.cpp`: its zone, wick's top and bottle, `Item::Spirit`; `set_spirits` each step: Spalding's feed, the match, its light, Sibulkin's heat to what stands over it;
  `light`, `snuff`; weighed as a vessel; `flame::wick_kg_s`, `flame::to_floor_w_k`; a lit one holds the step to 1/60 s, `hand_longest`), a burner's `lit` condition,
  what stands on an instrument picked before it (`item_at`); the experiment `combustion`.
  Stage 130: a drained filter crucible on its suction flask dried by the air its pump draws through it (`Lab::Impl::suction_air`, `cake_keeps_m3`,
  in `set_exchanges`); the experiments `alum` and `ammine`.
  Stage 138: their analyses, no new code: `alum`'s water by heating (the NBS 3-hydrate and burnt alum, two first-order dehydrations),
  `ammine`'s copper by absorbance against tetrammine standards; the tests' `Pupil::mol`.
- (Stage 109) the optics: a clear surface's first reflection, its share, place and way kept by both tracers (`Traced.m_*`, `GroupLanding.m_*`), the room read along it (`mirror_room`), kept at a beam's nodes (`KEPT_VECS` 30) and shown by `body_does`.
- (Stage 143) `schema.hpp`: the formats, declared once (GAME_SPEC §13.8): `lab::schema::Key` and `Object` (a key's types, required, unit, range, words, what it holds; an object's variants by a key, its free names), one table per format in `schema_tables.cpp` (`chem-bench/2` (and `/1`), `chem-tutorial/1`, `chem-experiments/1`, `chem-play/1`, `chem-session/1`, `command`), `check` (an unknown key, a wrong type, a value out of range or not of its words, a missing key, named where, with the nearest key), `json_schema` (JSON Schema 2020-12 from the same tables); `Lab::open`, `Lab::command`, the tutorial's, the play's and the catalogue's readers check before they read (`Lab::build` unchecked: a save's supplies).

- (Stage 148) `tables.hpp`: a lab's tables (GAME_SPEC §13, A lab's tables): `Tables` (a species table and a reaction list, not owned), `builtin_tables`, `table_of` (the table a view names, or the built-in one, counted: `table_fallbacks`), `builtin_table` (uncounted: the long-wave media), the built-in texts by a reaction's id (`written_terms`, `reaction_note`); `Lab::open`/`load` and `Ui::open` on tables given, `Lab::tables()`, `LabView::table`, `ItemView::table`, `bubbles::Floor::table`, `OpticsRoom::table`. `src/tables.cpp` alone names the core's built-in tables (ctest `game_tables`, `tools/check_game_tables.py`).
- (Stage 147) `record.hpp`: what a session's record holds of what was measured (GAME_SPEC §13, A record's readings): `record_readings` (`converge_readings` and each warning's and danger's time), `record_line`, `record_compare` (two records reading by reading, in resolutions: `RecordDifference`, its `worst`, its `beyond`, every reading that moved), `record_table`.
- (Stage 145) `export.hpp`: exports (GAME_SPEC §13.9), pure text: the notebook (`notebook_json`, `notebook_csv`, `notebook_wide_csv`), a plot (`Plot`, `plot_svg`), the report (`ReportRow`, `report_json`, `report_csv`, `report_markdown`), a spectrum (`spectrum_csv`); RFC 4180 CSV (`csv_field`, `number`: the shortest round-trip text); `notebook.hpp`'s `stated` (what the instrument reading a quantity states: its error, resolution and GUM type B uncertainty, held to every reading on the shipped benches); `NOTEBOOK_MOST` in `lab.hpp`; `Ui::exports`, `Ui::take_exports` and the notebook panel's `export` (`notebook:export`).
- (Stage 186) `journal.hpp`: the lab journal (GAME_SPEC §13.9, `chem-journal/1`; D5): `Journal` (told by `Lab::command`, `run`, `advance`, `set_step_ticks`, `set_guide_limits` through `Lab::set_journal`, not state; whole runs at one longest merged; a command's digest every one or every `set_digest_every` ticks and every refusal; `opened`, `checkpoint`, `mark`; `take`, thread-safe) and `Replay` (`open`, `step`, `step_to`, `seek`, `verify`; `difference`, `differs_at`, `last_agreed`, `checkpoint_before`); `Ui::record`, `take_journal`, `mark_journal` (every lab placed at `Ui::Impl::Held::place`, with why; a checkpoint every five minutes of the screen's clock; a command's digest a quarter second at most); the formats `chem-journal/1` and `chem-journal-record`.
- (Stage 196) `ui.hpp`: the screen's work and the game resumed (GAME_SPEC §13.9, `chem-screen/1`, `chem-resume/1`; D7): `Ui::screen_work`, `set_screen_work`, `resume_point`, `resume`, `Ui::open` of a resume point (`src/ui_resume.cpp`); `tutorial.hpp`: `Tutorial::state` and `restore` (where a tutorial stands, set again on a lab's view).
- (Stage 205) `report_doc.hpp`: the lab report's document (GAME_SPEC §13.9; A1): `lab::doc` (`Document`, its blocks `Heading`, `Paragraph`, `List`, `Table`, `Figure`; runs `text`, `emph`, `name`, `value`; `rounded`, `quantity_text`) and its writers, each pure: `markdown`, `html`, `latex`. `procedure.hpp`: `ProcedureEntry` (a command as it ran, what each vessel it named held before and after), `procedure_reads`, `procedure_held`, `procedure_add` (like commands kept as one), `procedure_json` and back, `procedure_lines` (merged steps, as a report writes them), `procedure_worded`, `clock_text`; `Journal::commanding` (told by `Lab::command` before it runs), `procedure`, `clear_procedure`. `Ui::lab_report`, `procedure` (`src/ui_lab_report.cpp`; kept with the screen's work, `chem-screen/1`'s `procedure`). `zip.hpp`: `zip::stored`, `read` (stored entries, each CRC-32 checked), `crc32`. `submission.hpp`: `verify_submission` (D10); on `Ui`: the notebook's export panel (`export_formats`, `set_export_formats`, `export_format_names`; `take_exports` its "save to…"'s set) and "submit" (`take_submit_asked`, `submission_files`, `submission(journal)`: the bundle, `chem-submission/1`; `src/ui_submission.cpp`); `Journal::mark(lab, "submit")` (the press's mark, which a replay leaves to the press).
- (Stage 206) `report_doc.hpp`: `doc::docx` (Office Open XML, transitional, `src/report_docx.cpp`: the package's parts in Stage 205's zip; each figure a `c:scatterChart` from the plot, its data cached and in an embedded workbook), `doc::xlsx_of` (a plot's points as a workbook), `doc::written(d, format)` and `REPORT_FORMATS` (docx, html, md, tex: the one list the export panel, the submission and the C API take), `fit_equation`; the export panel's `docx` box.
- (Stage 211) `analytics.hpp`: what the instructor sees (GAME_SPEC §13.9; D11): `lab::analytics::analyse` (a submission verified and read in the same replay: `Student`, its `Item`s, `Step`s, `Event`s), `class_csv`, `items_csv`, `class_html`, `clock`; `src/analytics.cpp`. On `Ui`: `report_judged` (each item judged without checking: a checked one as its check judged it), `report_checks_made`, `lab_view` (the screen's own view, made each frame); `ScreenReplay::inputs`; `verify_submission`'s `each` and `at_end`, and `SubmissionChecked`'s `build` and `files`; `test_analytics.cpp`.
- (Stage 200) `screen_replay.hpp`, `ui_replay.cpp`: the journal's screen layer and the visual replay (GAME_SPEC §13.9; D9): the screen's `in` (pointer, key, zoom, pan, view reset) and `f` records (frames run-length, cut ones with their ticks; `Journal::input`, `framed`, `screen`), quiet checkpoints with the frame's debt (`Ui::frame_debt`, `set_frame_debt`); `ScreenReplay` (`open` with a `Prepare`, `step`, `to_frame`, `seek` by its own copies, `seek_by_saves` (D2), `verify`; the viewer: `watch`, `pointer`, the bar); on `Ui`: `replay_frame`, `set_replaying` (unthreaded, no budget, its own clock), `take_checkpoint_copy`, `resume(Lab, screen)`; the closing question (`ask_keep_journal`, `take_keep_answer`), the menu's replays (`set_journals`, `take_replay_asked`), the bar and the hand (`set_replay_bar`, `replay_control_at`).
- (Stage 187) `governor.hpp`: the frame's ray budget held to what a frame costs (GAME_SPEC §12.3; T-GPU-4): `Governor` (`frame(frame_ms, cpu_ms)`: the next frame's budget, lowered after two GPU-bound misses, a cut judged by the four frames after it, raised after frames kept; `lowered`), `check_governor` (O34). Stage 216: the misses counted over the last ten frames (`WINDOW`), a cut judged by its frames that still miss; `check_governor`'s periodic load; `Rules::in_a_row`. `play.hpp`: a step's `"rest"` (its frames once the view is at rest).
## `native/capi/`

- `chem_api.h`: the game behind a plain C ABI (size-prefixed structs, borrowed views, statuses).
  Stage 145: `cg_lab_notebook` (json, csv, wide), `cg_ui_exports` and `cg_ui_take_exports` (`cg_exports`: named files, borrowed).
  Stage 147: `cg_lab_readings` (a record's readings of the lab now, JSON).
  Stage 186: `cg_ui_record`, `cg_ui_take_journal`, `cg_ui_mark_journal` (the lab journal, JSON lines, borrowed).
  Stage 199: `cg_verify` (a catalogue's experiments verified by playing them, JSON, borrowed; on a host's thread).
  Stage 198: `cg_lab_bench` (the lab as a bench, borrowed; refused after a step or for a loaded lab).
  Stage 196: `cg_ui_resume_point` (`chem-resume/1`, borrowed), `cg_ui_resume` (placed, or refused and left as it was); `cg_ui_open` and `cg_ui_take_export` of a resume point.
  Stage 206: `cg_ui_export_format_names` (every format, chosen or not), `cg_ui_lab_report_file(ui, format, &bytes, &size)` (any of the lab report's formats, Word's too).
  Stage 205: `cg_ui_export_formats`, `cg_ui_set_export_formats` (comma-separated extensions), `cg_ui_lab_report(ui, "html" | "md" | "tex")`, `cg_ui_take_submit_asked`, `cg_ui_submission(ui, journal, size, &bytes, &size)` (the bundle, borrowed).
  Stage 200: `cg_ui_ask_keep_journal`, `cg_ui_take_keep_answer`, `cg_ui_set_journals` (`[[name, label]]`), `cg_ui_take_replay_asked`; `cg_replay_*` (open on a journal and a catalogue, its files kept for seeks; `cg_replay_ui` the replaying screen borrowed, one `cg_ui` throughout: a `cg_ui` may hold a screen it does not own; watch, pointer, seek, set_playing, state_of, add_pictures, set_title, close).
  Stage 187: `cg_ui_set_governor(ui, target_ms, ceiling)` (off as opened), `cg_ui_frame_cost(ui, frame_ms, cpu_ms)` (the next frame's rays), `cg_ui_governor_lowered`.
  Stage 201: `CG_OPTICS_KEPT_VECS` 59 (a kept beam's walls).
  Stage 164: `cg_ui_set_threaded(ui, on, most_ms)` (the lab's steps on a thread of their own: a frame returns and the screen is painted while they run; any other call waits for them first; past the budget they go on to `most_ms` while no call waits) and `cg_ui_waits` (how many calls waited).

## `native/hosts/headless/`

- `chem_tool`: the game without an engine: `version`, `tables` (the built-in species and reactions), `run SESSION [--record|--check FILE]` (a session script through the C API, every invariant checked, the measured results and the lab's warnings printed), `bench SESSION` (the same unchecked, timed), `capture PICTURES BENCH...` (Stage 61: the supplies' pictures built ahead;
  Stage 93: `--keys BENCH...`, `--only SUPPLY OUT BENCH`), `study <name>` (a stage's physics alone against its closed form, on the core directly: `cooling`, `decomposition`, `balloon`, `distillation`, `dissolution`, `crystals`, `solution_heat`, `neutralisation`, `precipitation`, `seed` (Stage 66), `conductivity` (Stage 65), `precipitates` (Stage 76), `flow` (Stage 89: a conduit's law against what it is held to, and two syringes on a tube);
  `tubes` (Stage 95: a turn's law against White's and Keulegan and Beij's measurements, a siphon against its law, a column of water and one of mercury closed at their tops);
  `bent` (Stage 96: tubes by the truth's tracer alone, pictures to `$BENT_OUT` or `build/screenshots`, and a tube seen across against Bouguer's law);
  `spectrum`, the band-count measurement;
  `tilt` and `vortex`, what lies in a vessel against its closed forms;
  `speed`, the screen's frame on the CPU at 1x, 60x and 600x and under a budget, scene by scene).
  Stage 177: `state`, the lab's state as declared (JSON: every record's fields, their members, digest class and stage); `state SAVE...` (each save loaded, saved again and loaded again: the same lab); `schema chem-save/2`.
  Stage 132: `pace EXPERIMENT [-v] [--to N]` (an experiment through its tutorial, sampled: a copy of the lab run ten seconds at the 10x step's cap, timed by the thread's CPU; its worst capacity as JSON), `tools/pace_survey.py` (every experiment side by side, the table); `converge` reads a length as a fraction.
  Stage 132: `pace`'s JSON with `most_steps` and `all_steps` (the run's own); `tools/check_pace.py` (a ctest `pace_<id>` each, from `data/pace.json`: the steps no more than a tenth over the record, the CPU's no less than half; `--record` from a survey; `pace_self_test`).
  Stage 154: a `pace` sample checks the first step of each frame (the 10x cap) against every invariant, as the screen does.
  Stage 157: `pace` samples each point at the 100x step's cap too (`sample`'s speed; the JSON's `x100`); `data/pace.json`'s `x100` held alike by `tools/check_pace.py`.
  Stage 163: `tools/check_pace.py`'s `judged()` (a run short in its CPU alone run once more) and `recorded()` (`--record SURVEY...`: the slowest CPU of several surveys, their steps alike or nothing recorded).
  Stage 164: `tools/pace_survey.py` also counts the experiments under 100x with the steps on a thread of their own (0.75 of a frame's CPU in place of 0.36). `study speed`: a last row a scene with the steps on their thread, frames on a 120 Hz beat (`CHEM_SPEED_AT`: the budgeted rows' speed; `CHEM_SPEED_THREAD_MS`: the thread's most), and under each budgeted row the clock's speed over the run and the screen's thread's time on its lab.
  Stage 173: `pace EXPERIMENT --converge SCALES` (`converged`: at each point ten seconds near short steps, at half of them for the model's spread, and at the 100x cap with the guide's limits times each scale, `k`, `h` or `s` for one kind, `@S` another cap; each scale's steps, what held them and how far the instruments then read, the JSON's `converge`); `tools/converge_survey.py` (every experiment side by side, the table; `--show FILE ID`); ctest `pace_converge`. `CHEM_PACE_SERIES` (a reading after every step).
  Stage 178: `pace --converge`'s `p` scales (a foretold cell's warming a step; `p0`: nothing foretold, as until then).
  Stage 175: `pace --converge`'s `r` scales (a rate's driver's share; `r0`: no rate measured), no pH or conductivity compared of a vessel with under a millilitre of liquid; `CHEM_PACE_AT` (a reading at each point of the play), `CHEM_PACE_FREE` (a free play).
  Stage 149: `pace`'s JSON with `cost` and `cost_all` (the worst sample's and every sample's CPU by the step's parts, as shares; `-v` prints each sample's; `tools/pace_survey.py`'s column, the two largest); `pace EXPERIMENT --corpus FILE [--no-samples]` (the play's own settlings, a JSON line each with all that makes the cell again alone: by the cell's standing and the species it held, the first, the 10th, 100th and 1000th and the one of the most rounds; `session:NAME` a session's commands, `scene:NAME` a scene made for the corpus, `native/tests/data/corpus/NAME.json`); `tools/corpus.py` (every experiment, both sessions and the made scene `pressed` played so into `build/corpus/`, then the sample checked in, `native/tests/data/corpus/settled.jsonl`: every key once, then the experiments in turn up to its size; `chem_tests`' `test_corpus.cpp` makes each line's cell again alone and holds its settling to the line, to the quantum).
  Stage 143: `schema [FORMAT | --write DIR | --check FORMAT FILE...]` (the formats' JSON Schemas, `make schema` into `data/schema/`; a file checked against its format); `run` checks its session first.
  Stage 145: `run SESSION --export DIR` (the notebook at the end, its three formats).
  Stage 199: `verify [ID...] [--catalogue FILE] [--modes strict,person,free | --static] [--wait S] [--json]`; ctest `chem_tool_verify`.
  Stage 203: `verify --unknowns` (the sweep alone, or with `--modes`), each run's point and each warning printed.
  Stage 204: `verify --record DIR | --check DIR` (the golden records); ctest `verify_golden.ID` (a long-tier entry per experiment); `make verify-check`, `make verify-record`; `bench/verify/*.jsonl merge=keep`.
  Stage 198: `run SESSION --bench FILE` (the lab as a bench before time passed); ctest `chem_tool_bench_out`.
  Stage 186: `record BENCH PLAY OUT [--catalogue FILE] [--frames N]` (a play through the screen, recorded as a journal) and `replay JOURNAL [--to N] [--check] [--save OUT]` (every record held; 0, 1 at the first difference named, 2 not a journal of this build's tables); ctest `chem_tool_replay`.
  Stage 200: `replay JOURNAL --screen [--catalogue FILE]` (a screen's journal through a screen, every lab record held (D9), then sought to each checkpoint); ctest `chem_tool_replay` runs it.
  Stage 205: `submit BENCH PLAY OUT [--catalogue FILE] [--frames N]` (a play through the screen, then the notebook's "submit": the bundle) and `submission BUNDLE [--catalogue FILE]` (verified by replay, D10; 0, or 1 with what differs); ctest `chem_tool_submission` (and `unzip -t`).
  Stage 211: `class FOLDER [--catalogue FILE] [--out DIR]` (every `.zip` in FOLDER verified and read by replay: `class.html`, `class.csv`, `items.csv`; 0, or 1 where any did not verify; D11); ctest `chem_tool_class`.
  Stage 147: `run` and `bench SESSION --record FILE` write FILE's `.readings.jsonl` beside it; `--check FILE` ends 0 digest for digest, 3 where every reading is within its resolution of the record's, 1 beyond (the readings that moved printed).

## `native/hosts/godot/`

- The Godot host: `ChemLab`, a `Node2D` that reads the bench, forwards the mouse, calls a frame and paints: the draw list's first part, the optical pass (a compute shader over the screen and two over the rectangles `cg_optics` names, the corners' and the beams', `optics_compute.cpp`: the per-pixel source with its state in four float images and each pixel's kept beam on the GPU, fed `cg_ui_optics`, shown by a child `TextureRect`), the list's second part (`cg_ui_*`);
  the wheel, a pinch, two fingers and the middle button for the room's view, and pictures a play asks for (`LAB_SHOTS`;
  Stage 42).
  Stage 96: the passes over the rectangles in runs of one pipeline (every rectangle's corners, then every rectangle's pixels; a pixel in two rectangles the first's by where it is, the rectangles in a buffer of the passes): a barrier or a change of pipeline between two dispatches costs 1.2 ms on the machine measured.
  No game logic.
  Stage 145: `keep_exports`, the notebook's export set written byte for byte into `user://exports/<date>_<time>.<ms>/` (`exports_folder()`).
  Stage 186: `journals_folder` (the main scene's `user://journals`; none: not recorded), `keep_journal` (a frame's journal appended byte for byte to `<date>_<time>.jsonl`, flushed at a lab placed or a checkpoint; its mark when the node goes), `journal_path()`.
  Stage 206: the settings keep the formats turned off (`export_formats_off`), so a format added later is on.
  Stage 205: `settings_path` (the main scene's `user://settings.json`: the export panel's formats and the folder last saved to, `read_settings` in `_ready`, `keep_settings` at a save); `dialogs` (the platform's dialogs where it has them, `DisplayServer::file_dialog_show`: a folder for the exports, a file for a submission; off or headless: `user://exports/<time>/`, `user://submissions/`); `keep_submission` (the journal flushed, its whole file to `cg_ui_submission`, the bundle written; `submission_path()`); a submitted run's journal kept at its close unasked.
  Stage 196: `resume_path` (the main scene's `user://resume.json`; none: no resume): the resume point kept every five minutes and as the node goes, opened in `_ready` after the bench, the tutorial and the catalogue; one that does not open set aside as `.bad`.
  Stage 200: the journal written as `<date>_<time>.jsonl.part` (a name no journal has), kept only with the player's approval: `_notification` holds the window's close (`set_auto_accept_quit(false)` while in the tree) and `close_asked` asks it (`cg_ui_ask_keep_journal`; a run with no command discarded unasked), its answer polled in `_process` (renamed `.jsonl` or deleted, then quit); a `.part` left by an earlier run asked about at launch; the kept ones listed (`list_journals`); one asked from the menu opened as a `cg_replay` (`open_replay`): `ui_` its screen while it plays (`main_ui_` the lab's, not framed), `_input` and `pointer` its bar's, `_process` and `frame` its `cg_replay_watch`, closed at "back".
  Stage 187: the governor on at a refresh of 120 Hz (`LAB_GOVERNOR=0`: off), each frame's time and CPU's part given it in `_process`, the next frame's rays traced under what it gives (`OpticsCompute::set_ray_points`, its ceiling `LAB_RAY_POINTS`'s or the rays' budget); `LAB_PLAY_SERIES=1` prints each mark's budget.
  Stage 201: the beams' lean passes (`BEAMS_LEAN`, `BEAMS_GROUPS_LEAN`: the source with `OPTICS_LEAN_PASS`) before the full ones; a pixel a lean step left in the lists (`left_`, binding 25: two lists, their indirect dispatch's arguments), the full pass over them alone (`Params::listed`; `LAB_LEAN=0`: the full pass over the rectangles). The heads (`WRAPPER_HEAD`, `TRACE_HEAD`) come before a pass's defines: nothing in them tests one.
  Stage 164: the lab's steps on their own thread wherever there is a second core (`LAB_THREADED=0`: as before), their most three quarters of the display's frame (`thread_most`) past the 3 ms budget; a frame asks progress, pictures and exports before `cg_ui_frame`, and after it only the scene and the draw list; a frame asked by hand (`frame`) runs its steps before it returns.
  Stage 197: the optical pass's eight passes compiled off the main thread (`OpticsCompute::compile`, two at a time,
  `LAB_COMPILE_THREADS`; the screen's first): `ready()` once the screen's are (a frame runs), `complete()` once all are;
  a frame whose rectangles' passes are still compiling leaves them to the screen's pass (`plain`); the screen's card
  (`cg_ui_set_preparing`, `Ui::set_preparing`); a close while they compile minimized until they have (`quit_game`);
  `optics_preparing()`; `LAB_COMPILE_WAIT` (the tools that time or picture the pass).

## `engines/godot/`

- The Godot project.
  `make native` builds the extension into `engines/godot/bin` and copies `data/` into `engines/godot/data` and the pixel shader source into `engines/godot/shaders`.

## `data/`

- Source-of-truth data: `elements.json`, `species.json`, `reactions.json` (embedded at build), `instruments.json` (Stage 50, embedded in the lab), `benches/` (equipment and what it holds), `sessions/` (scripts), `tutorials/` (the demo and the experiments as steps with checks), `experiments.json` (the catalogue the screen lists;
  an entry a bench and its tutorial, or a scene of the optics alone: the prism).
  
  Stage 108: `liquids.json`, each liquid's own (water's moved there from `solutions.json`) and the NRTL pairs (`tools/liquids_data.py` writes it, `tools/nrtl_fit.py` fits the pairs and the vapours).
  Stage 99: mercury and dodecane in `liquids.json`, each liquid's `compressibility`, `tension` and `dissolves`, the pairs that split by their solubilities (`tools/nrtl_fit.py`: `VAPOURS`, `SPLITS`, `hull_over`); the bench and tutorial `oil_and_water`.
  Stage 100: `liquids.json`'s `contact_glass_deg` (a liquid's angle of contact with glass); `glassware.json`'s `glass_tubing.sizes` (`bore_least_mm` 0.5, `offered_mm`); `benches/capillary.json` and `tutorials/capillary.json` (the experiment `capillary`).
  Stage 100: `glassware.json`'s kind `thermometer` (its bulb's size, its stem's `thermometer` block).
  Stage 101: `benches/mountain.json` and `tutorials/mountain.json` (the experiment `mountain`: a room at 70 kPa).
  Stage 101: `glassware.json`'s `bell_jar` (its `chamber`: stopcock and pump); `benches/bell_jar.json` and `tutorials/bell_jar.json` (the experiment `bell_jar`).
  Stage 102: `benches/torricelli.json`, `benches/manometer.json` and their tutorials (made by `tools/columns_benches.py`).
  Stage 134: every bench 56 x 30 (or its rows times 28/15), its items, tutorials and plays moved once by `tools/taller_bench.py` (`engines/godot`'s screenshot and smoke scripts likewise); ctest `bench_shape` (`tools/check_bench_shape.py`, and its self-test).
  Stage 143: `schema/`, each format's JSON Schema as `chem_tool schema` prints it (`make schema`; lab_tests holds the files to the tables).
  Stage 177: `schema/chem-save-2.json`, the save's, made from the state's records.
  

`bench/sessions/` — the sessions' golden records (a digest after every command).

`.github/` — the gates on GitHub's runners (docs/WORKFLOW.md, "CI").
- (Stage 191) `workflows/gate.yml` (reusable: a tree, a level, shards; the build, its kit, the shards, the Godot suite,
  the verdict that merges the gate state), `workflows/ci-bringup.yml` (the `ci-bringup` branch and by hand),
  `workflows/determinism.yml` (Linux x64 on libc++: the sessions against their records), `actions/setup-mac` (Xcode,
  ccache, ninja, a tree's compiler cache, `CHEM_CI_IMAGE`); `tools/ci.py`, `tools/ci/gate_env.sh` (a tree's and a
  level's settings for the plan and its shards), `tools/ci/costs_seed.json`; `tools/gate_cache.py`'s `select`,
  `execute`, `shard_plan`, `run_plan`, `merge_state`.
- (Stage 192) `workflows/stage.yml` (a branch's push: the commit gate, after a debounce), `workflows/preland.yml`
  (`land/<branch>`: the full gate on a pre-land's merge), `workflows/main.yml` (a merge to main: the full gate from the
  land's gate state, `tools/ci.py landed`; the sanitizers' short tier), `workflows/verify-main.yml` (the sanitizers'
  full run once main is quiet; weekly uncached), `workflows/dispatch.yml` (by hand; was `ci-bringup.yml`); gate.yml's
  `state-run`, `cache` and the Godot suite's marker (`godot-key`); `tools/land.py`'s `ci_push` and `note_shadow`
  (`LAND_CI=shadow`), `tools/ci.py compare` (`make ci-compare`).
- (Stage 209) gate.yml's verdict and main.yml's sanitizers' job not for a run cancelled; `tools/ci.py`'s
  `preland_run` (a commit's pre-land run, which `landed` waits for and `compare` reads).
- (Stage 210) `workflows/remote.yml` (a session's remote run: `run/**`, its request in `.remote/request.json`; a build
  an OS, shards on kits, `collect` into the artifact `remote`), `workflows/impact.yml` (the map of what each entry
  reaches, nightly on main, in shards), `actions/setup-linux` (clang with libc++, ninja, main's Linux compiler cache);
  `tools/remote.py` (the snapshot, the push, the wait and fetch; the runner's plan, build, shard, collect),
  `tools/ci/mac_only.txt` (the entries whose digests are the Mac's), `tools/slots.py` (this machine's slots: every
  build and test run's admission, the refusal past `LOCAL_MOST_S`, the report), `tools/gate_cache.py`'s `--local`,
  `tools/impact.py`'s `--shard` and `fetch`, `tools/verify_main.py`'s CI verdicts (the local loop only with
  `VERIFY_LOCAL=1`).
- (Stage 212) `workflows/smoke.yml` (the game on Windows and Linux, never a gate: the engine-free build and
  `tools/ci/smoke.txt`'s entries and the demo on Windows; the Godot extension and suite on Windows and Linux),
  `actions/setup-linux`'s `libcxx`; `game/src/os_windows.hpp`/`.cpp` (Windows's threads and their CPU time behind plain
  functions, `<windows.h>` in one file), `lab::thread_cpu_ns` (`lab/work.hpp`).
