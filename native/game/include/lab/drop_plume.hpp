#pragma once
// A drop's plume (GAME_SPEC §13.4, What it brings, where it lands; Stage 716; the user's look, q241; the inbox's q257,
// q272, q273). What a stream or a drop brings into a liquid is not drawn as a shape: it is solved, ahead of time, as the
// flames are (Stage 313): an incompressible flow about the drop's axis of the liquid it lands in, the drop's liquid a
// share carried by it and weighing by its density's excess (Boussinesq), started just under the surface as the vortex
// ring its landing makes. Such a drop sinks as a ring, entrains, spreads, and lies at the floor as a lens. Lengths scale
// by its radius a and times by sqrt(a / g'); what does not scale (its buoyant Reynolds number, its ring's start, its
// depth) is what the built runs are taken over.
//
// What is kept of a solve is what a view through the vessel sees (Abel's projection): at each age, each share band's
// column along the line of sight, on a grid across its half width from its axis and down its height. A band's column is the length of the line of
// sight through liquid of that share of the drop's (hat-weighted between the knots, in the log of the share; under the
// last knot its share of it): a pixel's light is then taken by each band's mix (the kernel's own, Lab::mixed) over its
// column, and the colour fades by itself where the drop is diluted past what its chemistry keeps. Pure: nothing here is
// state.
#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace lab::drop_plume {

inline constexpr int BANDS = 4;
// the shares the bands are taken at (falling by four): the mixes the screen colours them by
inline constexpr std::array<double, BANDS> KNOTS{ 1.0, 0.25, 0.0625, 0.015625 };

// what is solved: a drop of radius `radius_m` landing in a liquid `depth_m` deep (its floor a wall)
struct Drop {
	double radius_m = 2.3e-3;
	double reduced_gravity = 0.044; // g (rho_drop - rho) / rho, m/s^2 (under nought: it rises)
	double ring_m_s = 0.0;          // the speed the ring it makes starts down at (m/s)
	double viscosity = 1.0e-6;      // the liquid's, m^2/s
	double diffusivity = 1.0e-9;    // the drop's liquid's in it, m^2/s
	double depth_m = 0.03;
};
struct Options {
	int cells_per_radius = 5;
	double box_radii = 6.0;   // its side wall's radius, in drop radii
	double most_radii = 30.0; // its most depth, in drop radii (a deeper liquid: the plume never reaches its floor)
	double frame_s = 0.1;     // how often it is kept
	double end_s = 12.0;      // how long
	std::vector<double> ages_s; // (or) the ages it is kept at, rising (none: every frame_s to end_s)
	int threads = 0;          // nought: the machine's
	int grid_x = 32, grid_z = 96; // what is kept: across its half width from the axis, down its height from the surface
};
struct Frames {
	double half_width_m = 0.0, height_m = 0.0, frame_s = 0.0;
	int grid_x = 0, grid_z = 0;
	std::vector<double> ages_s; // each frame's age
	std::vector<std::vector<float>> frames; // by age, from its landing: [z][x][band]
	std::vector<double> held;               // (checks) the drop's liquid in the box at each kept age, m^3
	float at(size_t age, int x, int z, int band) const { return frames[age][static_cast<size_t>((z * grid_x + x) * BANDS + band)]; }
};
// each band's weight at a share of the drop's liquid: hats in the log of the share between the knots (summing to one
// from the first knot to the last); over the first, the first's; under the last, its share of the last
std::array<double, BANDS> weights(double share);
Frames solve(const Drop &d, const Options &o = {});

// A run as built (chem_plumegen, data/drop_plume.json): a drop at one buoyant Reynolds number sqrt(g' a) a / nu, one
// ring start (over sqrt(g' a)) and one floor (in its radii), its lengths in its radius a and its times in sqrt(a / g'),
// so a drop of any size plays it scaled. Each band's column a level of 0 to 255, its square the share of the band's
// most (finer where it is faint, where a plume fades).
struct Run {
	double reynolds = 0.0, ring = 0.0, floor_radii = 0.0, half_width_radii = 0.0, height_radii = 0.0;
	int grid_x = 0, grid_z = 0;
	std::vector<double> ages;          // each frame's, in sqrt(a / g')
	std::array<float, BANDS> most{};   // each band's most column, in drop radii
	std::vector<uint8_t> levels;       // [age][z][x][band]
	size_t at(size_t age, int x, int z, int band) const { return ((age * static_cast<size_t>(grid_z) + static_cast<size_t>(z)) * static_cast<size_t>(grid_x) + static_cast<size_t>(x)) * BANDS + static_cast<size_t>(band); }
	// a band's column at a frame, in drop radii
	double column(size_t age, int x, int z, int band) const {
		const double l = levels[at(age, x, z, band)] / 255.0;
		return l * l * static_cast<double>(most[static_cast<size_t>(band)]);
	}
};
// its bytes (a zero level's runs counted: most of a frame is empty), and back (false: not a run's)
std::vector<uint8_t> pack(const Run &r);
bool unpack(const uint8_t *bytes, size_t size, Run &r);
// a solve's frames as a run (its drop's radius `radius_m`, its time unit `unit_s`)
Run run_of(const Frames &f, double radius_m, double unit_s, double reynolds, double ring, double floor_radii);

// the runs built (lab/drop_plume_built.inc), read once; and the one nearest a drop, in the logs of its buoyant Reynolds
// number, its ring's start and its floor (each over its runs' span: no one of them counts for more)
const std::vector<Run> &runs();
const Run &nearest(double reynolds, double ring, double floor_radii);

} // namespace lab::drop_plume
