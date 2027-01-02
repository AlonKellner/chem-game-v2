// (Stage 1932, docs/TDD_1932_CALCIUM_CHLORIDE_DRIES.md) a solution of calcium chloride boiled dry over a burner ends as the white dry salt, as reported
// (reported:1798852285: it stayed the tetrahydrate at 636 C), and cooled in the room it is dry still.
#include "lab/conditions.hpp"
#include "lab/lab.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <memory>
#include <string>

namespace {

double grams_in(const lab::Lab &l, const char *species) {
	for (const lab::ItemView &v : l.view().items) {
		if (v.id == "dish") {
			return lab::grams(v, species);
		}
	}
	FAIL("no dish");
	return 0.0;
}

} // namespace

TEST_CASE("calcium chloride boiled dry: 0.01 mol in 40 g of water over half a flame ends as 1.11 g of the dry salt (Stage 1932)") {
	const std::string bench = R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20}, "items": [
		{"id": "dish", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "fused_silica", "wall_g": 80, "at": [27, 22], "contents": {"water": {"g": 40}, "calcium_chloride_aq": {"mol": 0.01}}},
		{"id": "burner", "kind": "burner", "celsius": 1927, "conductance": 0.25, "at": [33, 26]}]})";
	std::string why;
	auto l = lab::Lab::open(bench, why);
	REQUIRE_MESSAGE(l != nullptr, why);
	const auto must = [&](const nlohmann::json &c) { REQUIRE_MESSAGE(l->command(c.dump(), why), c.dump() << ": " << why); };
	const auto told = [&](const std::string &when) {
		double celsius = 0.0;
		for (const lab::ItemView &v : l->view().items) {
			celsius = v.id == "dish" ? v.celsius : celsius;
		}
		MESSAGE(when << ": " << celsius << " C, water " << grams_in(*l, "water") << " g, 6: " << grams_in(*l, "calcium_chloride_hexahydrate") << ", 4: " << grams_in(*l, "calcium_chloride_tetrahydrate") << ", 2: "
					 << grams_in(*l, "calcium_chloride_dihydrate") << ", 1: " << grams_in(*l, "calcium_chloride_monohydrate") << ", dry: " << grams_in(*l, "calcium_chloride"));
	};
	must({ { "do", "heat" }, { "burner", "burner" }, { "vessel", "dish" } });
	must({ { "do", "valve" }, { "burner", "burner" }, { "to", 0.5 } });
	for (int minute = 1; minute <= 25; ++minute) {
		must({ { "do", "wait" }, { "seconds", 60 } });
		told(std::to_string(minute) + " min");
	}
	CHECK(grams_in(*l, "calcium_chloride") == doctest::Approx(1.1098).epsilon(0.01));
	CHECK(grams_in(*l, "calcium_chloride_tetrahydrate") < 0.001);
	CHECK(grams_in(*l, "calcium_chloride_hexahydrate") < 0.001);
	CHECK(grams_in(*l, "water") < 0.001);
	must({ { "do", "valve" }, { "burner", "burner" }, { "to", 0 } });
	must({ { "do", "wait" }, { "seconds", 1200 } });
	told("20 min cooling");
	CHECK(grams_in(*l, "water") < 0.01);
}
