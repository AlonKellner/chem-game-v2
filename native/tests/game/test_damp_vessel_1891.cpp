// Stage 1891 (GAME_SPEC §7, a vessel's mouth; docs/TDD_1891_A_DAMP_VESSEL.md): a vessel's gas is held at its liquid's
// saturation as far as the liquid covers its floor
#include "lab/conditions.hpp"
#include "lab/lab.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <string>

namespace {

struct Cooled {
	double celsius, water_g;
};

// copper_cycle's beaker, emptied at 82.8 C with `more` in it, `seconds` later
Cooled cooled(const std::string &more, double seconds) {
	std::string why;
	auto l = lab::Lab::open(R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20}, "items": [
		{"id": "beaker", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "celsius": 82.8, "at": [12, 7], "contents": {)" + more + "}}]}", why);
	REQUIRE_MESSAGE(l != nullptr, why);
	REQUIRE_MESSAGE(l->command(R"({"do": "wait", "seconds": )" + std::to_string(seconds) + "}", why), why);
	CHECK(l->view().conserved);
	for (const lab::ItemView &v : l->view().items) {
		if (v.id == "beaker") {
			return { v.celsius, lab::grams(v, "water") };
		}
	}
	FAIL("no beaker");
	return {};
}

} // namespace

TEST_CASE("damp vessel: under a microgram of water leaves a steamy beaker cooling as a dry one (Stage 1891)") {
	// a trace of sulfuric acid holds a trace of water against the warm air, as copper_cycle's rinsed beaker's salt does
	const std::string steam = R"("nitrogen": {"g": 0.05}, "oxygen": {"g": 0.015}, "steam": {"g": 0.1027})", trace = R"(, "sulfuric_acid_aq": {"mol": 1e-8}, "water": {"g": 6e-7})";
	const Cooled dry = cooled(steam, 300.0), damp = cooled(steam + trace, 300.0);
	MESSAGE("after 300 s: dry " << dry.celsius << " C, damp " << damp.celsius << " C over " << damp.water_g << " g");
	CHECK(damp.water_g > 0.0);
	CHECK(damp.water_g < 2e-6);
	CHECK(std::abs(damp.celsius - dry.celsius) < 0.1);
}
