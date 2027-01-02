// What a hot thing does to the hands that hold it (GAME_SPEC §13.24, Stage 1551): lab/burn.hpp.
#include "lab/burn.hpp"

#include "lab/burn_data.hpp"

#include "chem/math.hpp"
#include "lab/shock.hpp"

#include <algorithm>
#include <cmath>
#include <nlohmann/json.hpp>
#include <vector>

namespace lab::burn {

namespace {
const nlohmann::json &file() {
	static const nlohmann::json made = nlohmann::json::parse(burn_data::BURN_JSON);
	return made;
}
} // namespace

const Material *of(std::string_view id) {
	static const std::vector<Material> made = [] {
		std::vector<Material> out;
		for (const auto &[k, e] : file().at("materials").items()) {
			out.push_back(Material{ k, e.at("group").get<std::string>(), e.at("conductivity").get<double>(),
									e.at("specific_heat").get<double>(), e.at("density").get<double>() });
		}
		return out;
	}();
	for (const Material &m : made) {
		if (m.id == id) {
			return &m;
		}
	}
	return nullptr;
}

const Skin &skin() {
	static const Skin made = [] {
		const nlohmann::json &s = file().at("skin");
		return Skin{ s.at("conductivity").get<double>(), s.at("specific_heat").get<double>(),
					 s.at("density").get<double>(), s.at("hand_celsius").get<double>(), s.at("depth_um").get<double>() };
	}();
	return made;
}

const Damage &damage() {
	static const Damage made = [] {
		const nlohmann::json &d = file().at("damage");
		return Damage{ d.at("ln_a").get<double>(), d.at("ea_over_r_kelvin").get<double>(),
					   d.at("necrosis_omega").get<double>(), d.at("reversible_omega").get<double>() };
	}();
	return made;
}

// (Stage 714's own, not a second copy) sqrt(k rho c), which is the square root of CENELEC Guide 29 §3.3's thermal
// inertia: the crack model already had this exact formula, and one lab has one of it
double effusivity(double conductivity, double specific_heat, double density) {
	return shock::effusivity(shock::Props{ conductivity, density, specific_heat });
}

double contact_celsius(double surface_celsius, double b_surface) {
	const Skin &s = skin();
	const double b_skin = effusivity(s.conductivity, s.specific_heat, s.density);
	// two bodies brought together settle between them, each weighted by its own effusivity: Stage 714's own
	// contact_share is that weight, other/(own + other), and gives 0 where neither body has one
	return s.hand_celsius + shock::contact_share(b_skin, b_surface) * (surface_celsius - s.hand_celsius);
}

double damage_rate(double skin_celsius) {
	const Damage &d = damage();
	const double kelvin = skin_celsius + 273.15;
	if (kelvin <= 0.0) {
		return 0.0;
	}
	// the Arrhenius damage integral's own rate; under the hand's own temperature nothing accumulates
	if (skin_celsius <= skin().hand_celsius) {
		return 0.0;
	}
	// (the lab takes chem::portable, not the C library's math: one answer on every machine, Stage 254)
	const double rate = chem::portable::exp(d.ln_a - d.ea_over_r_kelvin / kelvin);
	return std::isfinite(rate) ? rate : 0.0;
}

double hands_rate(std::string_view material, double surface_celsius) {
	const Material *m = of(material);
	if (m == nullptr) {
		return 0.0; // (a material this law has no numbers for cannot hurt: the gate test names which it has)
	}
	return damage_rate(contact_celsius(surface_celsius, effusivity(m->conductivity, m->specific_heat, m->density)));
}

std::string wall_group(std::string_view material) {
	if (const Material *m = of(material)) {
		return m->group;
	}
	const nlohmann::json &g = file().at("wall_groups");
	const std::string key(material);
	return g.contains(key) ? g.at(key).get<std::string>() : std::string();
}

double lowest_threshold_celsius(double seconds) {
	double lowest = 1e9;
	for (const auto &[group, c] : file().at("thresholds_celsius").items()) {
		lowest = std::min(lowest, threshold_celsius(group, seconds));
	}
	return lowest;
}

double threshold_celsius(std::string_view group, double seconds) {
	const nlohmann::json &th = file().at("thresholds_celsius");
	const std::string key(group);
	if (!th.contains(key)) {
		return 0.0;
	}
	const std::vector<double> at = file().at("thresholds_s").get<std::vector<double>>();
	const std::vector<double> c = th.at(key).get<std::vector<double>>();
	if (at.empty() || c.size() != at.size()) {
		return 0.0;
	}
	if (seconds <= at.front()) {
		return c.front();
	}
	for (size_t i = 1; i < at.size(); ++i) {
		if (seconds <= at[i]) {
			// (the guide: interpolation shall be made for contact periods between the values given in the table)
			const double f = (seconds - at[i - 1]) / (at[i] - at[i - 1]);
			return c[i - 1] + f * (c[i] - c[i - 1]);
		}
	}
	return c.back();
}

bool gloves_stop() { return file().at("gloves").at("stops").get<bool>(); }

bool corrosive(double ph) {
	const nlohmann::json &c = file().at("corrosive");
	return ph <= c.at("ph_at_most").get<double>() || ph >= c.at("ph_at_least").get<double>();
}

std::vector<std::string> guards(std::string_view hazard) {
	std::vector<std::string> out;
	const nlohmann::json &g = file().at("guards");
	const std::string key(hazard);
	if (g.contains(key)) {
		for (const nlohmann::json &p : g.at(key)) {
			out.push_back(p.get<std::string>());
		}
	}
	return out;
}

double caution_rate(double burn_a_second, bool corrosive) {
	const double most = 1.0 / file().at("caution").at("empty_s").get<double>();
	return corrosive ? most : std::clamp(burn_a_second, 0.0, most);
}

} // namespace lab::burn
