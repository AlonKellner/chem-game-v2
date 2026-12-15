// What a flame's solver reads of data/flame.json (GAME_SPEC §12.5; Stage 481: given to it, lab/flame_solve.hpp).
#include "lab/flame_solve.hpp"
#include "chem/math.hpp"
#include "chem/quantity.hpp"

#include <nlohmann/json.hpp>

#include <cstdio>

namespace lab::flame_field {

namespace {

namespace pm = chem::portable;
constexpr double PI = 3.14159265358979323846;

} // namespace

Data data_of(const std::string &flame_json, Read *read) {
	const nlohmann::json j = nlohmann::json::parse(flame_json);
	// every value read is said by its JSON pointer and its text (Stage 481: what a rung is keyed by, nothing else)
	const auto at = [&j, read](const std::string &pointer) -> const nlohmann::json & {
		const nlohmann::json &v = j.at(nlohmann::json::json_pointer(pointer));
		if (read != nullptr) {
			read->emplace_back(pointer, v.dump());
		}
		return v;
	};
	const auto has = [&j, read](const std::string &pointer) {
		const bool there = j.contains(nlohmann::json::json_pointer(pointer));
		if (read != nullptr && !there) {
			read->emplace_back(pointer, std::string()); // (its absence read too)
		}
		return there;
	};
	const auto num = [&at](const std::string &pointer) { return at(pointer).get<double>(); };
	Data o;
	o.cells = at("/field/cells").get<int>();
	o.across = num("/field/across");
	o.least_high = num("/field/least_high");
	o.most_high = num("/field/most_high");
	o.corner = num("/field/corner");
	o.coflow = num("/field/coflow_m_s");
	o.sponge = num("/field/sponge");
	o.settle = num("/field/settle_s");
	o.average = num("/field/average_s");
	o.puff_hz_sqrt_m = num("/field/puff_hz_sqrt_m");
	o.cycle_near = num("/field/cycle_near");
	o.floor_across = num("/field/floor_across");
	o.quench_m = 0.5 * num("/field/quench_mm") * 1e-3; // (one wall's layer: half the gap two walls quench)
	o.air_k = num("/field/air/kelvin");
	o.air_m = num("/field/air/molar_mass");
	o.air_o = num("/field/air/oxygen");
	o.nu = num("/field/air/nu_m2_s");
	o.exponent = num("/field/air/exponent");
	o.courant = num("/field/courant");
	o.sheet = num("/field/sheet");
	o.soot_form = num("/field/soot/form");
	o.soot_burn = num("/field/soot/burn");
	o.soot_from = num("/field/soot/from_k");
	o.soot_over = num("/field/soot/over_k");
	const auto fuel = [&](const std::string &x) {
		Fuel u;
		u.molar_mass = num(x + "/molar_mass");
		u.diffusivity = num(x + "/diffusivity_m2_s");
		u.oxygen_per_fuel = num(x + "/oxygen_per_fuel");
		u.air_mol_per_mol = has(x + "/air_mol_per_mol") ? num(x + "/air_mol_per_mol") : 0.0;
		u.adiabatic_k = num(x + "/adiabatic_k");
		u.soot_phi = num(x + "/soot_phi");
		u.boils_k = has(x + "/boils_k") ? num(x + "/boils_k") : 0.0;
		if (has(x + "/flame_speed")) {
			u.speed_phi = at(x + "/flame_speed/phi").get<std::vector<double>>();
			u.speed_cm_s = at(x + "/flame_speed/cm_s").get<std::vector<double>>();
			u.rich_limit = num(x + "/rich_limit_phi");
			u.cone_fade = num(x + "/cone_fade");
		}
		return u;
	};
	o.methane = fuel("/field/fuels/methane");
	o.ethanol = fuel("/field/fuels/ethanol");
	o.bore_mm = num("/field/bunsen/bore_mm");
	o.gas_ml_min = num("/field/bunsen/gas_ml_min");
	o.least = num("/field/bunsen/least");
	o.primary_air = num("/field/bunsen/primary_air");
	o.cone_mm = num("/field/bunsen/cone_mm");
	// the spirit burner's wick (Stage 124: flame::wick_kg_s, Spalding's 4 pi r (k/cp) ln(1 + B); test_flame_field.cpp
	// holds the two the same)
	o.wick_radius = num("/spirit/wick_radius_mm") * 1e-3;
	o.wick_kg_s = 4.0 * PI * o.wick_radius * num("/spirit/film_k_over_cp_kg_m_s") * pm::log(1.0 + num("/spirit/b_number"));
	o.gravity = chem::STANDARD_GRAVITY; // (Stage 420: one constant)
	if (read != nullptr) {
		char bits[40];
		std::snprintf(bits, sizeof bits, "%a", o.gravity);
		read->emplace_back("chem::STANDARD_GRAVITY", bits); // (not of the file, but given as its data is)
	}
	return o;
}

} // namespace lab::flame_field
