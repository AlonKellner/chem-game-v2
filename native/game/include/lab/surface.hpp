#pragma once

namespace chem {
class SpeciesTable;
struct CellState;
} // namespace chem

// A liquid's surface as a shape (GAME_SPEC §11, Stage 165): where it meets glass it is not level. One law gives the
// meniscus at a wall, a puddle's thickness on a floor and the bulge over a brim: Laplace's, a surface's curvature
// holding its own liquid's weight, whose first integral for a long edge is exact,
//
//     z^2 / 2 l^2 = 1 - cos(psi),    l = sqrt(gamma / rho g) the capillary length,
//
// z the surface's height over its level far from the edge and psi its inclination where it stands at that height.
// At glass that slopes `slope` from the level (through the liquid: 0 a floor, pi / 2 an upright wall) and that the
// liquid meets at the angle theta, psi = slope - theta: the liquid climbs where the glass is steeper than its angle
// and stands lower where it is not. An upright wall: l sqrt(2 (1 - sin theta)). A floor: -2 l sin(theta / 2), a
// puddle's thickness. Pure: no state, no engine. Lengths in cm, angles in radians.
namespace lab::surface {

// What a surface needs of its liquid. A liquid with no length has no tension: its surface is level (as every
// surface was before Stage 165).
struct Liquid {
	double length = 0.0; // the capillary length, cm
	double wall_cos = 1.0; // the cosine of its angle of contact with glass it has wetted (a wall it stands at)
	double dry_cos = 1.0; // and with dry glass, advancing (a floor it spreads over)
	// (Stage 172) its vessel's pouring lip is wet, a stream running over it: what stands over the lip stands level to
	// it (the stream is its edge there), where over a dry lip it comes down to the lip as a puddle's edge does
	bool runs = false;
};

// A cell's liquid's, at its temperature (K): its capillary length from its surface tension and density, its angle
// with wetted glass the mean the core takes (chem/thermo.hpp, cell_liquid_wetting), its angle with dry glass the
// same mean of each of its liquids' own (data/surface.json; a liquid with none: its angle with wetted glass). A
// cell with no liquid: no length.
Liquid of(const chem::SpeciesTable &table, const chem::CellState &cell, double kelvin);

// An edge's height over its level (under it: less than nothing), by the first integral.
double edge_height(double length, double slope, double contact_cos);

// A puddle's thickness on a level floor: what its edge stands under its top.
double puddle(const Liquid &liquid);

// An edge as it is drawn and as its volume is counted: an arc of a circle from the glass, where it stands `height`
// over the level, to `width` from it, where it meets the level and lies along it. Its height is the first
// integral's; its inclination at the glass is the true one up to upright (mercury's edge on a floor overhangs: it
// is drawn upright at its foot).
struct Arc {
	double height = 0.0, width = 0.0;
	double radius() const;
	double over(double from_edge) const; // its height over the level, `from_edge` from the glass
	double area() const; // of its section: the integral of over() across its width (signed as its height)
	double moment() const; // and of from_edge * over()
};

// The arc at glass sloping `slope`, with `room` from the edge to the surface's middle: an edge wider than its
// room is the cap of a narrow vessel (its radius the room's over the sine of its inclination, as a tube's
// meniscus is), and lower by as much.
Arc arc(double length, double slope, double contact_cos, double room);

// An arc between two, `share` of the way from the first: its height and its width each between theirs.
Arc between(const Arc &a, const Arc &b, double share);

// What an edge adds to the liquid under a level surface (less than nothing where it stands under it): the
// surface an ellipse of half axes `across` (along the level's line as it is seen) and `deep`, its edge's arc
// `lo` at the end of that line toward -across and `hi` at the other, between them around it by the share
// (1 + cos phi) / 2. A place's distance from the edge is counted along `across` in every direction: at the share
// q of the way out from the middle, (1 - q) across. cm^3.
double band(const Arc &lo, const Arc &hi, double across, double deep);

// The surface's height over its level at a place: `along` and `into` from the middle, as shares of across and
// deep (within the ellipse).
double over(const Arc &lo, const Arc &hi, double across, double along, double into);

// A pool on a level floor: a round pancake as thick as a puddle, its edge an arc down to the floor; under the
// width of that edge it is a cap, thinner. `any` is false for a liquid that spreads (no angle on dry glass).
struct Pool {
	bool any = false;
	double radius = 0.0, thickness = 0.0;
	Arc edge;
};
double pool_volume(const Liquid &liquid, double radius);
Pool pool(const Liquid &liquid, double cm3);

// (Stage 264, GAME_SPEC §11 Over the brim) The most an upright vessel's liquid stands over its brim, `radius` the brim's
// outer edge's: the edge is pinned where the glass turns down through a right angle and holds while the surface leaves
// it at no more than theta + 90 degrees (Gibbs' inequality at an edge), theta its angle with the wetted glass. What
// that holds is a puddle's shape on the mouth's disc with that angle at its edge: its middle `height` over the brim
// (l sqrt(2 (1 + sin theta)) where the mouth is wide), its `volume` the pool's of that radius (a narrow mouth's a cap).
// cm, cm^3. A liquid with no length: none.
struct Brim {
	double height = 0.0, volume = 0.0;
};
Brim brim(const Liquid &liquid, double radius);

// (Stage 350, GAME_SPEC §11 A puddle evaporates) A sessile drop's evaporation by diffusion through still air (Hu and
// Larson 2002, J. Phys. Chem. B 106, 1334, eq. 19: within 1 % of Picknett and Bexon's exact solution, exact for a
// hemisphere and a flat disc): pi R D dc (a theta^2 + b), a and b `data/surface.json`'s. mol/s from a cap of contact
// radius `radius` (m) at the angle `theta` (rad, held to [0, pi/2], the law's range), a vapour of diffusivity
// `diffusivity` (m^2/s) in the air, `excess` its concentration over the liquid less the air's (mol/m^3; under none:
// the air's vapour condenses onto it, a negative rate).
double sessile_rate(double radius, double theta, double diffusivity, double excess);
// The angle of the cap of a contact radius and a height (any length): 2 atan(h / R), a drop's own while it is a cap,
// near none for a pancake (the flat disc's).
double cap_angle(double radius, double height);

} // namespace lab::surface
