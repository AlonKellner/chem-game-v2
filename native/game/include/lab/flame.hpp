#pragma once
// A flame's light from what is in it (GAME_SPEC §12, Stage 82): pure. Each element in a flame emits its neutral
// atom's lines (NIST's), each by Boltzmann's population of its upper level at the flame's temperature, and the
// alkaline earths and copper their monohydroxides' bands (Meyerriecks and Kosanke's); the whole a multiple of the
// room's light at each nanometre per pixel of path through the flame, as an emitter's is (data/flame.json).

#include <array>
#include <string>
#include <utility>
#include <vector>

namespace lab::flame {

inline constexpr int NM = 401; // 380 to 780 nm at 1 nm

// what an element's light is made of at a temperature: each line's (or band's) centre (nm), its width (nm: 0 a line,
// as narrow as the flame makes it), and its share of the element's light (all of them summing to 1)
struct Part {
	double nm = 0.0, fwhm = 0.0, share = 0.0;
};
std::vector<Part> parts(const std::string &element, double kelvin, double chloride_mol = 0.0); // (Stage 498) beside so much chloride in the flame
// how bright an element's atoms are at a temperature against sodium's at 1927 C (Boltzmann's sum over its lines over
// its ground level's g), times what its bands add
double brightness(const std::string &element, double kelvin, double chloride_mol = 0.0);
// the elements a flame shows
bool shows(const std::string &element);
// (Stage 498) what shows no light of its own but in a metal's molecule (chlorine), and the metals it shows in (copper, its
// CuCl's blue beside its CuOH's green)
bool binds(const std::string &element);
bool chloride_shows(const std::string &element);
// the light of what is in a flame (each element's mol) at its temperature: at each nanometre from 380, a multiple of
// the room's light there per pixel of path; each line's light put on the two nanometres about its centre in shares
// that keep its whole and its centre (a row read straight between its nanometres integrates to it exactly)
std::array<double, NM> glow(const std::vector<std::pair<std::string, double>> &elements_mol, double kelvin);
// Where the glow spikes (GAME_SPEC §12.5): the nanometres [from, to] each of its narrow lines' light lies across (its two
// bins and the slopes the pass reads between them), those that overlap merged, at most `most`, the brightest; the
// pass cuts its bands there, so each spike is read by a point of its own every frame and none is missed. (Stage 498)
// While `most` allows, a run is given as pairs a nanometre apart, so it is cut at each of its whole nanometres: the glow
// is straight between them, and a band's middle is its mean.
std::vector<std::pair<double, double>> spikes(const std::vector<std::pair<std::string, double>> &elements_mol, double kelvin, int most = 8);
// how long a drop's metal lasts in a flame (s, its 1/e time) and what a loop carries of a solution (mL)
double fade_s();
double drop_ml();

// (Stage 124) A spirit burner's flame (GAME_SPEC §7, Burning in a flame; §13, The spirit burner; data/flame.json's
// "spirit")
struct Spirit {
	double b_number = 0.0; // Spalding's mass transfer number of its fuel (ethanol's)
	double film_k_over_cp = 0.0; // its flame's film, kg/m s: what the burning rate goes with
	double wick_radius = 0.0, gap = 0.0, flame_diameter = 0.0; // m
	// its cells' volumes, m^3: the zone its flame burns in, its wick's top, its bottle; the zone's air by diffusion (area
	// over length, m); the wick's top's conductance from the zone, W/K; the air its plume entrains, mol/s; its glass, g
	double zone_volume = 0.0, wick_volume = 0.0, bottle_volume = 0.0, air_exchange = 0.0, wick_w_k = 0.0, plume_mol_s = 0.0, glass_g = 0.0;
	double autoignition = 0.0; // K: it burns while its zone stands above this
	double radiant_fraction = 0.0; // of what it burns, radiated away
	double sibulkin = 0.0; // the laminar stagnation point's constant
	double match_w = 0.0, match_s = 0.0; // a match: its power into the zone, and for how long
};
const Spirit &spirit();
// its wick's burning rate, kg/s: Spalding's, 4 pi r (k/cp) ln(1 + B)
double wick_kg_s(const Spirit &s);
// the conductance from its zone at `flame_k` to the floor of what stands over it at `floor_k`, W/K: Sibulkin's
// stagnation-point law over a disc of the flame's diameter's radius, the buoyant speed over the gap, air's properties
// at the film's temperature
double to_floor_w_k(const Spirit &s, double flame_k, double floor_k);

} // namespace lab::flame
