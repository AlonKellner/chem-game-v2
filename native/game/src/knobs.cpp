// The physics knobs' catalogue (GAME_SPEC §13.19, Stages 269-271): lab/knobs.hpp.
#include "lab/knobs.hpp"

#include "lab/knobs_data.hpp"

namespace lab::knobs {

const std::vector<Def> &catalogue() {
	static const std::vector<Def> made = [] {
		std::vector<Def> out;
		const nlohmann::json file = nlohmann::json::parse(knobs_data::KNOBS_JSON); // (kept: a range over a temporary's member dangles)
		for (const nlohmann::json &e : file.at("knobs")) {
			out.push_back(Def{ e.at("id").get<std::string>(), e.at("code").get<std::string>(), e.at("kind").get<std::string>(), e.at("when").get<std::string>(),
				e.at("acts_on").get<std::string>(), e.at("label").get<std::string>(), e.at("off").get<std::string>() });
		}
		return out;
	}();
	return made;
}

const Def *find(std::string_view id) {
	for (const Def &d : catalogue()) {
		if (d.id == id) {
			return &d;
		}
	}
	return nullptr;
}

const std::vector<Preset> &presets() {
	static const std::vector<Preset> made = [] {
		std::vector<Preset> out;
		const nlohmann::json file = nlohmann::json::parse(knobs_data::KNOBS_JSON);
		if (file.contains("presets")) {
			for (const nlohmann::json &e : file.at("presets")) {
				out.push_back(Preset{ e.at("id").get<std::string>(), e.at("label").get<std::string>(), e.at("for").get<std::string>(), e.value("note", std::string()),
					e.at("off").get<std::vector<std::string>>() });
			}
		}
		return out;
	}();
	return made;
}

const Preset *find_preset(std::string_view id) {
	for (const Preset &p : presets()) {
		if (p.id == id) {
			return &p;
		}
	}
	return nullptr;
}

std::string group_of(const Def &d) {
	const char letter = d.code.empty() ? '\0' : d.code.front();
	return letter == 'H' ? "heat" : letter == 'K' ? "kinetics" : letter == 'M' ? "mixing" : letter == 'W' ? "mechanics" : letter == 'S' || letter == 'V' ? "model"
		: letter == 'I' ? "readings" : ""; // (Stage 405)
}

bool is_model(const Def &d) {
	return d.kind == "model" || d.acts_on == "world"; // (Stage 386: K1's, the world's lists)
}

bool is_model(std::string_view id) {
	const Def *d = find(id);
	return d != nullptr && is_model(*d);
}

bool read(const nlohmann::json &j, Settings &out, std::string &why) {
	if (!j.is_object()) {
		why = "knobs are {\"id\": true or false, ...} (data/knobs.json's ids)";
		return false;
	}
	for (const auto &[id, on] : j.items()) {
		if (find(id) == nullptr) {
			why = "no knob \"" + id + "\" (data/knobs.json)";
			return false;
		}
		if (!on.is_boolean()) {
			why = "the knob \"" + id + "\" is true or false";
			return false;
		}
		out[id] = on.get<bool>();
	}
	return true;
}

nlohmann::json to_json(const Settings &s) {
	nlohmann::json out = nlohmann::json::object();
	for (const auto &[id, on] : s) {
		out[id] = on;
	}
	return out;
}

} // namespace lab::knobs
