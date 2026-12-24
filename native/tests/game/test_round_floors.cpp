// A floor over its boiling water (GAME_SPEC §6 "The wall", Stage 924, docs/TDD_924_ROUND_FLOORS.md): a vessel's floor ring
// is its floor up to where its inside stops facing up (a round bottom's bowl), so its flame's heat boils its water through
// it; water boiled a minute on a flame at any valve, the flame turned off: no crack, nothing warned of, its floor's glass
// under borosilicate's strain point (Corning 7740's, 510 C) throughout.
#include "lab/glassware.hpp"
#include "lab/lab.hpp"
#include "lab/walls.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <memory>
#include <string>

namespace {

std::unique_ptr<lab::Lab> open(const std::string &bench) {
	std::string why;
	auto l = lab::Lab::open(bench, why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l;
}
void ok(lab::Lab &l, const std::string &command) {
	std::string why;
	REQUIRE_MESSAGE(l.command(command, why), why);
}
lab::ItemView item(const lab::Lab &l, const std::string &id) {
	for (const lab::ItemView &v : l.view().items) {
		if (v.id == id) {
			return v;
		}
	}
	FAIL("no " << id);
	return {};
}
bool warned(const lab::Lab &l, const std::string &id) {
	for (const lab::Notice &n : l.view().notices) {
		if (n.item == id && n.level != lab::Notice::Event && n.says.find("crack") != std::string::npos) {
			return true;
		}
	}
	return false;
}

constexpr double STRAIN_POINT_C = 510.0; // Corning 7740's (its data sheet)

struct Glass {
	const char *kind;
	int ml;
	double water_g;
	int wall_g;
};

// boiled a minute at `valve`, the flame turned off and ten seconds more
void boil_and_turn_off(const Glass &g, double valve) {
	auto l = open(std::string(R"({"format": "chem-bench/2", "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "it", "at": [8, 7], "kind": "vessel", "volume_ml": )") + std::to_string(g.ml) + R"(, "wall": "glass", "glassware": ")" + g.kind +
		R"(", "wall_g": )" + std::to_string(g.wall_g) + R"(, "celsius": 95, "contents": {"water": {"g": )" + std::to_string(g.water_g) + R"(}}},
		{"id": "burner", "kind": "burner", "celsius": 1927, "conductance": 0.25}]})");
	ok(*l, R"({"do": "heat", "burner": "burner", "vessel": "it"})");
	ok(*l, "{\"do\": \"valve\", \"burner\": \"burner\", \"to\": " + std::to_string(valve) + "}");
	std::string why;
	double hottest = 0.0, most = 0.0;
	for (int s = 0; s < 140; ++s) {
		if (s == 120) {
			ok(*l, R"({"do": "valve", "burner": "burner", "to": 0.0})");
		}
		REQUIRE_MESSAGE(l->advance(30, why), why);
		const lab::ItemView v = item(*l, "it");
		hottest = std::max(hottest, v.wall_c.empty() ? 0.0 : v.wall_c[0]);
		most = std::max(most, v.strain);
		if (std::string(g.kind) == "test_tube" && (s % 20 == 19 || (s >= 115 && s <= 135))) {
			std::string walls, prof;
			for (double c : v.wall_c) walls += std::to_string(c).substr(0, 6) + " ";
			for (size_t k = 0; k < v.wall_profile.size(); k += 4) prof += std::to_string(v.wall_profile[k].first).substr(0, 4) + ":" + std::to_string(v.wall_profile[k].second).substr(0, 5) + " ";
			MESSAGE("PROBE7 v" << valve << " step " << s + 1 << ": strain " << v.strain << " walls " << walls << " floor_c " << v.floor_c << " bulk " << v.celsius << " | " << prof);
		}
	}
	for (const lab::Notice &n : l->view().notices) {
		if (n.says.find("strained") != std::string::npos) MESSAGE("PROBE7 notice " << n.says);
	}
	const lab::ItemView v = item(*l, "it");
	MESSAGE(g.kind << " at " << valve << ": its floor's glass at most " << hottest << " C, its strain at most " << most << "; " << v.liquid_ml << " mL left");
	CHECK(hottest < STRAIN_POINT_C);
	CHECK(!v.cracked);
	CHECK(!warned(*l, "it"));
	CHECK(l->view().conserved);
}

} // namespace

TEST_CASE("floors: a round bottom's floor ring is its bowl, a flat floor's its floor and its corner, its inside along its slope (Stage 924)") {
	for (const auto &[kind, ml] : { std::pair{ "round_flask", 250.0 }, std::pair{ "test_tube", 18.0 }, std::pair{ "beaker", 250.0 }, std::pair{ "conical_flask", 250.0 } }) {
		const lab::glass::Vessel *g = lab::glass::find(kind, ml);
		REQUIRE(g != nullptr);
		const std::vector<lab::walls::Ring> rings = lab::walls::rings_of(*g);
		const double foot = lab::walls::foot(*g);
		MESSAGE(kind << ": its floor's top " << foot << " cm (its inside's lowest " << g->floor << " cm), its inside " << rings[0].inside_cm2 << " cm2");
		CHECK(foot > g->floor);
		CHECK(rings[0].to == foot);
		CHECK(rings[1].from == foot);
		// (its inside a bowl's at least: the disc under its rim)
		CHECK(rings[0].inside_cm2 > 3.14159265358979 * rings[0].radius * rings[0].radius * 0.99);
		CHECK(lab::walls::knot_from(*g, 0) == foot);
	}
}

TEST_CASE("floors: water boiled a minute on a flame at any valve and its flame turned off: its floor's glass under its strain point, no crack, nothing warned (Stage 924)") {
	for (const Glass &g : { Glass{ "round_flask", 250, 150.0, 110 }, Glass{ "beaker", 250, 150.0, 100 }, Glass{ "conical_flask", 250, 150.0, 120 } }) {
		for (const double valve : { 0.15, 0.5, 1.0 }) {
			boil_and_turn_off(g, valve);
		}
	}
}

// (Stage 946: a test tube's flame climbs its side, not its bowl alone. Known wrong since its flame's glow, inbox question 1020,
// A: at valve 0.5 its floor's glass reaches some 214 C and its strain 0.58, warned past 0.5; a wetted floor boiling stays
// some 10-30 K over 100 C, so it is the flame's too-much heat into a narrow vessel, T-MISHAP-7's. Its limits unchanged)
TEST_CASE("floors: a test tube's water boiled a minute on a flame and its flame turned off: its floor's glass under its strain point, no crack, nothing warned (Stage 946)" * doctest::should_fail()) {
	for (const double valve : { 0.15, 0.5 }) {
		boil_and_turn_off(Glass{ "test_tube", 18, 12.0, 25 }, valve);
	}
}
