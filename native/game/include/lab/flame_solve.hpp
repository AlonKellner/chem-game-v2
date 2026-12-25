#pragma once
// A flame's fields solved (GAME_SPEC §12.5, A flame's fields; Stage 313): the solver chem_flamegen runs at build time,
// apart from the ladders' reading in play (lab/flame_field.hpp; Stage 481). Pure, and given everything it reads (its
// `Data`): a rung is a function of its inputs and of this solver alone, so its key in the generator's cache is those
// (chem_flamegen; docs/TDD_481_FLAME_SOLVE_KEYS.md): the solver by its revision (Stage 635). It includes nothing of the
// lab's but the core's portable math.

#include <array>
#include <string>
#include <utility>
#include <vector>

namespace lab::flame_field {

// (Stage 635, docs/TDD_635_RUNGS_FASTER.md) the solver's revision, a rung's key in place of its source text: a change
// that keeps every rung's bits (a faster loop) keeps it, and solves nothing again; a change that moves a rung's bits
// changes it, and every rung is solved again. Held by lab_tests' "flame_revision" (a sample of every kind of rung solved
// again, to its last bit, whenever the solver's sources change) and by the weekly uncached run (every rung). Revision 1
// is the source digest the rungs were keyed by before (Stage 481's), so no rung was solved again for it.
inline constexpr const char *SOLVER_REVISION = "f5779b25c5ad2dc58a60bd8339c91f6f882a9c7f5be5eb7548d8e56a7d477400"; // (Stage 1293: the fifth column, its side as photographed)

// what lies along a line of sight through a flame, a channel each: its premixed inner cone (a Bunsen's, open to its
// air), its mantle (the sheet where its fuel meets the air: its light the chemiluminescence of what burns there), its
// soot (what glows by heat), and its hot gas (what the long-wave sees; later its shimmer); (Stage 1293) and its burner's
// stream glowing by heat (what a salt in it glows by: the stream's density, its share of the gas, times the Boltzmann
// factor of a 589 nm line at the gas's temperature, over its value at 2000 K; the soot's own law at its own light)
enum Channel : int { INNER = 0, MANTLE = 1, SOOT = 2, HOT = 3, GLOW = 4 };
inline constexpr int CHANNELS = 5;
inline constexpr int GRID_X = 16; // across: half its width, from its axis out
inline constexpr int GRID_Z = 48; // up: its height, from its burner
inline constexpr int GRID = GRID_X * GRID_Z * CHANNELS; // [z][x][channel]
// (Stage 314) a flame's cycle (its puffs) as its harmonics over its mean: the n-th's cosine and sine grids at 2 (n - 1)
// and 2 (n - 1) + 1, its phase nought where its light rises through its mean (so every rung's puff leaves at the same
// phase, and a shape morphs into the next as the parameter moves)
inline constexpr int HARMONICS = 3;
inline constexpr int WAVES = 2 * HARMONICS;
// (Stage 538) the soot just under a floor, by how far from the middle: its share of the gas by mass, a bore's radius of
// the gas's height under the floor, in rings a bore's radius wide (none: no floor, or none reaches it)
inline constexpr int UNDER = 16;
using Under = std::array<float, UNDER>;

// one rung of a ladder: its parameter, its box (m), its columns over the box (each channel's emission per volume
// times the path, its own units: a flame's light reads them by its calibration), and what was measured of it
struct Rung {
	double param = 0.0;
	double half_width_m = 0.0, height_m = 0.0;
	double flicker_hz = 0.0; // its light's cycle (0: it did not flicker)
	double stoichiometric_m = 0.0; // the mean height on its axis where its mixture is stoichiometric (Roper's flame height)
	double steps = 0.0; // the solver's steps
	// (Stage 535) its soot: the most anywhere (ppm by volume), the most of any height's over its area (ppm cm^2), the
	// height it has a tenth of that by, and how hot it is where it is most (as the solve ended)
	double soot_ppm = 0.0, soot_ppm_cm2 = 0.0, soot_from_m = 0.0, soot_k = 0.0;
	double floor = 0.0; // (Stage 320) its floor's share of its free rung's box's height (0: none: free)
	std::array<float, GRID> mean{};
	std::array<std::array<float, GRID>, WAVES> wave{}; // (Stage 314) its cycle's harmonics (none where it stands still)
	Under soot_under{}; // (Stage 538)
	// (Stage 314) the share of its fluctuation the first n harmonics hold, n = 1, 2, ... (none: it did not flicker)
	// (what no harmonic holds: its truncation and its cycles' differences from one another)
	std::vector<double> captured;
	float at(int x, int z, int c) const { return mean[static_cast<size_t>((z * GRID_X + x) * CHANNELS + c)]; }
};

// ---- the solver (chem_flamegen's; tests read what it made)

// what the solver reads of data/flame.json ("field", and "spirit"'s wick), to its last bit (Stage 481: given, never
// read by the solver from the embedded data, so its source is the key and the data is the rung's)
struct Fuel {
	double diffusivity = 0.0, molar_mass = 0.0, oxygen_per_fuel = 0.0, air_mol_per_mol = 0.0, adiabatic_k = 0.0, soot_rate = 0.0, boils_k = 0.0;
	std::vector<double> speed_phi, speed_cm_s;
	double rich_limit = 0.0, cone_fade = 0.0;
};

// (Stage 535) one of NIST's steady methane flames, its soot measured: its methane, its air's speed round it
struct SootCheck {
	double ml_s = 0.0, coflow_m_s = 0.0;
};

struct Data {
	int cells = 4;
	double across = 5, least_high = 16, most_high = 48, corner = 0.01, coflow = 0.02, sponge = 0.2, settle = 0.3, average = 0.4;
	double air_k = 300, air_m = 28.97, air_o = 0.233, nu = 1.6e-5, exponent = 1.7, courant = 1.5;
	double sheet = 0.25;
	// (Stage 535) soot (Lautenberger et al. 2005): what forms it and what burns it, each nought, its most and nought again
	// by its mixture (multiples of the stoichiometric) and its temperature; the strain (1/s) its growth is halved at
	std::array<double, 3> soot_form_phi{}, soot_form_k{}, soot_burn_phi{};
	double soot_burn = 0.0, soot_burn_from = 0.0, soot_burn_per_k = 0.0, soot_strain = 1.0, soot_density = 1800.0;
	std::vector<double> state_phi, state_k; // a methane flame's measured temperature by its mixture
	double steady_damp = 0.0, steady_mean = 0.0; // 1/s
	double soot_check_bore_mm = 0.0;
	std::vector<SootCheck> soot_checks;
	Fuel methane, ethanol;
	double bore_mm = 10, gas_ml_min = 600, least = 0.2, primary_air = 0.85, cone_mm = 0.3;
	// (Stage 565) a gas burner of another make and fuel (data/flame.json "field" "cartridge"): its fuel's row, its bore,
	// its gas wide open, its least and its primary air, as a Bunsen's. Read after all else, so what the Bunsen's and the
	// spirit burner's rungs are keyed by (the first `shared_reads` of what was read) is as it was
	struct Burner {
		std::string name, fuel_name;
		Fuel fuel;
		double bore_mm = 10, gas_ml_min = 600, least = 0.2, primary_air = 0.85;
	};
	std::vector<Burner> burners;
	size_t shared_reads = 0;
	const Burner *burner(const std::string &name) const {
		for (const Burner &b : burners) {
			if (b.name == name) {
				return &b;
			}
		}
		return nullptr;
	}
	double puff_hz_sqrt_m = 1.5; // (Stage 314) Cetegen and Ahmed's (a steam cloud's puffs)
	double salt_edge_per_m = 800.0; // (Stage 1293) a salt flame's light at its side: decades a metre past 60 % of its row's most (photographed)
	double wick_kg_s = 0.0, wick_radius = 0.0;
	// (Stage 1014) a spirit burner's: its flame solved with its flicker damped away (a wick's small flame in still air
	// stands still), its domain its own least height (its soot ends inside it). What was read for them, apart from the
	// rest: a spirit burner's rungs alone are keyed by it
	bool spirit_steady = false;
	double spirit_least_high = 0.0; // bore radii (0: `least_high`)
	std::vector<std::pair<std::string, std::string>> spirit_reads;
	double floor_across = 16, quench_m = 0.00095; // (Stage 320) a floored domain's width (bore radii); a cold wall's quench
	double gravity = 0.0; // (Stage 481) m/s^2: data_of gives chem::STANDARD_GRAVITY (Stage 420: one constant, written once)
};
// data/flame.json's text read into what the solver reads; (Stage 481) `read`, if given, gets every value it read, in
// order, as its JSON pointer and its text (an absent optional one with no text): a rung's key holds them, and nothing
// else of the file, so a change the solver never reads (a flame's look, its metals' lines) solves no rung again
using Read = std::vector<std::pair<std::string, std::string>>;
Data data_of(const std::string &flame_json, Read *read = nullptr);

// A stream leaving a round bore into still air: what is in it, and how it burns
struct Stream {
	double bore_radius_m = 0.0;
	double speed_m_s = 0.0; // its mean speed as it leaves (Poiseuille's profile across the bore)
	double kelvin = 300.0, molar_mass = 16.04; // as it leaves
	double fuel = 1.0, oxygen = 0.0; // its fuel's and oxygen's mass fractions, unburnt
	double oxygen_per_fuel = 4.0; // stoichiometric, by mass
	double adiabatic_k = 2226.0; // its fuel's with air, at stoichiometric
	double soot_rate = 0.0; // (Stage 535) the most soot it forms, kg/(m^3 s)
	double coflow_m_s = -1.0; // (Stage 535) the air's speed round it (under nought: Data's)
	bool steady = false; // (Stage 535) solved with its flicker damped away
	double diffusivity = 2.2e-5; // its fuel's in air at the room, m^2/s
	// the premixed inner cone (a Bunsen's, open to its air): the cold stream's mean speed and its laminar flame speed
	// (m/s; 0: none), its brightness's share of the full (a ramp to nothing at the rich limit)
	double cold_speed_m_s = 0.0, flame_speed_m_s = 0.0, cone_light = 0.0;
	double air_oxygen = 0.233; // (Stage 481) the air's oxygen, its mass fraction (Data's air_o)
	double stoichiometric_z() const; // its mixture fraction at stoichiometric
	double phi(double z) const; // a mixture's equivalence ratio, unburnt
};
// a Bunsen's stream at its valve, a spirit burner's at its burning's share of its wick's (data/flame.json "field")
Stream bunsen(const Data &d, double valve);
// (Stage 565) a gas burner of another make's, as a Bunsen's: its fuel's stream at its valve
Stream gas_burner(const Data &d, const Data::Burner &b, double valve);
Stream spirit(const Data &d, double share);
// (Stage 488) a round jet of methane at the room's temperature, `kg_s` through a bore `bore_m` wide: Sunderland et
// al.'s flames (Combust. Flame 116, 1999), the solver held to their stoichiometric lengths (`checks`)
Stream jet(const Data &d, double bore_m, double kg_s);
// (Stage 535) one of NIST's methane flames on Santoro's burner, steady: what the soot is held to (`soot_checks`)
Stream soot_check(const Data &d, double gas_ml_s);
// a stream solved to its rung (its frames, if asked: every `frame_hz` of a second after it settles, each projected)
// (Stage 320) `floor_m` over the bore (0: none): a wall across its top there, its domain wider (`floor_across`), its
// flame's light faded to nothing within its quench layer of the wall; its box's top the floor. (Stage 635) Its rows
// shared over `threads`: the same bits at any count
Rung solve(const Data &d, const Stream &s, double param, double floor_m = 0.0, int threads = 1);
// (Stage 648, GAME_SPEC §12.5 "What a flame meets") what stands over a burner on the bench: a vessel on a tripod's wire
// gauze, or a crucible in its pipeclay triangle; either's bottom the bench's one gap over its mouth (FREE: nothing)
enum Over : int { FREE = -1, GAUZE = 0, CRUCIBLE = 1, OVERS = 2 };

// (Stage 648) a plain-woven wire gauze: its mesh's pitch and its wire's diameter (m), and the pressure it takes (Azizi
// 2019, Chem. Eng. Sci. 207:464, eq. 2, 3, 5, 12): K = (1 - a^2) / a^2 x (A Re^-P + B) of half the gas's density times
// its speed squared, `a` its open area ((M - b) / M)^2, Re its wire's Reynolds number at the speed coming to it
struct Gauze {
	double mesh_m = 0.0, wire_m = 0.0; // (none: no gauze)
	double a = 0.0, p = 0.0, b = 0.0; // A, P, B
	// its K at a speed (m/s) through a gas of a kinematic viscosity (m^2/s)
	double loss(double speed_m_s, double nu_m2_s) const;
};
// (Stage 648) what stands over a flame on the bench: its bottom `gap_m` over the bore (0: nothing), `half_m` from the
// axis (0: wider than the flame spreads, Stage 320's floor), from there up; a gauze at its bottom beside it. Its domain:
// open at its top `top_m` over the bore (at least `over` bore radii over the body's bottom), as wide as the floor's
// (`floor_across`), or, without a gauze, `side` bore radii past the body's side (its gas passing up beside it)
struct Body {
	double gap_m = 0.0, half_m = 0.0;
	Gauze gauze;
	double top_m = 0.0, side = 8.0, over = 6.0;
	// (Stage 648, inbox question 116) its shape as drawn: its half width at its rim (none: its bottom's), its rim that
	// high over its bottom (none: past the domain's top); a frustum between, solid, open air over its rim
	double rim_m = 0.0, tall_m = 0.0;
	double half_at(double over_bottom_m) const; // (its half width that high over its bottom: 0 under it and over its rim)
};
Rung solve(const Data &d, const Stream &s, double param, const Body &body, int threads = 1);
// (Stage 648) what stands over a burner on the bench (data/flame.json "field" "bench"): each of Over's bottom's half width
// and gauze, and its domain's
struct Bench {
	std::array<double, OVERS> half_m{}, rim_m{}, tall_m{};
	std::array<Gauze, OVERS> gauze{};
	double above_m = 0.0, side = 8.0, over = 6.0;
	// (Stage 648) a flame whose free tip passes the bench's gap by less than this meets what stands there by its tip
	// alone: what is solved under it is eased in over this reach (read by the lab alone, no rung's key)
	double tip_m = 0.0;
	int overs = 0; // (how many are solved: none, a gauze's, a crucible's too)
	// a rung's body under `o`, its bottom at its burner's gap: none (its gap 0) where its free box (`free_height_m` high,
	// as solved) is short of it; its domain's top `above_m` over its bottom at most, its free box's top at least.
	// (inbox question 116) `open`: its domain open to its free box's top (a rung whose light reached `above_m`'s cap)
	Body body(int o, double gap_m, double free_height_m, bool open = false) const;
	// (inbox question 116) whether a rung solved under BODY reached its domain's top: its box that high (its light cut
	// there), so it is solved again `open`
	static bool capped(const Body &body, double box_height_m);
};
Bench bench_of(const std::string &flame_json);

// (Stage 320) what of a flame's light lives at a distance from a cold wall (m): nothing at it, all of it from its quench
// layer on (half of methane in air's quenching distance), smoothly between
double quench_share(const Data &d, double from_wall_m);
// Abel's projection of an axisymmetric cell field (Nr x Nz cells of h, cell (i, j) at f[i * Nz + j]): the column through
// each cell's x, both halves of each line of sight. (Stage 648, inbox question 116) Where `solid` marks a body's cells and
// a line of sight meets one, its near half alone, the body's cells none of it: what is behind a body is hidden by it.
// `through`: both halves still, the body's cells none of it (its hot gas: it bends the wall's light, seen past or through
// what stands over it, on all of its way)
std::vector<double> seen_columns(const std::vector<double> &f, int Nr, int Nz, double h, const std::vector<unsigned char> *solid = nullptr, bool through = false);
// methane's laminar flame speed at an equivalence ratio (m/s): a parabola in its logarithm through the measured points
// (data/flame.json "field"), nought past the rich limit
double flame_speed(const Data &d, double phi);
double flame_speed(const Fuel &f, double phi); // (Stage 565) a fuel's
// a factor sinc(pi x), exact near nought
double sinc_pi(double x);
// a channel's column at (across, up), shares of the box's half width and height, of a grid: bilinear between cell
// centres, nought outside the box (Field::read; chem_flamegen's preview)
double read_grid(const std::array<float, GRID> &grid, int c, double across, double up);

} // namespace lab::flame_field
