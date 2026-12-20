// What each thing in the supplies cabinet is (GAME_SPEC §13.1 Supplies, Stage 246): lab/about.hpp.
#include "lab/about.hpp"

#include "lab/about_data.hpp"

#include <nlohmann/json.hpp>

#include <map>

namespace lab::about {

namespace {

const std::map<std::string, std::string, std::less<>> &texts() {
	static const std::map<std::string, std::string, std::less<>> made = [] {
		std::map<std::string, std::string, std::less<>> out;
		const nlohmann::json file = nlohmann::json::parse(about_data::ABOUT_JSON); // (kept: a range over a temporary's member dangles)
		for (const nlohmann::json &e : file.at("about")) {
			out[e.at("of").get<std::string>()] = e.at("text").get<std::string>();
		}
		return out;
	}();
	return made;
}

} // namespace

std::string key_of(const ItemView &item) {
	if (item.kind == "vessel" && item.condenser) {
		return "kind:condenser";
	}
	if (item.kind == "vessel" && !item.glassware.empty()) {
		return "glassware:" + item.glassware;
	}
	if (item.kind == "burner" && !item.lamp.empty()) {
		return "kind:lamp";
	}
	if (item.kind == "burner" && item.safety) { // (Stage 608)
		return "kind:safety_burner";
	}
	if (item.kind == "burner" && item.make == "cartridge") { // (Stage 565)
		return "kind:cartridge_burner";
	}
	if (item.kind == "burner" && item.make == "meker") { // (Stage 595)
		return "kind:meker_burner";
	}
	return "kind:" + item.kind;
}

std::string_view of_key(std::string_view key) {
	const auto at = texts().find(key);
	return at == texts().end() ? std::string_view() : std::string_view(at->second);
}

std::string_view of(const ItemView &item) {
	return of_key(key_of(item));
}

} // namespace lab::about
