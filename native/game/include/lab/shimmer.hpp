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
#include <string_view>

namespace lab::cloud {
struct Source;
}

namespace lab::shimmer {

// dry air's refractivity, n - 1, at a temperature (K) and one atmosphere, at 589.3 nm: Edlén's standard air's
// (data/shimmer.json "air"), its density's share of it by the ideal gas's law (Gladstone and Dale's: n - 1 as the density)
double refractivity(double kelvin);

// data/shimmer.json
struct Constants {
	double refractivity = 0.0, kelvin = 288.15; // Edlén's standard air's, at its temperature
	double lit_share = 0.05; // where a flame's light ends: the highest a row's light is this share of its brightest row's
	double radiant_premixed = 0.045, radiant_diffusion = 0.12; // its light's share of its heat, its primary air wide open and shut
	// (Stage 380) a vertical wall's laminar boundary layer in air, Squire and Eckert's integral solution (its excess
	// (1 - y / delta)^2 across it): delta / x = thickness Pr^(-1/2) (pr_offset + Pr)^(1/4) Gr_x^(-1/4)
	double layer_thickness = 3.93, layer_pr_offset = 0.952;
	// (Stage 706) its air's speed across it, Eckert's: u = u_x (y / delta)(1 - y / delta)^2, u_x = speed nu (pr_offset +
	// Pr)^(-1/2) (Gr_x)^(1/2) / x
	double layer_speed = 5.17;
	// (Stage 706) a still room's draughts (m/s): a mouth's gas whose weight would move it slower neither rises nor falls
	double draught_m_s = 0.05;
	// (Stage 706) the aid's opacity: 1 - exp(-aid_per_m x) for x metres of a pure gas along the line of sight
	double aid_per_m = 18.0;
	// (Stage 721) a heavy gas spreading over the bench from a steady source: its radius britter (g' Q)^(1/4) t^(3/4)
	double britter = 0.84;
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
Heat bunsen_heat(flame_field::Point open, const chem::SpeciesTable &table, double vessel_w);
double bunsen_light(double air); // (Stage 514) the share of it radiated, by its primary air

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
	// (Stage 380) its sides' boundary layer (a vessel's): its deficit at its wall, 1 - rho / rho_room (a cold wall's
	// negative), and how thick it grows: delta = growth x^(1/4), both in half widths, x from where it begins (a warm
	// wall's bottom, a cold one's top)
	double side_delta = 0.0, side_growth = 0.0;
	// and its outside's radius at its foot and at its top, shares of its half width (a frustum's: a beaker's 1 and 1, a
	// conical flask's 1 and its neck's)
	double foot = 0.0, top = 0.0;
	// (Stage 706) the aid: its colour, and its opacity a unit of its column of index (|n - n_room| metres) of its gas
	// (none: no aid); not among its slots (OpticsBody::shimmer_tint)
	std::array<double, 4> tint{};
	double tint_reach = 0.0; // and how far its plume is drawn with the aid on: as far as its tint is seen (half widths)
	Shape aided() const; // as the aid draws it: its reach that far
	// as the scene holds them (OpticsBody::shimmer): its refractivity a metre of its half width, its half width (m), its
	// origin, rise; its fluctuation, excess, radius, reach; where it begins, its eddies, its tip; its sides' layer, its
	// foot and top (a flame's none: 0, 0)
	std::array<double, 15> slots() const;
};
// a flame's, at its field, drawn as `look` draws it (its size, each channel's light) in a room at `room_kelvin`,
// carrying `heat`
Shape of(const flame_field::Field &f, const flame_field::Look &look, double room_kelvin, const Heat &heat);

// (Stage 380) A vessel's outside in the room's still air: its height and half width (m), its wall's mean temperature
// outside (K), what its outside gives the room's air by convection (W: its sides' and its floor's; a cold one's
// negative)
// (Stage 706, GAME_SPEC §12.5 A mouth's gas) a gas's molar refractivity, m^3/mol: its n - 1 times its molar volume,
// the same at any temperature and pressure (Gladstone and Dale's): its index's, measured at 0 C and one atmosphere, or
// its molecule's static polarizability's (Lorentz and Lorenz's: 2 pi N_A alpha); one with neither, the room's air's
// (data/shimmer.json "gases"). `air_molar_refractivity`: Edlen's standard air's
double molar_refractivity(std::string_view species);
double air_molar_refractivity();
// (Stage 706) a gas's aid colour (as shown, sRGB), named as an aid's, not its own (data/shimmer.json "aid"): false for one
// with none (steam, seen as its cloud; iodine, by its own colour)
bool aid_colour(std::string_view species, std::array<double, 3> &rgb);
// What an open mouth sends, as it bends light and weighs (cloud::Source's, as the screen shows it): its flux of index
// (each gas's moles a second times its molar refractivity, less as many moles' of the room's air: m^3/s), of weight
// (what its gases weigh over as many moles of the room's air, kg/s: a lighter one's negative), its heat over the room's
// (W), what leaves a second (m^3/s at the room's), its mouth's radius (m); its gas's own index and density over the
// room's air's there, n - n_room and delta = 1 - rho / rho_room
struct Mouth {
	double index_m3_s = 0.0, heavy_kg_s = 0.0, heat_w = 0.0, out_m3_s = 0.0, radius_m = 0.0;
	double index = 0.0, delta = 0.0;
	// the aid's: its tinted gases' colour (their moles sent's mean) and their share of the moles it sends
	std::array<double, 3> tint{};
	double tinted = 0.0;
	bool any() const { return index_m3_s != 0.0 || heavy_kg_s != 0.0; }
};
Mouth mouth_of(const cloud::Source &s);
struct Wall {
	double height_m = 0.0, half_width_m = 0.0;
	double foot_m = 0.0, top_m = 0.0; // its outside's radius at its foot and at its top
	double wall_k = 0.0;
	double convective_w = 0.0;
};
// the boundary layer's thickness on a vertical wall in air at `x_m` from where it begins (Squire and Eckert), m: its
// air's at the film's temperature
double layer_m(double x_m, double wall_k, double room_k);
// its shimmer: its sides' boundary layer, and a plume carrying all its convective heat, rising from its top as wide
// as its top (a warm one's) or sinking from its floor as wide as its foot (a cold one's). (Stage 706) With what its
// mouth sends: one plume of their weight, bending light by their index; a heavy one's gas over its rim and down its
// sides as their layer, carrying what it sends, then sinking from its floor; a light one's rising from its top. Within
// the room's draughts of standing still, less of it the stiller (none at none)
Shape of_wall(const Wall &w, double room_kelvin, const Mouth &mouth = Mouth{});

// (Stage 721, GAME_SPEC §12.5 A mouth's gas) Where a heavy gas's plume lands, `fall_m` under where it begins (0: where it
// begins: a vessel's foot): what it carries there (m^3/s), its density's deficit there (1 - rho / rho_room: negative),
// its radius (m), and the share of it drawn (of_wall's: less the stiller)
struct Landing {
	double q_m3_s = 0.0, delta = 0.0, radius_m = 0.0, shown = 0.0;
	double sent_m3_s = 0.0; // (Stage 813) its mouth's own gas among what lands (what it sends, at the room's)
};
Landing landing_of(const Wall &w, double room_kelvin, const Mouth &mouth, double fall_m);
// What has landed spreads over the bench as a gravity current (Britter's): its front at Fr (g' h)^(1/2), h its layer's
// depth; once slower than the room's draughts, mixed into its air at their speed over its radius. State the screen
// keeps for a source, stepped at its frame's time (`dt_s` the lab's seconds since its last)
struct Pool {
	double volume_m3 = 0.0; // its layer's
	double weight = 0.0; // g' V (m^4/s^2): kept as it spreads, lost as the room mixes it
	double radius_m = 0.0;
	double shown = 0.0; // what it landed by's share drawn
	double sent_m3 = 0.0; // (Stage 813) its mouth's own gas in it, lost as the room mixes it as its weight is
	double share() const { return volume_m3 > 0.0 ? std::min(sent_m3 / volume_m3, 1.0) : 0.0; } // and its share of its layer
	double depth_m() const;
	double delta() const; // its layer's density deficit (negative)
	bool any() const { return weight > 0.0 && volume_m3 > 0.0; }
};
void spread(Pool &pool, const Landing &landing, double dt_s);
// the radius a steady source's layer has after `t_s` by the law spread steps (its front's Froude number Britter's
// radius gives): (4 Fr / 3)^(1/2) (g' Q / pi)^(1/4) t^(3/4)
double front_froude();

} // namespace lab::shimmer
