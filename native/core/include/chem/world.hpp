#pragma once

#include "chem/quantity.hpp"
#include "chem/conduit.hpp"
#include "chem/error.hpp"
#include "chem/path.hpp"
#include "chem/sparse_counts.hpp"
#include "chem/species.hpp"

#include <array>
#include <cstdint>
#include <limits>
#include <optional>
#include <span>
#include <string>
#include <vector>

// The world: homogeneous cells that store only conserved quantities, and the
// two primitives that change them (GAME_SPEC §4.2, §4.3). Cell state is private
// to the World; `transfer` and `transform` are the only ways to change it, and
// neither can create or destroy matter or energy.
namespace chem {

// One step of simulated time, in seconds, as the game takes it at 1x and faster (GAME_SPEC §3). (Stage 115) Slower,
// a step is the speed's share of it: the clock counts ticks, a sixtieth of a microsecond each, so a step of 1/60 s is
// a whole million of them and one at a millionth of the speed is one.
inline constexpr double STEP_SECONDS = 1.0 / 60.0;
inline constexpr int64_t STEP_TICKS = 1'000'000;
inline constexpr double TICKS_PER_SECOND = 6.0e7;
inline constexpr double ticks_seconds(int64_t ticks) { return static_cast<double>(ticks) / TICKS_PER_SECOND; }
// (Stage 909, GAME_SPEC §6) a front's age, s, so long that its profile is wider than any column: two layers exchange as
// their middles' law has them (a field's split halves; a column's edge loaded from a save made before the stage)
inline constexpr double SETTLED = 1e12;

struct CellId {
	int32_t index = -1;
	constexpr bool operator==(const CellId &) const = default;
};

struct EdgeId {
	int32_t index = -1;
	constexpr bool operator==(const EdgeId &) const = default;
};

// (GAME_SPEC §4.7, Stage 266) The step's parts, in the order the step runs them (Simulation::run_processes): each one
// moves what it moves through the primitives, and its ledger's entries name it (LedgerEntry::process). The first eight
// are StepFlows' rows (§13.6: what each moved, by edge); the circuit's legs are not booked there. None: an entry made
// outside a step's parts (a command's).
enum class Process : uint8_t { Reaction = 0, Heat = 1, Drain = 2, Settle = 3, Overflow = 4, Work = 5, Column = 6, Exchange = 7, Circuit = 8, None = 0xFF };
inline constexpr size_t PROCESSES = 8; // StepFlows' rows
inline constexpr size_t PROCESS_PARTS = 9; // every part that may be held off (CellMeta::off, Edge::off)
inline constexpr uint16_t process_bit(Process p) { return p == Process::None ? uint16_t{ 0 } : static_cast<uint16_t>(1u << static_cast<unsigned>(p)); }
inline constexpr uint16_t ALL_PROCESSES = (1u << PROCESS_PARTS) - 1u;
// each part's name, in the order of the enum (the trace's, the saves' and the tests')
inline constexpr const char *PROCESS_NAMES[PROCESS_PARTS] = { "reaction", "heat", "drain", "settle", "overflow", "work", "column", "exchange", "circuit" };
// (GAME_SPEC §4.7, Stage 270) The ideal limits a cell's rates are read at (CellMeta::ideal), one bit a limit: each a
// phenomenon at its limit, never a part held off. Transport: a grain's surface sets its pace, its transport none (the
// surface law alone). Barrier: a supersaturated solution nucleates its first crystal at once. Secondary: stirring breeds
// no crystals. Bubbling: the gas a cell's reactions make stirs nothing. Mixed (a column's top): its miscible layers one
// liquid. Diffusion (a column's top): nothing dissolved crosses between its layers, nor its sides, by diffusion.
// (Stage 386) Concentrations: a rate in solution goes with its concentrations, its activity factor 1 (no primary salt
// effect: the knob K6). (Stage 402) Kohlrausch: its liquid conducts at Kohlrausch's limit, each ion at its own limiting
// conductivity (no relaxation, no electrophoresis: the knob S5), in a circuit's current and the meter's reading alike.
// (Stage 428) Level (a column's top): one pressure down its column, its layers at its top's, no head over them (the knob V5)
// (Stage 444) Sedimentation (a column's top): no field pulls on what is dissolved nor on a mixture's liquids, each moving
// down its activity alone (the knob M9)
// (Stage 509) Sizes: a solid keeps one size, the mean of all its grains (the knob K7)
// (Stage 560) Parting: two liquids that do not mix part at once, whatever shook them (the knob M10)
// (Stage 605) Soap (a column's top): a soap in its water lowers no tension and holds no film between its drops (the knob M11)
// (Stage 697) Blended (a column's top): stirred, its layers mix as far as the work pays at once, in no time of their own
// (the knob M12; on, they blend over Grenville's time: GAME_SPEC §6 "Blending")
// (Stage 785) Osmosis (a column's top): no water crosses a membrane between its sides, held as a porous divider (the knob M13)
enum class Ideal : uint8_t { Transport = 0, Barrier = 1, Secondary = 2, Bubbling = 3, Mixed = 4, Diffusion = 5, Concentrations = 6, Kohlrausch = 7, Level = 8, Sedimentation = 9, Sizes = 10, Parting = 11, Soap = 12, Blended = 13, Osmosis = 14 };
inline constexpr size_t IDEALS = 15;
inline constexpr uint16_t ideal_bit(Ideal i) { return static_cast<uint16_t>(1u << static_cast<unsigned>(i)); }
inline constexpr uint16_t ALL_IDEALS = (1u << IDEALS) - 1u;
inline constexpr const char *IDEAL_NAMES[IDEALS] = { "transport", "barrier", "secondary", "bubbling", "mixed", "diffusion", "concentrations", "kohlrausch", "level", "sedimentation", "sizes", "parting", "soap", "blended", "osmosis" };

// (Stage 509, GAME_SPEC §9 Sizes) one size of a solid that has more than one in a cell: so many equal spheres, holding so
// much of it between them (quanta, a share of the cell's amount: no whole number)
struct Grade {
	int32_t species = -1;
	int64_t count = 0;
	double quanta = 0.0;
	bool operator==(const Grade &) const = default;
};

// A copy of one cell's state: plain data, for traces, tests and saves.
struct CellState {
	// quanta of each species of the table; those it holds alone are stored (Stage 525, chem/sparse_counts.hpp)
	SparseCounts amount;
	int64_t energy = 0; // quanta
	// How many particles each solid is in (GAME_SPEC §9): a powder's grains, a
	// crop of crystals. State, but not a conserved quantity: it changes by
	// nucleation and when a solid is used up, outside the two primitives. One
	// per species; empty in a state built by hand.
	SparseCounts particles = {};
	// (Stage 509) the sizes of its solids that have more than one: by species, each one's widest first; their counts sum to
	// its particles, their quanta to its amount (invariant X4). State as the particles are (chem/grades.hpp)
	std::vector<Grade> grades = {};
	bool operator==(const CellState &) const = default;
};

struct Snapshot {
	std::vector<CellState> cells;
	bool operator==(const Snapshot &) const = default;
};

// (Stage 94) a conduit's port at its vessel's top
inline constexpr double PORT_TOP = std::numeric_limits<double>::infinity();

// (Stage 513, GAME_SPEC §9 Sizes) what of a solid's grains this wide (m) goes, where its sizes do not go alike: a share of
// that size, read against its other sizes' (a liquid poured off settled grains takes the fines it still holds up)
struct SizeShare {
	int32_t species = -1;
	double size_m = 0.0, share = 0.0;
	bool operator==(const SizeShare &) const = default;
};

// A connection between two cells: what may pass, and how well it conducts heat.
// (Stage 1045, GAME_SPEC §7 "Reactions on an overlap") what a rated reaction of the two dissolved species a and b has reacted
// in a front between two layers since the front was made, mol/m^2, in the upper layer and in the lower
struct FrontUse {
	SpeciesId a, b;
	double upper = 0.0, lower = 0.0;
	bool operator==(const FrontUse &) const = default;
};

struct Edge {
	CellId a;
	CellId b;
	PhaseMask phases = PHASES_NONE;
	bool open = true; // false once disconnected (ids are never reused)
	double conductance = 0.0; // W/K (GAME_SPEC §5: UA); 0 conducts no heat
	// A drain (GAME_SPEC §6): each step, the liquid of `a` and what is
	// dissolved in it run down into `b` (a condenser's outlet over a beaker).
	bool drain = false;
	// A drain's rate (Stage 27: a pour): at most this volume of liquid a
	// second (m^3/s); below 0, all of it each step. With the liquid goes its
	// own share of `carried` of the cell's solids (Stage 31: what is suspended
	// in it; 1: all the solids are, as an upside-down vessel's). And solids
	// run by themselves, `solids_rate` of their own volume a second (m^3/s:
	// sediment over a lip), liquid or none.
	double rate = -1.0;
	double carried = 0.0;
	double solids_rate = 0.0;
	// (Stage 482, GAME_SPEC §6 A sediment's strata) what of each solid runs by
	// itself: its quanta here (a sediment's top stratum, its lower strata's
	// after it), by species index, of each at most what the cell holds; empty:
	// every solid at its share of all of it, as before
	std::vector<int64_t> solids_from = {};
	// (Stage 485, GAME_SPEC §6 Floating and banding) what of each solid goes
	// with its liquid, by species index, each its own share as `carried` is
	// every solid's (a cream leaves with the liquid it floats on, what lies on
	// the floor under it does not); empty: every solid at `carried`
	std::vector<double> carried_of = {};
	// (Stage 513) and of which sizes that is, for the solids named (empty: every
	// size alike)
	std::vector<SizeShare> carried_sizes = {};
	// Work done along it (GAME_SPEC §11, Stage 32: a stirrer's), W, from a to
	// b; below 0, from b to a. Energy that crosses whatever the two ends'
	// temperatures: it is not heat.
	double power = 0.0;
	// A column's (GAME_SPEC §6, Stage 47): joins a layer `a` to the one over it,
	// `b`, of one vessel. Anything may cross it, as the column moves it (its
	// gas rising, its solids sinking, its layers merging, splitting, and
	// passing heat and what is dissolved between them); never a gas path
	// (no gas tree, no sealing runs along it).
	bool column = false;
	// Gas exchanged by diffusion (GAME_SPEC §6, Stage 50: an open vessel's mouth): the area it passes through over
	// the length it diffuses along, m (the integral of dz / A(z) inverted); 0: none. Each gas crosses down its
	// mole fraction's difference at its own diffusion in air.
	double exchange = 0.0;
	// (Stage 111, GAME_SPEC §6) Gas exchanged by buoyancy: the volume a second that crosses each way (m^3/s, at the two
	// cells' mean temperature; a hot vessel's mouth to the room's air), in the same relaxation as the diffusion's; 0: none
	double convection = 0.0;
	// (Stage 721, GAME_SPEC §6; the user, 2026-12-22) where `damped_share` is under 1, the gases that cross by buoyancy
	// at all of it (-1: no more), every other at that share alone: a wet vessel's own gases beyond the room's air cross
	// at all of it, its air and its liquids' vapours as before (its gas held at their saturation, buoyancy would carry
	// them off faster than they evaporate, and its warm air with them: the 2026-12-01 rule's reason, kept)
	std::array<int32_t, 4> buoyant{ -1, -1, -1, -1 };
	double damped_share = 1.0;
	double convection_of(SpeciesId id) const {
		if (!(damped_share < 1.0)) {
			return convection;
		}
		for (const int32_t d : buoyant) {
			if (d == id.index) {
				return convection;
			}
		}
		return convection * damped_share;
	}
	// (Stage 89, GAME_SPEC §6, Flow between vessels) What holds back what crosses it: round pieces in series from a to b
	// (chem/conduit.hpp: a nozzle, a tube, a nozzle), its law from their geometry. With one, each end keeps its own
	// pressure and it is no gas path (a vessel open to the room only through it is sealed from the room); with none,
	// what crosses runs to one pressure at once, as before.
	Conduit conduit{};
	// (Stage 94, GAME_SPEC §6) where it meets each end's vessel: its port's height over that vessel's floor, m. At
	// PORT_TOP it meets it at its top, where a vessel gives its gas (a flask's neck); at 0, at its foot (a syringe's
	// nozzle). What stands at a port is what the vessel's column holds at that height, and the port's pressure is the
	// vessel's and the weight of the liquid over it. (Stage 79's two bits, foot or top, were these two heights.)
	double port_a = PORT_TOP, port_b = PORT_TOP;
	// Closed by a freeze of one of its ends (GAME_SPEC §4, Stage 61): it opens again as it was when both ends thaw.
	bool frozen = false;
	// (Stage 112, GAME_SPEC §6, Side by side) joins two layers of one vessel standing side by side, a left column's to a
	// right one's: what is dissolved and heat cross it where their heights overlap, and a difference of density across it
	// overturns sideways (Simulation::sideways); never a gas path, never a column's edge
	bool side = false;
	// (Stage 112) a side edge's gradient: how long the two layers it joins have faced each other, as two liquids met at a
	// sharp step would have, s (each species' profile across it an error function of variance 2 D age). (Stage 909) A
	// column's edge between two layers keeps its front's the same way (SETTLED: none to speak of, the middles' law)
	double age = 0.0;
	std::vector<FrontUse> front = {}; // (Stage 1045) a column's edge's: what has reacted in its front, as old as its age (none: nothing)
	// (Stage 95, GAME_SPEC §6, Tubes) A tube's own: a run between two neighbours of its row of cells, or the edge at
	// one of its ends to a vessel's cell (`b`; `port_b` the port's height over that vessel's floor). No gas path (it
	// carries a conduit of its bore for that: what crosses is the tube's law's, not that conduit's). -1: none.
	int32_t tube = -1;
	// (Stage 101, GAME_SPEC §13, A bell jar) A pump's (`pumps`): it sweeps `pump` m^3 a second of `a`'s gas at `a`'s
	// pressure into `b` (0: off), down to `pump_least` Pa, where what leaks back past its vanes is what it sweeps; its
	// work is the reservoir's along `pump_work` (an edge from a reservoir of work to `b`): the gas's isothermal
	// compression from `a`'s pressure to `b`'s over `pump_efficiency`, heat in `b`. An edge of no phase: what the pump moves
	// alone crosses it (gas), and it is no gas path (what is pumped is sealed from what it is pumped into).
	bool pumps = false;
	double pump = 0.0, pump_least = 0.0, pump_efficiency = 1.0;
	int32_t pump_work = -1;
	// (GAME_SPEC §4.7, Stage 266) the step's parts held off along it (process_bit), as a cell's (CellMeta::off): a part
	// held off moves nothing along it. 0: every part on
	uint16_t off = 0;
	// (GAME_SPEC §6, Stage 302: a burner's exhaust, the knob H10 off) a mouth's: the edge, from `a` to a colder cell, along
	// which a gas leaving `a` across it gives its heat first, cooled to that cell's temperature, as a counterflow would
	// leave it: the heat its enthalpy would carry over the colder cell's is conducted along that edge, hot to cold, and
	// the gas leaves with the rest. -1: none (a gas leaves at its cell's temperature)
	int32_t exhaust = -1;
	// (Stage 425, GAME_SPEC §11 "Deposits") a wall's face to a gas: `a` the wall's cell (a ring of a vessel's glass), `b`
	// the gas's; its mass-transfer coefficient times the face's area, m^3/s (h_m A; 0: none),
	// for a vapour of DEPOSIT_DIFFUSION, each vapour's own that times its deposit_share (chem/thermo.hpp; Stage 441). Each gas of a reaction that
	// deposits on walls (Kinetics::walls) crosses down its mole fraction's difference from its saturation over its solid
	// at the wall's temperature, made the wall's solid; the wall's deposit sublimes back where the gas is under it
	// (Simulation::deposit_on_walls). An edge of no phase: the gas it takes or gives alone crosses it, its change of
	// phase the wall's cell's
	double deposit = 0.0;
	// (Stage 514, GAME_SPEC §7 "A gas burner's flame") a gas burner's feed (`feeds`): `a` the gas main's cell, `b` the
	// flame's zone. `feed` mol a second of a's gas comes through it (0: its valve shut) and burns in b as it comes, with the
	// oxygen of the air across `feed_air` (an edge between b and the air's cell), which takes what it burned to
	// (Simulation::feed_flames). An edge of no phase: the gas it feeds alone crosses it
	bool feeds = false;
	double feed = 0.0;
	int32_t feed_air = -1;
	// (Stage 538, GAME_SPEC §11 "Soot") a wall in a flame: `a` the wall's cell (a ring of a vessel's glass), `b` a gas
	// burner's flame's zone; the carbon its flame lays on it as soot, mol/s (0: none), the lab's. It is made of the gas
	// the burner is fed (a reaction with no rate of its own, of one of the gas, to one solid), never more than that, and only while that
	// burns (Simulation::feed_flames). An edge of no phase: the soot alone crosses it
	double soot = 0.0;
	// (Stage 538) and where it burns off: `a` the wall's cell, `b` the gas its face meets; the share of its soot that burns
	// away a second as the wall is hot (0: none), the lab's, by a reaction with no rate of its own that takes the one solid
	// and gases to gases: what of the gas it needs drawn from `b`, what it makes given back, its heat the wall's
	// (Simulation::burn_soot). It may be a wall's face too (`deposit`)
	double burnt = 0.0;
	// (Stage 591, GAME_SPEC §6 "The wall") along one wall's glass: `a` and `b` two cells of the one wall (its wet and dry
	// walls), its split moved by the lab: the wall's own material crosses it, with what lies on the strip it moves (any
	// species, any phase). An edge of no phase: nothing else crosses it, and nothing crosses it in a step
	bool glass = false;
	// (Stage 900, GAME_SPEC §6 "A membrane between two vessels") a membrane's: `a` a cell of a vessel's column whose mouth
	// is a membrane set in another vessel's liquid (CellMeta::mouth on its top), `b` a cell of that other's column. Water
	// crosses by its chemical potential and what is dissolved by the membrane's terms, between the pair facing at the mouth
	// (Simulation::across_mouths), its gradient's age `age`. PHASES_LIQUID: never a gas path, never a column's or a side's
	bool membrane = false;
};

// (GAME_SPEC §4.8, Stage 267) What an edge is a link of, from its own fields: a drain's, a stirrer's work, a column's, a
// split vessel's side, a mouth's exchange, a conduit's, a tube's (its runs and its ends), a pump's. One edge may be several
// (a tube's run is a conduit's too). Heat is any edge's: the heat network takes every edge with a conductance
enum class LinkKind : uint8_t { Drain = 0, Work = 1, Column = 2, Side = 3, Mouth = 4, Conduit = 5, Tube = 6, Pump = 7, Wall = 8, Feed = 9, Soot = 10, Burnt = 11, Membrane = 12 };
inline constexpr size_t LINK_KINDS = 13; // (Stage 900: a membrane between two vessels)
inline constexpr uint16_t link_bit(LinkKind k) { return static_cast<uint16_t>(1u << static_cast<unsigned>(k)); }
inline constexpr const char *LINK_NAMES[LINK_KINDS] = { "drain", "work", "column", "side", "mouth", "conduit", "tube", "pump", "wall", "feed", "soot", "burnt", "membrane" };
inline uint16_t link_kinds(const Edge &e) {
	return static_cast<uint16_t>((e.drain ? link_bit(LinkKind::Drain) : 0) | (e.power != 0.0 ? link_bit(LinkKind::Work) : 0) | (e.column ? link_bit(LinkKind::Column) : 0) |
		(e.side ? link_bit(LinkKind::Side) : 0) | (e.exchange > 0.0 || e.convection > 0.0 ? link_bit(LinkKind::Mouth) : 0) | (e.conduit.count > 0 ? link_bit(LinkKind::Conduit) : 0) |
		(e.tube >= 0 ? link_bit(LinkKind::Tube) : 0) | (e.pumps ? link_bit(LinkKind::Pump) : 0) | (e.deposit > 0.0 ? link_bit(LinkKind::Wall) : 0) | (e.feeds ? link_bit(LinkKind::Feed) : 0) | (e.soot > 0.0 ? link_bit(LinkKind::Soot) : 0) | (e.burnt > 0.0 ? link_bit(LinkKind::Burnt) : 0) |
		(e.membrane ? link_bit(LinkKind::Membrane) : 0));
}

// (Stage 94) A column's heights (Stage 51): the height over its floor under which its inside holds a volume, and its
// cross-section at a height. By its shape (the inside's volume at heights a rise apart) where it has one; past its
// last point, as its last segment; a cylinder of its area where it has none (0 where it has no area either).
struct CellMeta;
double column_height(const CellMeta &meta, double volume);
double column_area(const CellMeta &meta, double height);
// (Stage 420, GAME_SPEC §6 Its field) a column's field `depth` metres under its liquid's surface, m/s^2, by its
// top's meta: its surface's where it has no gradient (exactly: standard gravity's own bits, unless set)
double field_at(const CellMeta &top, double depth);

// What a cell is, beside its state. A reservoir is an energy account at a
// fixed temperature (GAME_SPEC §4.2): it holds no matter, and its energy is
// what it has received (negative: what it has given).
//
// A cell of matter is elastic or rigid (GAME_SPEC §6). An elastic cell (a
// balloon, the open air) takes the volume its contents need, at one
// atmosphere. A rigid cell (a flask) has a fixed volume. Open, with a gas path
// to an elastic cell, gas leaves or enters it along its gas edges so that it
// is exactly full at one atmosphere. Sealed, with none (Stage 28), it holds
// what it holds, and its pressure follows (chem/thermo.hpp); cells sealed
// together share one pressure.
// (Stage 32, 79) A reservoir of work: so hot that what it gives or takes carries no entropy (the lab's mains). What
// crosses an edge to it is work, not heat (T1 holds heat alone), either way.
inline constexpr double WORK_KELVIN = 1.0e300;

// Stirred (Stage 49): of the work a stirrer's turning dissipates, this share raises the column's potential energy
// (Linden 1979: the mixing efficiency of stirred stratified fluids, at most 0.2 +- 0.05; Osborn 1980's 0.2;
// docs/DATA_SOURCES.md); a vessel's held-up solids too (Stage 316, the lab's zones)
inline constexpr double MIXING_EFFICIENCY = 0.2;
// (Stage 474, GAME_SPEC §6 "a profile keeps its field") A column's field moved by more than this share of itself (at its
// surface, or its gradient over FIELD_EPOCH_DEPTH) begins a new epoch of its profiles: the one before is held, fading,
// where it outweighs the one held already (its field times its age, up to FIELD_EPOCH_SECONDS, the one held faded over
// as long since). Design values
inline constexpr double FIELD_EPOCH = 0.01, FIELD_EPOCH_DEPTH = 0.1, FIELD_EPOCH_SECONDS = 1.0e6;

// (Stage 79, GAME_SPEC §6) A plunger in a rigid cell (or a column's top), overdamped: each step it moves at the speed
// its forces give, c v = F + (P - P_atm) A - f sgn v, outward positive, P its space's pressure after the move; held
// still while they are within its friction; between its stops. Its hand, held, pulls it toward `target`, with what
// force that takes up to `hand_most`; its work comes along `work`, an edge from a reservoir of work (the lab's mains).
struct Piston {
	double area = 0.0; // m^2: none while 0
	double friction = 0.0; // N
	double drag = 0.0; // N s/m (> 0)
	double least = 0.0, most = 0.0; // m^3: the cell's (a column's whole) volume at its stops
	bool held = false;
	double target = 0.0; // m^3: where its hand pulls it, held
	double hand_most = 0.0; // N
	double hand_speed = 0.0; // m/s: the fastest a hand moves it (0: as fast as its force takes it)
	EdgeId work;
	// the last step's, kept for what is read of it (not state the step reads): the hand's force outward (N) and the
	// pressure the plunger stood at (Pa) as its last move left them; how far it moved (m^3, outward), how far it went
	// either way (m^3) and the hand's work along its edge (J) over the step's moves (W1)
	double force = 0.0, pressure = 0.0, moved = 0.0, travel = 0.0, worked = 0.0;
	bool operator==(const Piston &) const = default;
};

// Pa: one standard atmosphere (GAME_SPEC §6): a room's pressure unless its world says another, and what the data
// that are measured at a pressure are measured at (a gas's diffusivity, the air's properties)
inline constexpr double P_ATMOSPHERE = 101325.0;

struct CellMeta {
	// (Stage 101, GAME_SPEC §6, The room's pressure) its world's room pressure, Pa: what an open cell stands at and what
	// a sealed cell's energy is reckoned from (E = U + P_room V). Set by the world for every cell.
	double room = P_ATMOSPHERE;
	bool reservoir = false;
	double reservoir_temperature = 0.0; // K
	bool rigid = false;
	double volume = 0.0; // m^3, of a rigid cell
	// How well the cell is stirred (GAME_SPEC §7): 1 at rest. It multiplies
	// the rates that transport limits (the surface law), never an equilibrium.
	double mixing = 1.0;
	// What a stirrer's turning dissipates in its liquid, W (GAME_SPEC §6, Stage
	// 49): a column's layers mix as far as it pays. Set by whoever turns it,
	// before each step; a rate the column reads, not state.
	double stirring = 0.0;
	// (Stage 697, GAME_SPEC §6 Blending) The length of what turns it, m (a stir bar's; Grenville's impeller diameter D):
	// 0, the column's own width (a vessel shaken whole). Set by whoever stirs, before each step; a rate the column reads.
	double stirrer = 0.0;
	// The speed what drains into the cell lands at, m/s (GAME_SPEC §6, Stage
	// 51): a stream's fall. A column's top takes it in as a jet: it carries
	// what it entrains of the layers under it up into the top. Set by whoever
	// pours, before each step; a rate the column reads, not state.
	double landing = 0.0;
	// (Stage 753, GAME_SPEC §6 Gas layers) A gas's layer, one cell with a profile by height (the user's rule of
	// 2026-12-19: never many cells). Set by whoever holds the vessel, before each step (rates, not state): the gases
	// that lie as a layer (`layer_species`, up to four; -1: no more), the height of its gas from its floor (its liquid's
	// surface, or its bottom) to its highest point (`gas_height`, m; 0: none, the cell mixed), its mouth's height over
	// that floor (`gas_mouth`, m: what its gas exchange reads its gas at) and how fast its layer is mixed into the rest
	// (`gas_mixing`, 1/s: a warm floor's convection, a hand, a stirrer). State: of those gases, `layered` mol lie as the
	// layer, at the end their weight takes them to (heavy: the floor; light: the top), `layer_age` s since they lay
	// (its edge's width sqrt(pi D age)), and `layer_seen` mol of them were there as the last exchange began
	std::array<int32_t, 4> layer_species{ -1, -1, -1, -1 };
	double gas_height = 0.0, gas_mouth = 0.0, gas_mixing = 0.0;
	double layered = 0.0, layer_age = 0.0, layer_seen = 0.0;
	// (Stage 420, GAME_SPEC §6 Its field) A column's acceleration down its depth, on its top: `field` at its liquid's
	// surface, m/s^2, and `field_gradient` its rise a metre deeper, 1/s^2 (a swing bucket's w^2 sin^2 theta). Set by
	// whoever holds the vessel, before each step; a rate the column reads, not state. Standard gravity until set.
	double field = STANDARD_GRAVITY;
	double field_gradient = 0.0;
	// A rigid cell with no gas path to an elastic cell (Stage 28): kept by the
	// world from its edges, not set (V3).
	bool sealed = false;
	// The vertical dimension (GAME_SPEC §6, Stage 47). A layer: a cell of a
	// vessel's column under its top, holding liquid (with what is dissolved in
	// it and its solids) and no gas of its own; elastic, never the root of a
	// gas path, and empty while the column is mixed. A column's top (the
	// vessel's own rigid cell): the volume of the whole vessel, of which its
	// own `volume` is what its layers leave; and the column's cross-section,
	// m^2, which its layers' thicknesses are their volumes over. Its shape
	// (Stage 51): the inside's volume, m^3, at heights 0, column_rise, 2
	// column_rise, ... over its floor (a conical flask narrows); none, a
	// cylinder of column_area.
	bool layer = false;
	// (Stage 88, GAME_SPEC §6, Liquids that give) A sealed vessel's layer stands at its vessel's pressure and takes the
	// volume it needs there (as an open vessel's stands at the room's). `pressed`: kept by the world with its top's
	// seal (V3). `over`: that pressure over the room's, Pa, and its `volume`, what it had taken of its vessel when the
	// vessel was last sized: the simulation's (Simulation::size_vessels). Its energy is E = U + P_atm V as a sealed
	// cell's; at its pressure what stands is its enthalpy, E + over * volume.
	// `cushion`: its share of the vessel's free volume (its gas's, or a void) as the vessel was last sized, m^3. Until
	// the next sizing the layer feels it as it grows: grown by dV it stands at (P_atm + over) (c / (c - dV))^(5/3),
	// stiffer than any gas's own compression either way, so its boiling takes no more room than its vessel has and the
	// work it books is on the second law's side. 0: none set, at its pressure whatever it takes (as it is sealed).
	bool pressed = false;
	double over = 0.0, cushion = 0.0;
	// (Stage 428, GAME_SPEC §6 "The head in a column") A layer's head: the weight of what stands over it in its column's
	// field, at its mean depth, over its area, Pa (its pressure is its top's and this). Kept by the simulation as each step
	// begins and before its settling, from its column (Simulation::weigh_heads); none with its column's Level held ideal (V5). What
	// its chemistry stands at: a gas's activity and each condensed species' potential (potential_over) read it, its
	// energy and its entropy do not (they stand at its top's pressure; the column's weight is gravity's, Stage 426).
	double head = 0.0;
	// (Stage 444, GAME_SPEC §6 "What is dissolved in a field") A column's top: the world's clock (World::ticks) when its column
	// was last mixed (stirred, poured into, a layer overturned): what each layer's profile is aged from (Simulation::profile).
	// Kept by the simulation; saved, not digested (the step reads none of it)
	int64_t mixed_ticks = 0;
	// (Stage 474, GAME_SPEC §6 "What is dissolved in a field": a profile keeps its field) A column's top: `field_since`, the
	// clock when its field last moved (by more than FIELD_EPOCH of itself: World::set_field), its profiles aged from that or
	// its mixing, whichever is later; `held_field` and `held_gradient`, the field its profiles formed in before (none: 0),
	// `held_age` how long they formed in it (s), `held_ticks` when they left it (they fade from there). Kept by
	// World::set_field; saved, not digested (the step reads none of it)
	int64_t field_since = 0, held_ticks = 0;
	double held_field = 0.0, held_gradient = 0.0, held_age = 0.0;
	// (Stage 560, GAME_SPEC §6 "Drops") A column's top: the drops of its emulsion, the layer that holds two liquids. `drop`:
	// their size as the stirring left them, m (nought: none, two liquids part at once); `drops`: their share of it then;
	// `grown`: their size where they pack and merge, m; `drops_sink`: they are the denser liquid's. State, kept by the
	// simulation (Simulation::stratify)
	double drop = 0.0, drops = 0.0, grown = 0.0;
	bool drops_sink = false;
	double column_volume = 0.0, column_area = 0.0;
	double column_rise = 0.0;
	std::vector<double> column_shape;
	// The world at its boundary (GAME_SPEC §4, Stage 61). Frozen: the cell takes part in no process (no reaction,
	// no settling, no column; its edges closed), its state standing as it is. Retired: everything it held has left
	// the world (World::retire); it is empty and frozen for good.
	bool frozen = false;
	bool retired = false;
	// (Stage 94, GAME_SPEC §6, heads) Its floor's height over the bench's datum, m (World::set_height): what a
	// liquid's fall between two vessels is reckoned from. Not derived from; no state.
	double height = 0.0;
	// (Stage 94) The reservoir of gravity's work (one a world, made when its first conduit is set; at WORK_KELVIN,
	// so what crosses to it is no heat): what a liquid gives up falling from one vessel's surface to another's, and
	// takes pushed up, crosses its edges (Z1).
	bool gravity = false;
	// (Stage 174, GAME_SPEC §6, The air between) A cell its liquid only passes through: the air between a pouring lip
	// or a tip and the vessel under it, where what has left is until it lands. What it holds as a step ends is the
	// flow of those steps, not a state of its own: the step's guide does not measure it (Simulation::changed).
	bool passing = false;
	// (Stage 264, GAME_SPEC §6 Overflow, §11 Over the brim) An open rigid cell's brim: what its liquid may stand over
	// its volume by its tension (a column's top: over its column's), m^3; set by whoever holds it before each step, a
	// rate's kind of setting, not state. And its own spill, where what is past both goes (its vessel's coat): -1, the
	// world's. (Stage 441) A wall's cell's too (no rigid one: what lies on its glass past its hold; its own vessel or
	// what it stands in its spill, a rigid cell spilling on in its turn)
	double brim = 0.0;
	int32_t spill_to = -1;
	// (Stage 768, GAME_SPEC §6 Overflow, §11 Boiling over) the room its boiling liquid's own vapour takes in it, m^3: its
	// liquid swells by it, and holds that much less under its volume and its brim; set by whoever holds it before each
	// step, a rate's kind of setting as its brim is
	double swell = 0.0;
	// (Stage 100, GAME_SPEC §6, Tubes: a liquid's end pulls) The reservoir of the surface's work (one a world, made with
	// its first tube; at WORK_KELVIN): what wetting the glass gives a liquid's end as it moves along a tube, and takes
	// back as the liquid draws off it, crosses its edges (Y1).
	bool surface = false;
	// (Stage 316, GAME_SPEC §6 Its weight) The reservoir of the stirrers' work (one a world, made with gravity's; at
	// WORK_KELVIN, the lab's mains to a stirrer): what a stirred column's potential energy rises by crosses from it to
	// gravity's, never out of the column's heat (a stirrer's work is not booked as heat, §20).
	bool stirs = false;
	// (Stage 79, GAME_SPEC §6) A piston: a syringe's plunger, moving the cell's volume (a column's whole) by the forces
	// on it, each step (Simulation::move_pistons). None while its area is 0.
	Piston piston;
	// (Stage 112, GAME_SPEC §6, Side by side) a layer of a vessel split into side-by-side columns: its column's share of
	// the vessel's cross-section (0: the whole, unsplit) and which side it stands on (0 left, 1 right, in the vessel's
	// own frame)
	double share = 0.0;
	uint8_t side = 0;
	bool held = false; // its sides held apart (whoever split it holds them: Stage 110's electrodes), else one again once alike
	// (Stage 112) a porous divider between its sides (thickness 0: none): no liquid runs across it (no lock exchange, no
	// stirring across), what is dissolved crosses its slab at D / formation, heat at its conductivity, each in series
	// with the liquid on either side
	struct Divider {
		double thickness = 0.0; // m
		double formation = 1.0; // its formation factor: a solution's conductivity over its own saturated with it
		double conductivity = 0.0; // W/m K, saturated
		// (Stage 785, GAME_SPEC §6 "A membrane") a membrane: water crosses it by its chemical potential's difference at
		// L_p, m/(s Pa) (0: a porous divider, liquid running across it as levels), the levels on either side free; what is
		// dissolved crosses its slab (thickness times formation) as through the porous divider's, but what is heavier than
		// `holds_above_g` (g/mol; 0: nothing held) is held back whole; `reflection` the share of a crossing solute's
		// osmotic pressure that drives water (Kedem and Katchalsky's sigma; a held one's is 1)
		double water_permeability = 0.0; // m/(s Pa)
		double holds_above_g = 0.0; // g/mol
		double reflection = 1.0;
		// (Stage 882, GAME_SPEC §6 "A membrane") solutes of its own: each crosses at its own permeability P_s, m/s (Kedem and
		// Katchalsky's omega R T: J_s = P_s dc), not by its D over the slab, is carried with the water's flow at 1 - its
		// reflection, and drives the water at its reflection; one not listed crosses as above
		struct Solute {
			int32_t species = -1;
			double reflection = 1.0, permeability = 0.0; // a share; m/s
			bool operator==(const Solute &) const = default;
		};
		std::vector<Solute> solutes{};
		const Solute *solute(int32_t species) const {
			for (const Solute &x : solutes) {
				if (x.species == species) {
					return &x;
				}
			}
			return nullptr;
		}
		bool membrane() const { return water_permeability > 0.0; }
		bool operator==(const Divider &) const = default;
	} divider;
	// (Stage 900, GAME_SPEC §6 "A membrane between two vessels") a column's top whose mouth is a membrane set in another
	// vessel's liquid (a thistle funnel's bell tied over, standing in a beaker): `into` that other's top (-1: none), the
	// mouth's height over its floor (m) and its area (m^2), and its membrane (785's and 882's terms). On the top, not the
	// layers (a layer's divider is a split vessel's: CL2); every cell of the one's column joined to every cell of the
	// other's by a membrane edge (Edge::membrane), the pair facing at the mouth crossing
	struct Mouth {
		int32_t into = -1;
		double height = 0.0, area = 0.0;
		Divider membrane{};
		bool operator==(const Mouth &) const = default;
	} mouth;
	// (Stage 95, GAME_SPEC §6, Tubes) A cell of a tube's row (World::tubes()[tube]): rigid, its `volume` the span of
	// the bore it fills (none while it holds nothing), sealed by the world's own rule (a run is no gas path). The
	// cells that hold something are the tube's slugs, in order along it. -1: no tube's.
	int32_t tube = -1;
	// (GAME_SPEC §4.7, Stage 266) the step's parts held off in it, one bit a part (process_bit): a part held off moves
	// nothing in it, nor along any edge it is an end of (K0); what each part's "nothing" is, §4.7. 0: every part on
	uint16_t off = 0;
	// (GAME_SPEC §4.7, Stage 270) the ideal limits its rates are read at, one bit a limit (ideal_bit); a layer grown
	// under a cell takes that cell's. 0: every phenomenon at its own rate
	uint16_t ideal = 0;
	bool operator==(const CellMeta &) const = default;
};

// (GAME_SPEC §4.9, Stage 268) What a cell is to the step's processes, from its own fields: a reservoir, or a cell of
// matter; rigid (a vessel's own cell, a tube's) or elastic (a balloon, the room's air: no reservoir, no layer); a
// column's layer; a column's head (it has a column's volume); a plunger's; a tube's; the air a pour passes through; a
// split layer's side; the world's own reservoirs (gravity's, the surface's). One cell may be several. Whether it is
// frozen or sealed is its state, not its role: a walk still asks
enum class CellRole : uint8_t { Reservoir = 0, Matter = 1, Rigid = 2, Elastic = 3, Layer = 4, Column = 5, Piston = 6, Tube = 7, Passing = 8, Split = 9, Own = 10 };
inline constexpr size_t CELL_ROLES = 11;
inline constexpr uint16_t role_bit(CellRole r) { return static_cast<uint16_t>(1u << static_cast<unsigned>(r)); }
inline constexpr const char *ROLE_NAMES[CELL_ROLES] = { "reservoir", "matter", "rigid", "elastic", "layer", "column", "piston", "tube", "passing", "split", "own" };
inline uint16_t cell_roles(const CellMeta &m) {
	return static_cast<uint16_t>((m.reservoir ? role_bit(CellRole::Reservoir) : role_bit(CellRole::Matter)) | (m.rigid ? role_bit(CellRole::Rigid) : 0) |
		(!m.reservoir && !m.rigid && !m.layer ? role_bit(CellRole::Elastic) : 0) | (m.layer ? role_bit(CellRole::Layer) : 0) |
		(m.column_volume > 0.0 ? role_bit(CellRole::Column) : 0) | (m.piston.area > 0.0 ? role_bit(CellRole::Piston) : 0) |
		(m.tube >= 0 ? role_bit(CellRole::Tube) : 0) | (m.passing ? role_bit(CellRole::Passing) : 0) | (m.share > 0.0 ? role_bit(CellRole::Split) : 0) |
		(m.gravity || m.surface || m.stirs ? role_bit(CellRole::Own) : 0));
}

// (Stage 95, GAME_SPEC §6, Tubes) A tube: a path, a bore and a row of cells along it from its end a to its end b,
// neighbours joined by runs, and at each end an edge to a vessel's cell at a port, or none (closed).
struct Tube {
	Path path;
	double bore = 0.0; // m
	std::vector<CellId> cells;
	std::vector<EdgeId> runs; // runs[i]: cells[i] to cells[i + 1]
	EdgeId end_a, end_b;
	bool off = false; // (Stage 97) taken off for good: its cells retired, the step passes it by
	bool gel = false; // (Stage 110, GAME_SPEC §6) a gel fills it: nothing flows along it, what is dissolved crosses it
	uint8_t side_a = 0, side_b = 0; // (Stage 139) the side of a split vessel each end stands in (0 left, 1 right)
	double section() const { return 0.25 * 3.14159265358979323846 * bore * bore; } // m^2
	double volume() const { return section() * path.length(); } // m^3
	bool operator==(const Tube &) const = default;
};

struct SpeciesAmount {
	SpeciesId species;
	Amount amount;
	bool operator==(const SpeciesAmount &) const = default;
};

// (Stage 110, GAME_SPEC §9 "Cells and circuits") the circuits of a world, set between steps (World::set_circuit). Terminals: each electrode's clip first (terminal
// i is electrode i's), then the lab's own (a meter's two). Elements join two terminals.
struct Circuit {
	struct Electrode {
		CellId cell; // the rod's cell: its metal and what is deposited on it
		CellId top; // the vessel it stands in (invalid: it stands in none)
		uint8_t side = 0; // its side of a split vessel
		int32_t material = -1; // its world's table's (SpeciesTable::electrodes().materials())
		double radius = 0.003, foot = 0.01, length = 0.12; // m; its foot over the vessel's floor
		bool operator==(const Electrode &) const = default;
	};
	struct Element {
		// (Stage 139) a supply: `a` its positive terminal, `b` its negative; it holds `volts` across them through its
		// output's `ohms` while its current is under `amps`, and holds that current past it (a bench supply's constant
		// voltage and constant current, the corner softened); what it gives is the mains' work
		// (Stage 140) a diode (an LED): from `a` (its anode) to `b`, Shockley's law behind its series `ohms`:
		// I = saturation (e^(V_j / (ideality kT/q)) - 1), V_j its junction's drop; what it takes goes to the room
		enum class Kind : uint8_t { Lead, Meter, Resistor, Supply, Diode };
		Kind kind = Kind::Lead;
		int32_t a = -1, b = -1; // terminals
		double ohms = 0.0;
		double volts = 0.0, amps = 0.0; // a supply's settings
		double saturation = 0.0, ideality = 0.0; // (Stage 140) a diode's saturation current (A) and its ideality
		bool operator==(const Element &) const = default;
	};
	std::vector<Electrode> electrodes;
	int32_t terminals = 0; // at least electrodes.size()
	std::vector<Element> elements;
	CellId room; // the reservoir the loads' heat goes to (and the electrodes' cells' heat edges' other end)
	CellId mains; // (Stage 139) the reservoir of work its supplies draw on (an edge from it to an electrode's cell)
	bool empty() const { return electrodes.empty(); }
	bool operator==(const Circuit &) const = default;
};


// (Stage 110, GAME_SPEC §4.3, §9 "Cells and circuits") One leg of a circuit's step (World::conduct). Alone a leg may
// carry charge from one cell to another; a whole circuit's legs leave every cell's charge as it was.
struct Leg {
	enum class Kind : uint8_t {
		// a half-reaction at an electrode: `metal` the changes in `a` (the electrode's cell: its solids), `liquid` the
		// changes in `b` (the liquid it touches), signed; `electrons` the electrons it took in through the metal (n
		// times its extent as a reduction; negative as it runs as an oxidation, giving them)
		Electrode,
		// ions moving from `a` to `b` (`metal` empty, `liquid` the amounts, each > 0)
		Migration,
		// energy alone from `a` to `b` (a reservoir's among them: the mains' work, the room's heat)
		Energy,
	};
	Kind kind = Kind::Energy;
	EdgeId edge;
	CellId a, b;
	std::vector<SpeciesAmount> metal = {}, liquid = {};
	int64_t electrons = 0;
	Energy energy; // every kind: the energy that went with it from `a` to `b` (signed)
	bool operator==(const Leg &) const = default;
};

// One call of a primitive, as it was applied (GAME_SPEC §4.3: the ledger).
struct LedgerEntry {
	// (Stage 88) Resize: a sealed vessel's cell `from` given a volume and a pressure over the room's, as the vessel was
	// sized (World::press_layer, World::resize_column_top): no matter and no energy, but what its state is read with from
	// there on (T1's replay)
	// (Stage 110) Conduct: one circuit's step, its legs (World::conduct); `edge`, `from`, `to` and `delta` unused
	enum class Kind : uint8_t { Transfer, Transform, Resize, Conduct };
	Kind kind = Kind::Transfer;
	EdgeId edge; // Transfer
	CellId from; // Transfer: the cell that gave; Transform: the cell
	CellId to; // Transfer: the cell that received
	// Transfer: what moved from -> to (each amount > 0).
	// Transform: the change of each species (signed: nu * extent).
	std::vector<SpeciesAmount> delta;
	Energy energy; // Transfer: the energy moved from -> to (signed)
	int64_t extent = 0; // Transform: the extent applied (delta = nu * extent)
	// (Stage 88) Transfer: its energy is work, not heat: what a sealed vessel's cell gives the one over it as it grows
	// against the vessel's pressure (World::work). No heat's direction is asked of it (T1); W2's.
	bool work = false;
	// (Stage 89) Transfer: a crossing between two vessels as the closure solved it, with the others of its step: down the
	// pressures the step ends at, not those a replay of the ledger reads at this entry (T1); F1's.
	bool crossing = false;
	// (Stage 116) Transfer: a conduction's heat, its network solved over the step: what its run of heat holds is the
	// maximum principle (no cell of the run ends past what its network and its reservoirs were as it began), not each
	// entry's direction between its cells as the replay comes to it (a flow through a cell across a difference too
	// small to see); T1's
	bool conducted = false;
	double volume = 0.0, over = 0.0, cushion = 0.0; // Resize: the cell's volume (m^3), its pressure over the room's (Pa) and its cushion (m^3) from here on
	std::vector<Leg> legs = {}; // (Stage 110) Conduct: the circuit's legs as applied
	// (Stage 266) the step's part that made it (World::own); Process::None outside a step's parts (K0's)
	Process process = Process::None;
};

// (Stage 110) One circuit's step as the simulation solved it (GAME_SPEC §9 "Cells and circuits"): each interface (an
// electrode's surface in a layer, for one couple) and each liquid segment between two cells, at the state the step
// found them in; currents in A, potentials in V; what each moved in whole quanta (electrons, a segment's charge)
struct Conducted {
	struct Interface {
		size_t electrode = 0;
		EdgeId edge; // its contact
		CellId metal, liquid;
		int32_t half = -1;
		double amps = 0.0; // anodic (an oxidation: the metal giving electrons) positive
		double eta = 0.0, e_eq = 0.0, i0 = 0.0, area = 0.0, ohms = 0.0; // e_eq on the hydrogen scale; i0 in A/m^2, area m^2; ohms: its access through the liquid
		double limit = __builtin_huge_val(), limit_a = __builtin_huge_val(); // its limiting currents, cathodic and anodic, A/m^2 (infinite: none; nought: that way blocked; Stage 139)
		double alpha_c = 0.5, alpha_a = 0.5, kelvin = 0.0; // its transfer coefficients, cathodic and anodic; its liquid's temperature
		int64_t electrons = 0; // taken in as applied (a reduction positive)
	};
	struct Segment {
		EdgeId edge;
		CellId a, b;
		double amps = 0.0, ohms = 0.0, emf = 0.0, drop = 0.0; // from a to b: (drop - emf) / ohms, drop = phi_a - phi_b
		int64_t charge = 0; // as applied, quanta of a unit charge from a to b
	};
	std::vector<Interface> interfaces;
	std::vector<Segment> segments;
	std::vector<double> volts; // each terminal's potential, V (one of each connected part at nought)
	double loads = 0.0; // J: what the leads and the meters took over the step (to the room)
	double supplied = 0.0; // (Stage 139) J: what the supplies gave the circuit over the step (the mains' work)
	CellId mains; // the reservoir that gave it
	int64_t room = 0; // quanta the room took: the balance
};

// (Stage 101) What a pump moved in a step, as the simulation reckoned it: along `edge` from `from` (at `from_pa`, `kelvin`;
// left at `left_pa` once its sweep was gone) to `to` (at `to_pa`, `to_kelvin`: Stage 269), the moles of gas it moved, the
// energy they carried and its work (quanta, along the pump's work edge to `to`)
struct Pumped {
	EdgeId edge;
	CellId from, to;
	double from_pa = 0.0, left_pa = 0.0, to_pa = 0.0, kelvin = 0.0, mol = 0.0, to_kelvin = 0.0;
	int64_t carried = 0, work = 0;
};

// (Stage 425) What a wall's face moved in a step, as the simulation reckoned it: along `edge` (its `a` the wall's cell,
// its `b` the gas's), of the gas `species` made or taken as the wall's `solid`, to the wall (`taken`) or back; the gas's
// fraction as the part began and as the face's relaxation left it, the gas's pressure and the wall's temperature its
// saturation was read at, the giver's temperature (its enthalpy carried at it) and the quanta moved
struct Deposited {
	EdgeId edge;
	SpeciesId species, solid;
	bool taken = true;
	double began = 0.0, ended = 0.0, pa = 0.0, wall_kelvin = 0.0, kelvin = 0.0;
	int64_t quanta = 0;
	bool held = false; // (Stage 441) the gas held at its fraction by its own liquid in its cell (Simulation::deposit_on_walls)
	int64_t had = 0; // (Stage 584) given back: what the wall held of its solid as it gave (its own settling may have made it this step)
	int32_t knot = -1; // (Stage 591) the knot of the face it crossed at (FaceKnots), -1: the face as one
};

// (Stage 591, GAME_SPEC §6 "The wall") A wall's face read along its height: each knot its share of the face's area and
// its glass's temperature there (the wall's profile, the lab's), and of each species lying on the wall, the share of
// the wall's amount of it that lies at each knot. A face with none is one, at its wall's temperature
struct FaceKnot {
	double share = 0.0, kelvin = 0.0;
};
struct FaceKnots {
	std::vector<FaceKnot> knots;
	std::vector<std::pair<int32_t, std::vector<double>>> lies; // species index -> a share a knot
	double lies_at(int32_t species, size_t knot) const {
		for (const auto &[s, shares] : lies) {
			if (s == species) {
				return knot < shares.size() ? shares[knot] : 0.0;
			}
		}
		return 0.0;
	}
};

// (Stage 514) What a burner's feed burned in a step, as the simulation reckoned it: along `edge` from the gas main to the
// flame's zone, `came` quanta of gas at the main's temperature; what it drew from the air and what it gave it, each at the
// air's; and the heat that left in the zone (quanta): all that its gas released, burnt to what came out
struct Burned {
	EdgeId edge;
	int64_t came = 0, heat = 0;
	double gas_kelvin = 0.0, air_kelvin = 0.0;
};

// (Stage 538) What burned off a wall in a step along its face (Edge::burnt), as the simulation reckoned it: how much of its
// solid (quanta), the temperature its oxygen came at and the wall's, at which what was made left
struct BurntOff {
	EdgeId edge;
	SpeciesId solid;
	int64_t quanta = 0;
	double gas_kelvin = 0.0, wall_kelvin = 0.0;
};

// One gas's exchange along an edge in a step (Stage 50), as the simulation reckoned it: from the cell where its mole
// fraction was the higher, the two fractions and the two cells' gas (mol) before it moved, and what moved (quanta).
struct Exchanged {
	EdgeId edge;
	CellId from, to;
	SpeciesId species;
	double x_from = 0.0, x_to = 0.0, gas_from = 0.0, gas_to = 0.0;
	int64_t moved = 0;
};

// One crossing of a conduit in a step (Stage 89), as the closure solved it: from the vessel at the higher pressure, the
// two pressures and the giver's temperature as the round ended, the mass that crossed and the energy with it, and what
// the conduit's law was asked: the rate it gave and the time it ran, a liquid's density or a gas's molar mass, its
// viscosity, a gas's heat capacities' ratio and the temperature they were read at.
struct Crossed {
	EdgeId edge;
	CellId from, to;
	double from_pa = 0.0, to_pa = 0.0, kelvin = 0.0, kg = 0.0, rate = 0.0, seconds = 0.0;
	int64_t energy = 0;
	bool liquid = false;
	double density = 0.0, viscosity = 0.0, gamma = 0.0, read_kelvin = 0.0; // (density: a gas's molar mass, kg/mol)
	// (Stage 94) `from_pa` and `to_pa` are the two ports' pressures, the weight over each counted and the weight of
	// what crosses over the rise between them taken off the giver's: what the law was asked. `at_pa`: the giver's own
	// pressure, its enthalpy's. `give`: what the rate took off its own drive (the levels it moved). `fall`: from the
	// giver's surface to the taker's, m, and `weight`, the quanta gravity gave the taker for it (Z1).
	// `drive`: a liquid's, Pa: from_pa less to_pa, kept as it was reckoned (the two are the room's pressure apart from
	// a difference that may be a millionth of a pascal).
	double at_pa = 0.0, give = 0.0, fall = 0.0, drive = 0.0;
	int64_t weight = 0;
	// (Stage 95) at a tube's end: the law asked was the tube's, over this stretch of it
	bool tube = false;
	Stretch stretch{};
};

// (Stage 95, GAME_SPEC §6, Tubes) One interface's move in a step, as the closure solved it: between the slug `a`
// (toward its tube's end a) and `b`, the two pressures, what each half's weight takes (`head_a`, `head_b`: at rest
// the interface stands at pa - head_a = pb + head_b) and what the move adds to each (`give_a`, `give_b`, Pa per
// m^3), the volume moved toward b, each side's stretch as the flow met it with its density and viscosity (none: 0),
// the work that crossed from a to b and what gravity gave each, quanta.
struct Slid {
	int32_t tube = -1;
	CellId a, b;
	double pa = 0.0, pb = 0.0, head_a = 0.0, head_b = 0.0, give_a = 0.0, give_b = 0.0, volume = 0.0;
	double seconds = 0.0; // the span it moved in (the step, or a part of it)
	Stretch stretch_a, stretch_b;
	double density_a = 0.0, viscosity_a = 0.0, density_b = 0.0, viscosity_b = 0.0;
	int64_t work = 0, weight_a = 0, weight_b = 0;
	// (Stage 100) what a liquid's end adds to the drive toward b, Pa (Young and Laplace's step, 4 sigma cos(theta) / D:
	// a's side of the interface stands that much under b's at rest; under nought toward a), and the work the surface
	// gave b for the move, quanta: the step times the volume moved (Y1)
	double pull = 0.0;
	int64_t surface = 0;
};

// (Stage 98, GAME_SPEC §6, Tubes: the lighter passing the heavier) What fell through a lighter slug under it in a
// tube's wide bore: into that slug's cell, its mass (kg), how far it fell (m, to that slug's lower end), and what
// gravity gave for it, quanta.
struct Fell {
	int32_t tube = -1;
	CellId cell;
	double kg = 0.0, fall = 0.0;
	int64_t weight = 0;
};

// (Stage 426, GAME_SPEC §6 Its weight) What a column's process moved, by its potential energy: as the process began
// (`before`, J) and as it ended (`after`), the quanta gravity gave for the difference (`weight`: negative, what it
// took), and each cell's share of it (`cells`, `shares`: they add to `weight`, each the way it goes). (Stage 444)
// `unweighed`, J: what its diffusion moved of it where M9 holds no field on what is dissolved (Ideal::Sedimentation):
// that matter weighs nothing in its ledger, and gravity gives the rest, before - after - unweighed. (Stage 508) `lift`,
// J/K: what its liquids, warmed by what moved (a solute's heat as it parts from its water), lifted of their own weight as
// they grew, over the column's temperature. `weight` is less by it, so the column's heat pays it; a real liquid under its
// weight has it back as the heat of its compression, which a layer's entropy, at its top's pressure, leaves out: T2 counts it.
struct Weighed {
	CellId top;
	double before = 0.0, after = 0.0, unweighed = 0.0, lift = 0.0;
	int64_t weight = 0;
	std::vector<CellId> cells;
	std::vector<int64_t> shares;
};

// (Stage 697, GAME_SPEC §6 Blending, for BL1) A stirred column's blending in a step: the stirring's power, W, the stirrer's
// length and the column's width, m, its liquid's density, kg/m^3; the time to blend to Grenville's homogeneity that they
// give, s; and the most of a whole exchange (the volume that makes two layers one) any of its interfaces took this step
struct Blended {
	CellId top;
	double watts = 0.0, stirrer = 0.0, width = 0.0, density = 0.0, seconds = 0.0, share = 0.0;
};

// One step as the invariants see it (chem/invariants.hpp).
// (Stage 909) a column link's front thickened by a parcel landing beside it: its age since, for FP1
struct Thickened {
	EdgeId edge;
	double age = 0.0;
};

// (Stage 1041, GAME_SPEC §18 CC1) what changed a column's count of layer cells (those under its top that hold anything):
// a pour landing, a new phase, two liquids parting, a merge (an overturn's or two alike), or, what CC1 forbids, a field's
// or a front's split
// (`Divided`: a vessel split by a partition, each layer sharing with the one beside it, Stage 112)
enum class LayeredBy : uint8_t { Pour, Phase, Parting, Merge, Divided, Field, Front };
// a column's count of layer cells, `top` its top, before and after what changed it
struct Layered {
	CellId top;
	int32_t cells_before = 0, cells_after = 0;
	LayeredBy why = LayeredBy::Pour;
};

struct StepTrace {
	uint64_t step = 0;
	Snapshot before;
	Snapshot after;
	std::vector<LedgerEntry> ledger;
	std::vector<Edge> edges; // the topology during the step
	std::vector<CellMeta> meta; // one per cell
	// (Stage 79) each cell's volume at the step's start where a piston moved one in the step (none: as `meta`): its
	// state before is read with it
	std::vector<double> volume_before;
	// (Stage 88) and each cell's pressure over the room's at the step's start, where a sealed vessel was sized in the
	// step (its layers' `over`; none: as `meta`)
	std::vector<double> over_before, cushion_before;
	bool thermal = false; // the world has temperatures: the thermal invariants apply
	// One per cell, set by the simulation: nonzero when a rigid cell was left
	// under-full this step, because the cell it draws from held no more gas,
	// or because a fast reaction in it consumed gas faster than eight fillings
	// a step (a partial vacuum, which the demo's subset does not model).
	std::vector<uint8_t> starved;
	// set by the simulation: every gas exchanged along an edge this step (Stage 50), for E1
	std::vector<Exchanged> exchanged;
	// set by the simulation: every crossing of a conduit this step (Stage 89), for F1; and the step's seconds
	std::vector<Crossed> crossed;
	double seconds = 0.0;
	std::vector<Tube> tubes; // (Stage 95) the world's tubes during the step, for V4
	std::vector<Slid> slid; // (Stage 95) set by the simulation: every interface's move this step, for F1 and Z1
	std::vector<Fell> fell; // (Stage 98) and what fell through a lighter slug, for Z1
	std::vector<Weighed> weighed; // (Stage 426) and each column's weight, for Z1
	std::vector<Blended> blended; // (Stage 697) and each stirred column's blending, for BL1
	std::vector<double> ages_before; // (Stage 909) every edge's front's age as the step began, for FP1
	std::vector<Thickened> thickened; // (Stage 909) and each front a landing thickened, for FP1
	std::vector<Layered> layered; // (Stage 1041) and each change of a column's count of layer cells, for CC1
	bool layers_traced = false; // (Stage 1041) set by the simulation, whose step records `layered`: CC1 holds it to them
	int64_t ticks = 0; // (Stage 444) the world's clock as the step ends, for SD2
	std::vector<Pumped> pumped; // (Stage 101) and what each pump moved, for U1
	std::vector<Conducted> conducted; // (Stage 110) and each circuit as it was solved, for J1 to J4
	std::vector<Deposited> deposited; // (Stage 425) and what each wall's face moved, for WD1
	std::vector<Burned> burned; // (Stage 514) and what each burner's feed burned, for BF1
	std::vector<BurntOff> burnt_off; // (Stage 538) and what burned off each wall, for BF2
	// (Stage 615) and each cell whose heat the heat solve took as a source over the step (a flame's zone, a burner's feed,
	// a reaction far from its balance), with that heat (J): for T1, which takes its network's extremes with and without it
	std::vector<std::pair<int32_t, double>> sourced;
	// (Stage 692) and the heat the solve took for each wall's faces' vapour, which the Exchange moves after it (J into each
	// cell), and where each such vapour stood (its dew point, by the cell it met, K): T1 takes each such cell's end with its
	// heat, against its network's extremes with those
	std::vector<std::pair<int32_t, double>> vapour_heat, dew;
};

// Why a call changed nothing.
enum class Refusal : int32_t {
	None = 0,
	UnknownCell,
	UnknownEdge, // no such edge, or it was disconnected
	NotOnEdge, // the giving cell is not an end of the edge
	UnknownSpecies,
	PhaseNotAllowed, // the edge does not let this species' phase through
	NegativeAmount,
	Insufficient, // the cell does not hold that much
	Overflow, // the result does not fit the integer range
	ForeignReaction, // a reaction of another species table
	MidStep, // the topology changes at a step boundary only
	SameCell, // an edge joins two different cells
	Reservoir, // a reservoir holds energy, never matter
	BadValue, // a number that is negative or not finite, or a particle count for what is not a solid
	Wall, // a vessel's own material does not move
	WouldSeal, // a rigid cell would be sealed while not full at the room's pressure (a starved one)
	Unbalanced, // (Stage 110) an electrode's leg not balanced in its elements or its electrons, or electrons that do not cancel
	Charged, // (Stage 110) a circuit's legs that would leave a cell charged
};
const char *refusal_text(Refusal r);

// The rigid cells that have no path, along open edges that let gas through,
// to an elastic cell of matter: the sealed ones (GAME_SPEC §6, V3).
std::vector<CellId> sealed_cells(std::span<const CellMeta> meta, std::span<const Edge> edges);
// (Stage 88) The layers that stand at a sealed vessel's pressure: those whose column's top is sealed (V3).
std::vector<CellId> pressed_cells(std::span<const CellMeta> meta, std::span<const Edge> edges);

class World {
public:
	// The world's initial conditions. Matter and energy enter a world here and
	// nowhere else.
	class Builder {
	public:
		explicit Builder(const SpeciesTable &table);
		CellId add_cell(std::string name); // elastic
		// a cell of fixed volume, in m^3
		CellId add_rigid_cell(std::string name, double volume);
		// an energy account at a fixed temperature (K); makes the world thermal
		CellId add_reservoir(std::string name, double temperature);
		EdgeId add_edge(CellId a, CellId b, PhaseMask phases, double conductance = 0.0);
		// a liquid edge down which `from`'s liquid runs into `to` each step
		EdgeId add_drain(CellId from, CellId to);
		// The vertical dimension (Stage 47): a layer cell (elastic, empty); and
		// a column's edge from a layer to the cell over it. The column's top is
		// the rigid cell at its head: its whole volume and its cross-section.
		CellId add_layer_cell(std::string name);
		EdgeId add_column_edge(CellId lower, CellId upper);
		// (Stage 112) a layer on a side of a split vessel (CellMeta::share, side, held), and a side edge between two
		// layers beside each other (any missing between a split vessel's sides are added as its first step starts)
		Builder &set_side(CellId layer, double share, uint8_t side, bool held = false);
		Builder &set_divider(CellId layer, const CellMeta::Divider &divider);
		Builder &set_mouth(CellId top, const CellMeta::Mouth &mouth); // (Stage 900) as World::set_mouth keeps it (a save's: L3 holds it)
		EdgeId add_side_edge(CellId a, CellId b);
		Builder &set_column(CellId top, double area, double whole = 0.0); // whole: the vessel's volume (0: its own now)
		// (Stage 88) a sealed vessel's layer as it stood (a save's): its pressure over the room's and what it had taken
		// of its vessel; kept only where its column's top is sealed
		Builder &set_layer_pressure(CellId layer, double over, double volume, double cushion);
		// a column's shape (Stage 51): the inside's volume (m^3) at heights 0, rise, 2 rise, ... (m) over its floor
		Builder &set_column_shape(CellId top, double rise, std::vector<double> volumes);
		// an edge exactly as given: closed, a drain, any conductance (for a saved world)
		EdgeId add_edge_as(const Edge &edge);
		// Where what overflows goes (GAME_SPEC §6): an elastic cell. With one,
		// a rigid cell that holds more liquid than fits spills the excess into it.
		Builder &set_spill(CellId cell);
		// (Stage 132) a saved world, mid-run: an open rigid cell may hold more than fits where there is a spill (a
		// vessel stood in a full bath between the command and the step whose overflow spills the excess). A new
		// world's cells hold what fits.
		Builder &set_saved() {
			saved_ = true;
			return *this;
		}
		Builder &set_mixing(CellId cell, double mixing);
		// a cell frozen, or retired (Stage 61: a save's)
		Builder &set_boundary(CellId cell, bool frozen, bool retired);
		Builder &set_off(CellId cell, uint16_t off); // (Stage 266: the step's parts held off in it, CellMeta::off)
		Builder &set_head(CellId layer, double pa); // (Stage 428: a save's layer's head, CellMeta::head)
		Builder &set_drops(CellId top, double drop, double share, double grown, bool sink); // (Stage 560: CellMeta::drop)
		Builder &set_mixed(CellId top, int64_t ticks); // (Stage 444: a save's column's mixing, CellMeta::mixed_ticks)
		// (Stage 474: a save's column's field history: the field it is in, CellMeta::field_since and its held field)
		Builder &set_held(CellId top, double now, double now_gradient, int64_t field_since, double field, double gradient, double age, int64_t ticks);
		Builder &set_ideal(CellId cell, uint16_t ideal); // (Stage 270: the ideal limits its rates are read at, CellMeta::ideal)
		// (Stage 753: a save's gas layer, as its world held it: its gases, its gas's height, its mouth's, its mixing, and what
		// lay as it, its age and what was seen, CellMeta::layer_species to layer_seen)
		Builder &set_gas_layer(CellId cell, const std::array<int32_t, 4> &species, double height, double mouth, double mixing, double layered, double age, double seen);
		// (Stage 94) a reservoir marked gravity's (a saved world's), and a cell's floor's height, m
		Builder &set_gravity(CellId cell);
		Builder &set_passing(CellId cell); // (Stage 174) a cell its liquid only passes through (a saved world's)
		Builder &set_spill_to(CellId cell, CellId to); // (Stage 264) a cell's own spill (a saved world's)
		Builder &set_surface(CellId cell); // (Stage 100) a reservoir marked the surface's (a saved world's)
		Builder &set_stirs(CellId cell); // (Stage 316) a reservoir marked the stirrers' work (a saved world's)
		// (Stage 101, GAME_SPEC §6, The room's pressure) the world's room pressure, Pa (refused at build unless from 1 kPa
		// to 1 MPa); one atmosphere unless set
		Builder &set_room_pressure(double pascal);
		// (Stage 98) a rigid cell that is a saved tube's (adopt_tube makes the tube of it again): its volume is its span
		// as it was saved, none where it holds nothing, and a slug of liquid under pressure in less than it takes
		// unpressed: not asked to be above nought, nor that its liquids fit
		Builder &set_slug(CellId cell);
		Builder &set_height(CellId cell, double metres);
		// the step the world resumes at (a saved world)
		Builder &set_step(uint64_t step);
		// (Stage 115) and its clock, in ticks (TICK_SECONDS); unset: its step's whole sixtieths of a second
		Builder &set_ticks(int64_t ticks);
		// a retired formula unit (Stage 63: `SpeciesDef::retired`) is set as its ions, each adding its share
		Builder &set_amount(CellId cell, SpeciesId species, Amount amount);
		Builder &set_energy(CellId cell, Energy energy);
		// how many particles a solid is in (default: one lump)
		Builder &set_particles(CellId cell, SpeciesId species, int64_t count);
		// (Stage 509) its sizes, where it has more than one (a saved world's; its particles and amount set too)
		Builder &set_grades(CellId cell, std::vector<Grade> grades);
		// The cell's energy is the enthalpy of its amounts at this temperature
		// (K), to the nearest quantum; makes the world thermal. Overrides
		// set_energy for the cell.
		Builder &set_temperature(CellId cell, double temperature);
		// Refuses (nullopt, the reason in *why): an unknown cell or species, a
		// negative amount, an edge from a cell to itself, a conductance that is
		// negative or not finite, matter in a reservoir, a temperature that is
		// not positive and finite or set in a cell that cannot have one (a
		// species without thermodynamic data, no heat capacity), totals that
		// do not fit the integer range, a cell whose charge is not nought (Stage 63). In a thermal world every cell must
		// have a temperature, and a cell with a dissolved species a liquid. A
		// particle count for a species that is not a solid, or less than one
		// for a solid that is there. A rigid cell: a volume that is not positive and
		// finite, a condensed species of unknown molar volume, contents that do
		// not fit. A rigid cell with no gas path to an elastic cell is sealed.
		std::optional<World> build(std::string *why = nullptr) const;

	private:
		struct Set {
			CellId cell;
			SpeciesId species;
			Amount amount;
			bool add = false; // a retired formula unit's ions add to what is there (Stage 63)
		};
		struct SetEnergy {
			CellId cell;
			Energy energy;
		};
		struct SetTemperature {
			CellId cell;
			double temperature;
		};
		const SpeciesTable *table_;
		std::vector<std::string> names_;
		std::vector<CellMeta> meta_;
		std::vector<SetTemperature> temperatures_;
		std::vector<Set> particles_; // amount: the count
		std::vector<std::pair<CellId, std::vector<Grade>>> grades_;
		CellId spill_;
		bool saved_ = false;
		uint64_t step_ = 0;
		int64_t ticks_ = -1;
		std::vector<Edge> edges_;
		std::vector<Set> amounts_;
		std::vector<SetEnergy> energies_;
		std::vector<int32_t> slugs_; // (Stage 98)
		double room_ = P_ATMOSPHERE; // (Stage 101)
	};

	const SpeciesTable &species() const { return *table_; }
	// (Stage 362, GAME_SPEC §13.19 "Model knobs") the world read by another table of the same species (one of its
	// model's variants, SpeciesTable::idealised): every cell touched, so what was kept of a state by its revision is
	// worked out again. Refused (false) for a table of another count of species
	bool set_species(const SpeciesTable &table);
	int cell_count() const { return static_cast<int>(cells_.size()); }
	const std::string &cell_name(CellId cell) const { return names_[static_cast<size_t>(cell.index)]; }
	Amount amount(CellId cell, SpeciesId species) const;
	Energy energy(CellId cell) const;
	int64_t particles(CellId cell, SpeciesId species) const;
	const CellMeta &meta(CellId cell) const { return meta_[static_cast<size_t>(cell.index)]; }
	// (Stage 101) its room's pressure, Pa; and the record of a cell open to its room (what a function of a state is given
	// for "as an open cell")
	double room_pressure() const { return open_.room; }
	const CellMeta &open_meta() const { return open_; }
	// true when the world has temperatures (a reservoir, or a temperature set when built)
	bool thermal() const { return thermal_; }
	// The cell's temperature in K: a reservoir's fixed one, else derived from
	// its state (chem/thermo.hpp). false when it has none.
	bool temperature(CellId cell, double &kelvin) const;
	std::span<const Edge> edges() const { return edges_; }
	// (GAME_SPEC §4.8, Stage 267) the edges of one kind, in index order: each that is of it now (a value set to nought
	// takes it off); and each cell's own edges, in index order
	std::span<const int32_t> links(LinkKind kind) const { return links_[static_cast<size_t>(kind)]; }
	std::span<const int32_t> edges_of(CellId cell) const {
		return cell.index >= 0 && static_cast<size_t>(cell.index) < adjacent_.size() ? std::span<const int32_t>(adjacent_[static_cast<size_t>(cell.index)]) : std::span<const int32_t>();
	}
	// the kinds an edge is listed under (its own fields', link_kinds)
	uint16_t listed_kinds(EdgeId edge) const { return edge.index >= 0 && static_cast<size_t>(edge.index) < kinds_.size() ? kinds_[static_cast<size_t>(edge.index)] : uint16_t{ 0 }; }
	// (Stage 267) the lists made again from the edges alone, as a build makes them; true where they are what the world
	// kept (the tests')
	bool links_kept() const;
	// (GAME_SPEC §4.9, Stage 268) the cells of one role, in index order (cell_roles: each that is of it now), and the
	// roles a cell is listed under
	std::span<const int32_t> cells_of(CellRole role) const { return cast_[static_cast<size_t>(role)]; }
	uint16_t listed_roles(CellId cell) const { return cell.index >= 0 && static_cast<size_t>(cell.index) < roles_.size() ? roles_[static_cast<size_t>(cell.index)] : uint16_t{ 0 }; }
	// (Stage 268) the role lists made again from the cells alone; true where they are what the world kept
	bool roles_kept() const;
	// (GAME_SPEC §4.8, Stage 267) a circuit's elements as links of the graph: each joins two nodes, a cell (an
	// electrode's rod, by its terminal) or a junction (a terminal that is no electrode's: node cell_count() + its index)
	struct CircuitLink {
		int32_t element = -1;
		int32_t a = -1, b = -1; // nodes
	};
	std::vector<CircuitLink> circuit_links() const;
	// the cells joined to `cell` by open edges and by the circuit's elements, `cell` among them, in index order: what
	// one part of the bench is (the redesign's islands). A reservoir is reached and goes no further (the room's air
	// bounds each vessel, it does not join them)
	std::vector<CellId> joined(CellId cell) const;
	Snapshot snapshot() const { return Snapshot{ cells_ }; }
	// true when a primitive has been applied since the last step closed
	bool mid_step() const { return stepping(); }
	// A step in progress since before the world was saved (Stage 69): its primitives were applied, their ledger was
	// not kept. Until the step closes the world refuses what it refuses mid-step, as the world that was saved did
	// (a loaded lab continues exactly as it would have, D2).
	void resume_step();
	// changes whenever an edge is added, opened or closed (what is cached per topology is keyed on it)
	uint64_t topology_version() const { return topology_version_; }
	// one cell's state, to read (the processes derive temperatures from it)
	const CellState &snapshot_cell(CellId cell) const {
		// (Stage 1280) a cell this world has not got is a fault in the caller, not a cell of rubbish: an unset CellId
		// is -1, and static_cast<size_t>(-1) reads off the front of the vector -- rubbish on one machine and SIGSEGV on
		// another, which is how a save from before a cell existed crashed a Linux runner and passed on a Mac. A debug
		// build says so at once, where the fault is, instead of leaving it to whichever machine faults.
		CHEM_ASSERT(cell.index >= 0 && static_cast<size_t>(cell.index) < cells_.size(), "a cell the world has not got");
		return cells_[static_cast<size_t>(cell.index)];
	}
	// (Stage 75) A cell's revision: a number that changes whenever its state or its meta does, drawn from one counter
	// for every world of the process, so the same number is the same state and meta in a world and in its copies.
	// What is derived from a cell (its thermal state, its rest) is kept by it. Not state: not saved, not digested.
	uint64_t revision(CellId cell) const { return revision_[static_cast<size_t>(cell.index)]; }
	// the same for what it holds alone: unchanged where only energy moved (conduction, work), so what is derived from
	// its matter alone (its formation enthalpy, its heat capacity) is kept across them
	uint64_t matter_revision(CellId cell) const { return matter_revision_[static_cast<size_t>(cell.index)]; }
	uint64_t step() const { return step_; }
	// (Stage 115, GAME_SPEC §3) the clock: the time since the world began, in ticks of TICK_SECONDS, each step adding
	// its own length (`Simulation::step_ticks`)
	int64_t ticks() const { return ticks_; }
	void add_ticks(int64_t ticks) { ticks_ += ticks; }
	// where what overflows goes, or an invalid id
	CellId spill() const { return spill_; }

	// Primitive 1. Moves `amounts` and `energy` from `from` to the other end of
	// `edge`: one cell loses exactly what the other gains. `energy` may be
	// negative (heat flowing toward `from`). Refused, with the state untouched,
	// unless the edge is open and joins `from`, every species' phase may pass,
	// `from` holds every amount, and nothing overflows. Matter moves without charge (Stage 63, GAME_SPEC §10): where
	// the ions asked for carry a net charge, the fewest quanta of them are left behind (`neutral_part`), so a cell
	// that was neutral stays so.
	// (Stage 513) `sizes`: of which of a solid's sizes its amount is, each by its share, the nearest one's (none of it
	// named: every size alike); where those named run out, of the rest.
	Refusal transfer(EdgeId edge, CellId from, std::span<const SpeciesAmount> amounts, Energy energy, std::span<const SizeShare> sizes = {});

	// Primitive 2. Applies amount += nu * extent to every species of a balanced
	// reaction inside one cell, energy unchanged. A negative extent runs it
	// backwards. Refused, with the state untouched, unless the cell holds what
	// is consumed and nothing overflows.
	Refusal transform(CellId cell, const Reaction &reaction, int64_t extent);
	// (Stage 158, GAME_SPEC §4.3, §8: a cell settled by its solve) Primitive 2 for several reactions at once: the change
	// of each species inside one cell given whole (`delta`, signed), energy unchanged, as a solve of the cell's
	// equilibrium leaves it. Refused, with the state untouched, unless it keeps every element and the charge (what any
	// combination of balanced reactions keeps, and nothing else does), leaves no amount under nought and nothing
	// overflows. One ledger entry: a Transform of no one reaction (its extent 0).
	Refusal settle(CellId cell, std::span<const SpeciesAmount> delta);

	// Primitive 3 (Stage 110, GAME_SPEC §4.3). One circuit's current over a step, applied at once: its legs. Refused,
	// with the state untouched, unless each leg runs along an open edge between its two cells (an electrode's between
	// its electrode's cell and its liquid's), each electrode leg is balanced in every element with the charge of its
	// electrons, each migration moves only dissolved species and nothing negative, the electrons cancel over the
	// legs, every cell's charge is the same after the legs as before, no cell is left holding less than nought,
	// matter neither enters nor leaves a reservoir, and nothing overflows. One ledger entry of kind Conduct.
	Refusal conduct(std::span<const Leg> legs);

	// The topology changes between steps only (GAME_SPEC §4.5, step 1), except
	// that an edge may be added at any time: a step's trace holds the edges as
	// they are at its end, and one added during it is among them.
	Refusal connect(CellId a, CellId b, PhaseMask phases, EdgeId *made = nullptr, double conductance = 0.0);
	// (Stage 780) an edge made with its conduit and its feet at once (as `set_conduit` sets them), so it is never a
	// gas path, not for a step: a sealed vessel given a nozzle or a pinhole to the room stays sealed, at its own
	// pressure. Refused as `connect` and as `set_conduit` (BadValue, WouldSeal); refused, it is made shut
	Refusal connect(CellId a, CellId b, PhaseMask phases, const Conduit &conduit, uint8_t foot, EdgeId *made = nullptr, double conductance = 0.0);
	Refusal connect_drain(CellId from, CellId to, EdgeId *made = nullptr);
	// A column grows (GAME_SPEC §6, Stage 47): a layer cell added under `lower` (the column's bottom: its top, or its
	// last layer), empty, joined to it by a column's edge; between steps only, never inside a step's processes (a
	// world's cells are its build's and these). The new cell's id, or an invalid one with the refusal in *why.
	CellId add_layer_under(CellId lower, Refusal *why = nullptr);
	// (Stage 112) two layers of one vessel joined side by side (Edge::side), and a layer's column's share of the
	// cross-section and its side (CellMeta::share, side); between steps
	Refusal connect_side(CellId a, CellId b, EdgeId *made = nullptr);
	Refusal set_side(CellId layer, double share, uint8_t side, bool held = false);
	// (Stage 112) a side's column closed off its vessel once it is empty: the edge from `head` (the layer under the
	// top) to the top and every side edge of its layers closed. Refused while any of them holds anything.
	Refusal unsplit(CellId head);
	Refusal set_divider(CellId layer, const CellMeta::Divider &divider); // (Stage 112) a split vessel's layer's
	Refusal set_age(EdgeId edge, double age, std::vector<FrontUse> front = {}); // (Stage 112) a side edge's gradient's age, s, at any time (no topology); (Stage 110) a tube's run's or a port's; (Stage 900) a membrane's; (Stage 909) a column's; (Stage 1045) and what has reacted in its front, none where none is given
	Refusal use_front(EdgeId edge, const FrontUse &use); // (Stage 1045) so much more has reacted in its front
	// (Stage 900, GAME_SPEC §6 "A membrane between two vessels") a column's top's mouth a membrane in another column's
	// liquid (CellMeta::mouth): refused for one top twice, either not a vessel's column's top, either split or frozen, the
	// other's mouth into this one, a mouth tied elsewhere already, a height outside the other's column, an area not above
	// nought or a membrane none (no L_p) or not valid; a membrane edge from a cell of the one's column (`a`) to one of the
	// other's (`b`); and the mouth untied: its membrane edges closed, its mouth none. Between steps
	Refusal set_mouth(CellId inner_top, CellId outer_top, double height, double area, const CellMeta::Divider &membrane);
	Refusal connect_mouth(CellId a, CellId b, EdgeId *made = nullptr);
	Refusal untie_mouth(CellId inner_top);
	// The world open at its boundary (GAME_SPEC §4, Stage 61), between steps only (refused mid-step, as a
	// connection is): a cell added, empty, of a meta's kind (a supply taken out: Supplies are no part of the
	// world); matter and energy brought into an empty cell from outside, its state whole (the ledger counts it:
	// C9); everything a cell holds sent out of the world, its edges closed, the cell retired (*left: what left);
	// and a cell frozen (its edges closed; it takes part in no process) or thawed (its edges open again as they
	// were, where the other end is not frozen).
	CellId add_cell(const std::string &name, const CellMeta &meta, Refusal *why = nullptr);
	Refusal supply(CellId cell, const CellState &state);
	Refusal retire(CellId cell, CellState *left = nullptr);
	Refusal freeze(CellId cell, bool on);
	// A drain's rate (m^3 of liquid a second; below 0, all of it), the share
	// of the cell's solids that goes with its liquid (0 to 1), and the solids
	// that run by themselves (m^3 of their own volume a second) (GAME_SPEC §6,
	// Stage 27: a pour; Stage 31). Between steps.
	Refusal set_drain(EdgeId edge, double rate, double carried, double solids_rate = 0.0);
	// (Stage 482) and what of each solid runs by itself (Edge::solids_from: by
	// species index; empty, none given). Between steps.
	Refusal set_drain_from(EdgeId edge, std::span<const int64_t> solids_from);
	// (Stage 485) and each solid's own share that goes with the liquid
	// (Edge::carried_of: by species index, 0 up; empty, every solid at the
	// drain's `carried`). After set_drain. Between steps. (Stage 513) and of
	// which sizes (Edge::carried_sizes).
	Refusal set_drain_carried(EdgeId edge, std::span<const double> carried_of, std::span<const SizeShare> sizes = {});
	// A rigid cell left with no gas path to an elastic cell is sealed (Stage
	// 28), at the room's pressure: refused (WouldSeal) when it is not full there
	// (a starved one: the partial vacuum would come from nowhere).
	Refusal disconnect(EdgeId edge);
	Refusal set_conductance(EdgeId edge, double conductance);
	// (Stage 101) an edge a pump's (no gas path: refused on a column's, a tube's, a conduit's, an exchange's, a drain's):
	// its sweep (m^3/s from a, 0: off), its least pressure (Pa), its efficiency (0 to 1], and its work's edge (from a
	// reservoir of work to its b)
	Refusal set_pump(EdgeId edge, double sweep, double least, double efficiency, EdgeId work);
	// the work done along an edge, W, from its a to its b (Stage 32); between steps
	Refusal set_power(EdgeId edge, double power);
	// an edge's gas exchange by diffusion, m (Stage 50: area over length; 0: none); between steps
	Refusal set_exchange(EdgeId edge, double exchange);
	// (Stage 111) an edge's gas exchange by buoyancy, m^3/s each way (0: none); between steps
	Refusal set_convection(EdgeId edge, double convection);
	// (Stage 721) the gases it carries by buoyancy at all of it (Edge::buoyant: -1, no more), every other at `share`
	// (0 to 1); between steps
	Refusal set_damped(EdgeId edge, const std::array<int32_t, 4> &buoyant, double share);
	// (Stage 425) a wall's face to a gas (Edge::deposit), m^3/s (0: none); between steps; refused on an edge with a
	// phase, or one that is a column's, a side's, a tube's, a conduit's or a pump's
	Refusal set_deposit(EdgeId edge, double deposit);
	// (Stage 591) a wall's face read along its height (none: cleared); between steps; refused on an edge that is no face
	Refusal set_face_knots(EdgeId edge, FaceKnots knots);
	const FaceKnots *face_knots(EdgeId edge) const {
		return edge.index >= 0 && static_cast<size_t>(edge.index) < face_knots_.size() && !face_knots_[static_cast<size_t>(edge.index)].knots.empty() ? &face_knots_[static_cast<size_t>(edge.index)] : nullptr;
	}
	// (Stage 514) a gas burner's feed (Edge::feeds), mol/s of its a's gas (0: shut), burned in its b with the air across
	// `air`, an edge between its b and the air; between steps; refused on an edge with a phase or with another part's work
	Refusal set_feed(EdgeId edge, double mol_s, EdgeId air);
	// (Stage 538) a wall in a flame (Edge::soot), mol/s of carbon (0: none); between steps; refused on an edge with a phase
	// or any other work of its own
	Refusal set_soot(EdgeId edge, double mol_s);
	// (Stage 538) the share of a wall's soot that burns off along its face a second (Edge::burnt); as set_soot
	Refusal set_burnt(EdgeId edge, double per_s);
	// (Stage 591) an edge along one wall's glass (Edge::glass); between steps; refused on an edge with a phase, or one
	// that does other work, or one to a reservoir
	Refusal set_glass(EdgeId edge, bool glass);
	// (Stage 302) a mouth's exhaust (Edge::exhaust): the edge `along`, which joins its `a` to another cell, that a gas
	// leaving its `a` gives its heat along first; none (an invalid id) to clear it. Between steps; refused for an edge
	// `along` that is not open or does not meet the mouth's `a` (UnknownEdge), or is the mouth itself (BadValue)
	Refusal set_exhaust(EdgeId edge, EdgeId along);
	// (Stage 89) an edge's conduit (Edge::conduit; none: a count of 0) and where it meets each end's vessel
	// (Edge::foot), between steps; refused for a piece of no bore or no length (BadValue), and where it would seal a
	// rigid cell that is not full at the room's pressure (WouldSeal, as `disconnect`)
	Refusal set_conduit(EdgeId edge, const Conduit &conduit, uint8_t foot = 0);
	// (Stage 94) where an edge's conduit meets each end's vessel, m over that vessel's floor (Edge::port_a, port_b:
	// at least 0, or PORT_TOP), between steps; set_conduit's `foot` bits are 0 for a set bit and PORT_TOP for a clear
	// one. And a cell's floor's height over the bench's datum, m (CellMeta::height), at any time (no state: where a
	// thing stands).
	Refusal set_ports(EdgeId edge, double a, double b);
	// (Stage 95, GAME_SPEC §6, Tubes) A tube made, between steps: a row of `cells` empty cells along the path (2 to
	// 64), their runs, gravity's edge to each (what lies in a tube has a weight); its index in tubes(), -1 refused
	// (a path not good, a bore not above 0, a turn of a centre-line radius under the bore: a tube's turns have a
	// radius). Its cells are filled by `supply` and given their spans by `span_tube`: every cell's volume (a span
	// that holds nothing is a void), the sum the tube's volume. `join_tube`: its end (a, or b) on a cell at a port's
	// height over that cell's floor (`disconnect` parts it). `resize_slug`: the step's own act, a slug's span as an
	// interface moves (a ledger entry, as a plunger's move).
	int add_tube(const std::string &name, const Path &path, double bore, int cells, Refusal *why = nullptr);
	Refusal span_tube(int tube, std::span<const double> volumes);
	Refusal join_tube(int tube, bool end_b, CellId vessel, double port, EdgeId *made = nullptr);
	Refusal resize_slug(CellId cell, double volume);
	// (Stage 110, GAME_SPEC §6) a tube filled with a gel, or not: between steps
	Refusal set_tube_gel(int tube, bool gel);
	// (Stage 139) the sides of split vessels its two ends stand in: between steps (a vessel not split passes them by)
	Refusal set_tube_sides(int tube, uint8_t side_a, uint8_t side_b);
	// (Stage 97, GAME_SPEC §13, Glass tubing) Between steps. `part_tube`: a tube's end parted from its vessel whatever
	// its edge's state (a vessel frozen has closed it; `disconnect` parts only an open one); an end not joined is
	// parted already. `retire_tube`: a tube taken off for good, its ends parted, its cells retired (what they still
	// hold leaves the world: `left`, a state a cell, for who counts it), the tube `off`. `adopt_tube`: a saved world's
	// tube made again of its own cells and edges (a Builder has none, and no rigid cell of no volume): the row's
	// cells in order, the runs between them, each cell's span (their sum the tube's volume, unless it is off), each
	// end's edge (its `a` the row's end cell) or none; its index, -1 refused.
	// (Stage 98) `bend_tube`: a tube's path changed for another of the same length (to a billionth of it), between
	// steps: flexible tubing hung again as what it joins is moved. What lies in it lies where it did along it; its
	// turns must still fit its bore.
	Refusal bend_tube(int tube, const Path &path);
	Refusal part_tube(int tube, bool end_b);
	Refusal retire_tube(int tube, std::vector<CellState> *left = nullptr);
	int adopt_tube(const Path &path, double bore, std::span<const CellId> cells, std::span<const EdgeId> runs, std::span<const double> spans, EdgeId end_a, EdgeId end_b, bool off, Refusal *why = nullptr);
	std::span<const Tube> tubes() const { return tubes_; }
	// (Stage 110, GAME_SPEC §9 "Cells and circuits") The world's circuits, set between steps: refused mid-step, or one
	// that names a cell or a terminal the world does not have, an electrode's cell that is a reservoir, a material
	// there is not, a rod's size that is not above nought, an element with no ends or a negative resistance, or a
	// room that is not a reservoir (none needed without electrodes).
	Refusal set_circuit(Circuit circuit);
	const Circuit &circuit() const { return circuit_; }
	Refusal set_height(CellId cell, double metres);
	// (Stage 94) gravity's reservoir (none: an invalid id) and its edge to a cell (none: an invalid id)
	CellId gravity_cell() const;
	EdgeId gravity_edge(CellId cell) const;
	// (Stage 316) the stirrers' work's reservoir (none: an invalid id) and its edge to gravity's (none: an invalid id)
	CellId stirs_cell() const;
	EdgeId stirs_edge() const;
	// (Stage 426, GAME_SPEC §6 Its weight) gravity's edge to every column's top and layer (its reservoir made with the
	// first), between steps; nothing where the topology is as it was when they last were
	void weigh_columns();
	// (Stage 100) the surface's reservoir and its edge to a tube's cell, as gravity's
	CellId surface_cell() const;
	EdgeId surface_edge(CellId cell) const;
	// (Stage 89) the last transfer was a crossing the closure solved (LedgerEntry::crossing)
	void mark_crossing();
	// (Stage 116) the last transfer was a conduction's heat (LedgerEntry::conducted)
	void mark_conducted();
	// stirring: 1 at rest; between steps only
	Refusal set_mixing(CellId cell, double mixing);
	// (GAME_SPEC §4.7, Stage 266) the step's parts held off in a cell, or along an edge (process_bit's, ALL_PROCESSES at
	// most); between steps only. The world's own cells (gravity's and the surface's) hold none: what falls is weighed,
	// whatever moves it
	Refusal set_off(CellId cell, uint16_t off);
	// (GAME_SPEC §4.7, Stage 270) the ideal limits a cell's rates are read at, between steps (CellMeta::ideal)
	Refusal set_ideal(CellId cell, uint16_t ideal);
	// (Stage 428) A layer's head (CellMeta::head): the simulation's own, as a step begins and before its settling; refused (BadValue)
	// for a cell that is no layer, or a head under nought or not finite
	Refusal set_head(CellId layer, double pa);
	// (Stage 444) When a column was last mixed (CellMeta::mixed_ticks), on its top: the simulation's own (a meta of no rate: no
	// revision moves)
	Refusal set_mixed(CellId top, int64_t ticks);
	// (Stage 560) A column's drops (CellMeta::drop), on its top: the simulation's own; refused (BadValue) out of range
	Refusal set_drops(CellId top, double drop, double share, double grown, bool sink);
	bool ideal(Ideal i, CellId cell) const { return (meta_[static_cast<size_t>(cell.index)].ideal & ideal_bit(i)) != 0; }
	Refusal set_edge_off(EdgeId edge, uint16_t off);
	// a part held off in the cell, or along the edge (its own bits or either end's)
	bool held_off(Process p, CellId cell) const { return (meta_[static_cast<size_t>(cell.index)].off & process_bit(p)) != 0; }
	bool held_off(Process p, const Edge &e) const { return ((e.off | meta_[static_cast<size_t>(e.a.index)].off | meta_[static_cast<size_t>(e.b.index)].off) & process_bit(p)) != 0; }
	// (Stage 266) the step's part whose entries the ledger takes next (LedgerEntry::process); the simulation's
	void own(Process p) { owner_ = p; }
	Process owner() const { return owner_; }
	// what a stirrer's turning dissipates in a cell's liquid, W (Stage 49): at any time (a rate, as a drain's)
	Refusal set_stirring(CellId cell, double watts);
	// (Stage 697, GAME_SPEC §6 Blending) the stirrer's length, m, on a column's top (CellMeta::stirrer: 0, the column's width,
	// as a vessel shaken whole); a rate the column reads, not state. At least 0 and finite.
	Refusal set_stirrer(CellId cell, double metres);
	// the speed what drains into a cell lands at, m/s (Stage 51): at any time (a rate, as a drain's)
	Refusal set_landing(CellId cell, double speed);
	// (Stage 753) a gas cell's layer: its gases (-1: no more; each a gas of the table), its gas's height and its mouth's
	// over its floor (m, finite, at least nought; the mouth no higher than the gas) and its mixing (1/s, at least nought):
	// at any time (rates, as a stirrer's). A height of nought mixes it (its layer gone); its gases named anew, what it
	// holds of them is its mean, mixed (only what comes after lies), or `laid`, all of it lies (a bench as set out)
	Refusal set_gas_layer(CellId cell, const std::array<int32_t, 4> &species, double height, double mouth, double mixing, bool laid = false);
	// (Stage 753) its gas's share by species at `z` m over its gas's floor, by its layer (its whole cell's mean where it
	// has none): `out` sized to the table's species, mole fractions of its gas (nought where none). False: no gas
	bool gas_at(CellId cell, const CellState &state, double z, std::vector<double> &out) const;
	// (Stage 753) the same as a step of `seconds` from now reads it: its layer's mean over the step at its rates, what of
	// its gases came since the last step ended (`state` holds more of them than was seen) as coming evenly over it
	bool gas_at_over(CellId cell, const CellState &state, double z, double seconds, std::vector<double> &out) const;
	// (Stage 753) its layer settled as a step ends, over the step's `seconds`, its state then (Simulation's, once a step)
	void settle_layer(CellId cell, const CellState &state, double seconds);
	// (Stage 420) a column's field on its top: `surface` m/s^2 at its liquid's surface (above nought, finite), rising by
	// `gradient` 1/s^2 a metre deeper (at least nought, finite): at any time (a rate, as a stirrer's)
	Refusal set_field(CellId top, double surface, double gradient);
	// (Stage 264, GAME_SPEC §6 Overflow) what an open rigid cell's liquid may stand over its volume, m^3: at any time
	// (a rate's kind of setting, as a stirrer's); and its own spill, an elastic cell that is no reservoir (none: an
	// invalid id, the world's)
	Refusal set_brim(CellId cell, double m3);
	Refusal set_spill_to(CellId cell, CellId to);
	// (Stage 768, GAME_SPEC §6 Overflow) the room an open rigid cell's boiling liquid's vapour takes in it, m^3 (at least
	// nought, finite): at any time, as its brim
	Refusal set_swell(CellId cell, double m3);
	// A column's top made the size its layers leave it (Stage 47): the
	// simulation's own act within a step, as the column moves liquid between
	// them (no more than the vessel's whole volume, more than nothing).
	Refusal resize_column_top(CellId top, double volume);
	// (Stage 88, GAME_SPEC §6, Liquids that give) A sealed vessel's layer set at its vessel's pressure over the room's,
	// having taken `volume` of it: the simulation's own act as it sizes the vessel (Simulation::size_vessels). Refused
	// (BadValue) for a cell that is no pressed layer, a volume under 0 or a pressure at or under none.
	Refusal press_layer(CellId layer, double over, double volume, double cushion);
	// (Stage 88) Work between two cells of one sealed vessel, along its column's edge: energy from `from` to the
	// other end, recorded as work (LedgerEntry::work). Refused (BadValue) along any other edge.
	Refusal work(EdgeId edge, CellId from, Energy energy);
	// (Stage 71) A column's vessel reshaped between steps (another standing in it: GAME_SPEC §6, a vessel in a vessel):
	// its whole inside's volume and its volume under each height (its rise as built), as less the other displaces; its
	// top the size its layers leave it, or none, the next step's overflow spilling what no longer fits. Refused
	// (BadValue) for a cell that is not a column's top, a shape not its own length, or volumes not rising from 0.
	Refusal reshape_column(CellId top, double whole, std::vector<double> volumes);
	// (Stage 79, GAME_SPEC §6) A plunger in a rigid cell or a column's top (`Piston`), set between steps (its hand
	// held or let go, its target). Refused (BadValue) for a cell that is neither, a piston with no drag, stops that do
	// not hold its volume now, or a work edge that does not join it; an area of 0 takes it out.
	Refusal set_piston(CellId cell, const Piston &piston);
	// A piston's volume now: its cell's, a column's whole
	double piston_volume(CellId cell) const;
	// The step's own act (Simulation::move_pistons): the cell's volume (a column's whole) moved, within a step only.
	Refusal move_piston(CellId cell, double volume, double force, double pressure, double work);
	// (Stage 79) what a step left of its pistons' last move, between steps: none moved since (W1)
	void rest_pistons();
	// A solid's particle count: not conserved, so not a primitive. The
	// primitives keep it at least one where the solid is and zero where it is
	// not; this sets how many. Refused (BadValue) for a species that is not a
	// solid, less than one where the solid is, or other than zero where it is not.
	Refusal set_particles(CellId cell, SpeciesId species, int64_t count);
	// (Stage 509) A solid's sizes there set (chem/grades.hpp `put_grades`): its count theirs, their quanta scaled to its
	// amount. Where the cell keeps one size (Ideal::Sizes), its count alone. Refused as set_particles
	Refusal set_grades(CellId cell, SpeciesId species, std::vector<Grade> classes);

	// Ends the step: the trace of everything since the last close (or since
	// the world was built), then the next step begins.
	StepTrace close_step();
	// The same into a trace kept from step to step: its buffers reused, so a
	// step allocates nothing for its copies of the state (Stage 68).
	void close_step(StepTrace &trace);
	// Ends the step without building its trace (no copies of the state). The
	// next close_step() after one of these must follow a rebase().
	void skip_step();
	// Makes the present state the start of the step in progress, for a trace
	// after skipped steps. Only between steps.
	void rebase();

private:
	World() = default;
	bool known(CellId cell) const { return cell.index >= 0 && cell.index < cell_count(); }
	// (Stage 509) `even`: its amount changed by the same share of every grain; else by the same length of each's diameter
	void tend_particles(CellState &cell, SpeciesId species, bool even = false);
	void refresh_sealed(); // each rigid cell's `sealed` from the edges (V3)
	bool full_where_sealed(const std::vector<CellMeta> &was) const; // (a cell newly sealed is full at the room's pressure)
	void weigh(CellId cell); // (Stage 94) gravity's reservoir made if there is none, and its edge to the cell
	void wet(CellId cell); // (Stage 100) the surface's, the same

	const SpeciesTable *table_ = nullptr;
	std::vector<std::string> names_;
	std::vector<CellMeta> meta_;
	CellMeta open_; // (Stage 101) a cell open to its room: its room pressure
	bool thermal_ = false;
	std::vector<CellState> cells_;
	std::vector<uint64_t> revision_; // (Stage 75) each cell's: touch() on every write of its state or meta
	std::vector<uint64_t> matter_revision_; // and of its amounts or meta; an energy alone, touch_energy()
	void touch(size_t cell);
	void touch_energy(size_t cell);
	void touch_all();
	std::vector<FaceKnots> face_knots_; // (Stage 591) by edge: what the lab read along each face
	std::vector<Edge> edges_;
	std::vector<Tube> tubes_; // (Stage 95)
	Circuit circuit_; // (Stage 110)
	bool resumed_ = false; // (Stage 69: resume_step)
	bool stepping() const { return !ledger_.empty() || resumed_; }
	std::vector<LedgerEntry> ledger_;
	Process owner_ = Process::None; // (Stage 266)
	// (Stage 267) each edge's kinds as listed, each kind's edges and each cell's, in index order (World::links, edges_of)
	std::vector<uint16_t> kinds_;
	std::array<std::vector<int32_t>, LINK_KINDS> links_;
	std::vector<std::vector<int32_t>> adjacent_;
	void adjoin(size_t edge); // a new edge: to its ends' lists and its kinds'
	void relink(size_t edge); // an edge's fields changed: listed under any kind it has come to have
	void link_all(); // every list made again from the edges (a build)
	// (Stage 268) each cell's roles as listed, each role's cells in index order (World::cells_of)
	std::vector<uint16_t> roles_;
	std::array<std::vector<int32_t>, CELL_ROLES> cast_;
	void recast(size_t cell); // a cell made, or its fields changed: listed under the roles it has now
	void cast_all(); // every role list made again from the cells (a build, a rollback)
	void book(LedgerEntry entry) { // (Stage 266: by the part that made it)
		entry.process = owner_;
		ledger_.push_back(std::move(entry));
	}
	Snapshot before_;
	std::vector<std::pair<int32_t, double>> moved_volumes_; // (Stage 79) the cells a piston moved this step, each one's volume at its start
	std::vector<std::pair<int32_t, std::pair<double, double>>> moved_overs_; // (Stage 88) and the layers a sizing moved, each one's pressure over the room's and its cushion at its start
	void note_before(CellId cell); // a cell's volume and pressure as the step began, before its first move in it
	uint64_t step_ = 0;
	int64_t ticks_ = 0;
	uint64_t topology_version_ = 0;
	uint64_t weighed_version_ = UINT64_MAX; // (Stage 426) the topology its columns were last weighed at
	bool between_ = false; // (Stage 426) weighing its columns between steps: gravity's reservoir may be made
	CellId spill_;
};

// An amount put into a state by hand, outside a world (Stage 63): a retired formula unit as its ions, each adding its
// share (as World::Builder::set_amount takes one); any other species set to it.
inline void put_amount(const SpeciesTable &table, CellState &state, SpeciesId species, int64_t quanta) {
	if (table.species(species).retired) {
		for (const auto &[ion, count] : table.as_species(species)) {
			state.amount[static_cast<size_t>(ion.index)] += quanta * count;
		}
		return;
	}
	state.amount[static_cast<size_t>(species.index)] = quanta;
}

// What of `amounts` moves as neutral matter (Stage 63): each charged species' amount lowered by the fewest quanta that
// leave their charges summing to nought, greedily (the side in excess loses an ion whose charge fits what is in
// excess, the most plentiful); where that does not close, no charged species moves at all. Uncharged species as asked.
void neutral_part(const SpeciesTable &table, std::vector<SpeciesAmount> &amounts);

} // namespace chem
