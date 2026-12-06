// A level as a challenge (Stage 236, GAME_SPEC §13.12)
#include "lab/level.hpp"

#include "lab/sha256.hpp"

#include <nlohmann/json.hpp>

namespace lab {

std::string level_sha256(std::string_view bench_json, std::string_view tutorial_json) {
	using nlohmann::json;
	const json bench = json::parse(bench_json, nullptr, false);
	const json tutorial = tutorial_json.empty() ? json(nullptr) : json::parse(tutorial_json, nullptr, false);
	if (bench.is_discarded() || tutorial.is_discarded()) {
		return {};
	}
	const std::string text = "chem-level/1\n" + json{ { "bench", bench }, { "tutorial", tutorial } }.dump();
	Sha256 h;
	h.update(text.data(), text.size());
	return h.hex();
}

std::string LevelView::said() const {
	std::string out;
	switch (standing) {
	case LevelStanding::Free:
		return "the free lab";
	case LevelStanding::Published:
		out = "the published challenge";
		break;
	case LevelStanding::Yours:
		out = "your level";
		break;
	case LevelStanding::Copy:
		out = "an edited copy of " + of;
		break;
	case LevelStanding::Version:
		out = "another version of " + of;
		break;
	case LevelStanding::Unknown:
		out = "a level you do not have";
		break;
	}
	if (!recorded.empty() && recorded != sha256) {
		out += " (its files were changed after it was recorded)";
	}
	return out;
}

} // namespace lab
