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

// (Stage 265, the user 2026-12-08: "one continuous rivulet") What is on a way, along it: WAY_CELLS equal lengths of
// it, the liquid on each (m^3), and how far its front has come (`front`, a share of the way: 0 dry, 1 at its end). A
// rivulet while liquid comes over is one, from its brim to its front, however its rate goes: a change of rate is a
// change of its section that runs down it (a kinematic wave: its section's area A carries the law's Q(A), each length
// passing on to the next what that carries), not a length of its own; a stop of it, a tail that thins from its brim
// down as the rest runs on. Its front runs into the dry way at the speed of what is behind it.
inline constexpr int WAY_CELLS = 32;
struct Way {
	std::vector<double> m3; // WAY_CELLS of them, or none (dry)
	double front = 0.0;
	double coming = 0.0; // what came over and stands over its brim still, m^3 (HOLD_S)
	double held() const;
	bool dry() const { return m3.empty(); }
};
// The law's flux for a section of area `area` (m^2) on that way (m^3/s), at the way's mean slope, as `speed` has it
// (a parabola's section, Q = 3 rho g sin(alpha) beta A^2 / 35 mu, while its half-width is under its wall's half round;
// wider, a sheet, its flux by its depth's cube, from where the two meet), no faster than `fastest` (m/s: run_speed's
// fall) nor slower than `slowest` (m/s: so a tail drains in its time, as a bead runs)
struct Law {
	Liquid liquid;
	double sin_alpha = 1.0, most = 0.0, fastest = 0.0, slowest = 0.0, length = 0.0; // m, its way's
};
Law law_of(const Liquid &liquid, const std::vector<Place> &way, double slowest);
double flux(const Law &law, double area);
// the section (m^2) that carries `q` (m^3/s)
double area_for(const Law &law, double q);
// Liquid came over onto it in a step (m^3): it stands over its brim with what stands there still, and each run lets
// 1 - exp(-seconds / HOLD_S) of that onto its first length, evenly through the run where no inflow is given to `run` (with one, by the exact integral of the law below; the brim's own hold of it: the
// lab's steps let liquid over a step at a time, unevenly as a hand's pour lands, and what stands over a brim evens that
// out, so that what runs down is not a pulse a step; design: three of a person's frames); a dry way's front at its very
// start
inline constexpr double HOLD_S = 0.05;
void comes_over(Way &way, double m3);
// `seconds` of its run: what reaches its end in them (m^3), each length's liquid on to the next by what its section
// carries, in as many parts as keep each part's move within a length, what came over brought onto its first length
// part by part; once what is on it is under `gone` m^3 and none comes, all of it (it is dry)
// `inflow` (m^3/s) is what is coming over, as it stood in the last steps (the lab's `coat_over_rate`, the last step's inflow over its length; its `coat_rate`, an average over a quarter second, where that is not known: a save from before Stage 1707): over the run, what stands
// over the brim, `coming`, lets by the hold's own law, d(coming)/dt = inflow - coming / HOLD_S, its release the exact
// integral of that (inflow * seconds + (coming - inflow * HOLD_S) * (1 - exp(-seconds / HOLD_S)): the same for one step as
// for several of the same time, Stage 1707), at least 0 and at most what stands there; under 0 (not known), the plain share of
// what stands, evenly through the run
double run(Way &way, const Law &law, double seconds, double inflow = -1.0, double gone = 1.0e-12);
// a length's section as it is drawn (m^2: its liquid over its length; the front's, over what of it is wet), and its
// half-width (m) and middle's depth (m) by the law
double area_at(const Way &way, const Law &law, int cell);
void drawn_at(const Law &law, double area, double &half, double &deep);

} // namespace lab::rivulet
