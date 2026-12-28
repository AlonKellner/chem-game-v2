// A hydrate dissolving under water, frame by frame (Stage 1456, docs/TDD_1456_SATURATION_SEARCH.md)
#include <doctest/doctest.h>

#include "lab/conditions.hpp"
#include "lab/lab.hpp"

#include <algorithm>
#include <memory>
#include <string>

TEST_CASE("smooth: Epsom salt under warm water dissolves at its film's pace, no frame taking a twelve-hundredth of it nor a twentieth of a kelvin (SM1) (Stage 1456)") {
	// Critic's bench (the review's C-11): 60 g of magnesium sulfate heptahydrate in 2000 grains under 50 g of water in a
	// room at 55 C. It dissolved at 0.06 g/s for 7 s, stood for 2 s, then 59 g went inside half a second and the liquid
	// fell from 54.8 to 38.9 C in it. Unstirred grains of 3 mm give up some 0.3 g/s between them (Sh 2, D 1e-9 m2/s, a
	// gap of 3 mol/L over 0.06 m2): a frame's sixtieth of a second takes 0.005 g. Held to 0.05 g a frame (ten times
	// that) and 0.05 K a frame (60 g at once is 16 K), for 20 s
	std::string why;
	auto l = lab::Lab::open(R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 55, "air_mol": 1000, "humidity_pct": 90}, "items": [
		{"id": "b", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100, "at": [23, 23],
			"contents": {"water": {"g": 50}, "magnesium_sulfate_heptahydrate": {"g": 60, "particles": 2000}}}]})", why);
	REQUIRE_MESSAGE(l != nullptr, why);
	const auto read = [&](double &solid, double &celsius) {
		for (const lab::ItemView &i : l->view().items) {
			if (i.id == "b") {
				solid = lab::grams(i, "magnesium_sulfate_heptahydrate");
				celsius = i.celsius;
			}
		}
	};
	double solid = 0.0, celsius = 0.0, most_solid = 0.0, most_kelvin = 0.0;
	read(solid, celsius);
	REQUIRE(solid == doctest::Approx(60.0).epsilon(1e-3));
	for (int frame = 0; frame < 20 * 60; ++frame) {
		REQUIRE_MESSAGE(l->advance(1, why), why);
		double now = 0.0, at = 0.0;
		read(now, at);
		most_solid = std::max(most_solid, solid - now);
		most_kelvin = std::max(most_kelvin, std::abs(celsius - at));
		solid = now;
		celsius = at;
	}
	REQUIRE(!l->failed());
	MESSAGE("after 20 s " << solid << " g of the 60 are left at " << celsius << " C; the most a frame took: " << most_solid << " g, " << most_kelvin << " K");
	CHECK(most_solid < 0.05);
	CHECK(most_kelvin < 0.05);
	CHECK(solid < 60.0); // it does dissolve
}
