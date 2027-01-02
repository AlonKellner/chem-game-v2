#pragma once
// Boiling's bubbles (GAME_SPEC §11, Stage 45): what a vessel's heated floor does, pure. A liquid heated from below
// is unstable, and natural convection keeps its bulk at one temperature; what is not uniform is a thin boundary
// layer against the hot floor, which can stand above the boiling point while the bulk is below it. Bubbles start
// there, rise, and give their heat to a bulk cooler than their own boiling point until they are gone, or reach
// the surface. A bubble lives a tenth of a second and the temperatures change over minutes, so the bubbles are
// derived each step from the heat the floor took, the bulk's temperature and the liquid's depth: a view of the
// state, like a vortex (§11), not state. Where the heat goes is the same either way: the bulk is one cell.
// The data: data/boiling.json (docs/DATA_SOURCES.md, "Boiling's bubbles (Stage 45)").
#include <array>
#include <string>
#include <vector>
#include <string_view>

namespace chem {
class SpeciesTable;
} // namespace chem

// (Stage 148, GAME_SPEC §13, A lab's tables) Water's and steam's rows are read in the species table a caller names:
// a floor's (Floor::table) or the trailing `table` of a function, the lab's own from the lab; none: the built-in one
// (lab/tables.hpp).
namespace lab::bubbles {

// saturated liquid water at a temperature (by the IAPWS releases: the core's solvent, chem::solvent_at), read between
// rows, held beyond the ends
struct Water {
	double rho = 0.0; // kg/m^3
	double cp = 0.0; // J/kg K
	double k = 0.0; // W/m K
	double alpha = 0.0; // m^2/s
	double nu = 0.0; // m^2/s
	double pr = 0.0;
	double beta = 0.0; // 1/K
};
Water water_at(double celsius, const chem::SpeciesTable *table = nullptr);

// bubbles in water as the optics has them (data/optics/media.json's scatterers: GAME_SPEC §12): their extinction
// efficiency, and their asymmetry parameter g (what they scatter goes mostly forward, so the haze they make of the
// room's light is their extinction times 1 - g)
double efficiency();
double asymmetry();

// water's surface tension against its vapour, N/m (Lienhard eq. 9.2a, IAPWS)
double surface_tension(double kelvin);

// a floor's surface: its largest cavities (m), the contact angle that sizes a departing bubble (degrees), and
// Rohsenow's C_sf with its Prandtl exponent
struct Surface {
	double cavity = 0.0, contact_deg = 0.0, csf = 0.0, s = 1.0;
};
// by name (data/boiling.json's surfaces); an unknown one is glass
const Surface &surface(std::string_view name);

// natural convection from a floor heated from below into the liquid over it (walls::unstable_plate: Lienhard eqs.
// 8.37a-b below Ra = 1e7, Raithby and Hollands; eq. 8.35 above), the length A / P (Lloyd and Moran): W/m^2 K, the
// properties at the film's mean temperature. 0 where the floor is no warmer.
double convection(double floor_m2, double perimeter_m, double floor_c, double bulk_c, const chem::SpeciesTable *table = nullptr);

// nucleate boiling's heat flux at a wall superheat (Rohsenow, Lienhard eq. 9.4), W/m^2; the liquid's properties
// at its saturation, sigma N/m, h_fg J/kg, rho_v kg/m^3
double rohsenow(double superheat, const Water &liquid, double sigma, double h_fg, double rho_v, const Surface &surface);

// (Stage 1856) film boiling's heat transfer coefficient over its superheat, W/m^2 K: a wall at wall_k too hot for water
// to wet, water at its boiling point sat_k held off it by its steam (Bromley's law, a plate's length; the film's steam
// at their mean), and the wall's radiation by its emittance. 0 where the wall is no hotter than the water boils
double film_boiling(double wall_k, double sat_k, double emittance, const chem::SpeciesTable *table = nullptr);

// a bubble's diameter as it leaves the floor (Fritz: 0.0208 theta sqrt(sigma / g drho)), m
double departure(double contact_deg, double sigma, double drho);

// a bubble's terminal rise in a pure liquid (Baz-Rodriguez et al. 2012, eq. 1: the viscous and the surface-tension
// limits combined), m/s
double rise(double d, const Water &liquid, double sigma);

// a steam bubble condensing as it rises (Chen and Mayinger 1992: Nu = 0.185 Re^0.7 Pr^0.5), W/m^2 K
double condensing(double d, double u, const Water &liquid);

// What the floor and the bulk are, for one vessel. Water's saturation as the species table has it (the
// model's own boiling point), its activity in the solution lowering it.
struct Floor {
	double heat_w = 0.0; // the heat its floor took this step, W
	double floor_m2 = 0.0, perimeter_m = 0.0; // the inside floor's area and its edge
	double depth_m = 0.0; // the liquid over the floor
	double bulk_c = 0.0; // the bulk's temperature (a layered column's: its lowest layer's, the one on the floor)
	// (Stage 1077) a layered column's layers, lowest first: each one's top over the floor, m, and its own temperature,
	// C; the bubbles rise through each at its own. None: one bulk, at bulk_c. (Stage 1192) And its own water's activity
	// (0: water_activity's): each layer boils at its own boiling point, its solution's, at the pressure at its height
	std::vector<std::array<double, 3>> layers;
	double pressure_pa = 101325.0; // over the liquid's surface
	double water_kg = -1.0; // (Stage 1192) the liquid water on the floor (its lowest layer's), kg; under nought: not said
	double water_activity = 1.0;
	std::string surface = "glass";
	// a gas a reaction gives off in the liquid, m^3/s at the bulk's temperature and pressure (Stage 44's fizz)
	double gas_m3_s = 0.0;
	// its cavities already hold nuclei (Stage 53): it boiled, and has not since cooled under its boiling point. A
	// nucleating floor boils from its boiling point, not from the onset (boiling's hysteresis: a cavity that has
	// nucleated keeps its vapour)
	bool nucleating = false;
	// (Stage 1856) too hot for its water to wet: what it passes is a steam film's, by its emittance (film_boiling)
	bool held_off = false;
	double emittance = 0.0;
	// (Stage 428, GAME_SPEC §6 Its head) its column held at one pressure (the knob V5 off): the floor at its surface's
	// pressure, no head of liquid over it
	bool level = false;
	const chem::SpeciesTable *table = nullptr; // (Stage 148) its lab's species table; none: the built-in one
};

// The heat a floor at a temperature passes into the liquid over it, W (Stage 53: a vessel's floor ring against its
// lowest liquid): convection, and past the onset where its cavities hold a nucleus Rohsenow's boiling too, as boil()
// splits it. A floor no warmer than the bulk passes none this way.
double floor_flux(const Floor &f, double floor_c);
// The same through half the floor's glass (Stage 53): its middle at a temperature, the glass's resistance between
// its middle and its inside surface (K/W over the whole floor); the surface where what crosses the glass is what the
// surface passes on, and that heat, W
struct Through {
	double heat_w = 0.0, surface_c = 0.0;
};
Through floor_through(const Floor &f, double middle_c, double resistance);
// whether a floor at a temperature nucleates (Stage 53): past the onset it starts; under its boiling point it stops;
// between, it goes on as it was (f.nucleating)
bool floor_nucleates(const Floor &f, double floor_c);

struct Bubbles {
	double floor_c = 0.0; // the boundary layer's, against the floor
	double saturation_floor_c = 0.0, saturation_top_c = 0.0; // the boiling point at the floor and at the surface
	double onset_c = 0.0; // where the floor's cavities hold a nucleus
	bool boiling = false; // bubbles of steam leave the floor
	double boiling_w = 0.0; // the floor's heat the bubbles take: what is not carried by convection
	double diameter_m = 0.0; // a steam bubble's as it leaves the floor
	double per_second = 0.0; // steam bubbles leaving the floor
	double end_m = 0.0; // how high they reach: where they are gone, or the surface
	bool surface = false; // they reach the surface
	// what is seen (§12): the bubbles' extinction a metre (their efficiency, 2, times their cross-section a cubic metre), at the
	// floor, falling as (1 - z / end)^exponent to where they end; and a reaction's gas, the same at every height
	double extinction_floor = 0.0, exponent = 0.0, gas_extinction = 0.0;
	double holdup_floor = 0.0; // the steam's share of the liquid's volume at the floor
	double gas_diameter_m = 0.0, gas_holdup = 0.0;
	// (Stage 233: what the picture draws them by, GAME_SPEC §11 Bubbles as a texture) a steam bubble's rise as it leaves
	// the floor (m/s) and the steam bubbles there a cubic metre; a reaction's gas's bubbles' rise and their number a
	// cubic metre (the extinctions are these numbers times a bubble's cross-section times its efficiency)
	double rise_floor = 0.0, number_floor = 0.0, gas_rise = 0.0, gas_number = 0.0;
	// (Stage 768) the steam its bubbles carry off the floor, m^3/s at the floor (what boils over is lifted by it)
	double vapour_m3_s = 0.0;
	// the steam bubbles' extinction at a height over the floor, and the gas's; a metre
	double extinction_at(double z_m) const;
};

// The table's own saturation of water: its vapour pressure at a temperature, Pa, and the temperature at which a
// solution of that activity boils under a pressure, K
double saturation_pressure(double kelvin, const chem::SpeciesTable *table = nullptr);
double boiling_point(double pressure_pa, double water_activity, const chem::SpeciesTable *table = nullptr);

Bubbles boil(const Floor &floor);

// (Stage 768, GAME_SPEC §11 Boiling over) what of a boiling liquid's volume its own rising vapour takes where its bore
// is `bore_m` across and the vapour crosses it at `j` m/s (its volume a second over the section): Zuber and Findlay's
// drift flux, a = j / (C0 j + v), v the bubbles' drift through the liquid, a bubbly flow's 1.53 (g sigma drho /
// rho_l^2)^(1/4) (Harmathy) or a slug's in a narrow bore 0.35 sqrt(g D) (Dumitrescu; Davies and Taylor), the faster;
// the liquid at its boiling point at `celsius`
double vapour_share(double j, double bore_m, double celsius, const chem::SpeciesTable *table = nullptr);
// (Stage 768) the drift alone: how fast its vapour rises through the still liquid in that bore, m/s
double drift(double bore_m, double celsius, const chem::SpeciesTable *table = nullptr);
// (Stage 768) its parts, for a walk up a vessel that reads its liquid once: a slug's drift in a bore, m/s, and the
// distribution parameter C0
double slug_drift(double bore_m);
double distribution();
// (Stage 881, GAME_SPEC §11 Foam) a soap's foam on a boiling liquid: how long its gas stays in it on average, s (a first
// order collapse: its half-life over ln 2, Thakore et al.'s 1 wt% sodium dodecyl sulfate at 100 C), so the most it holds
// under a steady flow of gas is that flow times it (Bikerman's foaminess); and the share of its volume that is gas
double foam_lifetime_s();
double foam_gas_share();
// (Stage 802, GAME_SPEC §11 "Bumping") how far over its boiling point water stands, held by floors whose cavities have
// flooded (boiled, cooled, no air in them), before it bursts into boiling at once, K (Chang's degassed water in glass);
// and the share of its air's saturation its water must hold for its floor's cavities to hold a nucleus (Steinke and
// Kandlikar's dissolved-air threshold)
double bump_held_k();
double bump_air_sites();
// (Stage 802) how long a liquid's superheat takes to boil off once it bursts, s: as long as a bubble growing in it, its
// heat drawn from the superheated liquid about it (Plesset and Zwick), takes to grow to half its depth; `jakob` its Jakob
// number, the heat its superheat holds over what its volume of steam takes
double burst_s(double depth_m, double jakob);
// (Stage 768) the steam a joule boils off water at its boiling point at `celsius` under the room's pressure, m^3/J
double steam_per_joule(double celsius, const chem::SpeciesTable *table = nullptr);

// B1 (GAME_SPEC §18): the bubbles lie in the liquid: where they end is from the floor to the surface, their
// extinction and holdup are no less than nothing, the holdup under one, and the steam's heat no more than the
// floor took; "" when it holds
std::string check_B1(const Floor &floor, const Bubbles &b);

} // namespace lab::bubbles
