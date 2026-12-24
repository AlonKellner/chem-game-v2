#pragma once
// Glass that cracks from sudden heat or cold (GAME_SPEC §6 "Glass that cracks", Stage 714,
// docs/TDD_714_GLASS_CRACKS.md), pure: what a wall's material takes (data/walls.json "shock"), and the thermal
// stress its glass holds, read three ways from what the lab already knows of it, each a surface's departure from what
// the glass about it would have it at, in kelvin (the stress is the material's stiffness E alpha / (1 - nu) times it):
//   across its thickness, steady: its faces' heat (W/m^2 into the glass at each) through a slab with a uniform source
//     between them (its own warming, what it passes along), the slab's parabola; a wall held round by its curvature
//     stressed by each face against the mean, a floor (a plate free to bow) by the parabola's curve alone;
//   at a contact's onset: a solid touching a face at once takes its surface to the contact temperature of the two
//     (effusivities, e = sqrt(k rho c)); a liquid cools or warms it as a quench does, by Manson's law (Stage 1140: a
//     plate's surface stress, its share of E alpha dT / (1 - nu), by its Biot number h (t/2) / k, h a quench's), so thin
//     glass takes a larger step; relaxing over the slab's own time t^2 / (pi^2 a);
//   along the wall: the hoop stress of a shell held to its neighbours, the profile (Stage 591) against its own
//     smoothing over the shell's length (the beam on an elastic foundation's kernel), from a shell's length above the
//     foot (where the wall meets a floor whose one temperature is its middle's, not its corner's).
#include <functional>
#include <string>
#include <string_view>
#include <vector>

namespace chem {
class SpeciesTable;
} // namespace chem

namespace lab::shock {

// a maker's rated step: a wall's thickness (m) and the step (K) it cracks at, quenched into water (Stage 1140)
struct Rated {
	double thickness = 0.0, dt = 0.0;
};
// a wall's material: Young's modulus (Pa), Poisson's ratio, mean linear expansion (1/K); the steps its makers rate it
// to in a quench into water, each at its thickness (none: none rated), or the material whose strength it takes; and,
// for a material no species is made of, its own conductivity (W/m K), density (kg/m^3) and heat capacity (J/kg K) (0:
// its species')
struct Material {
	std::string id;
	double young = 0.0, poisson = 0.0, expansion = 0.0;
	std::vector<Rated> rated;
	std::string strength_as;
	double conductivity = 0.0, density = 0.0, cp = 0.0;
};
// the materials of data/walls.json's "shock", and its own; nullptr where none is named so
const Material *material(std::string_view id);
const std::vector<Material> &materials();
// the water's temperature a maker's quench is rated at (K); and a quench's heat transfer coefficient into it (W/(m^2 K),
// Stage 1140: the one that gives the makers' steps at their thicknesses one strength)
double rated_kelvin();
double quench_h();
// a crack: its slit's width and length (m), its discharge coefficient, the time it is drawn growing over (s); and the
// share of its strength a wall is warned at
struct Crack {
	double width = 1e-4, length = 0.02, discharge = 0.61, grows_s = 0.3;
};
const Crack &crack();
double warn_share();

// a material's conductivity (W/m K), density (kg/m^3) and heat capacity (J/kg K): its own, else its species' (its
// conductivity, data/instruments.json's walls_g_cm3, its molar heat capacity over its molar mass); its effusivity,
// sqrt(k rho c); water's at a temperature (the solvent's table); and its strength (Pa): its rated steps', else the
// material's it takes it from (0: none known)
struct Props {
	double conductivity = 0.0, density = 0.0, cp = 0.0;
	double rho_c() const { return density * cp; }
};
Props props(const Material &m, const chem::SpeciesTable &table);
double effusivity(const Props &p);
double water_effusivity(const chem::SpeciesTable &table, double kelvin);
double strength(const Material &m, const chem::SpeciesTable &table);

// a material's stiffness to a temperature's departure, E alpha / (1 - nu), Pa/K
double stiffness(const Material &m);
// what a body of effusivity `other` takes a surface of effusivity `own` to at once: the share of their difference
// (0 for nothing condensed, 1/2 for two alike)
double contact_share(double own, double other);
// (Stage 1140) Manson's quench law: a plate quenched at a Biot number h (t/2) / k, its surface stress's share of the
// stiffness times its step, 1 / (1.5 + 3.25 / Bi - 0.5 exp(-16 / Bi)) (0 at none, 1 for an infinite one); and a wall's
// of a thickness (m) and conductivity under a quench's h
double manson(double biot);
double quench_share(double thickness, double conductivity);
// the strength the makers' rated steps give (Pa): the mean, over them, of the stiffness times the step times its
// thickness's quench share (its conductivity, W/m K)
double rated_strength(const Material &m, double conductivity);

// a slab's faces under its own heat (W/m^2 into the glass through each: positive, heat coming in), its thickness (m)
// and conductivity: each face's temperature over the slab's mean (K), with a uniform source between them
struct Faces {
	double outside = 0.0, inside = 0.0;
};
Faces slab(double into_outside, double into_inside, double thickness, double conductivity);
// the tension it holds, as a surface's departure below what holds it (K, never negative): a wall's ring held round,
// each face against the mean; a floor free to bow, only its curve (both faces alike: the parabola's departure from
// its best line, (q_out_in - q_in_out) t / 12 k)
double through(const Faces &faces, double into_outside, double into_inside, double thickness, double conductivity, bool plate);

// the onset's departure carried on a step: what it was, faded over the step; what a face's contacts would take its
// surface to at once now and on the last step (K: positive, the surface colder than the glass); grows only by what
// the contacts newly take
double onset(double carried, double now, double before, double fade);
// the slab's own time (s): t^2 / (pi^2 a), a = k / (rho c)
double relax_s(double thickness, double conductivity, double rho_c);

// a shell's wavenumber, beta^4 = 3 (1 - nu^2) / (R t)^2 (1/m), and its length pi / beta
double shell_beta(double radius, double thickness, double poisson);
// the hoop departure along a wall (K: positive, the glass colder than its neighbours hold it), at `points` heights
// from `from` to its length (m), the profile read by `at` (its ends carried on by their slope); its largest, and where
double hoop(const std::function<double(double)> &at, double length, double from, double beta, int points, double *where = nullptr);

// what a slit lets out, m^3/s: from `bottom` (m over the vessel's base) up `length`, its width; the liquid's level over
// the base; a slit lying across the floor (bottom 0, horizontal) under the whole head
double slit_m3_s(const Crack &c, double bottom, double level, bool across_floor);

// (GAME_SPEC §18 CR1) a vessel's glass cracked only where its stress reached its strength, and none stands past it but
// where its glass cannot break (W3 off): each row a vessel, its stress over its strength now and when it cracked (-1:
// it has not). "" where it holds; else what fails
struct Row {
	std::string id;
	double ratio = 0.0, cracked_at = -1.0;
	bool unbreakable = false;
};
std::string check_CR1(const std::vector<Row> &rows);

} // namespace lab::shock
