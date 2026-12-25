// The hood and the room's vent (GAME_SPEC §13.25, Stage 1280): lab/hood.hpp.
#include "lab/hood.hpp"

#include "lab/hood_data.hpp"

#include <nlohmann/json.hpp>

namespace lab::hood {

const Room &room() {
	static const Room made = [] {
		const nlohmann::json j = nlohmann::json::parse(hood_data::HOOD_JSON).at("room");
		return Room{ j.at("changes_per_h").get<double>(), j.at("changes_per_h_least").get<double>(), j.at("changes_per_h_most").get<double>() };
	}();
	return made;
}

const Face &face() {
	static const Face made = [] {
		const nlohmann::json j = nlohmann::json::parse(hood_data::HOOD_JSON).at("hood");
		return Face{ j.at("face_m_s").get<double>(), j.at("face_m_s_least").get<double>(), j.at("face_m_s_most").get<double>(),
			j.at("space_per_person_m").get<double>(), j.at("face_h_m").get<double>() };
	}();
	return made;
}

double vent_share_rate() {
	return room().changes_per_h / 3600.0; // (its whole air, that many times an hour)
}

double drawn_m3_s(double face_w_m, double face_h_m) {
	if (!(face_w_m > 0.0) || !(face_h_m > 0.0)) {
		return 0.0; // (no opening: nothing drawn, rather than everything)
	}
	return face_w_m * face_h_m * face().m_s;
}

} // namespace lab::hood
