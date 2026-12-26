// What a gas does to the person at the bench (GAME_SPEC §13.24, Stage 1220): lab/breath.hpp.
#include "lab/breath.hpp"

#include "lab/breath_data.hpp"

#include <nlohmann/json.hpp>

namespace lab::breath {

const std::vector<Limits> &gases() {
	static const std::vector<Limits> made = [] {
		std::vector<Limits> out;
		const nlohmann::json file = nlohmann::json::parse(breath_data::BREATH_JSON); // (kept: a range over a temporary's member dangles)
		for (const auto &[id, e] : file.at("limits").items()) {
			out.push_back(Limits{ id, e.at("rel_ppm").get<double>(), e.at("stel_ppm").get<double>(), e.at("idlh_ppm").get<double>() });
		}
		return out;
	}();
	return made;
}

const Limits *of(std::string_view species) {
	for (const Limits &g : gases()) {
		if (g.id == species) {
			return &g;
		}
	}
	return nullptr;
}

// (Stage 1550) the gases a worn mask stops, and the ones it never does (data/breath.json `mask`)
bool mask_stops(std::string_view species) {
	static const std::vector<std::string> stops = [] {
		std::vector<std::string> out;
		const nlohmann::json file = nlohmann::json::parse(breath_data::BREATH_JSON);
		if (file.contains("mask")) {
			for (const auto &g : file.at("mask").at("stops")) {
				out.push_back(g.get<std::string>());
			}
		}
		return out;
	}();
	for (const std::string &g : stops) {
		if (g == species) {
			return true;
		}
	}
	return false;
}

const Law &law() {
	static const Law made = [] {
		const nlohmann::json j = nlohmann::json::parse(breath_data::BREATH_JSON).at("dose");
		return Law{ j.at("empty_s").get<double>(), j.at("recover_s").get<double>(), j.at("warn_share").get<double>(),
			j.at("danger_share").get<double>(), j.at("said_band").get<double>() };
	}();
	return made;
}

double harm_rate(const Limits &g, double ppm) {
	if (!(g.idlh_ppm > g.stel_ppm) || !(law().empty_s > 0.0) || !(ppm > g.stel_ppm)) {
		return 0.0; // (under its short-term limit, or limits that say nothing: nothing)
	}
	return (ppm - g.stel_ppm) / (g.idlh_ppm - g.stel_ppm) / law().empty_s;
}

double room_share(const Limits &g, double ppm) {
	return g.rel_ppm > 0.0 ? ppm / g.rel_ppm : 0.0;
}

double lungs_rate(double harm, double share) {
	if (harm > 0.0) {
		return harm;
	}
	// (nothing over a short-term limit) under the long-term limits it fills again, as one person's lungs do, however
	// many gases are under them; at or over them it stands where it is
	return share < 1.0 && law().recover_s > 0.0 ? -1.0 / law().recover_s : 0.0;
}

} // namespace lab::breath
