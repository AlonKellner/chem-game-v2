// Volumes that mix in the lab (GAME_SPEC §10 "Volumes that mix", §13.19 "Model knobs"; Stage 427,
// docs/TDD_427_VOLUMES_THAT_MIX.md): what a vessel's liquid reads takes the volume of mixing (ethanol and water
// shrink together); "to the mark" stands at the mark over ethanol, its share of the joined volume found with the
// mixing; V4 volume.mixing off, the volumes add again, an open vessel's switch unwarned.
#include "lab/knobs.hpp"
#include "lab/lab.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <memory>
#include <string>

namespace {

using nlohmann::json;

std::unique_ptr<lab::Lab> open(const std::string &text) {
	std::string why;
	auto l = lab::Lab::open(text, why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l;
}

void ok(lab::Lab &l, const std::string &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c, why), c << ": " << why);
}

lab::ItemView item(const lab::Lab &l, const std::string &id) {
	const lab::LabView v = l.view();
	const auto at = std::find_if(v.items.begin(), v.items.end(), [&](const lab::ItemView &x) { return x.id == id; });
	REQUIRE(at != v.items.end());
	return *at;
}

int warnings(const lab::Lab &l) {
	const lab::LabView v = l.view();
	int told = 0; // (Stage 1105) how often: a warning told again folds into the one before (Stage 1029)
	for (const lab::Notice &n : v.notices) {
		told += n.level == lab::Notice::Warning ? lab::notice_times(n.says) : 0;
	}
	return told;
}

// the room at 25 C; a beaker of 39.25 g of ethanol and 49.85 g of water (about 50 mL of each); a 100 mL volumetric
// flask of 19.6 g of ethanol (about 25 mL) and a bottle of water
const char *const BENCH = R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 25, "air_mol": 1000}, "items": [
	{"id": "beaker", "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80, "at": [2, 6], "contents": {"ethanol": {"g": 39.25}, "water": {"g": 49.85}}},
	{"id": "flask", "kind": "vessel", "glassware": "volumetric_flask", "volume_ml": 100, "wall": "glass", "wall_g": 60, "at": [8, 6], "contents": {"ethanol": {"g": 19.6}}},
	{"id": "water", "kind": "vessel", "glassware": "bottle", "volume_ml": 500, "wall": "glass", "wall_g": 300, "at": [14, 6], "contents": {"water": {"g": 450}}}]})";

} // namespace

TEST_CASE("volumes that mix: 50 mL of ethanol and 50 of water stand at about 96.5 mL in a beaker, and at 100 with V4 volume.mixing off; switching it over an open beaker warns of nothing, and switched back the beaker reads as it did (Stage 427)") {
	auto l = open(BENCH);
	const double mixed = item(*l, "beaker").liquid_ml;
	CHECK(mixed > 96.0);
	CHECK(mixed < 97.0);
	ok(*l, R"({"do": "knob", "id": "volume.mixing", "on": false})");
	const double added = item(*l, "beaker").liquid_ml;
	CHECK(added > 99.7);
	CHECK(added < 100.3);
	CHECK(warnings(*l) == 0);
	ok(*l, R"({"do": "knob", "id": "volume.mixing", "on": true})");
	CHECK(item(*l, "beaker").liquid_ml == doctest::Approx(mixed).epsilon(1e-9));
}

// the grams of a species' liquid an item holds
double liquid_g(const lab::ItemView &v, const std::string &species) {
	double g = 0.0;
	for (const lab::SubstanceView &s : v.contents) {
		if (s.species == species && s.phase == 'l' && !s.wall) {
			g += s.g;
		}
	}
	return g;
}

TEST_CASE("volumes that mix: water \"to the mark\" over 25 mL of ethanol stands at the flask's mark, with more water than the volumes apart would leave room for: the shrinking's room filled (Stage 427)") {
	auto l = open(BENCH);
	ok(*l, R"({"do": "fill", "item": "flask", "from": "water"})");
	const lab::ItemView flask = item(*l, "flask");
	REQUIRE(flask.mark_ml);
	CHECK(std::abs(flask.condensed_ml - *flask.mark_ml) < 0.002);
	const double apart = (*flask.mark_ml - 19.6 / 0.78509) * 0.99705; // the water the flask would take were volumes to add, g
	const double water = liquid_g(flask, "water");
	MESSAGE("water to the mark ", water, " g; apart ", apart, " g");
	CHECK(water > apart + 1.0);
	CHECK(water < apart + 4.0);
}
