#pragma once
// A vessel's wall as rings (GAME_SPEC §6, Stage 53), pure: a glassware vessel's glass cut into its floor and rings up
// to its brim, each one's glass and areas from the vessel's shape; and how fast a wall passes heat to what it
// touches: natural convection on a vertical wall (Churchill and Chu, as Lienhard eqs. 8.13a-b give them), into a
// liquid (water's properties, data/solutions.json's solvent) or into air (data/walls.json: Lemmon and Jacobsen's).
#include "lab/glassware.hpp"

#include <string>
#include <string_view>
#include <vector>

namespace chem {
struct CellState;
class SpeciesTable;
} // namespace chem

namespace lab::walls {

// a ring of a vessel's wall, or its floor (the first): heights over the base, cm; its glass, cm^3; the inside and
// outside surfaces it has, cm^2; the cross-section of glass where it meets the one over it, cm^2; and its inside
// radius at its middle, cm (a ring's) or its floor's inside radius (the floor's); how thick its glass is between
// its inside and its outside, cm (Stage 53: heat crosses half of it to either side); and of its outside, the floor's
// base, cm^2 (a disc facing down; the rest of its outside, and all of a ring's, stands as a wall)
struct Ring {
	double from = 0.0, to = 0.0;
	double glass_cm3 = 0.0;
	double inside_cm2 = 0.0, outside_cm2 = 0.0;
	double across_cm2 = 0.0;
	double radius = 0.0;
	double thickness_cm = 0.0;
	double base_cm2 = 0.0;
	bool floor = false;
};

// how many rings a vessel's wall is cut into, and how tall each (data/walls.json: about 1 cm, at least 4, at most
// 24), over the floor; with the floor first
std::vector<Ring> rings_of(const glass::Vessel &vessel);
// (Stage 591, GAME_SPEC §6 "The wall") a vessel's wall as three: its floor, its wet wall from the floor up to `split`
// (cm over the base: the liquid's level against it) and its dry wall from there up to its brim, each at least
// LEAST_CM; and back, the split under which the wall (floor to brim, the floor's own glass aside) holds a share of its
// glass
inline constexpr double LEAST_CM = 0.1;
inline constexpr size_t KNOTS = 32; // (Stage 591: where what lies on a wall is kept, design)
std::vector<Ring> rings_at(const glass::Vessel &vessel, double split);
double split_of(const glass::Vessel &vessel, double wet_share);
// (Stage 591) its knots: the height (cm over the base) the j-th starts at, j of KNOTS from its floor's top to its brim;
// and its wall cut at them, its floor first (kept for the thread, as rings_kept): what draws what lies on it reads it
double knot_from(const glass::Vessel &vessel, size_t j);
const std::vector<Ring> &knots_of(const glass::Vessel &vessel);
// (Stage 570) the same, cut once for each of glass::find's shapes (they live as long as the program) and kept for the
// thread: what draws a vessel every frame reads it (a vessel's coat, its deposit) without cutting its wall again
const std::vector<Ring> &rings_kept(const glass::Vessel &vessel);

// the inside wall's area between two heights over the base, cm^2 (2 pi r dy, the wall's slope aside)
double inside_between(const glass::Vessel &vessel, double from, double to);

// Churchill and Chu's mean Nusselt number of a vertical wall (Lienhard eq. 8.13a below Ra = 1e9, laminar; eq. 8.13b
// above it)
double nusselt(double rayleigh, double prandtl);

// air at 1 atm at a temperature (Lemmon and Jacobsen 2004's, tools/water_air.py; linear between its rows, held beyond them)
struct Air {
	double k = 0.0, nu = 0.0, alpha = 0.0, pr = 0.0;
};
Air air_at(double kelvin);

// a vertical wall's heat transfer coefficient, W/m^2 K, over a height (m) wetted by water at one temperature
// against the wall at another (properties at the film's), and the same into air; at least the conduction limit
// (Nu's own constant) where they are alike
// (Stage 108: `liquid`, the cell it wets: its own liquid's properties, each liquid by its own; none: water's)
// (Stage 148: `table`, the species table the liquid is read by, the lab's own from the lab; none: the built-in one)
double into_water(double height_m, double wall_k, double fluid_k, const chem::CellState *liquid = nullptr, const chem::SpeciesTable *table = nullptr);
// (Stage 411, GAME_SPEC §5.4) what drives a liquid's layer at a wall: its density's relative span across the layer,
// |beta| at its film's temperature times its temperatures' difference (Boussinesq's), and where its expansion turns
// within the layer (water's density at its most, about 4 C) the lesser side's span besides: the layer's whole span,
// nought only where its temperatures meet (no cusp where the film's beta is nought)
double layer_drive(double wall_k, double fluid_k, double film_beta, const chem::CellState *liquid = nullptr, const chem::SpeciesTable *table = nullptr);
// (Stage 411) the lesser side's span where a layer's expansion turns within it (water's densest); nought where its ends
// expand alike, so a wall's Rayleigh number elsewhere is Boussinesq's to the bit
double densest_span(double wall_k, double fluid_k, const chem::CellState *liquid = nullptr, const chem::SpeciesTable *table = nullptr);
// (Stage 411) the highest temperature (K) below which some liquid's expansion turns sign in its rows; 0: none does
double expansion_turns_k(const chem::SpeciesTable &table);
double into_air(double height_m, double wall_k, double fluid_k);

// (Stage 425, GAME_SPEC §11 "Deposits") a face's mass-transfer coefficient, m/s, from its heat coefficient h (W/m^2 K)
// into a gas of volumetric heat capacity `rho_cp` (J/m^3 K) and Lewis number `lewis` (its thermal diffusivity over the
// vapour's diffusion coefficient): the analogy of heat and mass transfer at low rates, Chilton and Colburn's
// h / (g_m c_p) = Le^(2/3) (Lienhard eq. 11.73), g_m = rho h_m
double mass_coefficient(double h, double rho_cp, double lewis);
// the same for a vapour of diffusion coefficient `diffusion` (m^2/s) in air at a temperature (its rows')
double mass_coefficient_in_air(double h, double kelvin, double diffusion);

// (Stage 441, GAME_SPEC §11 "Deposits") a liquid's condensate on a face (data/walls.json: dew): the share of the face
// its drops cover at an angle with the glass (its cosine), Beysens's 1 - 0.005 theta (degrees); the depth it holds
// before they run, m (its volume over the face's area: that share of caps of that angle, their base's radius at
// sliding a share of its capillary length, sqrt(tension / density g)); and the drops' mean base radius at a depth, m
double dew_coverage(double cos_theta);
double dew_hold_m(double tension, double density, double cos_theta);
double dew_radius_m(double depth_m, double cos_theta);
// (Stage 441) a liquid's angle with glass as its dew meets it, its cosine: data/walls.json's dew contact_deg by its species'
// id, else `own` (its contact_cos)
double dew_cos(std::string_view liquid, double own);
// (Stage 441) whether a species' deposit is drawn as six-armed crystals (data/walls.json crystals: ice's), not needles
bool hexagonal(std::string_view species);

// The Nusselt number of a horizontal plate whose boundary layer is unstable (a floor heated from below, a base
// colder than the air under it), over L* = A/P, at a Rayleigh and a Prandtl number: Raithby and Hollands as Lienhard
// gives them, eq. 8.37a below Ra = 1e7 with its thick boundary layers' correction (8.37b), eq. 8.35 above. (Stage 73)
// The correction at every Nusselt number: Lienhard has it "if Nu <~ 10", where it matters; it tends to 8.37a's own as
// the layers thin (0.7 more: 7 % at 10, 0.7 % at 100), and taken only under 10 it left a step down there
double unstable_plate(double ra, double pr);

// A horizontal disc's heat transfer coefficient into air facing down, W/m^2 K (a vessel's base, Stage 53), of a
// diameter (m), at a temperature against the air's: warmer than the air its boundary layer is stable (Kadambi and
// Drake, Lienhard eq. 8.39: Nu_D = 0.82 Ra_D^(1/5) Pr^0.034); colder, unstable (Raithby and Hollands over L* = A/P =
// D/4: Lienhard eqs. 8.37a-b below Ra = 1e7, eq. 8.35 above)
double under_disc(double diameter_m, double wall_k, double air_k);

// A wall species' total hemispherical emittance at a temperature (data/walls.json: glass from Lienhard's Table 10.1,
// smooth glass 0.94 at 40 C, Pyrex's 0.94 to 0.74 over 260 to 540 C; linear between rows, held beyond them); 0 for
// a species with none (it radiates nothing: its loss to the room is the bench's, Stage 53)
double emittance(std::string_view wall, double kelvin);

// Radiation's heat transfer coefficient between a grey surface of an emittance and the room around it, W/m^2 K:
// e sigma (T_w^2 + T_r^2)(T_w + T_r), Lienhard's eq. 1.34 factored as in eq. 2.28 but exact, with a small body's
// transfer factor in a large room its own emittance (eqs. 1.35, 2.31)
double radiation(double emittance, double wall_k, double room_k);

// (Stage 589, GAME_SPEC §6 "What lies in a vessel") the view factor from a disc of radius r1 to a coaxial, parallel disc of
// radius r2 a gap over it (Lienhard's Table 10.3 and Incropera's Table 13.2: S = 1 + (1 + R2^2) / R1^2, R = r / gap,
// F = (S - sqrt(S^2 - 4 (r2 / r1)^2)) / 2); at no gap, the share of the first the second covers. What leaves a vessel's
// surface and passes a disc at one height and not one over it lands on the wall between them: its view of that band.
double disc_view(double r1, double r2, double gap);
// (Stage 589) a smooth surface's hemispherical emittance by its index n + ik: what it does not reflect (Fresnel's, the two
// polarizations' mean, from the room's side at each angle), over the hemisphere by its projected solid angle,
// 1 - 2 int_0^1 R(mu) mu dmu (Siegel and Howell, Thermal Radiation Heat Transfer, the directional emittance of an
// absorbing medium's face integrated over a hemisphere)
double hemispherical_emittance(double n, double k);

// (Stage 111) Gas exchanged by buoyancy through a horizontal opening, its lighter gas below (a hot vessel's mouth under
// the room's air), m^3/s each way: Epstein's (1988) Q = Fr D^2 (g D (rho_above - rho_below) / rho_mean)^1/2, Fr his
// fit over the opening's depth over its width (0.055 for a thin rim, 0.095 at its peak near L/D 0.6), as Cooper (NIST)
// and Heiselberg quote it; 0 when the lighter gas is above
double exchange_fr(double depth_over_width);
double exchange_flow(double width_m, double depth_m, double rho_below, double rho_above);
// (Stage 111) What is left of that exchange while a net flow leaves through the opening (boiling's steam driven out):
// Cooper's combined model (NISTIR 5384; CFAST's ceiling vent, NIST TN 1889v1 Eq. 4.10), the exchange falling linearly
// with the pressure the net flow takes to nothing at flooding, dP_flood = C_s^2 g drho D^5 / (2 A^2), C_s 0.754 for a
// round vent: the net flow an orifice's (C_D 0.61) at that pressure, V_flood = C_D C_s (g drho D^5 / rho_below)^1/2;
// what is left 1 - (V / V_flood)^2, nought at and past it
double exchange_left(double net_m3_s, double width_m, double rho_below, double rho_above);
// (Stage 721, GAME_SPEC §6) Through a round mouth whose plane is turned `turn` (rad) from upright (pi: upside down), m^3/s
// each way: the larger of Epstein's through it level, the side under it the lighter (weighted by |cos turn|: upright as
// exchange_flow, bit for bit), and the orifice's exchange over its height (the doorway's, Linden 1999: each side's fluid
// through the half where it presses harder, at Cd's orifice speed (2 g' z)^1/2 from the neutral plane at its middle; for a
// circle of radius a its height a sin(turn) across: Q = 2 B Cd (2 g' sin turn)^1/2 a^5/2, B = (1/2) B(3/4, 3/2) =
// 0.47928), g' = g |rho_inside - rho_room| / rho_mean
double exchange_flow_turned(double width_m, double depth_m, double rho_inside, double rho_room, double turn);

// A powder bed's effective thermal conductivity, W/m K: Zehner and Schlünder's (1970) stagnant bed, its grains of
// conductivity `solid` in a fluid of `fluid` (the gas, or the liquid over them), its porosity `porosity`, its shape
// constant C (1.25 for spheres, 1.40 for broken grains; B = C ((1 - eps) / eps)^(10/9)), as Kandula (NASA, eqs. 9a-c,
// 10) gives it; a solid no more conductive than its fluid conducts as the fluid
inline constexpr double BROKEN = 1.40;
double bed_conductivity(double fluid, double solid, double porosity, double shape = BROKEN);

// (Stage 112) A porous divider between a split vessel's sides (data/walls.json: a slab of sintered glass beads, its
// porosity and formation factor Bolève et al. 2007's for glass-bead packs, its thickness the apparatus's)
struct Divider {
	double thickness_m = 0.0, porosity = 0.0, formation = 1.0;
};
const Divider &divider();
// (Stage 785, GAME_SPEC §6 A membrane) a membrane between a split vessel's sides (data/walls.json "membranes"): its slab
// (thickness, formation factor), its water's permeability L_p (m/(s Pa)), its cut-off (g/mol, 0: none) and reflection
struct Membrane {
	std::string id;
	double thickness_m = 0.0, formation = 1.0, water_permeability = 0.0, holds_above_g = 0.0, reflection = 1.0;
	// (Stage 882) solutes of its own (Kedem and Katchalsky's): each by its species' id, its omega, mol/(m^2 s Pa), and reflection
	struct Solute {
		std::string species;
		double omega = 0.0, reflection = 1.0;
	};
	std::vector<Solute> solutes;
};
// (GAME_SPEC §18 WS1, Stage 1399) a wall's strain read on the wall its edges were set on: each row a vessel, the split
// its rings were cut at FOR THE READING (`read_at`) and the split its edges' conductances were set at (`set_at`, -1
// where no wall is set yet). set_walls cuts the rings and sets the conductances together, so the two are one split;
// move_splits then moves the glass, and for the step before the next set_walls the wall as it stands is NOT the wall
// the conductances belong to. Reading a ring's area off the moved wall divides a real flow by an area it never flowed
// through. "" where they pair; else what fails
struct Row {
	std::string id;
	double read_at = -1.0, set_at = -1.0;
};
std::string check_WS1(const std::vector<Row> &rows);

const Membrane *membrane(std::string_view id); // nullptr: none of that name
inline constexpr double SPHERES = 1.25; // (Zehner and Schlünder's shape constant for spheres, as Kandula gives it)

} // namespace lab::walls
