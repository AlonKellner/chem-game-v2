// (Stage 1667, PROBE; removed before the stage lands) the roads a player takes to "the chalk gone" in puzzle 4, run on the runner.
#include "lab/lab.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <memory>
#include <sstream>
#include <string>

namespace {
std::string state(const lab::Lab &l) {
	std::ostringstream o;
	for (const auto &g : l.view().goals) {
		o << g.id << (g.met ? "=MET " : "=no ");
	}
	for (const auto &i : l.view().items) {
		o << "| " << i.id << " chalk " << lab::grams(i, "calcium_carbonate") << " g, water " << lab::grams(i, "water") << " g";
	}
	return o.str();
}
void run(lab::Lab &l, const nlohmann::json &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c.dump(), why), c.dump() << ": " << why);
}
nlohmann::json pour(const char *a, const char *b) {
	return nlohmann::json{ { "do", "pour" }, { "from", a }, { "to", b }, { "all", true } };
}
nlohmann::json wait_s(double s) {
	return nlohmann::json{ { "do", "wait" }, { "seconds", s } };
}
} // namespace

TEST_CASE("PROBE no_room roads") {
	std::ostringstream out;
	const auto road = [&](const char *name, const std::vector<nlohmann::json> &steps) {
		std::string why;
		auto l = lab::Lab::open(pupil::read("data/puzzles/no_room.json"), why);
		REQUIRE_MESSAGE(l != nullptr, why);
		for (const auto &s : steps) {
			run(*l, s);
		}
		out << "\n" << name << ": " << state(*l);
	};
	road("A acid onto the full cup", { pour("acid", "cup_a"), wait_s(600) });
	road("B chalk tipped into the acid", { nlohmann::json{ { "do", "tip" }, { "from", "cup_a" }, { "to", "acid" }, { "species", "calcium_carbonate" }, { "all", true } }, wait_s(600) });
	road("C water off, acid on (the walk)", { pour("cup_a", "cup_b"), pour("acid", "cup_a"), wait_s(600) });
	road("E water off, the chalk poured into the acid", { pour("cup_a", "cup_b"), pour("cup_a", "acid"), wait_s(600) });
	CHECK_MESSAGE(false, out.str());
}
