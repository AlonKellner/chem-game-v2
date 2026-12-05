// The author mode's inspector (Stage 227, GAME_SPEC §13.11; §18 D14; the redesign's T-ED-4, its second part): a bench
// item's label, temperature and contents edited in the readout, each edit the file's, opened again; and a vessel
// that holds no more than its volume.
#include "lab/lab.hpp"

#include <doctest/doctest.h>

#include <nlohmann/json.hpp>

#include <memory>
#include <string>

namespace {

using nlohmann::json;

json beaker_bench(double water_g) {
	return json{ { "format", "chem-bench/2" }, { "grid", { 56, 30 } }, { "room", { { "celsius", 20 }, { "air_mol", 1000 } } },
		{ "items", json::array({ { { "id", "b" }, { "kind", "vessel" }, { "glassware", "beaker" }, { "volume_ml", 50 }, { "wall", "glass" }, { "wall_g", 30 }, { "at", { 20, 18 } },
				{ "contents", { { "water", { { "g", water_g } } } } } } }) } };
}

} // namespace

TEST_CASE("inspector: a vessel holds no more than its volume: a bench that overfills one is refused by name (Stage 227)") {
	std::string why;
	CHECK(lab::Lab::open(beaker_bench(40).dump(), why) != nullptr);
	CHECK(lab::Lab::open(beaker_bench(500).dump(), why) == nullptr);
	CHECK(why == "the bench cannot be built: the rigid cell \"b\" holds 501 mL of solids and liquids: more than its 75 mL"); // (a 50 mL beaker, 75 mL to its brim)
	// a range's high end is what is rolled at most: a bench is refused where its roll overfills, not before
	json ranged = beaker_bench(40);
	ranged["items"][0]["contents"]["water"]["g"] = json::array({ 30, 45 });
	CHECK(lab::Lab::open(ranged.dump(), why) != nullptr);
}
