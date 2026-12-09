#pragma once
// A flame's fields (GAME_SPEC §12.5, A flame's fields; Stage 313; the roadmap's T-LIQ-6, R-LIQ-6). A flame's shape is
// not drawn: it is solved, ahead of time, by a simple simulation without chemistry: an axisymmetric buoyant jet at low
// Mach number, its gas a mixture fraction burnt as Burke and Schumann's sheet would burn it (its temperature, so its
// density, a function of how much of the stream is in it), its soot formed where it is rich and hot and burnt where it
// is lean and hot. Such a flame flickers by itself: its puffs leave its tip at a frequency its bore sets.
//
// A burner's flame is a ladder of such solutions (a Bunsen's valve, a spirit burner's burning) made at build time
// (chem_flamegen, as chem_glassgen makes the glassware's shapes): each rung its fields' mean through every line of
// sight (Abel's projection), as columns on a grid over its own box. Between two rungs the box goes straight and the
// grid is read at the same share of each box, so a shape morphs into the next and a valve's smooth turn is a smooth
// change on the screen. Pure: nothing here is state.

#include <array>
#include <string>
#include <vector>

namespace lab::flame_field {

// what lies along a line of sight through a flame, a channel each: its premixed inner cone (a Bunsen's, open to its
// air), its mantle (the sheet where its fuel meets the air: its light the chemiluminescence of what burns there), its
// soot (what glows by heat), and its hot gas (what the long-wave sees; later its shimmer)
enum Channel : int { INNER = 0, MANTLE = 1, SOOT = 2, HOT = 3 };
inline constexpr int CHANNELS = 4;
inline constexpr int GRID_X = 16; // across: half its width, from its axis out
inline constexpr int GRID_Z = 48; // up: its height, from its burner
inline constexpr int GRID = GRID_X * GRID_Z * CHANNELS; // [z][x][channel]
// (Stage 314) a flame's cycle (its puffs) as its harmonics over its mean: the n-th's cosine and sine grids at 2 (n - 1)
// and 2 (n - 1) + 1, its phase nought where its light rises through its mean (so every rung's puff leaves at the same
// phase, and a shape morphs into the next as the parameter moves)
inline constexpr int HARMONICS = 3;
inline constexpr int WAVES = 2 * HARMONICS;

// one rung of a ladder: its parameter, its box (m), its columns over the box (each channel's emission per volume
// times the path, its own units: a flame's light reads them by its calibration), and what was measured of it
struct Rung {
	double param = 0.0;
	double half_width_m = 0.0, height_m = 0.0;
	double flicker_hz = 0.0; // its light's cycle (0: it did not flicker)
	double stoichiometric_m = 0.0; // the mean height on its axis where its mixture is stoichiometric (Roper's flame height)
	double steps = 0.0; // the solver's steps
	double floor = 0.0; // (Stage 320) its floor's share of its free rung's box's height (0: none: free)
	std::array<float, GRID> mean{};
	std::array<std::array<float, GRID>, WAVES> wave{}; // (Stage 314) its cycle's harmonics (none where it stands still)
	// (Stage 314) the share of its fluctuation the first n harmonics hold, n = 1, 2, ... (none: it did not flicker)
	// (what no harmonic holds: its truncation and its cycles' differences from one another)
	std::vector<double> captured;
	float at(int x, int z, int c) const { return mean[static_cast<size_t>((z * GRID_X + x) * CHANNELS + c)]; }
};

struct Kind {
	std::string name; // "bunsen", "spirit"
	std::vector<Rung> rungs; // by their parameter, rising
	// (Stage 320) its rungs solved again against a floor at each share of their free box's height (falling), each list as
	// `rungs`, parameter for parameter (none: its flames are short of any floor)
	std::vector<double> floor_shares;
	std::vector<std::vector<Rung>> floors;
};

// the built ladders (chem_flamegen's)
const std::vector<Kind> &table();
const Kind *kind(const std::string &name);

// A flame at a parameter: its box and its grid, each rung's grid read at the same share of its own box. Below its
// first rung the first's, shrunk to nothing as the parameter goes to nought; above its last the last's.
struct Field {
	double half_width_m = 0.0, height_m = 0.0;
	std::array<float, GRID> grid{};
	std::array<std::array<float, GRID>, WAVES> wave{}; // (Stage 314) its cycle's harmonics, as a rung's
	float at(int x, int z, int c) const { return grid[static_cast<size_t>((z * GRID_X + x) * CHANNELS + c)]; }
	// a channel's column at (across, up), shares of the box's half width and height: bilinear between cell centres
	double read(int c, double across, double up) const;
	// a channel's columns summed over the box (its share of a cell each), times the cell's area in shares
	double total(int c) const;
	// (Stage 314) its grid as it is at `cycles` of its cycle, averaged over the `span` (in cycles) up to it: each
	// harmonic's turned to its phase at the span's middle and times sinc(pi n span), a closed form of the time
	// (a span of a whole cycle its mean); no column under nought. Its harmonics none: its mean.
	Field at_phase(double cycles, double span) const;
};
Field at(const Kind &k, double param);
// (Stage 320) under a floor `gap_m` over its burner (0 or less: none): at a share of its free box's height of 1 or more
// as it is free; under it, between the free field and its first floor's, its floors' and under its last the last's,
// bilinear in the parameter and the share, its box's top the floor
Field at(const Kind &k, double param, double gap_m);
// (Stage 314) how fast a burner's flame puffs (Hz): its bore's (Cetegen and Ahmed, 1.5 / sqrt(D)), to a 64th of a
// hertz, so a whole number of cycles fits the pass's 64 s of phase and its wrap is no step
double flicker_hz(const std::string &kind);
// (Stage 369) a round source's: 1.5 / sqrt(D), D its diameter (m), to a 64th of a hertz (a steam's plume over a mouth)
double puff_hz(double diameter_m);
// a factor sinc(pi x), exact near nought
double sinc_pi(double x);

// How a burner's flame is drawn (data/flame.json "field"): at `drawn` of its true size, each channel's light an
// emitter's (`emitter`, none for the hot gas) times `light` pixels of path a unit of its column a metre (its column's
// metres the pixels'), calibrated to Stage 82's cone by luminance: its brightest line of sight as bright as the cone's
// (across its base) at the ladder's reference (a Bunsen's inner cone `inner_light` of that), its soot's at the
// sootiest the cone was (a Bunsen's at `soot_at`, a spirit's at its reference); its hot gas's long-wave the cone's
struct Look {
	double drawn = 1.0;
	std::array<double, CHANNELS> light{};
	std::array<const char *, CHANNELS> emitter{};
	std::array<double, CHANNELS> luminance{}; // (Stage 314) each emitter's luminance (none for the hot gas)
};
const Look &look(const std::string &kind);
// the cone a flame was before (Stage 82): its volume (m^3) at a parameter, and its light's share that was soot's
double cone_volume_m3(const std::string &kind, double param);
double cone_soot_share(const std::string &kind, double param);

// ---- the solver (chem_flamegen's; tests read what it made)

// A stream leaving a round bore into still air: what is in it, and how it burns
struct Stream {
	double bore_radius_m = 0.0;
	double speed_m_s = 0.0; // its mean speed as it leaves (Poiseuille's profile across the bore)
	double kelvin = 300.0, molar_mass = 16.04; // as it leaves
	double fuel = 1.0, oxygen = 0.0; // its fuel's and oxygen's mass fractions, unburnt
	double oxygen_per_fuel = 4.0; // stoichiometric, by mass
	double adiabatic_k = 2226.0; // its fuel's with air, at stoichiometric
	double soot_phi = 2.0; // where its mixture is this rich and hot, soot forms
	double diffusivity = 2.2e-5; // its fuel's in air at the room, m^2/s
	// the premixed inner cone (a Bunsen's, open to its air): the cold stream's mean speed and its laminar flame speed
	// (m/s; 0: none), its brightness's share of the full (a ramp to nothing at the rich limit)
	double cold_speed_m_s = 0.0, flame_speed_m_s = 0.0, cone_light = 0.0;
	double stoichiometric_z() const; // its mixture fraction at stoichiometric
	double phi(double z) const; // a mixture's equivalence ratio, unburnt
};
// a Bunsen's stream at its valve, a spirit burner's at its burning's share of its wick's (data/flame.json "field")
Stream bunsen(double valve);
Stream spirit(double share);
// a stream solved to its rung (its frames, if asked: every `frame_hz` of a second after it settles, each projected)
// (Stage 320) `floor_m` over the bore (0: none): a wall across its top there, its domain wider (`floor_across`), its
// flame's light faded to nothing within its quench layer of the wall; its box's top the floor
Rung solve(const Stream &s, double param, double floor_m = 0.0);

// (Stage 320) what of a flame's light lives at a distance from a cold wall (m): nothing at it, all of it from its quench
// layer on (half of methane in air's quenching distance), smoothly between
double quench_share(double from_wall_m);
// methane's laminar flame speed at an equivalence ratio (m/s): a parabola in its logarithm through the measured points
// (data/flame.json "field"), nought past the rich limit
double flame_speed(double phi);

} // namespace lab::flame_field
