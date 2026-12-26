#pragma once
// A buoyant plume in the room's still air (GAME_SPEC §12.5, Heat shimmer; Stage 319): what a source of heat gives the air
// over it, as its heat is carried up and spread, never lost. Pure: a closed form of the source's heat and the height.
//
// Its gas is the room's air heated: an ideal gas at the room's pressure, so its density deficit delta = 1 - rho / rho_room
// is what carries its heat, rho c_p (T - T_room) = rho_room c_p T_room delta, exactly. Its heat flux through a height,
//   H = rho_room c_p T_room  integral of delta w dA,
// is the source's convective heat at every height: the air it draws in brings none, so as the plume widens its
// contrast falls (GAME_SPEC §12.5 "The heat it carries"). Its profiles are Gaussian, its centreline's speed and its
// width Heskestad's (data/plume.json), and its centreline's deficit solved from H at each height:
//   delta0 / (1 - delta0) = (T0 - T_room) / T_room = H / A,  A = rho_room c_p T_room u0 pi c^2 zeta^2 / (1 + lambda^2)
// (zeta the height over its virtual origin, c its width's growth, lambda its temperature's width over its speed's), so
// its centre is never as hot as nothing (delta0 < 1), and its heat is H at every height. Its width grows as the gas
// is hotter (Heskestad's sqrt(T0 / T_room)): b = c zeta sqrt(1 + H / A).
//
// One plume for every source of heat (a flame's gas, a hot or cold vessel's; a cold one sinks: heat negative).

#include <string>
#include <utility>
#include <vector>

namespace lab::plume {

// data/plume.json: the plume's laws and the room's air
struct Constants {
	double speed = 3.4; // Heskestad's centreline speed: u0 = speed (g / (c_p rho T))^(1/3) H^(1/3) zeta^(-1/3)
	double excess = 9.1; // Heskestad's centreline excess (what speed, width and ratio give: the check)
	double width = 0.14; // the temperature's 1/e radius over zeta, times sqrt(T0 / T_room)
	double ratio = 1.1; // the speed's width over the temperature's
	double origin = 1.4, origin_bore = 1.02; // its virtual origin over the source: D (origin Q*^(2/5) - origin_bore)
	double most_k = 900.0; // its law's hottest centreline excess (K): no hotter than its flame's (Heskestad's, CFAST's cap)
	double intensity = 0.38; // its temperature's fluctuation on its centreline, a share of its excess
	double eddy = 0.16; // its eddies' integral scale, a share of its width (its temperature's 1/e radius)
	double least_rad = 1.0e-5; // where it is drawn: while it bends light by more than this (no zoom shows less)
	double cp = 1005.0, r_air = 287.05, g = 9.81; // the room's air: its heat capacity (J/(kg K)), its gas constant
};
const Constants &constants();

// A source's plume in a room: its convective heat (W; a cold source's negative), the room's air
struct Plume {
	double heat_w = 0.0;
	double room_k = 293.15, room_pa = 101325.0;
};

// at a height over its virtual origin (m)
struct Slice {
	double excess = 0.0; // its centreline's (T0 - T_room) / T_room (a cold one's negative)
	double delta = 0.0; // its centreline's density deficit, 1 - rho / rho_room (negative: denser)
	double radius_m = 0.0; // its deficit's Gaussian 1/e radius
	double speed_m_s = 0.0; // its centreline's speed (up: a cold one's down)
};
Slice at(const Plume &p, double zeta_m);
// its heat flux through that height, W, from its profiles: rho_room c_p T_room integral of delta w dA
double flux_w(const Plume &p, const Slice &s);
// how long its gas takes from one height over its origin to another, s
double travel_s(const Plume &p, double from_m, double to_m);
// the height over its virtual origin where it is `radius_m` wide (its deficit's 1/e radius): an area source's origin
double zeta_for_radius(const Plume &p, double radius_m);
// the height over its virtual origin where its bend falls to least_rad, a line of sight through its steepest
// ((n_room - 1) delta0 sqrt(2 pi / e), its turbulence's `most` share more): how far up it is drawn
double reach_m(const Plume &p, double refractivity, double most);
// the height over its virtual origin (m) where its centreline's excess falls to `excess` ((T0 - T_room) / T_room; a
// cold source's negative)
double zeta_for_excess(const Plume &p, double excess);
// Heskestad's virtual origin over a source of `total_w` (all it releases) `bore_m` across, m (CFAST's dimensionless form)
double origin_m(const Plume &p, double total_w, double bore_m);
// what a line of sight across it sees of its turbulence: its column's rms, a share of its mean's (its eddies averaged
// along it)
double fluctuation();
// its eddies across a line of sight: a wave as steep as their column's gradient, in cycles a width (its 1/e radius)
double eddy_cycles();
// Heskestad's centreline excess (K) at zeta: what `at` is held to (the check of its widths and speed)
double heskestad_k(const Plume &p, double zeta_m);

// its heat at each height: "" when the flux through each is its heat within `share` of it, else what is not
std::string check_heat(const Plume &p, const std::vector<double> &zetas_m, double share = 1e-9);
// (Stage 1508) the same over slices given at their heights: the first reads them from `at`, so it can fire only where
// `at` is wrong, and a self-test hands it one that is
std::string check_heat(const Plume &p, const std::vector<std::pair<double, Slice>> &slices, double share = 1e-9);

} // namespace lab::plume
