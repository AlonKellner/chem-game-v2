// A lump's volume by the water it raises (Stage 1168, T-PUZ-9): what a player reads on a measuring cylinder.
#include "lab/lab.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <cmath>
#include <string>

using nlohmann::json;

TEST_CASE("lump: a metal lump tipped into a measuring cylinder raises its reading by the lump's own volume (Stage 1168)") {
	const struct {
		const char *metal;
		double g, g_cm3; // CRC densities at 20 to 25 C
	} rows[] = { { "aluminium", 27.0, 2.70 }, { "iron", 78.7, 7.87 }, { "lead", 113.4, 11.34 } }; // 10 mL of each
	for (const auto &r : rows) {
		const json bench{ { "format", "chem-bench/2" }, { "grid", { 40, 15 } }, { "room", { { "celsius", 20 }, { "air_mol", 1000 } } },
			{ "items",
					{ { { "id", "dish" }, { "kind", "vessel" }, { "glassware", "beaker" }, { "volume_ml", 50 }, { "wall", "glass" }, { "wall_g", 30 }, { "at", { 4, 7 } }, { "contents", { { r.metal, { { "g", r.g }, { "particles", 1 } } } } } },
							{ { "id", "cylinder" }, { "kind", "vessel" }, { "glassware", "measuring_cylinder" }, { "volume_ml", 100 }, { "wall", "glass" }, { "wall_g", 100 }, { "at", { 14, 7 } }, { "contents", { { "water", { { "g", 50 } } } } } } } } };
		std::string why;
		auto l = lab::Lab::open(bench.dump(), why);
		REQUIRE_MESSAGE(l != nullptr, why);
		REQUIRE(l->view().items.at(1).read_ml.has_value());
		const double before = *l->view().items.at(1).read_ml;
		REQUIRE_MESSAGE(l->command(json{ { "do", "tip" }, { "species", r.metal }, { "from", "dish" }, { "to", "cylinder" }, { "all", true } }.dump(), why), why);
		REQUIRE_MESSAGE(l->command(R"({"do": "wait", "seconds": 5})", why), why);
		const double after = *l->view().items.at(1).read_ml;
		MESSAGE(std::string(r.metal) << ": " << before << " to " << after << " mL");
		CHECK(std::fabs(after - before - r.g / r.g_cm3) < 0.5); // the cylinder's tolerance
	}
}
