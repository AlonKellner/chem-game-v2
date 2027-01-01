#pragma once
// A flame's light from what is in it (GAME_SPEC §12, Stage 82): pure. Each element in a flame emits its neutral
// atom's lines (NIST's), each by Boltzmann's population of its upper level at the flame's temperature, and the
// alkaline earths and copper their monohydroxides' bands (Meyerriecks and Kosanke's); the whole a multiple of the
// room's light at each nanometre per pixel of path through the flame, as an emitter's is (data/flame.json).

#include <array>
#include <functional>
#include <string>
#include <utility>
#include <vector>

namespace chem {
class SpeciesTable;
struct SpeciesId;
}
namespace lab::glass {
struct Vessel;
}

namespace lab::flame {

inline constexpr int NM = 401; // 380 to 780 nm at 1 nm

// what an element's light is made of at a temperature: each line's (or band's) centre (nm), its width (nm: 0 a line,
// as narrow as the flame makes it), and its share of the element's light (all of them summing to 1); (Stage 1195) a
// band's hat: its spectrum straight from its peak to nought `left` below it and `right` above (its width their mean)
struct Part {
	double nm = 0.0, fwhm = 0.0, share = 0.0, left = 0.0, right = 0.0;
};
// (Stage 498) beside so much chloride in the flame; (Stage 1195) `mol` of the element in the flame, whose atoms take back
// their own lines' light (negative: a loop's drop of 0.1 M)
std::vector<Part> parts(const std::string &element, double kelvin, double chloride_mol = 0.0, double mol = -1.0);
// how bright an element's atoms are at a temperature against sodium's at 1927 C, a loop's drop of each (Boltzmann's sum
// over its lines, each as much as leaves the flame, over its ground level's g), plus what its bands add
double brightness(const std::string &element, double kelvin, double chloride_mol = 0.0, double mol = -1.0);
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
// is straight between them, and a band's middle is its mean. (Stage 1222) Twelve by default: their 24 cuts the pass's
// most (potassium's four runs, split, at the feed's depth).
std::vector<std::pair<double, double>> spikes(const std::vector<std::pair<std::string, double>> &elements_mol, double kelvin, int most = 12);
// how long a drop's metal lasts in a flame (s, its 1/e time) and what a loop carries of a solution (mL: Stage 1222, a
// 4 mm loop's 10 uL)
double fade_s();
double drop_ml();
// (Stage 1575, GAME_SPEC §13 flame_test) a loop dipped in a solution and held in a gas burner's flame (data/flame.json
// model "loop"): what it holds of its drop (each element's mol, in order), its temperature (K), its drop's water (mol)
struct Bead {
	std::vector<std::pair<std::string, double>> metals;
	double kelvin = 0.0, water_mol = 0.0;
};
// the drop's water: where it boils (K), its heat capacity (J/mol K), its heat of boiling there (J/mol)
struct DropWater {
	double boil_k = 0.0, cp = 0.0, boils_j_mol = 0.0;
};
// an element's salt's vapour pressure over the loop at `kelvin`, Pa: its chloride's, NIST-JANAF's at the data's
// temperatures, Clausius and Clapeyron's law between them and past them (`like`'s for an element with none)
double salt_vapour_pa(const std::string &element, double kelvin);
// what leaves its salt's crust, mol of its formula a second a square metre: Hertz and Knudsen's free evaporation
double salt_leaves_mol_m2_s(const std::string &element, double kelvin);
// (Stage 1575) a salt's vapour's diffusivity in air at a temperature, m2/s: Fuller, Schettler and Giddings's law (Stage 519's),
// its diffusion volume declared (data/flame.json loop/film); what its vapour pressure at the wire's temperature drives
// across the wire's film into a flame at `gas_k` (Sherwood by Churchill and Bernstein's, Churchill and Chu's), mol/m2 s;
// and what leaves with the two in series, Hertz and Knudsen's and the film's (resistances add)
// (Stage 1575) platinum's total emissivity at a temperature: Foote's Table 1, straight between its rows
double loop_emissivity(double kelvin);
double salt_diffusivity_m2_s(const std::string &element, double kelvin);
double salt_film_mol_m2_s(const std::string &element, double wire_k, double gas_k, double speed_m_s);
double salt_leaves_in_film_mol_m2_s(const std::string &element, double wire_k, double gas_k, double speed_m_s);
// the loop's breadth (m) and its wire's heat capacity (J/K): the loop's length of its wire
double loop_m();
double loop_wire_j_k();
// the JANAF rows the law is drawn through (for the gate): each temperature (K) and log10 p there (bar), the gas's log Kf
// less the condensed salt's; none for an element with no salt of its own
std::vector<std::pair<double, double>> salt_rows(const std::string &element);
// the loop `seconds` on in a burnt gas at `gas_k` flowing past it at `speed_m_s`, the wire radiating to a room at `room_k`: its drop's water warms and boils off,
// its wire heats, and its salt leaves it into the flame's `load` (each element's mol, in order), which fades by fade_s
// (in steps of 1/`steps_per_s` s at most: 480). Spent, its metals are none
void loop_after(Bead &bead, std::vector<std::pair<std::string, double>> &load, const DropWater &water, double gas_k, double speed_m_s, double seconds, double room_k, double steps_per_s = 480.0);
// (Stage 1222) a line's optical depth at its centre (the line `nm` of an element's lines, its Doppler profile's) at the
// flame's middle, `mol` of the element in the flame (negative: a loop's drop of 0.1 M): from a flame photometer's feed
// (data/flame.json's "feed") through the bench burner's bore, no salt's colour fitted; and its Voigt damping there, its
// Lorentz half width over its Doppler 1/e width (data/flame.json's "damping")
double optical_depth(const std::string &element, double nm, double kelvin, double mol = -1.0);
// (Stage 1296) an element's free-atom fraction in the flame: of its atoms, those free and neutral, which alone emit and take
// back its lines (its molecules' bands keep the rest)
double free_fraction(const std::string &element);
double damping_of(const std::string &element, double nm, double kelvin);

// (Stage 124) A spirit burner's flame (GAME_SPEC §7, Burning in a flame; §13, The spirit burner; data/flame.json's
// "spirit")
struct Spirit {
	double b_number = 0.0; // Spalding's mass transfer number of its fuel (ethanol's)
	double film_k_over_cp = 0.0; // its flame's film, kg/m s: what the burning rate goes with
	double wick_radius = 0.0; // m
	// (Stage 1096) its burnt gas's: the bench's gap from its wick to the bottom of what stands over it, m (its flame's
	// field's "bench_gap_mm", the one drawn); its adiabatic flame's temperature, K, and the air a mol of its fuel burns in,
	// mol (its fuel's in "field" "fuels")
	double gap = 0.0, adiabatic_k = 0.0, air_per_mol = 0.0;
	// its cells' volumes, m^3: the zone its flame burns in, its wick's top, its bottle; the zone's air by diffusion (area
	// over length, m); the wick's top's conductance from the zone, W/K; the air its plume entrains, mol/s; its glass, g
	double zone_volume = 0.0, wick_volume = 0.0, bottle_volume = 0.0, air_exchange = 0.0, wick_w_k = 0.0, plume_mol_s = 0.0, glass_g = 0.0;
	double autoignition = 0.0; // K: it burns while its zone stands above this
	double radiant_fraction = 0.0; // of what it burns, radiated away
	double sibulkin = 0.0; // the laminar stagnation point's constant
	double match_w = 0.0, match_s = 0.0; // a match: its power into the zone, and for how long
	// (Stage 587) its fuel (a liquid's id: ethanol's unless "spirit" "fuels" gives another its own B, film, autoignition
	// and radiant share); its wick out of its collar, mm: as it is made, and the least and the most it is turned to
	std::string fuel = "ethanol";
	double wick_mm = 0.0, wick_least_mm = 0.0, wick_most_mm = 0.0;
	double outside_diameter = 0.0, outside_height = 0.0; // (Stage 783) its bottle and collar, as it stands in a vessel, m
};
const Spirit &spirit();
// (Stage 587) a spirit burner of a fuel: ethanol's, or another's of data/flame.json's "spirit" "fuels"; none for one it lacks
const Spirit *spirit_of(const std::string &fuel);
// (Stage 587) its burning at a wick `mm` out of its collar, a share of its rate as it is made: the wick's burning surface
// a cylinder of its radius and that height with its top, its rate as Spalding's sphere of the same surface's radius
// (the rate goes as the radius): sqrt((r h / 2 + r^2 / 4) / r_made^2); 1 at the height it is made at
double wick_share(const Spirit &s, double mm);
// its wick's burning rate, kg/s: Spalding's, 4 pi r (k/cp) ln(1 + B)
double wick_kg_s(const Spirit &s);

// (Stage 770, GAME_SPEC §7 A flame put out) a fuel by its atoms of carbon, hydrogen and oxygen and its enthalpy of
// formation as a gas, J/mol
struct Fuel {
	double c = 0.0, h = 0.0, o = 0.0, hf = 0.0;
	double oxygen() const { return c + 0.25 * h - 0.5 * o; } // the oxygen a mole of it burns with, mol
};
// a species' (a gas, or a liquid's vapour: its formula of C, H and O alone); false: none
bool fuel_of(const chem::SpeciesTable &table, chem::SpeciesId id, Fuel &out);
// the adiabatic temperature, K, of a fuel burnt to carbon dioxide and steam with as much of a gas (`x`: its fractions by
// the table's species) as brings the oxygen it needs, all from `kelvin`, at the table's heat capacities (constant): the
// gas's other species heated with what it makes. 0: the gas has no oxygen
double adiabatic_k(const chem::SpeciesTable &table, const Fuel &fuel, const std::vector<double> &x, double kelvin);
// the critical flame temperature, K: a flame goes out where its fuel's adiabatic temperature in the gas it draws falls
// under it (the thermal theory of extinction). Methane's and heptane's, each at carbon dioxide's measured cup-burner
// concentration in air at 25 C (data/flame.json "spirit" "extinction"), their mean
double critical_k(const chem::SpeciesTable &table);
// the room's air (0.79 nitrogen, 0.21 oxygen, dry) with a share `co2` of carbon dioxide, by the table's species
std::vector<double> air_with_co2(const chem::SpeciesTable &table, double co2);
// carbon dioxide's share of such air at which a fuel's adiabatic temperature from 25 C is the critical one (its
// extinguishing concentration as this law has it); 0: it never burns, 1: none puts it out
double co2_limit(const chem::SpeciesTable &table, const Fuel &fuel);

// (Stage 514, GAME_SPEC §7, A gas burner's flame; §13, The Bunsen burner; data/flame.json's "bunsen") A gas burner's
// flame, its gas burned as it comes
struct Bunsen {
	double over_laminar = 0.0, fall = 0.0, gap = 0.0; // Sibulkin's law's factor; how it falls along a wall; m
	double zone_mol = 0.0, main_mol = 0.0; // what stands in its flame; its gas main's gas
	// its make, the flame's field's own ("field" "bunsen"): its gas wide open, mL/min; its least, a share of it; its
	// primary air wide open, a share of the stoichiometric; its bore, m; the gas's: air a mol of it burns in, its
	// adiabatic flame's temperature, K; the temperature its gas is metered at, K
	double gas_ml_min = 0.0, least = 0.0, primary_air = 0.0, bore = 0.0, air_per_mol = 0.0, adiabatic_k = 0.0, metered_k = 0.0;
	std::array<double, 3> back{}; // (Stage 531) strikes_back_per_s's
	std::array<double, 2> off{}; // and blows_off_per_s's
	double soot_drift = 0.0; // (Stage 538) soot_drift_m_s's
	std::array<double, 3> soot_burns{}; // and soot_burnt_per_s's: its rate, its activation (J/mol), its surface (m^2/kg)
	double nusselt = 0.0, barrel = 0.0; // a laminar stream's in a tube of one temperature; its barrel's length, m
	// (Stage 565) its make ("field"'s object: "bunsen", "cartridge") and its fuel ("field" "fuels"' key): the line its
	// flame strikes back at is methane's times (its fuel's fastest flame over methane's)^2, its quenching depth the
	// diffusivity over the flame's speed (NACA Report 1300, p. 191); blow-off's the same (its p. 197)
	std::string kind = "bunsen", fuel = "methane";
	double back_scale = 1.0;
	double burning_m_s = 0.0; // (Stage 842) its fuel's fastest laminar burning speed in air, m/s (field "fuels" "flame_speed")
	// (Stage 565) a cartridge's ("cartridge"): its can, m^3; its fuel, g; the pressure over the room's at which its gas
	// is `gas_ml_min` wide open, Pa (its fuel's vapour at `rated_k`); its can's heat to the room's air, W/K
	double can_volume = 0.0, fuel_g = 0.0, rated_pa = 0.0, rated_k = 0.0, can_w_k = 0.0;
};
const Bunsen &bunsen();
// (Stage 565) a gas burner by its make: "bunsen" (the Bunsen's own), "cartridge" or (Stage 595) "meker"; none for another
const Bunsen *gas_burner(const std::string &kind);
// (Stage 565) what its gas flows at, a share of what it does at its rated pressure: a jet's, as the square root of the
// pressure over the room's (a cartridge's; a main's at its own pressure: 1)
double jet_share(const Bunsen &b, double over_pa);
// (Stage 608, GAME_SPEC §7, A flame's limits; §13, The safety burner) a gas burner's flame-failure device
// (data/flame.json "safety"): a thermocouple's tip in its flame's foot holds its gas's valve open while it is past
// `drop_k`; its button opens it, and once the tip is past `engage_k` the tip holds it. The tip a thin cap: its heat
// capacity, J/K; its area in the gas it stands in, m^2; its diameter, m; its conductance down its tube, W/K; its emissivity
struct Safety {
	double engage_k = 0.0, drop_k = 0.0;
	double capacity = 0.0, area = 0.0, diameter = 0.0, down_w_k = 0.0, emissivity = 0.0;
};
const Safety &safety();
// its tip's heat transfer coefficient in a gas at `gas_k` flowing past it at `speed_m_s` (none: still), the tip at
// `tip_k`, W/m^2 K: Churchill and Bernstein's forced and Churchill and Chu's free convection about a cylinder, combined
// as their cubes (Churchill's), the gas's properties air's at the film's temperature
double tip_w_m2_k(const Safety &s, double tip_k, double gas_k, double speed_m_s);
// its tip's temperature `seconds` on: from `tip_k`, in a gas at `gas_k` at `speed_m_s`, the room (what it radiates to,
// and its tube's foot) at `room_k`; in steps of a quarter second at most
double tip_after(const Safety &s, double tip_k, double gas_k, double speed_m_s, double room_k, double seconds);
// (Stage 531, GAME_SPEC §7, A flame's limits; data/flame.json's "limits") where a premixed flame holds on its bore. Near
// the wall its stream's speed rises from nought by a gradient, 1/s; where that is under what its mixture's flame can
// climb, the flame strikes back down the bore; where it is over what it can hold, it blows off
enum class Holds { Port, StrikesBack, BlowsOff };
double strikes_back_per_s(double phi); // at an equivalence ratio (0 or less given: no premixed flame, it never does)
double blows_off_per_s(double phi);
double strikes_back_per_s(const Bunsen &b, double phi); // (Stage 565) a make's, its fuel's
double blows_off_per_s(const Bunsen &b, double phi);
// what it burns at its valve (0: shut) and its collar (Stage 523: its air's opening): its gas, mol/s, of a burner of `ml_min` wide open, and its primary air's share
struct Gas {
	double mol_s = 0.0, air = 0.0;
};
Gas gas_at(double valve, double air, double ml_min);
Gas gas_at(const Bunsen &b, double valve, double air, double ml_min); // (Stage 565) a make's
// (Stage 531) its stream where it leaves: its mixture's equivalence ratio (0: no air drawn in, all fuel), its gradient at
// the bore's wall, 1/s (Poiseuille's, 4 Q / pi R^3); the bore of a burner of `ml_min` as its gas's cube root, so every size's
// stream at its rated gas is a laboratory Bunsen's
struct Stream {
	double phi = 0.0, per_s = 0.0;
};
Stream stream_at(const Gas &gas, double ml_min);
Holds holds(const Stream &s);
Stream stream_at(const Bunsen &b, const Gas &gas, double ml_min); // (Stage 565) a make's
Holds holds(const Bunsen &b, const Stream &s);
// methane's heat burnt to carbon dioxide and steam, J/mol (the table's)
double methane_j_mol(const chem::SpeciesTable &table);
// (Stage 565) a fuel's gas by its name in data/flame.json: the table's species of that id where it is a gas (methane),
// else its `_vapour` (butane's, the liquid's name its own); none where neither is
chem::SpeciesId fuel_gas(const chem::SpeciesTable &table, const std::string &fuel);
// (Stage 565) any fuel's of carbon, hydrogen and oxygen, the same way
double burnt_j_mol(const chem::SpeciesTable &table, const chem::SpeciesId &fuel);
// its burnt gas: what it releases and the share of it radiated; the heat it carries a kelvin (its gas's heat over its
// adiabatic rise), W/K; its temperature, what it radiates gone; its speed and its breadth where it meets what stands over
// it, m/s and m (its mixture's speed at the bore, kept as it burns, and buoyancy's over the gap; its breadth by what it is)
struct Flame {
	double released_w = 0.0, radiant = 0.0, carries_w_k = 0.0, kelvin = 0.0, speed = 0.0, across = 0.0;
};
Flame burnt(const Gas &gas, double j_mol, double radiant, double air_k, double bore_m, double gap_m);
Flame burnt(const Bunsen &b, const Gas &gas, double j_mol, double radiant, double air_k, double gap_m); // (Stage 565) a make's, its bore
Flame burnt(const Bunsen &b, const Gas &gas, double j_mol, double radiant, double air_k, double gap_m, double bore_m);
// (Stage 1096) a spirit burner's: its fuel's vapour from its wick, `mol_s` of it, no air drawn in before it leaves, its
// bore its wick; what it heats over it is heated as by a gas burner's flame
Flame burnt(const Spirit &s, double mol_s, double j_mol, double radiant, double air_k);
// the stagnation-point coefficient of such a flame at a wall, W/m^2 K: Sibulkin's, times `over_laminar`
double stagnation_w_m2_k(const Flame &f, double wall_k);
// the area that coefficient acts over, m^2: the wall's outside from where the flame meets it, each ring of it by
// (1 + s / D)^-fall, s its distance along the wall. A piece of glassware's outside; a cylinder's, its radius and height (m)
double reached_m2(const Flame &f, const glass::Vessel &g);
double reached_m2(const Flame &f, double radius_m, double height_m);
// (Stage 1839) that area's share on its base and on each length of its wall up to `heights` (cm over its base, rising; the last
// takes what is over it too): 1 in all; `left`: of the heat the gas came with, what it has left along each, in the mean. What the flame gives goes where its gas washes, not to the floor alone
std::vector<double> reached_shares(const Flame &f, const glass::Vessel &g, const std::vector<double> &heights, double wall_k, std::vector<double> *left = nullptr);
// of the heat its burnt gas carries over the wall's temperature, the share the wall takes: 1 - exp(-UA / C)
double taken_share(const Flame &f, double reached_m2, double wall_k);
// (Stage 538, GAME_SPEC §11 "Soot") the soot a flame lays on a piece of glassware over it, kg/s, on its base and then each
// height of its side (`heights`, m over its base: where each ends, rising; the base's first in what is given back). Soot
// is drawn down its gas's fall in temperature (thermophoresis, v = 0.55 nu grad T / T), the fall that carries the heat: of
// each piece of the wall's heat, dQ, 0.55 Pr dQ / (c_p T) times the share of the gas just there that is soot
// (`soot_share`, by how far from the middle of the base, m), thinned by what was laid before it
// how fast soot drifts down a fall in its gas's temperature, m/s: at `kelvin`, falling `k_per_m` (data/flame.json "bunsen"
// "soot_drift")
double soot_drift_m_s(double kelvin, double k_per_m);
// and how fast it burns off a wall of `kelvin` in air whose oxygen is at `oxygen_pa`: by its grains' surface, kg/(m^2 s),
// and the share of what lies there gone a second
double soot_burnt_kg_m2_s(double kelvin, double oxygen_pa);
double soot_burnt_per_s(double kelvin, double oxygen_pa);
std::vector<double> soot_laid(const Flame &f, const glass::Vessel &g, const std::vector<double> &heights, double wall_k, const std::function<double(double)> &soot_share);
// (Stage 531) struck back, burning at the foot of its barrel: the share of its burnt gas's heat over the barrel's
// temperature still in it at the mouth, exp(-Nu pi k L / C)
double left_by_barrel(const Flame &f, double barrel_k);

} // namespace lab::flame
