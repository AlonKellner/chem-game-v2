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

#include "lab/flame_sides.hpp"
#include "lab/flame_solve.hpp"

#include <array>
#include <string>
#include <vector>

namespace lab::flame_field {

// (Stage 523) where a burner's flame is on its ladder: a Bunsen's gas and air by their openings (0 to 1), one number
// where one sets both (and a spirit burner's burning, its share of its wick's)
struct Point {
	double gas = 0.0, air = 0.0;
	Point() = default;
	Point(double both) : gas(both), air(both) {} // (implicit: the line's)
	Point(double g, double a) : gas(g), air(a) {}
	bool operator==(const Point &) const = default;
};

struct Kind {
	std::string name; // "bunsen", "spirit"
	std::vector<Rung> rungs; // by their parameter, rising
	// (Stage 648) its rungs solved again under what stands over it on the bench (Over: GAUZE, CRUCIBLE), its bottom
	// `bench_gap_m` over the burner's mouth, each list as `rungs`, parameter for parameter (a rung whose free flame is short
	// of the gap: its free rung itself); none: nothing over it is solved
	double bench_gap_m = 0.0;
	std::vector<std::vector<Rung>> floors;
	// (Stage 523, GAME_SPEC §12.5 "Gas and air apart") a Bunsen's sides, by how far `toward`, rising: ladders of the same
	// airs (a rung's parameter) and floors, each its gas that share of the way from the line (its air's own opening: `rungs`)
	// to its least (-1) or wide open (1). Each ends where it meets the line, on the line's own rung
	double toward = 0.0;
	std::vector<Kind> sides;
};

// the built ladders (chem_flamegen's)
const std::vector<Kind> &table();
// (Stage 635) the ladders as chem_flamegen solved them, to their last bit: before table()'s settling of their waves and
// its joining of each side to its line (a copy, made at each call: lab_tests' flame_revision)
std::vector<Kind> built();
const Kind *kind(const std::string &name);

// (Stage 488) a jet of methane at a measurement's conditions (data/flame.json "checks"), solved at build time as the
// rungs are: what the tests hold the solver to (Sunderland et al. 1999's stoichiometric lengths)
struct Check {
	double bore_m = 0.0, kg_s = 0.0;
	double stoichiometric_m = 0.0, height_m = 0.0, flicker_hz = 0.0;
};
const std::vector<Check> &checks();

// (Stage 535) NIST's steady methane flames (data/flame.json "soot_checks"), solved at build time: each one's soot, as a
// rung's
struct SootMeasure {
	double ml_s = 0.0;
	double soot_ppm = 0.0, soot_ppm_cm2 = 0.0, soot_from_m = 0.0, soot_k = 0.0, stoichiometric_m = 0.0, flicker_hz = 0.0;
};
const std::vector<SootMeasure> &soot_measures();

// A flame at a parameter: its box and its grid, each rung's grid read at the same share of its own box. Below its
// first rung the first's, shrunk to nothing as the parameter goes to nought; above its last the last's.
struct Field {
	double half_width_m = 0.0, height_m = 0.0;
	std::array<float, GRID> grid{};
	std::array<std::array<float, GRID>, WAVES> wave{}; // (Stage 314) its cycle's harmonics, as a rung's
	Under soot_under{}; // (Stage 538) the soot just under what it meets, as a rung's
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
// (Stage 523) its gas and air apart: between the two ladders its gas lies between, at its air: on the line the line's
// field to the last bit, and from it continuous every way
Field at(const Kind &k, Point p);
// (Stage 648) under what stands `gap_m` over its burner (0 or less: nothing; `over` which, GAUZE or CRUCIBLE): at its
// free box's height or more as it is free; at the bench's gap (and under it) the rung solved under it; between the two
// the free field and that one mixed by the gap's share of the way down (a vessel set down onto its tripod)
Field at(const Kind &k, Point p, double gap_m, int over = GAUZE);
// (Stage 538) the soot just under what stands over it at the bench's gap, at a distance (m) from the middle along its
// outside: its share of the gas by mass (a Bunsen's; none past what is solved). The last flames asked for are kept
double soot_under(const std::string &kind, Point p, double along_m, int over = GAUZE); // (Stage 565) a burner's of its kind
// (Stage 559) its box alone, the same to the bit: where a flame stands is asked several times a frame
struct Box {
	double half_width_m = 0.0, height_m = 0.0;
};
Box box_at(const Kind &k, Point p, double gap_m, int over = GAUZE);
// (Stage 648) the share of the way from its free field (0) to the one solved under what stands over it (1), at a gap
double under_share(const Kind &k, Point p, double gap_m);
// (Stage 314) how fast a burner's flame puffs (Hz), to a 64th of a hertz, so a whole number of cycles fits the pass's
// 64 s of phase and its wrap is no step: (Stage 488) the mean of its free rungs' that puff (`puffs`); none, its bore's
// (Cetegen and Ahmed, 1.5 / sqrt(D))
double flicker_hz(const std::string &kind);
// (Stage 488) whether a rung is drawn puffing: its first harmonics hold `cycle_held` of its fluctuation
bool puffs(const Rung &r);
// (Stage 369) a round source's: 1.5 / sqrt(D), D its diameter (m), to a 64th of a hertz (a steam's plume over a mouth)
double puff_hz(double diameter_m);

// (Stage 595, GAME_SPEC §12.5 "A grid of small flames") a burner whose mouth is a head of a grid of holes (a Meker's: a
// "field" object with a "grid"): its holes square, `hole_m` across, at `pitch_m`, on a square lattice one at its middle,
// each wholly within its head (`head_m` across). Its ladders are one hole's flame, solved; each rung is drawn as that
// flame repeated over every hole (a line of sight at x through the column of holes at x_k meets as many of its flames
// as that column holds), what each holds over a line of sight summed, and its mantle, soot and hot gas, where the
// flames merge, no more than one gas as hot as one flame's middle across the whole head
struct Grid {
	double head_m = 0.0, pitch_m = 0.0, hole_m = 0.0;
	std::vector<std::pair<double, int>> columns; // each column of holes: how far from the middle (m, both sides), how many
	int holes = 0;
	double reach_m = 0.0; // its farthest column's middle from its head's
};
const Grid *grid_of(const std::string &kind); // (none: one mouth)
// one hole's rung as its head's
Rung tiled(const Grid &g, const Rung &hole);

// How a burner's flame is drawn (data/flame.json "field"): at `drawn` of its true size, each channel's light an
// emitter's (`emitter`, none for the hot gas) times `light` pixels of path a unit of its column a metre (its column's
// metres the pixels'), calibrated to Stage 82's cone by luminance: its brightest line of sight as bright as the cone's
// (across its base) at the ladder's reference (a Bunsen's inner cone `inner_light` of that), its soot's `soot_light` times the
// sootiest the cone was (a Bunsen's at `soot_at`, a spirit's at its reference); its hot gas's long-wave the cone's
struct Look {
	double drawn = 1.0;
	std::array<double, CHANNELS> light{};
	std::array<const char *, CHANNELS> emitter{};
	std::array<double, CHANNELS> luminance{}; // (Stage 314) each emitter's luminance (none for the hot gas)
};
const Look &look(const std::string &kind);
// (Stage 498, GAME_SPEC §12.5 "A flame's light") what a flame's blue is made of at a parameter: each channel's second
// emitter (none: the first alone), how far toward it, and its light there, `Look::light` held to the same luminance: its
// inner cone's C2* to CH* by its mixture (Kojima et al.), its mantle's from a diffusion flame's blue to the carbon
// monoxide's over a premixed cone, as the cone burns
struct Blend {
	std::array<const char *, CHANNELS> to{};
	std::array<double, CHANNELS> toward{};
	std::array<double, CHANNELS> light{};
	// each channel's light a unit of its column as CIE X, Y and Z (none for the hot gas): what a flickering pixel's colour is
	// weighed by (GAME_SPEC §12.5 "A flame moves")
	std::array<std::array<float, CHANNELS>, 3> xyz{};
};
// a light added to a channel (the metals glowing in the mantle: lab/flame.hpp's glow), in its weights
void add_light(Blend &b, Channel c, const std::array<double, 401> &glow);
Blend blend(const std::string &kind, Point p); // (Stage 523: a Bunsen's by its air)
// C2*'s bands' light over CH*'s at an equivalence ratio (data/flame.json "c2_ch"), held past its ends
double c2_ch(double phi);
// the cone a flame was before (Stage 82): its volume (m^3) at a parameter, and its light's share that was soot's
double cone_volume_m3(const std::string &kind, double param);
double cone_soot_share(const std::string &kind, double param);

// ---- the solver at data/flame.json's own data (lab/flame_solve.hpp: the same, its data given)

// the solver's data, data/flame.json's as embedded in the lab
const Data &data();
Stream bunsen(Point p);
Stream spirit(double share);
Rung solve(const Stream &s, double param, double floor_m = 0.0);
double quench_share(double from_wall_m);
double flame_speed(double phi);

} // namespace lab::flame_field
