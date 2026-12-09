#pragma once
// Heat shimmer (GAME_SPEC §12.5, Heat shimmer; Stage 319; the roadmap's T-LIQ-10, R-LIQ-11). What is seen past a source
// of heat's air is bent by it: air's index goes as its density (Gladstone and Dale's), so a line of sight through gas
// lighter than the room's is bent by its column's gradient, and the wall it meets moves by that bend times its depth
// behind. Over a flame its gas is its field's hot channel (solved ahead of time: Stage 313) to where its light ends,
// then a plume carrying the heat the flame gives the room's air (lab/plume.hpp: never lost, so its contrast falls as it
// spreads), turbulent: its column fluctuates by what a line of sight across its eddies sees, carried up with its gas.
// Drawn at the frame's time as a closed form of it, at its true size, never state: the pass's shader draws it
// (optics_pixel.glsl, shimmer_bend) from what this gives each flame. Pure.

#include "chem/species.hpp"
#include "lab/flame_field.hpp"

#include <array>

namespace lab::shimmer {

// dry air's refractivity, n - 1, at a temperature (K) and one atmosphere, at 589.3 nm: Edlén's standard air's
// (data/shimmer.json "air"), its density's share of it by the ideal gas's law (Gladstone and Dale's: n - 1 as the density)
double refractivity(double kelvin);

// data/shimmer.json
struct Constants {
	double refractivity = 0.0, kelvin = 288.15; // Edlén's standard air's, at its temperature
	double lit_share = 0.05; // where a flame's light ends: the highest a row's light is this share of its brightest row's
	double methane_hf_j_mol = -74.87e3; // a Bunsen's gas's enthalpy of formation
	double radiant_premixed = 0.045, radiant_diffusion = 0.12; // its light's share of its heat, its primary air wide open and shut
};
const Constants &constants();

// A burner's heat, W (GAME_SPEC §12.5 "The heat it carries"), and what its plume rises from
struct Heat {
	double released_w = 0.0; // all its burning releases (where its plume's virtual origin is)
	double plume_w = 0.0; // what its gas carries to the room's air over it: what it released less its light and the vessel's
	double bore_m = 0.0; // its source's width
	double vessel_radius_m = 0.0; // a vessel standing over it: its plume rises from its floor as wide as it (0: none)
};
// a Bunsen's at its valve: its methane burnt to steam (`table`'s carbon dioxide and steam), less its light and what
// went into the vessel over it (`vessel_w`)
Heat bunsen_heat(double valve, const chem::SpeciesTable &table, double vessel_w);

// What the shader draws a flame's shimmer by, each a length in its drawn box's half widths (so free of the view's
// scale)
struct Shape {
	double refractivity = 0.0; // the room's air's n - 1
	double half_width_m = 0.0; // its drawn box's half width (m)
	double start = 1.0; // where its plume begins, a share of its box's height (under a vessel: its top)
	double tip = 1.0; // where its light ends, its gas turbulent from there: a share of its box's height
	double zeta = 0.0; // its plume's virtual origin under where it begins
	double excess = 0.0; // its plume's centreline's (T0 - T_room) / T_room where it begins (none: no plume)
	double radius = 0.0; // and its deficit's 1/e radius
	double rise = 0.0; // and its centreline's speed, a second
	double fluctuation = 0.0; // its turbulence: its column's rms, a share of its mean's (lab::plume::fluctuation)
	double eddies = 0.0; // its eddies across: cycles a radius (lab::plume::eddy_cycles)
	double reach = 0.0; // how far over where it begins it is drawn: while it bends light by more than lab::plume's least
	// as the scene holds them on its first body (OpticsBody::shimmer): its refractivity a metre of its half width, its
	// half width (m), its origin, rise; its fluctuation, excess, radius, reach; where it begins, its eddies, its tip
	std::array<double, 11> slots() const;
};
// a flame's, at its field, drawn as `look` draws it (its size, each channel's light) in a room at `room_kelvin`,
// carrying `heat`
Shape of(const flame_field::Field &f, const flame_field::Look &look, double room_kelvin, const Heat &heat);

} // namespace lab::shimmer
