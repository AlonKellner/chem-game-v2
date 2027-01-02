#pragma once
// What a hot thing does to the hands that hold it (GAME_SPEC §13.24 "Safety", Stage 1551,
// docs/TDD_1551_THE_BURN.md), pure: the skin's contact temperature against what it touches, and the damage that
// accumulates at it (data/burn.json).
//   the contact: two bodies brought together settle at a temperature between them, weighted by their thermal
//     effusivities sqrt(k rho c) -- the square root of the thermal inertia CENELEC Guide 29 §3.3 names. So steel at
//     60 C gives the skin 57 C and plastic at 60 C gives it 39 C, which is why the same guide's burn thresholds are
//     lowest for metal and highest for plastics and wood.
//   the damage: the Henriques-Moritz Arrhenius integral at that temperature, omega = integral exp(ln_a - Ea/RT) dt.
//     The hands' bar is one less omega, so it empties at omega 1 (necrosis at the basal layer) and passes half near
//     the reversible injury Henriques named (0.53). The law is ferociously steep: a 78 C wall halves the bar in
//     about 11 s, a 95 C one in a twentieth of a second.
#include <string>
#include <string_view>
#include <vector>

namespace lab::burn {

// a material's own thermal numbers, as CENELEC Guide 29 Annex C gives them (SI)
struct Material {
	std::string id, group;
	double conductivity = 0.0, specific_heat = 0.0, density = 0.0;
};
const Material *of(std::string_view id);
// the skin's own, and the hand's undisturbed temperature
struct Skin {
	double conductivity = 0.0, specific_heat = 0.0, density = 0.0, hand_celsius = 0.0, depth_um = 0.0;
};
const Skin &skin();
// the damage law's numbers
struct Damage {
	double ln_a = 0.0, ea_over_r_kelvin = 0.0, necrosis_omega = 0.0, reversible_omega = 0.0;
};
const Damage &damage();

// sqrt(k rho c): the square root of CENELEC Guide 29 §3.3's thermal inertia, what a contact temperature weighs by
double effusivity(double conductivity, double specific_heat, double density);
// where the skin settles when it touches `surface_celsius` of a body whose effusivity is `b_surface`
double contact_celsius(double surface_celsius, double b_surface);
// the damage a second at a skin temperature, in shares of the hands' bar (omega's own rate; the bar is 1 less omega)
double damage_rate(double skin_celsius);
// what a wall of `material` at `surface_celsius` takes from the hands' bar a second, bare (0 where it cannot hurt)
double hands_rate(std::string_view material, double surface_celsius);
// (CENELEC Guide 29 Table A.1) the surface temperature at which a burn begins for a material group, at a contact
// period in seconds, interpolated between the table's own as the guide says it shall be; 0 where the group is unknown
double threshold_celsius(std::string_view group, double seconds);
// (Stage 1708) the Table A.1 group of a wall material (the burn table's own, else data/burn.json's wall_groups); "" where none
std::string wall_group(std::string_view material);
// the lowest threshold of any group at that time: what a wall of no known group is held to (a hot one asks the gloves, never nothing)
double lowest_threshold_celsius(double seconds);
// whether a worn glove takes the burn away (data/burn.json's declared simplification, simplifications.json 234)
bool gloves_stop();
// (Stage 1708, UN GHS Rev. 10 3.2.2.5) whether a liquid of this pH is skin-corrosive: pH <= 2 or >= 11.5, by the pH alone
bool corrosive(double ph);
// (Stage 1708, GHS Annex 3 P280) the worn pieces a hazard ("heat", "corrosive") asks of whoever holds the vessel
std::vector<std::string> guards(std::string_view hazard);
// (Stage 1874) what a hold that asks a piece not worn takes from the caution bar a second: whole in caution.empty_s (a
// declared choice) for the worst, a corrosive; a hot wall by its burn (`damage_rate`'s share a second) where that is slower
double caution_rate(double burn_a_second, bool corrosive);

} // namespace lab::burn
