// Sal ammoniac on a burner (Stage 1364, docs/TDD_1364_SAL_AMMONIAC_HEATED.md): Playtest's case, on its own bench
#include <doctest/doctest.h>

#include "lab/lab.hpp"

#include <memory>
#include <string>

TEST_CASE("sal ammoniac: a gram of it with table salt in a beaker over a burner is gone in three minutes, the table salt left whole (Stage 1364)") {
	// Playtest: 546 C, and every grain of it still there. Smith and Calvert have it at an atmosphere at 337.8 C. The limits,
	// written before the first run: under 1 mg left of 1000 (its puzzle asks for 20 at most), the salt whole to 1 mg
	std::string why;
	auto l = lab::Lab::open(R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20}, "items": [
		{"id": "powder", "kind": "vessel", "glassware": "beaker", "volume_ml": 50, "wall": "glass", "wall_g": 40, "at": [4, 23], "contents": {"sodium_chloride": {"g": 3, "particles": 1000000}, "ammonium_chloride": {"g": 1, "particles": 1000000}}},
		{"id": "burner", "kind": "burner", "celsius": 1927, "conductance": 0.25, "at": [32, 22]}]})", why);
	REQUIRE_MESSAGE(l != nullptr, why);
	l->set_checking(true);
	const auto must = [&](const std::string &c) {
		REQUIRE_MESSAGE(l->command(c, why), c << ": " << why);
	};
	const auto grams = [&](const std::string &species) {
		for (const lab::ItemView &v : l->view().items) {
			if (v.id == "powder") {
				for (const lab::SubstanceView &s : v.contents) {
					if (s.species == species) {
						return s.g;
					}
				}
			}
		}
		return 0.0;
	};
	must(R"({"do": "heat", "burner": "burner", "vessel": "powder"})");
	must(R"({"do": "valve", "burner": "burner", "to": 0.85})");
	double gone_at = -1.0;
	for (int s = 10; s <= 180; s += 10) {
		must(R"({"do": "wait", "seconds": 10})");
		if (gone_at < 0.0 && grams("ammonium_chloride") < 1e-3) {
			gone_at = s;
		}
	}
	MESSAGE("sal ammoniac under a milligram at " << gone_at << " s; left " << grams("ammonium_chloride") * 1e3 << " mg, table salt " << grams("sodium_chloride") << " g");
	CHECK(grams("ammonium_chloride") < 1e-3);
	CHECK(grams("sodium_chloride") > 2.999);
}
