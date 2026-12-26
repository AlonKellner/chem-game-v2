// A water bath warming many test tubes (Stage 1461, docs/TDD_1461_LARGE_NETWORKS.md)
#include <doctest/doctest.h>

#include "lab/lab.hpp"

#include <memory>
#include <string>

namespace {

// a 2 L beaker of 1.5 kg of water at 80 C with `tubes` test tubes of 8 g of water at 20 C standing in it: the last tube's
// temperature after five minutes, C
double tube_after_five_minutes(int tubes) {
	std::string bench = R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "bath", "kind": "vessel", "glassware": "beaker", "volume_ml": 2000, "wall": "glass", "wall_g": 400, "at": [30, 18], "celsius": 80, "contents": {"water": {"g": 1500}}})";
	for (int i = 0; i < tubes; ++i) {
		bench += R"(, {"id": "t)" + std::to_string(i) + R"(", "kind": "vessel", "glassware": "test_tube", "volume_ml": 18, "wall": "glass", "wall_g": 25, "at": [)" + std::to_string(1 + 2 * i) +
				R"(, 2], "celsius": 20, "contents": {"water": {"g": 8}}})";
	}
	bench += "]}";
	std::string why;
	auto l = lab::Lab::open(bench, why);
	REQUIRE_MESSAGE(l != nullptr, why);
	for (int i = 0; i < tubes; ++i) {
		REQUIRE_MESSAGE(l->command(R"({"do": "stand", "item": "t)" + std::to_string(i) + R"(", "in": "bath", "at_mm": 5})", why), why);
	}
	REQUIRE_MESSAGE(l->command(R"({"do": "wait", "seconds": 300})", why), why);
	REQUIRE(!l->failed());
	double celsius = 0.0;
	for (const lab::ItemView &i : l->view().items) {
		if (i.id == "t" + std::to_string(tubes - 1)) {
			celsius = i.celsius;
		}
	}
	return celsius;
}

} // namespace

TEST_CASE("a water bath warms sixteen test tubes as it warms fifteen: its cells, over 64, conduct (Stage 1461)") {
	// Critic's bench (the review's C-12). Fifteen tubes came to 71.3 C in five minutes; sixteen stood at 20.0 C, the
	// bath's 64 cells passed and none of them conducting. Each tube more takes the bath some 0.4 K further down
	// (fourteen: 71.7 C), so sixteen are held within 1 K of fifteen
	const double fifteen = tube_after_five_minutes(15), sixteen = tube_after_five_minutes(16);
	MESSAGE("after five minutes in the bath: fifteen tubes at " << fifteen << " C, sixteen at " << sixteen << " C");
	CHECK(fifteen > 60.0);
	CHECK(sixteen == doctest::Approx(fifteen).epsilon(1.0 / fifteen));
}
