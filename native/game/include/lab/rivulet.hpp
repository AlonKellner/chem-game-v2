#pragma once

#include "lab/glassware.hpp"

#include <vector>

// A rivulet: what runs over a vessel's brim, down its outside (GAME_SPEC §11 Over the brim, Stage 264). A thin
// stream on a wall at alpha from the level, meeting the dry glass at beta, is a section of a parabola (Duffy and
// Moffatt's, the small-flux limit at any slope; Wilson and Duffy's eqs. 55-60):
//
//     h(y) = beta (a^2 - y^2) / 2a,    Q = 4 rho g sin(alpha) beta^3 a^4 / (105 mu),
//
// a its half-width, Q what it carries. So its width at each place is its flow's, its liquid's and the wall's slope's;
// its section (2/3) beta a^2, its mean speed Q over that. Pure: SI inside, the profile in cm as the glass's.
namespace lab::rivulet {

struct Liquid {
	double density = 0.0, viscosity = 0.0; // kg/m^3, Pa s
	double beta = 0.0; // its angle with the dry glass, radians, at least LEAST_BETA
};
// A liquid that wets glass wholly has no angle a rivulet keeps: it is taken at 5 degrees (a design number), and one
// wider than its wall is round is that wall's sheet (no wider).
inline constexpr double LEAST_BETA = 0.0872664626; // 5 degrees
Liquid of(double density, double viscosity, double dry_cos);

// Its half-width, m, carrying `q` m^3/s on a wall at `sin_alpha` (no less than 0.05: a wall nearly level holds it
// as a pool would; not modelled), no wider than `most` m (half its wall's round).
double half_width(const Liquid &liquid, double q, double sin_alpha, double most);
// Its section's area, m^2, and its mean speed, m/s
double section(const Liquid &liquid, double half_width);
double speed(const Liquid &liquid, double q, double sin_alpha, double most);
// Wilson and Duffy's flux for a wall under pi/2 at any width (eqs. 55-57): beta^3 rho g sin(alpha) F(ma) / (9 mu m^4),
// m = sqrt(rho g cos(alpha) / gamma), F = 15 ma coth^3 - 15 coth^2 - 9 ma coth + 4. For the gate test of the limit.
double flux_full(const Liquid &liquid, double tension, double half_width, double alpha);

// Its way down a vessel's outside, cm, from the brim's outer edge to where it ends: the foot (the lowest the outside
// comes to as it is walked down from the brim: a flat base's edge, a round bottom's middle) or the height `stop` over
// the base where it meets a liquid (a bath's), whichever comes first. Points, each with the wall's sine of slope
// there.
struct Place {
	double r = 0.0, y = 0.0, sin_alpha = 1.0;
};
std::vector<Place> down(const glass::Vessel &g, double stop = -1.0);
// The way's length (m), its height from the brim to its end (m), its mean sine of slope and its wall's mean half round
// (m), each by its length.
struct Along {
	double length = 0.0, height = 0.0, sin_alpha = 1.0, most = 0.0;
};
Along along(const std::vector<Place> &way);
// Its speed down that way carrying `q`, m/s, the same all the way, as its width is (the user, 2026-12-07: a rivulet
// runs at one speed and one width; a fall thins and speeds): the law's at the way's mean slope, but no faster on
// average than a fall from the brim down the way's height would bring it, coming over at COMES_OVER (m/s: a fall of a
// millimetre's speed, about what a bulge's few millimetres over its edge give; a design number)
inline constexpr double COMES_OVER = 0.14;
double run_speed(const Liquid &liquid, const std::vector<Place> &way, double q);
// How long it takes to run down that way carrying `q`, s: its length at that speed
double seconds(const Liquid &liquid, const std::vector<Place> &way, double q);

} // namespace lab::rivulet
