#pragma once

#include "chem/emulsion.hpp"
#include "chem/equilibrium.hpp"
#include "chem/sediment.hpp"
#include "chem/thermo.hpp"
#include "chem/error.hpp"
#include "chem/world.hpp"

#include <cmath>
#include <array>
#include <functional>
#include <optional>
#include <span>
#include <string>
#include <utility>
#include <map>
#include <memory>
#include <vector>

// The simulation: a world advanced one fixed step at a time by its processes
// (GAME_SPEC §4.5): reactions inside the cells (§7, §9), heat conduction along the
// edges (§5), liquids down the drains (§6), then every cell taken to its fast
// equilibria (§8), every open rigid cell made exactly full and the cells
// sealed together at one pressure (§6), and what overflows spilled.
// Every change goes through the world's two primitives. The
// processes are applied in a fixed order, each from the state the last one
// left; each application conserves exactly and runs down its own driving force.
namespace chem {

namespace rates {
struct Law; // (Stage 574) a rate law: src/rates.hpp
} // namespace rates

// (STEP_SECONDS, STEP_TICKS: world.hpp, Stage 115)

// The last step's flows (GAME_SPEC §13.6): what the step's primitives moved,
// summed by process. Kept whether the step was traced or not; not state.
// (Process and PROCESSES, its rows: world.hpp, Stage 266)
// a column grows by this many layers at a time (Stage 47; a design value)
inline constexpr int COLUMN_BLOCK = 4;
// (Stage 117, GAME_SPEC §3) what a step may change, the guide's limits (calibrated: every converge scenario within an
// instrument's resolution of its run at short steps, docs/TDD_117_GUIDED_STEPS.md)
inline constexpr double GUIDE_KELVIN = 0.5;
// (Stage 497) GUIDE_KELVIN is a cell's up to here, K: water's boiling point, the hottest cell the converge scenarios that
// calibrated it hold; in a hotter one it grows as T^2 (what makes the same change of 1 / T)
inline constexpr double GUIDE_KELVIN_AT = 373.15;
inline constexpr double GUIDE_HIDDEN_KELVIN = 0.03;
inline constexpr double GUIDE_HIDDEN_SHARE = 0.01;
inline constexpr double GUIDE_HIDDEN_JOULES = 0.1; // (Stage 132: calibrated by chem_tool converge, docs/TDD_132_SPEED.md)
inline constexpr double GUIDE_SHARE = 0.02;
// (Stage 161) and of what is condensed in a cell that took it from an outlet and that no rate read in the step
// (Simulation::guide_after): a half of itself. Not none: a rate that begins as the amount grows (a salt past its
// solubility) begins within a step of it
inline constexpr double GUIDE_APART = 0.5;
// (Stage 175) the share of itself a rated reaction's driver may change by over a step: what its step holds as the
// step began (its rate but for its own species, which the step integrates: Simulation::rate_driver)
inline constexpr double GUIDE_RATE = 0.02;
inline constexpr double GUIDE_MEASURED = 0.1;
// (Stage 178) the most of the difference driving its heat a cell held at a phase change may be warmed by in the
// heat solve's step (its links' conductance times the step over its capacity): past it the solve would carry the
// cell to its source, which only its transforms keep it from
inline constexpr double GUIDE_PINNED = 0.025;
// (Stage 195) the share a gas may change by a step (`share` until then): what reads a gas reads it exactly over the
// step (a mouth's exchange by its fraction, the closure by the whole gas, a rated reaction by its driver); kept at
// `share` in a vessel a pump draws on and in any within it, and for a vapour whose own liquid lies in its cell or in
// a vessel within it (its evaporation's heat goes with it)
inline constexpr double GUIDE_GAS = 0.06;
// (Stage 256) the share a gas's dissolved form may change by a step (the species a fast equilibrium of two dissolves a
// gas as: CO2(aq), NH3(aq)): what a mouth's exchange brings in, the solution takes up at the step's start's
// difference, and a long step lags it (the iodine clock's water in the room's carbon dioxide, ten minutes in guided
// steps, 1.75 of its conductivity's resolution at `share`; calibrated, docs/TDD_256_ROOM_HUMIDITY.md)
inline constexpr double GUIDE_DISSOLVED_GAS = 0.01;
// (Stage 256) the part of a cell's matter under which a liquid is held by the cell's measure, not its own: a trace no
// reading resolves (the room's water as dew on a cold wall or on ice, growing and freezing by turns) changes by `share`
// of this part a step. 0: of itself, as until then. Not a solid: its first grains are what its salt grows on, (Stage
// 773) where a solution is there for a surface law to grow it from (a cell no such law could run in holds it as a trace)
inline constexpr double GUIDE_TRACE = 0.01;
// (Stage 342) the same for a gas: the part of a cell's gas under which a gas is held by that part, not by itself. A
// trace no reading resolves (two parts per million of ethanol in a dish's air, brought in by its mouth from the room's
// as the dish cools, gone out by it, a third of itself each step) changes by its share of this part a step; the room's
// carbon dioxide (four hundred) and what a reaction makes keep their own
inline constexpr double GUIDE_GAS_TRACE = 1.0e-4;
// (Stage 1205) the same for a solid with a surface law while it shrinks where there is a liquid to dissolve in: the last of
// a crystal, which no balance reads. Growing, or with no liquid (a metal burning away), it keeps its own share
inline constexpr double GUIDE_SOLID_TRACE = 1.0e-4;
// (Stage 620) the part of what its cell held of a rate's own species (its driver's) as a step began that the step's extent
// took for the rate to have spent it, 1 - e^-2 (two of its e-folds): its driver as the step ends is then what was brought
// in the step, and the guide reads it no more (Simulation::guide_after). A spirit lamp's vapour, burnt as its wick boils
// it, all but e^-9 a step of 1/60 s
inline constexpr double GUIDE_SPENT = 0.8646647167633873;
// whether a step that began with `began_with` quanta of a rate's own species and took `took` of it spent it (GUIDE_SPENT)
bool guide_spent(int64_t began_with, double took);
// (Stage 178) the most of a step's conducted heat a cell's transforms are taken to hide of the next step's
inline constexpr double MOST_HIDDEN_SHARE = 0.999;
inline constexpr double GUIDE_FLOOR = 1.0e-6;
inline constexpr int64_t GUIDE_QUANTA = 1000;
struct StepFlows {
	// per edge and process (edge * PROCESSES + process): from the edge's a to its b
	std::vector<int64_t> energy; // quanta
	std::vector<double> grams;
	// per cell: the extent applied of each reaction (the rated ones, then the equilibria), in quanta, forward positive.
	// (Stage 525) Only those that went are kept: a cell has a few of a table's reactions in a step
	std::vector<SparseCounts> extent;
	int64_t extent_of(size_t cell, size_t reaction) const { return cell < extent.size() && reaction < extent[cell].size() ? extent[cell][reaction] : 0; }
	// and as a save holds them: one number a reaction, cell after cell (an amount of them that is no whole number of
	// cells: false)
	std::vector<int64_t> extents() const;
	bool take_extents(const std::vector<int64_t> &all);
	size_t reactions = 0; // rated + equilibria
	// (Stage 233) the length of the step that made them, s (0: not known, a save from before): a rate read from them is
	// over this, not over the step set since (the lab sets its speed's length back after each step)
	double seconds = 0.0;
};

// A surface reaction's two steps in a cell (GAME_SPEC §7), each in moles of
// its extent per m^2 of its solid per second, in the direction of the
// affinity `a` (J/mol) at `temperature`: at the surface, k(T) m_driver^q |f|;
// by transport, (Sh D / d)(C - C_eq) / nu, with Sh = 2 * mixing (infinity:
// nothing limits transport); and the two in series. 0 for another law.
struct SurfaceSteps {
	double surface = 0.0;
	double transport = 0.0;
	double both = 0.0;
	bool transported = false; // a species is carried, and transport has a finite rate
	// (Stage 509) transport to a grain of any size d is still / d + stirred (Sh 2 and Sano's, linear in d): the two parts
	double still = 0.0, stirred = 0.0;
	// the two steps in series on a grain d across
	double on(double d) const {
		if (!transported) {
			return both;
		}
		const double carried = d > 0.0 ? still / d + stirred : HUGE_VAL;
		return !(surface > 0.0) || !(carried > 0.0) ? 0.0 : carried == HUGE_VAL ? surface : surface * carried / (surface + carried);
	}
};
// A pour's stream (GAME_SPEC §6, Stage 51; docs/DATA_SOURCES.md). A round turbulent jet of volume flux `flux` (m^3/s)
// leaving at `speed` (m/s) entrains this much of what it passes, m^3/s a metre of its path: its flux grows as
// 0.32 Q0 x / d0 (Ricou and Spalding 1961), d0 the diameter of a jet of that flux and speed.
double jet_entrains(double flux, double speed);
// How far a jet of momentum flux `momentum` (m^4/s^2) driven into a denser liquid plunges, m, against its buoyancy
// flux `buoyancy` (g' times its volume flux, m^4/s^3): 2.46 M^(3/4) B^(-1/2) (Turner 1966's forced fountain)
double fountain_reach(double momentum, double buoyancy);
// (Stage 1192, GAME_SPEC §6 Mixed by work) The power a layer heated from below spends entraining the layer over it across
// their density step, W: its plumes' interface buoyancy flux A times its floor's B = g alpha F / (rho c_p) (Deardorff,
// Willis and Stockton 1980: w_e / w* = A / Ri*, Ri* = g' h / w*^2, w*^3 = B h, so g' w_e = A B), mixed through its height
// h: A / 2 g alpha Q h / c_p, `heat_w` the heat into its floor (W), `alpha` its liquid's expansion (1/K), `height` (m),
// `specific_heat` (J/kg K), `field` the gravity there (m/s^2). Independent of the step and of the area
double penetrative_power(double heat_w, double alpha, double height, double specific_heat, double field);
// (Stage 1666, GAME_SPEC §6 Mixed by work) The liquid a bubble of volume `gas_m3` carries with it across a plane it rises
// through, m^3: Darwin's drift (1953, Proc. Camb. Phil. Soc. 49, 342-354), a body's drift volume in potential flow its
// added mass over the liquid's density, half its volume for a sphere. A theorem, not a measurement: a real bubble of a few
// millimetres drags a wake too
double bubble_drift(double gas_m3);
// (Stage 1666) What bubbles' work `work_j` stirring a layer they rise through takes across a density step bounding it, J
// of the column's potential energy: the step's own law, a layer driven by a buoyancy flux at its floor (Deardorff, Willis
// and Stockton's, as penetrative_power: the gas's buoyancy flux B = g Q_G / A does rho B h A of work a second over its
// height h, and A / 2 of that goes to the step)
double bubbles_entrain(double work_j);
// (Stage 112, GAME_SPEC §6, Side by side) a vessel split into a left and a right column at `share` of its round
// cross-section (the left's, at every height): the partition's offset from the axis over the radius (-1 to 1, the
// left of it the share), and its length across a cross-section of `area`, m
double split_offset(double share);
double split_chord(double area, double share);

// (Stage 1364, GAME_SPEC §7 Surface law) Gases a solid gives off, or that make it, carried between a grain d across (m) and the
// still gas round it (Sh 2), each by its own diffusion: at a rate J of the reaction, mol/(m^2 s), a gas stands at the surface at
// c + nu J d / (2 D), and J is where all of them there are at the equilibrium. `drive` is A / RT with the gases at `from`
// (their `c`, or a trace where there is none), mol/m^3. |J|, its way the drive's
struct SpreadingGas {
	int32_t nu = 0;
	double diffusion = 0.0, c = 0.0, from = 0.0;
};
double spreading_rate(std::span<const SpreadingGas> gases, double d, double drive);
// (Stage 57) `dissipation`: the power stirring dissipates in the cell's liquid, W/kg: transport to a grain is Sano,
// Yamaguchi and Adachi's (1974), Sh = 2 + 0.4 (eps d^4 / nu^3)^(1/4) Sc^(1/3), 2 at rest
// (Stage 71) A surface reaction that carries no dissolved species (a pure liquid freezing, a solid melting) is
// limited instead by the heat its change gives out or takes in, carried between its surface and the liquid:
// Nu k / d (T - T_eq) / |dH| per m^2, T - T_eq = A T / dH, Nu as Sano's with Pr for Sc (2 at rest).
// (Stage 111) a gas driver's activity is its partial pressure over the standard's, at the cell's `pressure`, Pa; its
// transport the gas's diffusion to the grains (Stage 101: none given, the room's of its `meta`, else one atmosphere)
// (Stage 563) `fast`, the cell's fast equilibria: a substance that dissolves whole is carried through the film as what they
// bind it in too (iodine as triiodide); none given, as itself alone
SurfaceSteps surface_steps(const SpeciesTable &table, const CellState &cell, const Reaction &reaction, double temperature, double a, double dissipation, const CellMeta *meta = nullptr,
		double pressure = 0.0, std::span<const Reaction> fast = {});
// (Stage 87, GAME_SPEC §7) A solution law's rate, mol per kg of the cell's solvent per second, without its affinity
// factor: k(T) prod_j m_j^order_j times their activity factor (`rate_activity`, Brønsted and Bjerrum's), the molalities as
// `molality` reads them; 0 with no liquid.
double solution_rate(const SpeciesTable &table, const CellState &cell, const Kinetics &kinetics, double temperature, bool salt_effect = true);
// Its extent over a step of `seconds`, in quanta, in the direction `forward`: `factor` the affinity factor's size and
// `nu` the size of `in`'s coefficient. Forward, exact in `in`'s molality with the other species held (order 1:
// m e^(-nu k' t); order n: (m^(1-n) + (n-1) nu k' t)^(1/(1-n)), nought where that comes to nothing); backward, the
// rate as it is at the step's start.
double solution_extent(const SpeciesTable &table, const CellState &cell, const Kinetics &kinetics, int32_t nu, double rt, double factor, bool forward, double seconds,
		bool salt_effect = true);
// (Stage 108, GAME_SPEC §7) A gas law's rate, mol/s (at its affinity factor 1), in the cell's gas at `pressure` (Pa); and
// its extent over a step in quanta, as solution_extent's: exact in `in`, the others held
double gas_rate(const SpeciesTable &table, const CellState &cell, const Kinetics &kinetics, double temperature, double pressure);
// (Stage 911) What a first order's solid catalyst makes of its constant: one where it has none to wait for, or its full
// share or more, nought with none of it there
double catalysis(const SpeciesTable &table, const CellState &state, const Reaction &reaction);
// (Stage 1037, GAME_SPEC §7) the share of a first-order law's own solid in the moles of its reaction's solids
double own_share(const SpeciesTable &table, const CellState &state, const Reaction &reaction);
double gas_extent(const SpeciesTable &table, const CellState &cell, const Kinetics &kinetics, int32_t nu, double temperature, double pressure, double factor, bool forward, double seconds);
// Primary nucleation per kg of solvent per second over `nucleation` (GAME_SPEC §9): (S - 1)^order, or (Stage 71) where
// (Stage 95) the column's measure of alike (src/strata.cpp), for a tube's slugs: two liquids near enough in
// temperature and in what is dissolved in them to be one (as two layers merge), and far enough apart to stay two
// (as a layer is split)
bool slugs_alike(const SpeciesTable &table, const CellState &a, double kelvin_a, const CellState &b, double kelvin_b);
bool slugs_unlike(const SpeciesTable &table, const CellState &a, double kelvin_a, const CellState &b, double kelvin_b);
// (Stage 697, GAME_SPEC §6 Blending) The time a stirred column takes to blend to Grenville's homogeneity (FlowLaw::
// blend_homogeneity), s: n theta Po^(1/3) (D/T)^2 = K (FlowLaw::blend) with the power P = Po rho n^3 D^5, so theta = K T^2
// (rho / (P D))^(1/3), T the column's width, D the stirrer's length (none: T), rho its liquid's density. Infinite where
// nothing stirs it.
double blend_seconds(double watts, double stirrer_m, double width_m, double density);
// and the share of the way to one that two layers go in `seconds` (the rest falling as a logarithmic law: Fort and Jirout's
// eq. 6), 1 - (1 - homogeneity)^(seconds / theta)
double blend_share(double seconds, double theta);
// (Stage 1380, GAME_SPEC §6 A front between two layers) a bubble column's liquid axial dispersion, m^2/s: Kato and
// Nishiwaki's (FlowLaw::dispersion), E_L = u_G D_T (1 + b Fr^p) / (a Fr), Fr = u_G / sqrt(g D_T), u_G the gas's superficial
// velocity (m/s) and D_T the column's diameter (m). None where no gas rises
double axial_dispersion(double gas_m_s, double column_m);
// (Stage 127) whether two layers' liquids meet at a boundary (GAME_SPEC §6, Layers of liquids that do not mix: taken
// together they would stand as more than one liquid), as the column holds them apart
bool liquids_apart(const SpeciesTable &table, const CellState &a, const CellState &b);

// the kinetics give a barrier, e^(-B / ln^2 S); `ln_s` = A / RT, 0 where it is not supersaturated
double primary_nucleation(const Kinetics &kinetics, double ln_s);

// (Stage 64) The world a builder states, each cell at its fast equilibria at its stated temperature: built, settled
// (`Simulation::equilibrate`), its settled amounts set again in the builder at the same temperatures, until settling
// moves no amount and no cell's temperature by more than 1e-6 K (at most 16 rounds; the last built). A bench's sulfuric acid, set
// as its ions, cooled 2.6 K at its first step as its bisulfate formed (Stage 63). The builder's other settings stand.
std::optional<World> build_settled(World::Builder builder, std::span<const Reaction> reactions, std::string *why = nullptr);

// (Stage 79) a piston's move in a step: its volume's change, m^3 outward, and the hand's force, N outward
struct PistonMove {
	double dv = 0.0, force = 0.0;
};

// (Stage 79, 89) A plunger's whole move in a step of `dt` with its space at `pressure` as the step ends, from the
// volume it began at: at the speed its forces give, between its stops; and the hand's force with it.
PistonMove piston_move(const Piston &p, double volume, double pressure, double dt, double room = P_ATMOSPHERE); // (Stage 101: `room`, what pushes on its back)

namespace closure {
struct Closing; // (src/closure.cpp: a group of joined vessels as it is being closed)
}

// (Stage 149) one settling of a cell, as project() met it and left it: for a corpus, never for the step
struct Settled {
	CellId cell;
	const CellState *before = nullptr, *after = nullptr; // amounts, energy, particles
	const CellMeta *meta = nullptr; // as it stood (its standing: open, sealed, pressed)
	int rounds = 0; // project()'s rounds
	bool joint = false; // the joint solve took part
};

// (Stage 149, GAME_SPEC §3, Speed across the board) The parts of a step whose cost is told (`Simulation::costs`): its
// processes in the order they run, its settling in two (the closure; the cells' equilibria with their filling and
// the vessels' sizing after), the guide's measuring before and after, and the step's start and its close (the
// trace). Not the ledger's `Process`: nothing of the state names these.
enum class Cost : uint8_t { Begin, Guide, Size, Pistons, React, Circuit, Heat, Work, Pump, Drain, Exchange, Stratify, Tubes, Ports, Closure, Equilibria, Overflow, Close };
inline constexpr size_t COSTS = 18;
const char *cost_name(Cost part);

// (Stage 1306) a memo: what is made again from the world wherever it is missing, never state. A copy of one starts empty, so
// no copy of a simulation (a lab's, kept to roll a refused command back) reads what its original holds: addresses into the
// original's columns, or functions bound to it, freed when it goes. A move keeps it (what it points into moves with it).
template <class T>
struct Memo : T {
	Memo() = default;
	Memo(const Memo &) : T() {}
	Memo(Memo &&) noexcept = default;
	Memo &operator=(const Memo &other) {
		if (this != &other) {
			static_cast<T &>(*this) = T();
		}
		return *this;
	}
	Memo &operator=(Memo &&) noexcept = default;
};

class Simulation {
public:
	// `reactions` are the ones that run on their own, in every cell, in this
	// order: those with a rate law, and those of the equilibrium law (the
	// others are ignored). They must be reactions of the world's species table.
	explicit Simulation(World world, std::vector<Reaction> reactions = {});
	// (Stage 362, GAME_SPEC §13.19 "Model knobs") the world read by another table of its species (World::set_species)
	// and these reactions of it, between steps: what the constructor makes of its reactions made again. False, nothing
	// changed: a table of another count of species
	bool retable(const SpeciesTable &table, std::vector<Reaction> reactions);

	World &world() { return world_; }
	const World &world() const { return world_; }

	// Advances one step and returns its trace. With checking on, a violated
	// invariant is a CHEM_ASSERT (abort in Debug, report and continue otherwise).
	StepTrace step();
	// The same into a trace kept from step to step, its buffers reused (Stage 68)
	void step(StepTrace &trace);
	// Advances one step without building its trace or checking it: the same
	// state, bit for bit, at a fraction of the cost.
	void advance();

	// (Stage 64) Every cell to its fast equilibria now, as a step settles, and nothing else: no time passes. What
	// `build_settled` reads a world's settled amounts by.
	void equilibrate();
	// (Stage 149) One cell to its fast equilibria now and nothing else, for tools and tests (the corpus's: a settling
	// made again alone, native/tests/test_corpus.cpp): the step's own settling of a cell, by itself. No time passes,
	// nothing is filled, sized or closed; the world is left mid-step, as `equilibrate` leaves it. true when it moved.
	// (Stage 428) Its head is the one it stands at (a corpus line's), not its column's weighed again.
	bool settle_cell(CellId cell);
	// (Stage 444, GAME_SPEC §6 "What is dissolved in a field"; Stage 1041, "Cells and profiles") A layer's profile: species
	// s's concentration `height` m over the layer's floor, over the layer's mean (the profile's mean is the layer's; what a
	// reading by height reads). A field-ordered layer is one cell; each species it holds dissolved stands as a few-parameter
	// shape (chem/sediment.hpp), from its column's field, its thickness, its amounts and the age since its column was mixed
	// (CellMeta::mixed_ticks) or its field last moved (CellMeta::field_since):
	// - dilute (under DILUTE of its liquid's mass): Mason and Weaver's series from uniform, N by its own L1 bound, or before
	//   EARLY the half-lines; with what the field before left (CellMeta::held_field) relaxing on this field's modes, or a
	//   steep rest let go as the floor's image;
	// - concentrated, where its rest departs from uniform past the bound: its Galerkin modes (`Profiles`, state), at rest the
	//   equilibrium ODE on the layer's table of sigma;
	// - its solvent (the liquid it holds most of) the rest of the volume: 1 - what the others' profiles fill.
	// 1 for a cell in no column, a species it does not hold, or with M9 or M1 off.
	double profile(CellId layer, SpeciesId s, double height);
	// (Stage 1041) `profile` of each of `species` at each of `heights` (out[i][j]: species i, height j), the same numbers:
	// the solvent's from the others' read once at each height
	void profiles(CellId layer, const std::vector<int32_t> &species, const std::vector<double> &heights, std::vector<std::vector<double>> &out);
	// (Stage 1041) the largest N a shape has kept since the simulation was made: the series' modes, a Galerkin's
	int most_modes() const { return most_modes_; }
	// (Stage 1041, GAME_SPEC §6 "Cells and profiles") a layer's PARTS quadrature points, from its floor up: each one's height
	// over the floor (m), its share of the layer's volume, and each species' amount there (quanta: the parts' sum the
	// layer's exactly, by largest remainders) and concentration (mol/m^3). They hold no state: the read Chem's reactions take
	// (Stage 1045). Empty for a cell in no column.
	struct LayerPart {
		double height = 0.0, share = 0.0;
		std::vector<int64_t> quanta;
		std::vector<double> mol_m3;
	};
	std::vector<LayerPart> parts(CellId layer);
	// (Stage 1041) a solid's band in a layer its field orders (Meselson, Stahl and Vinograd): where the liquid's density by
	// height (its profile's) is the solid's own; its width by its particles' volume, a Gaussian's; on its floor or at its
	// surface where it is never met. At the floor (centre 0) where the layer is not ordered or holds none of it.
	sediment::Band band(CellId layer, SpeciesId solid);
	// (Stage 1041) the liquid's density `height` m over the layer's floor, kg/m^3 (its species each at its profile)
	double density_at(CellId layer, double height);
	// (Stage 1041) density_at its floor, memoised per tick with its band's
	double floor_density(CellId layer);
	// (Stage 444) the layer's thickness in its column, m (0 for a cell in none): what `profile`'s heights run over
	double layer_thickness(CellId layer);
	// (Stage 444) A column's sedimentation potential, V: its liquid's potential at its foot over its top's, the field each
	// gap between its layers holds so that its ions carry no current (summed down it; nought with one layer). A salt's
	// lighter ion held to its heavier: what electrodes at the two ends would read of the liquid (Tolman's). Its ions'
	// volumes are the table's conventional ones (H+ nought): the value is the convention's, the moves are not
	double sedimentation_potential(CellId top);
	// (Stage 149) An observer of every settling that moved its cell, in a step, in `equilibrate` and in `settle_cell`:
	// the cell as it was met and as it was left, read while the call lasts. Not state: no save, digest or trace
	// holds it, and with none set the settling does nothing more (the state before is copied only while one is set).
	void set_settle_observer(std::function<void(const Settled &)> observer) { settle_observer_ = std::move(observer); }
	// (Stage 149, GAME_SPEC §3) A step's cost by its parts: with a clock set (a host's: seconds, or whatever it
	// counts; null, as built: nothing is measured), what each part of every step since took, summed until
	// `clear_costs`. Not state.
	void set_cost_clock(double (*clock)()) { cost_clock_ = clock; }
	const std::array<double, COSTS> &costs() const { return costs_; }
	void clear_costs() { costs_.fill(0.0); }
	// (Stage 112, GAME_SPEC §6, Side by side) a vessel's liquid split into a left and a right column, `share` of the
	// cross-section the left's, each layer's matter and energy divided so, between steps (whoever makes the asymmetry
	// splits: Stage 110's electrodes; refused for a sealed vessel); and joined again into one over the next step, each
	// of the right's layers into the left's at its height, the right closed off as the step ends. Whether a top's
	// vessel is split.
	Refusal split_vessel(CellId top, double share, bool held = false);
	// (Stage 1041, GAME_SPEC §18 CC1) a column's count of layer cells (those under its top that hold anything), and a change
	// of it from `before` that a host made between the steps (a pour laid on as a layer of its own), recorded for CC1
	int32_t layer_count(CellId top);
	void layers_changed(CellId top, int32_t before, LayeredBy why);
	// (Stage 110, GAME_SPEC §9 "Cells and circuits") the world's circuits, between steps (World::set_circuit); and the
	// last step's, as they were solved (each terminal's potential, each interface's and each segment's current)
	Refusal set_circuit(Circuit circuit) { return world_.set_circuit(std::move(circuit)); }
	const std::vector<Conducted> &conducted() const { return conducted_; }
	Refusal hold_sides(CellId top, bool held); // (held: one again only when asked, else once its sides are alike)
	// a porous divider set between its sides (they are held apart while it stands), or lifted (thickness 0: held no more)
	Refusal set_divider(CellId top, const CellMeta::Divider &divider);
	Refusal join_vessel(CellId top);
	bool is_split(CellId top);
	// (Stage 900, GAME_SPEC §6 "A membrane between two vessels") a vessel's mouth a membrane set in another's liquid, its
	// height over the other's floor and its area (World::set_mouth's refusals; refused mid-step, and for a split vessel),
	// every cell of the one's column joined to every cell of the other's; and untied. Between steps
	Refusal tie_mouth(CellId inner_top, CellId outer_top, double height, double area, const CellMeta::Divider &membrane);
	Refusal untie_mouth(CellId inner_top);

	// Checking runs every invariant on every step. On by default where
	// CHEM_ASSERT aborts (Debug and sanitizer builds), off otherwise.
	void set_checking(bool on) { checking_ = on; }
	// (Stage 158, GAME_SPEC §8: a cell settled by its solve) With solving on, an open cell's fast equilibria are taken
	// at once: the cell's equilibrium solved (chem/equilibrium.hpp), its answer made whole and taken where the cell
	// does not stand at it already (World::settle); where the solve gives no answer, and for a sealed cell or a
	// pressed layer, the step's own settling as before. On as a simulation is made (Stage 160); off, the step's own
	// settling alone (the corpus's, and a look at what the solve moves).
	void set_solving(bool on) { solving_ = on; }
	bool solving() const { return solving_; }
	// how many settlings the solve took since the simulation was made, and how many it left to the step's own
	// (Stage 161, GAME_SPEC §8: a cell's speciation) Each species' amount in a cell in real numbers, quanta: the solve's
	// answer of the cell as it stands, where the solve is the cell's (an open cell, solving on, an answer found); else
	// its whole amounts. A pure function of the state and the cell's standing. What reads a species of a few quanta
	// (a film's pH, its conductivity: six hydrogen ions are a sixth off by one) reads this.
	std::vector<double> speciation(const CellState &state, const CellMeta &meta) const;
	uint64_t solved() const { return solved_; }
	uint64_t unsolved() const { return unsolved_; }
	// (Stage 1600) the joint solves tried of project()'s rounds (solve_together), and how many of those settled
	uint64_t joint_tried() const { return joint_tried_; }
	uint64_t joint_settled() const { return joint_settled_; } // (those that settled and moved something: not a call that left nothing to do)
	// (Stage 1600) a test's look at the matrix: probe_joint(true) keeps, of each joint solve, its first iteration's slopes
	// (row i, column j of n * n) beside central differences of the same reactions' affinities (one reaction's extent
	// moved by about a thousandth of its scarcest species, the others' held, Richardson's of two steps), and each row's reaction as
	// its species
	struct JointProbe {
		std::vector<std::string> reaction;
		std::vector<double> slope, central;
		std::vector<char> defined; // (1 where the difference could be taken: the affinities defined at every step, none below a quantum)
		std::vector<double> bound; // (each column's relative error of its difference, the step's own: 0.8 (h / scarcest species)^4)
	};
	void probe_joint(bool on) { probe_joint_ = on; }
	const std::vector<JointProbe> &joint_probes() const { return joint_probes_; }
	// (Stage 555) the rounds the solves of settled_reach took: how far a rated reaction goes through the fast equilibria
	uint64_t reach_rounds() const { return reach_rounds_; }
	// (Stage 561) how often two sealed cells were brought to one pressure, and the pressures measured for it
	uint64_t equalized() const { return equalized_; }
	uint64_t gaps_measured() const { return gaps_measured_; }
	bool checking() const { return checking_; }

	// The step, in seconds of simulated time (GAME_SPEC §3): the convergence tests' any length; (Stage 115) the game's
	// a whole number of ticks, the clock's (`World::ticks`) exact
	void set_step_seconds(double seconds) {
		step_seconds_ = seconds;
		const double t = seconds * TICKS_PER_SECOND;
		step_ticks_ = t >= 1.0 && t < 9.0e18 ? static_cast<int64_t>(t + 0.5) : 1;
	}
	void set_step_ticks(int64_t ticks) {
		step_ticks_ = ticks > 0 ? ticks : 1;
		step_seconds_ = ticks_seconds(step_ticks_);
	}
	double step_seconds() const { return step_seconds_; }
	int64_t step_ticks() const { return step_ticks_; }

	// The processes' carried remainders, in quanta: part of the state (a save
	// holds them). Heat: one per edge. Reactions: one per cell and reaction.
	const std::vector<double> &heat_remainders() const { return heat_remainder_; }
	const std::vector<double> &reaction_remainders() const { return reaction_remainder_; }
	const std::vector<double> &nucleation_remainders() const { return nucleation_remainder_; }
	// puts back the remainders of a saved simulation, as the three above gave them
	void restore_remainders(std::vector<double> heat, std::vector<double> reaction, std::vector<double> nucleation, std::vector<double> work = {});
	// what the work along each edge still owes, under a quantum (Stage 32): state, as the others are
	const std::vector<double> &work_remainders() const { return work_remainder_; }
	// (Stage 116, GAME_SPEC §3) what is under a quantum of each other flow, by its key (its process, its edge and its
	// species: `carry_key`), carried to the next step: a flow of a few quanta a step (a gas at a mouth, a solute across
	// a layer) moves at its rate however short the step. Dropped in a step that does not carry the flow. State: a save
	// holds it, the digest takes it.
	const std::map<uint64_t, double> &carried() const { return carried_; }
	void restore_carried(std::map<uint64_t, double> carried) { carried_ = std::move(carried); }
	// (Stage 202, GAME_SPEC §7, §18 D2) what each cell's gas bubbles stir its liquid by on the next step, W/kg (Stage
	// 92: the gas its rated reactions made this step, rising through it): state, as the remainders are. A save holds
	// it, and a loaded lab's first step stirs its surfaces as the lab it was saved from would have.
	const std::vector<double> &bubbling() const { return bubbling_; }
	void restore_bubbling(std::vector<double> bubbling) { bubbling_ = std::move(bubbling); }
	// (Stage 441, GAME_SPEC §4.5) the sealed vessels sized as they stand, by their tops' cells: state, as the remainders
	// are. Sizing a vessel again from what its sizing left may move its top by a bit, so a lab skips one sized already;
	// a save holds which, and a loaded lab skips where the lab it was saved from would have
	std::vector<int32_t> sized_tops() const;
	void restore_sized(const std::vector<int32_t> &tops);
	static uint64_t carry_key(Process process, int32_t edge, int32_t species) {
		return (static_cast<uint64_t>(process) << 56) | (static_cast<uint64_t>(static_cast<uint32_t>(edge) & 0xffffffu) << 24) | (static_cast<uint64_t>(species) & 0xffffffu);
	}
	// (Stage 544) whether a key's low part is a species (a save's are laid by their ids): all but a circuit's, whose
	// interface's half-reaction or segment it is
	static constexpr bool carries_species(uint64_t key) { return (key >> 56) != static_cast<uint64_t>(Process::Circuit); }
	// (Stage 1041, GAME_SPEC §6 "Cells and profiles") the Galerkin modes a field-ordered layer keeps of each concentrated
	// species on its way to its rest, by the layer's cell and the species: the field they formed in (a0, its gradient), the
	// basis (sigma_b, the layer's height) and the amplitudes (none: at rest in that field, the equilibrium ODE's). State: a
	// save holds them (Stage 546's 512-part fronts are gone: a save's are read and dropped).
	struct Modes {
		double field = 0.0, gradient = 0.0;
		sediment::Galerkin shape;
		bool operator==(const Modes &o) const { return field == o.field && gradient == o.gradient && shape.sb == o.shape.sb && shape.h == o.shape.h && shape.a == o.shape.a; }
	};
	using Profiles = std::map<std::pair<int32_t, int32_t>, Modes>;
	const Profiles &profiles() const { return profiles_; }
	void restore_profiles(Profiles profiles) { profiles_ = std::move(profiles); }
	// a flow's whole quanta, toward nought, what is under one carried (reset where it turns or stops)
	int64_t carry_over(uint64_t key, double quanta);

private:
	void drop_carried();

public:
	// (Stage 117, GAME_SPEC §3, The step's length) The guide: while guiding, each step measures what it changed against
	// what a step may change, each cell's temperature GUIDE_KELVIN (where its matter changed too: heat alone is the
	// network's, solved over the step) and each species' amount GUIDE_SHARE of the larger of
	// it before and after (an amount under GUIDE_FLOOR of the cell's matter, or under GUIDE_QUANTA, held to that
	// instead; a column's layers, each side's if split, as one: what moves among them is the column's own solve); and
	// what the heat conducted into a cell and the work done on it would have made of its temperature
	// against what it became, GUIDE_HIDDEN_KELVIN (a cell at a phase change keeps its temperature while the heat solve,
	// blind to it, misjudges what flows in over a long step). `changed()`: the largest such share of the last step (1 at a limit; 0 where nothing changed), and in
	// which cell and species (-1: its temperature). Not state: the lab keeps the next step's length.
	struct Change {
		double share = 0.0;
		int32_t cell = -1, species = -1;
	};
	struct GuideLimits {
		double kelvin = GUIDE_KELVIN, hidden = GUIDE_HIDDEN_KELVIN, share = GUIDE_SHARE, hidden_share = GUIDE_HIDDEN_SHARE;
		// (Stage 132) the hidden heat a cell may misplace in a step, J, whatever its size: a cell that holds almost nothing
		// (a syringe's gas, a crucible's last film of water) misjudged by tenths of a kelvin moves no more heat than a
		// flask of water misjudged by hundredths. 0: none (as built until calibrated)
		double hidden_joules = GUIDE_HIDDEN_JOULES;
		double apart = GUIDE_APART; // (Stage 161) the share of an amount no rate read
		// (Stage 175) a rated reaction's driver, start to end of the step; 0: no rate is measured, and every amount in
		// a cell where one ran keeps `share` (as until then)
		double rate = GUIDE_RATE;
		// (Stage 175) the share of what is condensed in a cell whose rates are measured: no rate reads it, but the cell's
		// heat, its volumes and its mouth do
		double measured = GUIDE_MEASURED;
		// (Stage 178) the heat solve takes each cell with the share of its conducted heat its transforms hid in the
		// last step (Simulation::hides): the guide then counts the hidden heat that share did not foretell, and holds
		// a cell so held to `pinned` of its driving difference a step. 0: no share is taken, as until then
		double pinned = GUIDE_PINNED;
		// (Stage 195) the share a gas may change by a step, by the measure Stage 166 gives it (of itself, its fraction, or
		// the whole gas): GUIDE_GAS, but `share` in a vessel a pump draws on and in any within it, and for a vapour over
		// its own liquid
		double gas = GUIDE_GAS;
		// (Stage 166) a gas by who reads it (Simulation::guide_after): in a vessel open to its parent, its fraction of
		// the gas; in one no mouth reads, its share of the whole gas. false: of itself everywhere, as until then
		bool gas_of_whole = true;
		// (Stage 256) the share of a gas's dissolved form a step: GUIDE_DISSOLVED_GAS (`share` where it is larger)
		double dissolved_gas = GUIDE_DISSOLVED_GAS;
		// (Stage 256) a liquid's trace: held as GUIDE_TRACE of its cell's matter, where it is less
		double trace = GUIDE_TRACE;
	};
	void set_guiding(bool on) { guiding_ = on; }
	// (the limits: GUIDE_* as built; `chem_tool converge`'s calibration and invariant M4's self-test set others)
	void set_guide_limits(const GuideLimits &limits) { guide_limits_ = limits; }
	const GuideLimits &guide_limits() const { return guide_limits_; }
	bool guiding() const { return guiding_; }
	const Change &changed() const { return changed_; }
	// (Stage 316) what landed in `top` from a pour's stream in the last step, kg (at meta(top).landing). Not state: read
	// between steps
	double landed_kg(CellId top) const {
		return top.index >= 0 && static_cast<size_t>(top.index) < landed_kg_.size() ? landed_kg_[static_cast<size_t>(top.index)] : 0.0;
	}
	// (Stage 716) and its volume, m^3 (as it landed: its species' molar volumes at their temperature)
	double landed_m3(CellId top) const {
		return top.index >= 0 && static_cast<size_t>(top.index) < landed_m3_.size() ? landed_m3_[static_cast<size_t>(top.index)] : 0.0;
	}
	// the rated reactions the last step held short of what their rates asked (by what the cell held, or where their
	// affinity ended): the cell, the reaction (its place among `rated()`), what it asked and what it took. Not state.
	struct Short {
		int32_t cell = -1, reaction = -1;
		int64_t asked = 0, took = 0;
		bool used_up = false; // by what the cell held (a reactant used up), not where its affinity ended
		// (Stage 256) and what it used up a liquid's trace of its cell, under GuideLimits::trace of its matter (the
		// room's dew on ice, frozen as it forms): the guide holds it by the cell's measure
		bool trace = false;
	};
	const std::vector<Short> &held() const { return held_; }

private:
	struct GuideCell {
		uint64_t revision = 0;
		double kelvin = 0.0, capacity = 0.0; // K, J/K
		bool reservoir = true;
		SparseCounts amount;
		std::vector<int32_t> present; // (Stage 168) the species of `amount` that are not nought, in order
	};
	void guide_before();
	void guide_after();
	bool guiding_ = false;
	GuideLimits guide_limits_;
	std::vector<GuideCell> guide_cells_;
	// (Stage 178, GAME_SPEC §5) The share of the heat conducted into each cell in the last step that its transforms
	// fast equilibria hid (a boil's, a condensing's: the same way as the heat, no more than came), 0 to MOST_HIDDEN_SHARE: found as a
	// step begins, from the last step's flows (a save holds them). The heat solve takes the cell's capacity as
	// C / (1 - share): a cell at a phase change keeps its temperature as heat comes.
	std::vector<double> hides_;
	void foretell_hidden();
	// (Stage 178, GAME_SPEC §7) A rated reaction that stood at its balance as the step began (ice in a bath at its
	// melting point) has nothing to do until the step's heat is in, and taken a step on, by the next react(), what
	// the bath holds of water stood a step's melting behind. Each reaction that took nothing in react() (and made no
	// nucleus) is asked once more after the heat, by its own law over the step: once a step, at whichever state.
	std::vector<uint64_t> asked_again_; // by cell (rated_words_ words each) and reaction, as bits
	// (and one cut at its affinity's end having taken something: asked again for what its rate asks beyond that, so
	// that a bath that melted the last step's heat as this step began takes this step's too, and from then on stands
	// at its balance as each step begins)
	std::map<uint64_t, int64_t> took_before_; // by cell and reaction: quanta of extent, in its direction's sign
	// (and how far each stood behind its balance before the heat: the extent to its affinity's end then, in its
	// direction's sign; nought for one that took its way there)
	std::map<uint64_t, int64_t> behind_before_;
	std::map<uint64_t, double> left_before_; // (Stage 567: what each that neared its balance left of its way there, quanta, signed)
	std::vector<double> bubbles_next_; // (Stage 92's, gathered over the two passes)
	std::vector<double> guide_heat_; // (each cell's conducted heat this step, J)
	std::vector<double> guide_conductance_; // (and its edges' conductance, W/K)
	// (Stage 161) the cells a circuit's step changed this step, and those a rated reaction had a rate in: a rate read
	// them (guide_after)
	std::vector<char> guide_conducted_, guide_rated_, guide_rated_gas_; // (Stage 166: _gas: a rated reaction with a gas in it had a rate there)
	std::vector<int32_t> guide_gases_; // the table's gases
	std::vector<char> guide_dissolved_gas_; // (Stage 256) each species: a gas's dissolved form
	// (Stage 830) and of those the ones no other reaction names (oxygen's): the gas each follows, -1 for every other species
	std::vector<int32_t> guide_follows_;
	std::vector<std::vector<std::vector<int32_t>>> guide_needs_; // (Stage 890) and what each side of each other reaction of it needs beside it
	// (Stage 195) per species: its bit as a vapour of a liquid (a fast equilibrium of the two alone), or -1; per bit, the
	// liquid; per cell, the vapours whose liquid lies in it or in a vessel within it (guide_after's)
	std::vector<int32_t> guide_vapour_bit_, guide_vapour_liquid_;
	std::vector<uint32_t> guide_liquid_mask_; // (Stage 525) by species: the first 32 vapours' bits whose liquid it is
	std::vector<uint32_t> guide_liquid_under_;
	std::vector<char> guide_mouthed_; // per cell: a mouth exchanges gas with it (guide_after)
	std::vector<double> guide_made_; // (guide_after's own: what a cell's reactions made or took of each gas in the step)
	bool guide_made_any_ = false;
	std::vector<char> guide_drained_; // (and whether a drain takes all its liquid each step)
	std::vector<int32_t> guide_group_; // (and the column whose layers it is among, -1 none)
	std::vector<int64_t> guide_sums_; // (each such column's layers' amounts, before and after)
	std::vector<Short> held_;
	// (Stage 175) What a rated reaction's step holds as the step began: its rate but for its own species' amount,
	// which each law integrates over the step (a solution's and a gas's k' with the other orders, the activities and
	// the affinity's factor; a surface's flux through its two steps in series), and its nuclei a second. `forward`:
	// the affinity's direction. false where the cell's affinity cannot be read.
	// (Stage 213: the cell as given, where the rates are read as the step began)
	// (Stage 256) A rated reaction whose balance lies inside its first quantum: a species it makes absent (its affinity
	// boundless), and one quantum already past its balance, because the fast equilibria take that species on as it
	// comes and hold it under a quantum (copper from a crystal into ammonia, as its ammine). Its step judged as the cell
	// would stand once they had taken it: the largest of `size`, down by eighths, after which they leave its affinity
	// in its direction and the cell's entropy at its energy risen; 0 where none does.
	int64_t settled_reach(CellId cell, const Reaction &reaction, bool forward, int64_t size, const CellState &state) const;
	void bear(CellId cell, SpeciesId species, int64_t born); // (Stage 509) nuclei of a solid that is there
	bool rate_driver(CellId cell, size_t reaction, bool &forward, double &driver, double &nuclei, const CellState *at = nullptr, const Thermal *thermal_at = nullptr,
			const CellMixtures *mixtures_at = nullptr);
	struct RateBegan {
		int32_t cell = -1, reaction = -1;
		bool forward = true;
		double driver = 0.0, nuclei = 0.0;
		double wanted = 0.0; // the extent its rate asked of the step, quanta, in its direction's sign
		bool closed = false; // read again as the step ended:
		double ended = 0.0, ended_nuclei = 0.0; // its driver then (against its direction: below nought), its nuclei
	};
	std::vector<RateBegan> guide_rates_; // each rated reaction that took what its rate asked in the step
	std::vector<char> guide_grains_; // (Stage 515) by species: a solid a surface law reads the grains of
	std::vector<std::vector<int32_t>> guide_grain_laws_; // (Stage 773) by species: the surface laws that read its grains
	std::vector<int32_t> guide_solvents_; // (Stage 773) the liquids a solution is made in (a surface law's, guide_after)
	// (Stage 515) the gases the last exchange brought in as they burned (burned_in): the cell, the gas, its note: what crossed
	// as a part of what fills the cell to the outside's fraction, or of a trace of its gas where that is less
	struct MouthBurned {
		int32_t cell = -1, species = -1;
		double filled = 0.0;
	};
	mutable std::vector<MouthBurned> guide_burned_;
	// (Stage 533) what each reaction of the first order in a gas asked of it in the step, quanta of its extent: its rate, where
	// the step took all there was
	struct BurnAsked {
		int32_t cell = -1, reaction = -1, driver = -1;
		double wanted = 0.0;
	};
	std::vector<BurnAsked> burn_asked_;
	std::vector<char> guide_short_; // a cell where one was held short of it (its reach, what the cell held)
	// (Stage 175) Each of them read again as the step ends, and the step made the trapezoid's: what the mean of its
	// driver's two readings would have asked beyond what its first did is carried to the reaction's remainder, the
	// next step's to take (a rate second-order in the step, by the reading the guide makes anyway)
	void close_rates();
	Change changed_;

public:
	// the reactions of the equilibrium law (what invariant P1 is checked for)
	// (Stage 591) what the last step's walls' faces took and gave, a row a knot (the lab follows where it lies by them)
	const std::vector<Deposited> &deposited() const { return deposited_; }
	// (Stage 591) what burnt off each wall's face in the last step (Stage 538's rows, traced or not)
	const std::vector<BurntOff> &burnt_off() const { return burnt_off_; }
	const std::vector<Reaction> &equilibria() const { return equilibria_; }
	const ReactionsBySpecies &equilibria_by() const { return fast_by_; } // (Stage 1287) their index by species, for a check of the step
	// the reactions with a rate law, in the order the tally counts them
	const std::vector<Reaction> &rated() const { return reactions_; }
	// (Stage 574) the law rated reaction r goes by (src/rates.hpp), as the step asks it
	const rates::Law *rated_law(size_t r) const { return laws_[r]; }
	// (Stage 89) how many times the closure did not bring a group's pressures within its tolerance (it then applies
	// nothing that round): none is expected; the tests ask. Not state.
	uint64_t closure_misses() const { return closure_misses_; }
	uint64_t closure_nested() const { return closure_nested_; } // (and how often Newton left it to the nested solve)
	uint64_t closure_halved() const { return closure_halved_; } // (Stage 95: and how often a span was taken in two halves)
	uint64_t closure_loaded() const { return closure_loaded_; } // (and how often the plungers' moves were taken on by degrees)
	// (Stage 188) those counts and the solve's (solved, unsolved) back to a new simulation's: a lab's copy counts from
	// nought, as a loaded lab does. Not state.
	void clear_counts() {
		closure_misses_ = closure_nested_ = closure_loaded_ = closure_halved_ = halved_at_step_ = 0;
		solved_ = unsolved_ = reach_rounds_ = equalized_ = gaps_measured_ = 0;
		joint_tried_ = joint_settled_ = 0;
		joint_probes_.clear();
	}

	// How far each reaction with a rate law ran in each cell since the tally was
	// last cleared, in quanta of extent (forward positive): what has happened,
	// for the lab's notices (GAME_SPEC §13.4); not state, never in a digest.
	int64_t tally(size_t reaction, CellId cell) const;
	// (Stage 525) a cell's, by reaction: only those that ran are in it. None where nothing has run since
	const SparseCounts *tallied(CellId cell) const { return cell.index >= 0 && static_cast<size_t>(cell.index) < tally_.size() ? &tally_[static_cast<size_t>(cell.index)] : nullptr; }
	void clear_tally() {
		for (SparseCounts &ran : tally_) {
			ran.assign(reactions_.size());
		}
	}
	// all of it, cell by cell, and back (a save of the lab's notices holds it)
	std::vector<int64_t> tally_all() const; // (one number a reaction, cell after cell)
	void restore_tally(const std::vector<int64_t> &tally);

	// The last step's flows (GAME_SPEC §13.6), empty before the first step.
	const StepFlows &flows() const { return flows_; }
	// (Stage 233) the seconds they were made over, what a rate read from them divides by: the step's that made them (not
	// the length set since: the lab sets its speed's back after each step, so a rate over that grew with the speed);
	// a save from before that held none, the length set
	double flows_seconds() const { return flows_.seconds > 0.0 ? flows_.seconds : step_seconds_; }
	// Puts back the last step's flows of a saved simulation (Stage 69): what was derived from them (a vessel's
	// boiling's bubbles, a reaction's rate) reads as it did before the save. Not state: the next step makes them
	// anew. Taken only where they fit the world's edges and cells (as many, or fewer: a command since may have added
	// some) and its reactions; else none, as before a step.
	void restore_flows(StepFlows flows);

	// A cell's temperature as World::temperature gives it (a reservoir's own, else its thermal state's), the same
	// value, from the thermal state the simulation keeps (Stage 72): derived again only when the cell's state or its
	// meta changed since, so the lab's walls and views read what the step derived
	bool temperature(CellId cell, double &kelvin) const;

private:
	void begin_step();
	void run_processes(); // (Stage 149) the step's processes in their order: step()'s and advance()'s one body
	// (Stage 149) the cost clock read as a step starts, and what has passed since its last reading given to `part`
	void cost_begin() {
		if (cost_clock_ != nullptr) {
			cost_lap_ = cost_clock_();
		}
	}
	void cost_lap(Cost part) {
		if (cost_clock_ != nullptr) {
			const double now = cost_clock_();
			costs_[static_cast<size_t>(part)] += now - cost_lap_;
			cost_lap_ = now;
		}
	}
	double (*cost_clock_)() = nullptr;
	double cost_lap_ = 0.0;
	std::array<double, COSTS> costs_{};
	std::function<void(const Settled &)> settle_observer_;
	const Thermal &thermal(CellId cell);
	const Thermal &kept_thermal(CellId cell) const;
	double column_kelvin(CellId cell); // a column's layer's temperature, T0 where it has none (strata.cpp)
	// (Stage 119) a column's layer's solution volume at a temperature, kept by its cell's revision: the same as
	// computing it, without computing it again for a layer no transfer touched (strata.cpp)
	double column_m3(CellId cell, double kelvin);
	double column_density(CellId cell, double kelvin); // (and its liquid's density, 0 where it has none)
	struct VolumeMemo {
		uint64_t revision = 0, density_revision = 0;
		double kelvin = 0.0, m3 = 0.0, density_kelvin = 0.0, density = 0.0;
		bool set = false, dense = false;
	};
	std::vector<VolumeMemo> volume_memo_;
	Refusal transfer(EdgeId edge, CellId from, std::span<const SpeciesAmount> amounts, Energy energy, std::span<const SizeShare> sizes = {}); // (Stage 513: of which sizes)
	Refusal transform(CellId cell, const Reaction &reaction, int64_t extent);
	// (Stage 178) `again`: once more after the step's heat, for the reactions that found nothing to do before it
	void react(bool again = false);
	// (Stage 463) what a rated reaction that used up a species asked beyond it, taken through a fast equilibrium of
	// the cell that makes that species: the extent of the rated reaction it took
	int64_t buffered_take(CellId cell, const Reaction &reaction, bool forward, int64_t asked, int64_t size);
	void react_first(); // (Stage 266: the step's parts' table, STEP_PARTS)
	void react_again();
	// (Stage 110, GAME_SPEC §9 "Cells and circuits"; src/circuit.cpp) each circuit's current over the step: solved at the
	// state as it is, applied as one World::conduct a circuit
	void conduct();
	struct Contact {
		size_t electrode = 0;
		CellId layer;
		EdgeId edge;
		double height = 0.0; // m: how much of the rod is in the layer's liquid
		double field = STANDARD_GRAVITY; // m/s^2: (Stage 420) the column's field at the middle of that length
	};
	std::vector<Contact> contacts_; // the step's
	void touch_layers(); // each standing electrode's contacts with the layers its rod is in
	// (Stage 110, GAME_SPEC §6) a tube's end under a liquid: its end slug's contact with the layer its port is in, an edge
	// that lets what is dissolved through alone (no flow: diffusion and a circuit's ions)
	struct Port {
		int tube = -1;
		bool end_b = false;
		CellId slug, layer;
		EdgeId edge;
	};
	std::vector<Port> ports_; // the step's
	void touch_ports();
	void cross_tubes(); // what is dissolved, across each port and along each tube's runs between its liquid slugs
	std::vector<Conducted> conducted_; // (Stage 110) the step's circuits as they were solved
	void conduct_heat();
	// (Stage 178) one solve of it with the shares foretold as they stand; false, nothing moved, where a network's
	// foretold solution would carry a link's ends past each other by the cells' own capacities: those cells' shares
	// are then nought, and the solve is made again
	bool conduct_heat_once();
	void do_work();
	void move_open_pistons(); // (Stage 79) an open vessel's plunger, by its forces at the room's pressure
	// (Stage 89, GAME_SPEC §6, Flow between vessels; src/closure.cpp) The closure: every sealed vessel with a plunger
	// or a conduit, with those it is joined to, at the pressure at which it is exactly full as the step ends: each
	// plunger's move and each conduit's crossing at those pressures, in rounds with the fast equilibria. true when
	// anything moved.
	bool close_vessels();
	// (Stage 95: `seconds`, the span closed, the step's whole unless the whole could not be closed and it is taken in
	// halves; `until`, the time since the step began as the span ends: a plunger's whole move is reckoned to there)
	bool close_group(const std::vector<CellId> &tops, const std::vector<size_t> &conduits, std::vector<CellId> &touched, const std::vector<int> &tubes = {}, double seconds = 0.0, double until = 0.0);
	bool close_pressures(closure::Closing &group) const;
	int close_newton(closure::Closing &group, const std::vector<size_t> &free) const; // 1: closed; 0: not; -1: a state with no model
	bool close_one(closure::Closing &group, size_t node) const;
	bool settle_ghost(closure::Closing &group, size_t node) const; // (Stage 95) a ghost's pressure from its two neighbours
	bool close_nested(closure::Closing &group, const std::vector<size_t> &free, size_t k) const;
	bool evaluate(closure::Closing &group, bool record) const;
	void drain_liquids();
	void held_up(CellId layer, std::span<const SpeciesAmount> amounts, double m3); // (Stage 569) a shut vessel's liquid leaving: what its fall does against the vessel's pressure
	void exchange_gases();
	void settle_layers(); // (Stage 753) each gas's layer as the step ends: what came over it, what went, its mixing
	template <typename Rate>
	std::vector<double> burned_in(const Edge &e, const CellState &a, const CellState &b, double na, double nb, const Rate &rate_of) const; // (Stage 507) // (Stage 50) each gas down its mole fraction along an edge that exchanges it
	// (Stage 425, GAME_SPEC §11 "Deposits") each gas of a reaction that deposits on walls, down its fraction's difference
	// from its saturation at each wall's temperature, along each wall's face to it (Edge::deposit): made the wall's solid
	// where it is over it, the wall's deposit sublimed back where it is under it; a gas's walls relaxed together, from the
	// gas as the part began (part of the Exchange); (Stage 441) a gas its own liquid holds, at its fraction as the
	// Exchange began (`started`: the mouths' cells then)
	void deposit_on_walls(const std::map<int32_t, CellState> &started);
	// (Stage 692) the walls' faces as the Exchange reads them: each gas cell's faces (an entry a knot of a face read along
	// its height, Stage 591), the vapours its cell or its walls hold, and each wall's wet face a vapour gives back by
	struct FaceList {
		std::map<int32_t, std::vector<int32_t>> by_gas, knot_of, vapours;
		std::map<std::pair<int32_t, int32_t>, std::pair<double, int32_t>> wet;
	};
	FaceList list_faces() const;
	// (Stage 692) one vapour of a gas weighed at its faces' temperatures (`kelvin`, by entry): each entry's k (1/s), the
	// amount its wall's temperature holds the gas at (`held`, mol), its stable pair, and whether it gives back
	struct VapourWeights {
		std::vector<double> k, held;
		std::vector<size_t> stable;
		std::vector<char> gives_back;
		double sum_k = 0.0, sum_kn = 0.0;
	};
	void weigh_vapour(const FaceList &faces, int32_t gas_index, int32_t vapour_index, const std::vector<const Reaction *> &group, const std::vector<double> &kelvin,
			const std::vector<double> &share, double n_held, double n_gas, double pressure, double gas_kelvin, VapourWeights &out) const;
	// (Stage 692, GAME_SPEC §11 "Deposits") the heat each wall's faces take or give with their vapour over the step, as the
	// heat solve takes it: about the cells' temperatures `guess` (K by cell; 0: no node), each knot's its cell's less
	// `began` and its own: the heat into `to` a second is g ((T_from - guess_from) - (T_to - guess_to)) + p, `from` -1 a
	// fixed end (the gas's vapour at its dew point). `first`: about the temperatures the step began at, not a solve's means
	struct WallHeat {
		int32_t from = -1, to = -1;
		double g = 0.0, p = 0.0;
	};
	void plan_wall_heat(const FaceList &faces, const std::vector<double> &guess, const std::vector<double> &began, bool first, std::vector<WallHeat> &out);
	// (Stage 692) by gas cell: the pressure and the gas's amount (mol) its faces were planned at in the heat solve, which the
	// Exchange takes again, so it moves what the solve took (taken after the solve, the warmed gas's pressure moved the
	// faces' balance by more than the near-balanced drive: the ultracentrifuge's two days, T2); no state
	std::map<int32_t, std::pair<double, double>> wall_gas_;
	std::vector<double> heat_mean_, heat_began_; // (Stage 692) K by cell: its mean over the heat solve's step, and as it began (0: none); no state
	// (Stage 425) a wall's cell: one with a face to a gas (Edge::deposit, its `a`)
	bool wall_face(CellId cell) const;
	// (Stage 441) the cells that are walls' faces as settle_cells began (their equilibria are their faces': a wall's cell
	// holds no gas, so its condensate changes phase only across its face)
	void mark_faces();
	void run_off();
	double spill_out(CellId cell, double excess, double kelvin, CellId into, std::vector<int32_t> &spilled);
	std::vector<char> faces_;
	std::vector<double> stood_; // K, by cell: what each wall's gas stood at as the step began (0: none); no state
	void pump_gases(); // (Stage 101) each pump's sweep of its a's gas into its b, its work the mains'
	void burn_soot(); // (Stage 538) a hot wall's soot, off it into the gas its face meets (Edge::burnt)
	void feed_flames(); // (Stage 514) each gas burner's gas, burned in its flame's zone as it comes
	void overflow();
	void settle();
	void build_tree();
	void settle_cells();
	bool project(CellId cell);
	bool solve_together(CellId cell); // (Stage 63) the solution's fast equilibria at once, an accelerator for project()
	bool fill(CellId cell, CellId up, EdgeId edge, bool may_draw = true);
	// (Stage 438) `wanted`: the quanta to run, signed (> 0: out of `cell`), where more than the share that equalises the
	// two runs (at most all the giver's gas; 0: that share); `moved`: the quanta it ran, signed
	bool equalize(CellId cell, CellId up, EdgeId edge, double wanted = 0.0, int64_t *moved = nullptr);
	// (Stage 302, GAME_SPEC §6, H10 off) a gas `moved` leaving `from` along `edge`, carrying `carried` at `kelvin`: where the
	// edge has an exhaust (Edge::exhaust) and `from` is its a, the heat it carries over its exhaust's colder cell's
	// temperature conducted there first, along the exhaust; what it then carries
	Energy exhaust(EdgeId edge, CellId from, std::span<const SpeciesAmount> moved, Energy carried, double kelvin);
	// the vertical dimension (GAME_SPEC §6, Stage 47; src/strata.cpp): each vessel's column, top first, and the
	// edge from each layer up to the one over it
	// (Stage 112) a vessel split side by side has a column for each side, sharing the top: each its share of the
	// cross-section (1 for an unsplit vessel's) and its side
	struct Column {
		CellId top;
		std::vector<CellId> cells; // [0] the top, [1] the layer under it, ...
		std::vector<EdgeId> up; // up[i]: from cells[i + 1] to cells[i]
		double share = 1.0;
		uint8_t side = 0;
	};
	// (Stage 112) a split vessel: its top, its left and right columns (in columns_), and the side edge between each
	// two of their cells, edge[i * right's cells + j] (-1: none; the top's row and column none)
	struct Sides {
		CellId top;
		size_t left = 0, right = 0;
		std::vector<int32_t> edge;
	};
	std::vector<Sides> sides_;
	// (Stage 1045, GAME_SPEC §7 "Reactions on an overlap") as the step's reactions begin, each rated reaction whose two
	// species meet at a young front beside a layer: the share of its rate mixed that it goes at there, by that front
	struct FrontShare {
		int32_t cell = 0, reaction = 0, edge = 0;
		bool upper = false; // the cell is the front's upper layer
		double share = 1.0, in_front = 0.0; // and how much of that is in the front
		double area = 0.0; // m^2
	};
	std::vector<FrontShare> front_shares_;
	std::vector<int32_t> meets_; // the reactions of a rate in solution, first order in each of two dissolved species
	bool meets_known_ = false;
	void read_fronts();
	double front_share(size_t cell, size_t reaction) const;
	void use_fronts(size_t cell, size_t reaction, int64_t extent);
	// (Stage 900) a vessel whose mouth is a membrane in another's liquid: the inner's top, its column and the outer's (in
	// columns_), and the membrane edge between each two of their cells, edge[i * outer's cells + j] (-1: none)
	struct Mouths {
		CellId top;
		size_t inner = 0, outer = 0;
		std::vector<int32_t> edge;
	};
	std::vector<Mouths> mouths_;
	// (GAME_SPEC §4.7, Stage 266) a part held off in any cell or along any edge of a column, a split vessel or a tube:
	// that part passes the whole of it by
	bool held_off(Process p, const Column &col) const;
	bool held_off(Process p, const Sides &sd) const;
	bool held_off(Process p, const Tube &tube) const;
	bool held_off(Process p, const Mouths &mo) const; // (Stage 900)
	// (Stage 110) a column's layers' liquid, each from its bottom to its top, m over the floor (strata's levels)
	void column_spans(const Column &column, std::vector<double> &bottom, std::vector<double> &top);
	// (Stage 110) each cell of a column that holds liquid and the heights it spans over the floor: its layers, or its top
	// itself where the vessel is not layered (a beaker of one liquid: its liquid in its own cell, to its depth)
	struct Wet {
		CellId cell;
		double bottom = 0.0, top = 0.0;
	};
	std::vector<Wet> wet_spans(const Column &col);
	void find_columns();
	// (Stage 112) a top's columns' sizing over all its sides, after each side has stratified; the side-by-side
	// processes of a split vessel (a lateral overturn at a lock exchange's rate, Fick's diffusion across overlapping
	// layers); the side edges a split vessel's layers keep with every layer beside them
	void sideways();
	void link_sides(CellId top);
	// (Stage 900, GAME_SPEC §6 "A membrane between two vessels") the membrane edges a mouth keeps between every cell of its
	// two columns; and the crossing at the end of stratify (after sideways): the water and what is dissolved between the
	// inner's lowest wet cell and the outer's at the mouth's height, by membrane.cpp's pieces
	void link_mouths(CellId top);
	void across_mouths();
	void share_out(const Sides &sides); // the top's matter past its surface film into its sides' first layers, by share
	std::vector<SpeciesAmount> part_of(CellId cell, double part, PhaseMask phases) const; // of its own, never its wall's
	void pass(EdgeId edge, CellId from, std::vector<SpeciesAmount> &amounts); // with its enthalpy; all with all its energy
	void whole_move(const Column &column, size_t from, size_t to); // all of a column's cell into its neighbour
	bool make_room(const Column &column, size_t at); // the layers from `at` down a place (a spare under them), it empty
	int32_t layer_cells(CellId top); // (Stage 1041, CC1) a column's count of layer cells, a split vessel's both sides'
	int32_t note_layers(CellId top, int32_t before, LayeredBy why); // and a change of it from `before` recorded: the count now
	bool alike_sides(const Sides &sides); // nothing differs across: the two sides may be one
	std::vector<CellId> joining_; // (tops whose sides join this step, closed off as it ends)
	void join_sides(const Sides &sides); // in the step: the right's layers into the left's
	void close_joined(); // as the step ends: the joined vessels' right columns closed off
	void grow_columns(); // at the step's start: a column with no spare layer that a steep step wants grows a block
	void configure_columns(); // at the step's start: the conductances between layers
	void stratify(); // in the step: gas up, solids down, layers merged, split, exchanging what is dissolved
	// (Stage 95, GAME_SPEC §6, Tubes; src/tube.cpp) each tube's own pass, in the step before it settles: alike
	// neighbours one slug, the slugs packed from the row's second cell, a slug of two phases parted, a liquid split
	// where its own weight takes it under what it can stand (`boil_pressure`: the pressure under which the cell's fast
	// equilibria would make gas of what it holds)
	void tend_tubes();
	void tend_tube(int tube);
	double boil_pressure(CellId cell, double kelvin, double space = 0.0) const; // (Stage 256: `space`, m^3, what it can fill)
	void configure_tubes(); // at the step's start: the conductances along a tube's runs, liquid to liquid
	void sweep_tube(int tube); // what rounding left of energy in a cell of the row with no span and nothing in it, to the nearest slug
	void stratify(const Column &column);
	// (Stage 1041) a layer's shapes, one a species, as read now (a memo, not state: made again where the world moved)
	// (Stage 1287) what a layer's memos read of its cell and its column's top: their states, and their meta but the brim
	// (what the lab sets before each step from the liquid held, read by the overflow alone). Within a tick, a revision a
	// brim alone drew leaves a memo as it was: the same numbers, read once a step for the floor's solids and its walls
	struct LayerReads {
		bool set = false;
		CellState own, top_state;
		CellMeta own_meta, top_meta;
		LayerReads() = default;
		LayerReads(const World &w, CellId at, CellId top);
		bool same(const World &w, CellId at, CellId top) const;
	};
	struct Shapes {
		uint64_t revision = 0, top_revision = 0;
		int64_t ticks = -1;
		double field = 0.0, gradient = 0.0, h = 0.0;
		int32_t solvent = -1;
		std::map<int32_t, std::function<double(double)>> of; // each species' profile by height over the floor
		std::map<int32_t, double> filled; // each other species' share of the volume, for the solvent's
		std::map<double, double> solvent_at; // (Stage 1041) the solvent's, by the heights read (its room filled each)
		std::map<int32_t, std::pair<sediment::Galerkin, double>> moded; // (Stage 1041) each moded one's modes, and its scale
		LayerReads reads;
	};
	Shapes *shapes_of(CellId layer);
	double solvent_profile(CellId layer, const Shapes *shapes, const CellState &c, size_t k, double height, const std::map<int32_t, double> *others = nullptr);
	Memo<std::map<int32_t, Shapes>> shapes_;
	// (Stage 1041) a layer's density at its band's RESTS + 1 heights, memoised per tick as its shapes are (a band read by
	// the picture, the floor and the stirrer in one frame)
	struct Densities {
		uint64_t revision = 0, top_revision = 0;
		int64_t ticks = -1;
		double field = 0.0, gradient = 0.0, h = 0.0;
		std::vector<double> rho;
		std::map<int32_t, std::vector<double>> grid; // (each profiled species' at the RESTS + 1 heights, as the band first reads past the floor)
		LayerReads reads;
	};
	Memo<std::map<int32_t, Densities>> densities_;
	// what a layer needs read once: its column's place, its thickness and the field at its middle
	struct Placed {
		const Column *column = nullptr;
		size_t index = 0;
		double h = 0.0, depth = 0.0, top_depth = 0.0;
		double widening = 0.0; // d ln A / d depth over it, 1/m (its section's at its foot over its top's)
		double top_height = 0.0; // (Stage 1041) its top over its column's floor, m (its section at a depth: area_at)
	};
	Densities &densities_of(CellId layer, const Placed &at);
	double density_on_rests(CellId layer, Densities &memo, size_t j);
	struct PlacedMemo {
		bool set = false, in_step = false;
		uint64_t columns = 0;
		const Column *col = nullptr;
		std::vector<uint64_t> revisions; // (its column's cells', then its top's)
		Placed at{};
	};
	Memo<std::vector<PlacedMemo>> placed_memo_;
	bool placed(CellId layer, Placed &out);
	// (Stage 1041) a layer's table of a species' rest exponent at a unit field by its concentration over the layer's
	// mean (its amounts read to four figures and its temperature to a hundredth of a kelvin: made again only where they
	// move; a memo, the same bits wherever it is made)
	// (Stage 1287) its rows made as they are first read, each of its key alone: a profile reads a few of its 65, near its
	// mean; the rows are the same numbers whichever are made, and when
	struct TableRows {
		CellState rounded; // (its key's liquid: what each row is made of, at t kelvin in `whole` m^3 of room)
		std::vector<int64_t> key;
		int32_t solvent = -1, species = -1;
		double whole = 0.0, t = 0.0;
		bool ion = false;
		std::vector<size_t> also; // (the species it holds: its own first, then its salt's ions keyed as it is)
		std::vector<std::vector<double>> sigma, pressed; // [its species][row]: at its room's pressure, and PRESSED_PA over it
		std::vector<char> made;
		void make(const SpeciesTable &table, size_t j);
	};
	struct Table {
		std::shared_ptr<TableRows> rows; // at f = j / TABLE_STEPS * TABLE_MOST
		size_t slot = 0;
		std::shared_ptr<TableRows> hi; // (between whole kelvins: the next kelvin's, f of the way to it)
		size_t hi_slot = 0;
		double f = 0.0;
		void row(const SpeciesTable &table, size_t j, double &bare, double &pressed) const;
	};
	// (Stage 1041) at its temperature between the tables of the kelvins either side, each made once (its weight over RT
	// and its liquid's slow change with temperature, to a part in 1e6 over a kelvin)
	Table table_of(const CellState &cell, double kelvin, int32_t species);
	const Table &table_at(const CellState &cell, int64_t kelvin, int32_t species);
	Memo<std::map<std::vector<int64_t>, Table>> tables_;
	Memo<std::map<std::vector<int64_t>, std::pair<std::vector<double>, std::vector<double>>>> factors_; // (Stage 1041) exponents_of's slopes, by their key: at no pressure, and per pascal
	struct Ideals {
		bool set = false;
		uint64_t revision = 0;
		double kelvin = 0.0, volume = 0.0, field = 0.0, head = 0.0;
		std::vector<double> ideal;
		DriftTerms terms; // (what it read: its layer's at its key, shapes_of's own)
		bool has_terms = false;
		SparseCounts amount; // (its key: the amounts it was made of, with its temperature and room)
	};
	Memo<std::map<int32_t, Ideals>> ideals_; // (Stage 1041) exponents_of's ideal ones, a layer's
	// (`own`: the species' exponent in the field now at the layer's middle by volume, where the caller has it: a dilute
	// one's is that field's alone, no table made)
	sediment::Sigma sigma_of(const Placed &at, const CellState &cell, double kelvin, int32_t species, double a0, double w2, double own = 0.0, bool *depth_alone = nullptr);
	void carry_profiles(const Column &column); // (Stage 1041) a step of each field-ordered layer's Galerkin modes
	// (Stage 1041) a layer's rest exponents in the field `field`, each species' activity slope read only where its order can
	// show (its rest in the strongest field it has felt, `reach`, past a tenth of the bound at the steepest slope
	// rest_exponents allows, 1/20) or it keeps modes; `flat`: none can, the layer's profiles its mean (N nought)
	std::vector<double> exponents_of(CellId layer, const Placed &at, const CellState &c, double kelvin, double volume, double field, double reach, double head,
			std::vector<double> *factor, bool *flat);
	bool concentrated(const CellState &cell, int32_t species) const;
	Profiles profiles_;
	int most_modes_ = 0;
	// (Stage 426, GAME_SPEC §6 Its weight) a column's potential energy, J, its surface's height `surface` (m: as it is,
	// where negative, and set to it), and what its process moved booked on gravity's edges against `before`
	double column_breadth(const Column &col) const; // (Stage 532) the cross-section a film in it lies over
	// (Stage 508) `cooler`: its volumes read that many kelvin under its cells' temperatures
	double column_potential(const Column &column, double &surface, double cooler = 0.0);
	// its cells' mean temperature by their heat capacities, K
	double column_warmth(const Column &column);
	// (Stage 900) `raised`, m: its floor's height over the frame it is weighed in (a mouth's inner over its outer's floor)
	void weigh_column(const Column &column, double before, double warmth, double surface, const std::vector<uint64_t> &revisions, double unweighed = 0.0, double raised = 0.0);
	double raised_potential(const Column &column, double raised); // its condensed mass lifted `raised` in its top's field, J
	// (Stage 428, GAME_SPEC §6 The head in a column) each layer's head (CellMeta::head) kept from its column, as a step
	// begins (what a command left) and before its settling (what its processes left)
	void weigh_heads();
	void weigh_heads_of(const Column &column);
	std::vector<Column> columns_;
	uint64_t columns_version_ = UINT64_MAX;
	// (Stage 92) each cell's bubbles: the gas its reactions made last step rising through its liquid, W/kg (g u)
	std::vector<double> bubbling_;
	// (Stage 270, K5 off) what a cell's bubbles stir: nothing where its gas is held to stir nothing
	double bubbles_stir(CellId cell, double w_kg) const { return world_.ideal(Ideal::Bubbling, cell) ? 0.0 : w_kg; }
	// (Stage 88, GAME_SPEC §6, Liquids that give) A sealed vessel sized: the one pressure at which its top holds what
	// its layers leave, each cell at it with the work of its change of volume (World::work); true when anything moved.
	// Each column's cells' revisions as it was last sized: one unchanged is sized already.
	bool size_vessel(const Column &column);
	void size_vessels();
	Refusal work(EdgeId edge, CellId from, Energy energy); // World::work, with the step's flows
	// (Stage 88) what was lifted out of a sealed vessel's layer into its top takes its volume with it: the layer's taken
	// volume less by `m3`, the top's more
	void lift_volume(CellId layer, CellId top, double m3);
	std::vector<std::vector<uint64_t>> sized_;

	World world_;
	void take_reactions(std::vector<Reaction> reactions); // (Stage 362) the constructor's sorting, and retable()'s
	void remap_rated(const std::vector<std::string> &was_rated, const std::vector<std::string> &was_fast); // (Stage 386)
	std::vector<Reaction> reactions_; // with a rate law
	std::vector<const rates::Law *> laws_; // (Stage 574) each one's law
	std::vector<Reaction> equilibria_; // of the equilibrium law
	std::vector<Reaction> burning_; // (Stage 538) nor with a rate: of one solid and gases to gases alone: its burning off (burn_soot)
	std::vector<Reaction> sooting_; // (Stage 538) with no rate of their own, of gases alone to one solid: a flame's soot (feed_flames)
	// (Stage 441) every pair of a condensed species and its own gas (Kinetics::walls), whatever its law: what a wall's face
	// trades (deposit_on_walls)
	std::vector<Reaction> walls_;
	// (Stage 525's rule, GAME_SPEC §19) them by vapour, in the species' order, each with its pairs' places in walls_; and by
	// species (a vapour, a condensed one) the places in wall_groups_ that name it: what a gas or its walls hold is asked, no other
	std::vector<std::pair<int32_t, std::vector<int32_t>>> wall_groups_;
	std::vector<std::vector<int32_t>> wall_groups_of_;
	std::vector<int> seen_; // project()'s scratch: the cell's version at each equilibrium's last probe
	// (Stage 525, GAME_SPEC §19 "Cost by what a cell holds") the two lists by species (chem/reaction_index.hpp)
	void index_reactions();
	ReactionsBySpecies rated_by_, fast_by_;
	// (Stage 532, GAME_SPEC §7 "A solid and its own gas") by rated reaction: for a solid's sublimation the species that is
	// its own liquid (the one its gas is in equilibrium with), else -1
	std::vector<int32_t> own_liquid_;
	// (Stage 572, GAME_SPEC §6 "Across a boundary") each equilibrium of one dissolved species to one liquid, X(aq) -> Y(l)
	// (iodine's): what crosses a boundary between two liquids as the one in a layer's water and the other among its liquids
	// (Stage 623) and the dissolved species a fast equilibrium makes of X one to one, X + B -> S (triiodide, I2 + I- -> I3-;
	// starch's iodine): each holds X in a layer's water in proportion to X's own activity
	struct Partner {
		int32_t dissolved = -1, liquid = -1;
		std::vector<int32_t> holders;
	};
	std::vector<Partner> partners_;
	std::vector<uint64_t> could_, could_rate_; // project()'s and react()'s scratch
	std::vector<uint64_t> remained_; // by cell and rated reaction, as bits: which may carry a remainder
	bool remained_known_ = false; // (not after a restore: found again)
	std::vector<int32_t> depth_, parent_, parent_edge_; // settle()'s tree, kept to spare the allocations
	std::vector<size_t> order_;
	// the sealed cells (Stage 28), each group breadth first from its first cell; a group's root has parent -1
	std::vector<size_t> sealed_order_;
	std::vector<std::pair<size_t, size_t>> sealed_groups_; // [begin, end) in sealed_order_
	bool tree_built_ = false;
	uint64_t tree_version_ = 0;
	std::vector<double> heat_remainder_;
	std::vector<double> work_remainder_; // per edge; empty while no edge has done work
	// what drained into each cell this step (Stage 51): its liquid's volume, m^3, and mass, kg (a column's jet)
	std::vector<double> landed_m3_, landed_kg_;
	std::vector<double> reaction_remainder_;
	std::vector<double> nucleation_remainder_;
	std::vector<SparseCounts> tally_; // by cell, then reaction
	void count(size_t cell, size_t reaction, int64_t extent); // into it
	StepFlows flows_;
	Process process_ = Process::Reaction; // what the primitives are applied for now
	std::vector<uint8_t> starved_;
	std::vector<Exchanged> exchanged_; // the step's (Stage 50)
	std::vector<Pumped> pumped_; // (Stage 101)
	std::vector<Deposited> deposited_; // (Stage 425)
	std::vector<std::pair<CellId, SpeciesId>> sooted_; // (Stage 538) the walls' cells a flame laid its soot in this step, and which solid: no rate reads it, so the guide does not (guide_after)
	std::vector<Burned> burned_; // (Stage 514)
	std::vector<BurntOff> burnt_off_; // (Stage 538)
	std::vector<std::pair<int32_t, double>> vapour_heat_, dews_; // (Stage 692) for T1 (StepTrace::vapour_heat, dew)
	std::vector<std::pair<int32_t, double>> sources_; // (Stage 615) every source the heat solve took this step (cell, J), for T1 (StepTrace::sourced)
	std::vector<double> sourced_; // (Stage 615) J each measured cell's far rated reactions released, taken over the step by the heat solve; empty: none (no state: the step's own)
	std::vector<double> fed_; // (Stage 514) J each cell's feed left in it this step, released over it (conduct_heat); empty: none
	std::vector<Crossed> crossed_; // the step's crossings (Stage 89)
	std::vector<Slid> slid_; // and its interfaces' moves (Stage 95)
	std::vector<Fell> fell_; // and what fell through a lighter slug in a wide bore (Stage 98)
	std::vector<Weighed> weighed_; // and each column's weight (Stage 426)
	std::vector<Blended> blended_; // and each stirred column's blending (Stage 697)
	std::vector<Thickened> thickened_; // (Stage 909) and each front a landing thickened
	std::vector<Layered> layered_; // (Stage 1041) and each change of a column's count of layer cells, for CC1
	mutable uint64_t closure_misses_ = 0, closure_nested_ = 0, closure_loaded_ = 0;
	uint64_t closure_halved_ = 0;
	// (Stage 132) the halvings a step's closure may take (closure.cpp, close_group), and the count as the step began
	static constexpr uint64_t HALVINGS_MOST = 32;
	uint64_t halved_at_step_ = 0;
	bool timeless_ = false; // settling with no time passing (`equilibrate`): the closure stands
	mutable std::vector<Thermal> thermal_; // per cell, while thermal_valid_ (or its key holds: Stage 72)
	std::vector<uint8_t> thermal_valid_;
	bool in_step_ = false; // (Stage 72) thermal_valid_ is this step's: between begin_step's sizing and the step's close
	// what each cell's kept thermal state was derived from (Stage 53): the same state and meta give it again, so a
	// cell at rest (a vessel's ring of glass) is not derived anew each step. (Stage 75) By the cell's revision
	// (World::revision): the same revision is the same state and meta. Where an assertion aborts (Debug, the
	// sanitizers) the state and meta are kept too, and a revision that held while they changed (a write that drew none)
	// aborts.
	struct ThermalKey {
		bool known = false;
		uint64_t revision = 0;
#if CHEM_ASSERT_ABORTS
		int64_t energy = 0;
		SparseCounts amount;
		double volume = 0.0;
		bool sealed = false, rigid = false, reservoir = false;
#endif
		bool same(const World &world, CellId cell) const;
		void keep(const World &world, CellId cell);
	};
	mutable std::vector<ThermalKey> thermal_key_;
	// (Stage 75) each cell's sums over its matter (matter_sums), by its matter revision: a cell that only took or gave
	// energy (conduction) has its temperature from them, the same value
	struct KeptSums {
		bool known = false;
		uint64_t revision = 0;
		MatterSums sums;
	};
	mutable std::vector<KeptSums> sums_;
	// (Stage 168) what each cell holds, by its matter revision: the species whose amount is not nought, in their
	// order, and whether any of them is matter that is no wall. What a step asks of every cell (has it anything to
	// react, to settle, what changed in it) is asked of these few, not of the table's every species
	struct KeptPresent {
		bool known = false;
		uint64_t revision = 0;
		bool matter = false; // an amount above nought of a species that is no wall
		std::vector<int32_t> species;
	};
	mutable std::vector<KeptPresent> held_species_;
	const KeptPresent &present(CellId cell) const;
	std::vector<char> react_idle_; // per cell: nothing but wall, its remainders cleared (react())
	// (Stage 168) the cells a reaction's extent was told of in the step (flows_.extent's rows that are not all nought):
	// what clears the rows as a step begins, and what the guide reads of a cell's reactions, go by these
	std::vector<char> flowed_;
	std::vector<int32_t> flowed_cells_;
	void flowed(size_t cell) {
		if (cell < flowed_.size() && flowed_[cell] == 0) {
			flowed_[cell] = 1;
			flowed_cells_.push_back(static_cast<int32_t>(cell));
		}
	}
	// (Stage 525) each group's species, as bits (a word every 64), and the whole of its sums nought between steps
	std::vector<uint64_t> guide_group_species_, guide_gas_words_;
	std::vector<int32_t> guide_either_; // (guide_after's own: the species a cell held as the step began or holds now)
	// (Stage 75) each cell's mixtures (cell_mixtures), by its matter revision: its probes and its range read them
	struct KeptMixtures {
		bool known = false;
		uint64_t revision = 0;
		CellMixtures mixtures;
	};
	std::vector<KeptMixtures> mixtures_;
	const CellMixtures &mixtures(CellId cell);
	// (Stage 1053) each cell's solution at no extent, as its rated reactions' probes read it (ExcessRest)
	std::vector<ExcessRest> rests_;
	ExcessRest *rest_of(CellId cell);
	// (Stage 64) each cell's state when project() last found nothing to move: the same state is at rest again, exactly
	std::vector<ThermalKey> rest_key_;
	// each edge's 1 - exp(-G h / C) as last worked out, and for which G and C (Stage 53: the same again, exactly)
	std::map<uint64_t, double> carried_;
	std::vector<uint64_t> carrying_; // (the keys carried in this step: the others dropped as it ends)
	double step_seconds_ = STEP_SECONDS;
	int64_t step_ticks_ = STEP_TICKS;
	bool traced_ = true; // the last step was step(), not advance()
	bool checking_;
	bool solving_ = true; // (Stage 158; Stage 160: on)
	mutable EquilibriumSolver solver_; // of equilibria_ (what it keeps is of no state: chem/equilibrium.hpp)
	// (Stage 256, GAME_SPEC §8, A solution dried out) of the equilibria that trade with no gas and the rated reactions that
	// make a solid of the solution alone (its crystallizations: each its place in reactions_, `dry_rated_`): a solution at
	// the edge of the activity model's range is solved by it, its crystallizations at their balance, its solvent as it
	// is. `dry_slot_`: each of its reactions' place among the flows' (the rated, then the equilibria)
	mutable EquilibriumSolver dry_solver_;
	std::vector<size_t> dry_rated_, dry_slot_;
	std::vector<std::pair<size_t, size_t>> dry_gases_; // (Stage 830) the dissolved gases no crystal takes: each's place in dry_slot_, its equilibrium
	// (Stage 563) the equilibria by which a solvent leaves as its own gas, for boiled_out; a cell at the range's edge whose
	// solvent would boil and whose salt does not come out by itself gives both up together: what it takes, its extents each at
	// its place among the flows. solved false: nothing to take
	std::vector<size_t> boils_;
	Settling boiled_out(CellId cell, const CellState &state) const;
	uint64_t solved_ = 0, unsolved_ = 0;
	mutable uint64_t reach_rounds_ = 0;
	uint64_t joint_tried_ = 0, joint_settled_ = 0; // (Stage 1600)
	bool probe_joint_ = false;
	std::vector<JointProbe> joint_probes_;
	uint64_t equalized_ = 0, gaps_measured_ = 0;
};

// (Stage 560, GAME_SPEC §6 "Drops") A cell's liquid as the two that do not mix, the lighter and the denser, and what the laws
// of their drops ask of them in a field. False where it stands as another number of liquids, or they weigh the same.
struct DropsIn {
	emulsion::Pair pair;
	double light_m3 = 0.0, dense_m3 = 0.0;
	CellState light, dense;
};
// (Stage 785, GAME_SPEC §6 A membrane) what drives water across a membrane, Pa: Kedem and Katchalsky's dP - sigma dPi as
// its chemical potential's difference over its molar volume, dp + (RT / V_w) driving (ln a_from - ln a_to), `driving`
// the share of the solutes' osmotic pressure that drives it (1: every solute held back). Times L_p: its flux, m/s
double membrane_drive(double dp, double ln_a_from, double ln_a_to, double kelvin, double v_w, double driving_from, double driving_to);
// (Stage 882) a species' reflection at a membrane: 1 held back by its cut-off, its own where listed, else the membrane's
double reflection_of(const SpeciesTable &table, const CellMeta::Divider &divider, int32_t species);
bool drops_in(const SpeciesTable &table, const CellState &cell, double kelvin, double field, DropsIn &out, bool soap = true); // (Stage 605: soap false, the knob M11)

} // namespace chem
