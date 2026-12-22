#pragma once
// A drop's plume (GAME_SPEC §13.4, What it brings, where it lands; Stage 716, the inbox's q257 B). What a stream or a
// drop brings into a liquid is not drawn as a shape: it is solved, ahead of time, as the flames are (Stage 313): a
// three-dimensional incompressible flow of the liquid it lands in, the drop's liquid a passive share carried by it and
// weighing by its density's excess (Boussinesq), started as the drop just under the surface moving down at the speed
// its landing gives the ring it makes. Such a drop rolls into a vortex ring, sinks, entrains and spreads; unevenly where
// its seed makes it a little uneven, as a real drop's ring breaks into its fingers.
//
// What is kept of a solve is what a view through the vessel sees: at each age, each share band's column along the line
// of sight, on a grid across the box's whole width and down its height. A band's column is the length of the line of
// sight through liquid of that share of the drop's (hat-weighted between the knots, in the log of the share; under the
// last knot its share of it): a pixel's light is then taken by each band's mix (the kernel's own, Lab::mixed) over its
// column, and the colour fades by itself where the drop is diluted past what its chemistry keeps. Pure: nothing here is
// state.
#include <array>
#include <cstdint>
#include <vector>

namespace lab::drop_plume {

inline constexpr int BANDS = 4;
// the shares the bands are taken at (falling by four): the mixes the screen colours them by
inline constexpr std::array<double, BANDS> KNOTS{ 1.0, 0.25, 0.0625, 0.015625 };
inline constexpr int GRID_X = 48; // across the box's whole width
inline constexpr int GRID_Z = 96; // down its height, from the surface
inline constexpr int FRAME = GRID_X * GRID_Z * BANDS; // [z][x][band]

// what is solved: a drop of radius `radius_m` landing in a liquid `depth_m` deep (its floor a wall)
struct Drop {
	double radius_m = 2.3e-3;
	double reduced_gravity = 0.044; // g (rho_drop - rho) / rho, m/s^2 (under nought: it rises)
	double ring_m_s = 0.0;          // the speed the ring it makes starts down at (m/s)
	double viscosity = 1.0e-6;      // the liquid's, m^2/s
	double diffusivity = 1.0e-9;    // the drop's liquid's in it, m^2/s
	double depth_m = 0.03;
	uint32_t seed = 0;              // nought: a perfectly round drop (its plume symmetric about its axis)
};
struct Options {
	int cells_per_radius = 5;
	double box_radii = 6.0;   // the box's half width, in drop radii
	double most_radii = 30.0; // its most depth, in drop radii (a deeper liquid: the plume never reaches its floor)
	double frame_s = 0.1;     // how often it is kept
	double end_s = 12.0;      // how long
	int threads = 0;          // nought: the machine's
};
struct Frames {
	double half_width_m = 0.0, height_m = 0.0, frame_s = 0.0;
	std::vector<std::array<float, FRAME>> frames; // by age, from its landing
	std::vector<double> held;                     // (checks) the drop's liquid in the box at each kept age, m^3
	float at(size_t age, int x, int z, int band) const { return frames[age][static_cast<size_t>((z * GRID_X + x) * BANDS + band)]; }
};
// each band's weight at a share of the drop's liquid: hats in the log of the share between the knots (summing to one
// from the first knot to the last); over the first, the first's; under the last, its share of the last
std::array<double, BANDS> weights(double share);
Frames solve(const Drop &d, const Options &o = {});

} // namespace lab::drop_plume
