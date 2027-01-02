// The lab's own declarations, shared by its translation units (Stage 120: lab.cpp split by area; GAME_SPEC §13):
// the helpers and Lab::Impl. Internal to native/game/src: no header of the game includes it.
#pragma once

#include "lab/centrifuge.hpp"
#include "lab/flocs.hpp"
#include "lab/fronts.hpp"
#include "lab/unknowns.hpp"
#include "lab/lab.hpp"
#include "lab/bubbles.hpp"
#include "lab/contents.hpp"
#include "lab/drops.hpp"
#include "lab/rivulet.hpp"
#include "lab/stream.hpp"
#include "lab/control.hpp"
#include "lab/flame.hpp"
#include "lab/lamps.hpp"
#include "lab/glassware.hpp"
#include "lab/instruments.hpp"
#include "lab/notebook.hpp"
#include "lab/spectro.hpp"
#include "lab/tables.hpp"

// (Stage 968) nothing here includes chem/builtin_ids.hpp: a new species rewrites it, and every file it reaches is compiled
// again. A source that names a species includes it itself
#include "chem/circuit.hpp"
#include "chem/equilibrium.hpp"
#include "chem/error.hpp"
#include "chem/invariants.hpp"
#include "chem/sim.hpp"
#include "chem/thermo.hpp"
#include "chem/version.hpp"
#include "lab/conditions.hpp"
#include "lab/journal.hpp"
#include "lab/knobs.hpp"
#include "lab/sha256.hpp"
#include "lab/thermal.hpp"
#include "lab/tubing.hpp"
#include "lab/wall_profile.hpp"
#include "lab/walls.hpp"
#include "state.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <array>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <limits>
#include <memory>
#include <mutex>
#include <optional>
#include <set>
#include <utility>
#include <vector>

namespace lab {
namespace shock {
struct Material;
} // namespace shock

using json = nlohmann::json;
using namespace chem;


// (Stage 65) a room's carbon dioxide unless its bench says: of the order of today's atmosphere (NOAA's global mean for
// 2023, 419.3 ppm), docs/DATA_SOURCES.md
constexpr double ROOM_CO2_PPM = 420.0;
// (Stage 256) a room's relative humidity unless its bench says, % of the table's own saturation at the room's
// temperature: an ordinary teaching laboratory's air (no humidity control of its own: 30 to 60 % as laboratories are
// kept, Consulting-Specifying Engineer 2014 and the EPA's band), docs/DATA_SOURCES.md
constexpr double ROOM_HUMIDITY_PCT = 45.0;

inline namespace lab_impl {

// (Stage 112, GAME_SPEC §6, Side by side) a porous divider (data/walls.json): its slab's thickness and formation factor,
// its conductivity Zehner and Schlünder's bed of glass spheres at its porosity in water at a temperature
chem::CellMeta::Divider porous_divider(const chem::SpeciesTable &table, double kelvin); // (lab.cpp)

// (Stage 785, GAME_SPEC §6 A membrane) a membrane (data/walls.json "membranes") as a divider: its slab's heat at the
// water's own conductivity (a wet film a fraction of a micrometre thick)
inline chem::CellMeta::Divider membrane_divider(const chem::SpeciesTable &table, double kelvin, const walls::Membrane &m) {
	chem::CellMeta::Divider d{ m.thickness_m, m.formation, chem::solvent_at(table, kelvin).k };
	d.water_permeability = m.water_permeability;
	d.holds_above_g = m.holds_above_g;
	d.reflection = m.reflection;
	for (const walls::Membrane::Solute &x : m.solutes) { // (Stage 882) its solutes' permeability P_s = omega R T, held at 25 C's
		const chem::SpeciesId id = table.find(x.species);
		if (table.has(id)) {
			d.solutes.push_back(chem::CellMeta::Divider::Solute{ id.index, x.reflection, x.omega * chem::GAS_CONSTANT * 298.15 });
		}
	}
	return d;
}

// (Stage 1939) a drain's rate as the world took it. In a step under way (after a command's transfers) it is refused: the
// drain keeps, that one step, the rate it had, and one just joined is shut. Any other refusal is a fault
inline void drain_set(chem::Refusal why) {
	CHEM_ASSERT(why == chem::Refusal::None || why == chem::Refusal::MidStep, chem::refusal_text(why));
}

// (Stage 68) Lab::stamp's: one count for the process
inline uint64_t next_stamp() {
	static std::atomic<uint64_t> last{ 0 };
	return ++last;
}

// LAB_CHECK=0: no lab of the process checks an invariant, whatever it is asked (Stage 68: the sanitizer build's tests;
// the release build checks every one on the same steps, and a lab's state is the same checked or not, D1)
inline bool checks_allowed() {
	static const bool allowed = [] {
		const char *v = std::getenv("LAB_CHECK");
		return v == nullptr || std::strcmp(v, "0") != 0;
	}();
	return allowed;
}

// (Stage 158; Stage 160: on) A lab settles its open cells by the solve (Simulation::set_solving). LAB_SOLVE=0 in the
// environment turns it off in every lab of the process: the step's own settling alone, for a look at what the solve
// moves (the corpus is harvested so: tools/corpus.py)
inline bool solve_asked() {
	static const bool asked = [] {
		const char *v = std::getenv("LAB_SOLVE");
		return v == nullptr || std::strcmp(v, "0") != 0;
	}();
	return asked;
}
// (Stage 161) LAB_GUIDE_SCALE=x in the environment: every lab of the process takes its guided steps with each of the
// guide's limits times x (0.1: steps a tenth as far, a run near its converged one): for measuring how far a
// session's readings stand from where short steps put them (chem_tool run --record, then bench --check)
inline double guide_scale() {
	static const double scale = [] {
		const char *v = std::getenv("LAB_GUIDE_SCALE");
		const double x = v != nullptr ? std::atof(v) : 1.0;
		return x > 0.0 ? x : 1.0;
	}();
	return scale;
}
inline void scale_guide(chem::Simulation &sim) {
	const double x = guide_scale();
	// (Stage 175) LAB_GUIDE_RATE=r: a rate's driver may change by r of itself a step (0: no rate is measured, a cell
	// with a rate keeps the amount's share, as until then): for the same comparisons
	static const double rate = [] {
		const char *v = std::getenv("LAB_GUIDE_RATE");
		return v != nullptr ? std::atof(v) : -1.0;
	}();
	static const double measured = [] { // (and LAB_GUIDE_MEASURED=s: the share of an amount in a cell whose rates are measured)
		const char *v = std::getenv("LAB_GUIDE_MEASURED");
		return v != nullptr ? std::atof(v) : -1.0;
	}();
	static const double pinned = [] { // (Stage 178: LAB_GUIDE_PINNED=p; 0: no hidden share taken by the heat solve, as until then)
		const char *v = std::getenv("LAB_GUIDE_PINNED");
		return v != nullptr ? std::atof(v) : -1.0;
	}();
	static const double gas = [] { // (Stage 195: LAB_GUIDE_GAS=g; 0.02: a gas held as until then)
		const char *v = std::getenv("LAB_GUIDE_GAS");
		return v != nullptr ? std::atof(v) : -1.0;
	}();
	if (rate >= 0.0 || measured >= 0.0 || pinned >= 0.0 || gas >= 0.0) {
		chem::Simulation::GuideLimits l = sim.guide_limits();
		l.rate = rate >= 0.0 ? rate : l.rate;
		l.measured = measured >= 0.0 ? measured : l.measured;
		l.pinned = pinned >= 0.0 ? pinned : l.pinned;
		l.gas = gas >= 0.0 ? gas : l.gas;
		sim.set_guide_limits(l);
	}
	if (x != 1.0) {
		chem::Simulation::GuideLimits l = sim.guide_limits();
		l.kelvin *= x;
		l.hidden *= x;
		l.share *= x;
		l.hidden_share *= x;
		l.hidden_joules *= x;
		l.apart *= x;
		l.rate *= x; // (Stage 175)
		l.measured *= x;
		l.gas *= x; // (Stage 195)
		sim.set_guide_limits(l);
	}
}

constexpr double PAPER_DRAINED_CM = 0.3; // a filter cone this shallow is drained: its stem runs out (Stage 59)
constexpr double STIRRED = 3.0; // a stirred vessel's mixing (GAME_SPEC §7); since Stage 57 it changes no rate (kept in saves)
constexpr double STIRRED_W_KG = 0.1; // a stirred beaker's dissipation, W/kg, for "stirring would make it faster" (Stage 57)
// A stirrer (GAME_SPEC §11, Stage 32): the work it does on the liquid a second, W, and how long a liquid left
// alone keeps turning, s (dE/dt = P - E / tau). The game's choices: a small stir bar at a few hundred turns a
// minute; a beaker of water stops turning in a few seconds.
constexpr double STIR_WATTS = 0.01, SWIRL_SECONDS = 1.5;
// (Stage 560, GAME_SPEC §13 Shaken by hand) a steady shake: four times a second, 6 cm each way, its fastest 1.6 m/s (a design
// value: 40 m/s^2 at its ends, in the 20 to 80 measured of people shaking a bottle)
constexpr double SHAKE_M_S = 1.6, SHAKE_PER_S = 4.0;
// (Stage 473) tea leaves: the liquid's turns over which what lies loose on its floor is gathered to the middle as it
// slows (a design value: a cup's leaves gather within a turn or two)
constexpr double TEA_TURNS = 1.0;
constexpr std::size_t STRATA_MOST = 8; // (Stage 473) a sediment's strata at most: the lowest two made one past it
// A source of work is a reservoir so hot that its energy carries no entropy (the limit of a heat reservoir as
// its temperature grows without bound): what it gives is work, and the second law holds as it is checked (T1, T2).
// (the mains: chem::WORK_KELVIN, a reservoir of work)
constexpr double GENTLE_POUR = 2e-6; // m^3/s: a gentle pour's trickle down the wall (a design value)
constexpr double LEAST_DROP_BOUND_M3 = 0.3e-6; // m^3: above any drop the law gives a pouring lip (Stage 1561: water's, under a wide face, 0.22 mL), so a larger request skips it
// a pouring lip, an outlet, a cap over the mouth it runs into, m (Stage 51: the screen's 10 pixels at its scale; a
// design value)
constexpr double LIP_GAP = 0.01;
// (Stage 174) an outlet's tip's glass about its bore, cm: the rim a drop hangs from is the bore and its glass each
// side (a burette's tip, drawn fine, some 3 mm across its rim: a drop of a twentieth of a millilitre; a funnel's
// stem 8 mm: an eighth). A design number: no glassware's tip is measured here.
constexpr double TIP_GLASS = 0.1;
constexpr double WATER_VISCOSITY = 1.0016e-3; // Pa s, at 20 C (docs/DATA_SOURCES.md): what a settling grain falls through
constexpr int TRIAL_SECONDS = 3600;
// (Stage 115) a time in ticks as a save holds it: whole sixtieths of a second where it is one (as saves were), else
// {"ticks": n}; and read back
inline json time_json(int64_t t) {
	return t % STEP_TICKS == 0 ? json(t / STEP_TICKS) : json{ { "ticks", t } };
}
inline int64_t time_from(const json &j) {
	return j.is_object() ? j.at("ticks").get<int64_t>() : j.get<int64_t>() * STEP_TICKS;
}
// a moment's time beside its step, saved only where it is not the step's whole sixtieths (a lab at steps of 1/60 s
// saves as before)
inline void put_ticks(json &j, int64_t step, int64_t ticks) {
	if (ticks != step * STEP_TICKS) {
		j["ticks"] = ticks;
	}
}
inline int64_t ticks_from(const json &j, int64_t step) {
	return j.value("ticks", step * STEP_TICKS);
}

// (Stage 117, GAME_SPEC §3) the guide: the share of a step's limits it aims at; its shortest step (the convergence
// contract's short steps, 1/240 s) and its longest (a day: a bench at rest to its next event)
constexpr double GUIDE_AIM = 0.8;
constexpr int64_t GUIDE_LEAST = STEP_TICKS / 4;
constexpr int64_t GUIDE_MOST = 86400 * 60 * STEP_TICKS;
constexpr int TRIAL_PER_STEP = 2; // a trial's seconds run at each of the lab's steps (Stage 39): what a step costs is bounded
constexpr double ORIFICE_CD = 0.61; // a sharp-edged orifice's discharge coefficient (GAME_SPEC §13, Stage 27; docs/DATA_SOURCES.md)
constexpr double GRAVITY = chem::STANDARD_GRAVITY; // m/s^2, standard (Stage 420: one constant)
constexpr double PI = 3.14159265358979323846; // a controller's trial, at most (GAME_SPEC §13.3, Stage 26)
// what a hand moves between two vessels: liquid with what is dissolved in it, and solids; never gas
constexpr PhaseMask HANDLED = static_cast<PhaseMask>(PHASES_LIQUID | phase_bit(Phase::Solid));

// a stopper (Stage 28): rubber that seals a neck, an elastic cell of its rubber; a viewer (Stage 42): the spectral
// viewer, an instrument that holds no matter (no cell, no edge: it changes nothing in the world)
// a balance (Stage 50): an instrument under a vessel, as a burner is, with no cell and no edge
// (Stage 110) an electrode: a metal rod, a cell of its metal, that stands in a vessel's liquid; a multimeter: an
// instrument of two terminals (its com and its v), no cell, no edge
// (Stage 423) a rack: a test-tube rack, an instrument that holds vessels at its places (kinds.cpp: its entry's `places`)
enum class Kind { Vessel, Bag, Burner, Tray, Stopper, Viewer, Thermal, Balance, Spectro, Electrode, Meter, Supply, Led, Resistor, Rack, Centrifuge, Refractometer, DensityMeter, Ultracentrifuge, Analytical, BlackCard, WaterTap, Mark };
// (Stage 508) a machine with a rotor: a bench centrifuge, an ultracentrifuge; its rotor's laws (lab/centrifuge.hpp)
inline bool spins(Kind k) { return k == Kind::Centrifuge || k == Kind::Ultracentrifuge || k == Kind::Analytical; }
inline const centrifuge::Rotor &rotor_of(Kind k) { return k == Kind::Analytical ? centrifuge::analytical() : k == Kind::Ultracentrifuge ? centrifuge::ultra() : centrifuge::rotor(); }
// On: on a vessel's mouth. Under: a burner or a balance (Stage 50) under a vessel. Trash (Stage 34): put away, to be restored; what it holds stays in the world
enum class Place { Cabinet, Bench, On, Under, Outbox, Trash, In, Held, Lining }; // (Stage 71) In: standing in another vessel; (Stage 468) Held: in a centrifuge, off the bench

// (Stage 174, GAME_SPEC §11 Drops and The air between; Stage 264: a struct of its own, a vessel's and its coat's foot's)
struct Air {
	// (Stage 174, GAME_SPEC §11 Drops and The air between) What leaves its outlet's tip or its pouring lip goes
	// through the air: one account of it, whatever it is. `owed_m3`: what its law has passed toward a drop that has
	// not left (it hangs at a tip, or stands out over a lip: this vessel's still). `aloft`: what has left and not
	// landed, in the order it left: each what left from `began` to `ended` on the clock (a drop: at once), its volume
	// (`m3` of the liquid itself, as a drain's rate is; `all_m3` with what it carries; a powder's: of its own
	// volume), how long each bit of it takes to land (`falls`), and how it left (a lip's head and turn as its first
	// bit left; `cm_s` a drop's speed, a stream's length's rate as it began, m^3/s: its path is by these). `open`: it leaves still (its last is at the tip). What leaves is in the cell
	// `aloft_cell` from the step it leaves in (down the drain `exits`) to the step it lands in (down the drain
	// `lands`, into the vessel `lands_into`): the vessel it left holds it no more, and the one under it not yet. Made
	// when first something leaves so (a vessel that never pours through the air has none). Saved and digested.
	// And what its tip does as of the last step, for the screen: `drips_m3_s` its law's rate while it drips,
	// `streams_m3_s` while it streams; with what a drop of it is, and at what rate it becomes a stream, kept for the
	// liquid they were worked out for (`drop_for`).
	double owed_m3 = 0.0;
	double plan_room_m3 = 0.0; // (Stage 1754) with plan_over: what stands over the plan's line, m^3
	bool plan_over = false; // (Stage 1754) a hand's plan has ended (its command: flow 0 with a line): what is owed to a drop leaves now, not drawn back (not saved)
	// (Stage 264, the user 2026-12-08) at a lip, the clock as the drop gathering there began (-1: none, or a tip's): a
	// lip's drop leaves once whole or RIM_DROP_S after it began, whatever it is then
	int64_t owed_began = -1;
	// (Stage 265) the clock as the last of the stream's lengths it let go once landed had left (-1: none): a length
	// that began then goes on a stream whose earlier part the screen, drawing behind the lab's step, sees still in the
	// air ahead of it. For the screen alone: saved, not digested
	int64_t let_go = -1;
	struct Aloft {
		double m3 = 0.0, all_m3 = 0.0;
		int64_t began = 0, ended = 0, falls = 0;
		bool open = false, drop = false, solid = false;
		double head_cm = 0.0, turn = 0.0, cm_s = 0.0;
		// (Stage 208, GAME_SPEC §11 The air between) what it is made of: each liquid or dissolved species that left with
		// it, mol: of the cell it left from (a layered vessel's layer at its lip or its tip), by the share of that
		// cell's liquid that left, as the drain takes it. For the screen alone (the air cell holds the matter): saved,
		// not digested
		struct Part {
			std::string species;
			double mol = 0.0;
		};
		std::vector<Part> made;
	};
	std::vector<Aloft> aloft;
	CellId aloft_cell{};
	EdgeId exits{}, lands{};
	int lands_into = -1;
	int64_t aired = -1; // (the step it was last seen to at: not saved)
	double drips_m3_s = 0.0, streams_m3_s = 0.0;
	// (Stage 1190, GAME_SPEC §13.4; the user: "the landing plume must draw for every drop") what of it landed in the step,
	// by how it left: as drops, and as anything else (a stream's lengths), m^3 of the liquid; a landing is a drop's by its
	// own arrival, whatever its tip does after it let go. For the screen alone, worked out again at each step
	double landed_drops_m3 = 0.0, landed_else_m3 = 0.0;
	// (Stage 1796, GAME_SPEC §13.22 "Pouring") each drop that landed in the last second of the clock: when it left and landed, its volume with
	// what it carries, its speed as it landed, and the vessel it landed in ("": the bench). For the sound alone
	struct Fell {
		int64_t left = 0, at = 0;
		double m3 = 0.0, m_s = 0.0;
		std::string into;
	};
	std::vector<Fell> fell;
	double drop_for[4] = { 0.0, 0.0, 0.0, 0.0 }, drop_m3 = 0.0, jets_m3_s = 0.0, drop_rim_cm = 0.0;
	// (a drain's rate, and so what is owed and what is aloft, is of the liquid itself: what is dissolved goes with it.
	// `drop_share`: the liquid's share of a drop's volume, as of the last step)
	double drop_share = 1.0;
};

struct Item : Air {
	std::string id;
	Kind kind = Kind::Vessel;
	CellId cell; // a vessel's or a bag's contents; a burner's flame
	CellId sink, drain; // (Stage 1373) a water tap's sink, and what has gone down its drain (counted); none in a save from before it
	EdgeId sink_vapour; // (Stage 1373) its sink's gas's edge to the room's air, as a puddle's (Stage 350)
	bool hangs = false; // (Stage 1386) a water tap: placed as what hangs over its sink (false: a save from before, placed on load)
	// (Stage 1378) a water tap filling the vessel under it (`fill_into`, its index) to `fill_to_ml` (0: none), open at most
	// `fill_most` of full
	double fill_to_ml = 0.0, fill_most = 1.0;
	int fill_into = -1;
	int held_under = -1; // (Stage 1398) a water tap: the vessel a hand holds under its spout (its index; none: what stands there)
	// pouring (Stage 47): 0 nothing yet; 1 it has laid its liquid on the other's as a layer of its own (Stage 51: every
	// pour, its stream then mixing in what it entrains); and whether it runs down the wall (a gentle pour: it lands
	// at no speed), for a scripted pour's while
	int landed = 0;
	bool gentle = false;
	// its wall as rings (GAME_SPEC §6, Stage 53): its floor first, then the rings up to its brim, each a cell of its
	// glass; and the edges each has to the cells of its column, by which it passes heat to what it touches there
	std::vector<CellId> rings;
	struct Contact {
		size_t ring = 0;
		CellId cell;
		EdgeId edge;
	};
	// (Stage 80) what each contact read when its conductance was last worked out, on the grid: the same again, the same
	// conductance, and for its floor the same nucleation (a pure function of the state: not saved)
	struct ContactRead {
		std::vector<double> read;
		double conductance = 0.0;
		double gas_face = 0.0; // (Stage 425) what it passes into a gas it faces, its glass aside: h A, W/K
		bool nucleating = false, decides = false;
	};
	std::vector<ContactRead> contact_read;
	std::vector<Contact> contacts;
	// each ring's edge to the room (Stage 53): its own outside, set each step by its own temperature (none found: a
	// lab saved before them)
	std::vector<EdgeId> outside;
	// (Stage 441, GAME_SPEC §11 "Deposits") each ring's outside's face to the room's air: its vapours deposit on it (no heat
	// crosses it: `outside` carries that), made at its first step (none found: a lab saved before them)
	std::vector<EdgeId> room_faces;
	// (Stage 441) each ring's outside's edge to the air of the oven it stands in (`oven_cell`'s): while in it, a lit oven's
	// air is what its outsides lose to, not the room's (found or made as it is first put in one; none in no oven)
	std::vector<EdgeId> oven_faces;
	CellId oven_cell;
	// (Stage 589) its contents' edge to the room: what their top radiates out of its mouth (found or made at its first step)
	EdgeId sky;
	bool sky_sought = false;
	// what its rings hold of each wall species, summed once (their glass never changes)
	mutable std::vector<std::pair<int32_t, int64_t>> wall_amounts;
	// what its rings' and its column's cells were when their contacts were last set: unchanged, they stand (not saved:
	// a lab loaded sets them again at its first step, to the same values)
	std::vector<int64_t> walls_were;
	// (Stage 80) each ring's outside as last worked out: {its temperature on the grid, the room's, its conductance}
	std::vector<std::array<double, 5>> outside_read; // (Stage 591: and its ring's stretch, which moves with its split)
	// its floor's cavities hold nuclei (Stage 53): it boiled and has not cooled under its boiling point since
	bool floor_nucleating = false;
	// (Stage 768, GAME_SPEC §11 Boiling over) the room its boiling liquid's own vapour takes in it, m^3: worked out at a
	// step's end from the steam its floor boiled off, set on its cell before the next (saved: a loaded lab boils over as
	// the one not saved); whether it was warned of boiling over before it boiled, of coming near its brim, and boiled over
	double swell = 0.0;
	bool boil_warned = false, boil_near = false, boiled_over = false;
	// (Stage 881, GAME_SPEC §11 Foam) the foam a soap in its liquid holds up on it as it boils, m^3 (its gas and its
	// films; in its swell, its gas share, and what passes its brim runs over), and whether it was warned of coming near
	// its brim and foamed over (saved)
	double foam = 0.0;
	double foam_swell = 0.0; // (its part of `swell`: what the boiling's own swell grows from is the rest)
	bool foam_near = false, foamed_over = false;
	// (Stage 989, its cost) a liquid this vessel holds no more than, and a heat under which it does not boil over (warn_boil_over)
	double boil_safe_cm3 = -1.0, boil_safe_w = 0.0;
	// (Stage 802, GAME_SPEC §11 "Bumping") its water's air: what of it boiling stripped (mol of water, its share), its
	// solids fresh (brought since it last boiled and cooled: their pores hold air), boiled since, its liquid held from
	// boiling in its bulk (its cell's settling off), and its warnings
	double degassed_mol = 0.0, water_was = 0.0, solid_was = 0.0;
	double swell_ratio = 0.0; // (Stage 802) its swell, of its liquid's volume (as it subsides, what runs over takes its own)
	double swell_s = 0.0; // (Stage 802) how long a burst's swell takes to subside (none: a bubble's rise up its height)
	double boil_c = 0.0; // (Stage 802) its boiling point at its surface as last read (read only while its floor is heated)
	bool solids_fresh = false, boiled_since = false, bump_held = false;
	// (Stage 953, its cost) its floor and its boil as swell_liquids read them this step (the step's number; -1: none),
	// bump_liquids' after it in the same step, nothing between them changed: not saved
	int64_t boil_read_step = -1;
	bubbles::Floor floor_read;
	bubbles::Bubbles boil_read;
	bool bump_warned = false, bump_hot = false;
	int bumps = 0; // (Stage 802) how often it has bumped since it was last cool (told of the first, and that it goes on)
	double air() const { return water_was > 0.0 ? 1.0 - std::min(degassed_mol / water_was, 1.0) : 1.0; }
	// (Stage 271) its wall's knobs off (WallIdeal) as its walls were last worked out at (not saved: a lab loaded works
	// them out again)
	uint32_t walls_knobs = 0;
	// (Stage 271, H2 off) the edges its massless wall made from its column's cells to what is outside it, each from the
	// column's cell (saved)
	std::vector<EdgeId> bypass;
	// (Stage 71) a vessel standing in another (GAME_SPEC §6, a vessel in a vessel): that one; and the edges between each
	// of its rings and each cell of that one's column, set each step by what of the ring faces what of the cell
	int stands_in = -1;
	std::vector<Contact> facing;
	// (Stage 900, GAME_SPEC §6 "A membrane between two vessels") its mouth tied over with a membrane (data/walls.json's
	// `membranes`; "": none), and, standing in another, its base this far over that one's inside floor, cm (0: on it). A
	// tied vessel standing in another's liquid is its mouth there (set_mouths)
	std::string membrane;
	// (Stage 1858, GAME_SPEC §13 The filter paper) a funnel's uppermost paper placed by hand, or a placed paper's next one under
	// it (its index; -1: none, or the one its bench set in it); how many papers it has over its first; and a paper's own seep
	int lining = -1, more_papers = 0;
	EdgeId seeps;
	bool unlined_told = false; // (its warning said: that no paper is in it)
	double lift_cm = 0.0;
	bool bath_held = false; // (Stage 1752) held there by the bath's rule (bath_lift), not by an `at_mm`: raised as the bath rises
	// (Stage 591, GAME_SPEC §6 "The wall") its wall's profile as last worked out (s from its floor's top, `profile_from` cm
	// over its base): what its deposits, its drawing and its readings take its glass's temperature by height from (not
	// saved: worked out again from its cells)
	walls::Profile profile;
	double profile_from = 0.0;
	uint64_t profile_made = 0; // (Stage 714) how many times its profile was made: what its hoop stress was read of
	// (Stage 714, GAME_SPEC §6 "Glass that cracks") its glass's thermal stress over its strength now (read again each
	// step), and the most it has been; each wall cell's onset on each face (inside, outside) carried (K), then its
	// liquid's and its solid's contact's share of a step last step (`onset[2 k + f]`, `onset[6 + 4 k + 2 f + c]`, and the room it and all on that face with it took, `onset[18 + 4 k + 2 f + c]`; saved, so
	// a loaded lab cracks as the one not saved); its hoop departure along its wall as last read (K) and where (cm over its base, a cache of its profile);
	// whether it has been read and warned of
	double strain = 0.0, strain_most = 0.0;
	std::vector<double> onset;
	uint64_t hoop_made = ~uint64_t{ 0 };
	double hoop_k = 0.0, hoop_cm = 0.0;
	bool strain_seen = false, strain_warned = false;
	// (Stage 714) cracked: where (cm over its base; at its floor, across it), when (ticks), at what share of its strength
	bool cracked = false;
	double crack_cm = 0.0, cracked_at = 0.0;
	int64_t crack_ticks = 0;
	double profile_wet_k = 0.0, profile_dry_k = 0.0; // (Stage 591) the cells' temperatures its profile was made to hold (WP1)
	double split_to = -1.0; // (Stage 591) where set_walls found its liquid's level, for move_splits (-1: none)
	// (Stage 591) where on its wall what comes to it by no face's knot is laid, by species, a weight a knot (a flame's
	// soot, by the heights it lays it at: lay_soot's, each step); none: by the glass's inside area
	std::vector<std::pair<int32_t, std::vector<double>>> laid_at;
	// (Stage 591) how fast its soot burns at each of its knots (a share a second, at the profile's temperature there),
	// set with each wall cell's mean of them, so that what burns off comes off where it burns (none: not burning)
	std::vector<double> burnt_at;
	// (Stage 591) what lies on its wall at each of its knots (walls::KNOTS heights from its floor's top to its brim, each
	// the cell's its middle is in): each species' quanta. Its faces' stretches as last set (cm over its base: each
	// contact's, each facing's; each ring's outside to the room where it stands in or rests on another: what stands over
	// the other's brim) and each face's knots by the wall's knot they are (not saved)
	std::vector<std::pair<int32_t, std::vector<double>>> lying;
	// (Stage 591, the inbox for the user, question 76) of what lies at each knot, what lies outside (the rest inside: a
	// face takes and gives only on its own side), and of what lies on its floor, the outside's and the whole it was
	// last brought to (saved)
	std::vector<std::pair<int32_t, std::vector<double>>> lying_out;
	std::vector<std::pair<int32_t, std::array<double, 2>>> floor_out;
	std::vector<std::pair<double, double>> contact_span, facing_span, room_span;
	std::vector<std::vector<std::array<double, 3>>> facing_pieces; // (each facing's stretches, cm over its base, and W/K)
	std::map<int32_t, std::vector<size_t>> face_knots;
	EdgeId mouth; // a vessel's opening to the room's air, while open
	double full = 0.0; // a burner's conductance with its valve fully open, W/K
	EdgeId heats; // a burner: its edge to the vessel over it
	int under = -1; // a burner: that vessel
	double valve = 0.0;
	double collar = -1.0; // (Stage 523) a Bunsen's air collar's opening, 0 to 1; under 0: none set, its air follows its valve
	double air_open() const { return collar < 0.0 ? valve : collar; }
	// (Stage 82) a burner: the metals in its flame (an element's symbol and its mol), each fading (lab/flame.hpp)
	std::vector<std::pair<std::string, double>> flame_load;
	// (Stage 1575) a dipped loop held in its flame: what it holds of its drop, its temperature, its drop's water (lab/flame.hpp)
	flame::Bead flame_bead;
	std::string lamp; // (Stage 85) a discharge lamp's gas: a burner that heats nothing, its valve its power (lab/lamps.hpp)
	bool oven = false; // (Stage 85) a drying oven: a burner with no flame, at its own temperature (110 C), what stands in it warmed
	int home_col = -1, home_row = -1; // (Stage 85) an oven's own square, while something stands in it
	// (Stage 124, GAME_SPEC §13, The spirit burner) a burner of liquid fuel: `cell` the zone its flame burns in (a rigid
	// cell of its gases, open to the room's air); its bottle's cell and its wick's top's (what the bottle feeds, where
	// the fuel boils into the zone); the zone's edge to the room's air (its gas, the air it draws by diffusion), its
	// plume's heat to it, its light's to the room, the match's from the mains, the bottle's drain to the wick. Lit while
	// its zone stands above its fuel's autoignition, the wick fed at Spalding's rate (lab/flame.hpp); its cap on, fed
	// nothing; a match struck, its power for `struck` ticks more.
	struct Spirit {
		bool on = false;
		CellId fuel, wick;
		EdgeId air, plume, radiates, match, feed;
		double glass_g = 0.0, radiant_fraction = 0.0;
		int64_t struck = 0;
		bool capped = false;
		// (Stage 587) its fuel, a liquid's id ("": ethanol, as every one was); its wick out of its collar, mm (less than
		// nought: as it is made)
		std::string fuel_name;
		double wick_mm = -1.0;
		// (Stage 302, GAME_SPEC §13.20 Where the heat went) its account since it was made, J: what its burning released (the
		// table's, to steam), what crossed its edge to the vessel over it (its flame's heat and, H10 off, its exhaust's),
		// what its plume took to the air and its light to the room. Saved, not digested: what the steps did, not what
		// drives them
		double released_j = 0.0, vessel_j = 0.0, plume_j = 0.0, light_j = 0.0;
	} spirit;
	// (Stage 514, GAME_SPEC §7, A gas burner's flame; §13, The Bunsen burner) a Bunsen that burns its gas: `cell` the zone
	// its flame stands in (an open cell of the room's air: what it holds is nothing it burns); its gas main's cell; `ideal`
	// the body at one temperature that its flame is with its gas's burning off (the knob H11); the feed from its main to its
	// zone, the zone's edge to the room's air (its oxygen in, its burnt gas out), its plume's heat to that air, its light's
	// to the room; its gas wide open, mL/min. One with none of it (a save's from before it) is the body alone, its `cell`
	struct GasFed {
		bool on = false;
		CellId main, ideal;
		EdgeId feed, air, plume, radiates;
		double ml_min = 0.0;
		std::string make; // (Stage 565) its make (data/flame.json's): "" a Bunsen on a main, "cartridge" one on its can
		double released_j = 0.0, vessel_j = 0.0, plume_j = 0.0, light_j = 0.0; // its account, as a spirit burner's
		// (Stage 531, GAME_SPEC §7, A flame's limits) where its flame is while its gas is on: at its mouth (0); struck back,
		// inside its barrel (1); out, its gas unburnt into the room (2). Its gas shut, 0: opened, it lights
		int64_t stands = 0;
	} gas;
	// (Stage 608, GAME_SPEC §13, The safety burner) a gas burner's flame-failure device (lab/flame.hpp `Safety`): fitted;
	// its button held; its magnet holding its valve open; its thermocouple's tip's temperature, K. Its gas flows while its
	// button is held or its magnet holds
	struct SafetyValve {
		bool fitted = false, held = false, holds = false;
		double tip_k = 0.0;
		bool open() const { return !fitted || held || holds; }
	} safety;
	static constexpr int64_t AT_MOUTH = 0, IN_BARREL = 1, OUT = 2;
	int on = -1; // a bag or a condenser: the vessel whose mouth it is on (Stage 437: or a piece of glassware resting on it)
	EdgeId joint; // its edge to that vessel
	int holds = -1; // a vessel: what is on its mouth
	int drains_to = -1; // a vessel: what stands under its outlet
	// pouring (GAME_SPEC §13, Stage 27): in a pouring position over a vessel, held or upside down with a cap; the
	// drain it pours down; a held pour's tilt (its share of the full tilt), the cap's opening
	int pours_into = -1;
	EdgeId pour;
	bool inverted = false;
	double tilt = 0.0, cap = 0.0;
	// (Stage 172, GAME_SPEC §13, A lip holds) a held pour's lip has let go: its liquid runs over it until none stands
	// over it. A dry lip holds its liquid back until it stands a puddle's thickness over it (lab/surface.hpp).
	bool runs = false;
	// (Stage 174) what leaves its tip or its lip through the air: its `Air` (above)
	// (Stage 264, GAME_SPEC §11 Over the brim) What ran over its brim: its `coat` (a cell its liquid passes through, its
	// own cell's spill: made when first its liquid comes to its brim), what of it is on its wall (`coat_runs`: each
	// step's arrivals a length, `falls` its run down the wall, `cm_s` its rate, m^3/s), the drain from its coat to where
	// its rivulet ends (`coat_lands`) and, held up, its foot's account of the air (`foot`). Saved and digested.
	// What goes over its brim goes as a lip's liquid does (the user, 2026-12-07): slower than a lip's drops become a
	// stream at, it gathers over the brim (`coat_owed_m3`, in its coat's cell) and leaves it a drop at a time, each a
	// bead down its wall (a run with `drop`); faster, a rivulet. Its rate (`coat_rate`, m^3/s): what went over, a mean
	// over the last COAT_RATE_S (each step's weighed down by exp(-t / COAT_RATE_S)), as drops landing in it bring it over
	// one at a time, each within a step. (The user, 2026-12-08) A drop on a rim moves round it toward where it leaves
	// (the rivulet's way), gathering what comes over as it goes: it leaves once it is a whole drop, or once it has been
	// RIM_DROP_S on the way, whatever it is then (`coat_owed_began`: the clock as it began; -1: none gathers); never
	// hangs. `coat_hangs_along`: its way round, 0 to 1 (derived at each step: the more of its time and its drop)
	// (Stage 265, the user 2026-12-08: "one continuous rivulet") A rivulet is what is on its way (`coat_way`,
	// lab/rivulet.hpp: its liquid along it, its front, what came over in the last step), one from its brim to its front
	// while liquid comes over however its rate goes; `coat_runs` its beads alone, which run down a dry way only: once a
	// rivulet has wet it, whatever comes over joins the rivulet, until it has run off
	CellId coat{};
	rivulet::Way coat_way;
	std::vector<Air::Aloft> coat_runs;
	double coat_owed_m3 = 0.0, coat_rate = 0.0;
	double coat_over_rate = -1.0; // (Stage 1707) what went over in the last step over its length, m^3/s: the inflow the brim's hold is let by; under 0, not known (a save before it): `coat_rate`
	int64_t coat_owed_began = -1;
	double coat_hangs_along = 0.0;
	// (Stage 633) the clock as something was last on its wall (-1: never): what comes over within SPILL_APART_S of it is
	// the same spill, told once, however its wall dries between its drops
	int64_t coat_wet_last = -1;
	EdgeId coat_lands{};
	Air foot;
	double pour_left_m3 = -1.0; // a scripted pour's liquid still to run (below 0: no limit); not saved: a command waits it out
	// (Stage 1754, GAME_SPEC §13 A pour's plan) a hand's pour whose flow is the plan's: the mL a second the frame's command gave (below 0:
	// the lip's own law); what ran over what the law gave at the tilt it was at, and what ran in all, while it was (m^3; not saved)
	bool plan_ended = false; // (a command told the plan's end, flow 0, or a flowless one after a planned: what is owed to a drop leaves at once)
	double plan_ml_s = -1.0, plan_keep_m3 = -1.0, forced_m3 = 0.0, planned_m3 = 0.0, law_last_ml_s = 0.0;	bool stirred = false;
	// A stirred liquid's turning (GAME_SPEC §11, Stage 32): the edge its stirrer's work comes along, from the
	// mains; its kinetic energy, J; the share of its solids it holds up. And what they were last worked out
	// for (worked out again when the vessel holds something else; saved with the rest, so a lab loaded goes on
	// exactly): the most energy it can hold, the power that holds all its solids up, W, how fast they settle
	// (a share a second). (Stage 316: the last two no longer read, kept for the saves that hold them; `suspended` is its
	// zones' held-up share of its solids, set with them each step, GAME_SPEC §6 A settling suspension)
	EdgeId stirs;
	double swirl = 0.0, suspended = 0.0;
	double swirl_for = std::numeric_limits<double>::quiet_NaN(), swirl_most = 0.0, swirl_lifts = 0.0, settles = 0.0;
	// (Stage 316, GAME_SPEC §6 A settling suspension) its sinking solids' zones in its liquid (Kynch's): what lies in its
	// bed (m^3 of solids; below 0: all of them, as a bench sets them out and as a dry vessel holds them), its cloud's top
	// (m^3 of its liquid's and their bulk under it, from its floor; 0: none) and its bed's share of its bulk (0: none yet).
	// The rest of them are held up in its cloud, at one share between its bed's top and its cloud's, clear liquid over it
	double lying_m3 = -1.0, cloud_m3 = 0.0, bed_share = 0.0;
	// (Stage 554, GAME_SPEC §11 What grows in a bed's pores) the share of their bulk that what rests in it fills, where some
	// of it grew in its pores: over a heap's packing, to 1 (0: a heap's, or a sludge's own); and the solids it was worked
	// out for, m^3 (what is there over that arrived since, and lies as a heap)
	double grown = 0.0, grown_m3 = 0.0;
	// (Stage 661, GAME_SPEC §11 What grows in a bed's pores) a block that has let go of its glass: frozen to it where it grew,
	// it melted at its faces by more than a film one molecule thick over its glass, and is one free piece (it floats where
	// its liquid bears it). Held again once no liquid is left beside it. While held: what of it has melted, m^3
	bool let_go = false;
	double melted_m3 = 0.0;
	// (Stage 316, GAME_SPEC §11 A precipitate's flocs) its fine grains' flocs, how wide (m; 0: none); what its solids are
	// is read from it each step (not saved): their cohesive grains' mean diameter (m) and excess density (kg/m^3), those
	// grains' share of their volume, and the rest's fall (m/s over all their volume)
	double floc_m = 0.0;
	// (Stage 485, GAME_SPEC §6 Floating and banding) its rising solids' zones (those lighter than its liquid, of many
	// grains), as its sinking ones' above with heights from its liquid's surface down: what lies in its cream under the
	// surface (below 0: all of them, as a bench sets them out), its cloud's foot, its cream's share of its bulk, its flocs'
	// width
	// (Stage 513, GAME_SPEC §6 Sizes settling) a cloud of several grain sizes, let go: where it began (m^3 of the bulk, as
	// its cloud's top), how long it has fallen (s of free fall), how far its flocs have come down (m^3), and what it held up
	// as the step ended (m^3: more is born since), of each size its own. None: of one size
	struct Falling {
		double began_m3 = 0.0, clock_s = 0.0, flocs_m3 = 0.0, held_m3 = 0.0, level_m3 = 0.0;
		struct Size {
			std::string species;
			double size_m = 0.0, m3 = 0.0;
			bool clumped = false; // (in its flocs; else falling alone)
		};
		std::vector<Size> sizes;
	} falling;
	struct Rise {
		double lying_m3 = -1.0, cloud_m3 = 0.0, bed_share = 0.0, floc_m = 0.0;
		Falling falling;
		bool none() const { return lying_m3 < 0.0 && cloud_m3 == 0.0 && bed_share == 0.0 && floc_m == 0.0; }
	} rise;
	// what the streams that landed in it left turning in its liquid, J, given up over SWIRL_SECONDS: the shear its flocs
	// grow in as a base poured in mixes
	double jet_j = 0.0;
	// (Stage 716, GAME_SPEC §11 What comes in) for the screen's streak: what has landed in it from a stream since the lab was
	// made or loaded (m^3: it only grows), the item it last came from (-1: none) and that landing's power over the last
	// step it landed in (W, its kinetic energy a second), with the stream's width as it landed (cm: its flow over its speed)
	double landed_m3 = 0.0, landed_w = 0.0, landed_cm = 0.0;
	int landed_from = -1;
	// (Stage 1027) a refractometer's or a density meter's: the vessel its sample was last drawn from ("": none)
	std::string sampled_from;
	// (Stage 716, GAME_SPEC §13.4) and that landing's speed (m/s), and whether it came as drops (Stage 1190: what landed
	// was all drops when they left, Air::landed_drops_m3, not whether its tip drips as they land)
	double landed_m_s = 0.0;
	bool landed_drops = false;
	// (Stage 560, GAME_SPEC §13 Shaken by hand) the power a hand shaking it gives each kilogram of its liquid, W/kg (0: not)
	double shaken = 0.0;
	// (Stage 1637, GAME_SPEC §13 A carry spills) how hard the hand that carries it is accelerating it, m/s^2 (0: still, or
	// standing on the bench). The liquid settles at tan(turn) = a / g to the vessel, so the vessel holds less: `carry_swell`
	double carried_m_s2 = 0.0;
	// (Stage 1637) and how much longer it lasts, s: THE LAB'S OWN CLOCK, counted down each step. A press of the key asks
	// for a second of shaking and says so, and the lab carries it out, so a bench saved in the middle of one loads with
	// that much of it left and ends it in its own time (D2: a loaded bench goes on as the one that was never saved).
	// Without it the carry's only end was the screen's, which no save holds, and a loaded bench stayed tilted for good
	double carried_for_s = 0.0;
	// (Stage 1663) its swell was held back by the room its solids need, told once and not every step while it is shaken
	bool swell_capped = false;
	// (Stage 473, GAME_SPEC §11 A sediment as strata) what lies, as the deposits it arrived in, from the floor up: each its
	// solids' volume (m^3), where its grains arrived (a point across the floor, `u` -1 to 1 of the room a pile there
	// leaves, or rain over all of it) and the steepest it stands (tan: a powder's repose; a sludge's none). And what of
	// the held-up solids arrived at a point (a tip into it), not yet lying, and where: coarse grains fall as a clump and
	// lie there; fine ones cloud and rain
	// (Stage 476) and each its solids: each species' volume in it (m^3), their sum its m3
	struct Stratum {
		double m3 = 0.0, u = 0.0, slope = 0.0;
		bool rain = false;
		struct Solid {
			std::string species;
			double m3 = 0.0;
			double grains = 0.0; // (Stage 500) how many grains of it lie in it: its own size, where the kernel keeps a cell's mean
		};
		std::vector<Solid> solids;
		// (Stage 500) the share of its bulk its solids fill: a heap's packing, a sludge's less, packing as it drains by its own
		// grains under its weight and what lies on it (0: not set yet, the bed's)
		double share = 0.0;
	};
	std::vector<Stratum> strata;
	// (Stage 645, GAME_SPEC §11 What floats) what floats at its surface came off its floor as it lay: where its grains
	// arrived and the steepest it stood (`u`, `slope`, `rain`; `m3` what floated then, 0: nothing floats). A heap's angle of
	// repose is its grains' friction, not their weight: floating, it keeps it. Saved, not digested
	Stratum afloat;
	// (Stage 650, GAME_SPEC §11 What floats) what of it lay on its floor rises from there over its rise time (`rise_s`: its
	// liquid's depth over its grains' terminal speed; 0: none rising), `elapsed_s` of it so far by the clock (`at`: when it
	// was last followed), but between two pictures of the lab (`stamp`, Lab::stamp: a run, a command) no more of it than
	// `share` (`shown_s` of it since): what a picture may move of what it draws, SM1's reach (a pixel) over the depth it
	// rises through as the bench's fit draws it. So it never rises at once, however long a step or a frame's steps, or the
	// ideal lab's brought to its real lab's clock (§13.20). Its floor's strata as they lay then, drawn with what has not
	// yet risen. The picture's alone (what floats is off its floor at once for every step and reading): saved, not
	// digested (`stamp` and `shown_s` not saved: a loaded lab's next picture is another). (Stage 693) Nor does a picture move
	// either heap's height, the floor's or the one afloat, by more than that pixel: a heap's last part leaves, and its first
	// arrives, over as many pictures as its height asks (`allow`)
	struct Lift {
		double rise_s = 0.0, elapsed_s = 0.0, share = 1.0;
		int64_t at = 0;
		std::vector<Stratum> strata;
		uint64_t stamp = 0;
		double shown_s = 0.0;
		// (Stage 693) this picture's share of it: `share`, or less where a heap's height asks more pictures
		// (contents::heap_passes, from where it had risen at the picture's start); not saved, as `shown_s`
		double allow = 0.0;
		// how far it has risen, 0 to 1
		double rose() const { return rise_s > 0.0 ? std::min(elapsed_s / rise_s, 1.0) : 1.0; }
		bool running() const { return rose() < 1.0; }
	} lift;
	// (Stage 701, GAME_SPEC §11 A heap that goes) its floor's heap as the picture before drew it (`was_ml`, cm^3 of its own;
	// `last_ml` this picture's, `stamp` its), its solids and its strata as last drawn with any of it real: the picture's
	// alone (ItemView::going_ml), a cache neither saved nor digested (a loaded lab's next picture draws what is)
	struct Going {
		uint64_t stamp = 0;
		double was_ml = 0.0, last_ml = 0.0, solids_ml = 0.0;
		double mass_g = 0.0, solid_g = 0.0, was_mass_g = 0.0, was_solid_g = 0.0; // (its contents' and its solids' mass: what went stayed in it)
		double solid_ml = 0.0, was_solid_ml = 0.0, rest_ml = 0.0, was_rest_ml = 0.0; // (its solids' volume; what was drawn going)
		std::vector<SubstanceView> solids;
		std::vector<ItemView::Stratum> strata;
	};
	mutable Going going;
	double point_m3 = 0.0, point_u = 0.0;
	std::vector<Stratum::Solid> tipped; // (Stage 500) what of each solid, and its grains: theirs, not their solid's mean
	// (Stage 485, GAME_SPEC §6 Floating and banding) its solids that rest off its floor, m^3: what floats, and what lies on
	// a denser liquid (0: none, and its sediment is all its solids but what is held up; else its strata)
	double off_m3 = 0.0;
	mutable double grain_m = 0.0, grain_excess = 0.0, fine_share = 0.0, coarse_fall = 0.0, attaches = 1.0;
	// (Stage 500) whether what they are read from is of more than one solid; the field its bed packs in (m/s^2); and the share
	// its cloud came to lie at where it filled its flocs' network in the step (0: it did not)
	mutable bool many = false;
	std::vector<Stratum::Solid> came_down; // (Stage 513) what came to lie in the step, of a cloud of several sizes: each its own
	mutable double bed_field = chem::STANDARD_GRAVITY, gelled = 0.0;
	// its vortex's share as last worked out, and for what (a view asks every step while a session waits)
	// (Stage 1906: and of how much liquid: one filled at once, no step run since, has another)
	mutable double share = 0.0, share_energy = -1.0, share_for = -1.0, share_held_up = -1.0, share_cm3 = -1.0;
	// (Stage 1464, GAME_SPEC §6 A stir near the brim) what the room to its brim allows its stir, worked out with
	// `swirl_most`: whether a vortex could come near its lip, the margin it keeps under it (its liquid's capillary length,
	// cm), how deep its free vortex hangs a centimetre it lifts its rim, and the share of the stir's power its liquid
	// takes; and the vortex share that fits, for the volume and turn it was last asked of (a cache: `cap_cm3`, `cap_turn`)
	bool brim_near = false;
	double brim_margin_cm = 0.0, brim_deep = 0.0, brim_power = 1.0;
	mutable double cap_share = 1.0, cap_cm3 = -1.0, cap_turn = 0.0;
	mutable bool cap_exact = false; // (cap_share the halvings' cap; else a share known to fit, the cap at it or over: derived)
	mutable double brim_cm3 = -1.0; // (its glass's capacity to the brim, cm^3, worked out once: derived)
	bool submitted = false;
	int slot = 0; // in the outbox: its slot, 1 to 6 (GAME_SPEC §13.5)
	Place place = Place::Cabinet;
	bool clamped = false; // (Stage 1199, GAME_SPEC §13.10) clamped to the bench: never lifted or moved (a puzzle's fixed vessel)
	bool in_hand = false; // (Stage 1559, GAME_SPEC §13.24) in the person's hand: lifted, not yet set down (the screen says so: lift, set_down)
	// (Stage 1803, GAME_SPEC §13.24) where the hand took it FROM, so that letting go over nothing valid puts it back as
	// it was: the vessel it stood in, the burner that was under it (each an index; -1: none), and the square it was on.
	// The hand is a place of its own, so while it is held none of these reaches it (the user, 2026-12-29: cut off from
	// the burner and from all it was rigged to), and nothing here is a second home for the thing: it is only the way back.
	int was_in = -1, was_under = -1, was_col = -1, was_row = -1;
	// (Stage 1708, GAME_SPEC §13.24) the item's LAST HAZARDOUS HOLD: `hazard_hold` once it has had one (a hold of a vessel
	// that was hot or corrosive), `hold_open` while that hold goes on, `unguarded` the pieces the hazard asked and the person
	// did not wear at some step of it. A later hold of the item once harmless (an emptied beaker) never replaces it.
	bool hazard_hold = false, hold_open = false;
	std::set<std::string> unguarded, guarded; // asked and missing at some step; asked and worn at every step so far
	// emptied out of the trash (Stage 61): it has left the world (its cells retired) and is no longer an item; kept
	// so that indices stand and its id is never given again
	bool retired = false;
	int col = -1, row = -1; // on the bench: its footprint's top-left square
	int w = 1, h = 1; // its footprint, in squares (GAME_SPEC §13)
	double capacity = 0.0; // a balloon: the volume at which it bursts, m^3
	double wall_mm = 0.0; // a vessel: how thick its wall is, for what is seen through it (GAME_SPEC §12.3); its heat is its wall's mass
	double floor_mm = 0.0; // and its floor: glass all through, seen from the side
	// a vessel made as a piece of glassware (GAME_SPEC §12.3, Stage 24): its kind and nominal capacity; its
	// cell holds the glassware's capacity to the brim, and its wall and floor are the glassware's
	std::string glassware;
	double nominal_ml = 0.0;
	bool burst = false; // a balloon, burst; a vessel, its glass burst (Stage 28): broken, empty, in the cabinet
	// pressure (GAME_SPEC §13, Stage 28): a stopper's hold (the force its friction holds it in a neck by, N); an
	// upright bottle's screw cap on, sealing it
	double hold_n = 0.0;
	// (Stage 108) a stopper with a hole through it, mm: its bore and its length; 0: it seals. A bored one leaves its
	// vessel's mouth open, its gas exchanged with the room's air through the bore (Dumas's flask's capillary)
	double bore_mm = 0.0, bore_length_mm = 0.0;
	// (Stage 111) a lid (a crucible's): it rests on a mouth up to this across, mm, rather than sealing a neck; 0: a stopper
	double lid_mm = 0.0;
	bool screwed = false;
	// (Stage 780, GAME_SPEC §6) a gas syringe's pinhole plate on its nozzle (data/glassware.json: pinholes; none: its
	// nozzle alone), and a weight on its plunger, g: pressing it in with a steady force while no hand or clamp holds it
	std::string pinhole;
	double weight_g = 0.0;
	// a viewer (Stage 42): where its probe is fixed (ItemView: probe_on, probe_room, probe_u, probe_v)
	std::string probe_on;
	bool probe_room = false;
	double probe_u = 0.0, probe_v = 0.0;
	ThermalSettings thermal; // a thermal camera (Stage 48): its frame and settings
	// a balance (Stage 50): its model (data/instruments.json) and its tare, a conventional mass, g; a vessel's label
	std::string model, label;
	std::string second_label; // (Stage 1170) the player's own, `relabel`'s
	std::vector<VesselLabel> labels; // (Stage 1245) the bench's declared ones
	std::vector<StartedSubstance> started; // (Stage 1292) what it held as the bench was opened (a mystery's vessel alone)
	double tare = 0.0;
	// (Stage 1460, the density jar) the vessel on its pan as it was tared, and its marks' reading then, mL (-1, NaN: none)
	int tare_under = -1;
	double tare_ml = std::numeric_limits<double>::quiet_NaN();
	// a vessel's thermometer by instruments (Stage 52): what it reads, K, following its vessel with its own lag; NaN until
	// it has read anything
	double read_kelvin = std::numeric_limits<double>::quiet_NaN();
	// a spectrophotometer (Stage 55): the wavelength set, nm; its blank's signal (0: none yet) and the wavelength it was
	// set to then
	double nm = 600.0, blank = 0.0, blank_nm = 0.0;
	double scan_mm = 65.0; // (Stage 546) an analytical ultracentrifuge: the radius its cursor reads (its wavelength: nm)
	// its cell holder's temperature (Stage 56), C; NaN: off. It heats the cuvette in its well along `heats`, from the
	// mains
	double holder_c = std::numeric_limits<double>::quiet_NaN();
	// (Stage 79) a gas syringe: the edge its plunger's hand works along, from the mains; the syringe its nozzle is
	// joined to by a tube, and the tube's edge (gas and liquid both)
	EdgeId plunges;
	int tube = -1;
	EdgeId tubing;
	// (Stage 101) a bell jar: its pump's edge (from it to the room's air) and the pump's work's (from the mains to the
	// air), and whether it runs; its stopcock is its mouth (a conduit to the room's air, open; none, shut: `screwed`)
	EdgeId pump, pump_work;
	bool pumping = false;
	// its plunger: a hand on it (held toward `hand_m3`, its column's whole), or its lock on (holding it at `lock_m3`
	// with its clamp's force while no hand is on it), or free
	bool hand = false, locked = false;
	double hand_m3 = 0.0, lock_m3 = 0.0;
	// (Stage 100) a thermometer: its glass's work is along `plunges` too (a plunger of its bulb, held where the glass's
	// temperature puts it); each of its stem's cells (`ring`: its place in the tube's row) to what is about it, an edge
	// each, set each step; found again from the world's edges in a lab loaded (`stem_found`)
	std::vector<Contact> stem_faces;
	bool stem_found = false;
	// (Stage 110) an electrode's material (its id among the lab's table's, SpeciesTable::electrodes())
	std::string material;
	double set_volts = 0.0, set_amps = 0.0; // (Stage 151) a supply's settings: its voltage and its current's limit
	double ohms = 0.0; // (Stage 140) a resistor's
	// (Stage 269, GAME_SPEC §13.19) its own knobs, over its bench's (never one on where the bench's is on too)
	knobs::Settings knobs;
	// (Stage 423, GAME_SPEC §13 rack) what holds it (a rack's index; -1: nothing) and at which of its places (from 1):
	// held exactly while it stands at that place (Lab::Impl::release_held). Saved and digested
	int held_by = -1, held_at = 0;
	// (Stage 468, GAME_SPEC §13 centrifuge) a centrifuge's lid, its run (its times from its start) and the tick it started
	// at; saved and digested
	bool lid_open = true;
	centrifuge::Run run;
	int64_t spun_from = 0;
	// (Stage 468) a vessel a centrifuge holds: its windage's edge from the mains (none: none)
	EdgeId windage;
};

// an instrument a vessel stands on, joined to nothing in the world (Stage 50: a balance; Stage 55: a spectrophotometer,
// its cuvette in its well); (Stage 184) its entry's (kinds.cpp)
bool stands_under(Kind k);
// (Stage 184) how high a vessel stands on an instrument of a kind that stands under it, cm (its entry's); `otherwise`
// for any other kind
double lift_on(Kind k, double otherwise);

// (Stage 79) a gas syringe: its glassware, or null
inline const glass::Vessel *syringe_of(const Item &x) {
	const glass::Vessel *g = x.kind == Kind::Vessel && !x.glassware.empty() ? glass::find(x.glassware, x.nominal_ml) : nullptr;
	return g != nullptr && g->syringe ? g : nullptr;
}

// (Stage 100) a thermometer of mercury in glass: its glassware, or null
inline const glass::Vessel *thermometer_of(const Item &x) {
	const glass::Vessel *g = x.kind == Kind::Vessel && !x.glassware.empty() ? glass::find(x.glassware, x.nominal_ml) : nullptr;
	return g != nullptr && g->thermometer ? g : nullptr;
}

// (Stage 89) a syringe's nozzle and the tubing as a conduit's pieces (glassware's cm to the core's m)
inline Piece nozzle_of(const glass::Vessel &g) {
	return Piece{ g.nozzle_bore * 1e-2, g.nozzle_length * 1e-2 };
}
inline Conduit tubed(const glass::Vessel &from, const glass::Vessel &to) { // nozzle, tubing, nozzle
	Conduit c;
	c.pieces[0] = nozzle_of(from);
	c.pieces[1] = Piece{ glass::tubing_bore() * 1e-2, glass::tubing_length() * 1e-2 };
	c.pieces[2] = nozzle_of(to);
	c.count = 3;
	return c;
}
inline Conduit nozzle_alone(const glass::Vessel &g) {
	Conduit c;
	c.pieces[0] = nozzle_of(g);
	c.count = 1;
	return c;
}
// (Stage 780) a syringe's nozzle and, where it carries one, its pinhole plate after it: what any gas in it leaves by
inline Conduit nozzle_alone(const glass::Vessel &g, const Item &x) {
	Conduit c = nozzle_alone(g);
	if (const glass::Pinhole *hole = x.pinhole.empty() ? nullptr : glass::pinhole(x.pinhole); hole != nullptr) {
		c.pieces[1] = Piece{ hole->bore * 1e-2, hole->plate * 1e-2 };
		c.count = 2;
	}
	return c;
}
inline Conduit stopcock_of(const glass::Vessel &g) { // (Stage 101) a bell jar's stopcock, open
	Conduit c;
	c.pieces[0] = Piece{ g.stopcock_bore * 1e-2, g.stopcock_length * 1e-2 };
	c.count = 1;
	return c;
}

// a vessel with an outlet at its foot (Stage 52: a burette, a pipette): its glassware, or null
inline const glass::Vessel *outlet_of(const Item &x) {
	const glass::Vessel *g = x.kind == Kind::Vessel && !x.glassware.empty() ? glass::find(x.glassware, x.nominal_ml) : nullptr;
	return g != nullptr && g->outlet ? g : nullptr;
}

// (Stage 101) a bell jar: its glassware, or null
inline const glass::Vessel *chamber_of(const Item &x) {
	const glass::Vessel *g = x.kind == Kind::Vessel && !x.glassware.empty() ? glass::find(x.glassware, x.nominal_ml) : nullptr;
	return g != nullptr && g->chamber ? g : nullptr;
}

// whether an item holds matter of its own (a burner's cell is its flame, a viewer has none; Stage 184: its entry's,
// kinds.cpp)
bool holds_matter(const Item &x);

struct Event {
	int64_t step = 0;
	int64_t ticks = 0; // (Stage 115) when, on the clock
	std::string what;
	std::string item;
};

// One element of the trash (GAME_SPEC §13, Stage 34): an item, or a signal part with all it holds. An item
// remembers the square it stood on (none: it came from the cabinet); a part's square is its own.
struct Binned {
	std::string id;
	bool part = false;
	int col = -1, row = -1;
};

// (Stage 177) a double as its bits: bits() and from_bits() are state.hpp's, with the codecs that write the save

const char *const KIND_NAME[] = { "vessel", "balloon", "burner", "tray", "stopper", "viewer", "thermal", "balance", "spectrophotometer", "electrode", "multimeter", "supply", "led", "resistor", "rack", "centrifuge", "refractometer", "density_meter", "ultracentrifuge", "analytical_ultracentrifuge", "black_card", "water_tap", "mark" }; // (Stage 1559: mark)
const char *const PLACE_NAME[] = { "cabinet", "bench", "on", "under", "outbox", "trash", "in", "held", "lining" };

// A wall's glass (Stage 53): whether it loses to the room by its own outside (its species' conductivity and emittance
// known); the resistance of half a ring's glass to heat crossing it, m^2 K / W (none where its conductivity is not
// known); and a ring's own loss to the room, W/K: its side by natural convection into the room's air over the
// vessel's height (the boundary layer grows up the whole wall), the floor's base as a disc facing down, and each by
// radiation at its own temperature, through half its glass in series
inline bool owns_outside(const SpeciesDef &wall, double room_k) {
	return wall.conductivity > 0.0 && walls::emittance(wall.id, room_k) > 0.0;
}

inline double half_glass(const walls::Ring &r, const SpeciesDef &wall) {
	return wall.conductivity > 0.0 ? 0.5 * r.thickness_cm * 1e-2 / wall.conductivity : 0.0;
}

// (Stage 80) what a vessel's walls read, on a grid: a temperature to 0.01 K, a level to a micrometre, the water's
// activity to 1e-6, a pressure to 0.01 Pa. What they pass is worked out again only once what they read has moved on
// it: a convection's coefficient goes as dT^1/4, so 0.01 K at 10 K is 0.025 % of it
constexpr double WALL_GRID_K = 0.01, WALL_GRID_CM = 1e-4, WALL_GRID_ACTIVITY = 1e-6, WALL_GRID_PA = 0.01, WALL_GRID_SHARE = 1e-3;
inline double gridded(double v, double step) {
	return std::round(v / step) * step;
}

// (Stage 271, H3 off: `glass` false) the glass of no resistance, its film outside alone
inline double outside_of(const walls::Ring &r, const glass::Vessel &v, const SpeciesDef &wall, double wall_k, double room_k, bool glass = true) {
	const double half = glass ? half_glass(r, wall) : 0.0, rad = walls::radiation(walls::emittance(wall.id, wall_k), wall_k, room_k);
	const auto across = [&](double area_cm2, double h) { return area_cm2 > 0.0 && h > 0.0 ? area_cm2 * 1e-4 / (half + 1.0 / h) : 0.0; };
	const double base_m = 2.0 * std::sqrt(r.base_cm2 / PI) * 1e-2;
	return across(r.outside_cm2 - r.base_cm2, walls::into_air(v.height * 1e-2, wall_k, room_k) + rad) + across(r.base_cm2, walls::under_disc(base_m, wall_k, room_k) + rad);
}

// (Stage 53) the conductance along a vessel's glass between ring k-1's middle and ring k's, W/K
inline double ring_link_w_k(const std::vector<walls::Ring> &rings, size_t k, double conductivity) {
	const double dz = 0.5 * ((rings[k].to - rings[k].from) + (rings[k - 1].to - rings[k - 1].from)) * 1e-2;
	return conductivity * rings[k - 1].across_cm2 * 1e-4 / dz;
}

// (Stage 271, GAME_SPEC §13.19) a conductance no step's length tells from an infinite one, W/K: what an ideal limit
// joins by (a wall of no resistance, a bath that holds what it touches at its temperature). The network's solve is
// exact at any conductance (sim.cpp, conduct_heat)
constexpr double IDEAL_W_K = 1e6;
// (Stage 589) a non-metal's emittance where nothing is tabled of it: the thermal camera's (optics_scene.cpp, lwir_reflectance)
constexpr double NONMETAL_EMITTANCE = 0.9;
// (Stage 271) a vessel's wall's knobs off, as bits (H2 its capacity, H3 its glass's conduction, H4 its film, H5 its
// floor's boiling): what its walls are worked out at
enum WallIdeal : uint32_t { WALL_MASSLESS = 1, WALL_GLASS = 2, WALL_FILM = 4, WALL_NO_BOIL = 8 };

inline double number(const json &j, const char *key, double fallback) {
	return j.contains(key) && j.at(key).is_number() ? j.at(key).get<double>() : fallback;
}

// an amount as the bench gives it: a number, or (Stage 54: an unknown) a range [low, high] drawn once from the seed
inline double amount_of(const json &v, uint64_t seed, const std::string &key) {
	return rolled(v, seed, key); // (Stage 230: the roll named, lab/unknowns.hpp)
}

inline double mol_of(const SpeciesTable &table, SpeciesId id, const json &amount, uint64_t seed = 0, const std::string &key = "") {
	if (amount.contains("mol")) {
		return amount_of(amount.at("mol"), seed, key);
	}
	return amount_of(amount.at("g"), seed, key) / (static_cast<double>(table.molar_mass_ug(id)) * 1e-6);
}

// An item's footprint on the bench, in squares of the grid (GAME_SPEC §13):
// room for its body, what stands on its mouth starts above it, and a vessel's
// stand over a burner. A bench may give its own ("size").
// (Stage 182) a kind written as its components: its footprint (kinds.cpp); false for any other
bool kind_size(std::string_view kind, int &w, int &h);
inline void default_size(const std::string &kind, double volume_ml, bool condenser, int &w, int &h, const std::string &glassware = "") {
	// tall glassware (Stage 52): a burette, a pipette, a cylinder, a volumetric flask stand on narrow, tall footprints
	if (kind == "vessel" && (glassware == "burette" || glassware == "pipette" || glassware == "dropper" || glassware == "measuring_cylinder" || glassware == "volumetric_flask" || glassware == "test_tube" || glassware == "thermometer" || glassware == "centrifuge_tube" || glassware == "ultracentrifuge_tube" || glassware == "sector_cell")) {
		// (Stage 71) a test tube: one square wide; (Stage 423) a centrifuge tube as one
		w = glassware == "test_tube" || glassware == "thermometer" || glassware == "centrifuge_tube" || glassware == "ultracentrifuge_tube" || glassware == "sector_cell" ? 1 : 2;
		w = (glassware == "pipette" && volume_ml < 1.0) || glassware == "dropper" ? 1 : w; // (Stage 508) a micropipette: 125 mm of capillary
		// (Stage 100) a thermometer: its bulb and its stem over it, 22 cm
		// (Stage 508) an ultracentrifuge's tube: 51 mm and its cap
		h = glassware == "sector_cell" ? 1 : glassware == "pipette" && volume_ml < 1.0 ? 5 : glassware == "dropper" ? 6 : glassware == "ultracentrifuge_tube" ? 3 : glassware == "burette" ? 12 : glassware == "pipette" ? 11 : glassware == "thermometer" ? 7 : glassware == "test_tube" || glassware == "centrifuge_tube" ? 6 : volume_ml > 50.0 ? 8 : 6;
		return;
	}
	if (kind == "vessel" && glassware == "separating_funnel") {
		w = 3; // (Stage 569) 8 cm across, 29 cm tall
		h = 9;
		return;
	}
	if (kind == "vessel" && glassware == "filter_paper") {
		w = 2; // (Stage 1858) a folded paper: 5.5 cm across, under 5 cm tall
		h = 2;
		return;
	}
	if (kind == "vessel" && glassware == "bell_jar") {
		w = 5; // (Stage 102) a bell jar on its plate: 15 cm across and 25 cm tall
		h = 8;
		return;
	}
	if (kind_size(kind, w, h)) { // (Stage 182) a kind written as its components: its entry's footprint
		return;
	}
	if (kind == "burner") {
		w = h = 3; // the burner and its valve beside it
	} else if (kind == "spirit_burner") {
		w = h = 2; // (Stage 124) a spirit burner: its glass lamp and its wick
	} else if (kind == "oven") {
		w = 4; // (Stage 85) a drying oven's shelf
		h = 2;
	} else if (kind == "lamp") {
		w = 2; // (Stage 85) a discharge lamp: its tube upright on its base
		h = 5;
	} else if (kind == "stopper") {
		w = h = 1;
	} else if (kind == "balloon") {
		w = 4;
		h = 5;
	} else if (condenser) {
		w = 2;
		h = 5;
	} else if (volume_ml < 100.0) {
		w = 2;
		h = 6;
	} else {
		w = 3;
		h = 7;
	}
}

} // namespace


inline namespace lab_impl {

inline std::string text_of(const std::string &format, double v) {
	char buffer[256];
	std::snprintf(buffer, sizeof buffer, format.c_str(), v);
	return buffer;
}
inline std::string text_of(const std::string &format, double v, double w) {
	char buffer[256];
	std::snprintf(buffer, sizeof buffer, format.c_str(), v, w);
	return buffer;
}

// a species as the readout names it: "CuSO4.5H2O(s)"
inline std::string named(const SpeciesTable &table, SpeciesId s) {
	const SpeciesDef &def = table.species(s);
	static const char *const PHASE[] = { "s", "l", "g", "aq" };
	return chem::written(def.formula) + "(" + PHASE[static_cast<int>(def.phase)] + ")";
}

} // namespace

struct Lab::Impl {
	// (Stage 108) whether what is on a vessel's mouth joins it to something: a stopper in its mouth moves with it (a
	// stoppered flask is carried), what else is on it (a balloon, a syringe, tubing) holds it where it is
	bool joined(const Item &x) const { return x.holds >= 0 && items[static_cast<size_t>(x.holds)].kind != Kind::Stopper; }
	// (Stage 437, GAME_SPEC §13 "Places") a piece of glassware resting on another's mouth, neither a drain nor a joint: the
	// other's index, or -1
	int rests_on(const Item &x) const {
		return x.place == Place::On && x.on >= 0 && x.kind == Kind::Vessel && !x.glassware.empty() && x.joint.index < 0 && x.drains_to < 0 ? x.on : -1;
	}
	// how deep it sinks into that mouth, cm over its base (glass::rests_at; 0 where it rests on nothing)
	double rest_depth(const Item &x) const;

	std::optional<Simulation> sim;
	// (Stage 148, GAME_SPEC §13, A lab's tables) what the lab was opened on: its species table (the caller's to keep
	// alive) and its own copy of the reactions, in the order given (the simulation keeps only its rated and its fast)
	// (Stage 362) the tables it runs on: those opened on, or their model's (the bench's model knobs off: an ideal
	// solution, SpeciesTable::idealised), what the world and the simulation read
	const SpeciesTable *own_table = nullptr;
	std::vector<Reaction> own_reactions;
	// (Stage 362) the tables the lab was opened on (what a save names, a supply's pattern is built on, a lab opened from
	// this one is given), and each model of them made: built when first asked, kept while a lab or a copy of it holds them
	// (a world's and a view's pointer to one stays good)
	const SpeciesTable *opened_table = nullptr;
	std::vector<Reaction> opened_reactions;
	const chemdata::ModelName *opened_model = nullptr; // (Stage 1225) the model they are of (null: the official), the caller's as its table
	std::vector<std::pair<SpeciesId, SpeciesId>> deposits; // (Stage 425) of them: a gas that settles on a cold wall, its solid there
	std::vector<std::vector<int32_t>> deposits_of; // (Stage 441) by species: the places in `deposits` that name it, ascending
	struct Models {
		struct Made {
			SpeciesTable table;
			std::vector<Reaction> reactions;
		};
		std::mutex lock;
		std::map<int, std::unique_ptr<Made>> made; // by the parts' bits (chem::IdealParts::bits)
	};
	std::shared_ptr<Models> models;
	// the parts of the model the bench's model knobs leave out; (Stage 370) those `off` says are off, by a knob's id
	chem::IdealParts model_parts() const;
	static chem::IdealParts ideal_parts(const std::function<bool(const char *)> &off);
	// (Stage 362, GAME_SPEC §13.19 "Model knobs") the tables run on made those of `parts`, the world and the simulation
	// taken to them between steps where they change (chem::Simulation::retable). (Stage 370) `warn`: a person's switch,
	// a Warning noted for each item whose temperature it moved (its energy held, the new model reads it as another
	// temperature: a sealed vessel's volumes, since Stage 341 a solution's heat of dilution); the switch is theirs to
	// take or to undo (none at a load or an open: what was made under the model is read by it)
	// (Stage 386, GAME_SPEC §7 "Instant and inert reactions") and the reactions given to the simulation each at its law:
	// `instant` the bench's K1 off (every crystallization and dissolution a fast equilibrium), `laws` over it
	void retable(chem::IdealParts ideal, bool instant, bool warn = false);
	void retable(bool warn = false) { retable(model_parts(), knobs.count(knobs::id_of(knobs::Knob::Instant)) != 0, warn); }
	// (Stage 386) a reaction's law where a person set it (the `law` command, a bench's "laws"): held at its rate (under
	// K1 too), a fast equilibrium, or left out; none set: the table's, K1's over it. `own_laws` what own_reactions were
	// given by, a letter for each of the tables' reactions in their order ('.' its table's, 'i' instant, 'x' inert)
	enum class Law : uint8_t { Rated, Instant, Inert };
	std::map<std::string, Law, std::less<>> laws;
	std::string own_laws;
	// (Stage 525) which of own_reactions are a change of phase of one species to one gas (a liquid's, a dissolved gas's):
	// what a puddle's surface is asked of
	std::vector<size_t> phase_changes;
	std::vector<std::pair<size_t, int32_t>> tested_salts; // (Stage 880) and which put a salt together out of its ions whose row says where that was tested
	void take_reactions(std::vector<Reaction> reactions); // own_reactions, and those
	mutable std::shared_ptr<const std::vector<LabView::LawView>> laws_view; // the view's list, kept while what it says stands:
	mutable std::string laws_view_of; // own_laws as it was made of, and K1
	static const char *law_name(Law l) { return l == Law::Rated ? "rated" : l == Law::Instant ? "instant" : "inert"; }
	static std::optional<Law> law_of(std::string_view name);
	// whether K1 makes a reaction instant: a crystallization or a dissolution (the surface law, its solid dissolving at
	// transport's pace or nucleating)
	static bool crystallizes(const Reaction &r);
	// the reactions `r` given to the simulation at `want`'s laws, over `table`
	static std::vector<Reaction> given(const SpeciesTable &table, const std::vector<Reaction> &r, const std::string &want);
	// takes what it is opened on; false, with the reason: no species table, or a reaction of another
	bool take_tables(const Tables &given, std::string &why);
	Tables tables() const { return Tables{ opened_table, opened_reactions, opened_model }; }
	Tables run_tables() const { return Tables{ own_table, own_reactions, opened_model }; }
	std::span<const Reaction> reactions() const { return own_reactions; }
	// a view of nothing that names the lab's table (what a quantity's label reads a species' name by)
	LabView named_view() const {
		LabView v;
		v.table = own_table;
		return v;
	}
	std::vector<Item> items;
	// Supplies (GAME_SPEC §13, Stage 61): what the bench gives without a square. Each is a template in a world of its
	// own (a bench of it alone, never stepped), no part of the room's world until a copy of it is taken out; it never
	// runs out. Its bench entry as written (what a save keeps), and how many copies it has had.
	// (Stage 188) A supply's template, a pattern: built once and shared, by every copy of the lab and, through a cache
	// of the process, by every lab opened or loaded with the same bench of it alone on the same tables (while one
	// holds it). Never changed once built: a copy taken out reads it. A view of it fills its caches, so a view takes
	// `viewing` (the labs that share it may be on other threads).
	struct Pattern {
		std::unique_ptr<const Lab> lab;
		mutable std::mutex viewing;
		// (Stage 512) its view, taken once (under `viewing`): a template stands as it was built, so every view of it is this
		mutable std::optional<ItemView> viewed;
	};
	struct Supply {
		std::string id;
		json spec;
		json alone; // the bench of it alone its template is made of (what a save keeps)
		std::shared_ptr<const Pattern> made;
		int copies = 0;
		int stock = -1; // (Stage 1206, GAME_SPEC §13.10) how many copies the bench gives (-1: no end)
	};
	std::vector<Supply> supplies;
	// (Stage 198, GAME_SPEC §13, A bench written back) the bench the lab was opened from (null: loaded from a save), and
	// every command it took since, while no time had passed: Lab::bench writes them as one bench
	json opened;
	std::vector<json> arranged;
	// (Stage 220, GAME_SPEC §13.11) what each of those commands made, by id: the items it brought (a copy taken out), and
	// "" where it made anything else (a part, a tubing): Lab::bench's items form folds only a copy alone
	std::vector<std::vector<std::string>> arranged_made;
	// (Stage 188) the tables as a pattern's key names them: the species table (the caller's, by where it is) and each
	// reaction (its id, its law, its terms, its constants)
	std::string tables_key() const;
	// (Stage 188) the pattern of a bench of a supply alone on the lab's tables (`key`: tables_key()): the one a lab of
	// the process holds, else built (null, with the reason, where the bench is not one)
	std::shared_ptr<const Pattern> pattern_of(const json &alone, const std::string &key, std::string &why) const;
	// (Stage 188) the lab copied: Lab::copy
	std::unique_ptr<Lab> copied() const;
	// the ledger of the world's boundary (Stage 61, C9): the totals of what was supplied to it and retired from it
	Totals supplied, retired;
	std::string last_taken; // the last copy taken out of Supplies
	int find_supply(std::string_view id) const;
	// Storage's first free slot (Stage 61: the outbox, as many slots as it needs): one no item is in and no goal is on
	int storage_slot() const;
	// an item put aside in Storage (Stage 61: what went to the cabinet before), off the grid
	void to_storage(Item &x);
	// A copy of a supply taken out into the room's world (Stage 61): its template's own cells added and supplied as
	// they are there (at the room's temperature, as the bench describes them), each layer under the cell over it, its
	// edges joined to the room, the room's air and the mains as the loader joins them; in Storage until a command puts
	// it elsewhere. Its id the supply's, or the first of id2, id3... that names nothing.
	int take(size_t s, std::string &why);
	// (Stage 1858) a copy of a pattern's one item `of` put into the world and into Storage: its index (-1, with the reason)
	int graft(const Pattern &pattern, const std::string &of, std::string &why);
	// a command's item that is not yet in the world: a supply of that id, taken out (to Storage, from where the
	// command puts it: Stage 61), so a bench's commands name what its cabinet held as they did
	int find_or_take(const std::string &id, std::string &why);
	std::vector<Event> events;
	int cols = 56, rows = 30; // the bench's grid, in squares (Stage 134: 191 x 102 cm unless a bench says)
	// readings (GAME_SPEC §13, Stage 50): by instruments, or the truth; the seed the instruments' offsets and a hand's
	// misses are drawn from
	bool instruments = false;
	uint64_t seed = 0;
	// (Stage 1367, GAME_SPEC §13.24) the bench's "products_hidden": a reaction sign's panel names what is consumed and
	// not what forms (a puzzle's: the player finds out)
	bool products_hidden = false;
	// (Stage 340) the hand's amounts drawn so far: the key a hand's miss is drawn with, so that it follows what the hand
	// did and not how many steps the world took meanwhile
	int64_t hands = 0;
	// (Stage 269, GAME_SPEC §13.19) the bench's knobs: only those off. Not saved: `knobs_were`, what the masks were last
	// resolved for (the world's topology, its edges, the knobs' revision); `knobbed`, what the knobs set may stand in
	// the world though none is set now (a knob set on again, a lab loaded or built: its first step resolves them)
	knobs::Settings knobs;
	// (Stage 360, GAME_SPEC §13.19) the bench's areas: a rectangle of its squares each, with knobs over the bench's for
	// what stands in it (an item's own over them); the one listed later over one it overlaps
	struct Area {
		int col = 0, row = 0, w = 1, h = 1;
		knobs::Settings knobs;
	};
	std::vector<Area> areas;
	// the area an item stands in (the last that holds its footprint's centre; one with no square, its host's): -1, none
	int area_of(const Item &x) const;
	bool area_square(const Item &x, int &col, int &row) const;
	// (Stage 360) what each item's area is, as a number: the masks resolved again where it changes (an item carried
	// across an area's edge)
	uint64_t areas_stood() const;
	bool off_anywhere(const std::string &id) const;
	uint64_t knob_revision = 1;
	std::array<uint64_t, 4> knobs_were{};
	bool knobbed = true;
	// (Stage 214, GAME_SPEC §13.10) what the files it was opened from keep from view: the screen's limits, and
	// `sensing` (monitors, controllers and goals by instruments: Impl::reading)
	Limits limits;
	// (Stage 1170, R-LESSON-2) a secret bench's goals were met: its vessels tell what they hold from then on
	bool secret_solved = false;
	// (Stage 1644, found in review) the bench was ONCE solved: every game goal met at some detection. A latch, saved,
	// because a loss unmeets the goals that were met -- lifting the hot beaker takes it off its mark in the same
	// command that scalds the hand -- so reading the goals at the fall always says "not solved" and tells a player who
	// has solved the puzzle to start it again.
	bool solved_once = false;
	void open_if_solved();
	bool secret_now() const { return limits.secret && !secret_solved; }
	// the notebook (Stage 54): what was recorded, and the loggers
	std::vector<NoteEntry> notebook;
	std::vector<NoteLogger> loggers;
	CellId air;
	CellId room;
	// (Stage 1220, GAME_SPEC §13.24 "Safety") the person at the bench: the lungs' bar, full at 1 and empty at 0 (state),
	// what the room's air is worth now (1 clean, 0 at the long-term limits; from the air each step, not state), and the
	// level each has spoken at, so it is said once (0 nothing, 1 warned, 2 in danger)
	double lungs = 1.0; // (the room's air is read from the air itself: breathed_air, LabView::room_air)
	int lungs_said = 0, room_said = 0;
	// (Stage 1550) the person's other three bars and what they wear. The three heal by the lungs' own law and nothing
	// harms them yet: the gloves wait on the burn table (Stage 1551), the goggles and coat on the spill stage.
	// (named *_bar: `hands` is already the hand's count of amounts, Stage 340)
	double eyes_bar = 1.0, body_bar = 1.0, hands_bar = 1.0;
	int eyes_said = 0, body_said = 0, hands_said = 0;
	double caution_bar = 1.0; // (Stage 1874) how carefully dangerous things are held: no injury (src/lab_safety.cpp)
	std::set<std::string> worn; // goggles, lab_coat, gloves, gas_mask
	std::set<std::string> gear; // what this bench offers to wear
	void breathe(double seconds);
	// what the air does to them over a step (src/lab_safety.cpp). Returns the ROOM's bar, from every gas; `harm` and
	// `lungs_share` are what reaches the PERSON, so a worn mask filters those two and never the room's (Stage 1550).
	double breathed_air(double &harm, double *lungs_share = nullptr) const;
	double grip_wall(const Item &i, const shock::Material *&m) const; // (Stage 1708) the hottest gripped ring, -273.15 with none
	double item_burn(const Item &i) const; // (Stage 1708) one item's burn on a bare hand a second (held_burn's, gloves aside)
	bool carry_burns_bare(const Item &i) const; // (Stage 1888) bare hands, and a short carry would take a hundredth of their bar
	bool burns_to_hold(const Item &i) const; // (Stage 1883) its gripped wall past the one-minute burn threshold, gear or none
	double held_caution() const; // (Stage 1874) what is held without the gear it asks takes from the caution bar, a share a second
	std::set<std::string> hold_asks(const Item &i, bool *corrosive = nullptr) const; // (Stage 1708) the worn pieces holding this item asks, from its hazards
	void track_hold(Item &i, bool lifting, bool led = false); // (Stage 1883: led, a lesson told the lift) (Stage 1708) the item's hazardous hold, a step of it
	double held_burn() const; // (Stage 1551) what the hands are holding takes from their bar, a share a second
	bool unsafe() const {
		double harm = 0.0;
		return lungs <= 0.0 || breathed_air(harm) <= 0.0;
	}
	CellId mains; // what does the stirrers' work (Stage 32); none in a save from before it
	Totals genesis;
	bool check = checks_allowed();
	bool unchecked = false; // (Stage 1155) set_unchecked's: no check, whatever is asked
	// (Stage 149) a host's clock for a step's cost by its parts (none: nothing measured), and what the lab's own
	// passes around the core's step and its checks of a trace have taken. Not state.
	const std::function<void()> *after_step = nullptr; // (Stage 527; while Lab::command runs one that steps: not state)
	double (*cost_clock)() = nullptr;
	Journal *journal = nullptr; // (Stage 186) what records everything done to the lab (Lab::set_journal). Not state.
	double cost_lab = 0.0, cost_check = 0.0;
	uint64_t stamp = next_stamp(); // (Stage 68: Lab::stamp)
	bool broken = false;
	// (Stage 822) what stopped the lab, where it stopped on an invariant (null: it did not): the catalogue's id, the step
	// and the lab's tick, the cell and its name where the violation names one, the vessel, the readout's message.
	// Kept in a resume point and logged by the host, so a stopped lab is replayed knowing what failed. Not state.
	json failure;
	int64_t step_began = -1; // (Stage 822) the lab's clock as the last step began (a failure's "from_ticks"). Not state.
	// (Stage 822) the lab stopped on VIOLATION (WHY: the refusal said) (an invariant's text, its id first: "C2: step 41: ..."), in VESSEL where
	// one is known: broken, the refusal said, the notice given, the failure kept. False, for the step's return.
	// NOTICED: the danger notice given (the controls' G1 gives none, as before).
	bool stop(std::string &why, const std::string &violation, const std::string &vessel = {}, bool noticed = true);
	void keep_failure(const std::string &violation, const std::string &vessel, const std::string &message);
	std::optional<Reason> refusal_kept; // (Stage 180) the last command's reason, where it was refused (Lab::refusal)
	// a command has moved matter since the last step ended: a step is in
	// progress, and a change of connections waits for its end
	bool mid_step = false;
	bool untraced = false; // the last step was unchecked
	// signals (GAME_SPEC §13.3)
	std::vector<Part> parts;
	std::vector<Wire> wires;
	std::vector<Rig> rigs;
	std::vector<ControlSetting> controls;
	int64_t made[PART_KINDS] = {}; // the parts made of each kind, for their names
	// the trash (GAME_SPEC §13, Stage 34): what was put in it, oldest first. An item in it is in the world as one
	// in the cabinet is. A part in it, with all it holds, is out of `parts`: nothing evaluates it and it signals
	// nothing; the wires and the resets among what a circuit holds are kept beside it
	std::vector<Binned> trash;
	std::vector<Part> binned;
	std::vector<Wire> binned_wires;
	std::vector<Rig> binned_rigs;
	bool rang = false; // an alarm started ringing in the last step
	// (Stage 117, GAME_SPEC §3, The step's length) the guide's next step, in ticks: grown while what happens is slow,
	// cut where it is fast; 1/60 s again after a command. State: a save holds it, the digest takes it
	int64_t guide = STEP_TICKS;
	// (Stage 404) what the last step of a watched run read of its watches before it, and how long it was: the rate
	// that tells the next step where they will be met. Saved as the guide is: a run in pieces, or from a save, steps
	// as the run straight through does
	struct LastWatch {
		std::vector<Watch> until;
		std::vector<double> before;
		int64_t h = 0;
		bool operator==(const LastWatch &) const = default;
	};
	LastWatch last_watch;
	// goals (GAME_SPEC §13.5): the bench's, then the player's; `met` as last noticed
	std::vector<Goal> goals;
	std::vector<Goal> spoils; // (Stage 1209, GAME_SPEC §13.5) the mistakes the bench declares: each spoils it once met
	int64_t goals_made = 0;
	// notices (GAME_SPEC §13.4): what happened, and what the detectors last saw
	std::vector<Notice> notices;
	size_t notices_read = 0; // what the notice parts have read
	std::string person_said; // (Stage 1713) the last words about the person's gear (a lift's, a put-down's), and how many were said: the screen tells each once
	uint64_t person_said_n = 0;
	std::vector<uint8_t> present; // item * species: a solid, liquid or dissolved species is there
	std::vector<uint8_t> running; // item * reaction with a rate law: it runs there (1; Stage 514: 2, nothing moved in the last reading)
	std::vector<uint8_t> boiling, full; // per item
	std::vector<uint8_t> pressed, flowing; // per item (Stage 28): a sealed vessel near what gives way; a pour running
	std::vector<std::string> untested; // (Stage 880) "vessel|salt": told that it is past the range its dissolving was tested in
	std::vector<double> water_g; // per item (Stage 28): its liquid water at the last reading
	std::vector<uint8_t> touched; // per item: matter moved in or out by hand since the last reading
	double tray_g = 0.0; // what the tray held at the last reading
	bool restored_notices = false; // a load found them in its save
	// (Stage 1165, GAME_SPEC §13.24 Reaction signs) each cell's reactions' extents (StepFlows::extent, summed as each step
	// ends), a quarter of a lab-second a slot (READ_EVERY), the last lab second's and the quarter filling: `sign_now`
	struct SignQuarter {
		std::vector<chem::SparseCounts> extent; // by cell, then the simulation's reaction (rated, then the equilibria)
		double seconds = 0.0; // the steps' summed
	};
	static constexpr size_t SIGN_QUARTERS = 5;
	std::array<SignQuarter, SIGN_QUARTERS> sign_quarters;
	size_t sign_now = 0;
	// (Stage 1542) a sign judged too small beside its vessel's largest (by the vessel's first cell and the reactions it joins:
	// "cell|id id") keeps the amount it turned then, mol/s: it is told only once it has grown to twice that, so a sign's being
	// told does not flicker as the vessel's largest wanes (a bath's freezing turning to melting, its steam told for four seconds)
	mutable std::map<std::string, double> sign_untold;
	// (Stage 1391, GAME_SPEC §13.32 The calculator) every step's extents summed since Lab::keep_totals (none, as opened)
	std::optional<SignQuarter> sign_total;

	const SpeciesTable &table() const { return *own_table; } // (Stage 148: the world's own, sim->world().species())
	// (Stage 589, GAME_SPEC §6 "What lies in a vessel") what a vessel's walls meet of what lies in it, by species, made
	// once for its table: a solid's grains' conductivity, W/m K (its own measured, else its class's middle: the metals' or
	// the rest's measured), and a solid's or a liquid's emittance (as the thermal camera sees it: its long-wave emissivity
	// tabled, else from its long-wave n + ik, else its class's: the metals' tabled middle, a non-metal's 0.9)
	struct Inside {
		std::vector<double> grain_k, emittance;
	};
	mutable std::optional<Inside> inside_made;
	const Inside &inside() const;
	World &world() { return sim->world(); }
	const World &world() const { return sim->world(); }

	int find(const std::string &id) const;

	int find_part(const std::string &id) const;
	int find_binned(const std::string &id) const;
	// a name in use: an item's, a part's, or that of a part in the trash
	bool taken(const std::string &id) const { return find(id) >= 0 || find_part(id) >= 0 || find_binned(id) >= 0 || find_supply(id) >= 0; }
	// the name of what standing_in found: an item, or a part after the items
	const std::string &name_of(int index) const {
		return index < static_cast<int>(items.size()) ? items[static_cast<size_t>(index)].id : parts[static_cast<size_t>(index) - items.size()].id;
	}

	// ------------------------------------------------------------- signals (§13.3)

	// a monitor's reading of one item, from what the view would show of it
	static constexpr const char *ANY_VESSEL = "any"; // (Stage 1840) a spoil's "item": whichever vessel its terms all hold of
	std::optional<double> reading(const Quantity &q) const;
	double level_grams(SpeciesId s, bool stored) const; // (Stage 1783) in every vessel but what is thrown away, and (Stage 1840) with what is put away or without
	std::optional<double> watch_reading(const Quantity &q) const; // (Stage 404)
	bool item_read_view(const Quantity &q) const;
	// the view a monitor read last, and of what at which step (a command between steps does not change the step: it
	// is dropped there, below)
	struct ReadView {
		bool valid = false;
		uint64_t step = 0;
		int item = -1;
		bool bubbling = false, lit = false;
		LabView view;
	};
	mutable ReadView read_view;
	// (Stage 161) a vessel's speciation (Simulation::speciation of its cell, or of its column as a whole), kept while
	// its cells stand as they are (each one's revision): what its pH and its conductivity are read of
	mutable std::map<int32_t, std::pair<std::vector<uint64_t>, std::vector<double>>> speciated;
	const std::vector<double> &speciation(const Item &item, const CellState &cell) const;
	// (Stage 246, GAME_SPEC §13.1 Supplies' tabs) a dry supply's pH in water: 1 g of what it holds in 100 g of water at
	// 25 C, as a supplier's sheet states a solid's (10 g/L), the solve of the fast reactions and of each crystal's
	// dissolving (rated, Stage 57, but at its balance in a sheet's flask); none where it holds a liquid, or nothing
	// dissolves to a pH. Kept while its cell stands as it is: worked out as the bench is first viewed, never again
	mutable std::map<int32_t, std::pair<uint64_t, std::optional<double>>> in_water;
	std::optional<double> ph_in_water(const Item &item, const CellState &cell) const;

	// ---- the notebook (GAME_SPEC §13, Stage 54)
	// what is read of a quantity now, as the notebook writes it: by instruments an instrument's reading, or none
	std::optional<double> note_reading(const Quantity &q, bool &instrument) const;
	bool record_note(const Quantity &q, const std::string &label, std::string &why);
	std::string label_of(const Quantity &q) const { return label(named_view(), q); }
	static bool quantity_of_command(const json &c, Quantity &q, std::string &why);
	// the loggers whose time has come record (at the end of a step)
	void follow_loggers();

	// ---- goals (§13.5)
	int find_goal(const std::string &id) const;
	int goal_in(int slot) const;
	// what is handed in to a slot; -1 for nothing
	int held_in(int slot) const;
	// met now: a slot holds an item, and every term holds of it
	bool goal_met(const Goal &g) const;
	void goal_progress(Goal &g, bool track = true) const; // (Stage 1227; track false after a load: the history of a solid's limit stays as saved, Stage 1758)
	bool goal_turn(const Goal &g) const; // (Stage 1829) the goal it comes after has been reached, or it comes after none
	bool goal_holds(const Goal &g) const; // (Stage 1169) its terms, now, of what it judges
	// a goal becoming met, or no longer met, is news
	void detect_goals(bool quiet);
	static bool safety_bar(const std::string &what); // (Stage 1644) one of the person's four bars
	// (Stage 1644) its safety terms' worst readings kept; `fell` gathers, per bar, whether it had already fallen past
	// what is asked of it and whether it has now, so the telling is once for the bench and not once for every goal
	void keep_worst(Goal &g, std::map<std::string, std::pair<bool, bool>> &fell);
	static std::string said_fell(const std::string &what, bool solved); // (Stage 1644) why a safety goal is lost, in one place
	bool all_goals_met() const; // (Stage 1644) every game goal met, as the last detection left them
	// a goal's terms, read: a quantity of what is handed in, compared
	bool terms_from(const json &j, std::vector<GoalTerm> &out, std::string &why, bool own_items = false) const; // (`own_items`: a spoil's, Stage 1840)
	static json terms_json(const std::vector<GoalTerm> &terms, bool exact);
	static bool slot_of(const json &c, int &slot, std::string &why);
	json goals_json(bool exact) const;
	json spoils_json(bool exact) const; // (Stage 1209)
	bool spoils_from(const json &list, std::string &why);
	void sort_goal(Goal &g, bool quiet, bool judge = true); // (Stage 1825) a sorting goal: what stands in its rectangle, judged once
	bool sort_from(const json &j, GoalSort &out, std::string &why) const;
	bool goals_from(const json &list, int64_t count, std::string &why);

	// a control's value now; none when it is not one of the lab's
	// an upright bottle's screw cap (Stage 28): one that fits it, nothing else on its mouth, not upside down
	bool screw_cap(int i) const;
	std::optional<double> control_now(const std::string &item_id, const std::string &control) const;

	// a control that is another now (Stage 28: a cap upside down, an orifice, and upright, a screw cap): its last setting gone
	void forget(const std::string &item_id, const std::string &control) {
		controls.erase(std::remove_if(controls.begin(), controls.end(), [&](const ControlSetting &c) { return c.item == item_id && c.control == control; }), controls.end());
	}

	void record(const std::string &item_id, const std::string &control, double value, const std::string &by);

	bool trial = false; // a copy a controller's trial runs (Stage 28)

	// what a signal part is doing, for the debug panel (Stage 28)
	std::vector<std::string> part_facts(const Part &p) const;

	// what a controller's sensed item holds, as re-tuning compares it (Stage 28): its contents' mass, its heat
	// capacity, the materials there
	void basis_of(const std::string &id, double &g, double &cp, uint64_t &has) const;

	// Each reading (Stage 28): a controller tunes again where what it controls has changed since its trial (by a
	// tenth of its contents' mass or of its heat capacity, or a material come or gone), once no pour into it or
	// from it runs, its level carried over (no bump: its integral set to give it).
	void watch_controllers();

	// A controller tunes itself (§13.3, Stage 26): what it controls, tried on two copies of the lab as it
	// stands, every control rigged from it held full on in one and off in the other, read each second until the
	// difference reaches half again the distance to the target, or levels off, or an hour passes; fitted, and
	// SIMC's gains for its speed. Untuned, with the reason, when there is nothing to try or nothing moves.
	// The trial runs beside the lab, TRIAL_PER_STEP of its seconds at each of the lab's steps (Stage 39): a
	// controller set or rigged is untuned until it ends; one tuned before (`again`, what it controls changed)
	// keeps its gains until the new, then takes them with its level carried over.
	struct Trial {
		Trial() = default;
		Trial(const Trial &other); // (Stage 188) its copies copied, each a trial's as a load makes it (Lab::copy)
		Trial &operator=(const Trial &) = delete;
		Trial(Trial &&) = default;
		Trial &operator=(Trial &&) = default;
		std::string part;
		std::unique_ptr<Lab> copies[2];
		std::vector<double> t, r; // each second's difference, on less off
		double distance = 0.0; // from the target, as it started
		double basis_g = 0.0, basis_cp = 0.0; // what it was tried on
		uint64_t basis_has = 0;
		bool again = false;
	};
	std::vector<Trial> trials;
	// (Stage 300, GAME_SPEC §13.20) the ideal lab of a pair: the same lab with a preset's knobs off, given every command
	// this one is given and run to its clock; how it was made (its `shadow` command's preset and knobs). None: no pair
	struct Shadow {
		Shadow() = default;
		Shadow(const Shadow &other); // its lab copied (Lab::copy)
		Shadow &operator=(const Shadow &) = delete;
		Shadow(Shadow &&) = default;
		Shadow &operator=(Shadow &&) = default;
		std::unique_ptr<Lab> lab;
		json made = json::object();
	} shadow;
	// (Stage 300, D32) the commands this lab gave its ideal lab since the pair was made, copied or loaded (not state); on
	// an ideal lab, those it was given; the ideal lab's verdict on the last command, where it refused it
	uint64_t pair_given = 0, pair_taken = 0;
	std::optional<Reason> ideal_refused;
	bool cmd_shadow(const json &c, std::string &why);
	// (Stage 300) the ideal lab made from this one as it stands: its knobs as `made` says (a preset, knobs); null with why
	std::unique_ptr<Lab> make_ideal(const json &how, std::string &why) const;
	// (Stage 300, D32) the lab behind run to the other's clock; then the pair held to D32 (broken where it fails)
	bool pair_clock(const Lab::RunOptions &o, std::string &why);

	int trial_of(const std::string &part) const;
	void drop_trial(const std::string &part);

	void tune(int at, bool again = false);

	// a trial's next second; true when it has ended
	static bool trial_second(Trial &trial, const Quantity &q);

	// every trial on by its seconds for this step, and those ended fitted (Stage 39)
	void run_trials();

	// a trial ended: fitted, and SIMC's gains for its speed
	void trial_ended(int at, const Trial &tried);

	// a control set, at a step boundary, by a rig or by the player's command;
	// false when it cannot be set now (a vessel off the bench is not stirred)
	bool set_control(const std::string &item_id, const std::string &control, double value, const std::string &by);

	// a notice part's text in a notice's words, whatever their case (Stage 28)
	static bool contains_text(const std::string &says, const std::string &text);

	// the signals at a step's end; false when an invariant fails
	bool signals_step(std::string &why);

	// a rig's setting for its control, from a command: true or "stir"/false or "stop", a valve's 0 to 1, true or "reset"
	static bool setting_of(const std::string &control, const json &j, std::optional<double> &out, std::string &why);

	// a part named by a command's field, of the kind wanted (any kind when none)
	bool part(const json &c, const char *key, std::optional<PartKind> kind, int &index, std::string &why) const;

	// the signals as JSON: for a report (plain numbers), or a save (`exact`: numbers as their bits)
	json signals_json(bool exact) const;
	// parts, with the wires and the rigs from them: the lab's, or the trash's (Stage 34)
	static json links_json(const std::vector<Part> &parts, const std::vector<Wire> &wires, const std::vector<Rig> &rigs, bool exact);

	// a save's signals, back
	bool signals_from(const json &j, std::string &why);
	// a save's parts, wires and rigs, back: the lab's, or the trash's (Stage 34)
	static bool links_from(const json &j, std::vector<Part> &parts, std::vector<Wire> &wires, std::vector<Rig> &rigs, std::string &why);

	// ---- the trash (GAME_SPEC §13, Stage 34)

	// in the trash: an item, a part, or a part in a circuit that is
	bool in_trash(const std::string &id) const {
		const int i = find(id);
		return (i >= 0 && items[static_cast<size_t>(i)].place == Place::Trash) || find_binned(id) >= 0;
	}
	// its place in the trash's history; -1 for what is not an element of it
	int trash_at(const std::string &id) const;
	// the first of a command's names that is in the trash
	bool names_trashed(const json &c, std::string &id) const;
	bool names_clamped(const json &c, std::string &id) const; // (Stage 1199) what the command would lift, clamped
	// A part into the trash, with all it holds: out of the lab's parts, its settings kept. Its wires and rigs come
	// off the lab and are kept beside it, those to anything outside it too (Stage 38: until then those were taken
	// off for good, as `scrap` takes them). It signals nothing there: its signal off, an alarm quiet, a monitor's
	// last reading forgotten, a controller untuned (its rigs are off, as after `unrig`); a timer keeps what is
	// left of it.
	void bin_part(const std::string &id);
	// A part out of the trash, with all it holds: among the lab's parts again (the last of them). With
	// `scrapped`, gone for good instead. Then every wire and rig kept in the trash whose two ends are on the lab
	// again comes back (Stage 38): the part's own, and those to what was outside it, now or once that is
	// restored too; those to what is gone go with it. A controller rigged again tunes itself, as when it is rigged.
	void unbin_part(const std::string &id, bool scrapped);
	// an element leaves the trash's history
	// an item out of the trash (Stage 61: it thaws, as it was when it went in)
	void forget_trash(const std::string &id);
	// the cells an item is made of (Stage 61): its own cell (a burner's flame, a reservoir, is none), its rings and
	// its column's layers
	std::vector<CellId> own_cells(const Item &x) const;
	// In the trash an item is frozen (Stage 61): it takes part in nothing, as it was put in; out of it, it thaws
	bool freeze_item(Item &x, bool on, std::string &why);
	// Emptied out of the trash (Stage 61): everything it holds leaves the world (the ledger counts it: C9), and it is no
	// longer an item
	bool retire_item(Item &x, std::string &why);
	// Past its capacity the oldest leaves the trash for good: an item out of the world (Stage 61), a part scrapped with
	// all it holds.
	void trim_trash();
	// the trash as JSON: its history, and the parts in it with what is kept beside them
	json trash_json(bool exact) const;
	bool trash_from(const json &j, std::string &why);

	// ---- drains (§6, §13): a vessel under another's outlet leaves it when either is moved
	// away, stowed or handed in; the drain comes off at a step boundary
	// the volume of a cell's liquid species at its temperature, m^3 (what a pour's amount is of; Stage 67: grown with it)
	double liquid_m3(CellId cell) const { return liquid_m3(world().snapshot_cell(cell), volume_kelvin(cell)); }
	double liquid_m3(const CellState &state, double kelvin) const;
	// the temperature a cell's volumes are read at: its own, or 25 C where it has none (an empty one)
	double volume_kelvin(CellId cell) const {
		const double t = kelvin(cell);
		return t > 0.0 ? t : T0;
	}
	// A vessel into a pouring position over another (GAME_SPEC §13, Stage 27): held, or upside down with its cap
	// shut; a drain from it into the other, its rate set each step
	bool start_pour(int thing, int over, bool inverted, std::string &why);

	// A pour ends (GAME_SPEC §13, Stage 27): its drain off, the vessel upright on its own square again
	bool end_pour(size_t u, std::string &why);
	bool end_pours(int thing, std::string &why);
	double solid_m3(CellId cell) const { return solid_m3(world().snapshot_cell(cell)); }
	double solid_m3(const CellState &state) const;
	// The share of a vessel's solids its liquid holds up (the rest lies as sediment), and its vortex's share of
	// the largest that fits (GAME_SPEC §13)
	double suspended(const Item &x) const { return x.suspended; }
	// (g: the liquid with what is dissolved in it)
	double liquid_g(CellId cell) const { return liquid_g(world().snapshot_cell(cell)); }
	double liquid_g(const CellState &state) const;
	// what lies in a vessel as the contents' model takes it: the liquid with what is dissolved and suspended in
	// it, and the sediment's own volume, cm^3
	void lying_in(const Item &x, double &mixture, double &sediment) const;
	// (Stage 485) the sediment's alone, m^3: its solids (`solid_m3` in all) but what is held up; where some rest off its
	// floor, what its strata hold
	double sediment_m3(const Item &x, double solid_m3) const;
	// (Stage 773) the pressure across a bed `depth_m` deep: its liquid's weight, and a suction flask's pump under a frit
	double drop_across(const Item &x, double depth_m) const;
	double turn_of(const Item &x) const {
		const glass::Vessel *g = glass::find(x.glassware, x.nominal_ml);
		return g != nullptr && x.pours_into >= 0 && !x.inverted ? x.tilt * contents::full_tilt(*g, 1) : x.pours_into >= 0 && x.inverted ? PI : 0.0;
	}
	contents::Swirl swirl_of(const Item &x) const;
	// (worked out again when what it holds has changed (its signature, set_stirring's), or what it holds up by a
	// thousandth, or its energy by a hundredth; between, its share goes as the cube root of its energy, as it
	// does where the depth under it is the same. Stage 36: a turning liquid's energy changes at every step, and a
	// share is a dozen searches of how the contents lie)
	double vortex(const Item &x) const;
	// (Stage 1464) its share as its turning alone gives it, before the brim's cap: what a pour by hand lifts over its lip
	double free_vortex(const Item &x) const;
	void brim_of(Item &x) const; // (Stage 1464)
	double brim_cap(const Item &x, double asked) const; // (Stage 1464)
	// (Stage 701) and with EXTRA_CM3 more of its solids on its floor, the picture's (not cached)
	double vortex(const Item &x, double extra_cm3) const;
	// (Stage 701) its floor's heap that goes, drawn going: V's going_ml and going (and its strata where none is left)
	void going_into(const Item &x, ItemView &v) const;
	// A stirred liquid's turning, each step (GAME_SPEC §11, Stage 32). The stirrer does work on the liquid, which
	// the mains give (the ledger's entry: it is heat in the liquid once the turning has died down, and the liquid
	// is taken to have it at once). The turning's energy: dE/dt = P - E / tau, never more than the liquid can
	// hold. What the turning holds up: grains fall through the liquid at Stokes' speed, and holding them up takes
	// the power they would give up falling, their weight in the liquid times that speed; the turning has its
	// dissipation, E / tau, to give, and holds up that share of them. Fine powder stays up in a liquid barely
	// turning; coarse heavy grains ask for more than a stirrer gives. Let go, they settle at their speed.
	void set_stirring();
	// (Stage 560) whether nothing in it can run out of its mouth, however it is turned: a stopper in it, or its cap screwed on
	bool shut(const Item &x) const;
	// A pour by hand (GAME_SPEC §13, Stage 31), from what lies in the vessel at its tilt (lab/contents.hpp): what
	// stands over the lip runs over the brim as over a weir, and never more in a step than stands over the lip.
	// The liquid takes with it what is dissolved and what is suspended in it; the sediment runs by the same law
	// once its flat section stands over the lip, and (Stage 475) only once no liquid runs over it: the liquids
	// first, then the bed. m^3/s: of the liquid's own volume, and of the solids' own. `solid_head_cm`: how far the
	// sediment's flat section stands over the lip while it runs (`runs`: the head of what runs, either's).
	struct ByHand {
		double turn = 0.0, head_cm = 0.0, liquid = 0.0, carried = 0.0, solids = 0.0, runs_ml_s = 0.0, law_ml_s = 0.0, over_ml_s = 0.0; // (Stage 1754: `over_ml_s` what stands over the lip, per second; `law_ml_s` what the lip's law gave, `runs_ml_s` what the plan made of it)
		std::vector<double> carried_of = {}; // (Stage 485: each solid's own, where some rest off its floor)
		std::vector<chem::SizeShare> carried_sizes = {}; // (Stage 513: and of which of its sizes)
		double solid_head_cm = 0.0;
		double runs_head_cm() const { return !(liquid > 0.0) && solids > 0.0 ? solid_head_cm : head_cm; }
		double hold_cm = 0.0; // (Stage 172) what its lip holds back now: nothing once it runs
	};
	// (Stage 265: `less_ml`, as it would be with that much less of its mixture)
	ByHand by_hand(const Item &x, const glass::Vessel &g, double less_ml = 0.0) const;
	// (Stage 172) what a vessel's dry lip holds back, cm: a puddle's thickness of its liquid as it is
	auto lands_in(const Air &x) const -> std::string; // (Stage 1796) the vessel what is aloft of it lands in ("": none)
	static auto falling(const Air::Aloft &a, std::string into) -> Air::Fell; // a drop aloft as it lands
	double lip_hold_cm(const Item &x) const;
	// (Stage 174, GAME_SPEC §11 Drops and The air between) What a tip or a lip lets go this step, and what of all it
	// has let go lands in it. `law` (m^3/s of the liquid itself; `share` its share of the volume that leaves) is what
	// its law passes: at the rate its liquid leaves a tip of that bore and rim as one, and over it, a stream (and with
	// it what was owed); under it, owed to a drop until it is a drop's volume, which then leaves whole. A rim under
	// nought is a pouring lip's: its liquid's own length. `carried`, `solids` (m^3/s): the solids that go with the
	// liquid and those that run by themselves, as a drain's. `head_cm`, `turn`, `lip`: how a lip's stream leaves (its
	// fall's time is by them). What leaves goes from the cell `from` to the air, and from the air into the vessel
	// `under`, each bit when its fall is over. Gives whether anything lands this step.
	struct Outflow {
		double law = 0.0, share = 1.0, carried = 0.0, solids = 0.0;
		double bore_cm = 1.0e3, rim_cm = -1.0;
		double head_cm = 0.0, turn = 0.0;
		const glass::Vessel *lip = nullptr;
		double left = -1.0; // (Stage 1794) an outlet's: all the liquid there is to leave, m^3; below 0: not counted
		bool edge = false; // (Stage 265) a wet edge's (a coat's foot's): its drop leaves RIM_DROP_S after it began, whatever it is, as a lip's
		std::vector<int64_t> first = {}; // (Stage 482) what of each solid runs by itself, its quanta (a sediment's top stratum); none: all alike
		std::vector<double> carried_of = {}; // (Stage 485) each solid's own share with the liquid; none: all at `carried`
		std::vector<chem::SizeShare> carried_sizes = {}; // (Stage 513) and of which of its sizes; none: every one alike
	};
	bool aired(Item &x, const Outflow &out, CellId from, int under);
	// (Stage 264) the same of any account of the air (a coat's foot's): `name` its cell's, `liquid` the cell whose
	// liquid its drops are of, `into` where it lands (none: nowhere yet), `under` the vessel there (its level the fall's
	// end) or, with `drop_cm` at least nought, that fall itself, cm
	bool aired(Air &x, const std::string &name, CellId liquid, const Outflow &out, CellId from, CellId into, int under, double drop_cm);
	// (Stage 264, GAME_SPEC §11 Over the brim) Before a step: each open vessel's brim (what its liquid may stand over
	// it), its coat made where its liquid comes to its brim in it, and what of its coat reaches where its rivulet ends
	// in it. After it: what ran over its brim in it, a length on its wall.
	struct CoatEnd {
		CellId into; // where it ends (none: nowhere)
		double stop_cm = -1.0; // over its base, where it meets a liquid (a bath's); below 0: its foot
		double lift_cm = -1.0; // held up: its foot's fall to the bench, cm; below 0: it runs onto what is there
		double floor_cm = -1.0; // (Stage 265) on the bench: where on the floor it lands (its puddle's place), cm; below 0: not the floor
	};
	CoatEnd coat_end(size_t index) const;
	// (Stage 265) its rivulet's law down its way to that end, of the liquid its coat holds; and over its brim, a drop of
	// it (m^3) and the rate its drops become a stream at (m^3/s), as a lip's (none: 0). Its slowest a bead's: a rivulet's
	// tail drains as a bead runs
	struct CoatLaw {
		rivulet::Law law;
		std::vector<rivulet::Place> places;
		double drop = 0.0, jets = 0.0;
	};
	CoatLaw coat_law(size_t index, const CoatEnd &end) const;
	void set_brims();
	// (Stage 768) a boiling liquid's swell: walked up its vessel's inside, liquid in cm^3, its vapour cm^3/s, the liquid
	// the bubbles rise through, cm^3; where its level comes to, the swell's room, and what runs over its brim
	struct Swell {
		double level_cm = 0.0, swell_cm3 = 0.0, over_cm3 = 0.0;
	};
	Swell swell_walk(const glass::Vessel &g, double liquid_cm3, double vapour_cm3_s, double bubbles_cm3, double celsius) const;
	void swell_liquids();
	void bump_liquids(); // (Stage 802)
	bool sites_now(const Item &x) const; // (Stage 802) its floor can start a bubble: air in its cavities, fresh solids, a stirrer, a boil going on
	void set_swells();
	double carry_swell(const Item &x) const; // (Stage 1637) what a carried vessel holds LESS of, m^3
	// (Stage 1663) the room above what cannot run out: the swell's own bound, m^3 (the column's volume less its solids)
	double swell_room(const Item &x) const;
	bool holds_solid(const Item &x) const; // (Stage 1663) any solid in its whole column, the cap's line asks this
	void carry_clock(); // (Stage 1637) what a hand's shake has left of its second, spent a step at a time
	void follow_coats();
	void follow_jets(); // (Stage 316)
	void follow_landings(); // (Stage 716) what landed in each vessel, for the screen's streak
	// (Stage 716) the time its liquid takes to blend what lands in it (Stage 697's law, s; 0: never), by its stirrer as it
	// turns now, and by the last landing's own power with the stream's width as its stirrer's
	void blend_times(const Item &x, double &stirred, double &landing) const;
	// (Stage 716, GAME_SPEC §13.4) what a drop's plume in it is solved by, as the last landed (ItemView's landed_drops on)
	void plume_numbers(const Item &x, ItemView &v) const;
	// what is aloft of the vessels no tip or lip was seen to this step lands too (a pour ended, an outlet taken off)
	void air_lands();
	static constexpr double LIP_BACK_S = 0.2; // a lip's liquid, no longer passed over it, is back behind it within this
	static constexpr double LIP_HOLDS_S = 1.0; // a lip holds a film that would make less than a drop in this
	// whether its lip holds back a film its law would pass at `runs_ml_s` (slower than a drop in LIP_HOLDS_S)
	// (a lip's drop as `aired` works it out, from its liquid now where none was yet: Stage 174, Lab::pour_starts)
	bool film_holds(const Item &x, double runs_ml_s) const;
	// (Stage 1167) m^3 of its liquid that its bed's pores keep when the rest is poured off (GAME_SPEC §11 A wet solid)
	double bed_keeps_m3(const Item &x) const;
	// (Stage 1167) solids tipped out of a bed, `solids_m3` of them, take their share of what its pores keep: added to `moved`
	void wet_with(const Item &x, double solids_m3, std::vector<SpeciesAmount> &moved) const;
	// (Stage 773) m^3 of its liquid that its solids keep, drained: a filter's cake as its drain leaves it (cake_keeps_m3,
	// less its paper's or frit's own), any other vessel's bed by bed_keeps_m3; none with no liquid
	double solids_keep_m3(const Item &x) const;
	bool slurry_of(const Item &x) const; // (Stage 1689) grains (not a lump) with liquid standing free: not tipped, poured through a filter
	double free_liquid_m3(const Item &x) const; // (Stage 1689) its liquid less what its solids' pores and a filter's paper keep: it stands free
	// (Stage 1167) a drop of its liquid off a wet lip, as a dribble's are; (Stage 1625) off a delivery outlet's (a pipette's or a
	// burette's) own tip rim instead. Asked by cmd_pour's least (Stage 1561) and its last-drop check of a dissolving bed
	double lip_drop_m3(const Item &x) const;
	static constexpr int64_t ALOFT_SLICE = static_cast<int64_t>(chem::TICKS_PER_SECOND / 120.0); // what leaves as a stream is kept in lengths of this
	static constexpr int ALOFT_MOST = 256;
	static constexpr double COAT_RATE_S = 0.25; // (Stage 264) what a brim's rate is a mean over, s (a design number)
	// (Stage 264, the user 2026-12-08) the longest a drop is on a rim (a brim's, a lip's) before it leaves, whatever it
	// is then: at most so long between drops, whatever the flow (a design number, the user's)
	static constexpr double RIM_DROP_S = 10.0;
	// (Stage 633) a spill is one while what comes over follows what was on its wall within this, s (a design number: past
	// RIM_DROP_S, the longest between a dribble's drops, and a bead's run down its wall)
	static constexpr double SPILL_APART_S = 60.0;
	bool spilling(const Item &x) const; // (Stage 633) something on its wall, or within SPILL_APART_S
	// (Stage 265, GAME_SPEC §11 The floor and its puddles) What lands on the floor: a puddle, a cell of its own (made the
	// first time something lands where none is, `floor~N`), round about its centre along the bench (`x_cm`, from the
	// bench's left), its heat to the room (`heat`, as its area takes). One that holds nothing is free for the next
	// (`used`). Two that touch are one at once; the screen draws them becoming one over MERGE_S (`merges`: when, which
	// puddle they are now, where each was, what it held and what it was made of). Saved and digested; merges saved,
	// not digested (the screen's alone).
	struct Puddle {
		CellId cell{};
		EdgeId heat{};
		EdgeId vapour{}; // (Stage 350) its gas's to the room's air: made once, what it sends and takes alone crosses it
		double x_cm = 0.0;
		bool used = false;
	};
	std::vector<Puddle> puddles;
	struct PuddleMerge {
		int64_t at = 0;
		int into = -1;
		double kept_cm = 0.0, kept_ml = 0.0, gone_cm = 0.0, gone_ml = 0.0; // the one it was poured into, and the other
		std::vector<Air::Aloft::Part> kept_made, gone_made;
	};
	std::vector<PuddleMerge> merges;
	// (Stage 350, GAME_SPEC §11 A puddle evaporates) what each puddle sends to the room's air over the coming step, or
	// takes from it, at a sessile drop's rate (`surface::sessile_rate`) from the state at the step's start, moved as the
	// step begins
	auto set_puddles() -> void;
	// each puddle's heat to the plate under it, by its area: where the world takes it (no move since the last step closed)
	auto set_puddle_heat() -> void;
	// a liquid's vapour's pressure over a cell's liquid at a temperature (Pa): where its change of phase `terms`
	// (liquid to gas, one to one) stands still at the cell's activities
	double vapour_over(const CellState &cell, std::span<const Term> terms, double kelvin) const;
	static constexpr int PUDDLES_MOST = 16; // a bench's (a design number): one more joins the nearest
	static constexpr double MERGE_S = 0.5; // a merge drawn over this of the lab's time (a design number)
	static constexpr double PUDDLE_W_M2K = 100.0; // a puddle's heat to the plate under it, per m^2 (a design number)
	static constexpr double PUDDLE_LEAST_CM = 0.01; // a liquid that wets the floor wholly spreads no thinner (a design number)
	// the puddle whose round holds `x_cm` (the nearest where several do), or one made there (none free: the nearest)
	CellId puddle_at(double x_cm); // (Stage 1319) none where it would be a new one after a command's transfers: next step's
	// a puddle's round on the floor, cm: its liquid's pool (Stage 165) of what it holds (0: nothing)
	double puddle_radius_cm(const Puddle &p) const;
	// where on the floor what leaves an item lands: its centre along the bench, and its right silhouette's foot
	double item_x_cm(const Item &x) const;
	double spout_x_cm(const Item &tap) const; // (Stage 1164)
	int under_tap(const Item &tap) const; // (Stage 1164) what its water runs into: the highest open vessel its spout stands over, or none
	// (Stage 1844) where what is poured into a thing goes: a vessel's liquid, a water tap's sink (its own cell is its main)
	static CellId poured_cell(const Item &t) { return t.kind == Kind::WaterTap ? t.sink : t.cell; }
	CellId sink_at(double x_cm) const; // (Stage 1373) the sink of a tap on the bench whose span holds the place, or none
	bool fill_from_tap(const json &c, std::string &why); // (Stage 1378) `fill` from a tap to a volume
	static double sink_floor_cm2(); // (Stage 1373) a tap's sink's floor
	static int tap_shift_squares(); // (Stage 1386) how far an older bench's tap moves along the bench, its spout kept
	// a puddle's shape on the floor of `ml` of what `cell` holds: its round and its thickness, cm (none: nought)
	void puddle_shape(CellId cell, double ml, double &radius_cm, double &thick_cm) const;
	// After a step: what came to the tray with no place of its own to the floor's middle; puddles that touch, one;
	// each puddle's heat to the plate by its area
	void follow_puddles();
	// the floor's puddles and the merges drawn still, into a view (LabView::puddles, merges)
	void puddle_views(LabView &out) const;
	// Whether anything can run over a held vessel's lip at its tilt: not while all that is in it is less than
	// the vessel holds below its lip there (Stage 33). The lab asks at every step, 300 of them a frame at 600
	// times the clock's speed, and how the contents lie is a search of sixty volumes: a vessel held turned and
	// not yet pouring ran the screen at ten frames a second. What it holds below its lip is one volume, the same
	// at every step of a frame (kept for the tilt it was asked at). A stirred liquid stands higher at the wall
	// than its volume says, and is asked in full; so is one within a part in a thousand million of its lip.
	bool may_run_over(const Item &x, const glass::Vessel &g) const;
	// a pour's rate this step: a held one's by what stands over its lip at its tilt, a script's the vessel's own,
	// an upside-down one's an orifice's under its head
	void set_pours();
	// The speed what runs into each vessel lands at (Stage 51): a stream falls from a lip, an outlet or a cap held
	// LIP_GAP over its mouth to its liquid's surface; a gentle pour runs down the wall and lands at none
	void set_landings();

	// the column's edge from a layer up to the cell over it
	EdgeId column_edge(CellId lower, CellId upper) const;
	CellId column_under(CellId upper) const; // (Stage 345) the layer under a column's cell, none at its bottom
	// A vessel's liquid pushed down a place (Stage 47), so that what lands on it next is a layer of its own: its
	// layers each down one (the lowest must be spare), then its own cell's liquid, with what is dissolved and lies in
	// it, into the layer under it. Nothing to push, or no spare layer: nothing is done.
	void push_surface(Item &t);
	// By instruments, each vessel's thermometer follows it a step (Stage 52): first order, its probe's time constant
	// (Stage 82) what is in each flame fades, by its 1/e time, a step at a time; a trace under a picomole is gone
	void fade_flames();

	void follow_thermometers();

	// The true volume at a piece's mark (Stage 52): its nominal, off by its class's tolerance as drawn from the seed
	// (Stage 405: at its nominal where its glassware's tolerance, I1d, is off)
	double mark_ml(const Item &x) const {
		const glass::Vessel *g = x.glassware.empty() ? nullptr : glass::find(x.glassware, x.nominal_ml);
		return g == nullptr || !g->mark ? 0.0 : g->nominal_ml + g->tolerance_ml * drawn(x, knobs::Knob::ReadingTolerance, x.id + ":mark");
	}
	// (Stage 405, GAME_SPEC §13.19 "The readings' knobs") a reading's draw for `x` under `key`: its share of the seed, or
	// nought where its knob `k` (I1a, I1d, I1e or I1f) is off; a reading's resolution, or nought (every digit) where
	// its I1b is off
	double drawn(const Item &x, knobs::Knob k, const std::string &key) const { return knob_on(x, k) ? instruments::share(seed, key) : 0.0; }
	double digits(const Item &x, double resolution) const { return knob_on(x, knobs::Knob::ReadingResolution) ? resolution : 0.0; }

	// A vessel with an outlet at its foot on another's mouth (Stage 52) drains into it through its tip, as far open as its
	// stopcock: Torricelli's under its liquid's head over the tip, through a sharp-edged orifice of the tip's bore
	void set_outlets();

	// A kind of glassware's rings and the height under which it holds a volume (Stage 53: a table of 256 heights, read
	// between them; worked out once for each kind of vessel, on each thread)
	struct Shape {
		std::vector<walls::Ring> rings;
		std::vector<double> volume; // cm^3 under heights 0, rise, 2 rise, ... to the brim
		double rise = 0.0;
		double level(double cm3) const {
			if (!(cm3 > 0.0)) {
				return 0.0;
			}
			const auto at = std::upper_bound(volume.begin(), volume.end(), cm3);
			if (at == volume.end()) {
				return rise * static_cast<double>(volume.size() - 1);
			}
			const size_t k = static_cast<size_t>(at - volume.begin()) - 1;
			const double span = volume[k + 1] - volume[k];
			return rise * (static_cast<double>(k) + (span > 0.0 ? (cm3 - volume[k]) / span : 0.0));
		}
	};
	static const Shape &shape_of(const glass::Vessel *g);
	// (Stage 71) What the vessels standing in `outer` displace of its inside under height y (cm over its base), cm^3:
	// each one's outside under y less its foot, standing on the outer's floor
	double displaced_cm3(int outer, double y) const;
	bool has_standing(int outer) const;
	// a vessel's shape, less what stands in it (Stage 71)
	Shape shape_with(int index, const glass::Vessel *g) const;
	// (Stage 591, GAME_SPEC §6 "The wall") a vessel's wall as it stands: its floor, its wet wall up to where its glass
	// is split, its dry wall over it; the split read from the glass its wet wall holds (none of three: its shape's rings)
	double wall_split(const Item &x, const glass::Vessel *g) const;
	std::vector<walls::Ring> rings_now(const Item &x, const glass::Vessel *g) const;
	// (Stage 591) its wet wall's glass moved to a split (with what lay on the strip), and the links along its glass set
	// for its rings as they stand
	bool move_split(Item &x, const glass::Vessel *g, double split);
	void move_splits();
	EdgeId along_glass(const Item &x) const;
	void mark_glass(const Item &x);
	// (`side`: -1 both, 0 inside, 1 outside)
	std::vector<double> knots_held(const Item &x, size_t k, SpeciesId species, double mol, int side = -1) const;
	// (Stage 591) the share of what a ring holds of a species that lies outside; whether a face is its outside's (its gas
	// not its vessel's own)
	double outside_share(const Item &x, size_t k, SpeciesId species) const;
	bool outside_face(const Item &x, EdgeId edge) const;
	void set_links(const Item &x, const std::vector<walls::Ring> &rings, const SpeciesDef *wall);
	static constexpr double SPLIT_MOVE_CM = 0.01;
	// (Stage 591) each vessel's knots: what lies at them brought to its cells' amounts, and each face of its wet and dry
	// walls read along its height (World::set_face_knots); after the step, what each knot's face took and gave
	void set_knots();
	std::string follow_knots(); // (what WP2 by side found: "" where it holds)
	// (Stage 591) its wall's profile worked out (Item::profile) from its contacts' conductances as set_walls found them and
	// what its rings lose outside, each contact's share of them by its stretch of the profile (`scale`), and its glass's
	// two junctions set by the steady profile's heat through them
	void profile_wall(Item &x, const glass::Vessel &g, const std::vector<walls::Ring> &rings, const SpeciesDef &wall, const std::vector<double> &ring_k,
			const std::map<int32_t, double> &cell_temperature, const std::vector<double> &conductances, const std::vector<double> &from,
			const std::vector<double> &to, std::vector<double> &scale);
	// (Stage 71) the world's column of `outer` reshaped to what stands in it: its inside's volume under each height
	// over its floor, as the bench built it, less what the others displace there; what no longer fits spills
	bool reshape_bath(int outer, std::string &why);
	// (Stage 71) a vessel taken out of the one it stood in: its rings face that one's column no more
	// (Stage 94, GAME_SPEC §6, heads) Every vessel's height: its cell's floor over the bench's lowest row, m. On the
	// bench, its rectangle's foot; standing in a vessel, that vessel's floor; on a vessel's mouth, that vessel's brim.
	void set_heights();
	// (Stage 94) A vessel's mouth opened: to the room's air; a syringe's that stands in another vessel, into what that
	// vessel holds at its floor (its nozzle, a conduit: pulled, it draws the liquid up); (Stage 101) a vessel's under a
	// bell jar, to the jar's air; a bell jar's own, its stopcock (a conduit to the room's air)
	void open_mouth(Item &x);
	// (its open nozzle is in a vessel's liquid, not the air)
	bool dipped(const Item &x) const;
	// (Stage 101) the air a vessel's mouth opens to: the bell jar's it stands under (through any vessel it stands in),
	// else the room's
	CellId gas_around(const Item &x) const;
	// every open mouth joined to the air it opens to now (a vessel stood under a bell jar, or taken out from under one)
	void repoint_mouths();
	// whether a bell jar can be lifted (to stand a thing in it or take one out): only at the room's pressure, as the air
	// holds a pumped jar down on its plate
	bool lifts(const Item &jar, std::string &why) const;
	// its pump on or off
	bool set_pumping(Item &jar, bool on);

	void leave_bath(int inner);
	// (Stage 900, GAME_SPEC §6 "A membrane between two vessels") each tied vessel standing in another as its mouth in that one's
	// liquid (Simulation::tie_mouth), tied again where anything changed, untied where it left; and a refusal of what a tied
	// vessel is not done to (a divider, a cap, a pour)
	void set_mouths();
	// (Stage 1752, GAME_SPEC §6 "A vessel in a vessel") how high a vessel is held in a bath: its foot BATH_FOOT_CM over the
	// bath's floor, its rim `rim` over the bath's surface as the vessel itself raises it, whichever is the higher; 0 where
	// what stands there is no bath (dry, or shallower than the foot's margin). And, each step, what is held so raised as its
	// bath rises (a pour, another vessel): no faster than BATH_RISE_CM_S, and never let down by itself
	static constexpr double BATH_FOOT_CM = 0.5, BATH_RIM_CM = 1.0, BATH_RIM_LEAST_CM = 0.7, BATH_RISE_CM_S = 2.0;
	static double bath_rim(const glass::Vessel &g, double cm) { return std::min(cm, 0.25 * g.height); } // (a dish's, by its height)
	double bath_lift(int inner, int outer, double rim_cm, double least_cm);
	void hold_baths();
	bool refuse_tied(const Item &x, std::string &why) const;
	// (Stage 900) how far over the outer's inside floor a vessel standing in it stands, cm (0: on it)
	double lift_of(const Item &x) const { return x.stands_in >= 0 && x.lift_cm > 0.0 ? x.lift_cm : 0.0; }
	// A vessel's wall as rings (GAME_SPEC §6, Stage 53): each step, the conductance between each ring and each cell of
	// its column is what the ring touches of that cell (the height of the cell's liquid, or of the gas over the
	// liquid, along the ring) times how fast heat crosses there: natural convection on a vertical wall into the
	// liquid (Churchill and Chu, the liquid's depth its length) or into the gas (the dry wall's height); the floor and
	// the lowest liquid by Stage 45's heated floor (convection, and boiling past its onset), or, a floor no warmer, as
	// a wall into it. A cell with no temperature (an empty layer) touches nothing.
	// (Stage 80) a vessel's walls worked out anew at its next step (what they face moved: another stands in it)
	static void forget_walls(Item &x) {
		x.outside_read.clear();
		x.contact_read.clear();
	}
	void set_walls();
	// (Stage 71, GAME_SPEC §6) A vessel standing in another: each of its rings faces each cell of the other's column by
	// what of the ring's outside lies in that cell's height (the other's layers as what stands in it raises them), the
	// liquid by Churchill and Chu's wall into water (the other's depth its length), the gas over it by the wall into
	// air, in series with half its glass; its floor's base the other's lowest cell. Its rings lose to the room only by
	// what of them stands over the other's brim. Ring by cell, never vessel by vessel.
	void set_facings();
	// (Stage 591) one vessel's facings and its outside to the room as set_facings sets them; `scaled`: each where its
	// wall's profile (made this step) is, by what the profile over its stretch passes (set_walls sets them plain
	// first, for the profile to read)
	void face(Item &x, bool scaled);
	// (Stage 441) each ring's faces to the room's air found or made; its hold on its glass (what its liquid condensate's drops
	// keep before they run, `brim`) and where they run (`spill_to`): into its vessel where its inside's gas is the more over
	// its saturation there, else down its outside (the vessel it stands in or rests on, the floor)
	void find_room_faces(Item &x);
	void find_oven_faces(Item &x, CellId oven);
	void find_sky(Item &x, bool make);
	int oven_around(const Item &x) const;
	void set_holds();
	double dew_cos(CellId ring, SpeciesId liquid, double kelvin) const;
	// (Stage 441) a ring's outside's convection to the room's air, h A, W/K: its side's as a wall's, its base's as a disc's
	// facing down
	static double room_face_of(const walls::Ring &r, const glass::Vessel &v, double wall_k, double air_k);
	// a face's h_m A to a gas cell (m^3/s) from its h A there (W/K), at its film's temperature: where the gas holds a gas
	// that deposits or the ring its solid; nought elsewhere (nothing else moves)
	double deposit_of(double gas_face, double film_k, CellId gas, CellId ring) const;
	// a vessel's contacts found from the world's edges (a lab loaded: Stage 53), and its rings' edges to the room
	void find_contacts(Item &x, const std::vector<CellId> &column);
	// An open vessel's gas exchanges with the room's air by diffusion through its mouth (GAME_SPEC §6, Stage 50): its
	// mouth's edge passes each gas as a tube from what the vessel holds up to its brim would (Stefan's), the area over
	// the length inverted from the integral of dz / A(z). Set at a step boundary, again only when it has changed.
	void set_exchanges();
	// (Stage 111) a cell's gas's density at the room's pressure, kg/m^3 (0: no gas)
	double gas_density(CellId cell) const;
	double gas_density_without(CellId cell, const std::array<int32_t, 4> &without, double kelvin) const; // (Stage 721)
	double gas_density_at_mouth(CellId cell, double kelvin) const; // (Stage 753: its gas as its layer has it at its mouth)
	bool heavy_layer(CellId cell) const; // (Stage 753: its layer's gases heavier than the room's air)
	// (Stage 85) what a filter crucible's frit and cake keep of their liquid, drained, m^3: its frit's own and its cake's
	// pores full (the cake's solids' volume at its porosity)
	double cake_keeps_m3(const Item &x, const glass::Vessel &g) const;
	// (Stage 130, GAME_SPEC §13, Filtering) the room's air a suction flask's pump draws through a filter crucible's frit
	// once its cake has drained (no liquid over the frit: its pores' liquid alone), m^3/s: Darcy's law through the frit
	// at the pump's difference, its water's permeability scaled by water's viscosity over air's; 0 while liquid stands
	// over the frit, or off its flask
	double suction_air(const Item &x, const glass::Vessel &g) const;
	// (Stage 124, GAME_SPEC §13, The spirit burner) each spirit burner's flows for the step: its wick's feed while lit,
	// its match's power, its light's conductance (its radiant fraction of what it burns), the vessel over it's by
	// Sibulkin's law; whether one is lit (its zone above its fuel's autoignition, its cap off, or a match at it)
	void set_spirits();
	double plume_cp() const; // air's heat capacity, the table's, J/(mol K): what a spirit burner's plume entrains
	// (Stage 514, lab_burner.cpp) each Bunsen's gas and its flame's conductances for the step: what stands over it, its
	// plume, its light; its edge to the vessel over it led from its flame or, its gas's burning off, from its ideal body
	void set_burners();
	void set_burner(Item &x);
	void burn_soot_off(Item &x); // (Stage 538) what soot burns off its hot glass, along its face to the room's air
	void burn_soots(); // (Stage 591) every item's, after the walls' pass
	void lay_soot(Item &x, const flame::Flame *f); // (Stage 538) its flame's soot on the rings of what stands over it (none: none)
	void hold_flame(Item &x); // (Stage 531) where its flame is: at its mouth, down its barrel, out
	// (Stage 565) a gas burner's make and its fuel (the vapour its main gives); what it burns at a valve: its make's, a
	// cartridge's by its can's pressure over the room's
	const flame::Bunsen &make_of(const Item &x) const;
	SpeciesId fuel_of(const Item &x) const;
	flame::Gas gas_of(const Item &x, double valve) const;
	void follow_burners(); // each one's account of its step's heat
	void follow_safety(Item &x, double seconds); // (Stage 608) its flame-failure device's tip and magnet over a step
	// the cell a burner heats from: its flame's zone, or the body its ideal limit is
	CellId flame_cell(const Item &x) const;
	// what it heats, in kelvin: the vessel's floor over it, or where its wall holds no heat (H2 off) its contents
	double heated_k(const Item &x) const;
	double reached_m2(const flame::Flame &f, const Item &v) const; // (Stage 1096: any burner's)
	void follow_spirits(); // (Stage 302) each spirit burner's account of its step's heat
	void set_exhausts(); // (Stage 302, H10) each spirit burner's exhaust: the edge its gases give their heat along first
	bool spirit_lit(const Item &x) const;
	// (Stage 770, GAME_SPEC §7 A flame put out) whether the gas a spirit burner's zone draws (what its air edge leads
	// to, read at its flame's height) puts its flame out: its fuel's vapour burnt with it, from that gas's temperature,
	// short of the critical flame temperature (lab/flame.hpp); and where its flame stands over that gas's floor, m
	bool spirit_starved(const Item &x) const;
	// (Stage 783, GAME_SPEC §6) an item's outside as it stands in a vessel: its glass's; a spirit burner's, its bottle and
	// collar as a cylinder (flame.json spirit.outside_mm); none for anything else
	const glass::Vessel *outside_glass(const Item &x) const;
	// (Stage 783) the gas a burner's flame draws: the vessel it stands in (its gas), else what a vessel's mouth would open to
	CellId burner_gas(const Item &x) const;
	// (Stage 783) each spirit burner's zone's air moved to the gas it stands in, its plume to the air over its vessel's mouth
	void repoint_burners();
	double spirit_flame_z(const Item &x) const;
	mutable std::map<int32_t, std::pair<bool, flame::Fuel>> fuels_known; // (Stage 770) a liquid's vapour as a fuel, by the liquid
	mutable double critical_known = 0.0;
	// the heat its fuel gives burned to carbon dioxide and steam, J/mol (the table's)
	double spirit_heat_j_mol() const;
	// (Stage 587) a spirit burner's make, its fuel's; its fuel's liquid; its heat of burning, J/mol (its liquid's to
	// steam, the table's); its wick's burning, a share of its make's rate
	const flame::Spirit &spirit_make(const Item &x) const;
	SpeciesId spirit_fuel(const Item &x) const;
	double spirit_heat_j_mol(const Item &x) const;
	double spirit_wick(const Item &x) const;
	// the heat a cell's rated reactions released over the last step, W (the table's enthalpies of their extents)
	double released_w(CellId cell) const;
	// (Stage 319) the heat that crossed an edge over the last step out of `from`, W (every process's)
	double edge_w(EdgeId e, CellId from) const;
	// (Stage 319) the heat a burner gave the vessel over it over the last step, W: along every edge from its cell to one
	// of the vessel's (its column's, its own, its rings)
	double vessel_w(const Item &burner) const;
	// (Stage 380) a vessel's outside: what its sides and its floor's base gave the room's air by convection over the last step (W), its sides' mean temperature (K)
	std::array<double, 3> outside_air(const Item &x) const;

	// the lowest layer of a vessel's column that holds anything; its own cell where none does (Stage 47)
	CellId lowest_cell(const Item &v) const;
	// a drain from a vessel's column (its own cell or a layer) into a cell, if there is one
	EdgeId drain_from(const Item &v, CellId into) const;
	void leak_only_onto(const Item &x, CellId onto); // (Stage 1902) a cracked vessel's drains to where it stood before, closed (lab_strain.cpp)
	// a drain moved to start from another cell, its rate kept
	EdgeId redrain(EdgeId edge, CellId from);
	// What lies under a layered vessel follows its lowest layer, at a step boundary: a burner heats it (Stage 47);
	// an outlet at its bottom, and the cap of one upside down, draw from it (Stage 49), as a pour over its lip
	// draws from its top
	void follow_columns();

	bool take_off_drains(int thing, std::string &why);
	// the drain from one vessel's outlet
	bool take_off_drain(size_t u, std::string &why);

	// ---- circuits (§13.3)

	// the part on a square of a circuit's own grid, other than `except`; -1 for none
	int inside_at(const std::string &circuit, int col, int row, int except = -1) const;
	// a part, and everything a circuit holds, and what that holds, among the lab's parts or the trash's
	static std::vector<std::string> held_by(const std::vector<Part> &among, const std::string &id);
	// a square free for a part: on the bench, or on the grid of the circuit it is to stand in
	bool square_free(const std::string &circuit, int col, int row, int except_part, std::string &why) const;

	// ---- notices (§13.4)

	static constexpr size_t MAX_NOTICES = 2000;
	static constexpr int64_t READ_EVERY = 15; // the detectors read a quarter of a lab-second at a time
	static constexpr int64_t STRAIN_EVERY = 4; // (Stage 714) a glass's strain read a fifteenth of a lab-second at a time

	void note(Notice::Level level, const std::string &about, const std::string &says);

	// the detectors' reading of the state, written as notices where it changed;
	// with `quiet`, only read (the bench as it opens, or loads)
	void detect(bool quiet);
	// (Stage 1165, GAME_SPEC §13.24) the step's extents added to the quarter filling (each step, the cells a reaction turned
	// in alone); the next quarter begun (each quarter of a lab-second); an item's signs, its heat and what its reactions
	// did, from its cells' last lab second (ItemView::reactions, reactions_w, reacted)
	void tally_signs();
	void next_sign_quarter();
	void signs_into(const Item &x, ItemView &v) const;
	// (Stage 1391) the signs of QUARTERS' extents over CELLS, into V (its reactions, reactions_w, reacted)
	void signs_of(const std::vector<CellId> &cells, std::span<const SignQuarter> quarters, ItemView &v, bool tell_all = false) const;

	json water_bits() const;
	void past_tested(const Item &x, const std::vector<CellId> &its); // (Stage 880)
	json notices_json(bool exact) const;
	bool notices_from(const json &j, std::string &why);
	std::vector<int64_t> restored_tally; // put back once the simulation is made
	StepTrace step_trace; // a checked step's, its buffers kept from step to step (Stage 68)

	// one step; false when an invariant fails
	bool step_once(std::string &why);
	// (Stage 117, GAME_SPEC §3, The step's length) the ticks until the next moment a step ends at: a timer's zero, a
	// notice part's hold's end, a controller's PWM edge, a logger's moment; INT64_MAX where none
	int64_t until_event() const;
	// each signal part's output and ring
	std::vector<char> signals_out() const;
	// the longest a step may be while a hand is at work (a pour by hand): 1/60 s, a person's pace
	int64_t hand_longest() const;
	// One step the guide chooses, of at most `longest` ticks (what is left of a wait, a frame's span): the shortest of
	// the guide's, that, the next event's and a hand's; `h`, its length
	bool guided_step(int64_t longest, std::string &why, int64_t &h);
	// the guide after a step of `h`: what the step changed against what a step may (Simulation::changed) scales it,
	// twice at most, a quarter at least; a step cut short (by an event, a wait's end) grows it no more
	void follow_guide(int64_t h);
	// the clock on by `ticks` in guided steps (Lab::run)
	bool run_for(int64_t ticks, const Lab::RunOptions &o, std::string &why, int64_t &done);

	// Pressure relieved (GAME_SPEC §13, Stage 28), right after a step, its ledger empty: a sealed vessel past what
	// seals it gives way. A stopper pops out (its hold over the neck's bore, before its glass would go): the mouth
	// open to the room again, the stopper beside it. Else its glass bursts: what is on it comes off, its gas goes
	// into the room's air, the rest into the tray, and it is broken: empty, in the cabinet.
	void relieve_pressure();
	// (Stage 714, GAME_SPEC §6 "Glass that cracks") each wall's thermal stress, its warning and its crack; a cracked
	// vessel's slit let out into the floor's puddle (before the step); a pour's warning; what its wall is made of
	void strain_walls();
	void crack(size_t i, double at_cm, double ratio, const std::string &cause);
	void set_cracks();
	// (Stage 1858, lab_paper.cpp, GAME_SPEC §13 The filter paper) a vessel's glassware; what its papers keep wet of their own; a
	// command that names a paper in a funnel; what is in one cell handed to another; what is forgotten of a thing changed at
	// once; and a paper's seep
	static constexpr double PAPER_ML = 35.0;
	const glass::Vessel *glass_of(const Item &x) const;
	double paper_holds_m3(const Item &x, const glass::Vessel &g) const;
	void tell_person(const Item &x, const std::string &words); // (Stage 1858) a warning, told by the screen's notice line too
	bool names_lining(const json &c, std::string &id) const;
	bool hand_over(CellId from, CellId to, const std::string &from_id, const std::string &to_id, bool solids, double liquid, std::string &why);
	void forget_ways(Item &x);
	void stop_seep(Item &x);
	void set_seeps();
	bool unline(const json &c, std::string &why);
	void warn_pour_shock(const Item &from, const Item &into);
	const shock::Material *wall_material(const Item &x) const;
	void shatter(size_t i, double kpa);

	// A balloon filled past its capacity bursts (GAME_SPEC §13): it comes off
	// whatever it is on, and its gas is the room's. Between steps.
	void burst_balloons();

	// what stands on any of the squares of a footprint at (col, row), other
	// than `except`; -1 for nothing
	int standing_in(int col, int row, int w, int h, int except = -1, int also = -1) const; // (Stage 423: `also`, a second excepted)
	bool on_grid(int col, int row, int w, int h) const { return col >= 0 && row >= 0 && col + w <= cols && row + h <= rows; }

	// Sets an item down beside another (GAME_SPEC §13): on the first free
	// footprint, rows by how far their foot is from the other's foot, then
	// columns by how far from it, the left first. false when nowhere is free.
	bool set_beside(int index, const Item &near);

	// true when the item is on the bench, in use
	// A viewer's probe goes back to its holder when what it is fixed on has left the lab (a part scrapped, the trash
	// emptied), or when the viewer itself leaves the bench (Stage 42). What is in the trash or a closed circuit
	// keeps it: it comes back with them. (Stage 184) each kind's entry's `release`
	void release_probes();
	// (Stage 423, GAME_SPEC §13 rack) a vessel is held exactly while it stands at its holder's place: one that does not
	// (moved, stowed, trashed, its holder gone from the bench) lets go; after every command
	void release_held();
	// (Stage 423) whether a vessel stands at its holder's place: its holder on the bench, it there, its foot at the holder's
	bool at_its_place(const Item &x) const;

	// A vessel lifted off a balance (Stage 50) leaves the balance where it stood: set down where the vessel was
	// (`was`, as it was before it moved), or beside it. A balance holds nothing in the world: no boundary.
	void leave_balances(int thing, const Item &was);
	// The room's air's density, kg/m^3 (Stage 50): its own gas at 1 atm and its temperature
	double air_density() const;
	// A balance's load (Stage 50): a vessel, what it holds and what is on its mouth; its mass, g, and its own
	// volume, cm^3 (its walls' by their densities, what it holds by what it takes up)
	void load_of(int thing, double &g, double &cm3) const;
	// what a balance's load reads on it before its linearity: its conventional mass (OIML D 28), g; nothing while
	// the vessel is lifted off it to pour
	double gross_g(const Item &scale) const;

	// What a spectrophotometer's beam passes through (GAME_SPEC §13, Stage 55): its cuvette's liquid at the beam's
	// height over its floor, the layer there if it is layered; air if the liquid stands lower or nothing is in its well
	spectro::Sample spectro_sample(const Item &x) const;
	// (Stage 288) the walk up a vessel's cells to `below` m^3 of what it holds: the liquid there (and its held-up
	// grains); `middle`: settled solids there read the liquid over them, at its middle, `at` the volume below it, m^3
	spectro::Sample sample_up_to(const Item &vessel, double below, bool middle, double &at) const;
	// (Stage 288, GAME_SPEC §13.18) a vessel's liquid as light crosses it at the middle of what it holds: its sample
	// (the path across the glass there) and that height over its base, cm; none without a liquid there
	struct LiquidLight {
		spectro::Sample sample;
		double y_cm = 0.0;
	};
	std::optional<LiquidLight> liquid_light(const Item &vessel) const;
	// its curve, peak and lightness into its view (ItemView::spectrum)
	void light_into(const Item &vessel, ItemView &v) const;
	// its detector's signal now: at its true wavelength, the one set plus its error drawn from the seed
	double spectro_signal(const Item &x) const {
		const spectro::Model &model = spectro::model();
		return spectro::signal(model, x.nm + model.wavelength_error_nm * drawn(x, knobs::Knob::ReadingWavelength, x.id + ":nm"), spectro_sample(x)); // (I1e, Stage 405)
	}

	// The hand (GAME_SPEC §13, Readings; Stage 50): what it moves of an amount aimed at, `1 + hand u`, u drawn from
	// the seed, the hand's count of amounts (Stage 340; the step until then) and the two vessels
	double by_hand(const json &c, const std::string &what, const Item &from, const Item &to);

	// A spectrophotometer's cell holder (GAME_SPEC §13, Stage 56): while it is set and a cuvette stands in its well, a
	// heater along an edge from the mains to the cuvette, its power proportional to how far the cuvette is under the
	// set temperature, up to its most; it only heats (a cuvette cools by its own loss to the room). The edge is made
	// when it is wanted and taken off when it is not: a lab that never sets one is as before. (Stage 184) each kind's
	// entry's `step` (kinds.cpp)
	void step_kinds();

	// what stands under a vessel that keeps it where it is: a burner (a balance is left behind)
	int fixed_under(int thing) const;

	bool on_bench(const Item &x, std::string &why) const;

	json save() const;

	// (`shaped`: with how what is in it lies, a pour by hand's and a vortex's searches; a reading of a quantity,
	// which reads none of them, leaves them out: at every step, for every monitor, at 600 times the clock's speed,
	// they were most of the frame. Stage 36; and its bubbles, `bubbling`, which only a reading of them needs, Stage 45)
	// (Stage 288) and its liquid's light (ItemView::spectrum), `lit`: a full view's, or a reading of its colour's
	ItemView item_view(const Item &item, bool shaped, bool bubbling, bool lit) const;
	ItemView item_view(const Item &item, bool shaped = true, bool bubbling = true) const { return item_view(item, shaped, bubbling, shaped); }

	// Boiling's bubbles (GAME_SPEC §11, Stage 45): from the heat its floor took from a burner in the last step,
	// its bulk, its liquid's depth, and the gas its reactions gave off in the liquid; an upright vessel of a
	// standard shape on the bench, holding water as a liquid
	void bubbles_into(const Item &item, double kelvin, ItemView &v) const;
	double floor_heat_w(const Item &item) const; // (Stage 867) what its floor passed into it in the step, W (floor_now's)
	double walls_heat_in(const Item &x, double floor_w) const; // (Stage 867) and with its walls', as a boil-over's warning reads it
	double heat_in(const Item &x) const;
	void warn_boil_over(Item &x, const glass::Vessel &g, double liquid_cm3, double in_w); // (Stage 768's warning, Stage 867 its own)
	// (Stage 881) how long a soap's foam on its liquid holds its gas, s: the foam's lifetime, as far as its soap reaches its
	// critical micelle concentration (none: nought); and the step of its foam: held up by its steam, collapsing, over its brim
	double foam_life_s(const Item &x, double liquid_m3, double kelvin) const;
	double foam_step(Item &x, const glass::Vessel &g, double liquid_m3, double swell_m3, double steam_m3_s, double kelvin);
	bool floor_now(const Item &item, double kelvin, bubbles::Floor &f) const;
	void cloud_into(const Item &item, ItemView &v) const; // (Stage 369) what its mouth sends out

	// connections change at a step boundary: take the step in progress to its end
	// (Stage 673: a step may end with matter moved again, puddles that touched made one on the floor: one more, then)
	bool boundary(std::string &why) {
		for (int k = 0; k < 4 && mid_step; ++k) {
			if (!step_once(why)) {
				return false;
			}
		}
		return true;
	}

	double kelvin(CellId cell) const {
		double t = 0.0;
		sim->temperature(cell, t); // (Stage 72: as the world's, from the simulation's kept thermal state)
		return t;
	}

	// pressure (GAME_SPEC §13, Stage 28): an item's, Pa (an open one's is the room's)
	double pressure_pa(const Item &x) const;
	// (Stage 79) a syringe's plunger: its piston from its glassware and what holds it: a hand toward where it is held, at
	// a hand's most; else its lock, where it was locked, at its clamp's; else free
	bool fit_piston(const Item &x);
	bool fit_piston(const Item &x, bool held, double target, double most);
	// what a syringe's scale reads, mL: its column's whole over its plunger fully in
	double plunger_ml(const Item &x) const {
		const glass::Vessel *g = syringe_of(x);
		return g == nullptr ? 0.0 : world().piston_volume(x.cell) * 1e6 - g->volume_below(g->plunger_least);
	}
	bool sealed(const Item &x) const { return x.cell.index >= 0 && world().meta(x.cell).sealed; }
	// how far over the room's a vessel's glass holds (Pa); what pushes a stopper out of a vessel's neck: its hold over the bore
	double glass_burst(const Item &v) const {
		if (!knob_on(v, knobs::Knob::SafetyBurst)) {
			return std::numeric_limits<double>::infinity(); // (Stage 269, W3 off) unbreakable glass
		}
		const glass::Vessel *g = glass::find(v.glassware, v.nominal_ml);
		return g != nullptr ? g->burst : glass::burst_default();
	}
	double stopper_pops(const Item &stopper, const Item &v) const {
		const glass::Vessel *g = glass::find(v.glassware, v.nominal_ml);
		const double r = (g != nullptr ? g->mouth() : 0.5 * glass::seals()) / 100.0;
		return stopper.hold_n / (PI * r * r);
	}
	// what gives way first, sealed, and at what overpressure
	double gives_way(const Item &v) const {
		const bool stoppered = v.holds >= 0 && items[static_cast<size_t>(v.holds)].kind == Kind::Stopper;
		return stoppered ? std::min(stopper_pops(items[static_cast<size_t>(v.holds)], v), glass_burst(v)) : glass_burst(v);
	}

	double grams(CellId cell, SpeciesId s) const { return world().amount(cell, s).mol() * static_cast<double>(table().molar_mass_ug(s)) * 1e-6; }

	// a vessel's column's layers (GAME_SPEC §6, Stage 47), from the top down: the world's column edges under its cell
	// each cell's layer above it in its column: the first open column edge into it (Stage 68: made again when the
	// world's topology changes; each layer was found by a scan of every edge, many times a step)
	mutable const World *above_of = nullptr;
	mutable uint64_t above_version = 0;
	mutable size_t above_edges = 0;
	mutable std::vector<std::vector<int32_t>> below_of; // each cell's lowers along the open column edges
	// (Stage 132) each vessel's shape less what stands in it, kept by the glass it is and the glass of what stands in it
	// (the walls, the facings and the stems asked it three times a step: a fifth of a thermometer's step)
	mutable std::map<int, std::pair<std::pair<std::vector<const glass::Vessel *>, std::vector<double>>, Shape>> shaped_with; // (Stage 900: and their lifts)
	// (Stage 112) each column under a vessel's cell, from the top down: one, or a split vessel's left and right
	std::vector<std::vector<CellId>> chains_of(const Item &x) const;
	// every layer under it, each column's from the top down, the left's first
	std::vector<CellId> layers_of(const Item &x) const;
	// (Stage 112) a vessel split side by side: its left column's share (0: one column)
	double split_share(const Item &x) const {
		const std::vector<std::vector<CellId>> chains = chains_of(x);
		return chains.size() == 2 ? world().meta(chains[0].front()).share : 0.0;
	}

	// A vessel as a whole (GAME_SPEC §6, Stage 47): its own cell and the layers of its column, as one; its own cell
	// alone while no layer is in use (a mixed vessel reads as it always did)
	bool layered(const Item &x) const;
	CellState whole(const Item &x) const;
	double liquid_m3(const Item &x) const { return layered(x) ? liquid_m3(whole(x), kelvin(x)) : liquid_m3(x.cell); }
	double solid_m3(const Item &x) const { return layered(x) ? solid_m3(whole(x)) : solid_m3(x.cell); }
	// (Stage 316) what its held-up grains are as flocs grow among them: its cohesive grains, its liquid, its shear, at
	// its cloud's concentration (`cloud`, m^3 of its sinking solids a m^3 of the cloud's liquid)
	// (its whole as read once: its state, its liquid's volume (m^3) and density (kg/m^3), its temperature)
	struct Whole {
		CellState state;
		double liquid_m3 = 0.0, density = 0.0, kelvin = 0.0;
	};
	Whole whole_of(const Item &x) const;
	// (Stage 485, GAME_SPEC §6 Floating and banding) one direction's zones and what its solids are: its sinking solids'
	// (Item's own fields, its grains Item::grain_m and the rest) or its rising ones' (Item::rise), as a pass reads them
	struct Set {
		bool rising = false;
		double lying_m3 = -1.0, cloud_m3 = 0.0, bed_share = 0.0, floc_m = 0.0;
		double grain_m = 0.0, grain_excess = 0.0, fine_share = 0.0, coarse_fall = 0.0, attaches = 1.0;
		double beyond_m3 = 0.0; // (its band: the bulk past it, under a sinking set's, over a rising set's; derived)
		// (Stage 500) a sinking set's vessel, whose strata and tip say what of each solid is held up and its grains; and whether
		// its solids are of several kinds of grain (Item::many)
		const Item *of = nullptr;
		bool many = false;
		Item::Falling falling; // (Stage 513) its sizes' clock
	};
	// (Stage 513, GAME_SPEC §6 Sizes settling) one size of what a cloud holds up (a solid's, or a class of it: its grains that
	// fall alone, or those of it in the set's flocs, `clumped`): how much of it is held, its grain's diameter (m), its fall
	// and how far it has come (lab/fronts.hpp: m^3 of the bulk), and what of it stands a m^3 of the bulk under its top
	struct Sized {
		size_t species = 0;
		double m3 = 0.0, size_m = 0.0, thick = 0.0;
		bool clumped = false;
		fronts::Size size;
		fronts::Fallen fallen;
	};
	// (Stage 485, GAME_SPEC §6 Floating and banding) where a set rests: its solids (those of many grains each heavier,
	// rising: lighter, than the liquid of the layer the kernel holds it in), the bulk past their band (their mean, by
	// volume, where they band at several interfaces: under a sinking set, over a rising one), and the whole of the
	// layers on their side of it, from their band to its surface (sinking) or its floor (rising). Not layered: its whole,
	// and nothing past
	struct Band {
		Whole region;
		double beyond_m3 = 0.0;
		bool any = false;
	};
	Band band_of(const Item &x, const Whole &all, bool rising) const;
	// (Stage 485) the mark each of its solids rests at, mL of its contents from its floor (each species by its index; -1
	// none): one lighter than its layer's liquid floats at that layer's top (its surface), else it lies on that layer's
	// foot (the floor, or the denser liquid under it); one in several layers at their mean by its amount
	std::vector<double> rests_of(const Item &x) const;
	Set set_of(const Item &x, bool rising) const;
	void put_set(Item &x, const Set &s) const;
	flocs::Suspension suspension(const Set &s, double gives_w, double cloud, const Whole &all) const;
	flocs::Suspension suspension(const Item &x, double gives_w, double cloud, const Whole &all) const { return suspension(set_of(x, false), gives_w, cloud, all); }
	// what a set's solids are (its grains' size and buoyancy, their share that flocs, the rest's fall), from its whole
	// (Stage 500: of what is held up, where it holds more than one solid and some is held up; `every`: of all of them)
	void solids_are(Set &s, const Whole &all, bool every = false) const;
	// what its sinking solids are (Item::grain_m and the rest), from its whole
	void solids_are(const Item &x, const Whole &all, bool every = false) const;
	void solids_are(const Item &x) const { solids_are(x, whole_of(x)); }
	// its solids that sink in its liquid (rising: that rise in it), those of many grains (each a lump's lies whole:
	// chem::lump), m^3, and their weight in it, N, its buoyancy for those that rise (dry: every solid's, and its weight)
	double sinking_of(const Whole &all, double *weight_n = nullptr, bool rising = false) const;
	// (Stage 485) how much heavier (rising: lighter) a solid's own density is than its liquid's, kg/m^3 (0 or less: none
	// of this set)
	static double buoyant(double solid_kg_m3, double liquid_kg_m3, bool rising) { return rising ? liquid_kg_m3 - solid_kg_m3 : solid_kg_m3 - liquid_kg_m3; }
	// (Stage 316, GAME_SPEC §6 A settling suspension) its zones as they stand (Item::lying_m3 and the rest read against
	// what it holds now): its sinking solids (m^3) and what of them is held up, its liquid's and their bulk (m^3), its
	// bed's top and its cloud's (m^3 of that bulk under them, from its floor), its cloud's share (m^3 of solids a m^3 of
	// it) and its bed's
	struct Zones {
		double solids = 0.0, held = 0.0, bulk = 0.0, bed = 0.0, top = 0.0, share = 0.0, bed_share = 0.0;
		// (Stage 485) a rising set's (its heights from its band down), and the bulk past its band (Set::beyond_m3)
		bool rising = false;
		double beyond = 0.0;
		// (Stage 513) its cloud's sizes, where they are several and some fall alone (none: one front, `top`), and where it began
		std::vector<Sized> parts;
		double began = 0.0;
		// what of a part stands between two heights of the set's (m^3 of the bulk from where it rests)
		double between(const Sized &p, double from, double to) const;
	};
	Zones zones_of(const Set &s, const Whole &all) const;
	// (Stage 513) a set's sizes as its cloud holds them now (none: of one, or all of them flocs)
	std::vector<Sized> parts_of(const Item &x, const Set &s, const Whole &all, const Zones &z) const;
	// and its zones with them
	Zones sized(const Item &x, const Set &s, const Whole &all) const;
	// its sizes' clock where its bulk is now `bulk` (m^3), some of it gone from its surface since
	static Item::Falling at_level(const Set &s, double bulk);
	// how a speed (m/s) is one of the bulk (m^3/s) in its column: its mean section, m^2
	double section_of(const Item &x, double bulk) const;
	// what of each size of a set's graded solids stands between two heights of the set's, a share of all there is of it: its
	// cloud's there, and of what lies, `bed` of it
	void sizes_at(const Zones &z, const Whole &all, double from, double to, double bed, std::vector<chem::SizeShare> &out) const;
	Zones zones_of(const Item &x, const Whole &all) const { return zones_of(set_of(x, false), all); }
	// a set's zones where it rests: its state, its band, what its solids are
	Zones zoned(const Item &x, const Whole &all, bool rising, Set &s, Whole &region) const;
	// (Stage 474, GAME_SPEC §13 `fill` at a height) a draw of `m3` (what it holds once drawn, at `x`'s temperature: its
	// liquid with what is dissolved, and its solids) from a slab of `x`'s contents about a tip `at_m` over its inside
	// floor: from each cell it crosses, its liquid by its profile there, its sinking solids by its zones (lab_draw.cpp)
	struct Drawn {
		CellId cell;
		std::vector<SpeciesAmount> amounts;
		bool all = false; // every quantum the cell held: its energy goes too
		std::vector<chem::SizeShare> sizes = {}; // (Stage 513) of which of its solids' sizes
	};
	struct Draw {
		std::vector<Drawn> taken;
		bool whole = false;
		double m3 = 0.0;
	};
	bool draw_at(const Item &x, double m3, double at_m, Draw &out, std::string &why);
	void move_drawn(const Draw &d, const Item &to);
	// the held-up solids at `samples` heights from its floor to its level, each the mean over its share of the height,
	// over theirs mixed through (none: mixed through, or none held up)
	static std::vector<float> held_by_height(const Zones &z, int samples);
	// (Stage 522) where a set's cloud stands to, m^3 of its bulk from where it rests (ItemView::cloud_ml)
	static double cloud_top(const Zones &z);
	// the share of its bulk its fresh bed fills: its flocs' gel point (where they fill the liquid), a heap's packing
	// where its grains do not floc
	double gel_share(const Set &s) const;
	double gel_share(const Item &x) const { return gel_share(set_of(x, false)); }
	// how fast its solids settle at each share (its flocs' law)
	flocs::Law law_of(const Set &s, const flocs::Suspension &sus) const { return law_of(s, sus, s.coarse_fall); }
	// (Stage 468) its coarse grains' mean fall in a field (Item::coarse_fall at g), and its law at the suspension's field
	double coarse_at(const Set &s, const Whole &all, double field) const;
	flocs::Law law_of(const Set &s, const flocs::Suspension &sus, double coarse) const;
	// (Stage 468, GAME_SPEC §6 Its field) its column's field as its top holds it: a0 at its liquid's surface, w2 deeper
	struct Field {
		double surface = chem::STANDARD_GRAVITY, gradient = 0.0;
		bool standard() const { return surface == chem::STANDARD_GRAVITY && gradient == 0.0; }
	};
	Field field_of(const Item &x) const;
	// its zones moved over a step, its flocs grown (with its stirring: `gives` W of turning, `keeps` the swirl's share kept)
	// (Stage 485: and what of its sinking set is held up after it, m^3)
	double settle(Item &x, double gives, double keeps);
	// (Stage 485) one set's zones moved over a step: what of them is held up after it (m^3)
	double settle_set(Item &x, Set &s, const Whole &all, double gives, double keeps);
	// (Stage 513) a size of a set's solids as a liquid's turning lifts it: its volume, its weight in the liquid (N/m^3) and
	// how fast it falls alone (its flocs, as they fall together), the slowest first (none: of one size, or all of them flocs)
	struct Lift {
		double m3 = 0.0, n_m3 = 0.0, speed = 0.0;
	};
	std::vector<Lift> lifts_of(const Set &s, const Whole &all, double flocs_m_s) const;
	// (Stage 473) its strata made to hold what lies after the step: a gain from the top of what arrived (a point where
	// it was tipped and its grains are coarse or it is dry, rain out of its cloud, grown in place where nothing is held
	// up), a loss from the top down
	// (Stage 485) they are what rests on the floor: `held_m3` what of its sinking solids its liquid holds up
	void follow_strata(Item &x, bool solid, bool liquid, double held_m3);
	// (Stage 650, GAME_SPEC §11 What floats) how long what comes off its floor takes to rise to where it floats, s (0: none
	// rises): its liquid's depth over its grains' terminal speed
	double rise_seconds(const Item &x, double *depth_m = nullptr) const;
	// (Stage 650) of a solid of which `off_m3` is off its floor, what of that has not yet risen to where it floats, m^3:
	// where its floor's strata held it as they lay, all of it but the share risen (what was held up in its liquid rises
	// with what lay: one rise time); before the lab has followed it off its floor, all of it
	double yet_to_rise(const Item &x, std::string_view species, double off_m3) const;
	// (Stage 485, GAME_SPEC §6 Floating and banding) each solid's volume that rests on the floor or falls to it, m^3, by
	// species id (a lump too): not what floats in its layer's liquid, nor what lies on a denser liquid under it
	// (`off_m3` in all; `rising_m3` what of it, or over it, floats)
	struct Floored {
		std::vector<double> m3;
		double off_m3 = 0.0, rising_m3 = 0.0;
		// by its column's cells from its surface down: the pile a denser liquid bears from there (a cream's, a band's) has too
		// little of it under it to float clear, and stands on the floor
		std::vector<bool> aground;
		std::vector<std::pair<CellId, double>> off; // what of `off_m3` each cell holds (its whole, split side by side: none)
	};
	Floored floored_of(const Item &x) const;
	// (Stage 508, GAME_SPEC §6 Floating and banding) where each solid of a column rests in a gradient a rotor made (its field
	// over 2 g, or the one its profiles formed in, unstirred since; none otherwise: `at` empty): where the liquid is as
	// dense as it, the density a straight line in each layer. By the liquid's own heights, whichever cell holds the solid:
	// a band moves as its gradient does, with no step where it crosses from one layer to the next
	struct Graded {
		enum At : uint8_t { None, Floor, Within, Surface };
		std::vector<At> at; // by species
		std::vector<bool> lump; // whether it lies whole (what the picture and the readings take from here)
		std::vector<double> centre_m3; // its band's middle, m^3 of all the column holds from its floor
		double m3 = 0.0; // all it holds
	};
	Graded graded_of(const Item &x) const;
	// (Stage 485) what lies of its solids off its floor, for the view: each place it lies at (ItemView::Slab)
	void slabs_of(const Item &x, ItemView &v) const;
	// (Stage 482, GAME_SPEC §11 A sediment as strata) what of each solid its pour runs by itself: its top stratum's quanta
	// (none where its strata are of one solid: every solid as before)
	std::vector<int64_t> runs_first(const Item &x) const;
	// (Stage 500, GAME_SPEC §11 Each deposit its own packing) what a mix of solids is: its cohesive grains' mean diameter
	// and excess density, their share of its volume, and all its solids' excess density
	struct Mix {
		double m3 = 0.0, grain_m = 0.0, grain_excess = 0.0, fine = 0.0, excess = 0.0;
		double size_m = 0.0; // every grain's mean diameter, by volume
	};
	Mix mix_of(const std::vector<Item::Stratum::Solid> &solids, const Whole &all) const;
	// the share a mix comes to lie at: its coarse grains set in its flocs' network (their gel point), a heap's at most
	static double fresh_share(double fine, double grain_m, double floc_m);
	// each stratum's packing over the step, and the bed's (their mean by bulk)
	void pack_strata(Item &x, const Whole &all);
	// (Stage 554, GAME_SPEC §11 What grows in a bed's pores) after the step: what came out of each vessel's liquid in it
	// stacks as a heap up to the surface, and past that fills the pores it grew in (Item::grown)
	void follow_grown();
	void lets_go(Item &x, double came, double solids) const; // (Stage 661)
	void born_through(Item &x, double came) const; // (Stage 1413)
	// the solids a cell's reactions brought out of its liquid in the last step, net, m^3 (what dissolved or melted: less than
	// nought)
	double came_out_m3(chem::CellId cell) const;
	// whether what rests in it has grown into one piece: more of its bulk solid than grains lying loose can fill
	static bool block(const Item &x);
	// what is held up of a solid (`s`, of a vessel's whole): its volume and its grains but what the strata hold of them, its
	// grains' diameter
	struct Held {
		double m3 = 0.0, grains = 0.0, size_m = 0.0;
		double tipped_m3 = 0.0, tipped_size_m = 0.0; // (what of it was tipped in and has not landed, its own grains; not in m3)
	};
	Held held_of(const Item &x, const CellState &state, size_t s) const;
	// whether what it holds is of several kinds of grain: more than one solid (that sinks in `density`, or any), or one whose
	// strata differ in size (GRAINS_APART)
	bool several(const Item &x, const CellState &state, double density = 0.0) const;
	// (Stage 482) each solid's own fall in its liquid, m/s, by species id (what floats or lies whole: none)
	std::vector<double> falls_of(const Item &x, const Whole &all) const;
	// what a pour from its top takes of its solids with its liquid, `slice_m3` of its bulk from its level down: Drain's
	// `carried` (its share of the vessel's solids a share of its liquid takes). (Stage 485) Where some rest off its floor,
	// each its own (`of`, by species id; the drain's Edge::carried_of), and how much of them a m^3 of the slice's liquid
	// holds (`thick`)
	struct Carried {
		double share = 0.0, thick = 0.0;
		std::vector<double> of;
		std::vector<chem::SizeShare> sizes; // (Stage 513: of which of its solids' sizes that is)
	};
	Carried carried(const Item &x, double slice_m3) const;
	bool holds_solid_in_liquid(const Item &x) const;
	void holds(const Item &x, bool &solid, bool &liquid) const; // whether it holds a solid, a liquid (its own cell and its layers)
	double liquid_g(const Item &x) const { return layered(x) ? liquid_g(whole(x)) : liquid_g(x.cell); }
	double grams(const Item &x, SpeciesId s) const;
	std::vector<CellId> holding(const Item &x) const; // (Stage 525) the cells what it holds lies in: its own, and its layers while they hold any
	double grams(const std::vector<CellId> &cells, SpeciesId s) const; // in all of them
	// its column's layers for the view, from the top down: each one's liquid, solids, temperature and contents
	void layers_into(const Item &x, ItemView &v) const;
	void drops_into(const Item &x, ItemView &v) const; // (Stage 560)
	void fronts_into(const Item &x, ItemView &v) const; // (Stage 546)
	mutable bool contents_only = false; // (Stage 1041) a view asked for its contents alone (load_of): no slabs made
	mutable bool unlit = false; // (Stage 1287) a view asked for a reading that is no colour (item_view's lit): no scan's colours made
	LayerView cell_layer(CellId c) const; // (Stage 97) one cell as a layer
	// (Stage 716) what a stream from `from` and the liquid of `into` it lands in make at each share of the stream's (Lab::mixed)
	std::vector<LayerView> mixed(const Item &into, const Item &from, std::span<const double> shares) const;
	bool layered_cell(CellId c) const;
	// its temperature as a whole: what it would come to mixed (its heat over its heat capacity)
	double kelvin(const Item &x) const;
	// what it holds as a whole, at its temperature as a whole: its own gas, every layer's solids and liquids
	Fill fill(const Item &x) const;

	// the item named by a command's field, of the kind wanted
	bool item(const json &c, const char *key, Kind kind, int &index, std::string &why);
	// (Stage 184) the item named by a command's field, of the kind whose entry takes the command (KindDef::commands)
	bool instrument(const json &c, const char *key, int &index, std::string &why);

	// moves `amounts` from one item's cell to another's, along a handling edge
	bool move(const Item &from, const Item &to, const std::vector<SpeciesAmount> &amounts, std::string &why);
	bool move_cells(CellId from, CellId to, const std::string &from_id, const std::string &to_id, const std::vector<SpeciesAmount> &amounts, std::string &why); // (Stage 1858) of any two cells

	// (Stage 97, GAME_SPEC §13, Glass tubing) A tubing laid on the bench: its points (cm in the bench's plane), the
	// world's tube made of it, the vessel each end is in (none: the room), and its layer of the picture
	struct Tubing {
		std::string id;
		std::vector<tubing::Point> points;
		int tube = -1; // World::tubes()
		tubing::End a, b;
		bool off = false; // taken off
		int layer = 0;
		int from = -1, to = -1; // (Stage 98) flexible tubing: the syringes whose nozzles its ends are on
		bool stem = false; // (Stage 100) a thermometer's stem: `from` its thermometer, its far end closed, on nothing
		bool closed_a = false, closed_b = false; // (Stage 102) an end of sealed glass: joined to nothing, wherever it lies
	};
	std::vector<Tubing> tubings;
	// (Stage 102) a stretch of a tubing laid holding a liquid: cm along its path from its first point
	struct TubingFill {
		SpeciesId species;
		double from_cm = 0.0, to_cm = 0.0;
		std::vector<std::pair<SpeciesId, double>> molal = {}; // (Stage 110) what is dissolved in it, mol/kg of it
	};

	int find_tubing(const std::string &id) const;
	// the vessels a tubing's end may be in: of glass, whole, upright on the bench (a syringe's hollow is its plunger's)
	std::vector<tubing::Standing> standing() const;
	// an end on what it lies in: the vessel's cell at its height over the floor, or the room's air
	void join_end(Tubing &t, bool end_b);
	// every tubing's layer of the picture, as the bench stands (§12.3, Tubing layers)
	void layer_tubings(const std::vector<tubing::Standing> &stand);
	// Ends follow the bench: each end looked at again where the vessels stand now; one whose vessel is another, or
	// none, is parted and joined anew (at a step's boundary)
	struct Stood {
		int item;
		double x, base;
		bool operator==(const Stood &) const = default;
	};
	std::vector<Stood> stood; // the vessels as the tubings last saw them
	bool follow_tubings(std::string &why);
	// (Stage 98, GAME_SPEC §13, Flexible tubing) A hose between two syringes' nozzles: where a syringe's nozzle is
	// on the bench; how the hose hangs between two (none: it does not reach, or one is off the bench); laid, with
	// the room's air in it; the one on a syringe's nozzle (-1: none); taken off, what it holds into the syringes;
	// hung again as a syringe moves, off by itself where it no longer hangs
	bool nozzle_at(int index, tubing::Point &at) const;
	std::vector<tubing::Point> hose_points(int from, int to) const;
	bool lay_hose(int from, int to, std::string &why);
	int hose_of(int item) const;
	bool take_hose(int at, std::string &why);
	bool follow_hoses(std::string &why);
	bool air_into(int tube, std::string &why); // a tube made, full of the room's air in one slug
	// (Stage 100, GAME_SPEC §13, A thermometer of mercury in glass; lab_thermometer.cpp) its bulb's volume with its
	// glass at a temperature; its stem among the tubings (-1: none); where its stem lies; the stem made and filled; its
	// glass fitted (each step); every stem's heat (each step); stems following their thermometers; what a thermometer
	// of a glass is filled with, where its thread ends with all of it at a temperature, and its scale's two marks, cm
	// up the stem; its thread's end now, and what it reads on its scale
	struct Marks {
		double ice = 0.0, steam = 0.0;
	};
	double bulb_m3(const glass::Vessel &g, double kelvin) const;
	int stem_of(int item) const;
	std::vector<tubing::Point> stem_points(int item) const;
	bool lay_stem(int item, bool counted, std::string &why);
	bool fit_glass(const Item &x);
	void set_stems();
	// (Stage 269, GAME_SPEC §13.19) the knobs: whether one is on for an item (its own, its bench's, on), whether any is
	// set; the masks they make, set at the step's head; `knob`'s command
	bool knob_on(const Item &x, knobs::Knob k) const;
	bool any_knob() const;
	void set_knobs();
	void set_ideal_of(const Item &x); // (Stage 909) its vessel's ideal limits, in its cell and its layers
	void set_ideals(); // (Stage 909) every vessel's, at the step's head: before a pour lands
	double pump_efficiency(const Item &jar) const;
	// (Stage 271) a vessel's wall's knobs off (WallIdeal); a massless ring's temperature, steady between what it
	// touches by the conductances it has (its own where it touches nothing); the lab's bath (H6 off: a reservoir at the
	// room's temperature, made at its first need, found by its name in a lab loaded); a massless thermometer's
	// reading, K: what its bulb's glass touches, by its conductances (none: nullopt)
	uint32_t wall_knobs(const Item &x) const;
	double massless_k(const Item &x, size_t ring) const;
	CellId bath_cell(bool make);
	CellId bath{};
	void set_bypass();
	void set_bath();
	std::optional<double> probe_k(const Item &x) const;
	bool follow_stems(std::string &why);
	bool stems_busy = false; // (a broken thermometer's stem is being taken off: its spill's step does not come back for it)
	double thermometer_mol(const glass::Vessel &g) const;
	double thread_at(const glass::Vessel &g, double kelvin, const SpeciesTable &t) const;
	Marks marks_of(const glass::Vessel &g) const;
	std::optional<double> thread_cm(const Item &x) const;
	std::optional<double> reads_c(const Item &x) const;
	// What runs out of an end open to the room lies in the room's air cell: told of when it begins, and each time it
	// has doubled
	double spilled_ml = 0.0;
	void notice_spills();
	// (bore: cm; Stage 102: stretches of it holding a liquid, ends closed)
	bool lay_tubing(const std::string &id, std::vector<tubing::Point> points, double bore, std::string &why, std::span<const TubingFill> fills = {}, bool closed_a = false,
			bool closed_b = false);
	// (Stage 102) its cells spanned and filled: each stretch of a fill that liquid at the room's temperature, the rest the
	// room's air at its pressure (air_into: all of it air)
	bool fill_tubing(int index, std::span<const TubingFill> fills, std::string &why);
	double widest_tubing() const; // (Stage 98) the widest laid tubing's outside, cm (the stock's at least)
	TubingView tubing_view(const Tubing &t) const;
	// Taken off: its ends parted; each slug's liquid and solids to the end it is nearer along the path (the vessel
	// there, or the room: spilled); its gas leaves the world with it
	bool take_tubing(const std::string &id, std::string &why);

	bool run(const json &c, std::string &why);
	// (Stage 180, GAME_SPEC §13) each command's handler (lab_commands.cpp's COMMANDS: a name, its handler, its marks)
	bool cmd_wait(const json &c, std::string &why);
	bool cmd_wait_until(const json &c, std::string &why);
	bool cmd_take(const json &c, std::string &why);
	bool cmd_place(const json &c, std::string &why);
	bool cmd_move(const json &c, std::string &why);
	bool cmd_stow(const json &c, std::string &why);
	bool cmd_trash(const json &c, std::string &why);
	bool cmd_empty_trash(const json &c, std::string &why);
	bool cmd_restore(const json &c, std::string &why);
	bool cmd_part(const json &c, std::string &why);
	bool cmd_scrap(const json &c, std::string &why);
	bool cmd_sense(const json &c, std::string &why);
	bool cmd_set(const json &c, std::string &why);
	bool cmd_wire(const json &c, std::string &why);
	bool cmd_rig(const json &c, std::string &why);
	bool cmd_circuit(const json &c, std::string &why);
	bool cmd_uncircuit(const json &c, std::string &why);
	bool cmd_reset(const json &c, std::string &why);
	bool cmd_ack(const json &c, std::string &why);
	bool cmd_heat(const json &c, std::string &why);
	bool cmd_unheat(const json &c, std::string &why);
	bool cmd_weigh(const json &c, std::string &why);
	bool cmd_unweigh(const json &c, std::string &why);
	bool cmd_load(const json &c, std::string &why); // (Stage 423)
	bool cmd_unload(const json &c, std::string &why);
	// (Stage 468, GAME_SPEC §13 centrifuge; lab_centrifuge.cpp) a centrifuge's commands, its run's seconds since its
	// start at a tick, whether its rotor turns now, its load's imbalance (g), what it holds put in or taken out, its next
	// event's ticks, and before each step each held tube's field and windage
	bool cmd_lid(const json &c, std::string &why);
	bool cmd_spin(const json &c, std::string &why);
	bool cmd_stop(const json &c, std::string &why);
	// (Stage 546, GAME_SPEC §13 analytical ultracentrifuge) its scan set; what it reads at each of its radii
	bool cmd_scan(const json &c, std::string &why);
	std::vector<double> scan_of(const Item &m, std::vector<uint32_t> *seen = nullptr) const;
	// (Stage 474, GAME_SPEC §13 refractometer, density meter) a sample into its cell, drawn from a vessel; its cell emptied
	bool cmd_sample(const json &c, std::string &why);
	bool cmd_empty(const json &c, std::string &why);
	// every quantum `from` holds, into `to` (its energy with it): along an edge of a hand's, made and taken away
	void move_all(CellId from, CellId to);
	void start_spin(Item &m, double rpm, double timer);
	double spun_s(const Item &m, int64_t tick) const;
	bool turning(const Item &m) const;
	double imbalance_g(const Item &m) const;
	bool load_centrifuge(const json &c, int holder, int thing, std::string &why);
	bool unload_centrifuge(const json &c, int holder, std::string &why);
	int64_t centrifuge_until() const;
	void set_fields();
	bool cmd_tune(const json &c, std::string &why);
	bool cmd_holder(const json &c, std::string &why);
	bool cmd_blank(const json &c, std::string &why);
	bool cmd_tare(const json &c, std::string &why);
	bool cmd_flame_test(const json &c, std::string &why);
	bool cmd_valve(const json &c, std::string &why);
	bool cmd_collar(const json &c, std::string &why);
	bool cmd_light(const json &c, std::string &why);
	bool cmd_button(const json &c, std::string &why); // (Stage 608)
	bool cmd_stir(const json &c, std::string &why);
	bool cmd_shake(const json &c, std::string &why); // (Stage 560)
	bool cmd_divider(const json &c, std::string &why);
	bool cmd_tie(const json &c, std::string &why); // (Stage 900) `tie`, `untie`
	bool cmd_line(const json &c, std::string &why); // (Stage 1858) `line`, `unline`
	bool cmd_wear(const json &c, std::string &why); // (Stage 1550) `wear`, `take_off`
	bool cmd_hand(const json &c, std::string &why); // (Stage 1559) `lift`, `set_down`
	bool take_into_hand(int at, std::string &why); // (Stage 1803) the place it was in lets go of it, and it remembers it
	auto off_burner(int at, const Item &was) -> void; // (Stage 1803) the burner recorded under it lets go of it: it is somewhere else (WAS: where it stood)
	auto out_of_hand(int at) -> void; // (Stage 1803) let go over nothing valid: back where it was, as it was
	bool cmd_hold(const json &c, std::string &why);
	Kind poured_kind(const json &c, const char *key) const;
	bool cmd_unpour(const json &c, std::string &why);
	bool cmd_cap(const json &c, std::string &why);
	bool cmd_pump(const json &c, std::string &why);
	bool cmd_pour(const json &c, std::string &why);
	bool cmd_drop(const json &c, std::string &why); // (Stage 1631)
	bool cmd_tip(const json &c, std::string &why);
	bool cmd_fill(const json &c, std::string &why);
	bool cmd_under(const json &c, std::string &why);
	bool cmd_undrain(const json &c, std::string &why);
	bool cmd_stand(const json &c, std::string &why);
	bool cmd_lead(const json &c, std::string &why);
	bool cmd_attach(const json &c, std::string &why);
	bool cmd_detach(const json &c, std::string &why);
	bool cmd_probe(const json &c, std::string &why);
	bool cmd_frame(const json &c, std::string &why);
	bool cmd_thermal(const json &c, std::string &why);
	bool cmd_plunger(const json &c, std::string &why);
	bool cmd_tube(const json &c, std::string &why);
	bool cmd_untube(const json &c, std::string &why);
	bool cmd_tubing(const json &c, std::string &why);
	bool cmd_note(const json &c, std::string &why);
	bool cmd_relabel(const json &c, std::string &why); // (Stage 1170)
	bool cmd_rules(const json &c, std::string &why); // (Stage 238)
	bool cmd_knob(const json &c, std::string &why); // (Stage 269)
	bool cmd_preset(const json &c, std::string &why); // (Stage 271)
	bool cmd_area(const json &c, std::string &why); // (Stage 360)
	bool cmd_unarea(const json &c, std::string &why); // (Stage 360)
	bool cmd_law(const json &c, std::string &why); // (Stage 386)
	bool cmd_record(const json &c, std::string &why);
	bool cmd_goal(const json &c, std::string &why);
	bool cmd_submit(const json &c, std::string &why);

	// (Stage 110, GAME_SPEC §9 "Cells and circuits", §13) leads between terminals: an electrode's clip (its id) or a
	// multimeter's ("meter.com", "meter.v"); the circuit made of them each step; what a multimeter reads
	struct Lead {
		std::string a, b;
		bool operator==(const Lead &) const = default;
	};
	std::vector<Lead> leads;
	bool terminal(const std::string &name, std::string &why) const; // a terminal of an item in the room
	chem::Circuit circuit_now(std::vector<std::string> *terminals = nullptr) const;
	void set_circuit(); // before a step: the world's circuit, as the items and leads stand now (and its tubes' ends' sides)
	// (Stage 139) the side of its vessel an item standing there takes: the first left of its middle, the next right (as
	// the screen stands them)
	uint8_t stand_side(int index) const;
	// (Stage 139) two electrodes standing in one vessel split it at its middle and hold its sides apart; with fewer
	// they let it go (its sides one again once alike); a divider's hold stays
	void split_for_rods(int vessel);
	int rods_in(int vessel) const;
	bool sides_held(int vessel) const;
	bool circuit_command(const std::string &what, const json &c, std::string &why); // stand (an electrode), lead, unlead, bridge
	std::optional<double> meter_volts(const Item &meter) const; // the truth across its terminals (none: open)
	std::optional<double> meter_reading(const Item &meter) const; // what it shows
	// (Stage 151) a multimeter's current through its mA input (its leads on com and a), the truth and what it shows
	std::optional<double> meter_amps(const Item &meter) const;
	std::optional<double> meter_amps_reading(const Item &meter) const;
	// (Stage 151) a supply's output as it is (its settings within its accuracy), and its voltage and current as the step
	// left them (open: its voltage, nought); what its displays read back
	void supply_output(const Item &supply, double &volts, double &amps) const;
	void supply_now(const Item &supply, double &volts, double &amps) const;
	void supply_reading(const Item &supply, double &volts, double &amps) const;
	// (Stage 140) the current through an LED (anode to cathode) or a resistor (a to b) as the step left it (none: not
	// on the bench); an LED's light, its luminous intensity (mcd) at that current
	std::optional<double> element_amps(const Item &x) const;
	double rod_mol(const std::string &material) const; // a rod's metal
};

} // namespace lab
