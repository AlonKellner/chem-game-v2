// A puddle on the floor after a command's transfers (GAME_SPEC §4.3; Stage 1319, docs/TDD_1319_PUDDLE_AT_THE_BOUNDARY.md):
// a cell is made at a step's boundary only, and a command's transfers are already the next step's, so a coat that comes
// to a place on the floor with no puddle yet keeps its run a step; then its puddle is made there.
#include <doctest/doctest.h>

#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "chem/error.hpp"
#include "lab/lab.hpp"

namespace {

using nlohmann::json;

const char *const BENCH = R"BENCH({"format": "chem-bench/2", "note": "a dish over its brim, moved, and powder tipped elsewhere", "grid": [56, 30], "room": {"celsius": 20}, "items": [{"id": "jar", "kind": "vessel", "glassware": "beaker", "volume_ml": 50, "wall": "glass", "wall_g": 40, "at": [4, 23], "contents": {"sodium_chloride": {"g": 3, "particles": 1000000}}}, {"id": "water", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [10, 22], "contents": {"water": {"g": 150}}}, {"id": "other", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [18, 22], "contents": {"water": {"g": 50}}}, {"id": "dish", "kind": "vessel", "glassware": "beaker", "volume_ml": 50, "wall": "glass", "wall_g": 40, "at": [28, 23]}]})BENCH";

double water_ml(const lab::Lab &l) {
	const lab::LabView v = l.view();
	double ml = 0.0;
	for (const lab::ItemView &x : v.items) {
		ml += x.liquid_ml;
	}
	for (const lab::LabView::PuddleView &p : v.puddles) {
		ml += p.made.liquid_ml;
	}
	return ml;
}

} // namespace

TEST_CASE("a puddle after a command's transfers: a dish still running over is moved, powder is tipped elsewhere at once: the world refuses nothing, and its water comes to the floor there (Stage 1319)") {
	std::vector<std::string> reported;
	chem::set_error_sink([&](const char *message) { reported.emplace_back(message); });
	std::string why;
	auto l = lab::Lab::open(BENCH, why);
	REQUIRE_MESSAGE(l != nullptr, why);
	const double before = water_ml(*l);
	for (const json &c : { json{ { "do", "pour" }, { "from", "water" }, { "to", "dish" }, { "ml", 90 } }, json{ { "do", "place" }, { "item", "dish" }, { "at", { 44, 23 } } },
				 json{ { "do", "tip" }, { "species", "sodium_chloride" }, { "from", "jar" }, { "to", "other" }, { "all", true } }, json{ { "do", "wait" }, { "seconds", 60 } } }) {
		const bool done = l->command(c.dump(), why);
		MESSAGE(c.dump() << ": " << l->view().puddles.size() << " puddles, " << reported.size() << " reported");
		REQUIRE_MESSAGE(done, c.dump() << ": " << why);
	}
	chem::set_error_sink(nullptr);
	CHECK_MESSAGE(reported.empty(), (reported.empty() ? std::string() : reported.front()));
	CHECK(l->view().puddles.size() == 2);
	CHECK(water_ml(*l) == doctest::Approx(before).epsilon(0.01)); // (what dried in a minute, and the salt's volume)
}
