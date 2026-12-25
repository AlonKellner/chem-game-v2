// A level as a challenge (Stage 236, GAME_SPEC §13.12)
#include "lab/level.hpp"

#include "lab/sha256.hpp"
#include "lab/tables.hpp"

#include "chemdata/model.hpp"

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

std::string level_model_warning(std::string_view bench_json, const chemdata::ModelName &on) {
	using nlohmann::json;
	const json bench = json::parse(bench_json, nullptr, false);
	chemdata::ModelName made{ on.engine, std::string(chemdata::OFFICIAL_ID), std::string(), std::string() };
	if (bench.is_object() && bench.contains("model") && bench.at("model").is_object()) {
		const json &m = bench.at("model");
		made.id = m.value("id", made.id);
		made.version = m.value("version", std::string());
		made.hash = m.value("hash", std::string());
	}
	const bool one = !made.hash.empty() ? made.hash == on.hash : made.id == on.id && (made.version.empty() || made.version == on.version);
	if (one) {
		return std::string();
	}
	return "The level was made on " + (made.version.empty() ? made.id + " (any version)" : model_words(made)) + "; it opened on " + model_words(on) + ": readings may differ.";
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
