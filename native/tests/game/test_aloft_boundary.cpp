// An outlet's air cell after a command's transfers (GAME_SPEC §4.3; Stage 1279, docs/TDD_1279_AIR_AT_THE_BOUNDARY.md):
// the world's topology changes at a step's boundary only, and a command's transfers are already the next step's, so a
// vessel that has no air cell yet lets nothing leave in that step; its cell is made at the next step's boundary.
#include <doctest/doctest.h>

#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "chem/error.hpp"
#include "lab/lab.hpp"

namespace {

using nlohmann::json;

// puzzle 10's bench (Stage 1253, data/puzzles/wrong_kept.json), its goals left out: a funnel with paper over a flask
const char *const BENCH = R"BENCH({"format": "chem-bench/2", "note": "Puzzle 10 (Stage 1253) as Flow found the fault on it (Stage 1279)", "grid": [56, 30], "room": {"celsius": 20}, "items": [{"id": "jar_1", "kind": "vessel", "glassware": "beaker", "volume_ml": 50, "wall": "glass", "wall_g": 40, "at": [4, 23], "label": "powder 1", "contents": {"sodium_chloride": {"g": 3, "particles": 1000000}, "iodine": {"g": 0.2, "particles": 1000000}}}, {"id": "jar_2", "kind": "vessel", "glassware": "beaker", "volume_ml": 50, "wall": "glass", "wall_g": 40, "at": [8, 23], "label": "powder 2", "contents": {"sodium_chloride": {"g": 3, "particles": 1000000}, "iodine": {"g": 0.2, "particles": 1000000}}}, {"id": "water", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [14, 22], "label": "water", "contents": {"water": {"g": 50}}}, {"id": "oil", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [22, 22], "label": "oil", "contents": {"cyclohexane": {"g": 40}}}, {"id": "funnel", "kind": "vessel", "glassware": "filter_funnel", "volume_ml": 100, "wall": "glass", "wall_g": 40, "at": [30, 15], "label": "funnel with paper"}, {"id": "flask", "kind": "vessel", "glassware": "conical_flask", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [32, 22], "label": "flask"}]})BENCH";

} // namespace

TEST_CASE("an outlet's air cell after a command's transfers: a funnel on a flask, two tips into stirred oil, a wait: the world refuses nothing (Stage 1279)") {
	std::vector<std::string> reported;
	chem::set_error_sink([&](const char *message) { reported.emplace_back(message); });
	std::string why;
	auto l = lab::Lab::open(BENCH, why);
	REQUIRE_MESSAGE(l != nullptr, why);
	for (const json &c : { json{ { "do", "attach" }, { "item", "funnel" }, { "to", "flask" } }, json{ { "do", "stir" }, { "vessel", "oil" }, { "on", true } },
				 json{ { "do", "tip" }, { "species", "sodium_chloride" }, { "from", "jar_1" }, { "to", "oil" }, { "all", true } },
				 json{ { "do", "tip" }, { "species", "iodine" }, { "from", "jar_1" }, { "to", "oil" }, { "all", true } }, json{ { "do", "wait" }, { "seconds", 600 } } }) {
		REQUIRE_MESSAGE(l->command(c.dump(), why), c.dump() << ": " << why);
	}
	chem::set_error_sink(nullptr);
	CHECK_MESSAGE(reported.empty(), (reported.empty() ? std::string() : reported.front()));
}
