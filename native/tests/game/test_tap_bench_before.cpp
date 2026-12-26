// (Stage 1412, GAME_SPEC §13 water tap; docs/TDD_1412_TAP_EXPERIMENT.md) the inbox's q1460: the user's own tap bench,
// authored before the sink (Stage 1373) and before the tap faced the player (Stage 1386), loads with its sink as an old
// save got its vent (q1429): made at the tap's first step on the bench; with nothing under the spout its water goes into
// the sink and down its drain, none on the floor
#include <doctest/doctest.h>

#include "lab/lab.hpp"

#include <memory>
#include <string>

namespace {

// a copy of the user's authored/tap/bench.json, as made before the sink (its tap's "at" its foot's, no "hangs")
const char *const USERS = R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"air_mol": 1000, "celsius": 20}, "items": [
	{"at": [16, 12], "id": "water_tap", "kind": "water_tap"},
	{"at": [21, 16], "glassware": "beaker", "id": "beaker_250ml", "kind": "vessel", "volume_ml": 250, "wall": "glass", "wall_g": 100},
	{"at": [11, 16], "glassware": "beaker", "id": "beaker_1000ml", "kind": "vessel", "volume_ml": 1000, "wall": "glass", "wall_g": 350}],
	"note": "a new bench to author (Stage 220): the game's grid and room, nothing on it"})";

void must(lab::Lab &l, const std::string &command) {
	std::string why;
	REQUIRE_MESSAGE(l.command(command, why), command << ": " << why);
	REQUIRE_FALSE(l.failed());
}

lab::ItemView item(const lab::Lab &l, const std::string &id) {
	for (const lab::ItemView &v : l.view().items) {
		if (v.id == id) {
			return v;
		}
	}
	FAIL("no item " << id);
	return lab::ItemView{};
}

double floor_ml(const lab::Lab &l) {
	double ml = 0.0;
	for (const lab::LabView::PuddleView &p : l.view().puddles) {
		ml += p.made.liquid_ml;
	}
	return ml;
}

} // namespace

TEST_CASE("tap bench before: the user's tap bench from before the sink loads with its sink; the beaker taken away, the tap's water goes down its drain, none on the floor; its 250 mL beaker under the spout fills (Stage 1412)") {
	std::string why;
	auto l = lab::Lab::open(USERS, why);
	REQUIRE_MESSAGE(l != nullptr, why);
	CHECK(item(*l, "water_tap").runs_into == "beaker_250ml"); // (its spout kept over the beaker: Stage 1386)
	must(*l, R"({"do": "fill", "tap": "water_tap", "to_ml": 100})");
	must(*l, R"({"do": "wait", "seconds": 10})");
	CHECK(item(*l, "beaker_250ml").liquid_ml == doctest::Approx(100.0).epsilon(0.01));
	must(*l, R"({"do": "place", "item": "beaker_250ml", "at": [40, 16]})");
	const double main_was = item(*l, "water_tap").liquid_ml;
	must(*l, R"({"do": "cap", "item": "water_tap", "to": 1})");
	must(*l, R"({"do": "wait", "seconds": 5})");
	must(*l, R"({"do": "cap", "item": "water_tap", "to": 0})");
	must(*l, R"({"do": "wait", "seconds": 30})");
	const lab::ItemView tap = item(*l, "water_tap");
	CHECK(tap.drained_ml > 400.0); // (its sink made at load, and its drain)
	CHECK(floor_ml(*l) == doctest::Approx(0.0));
	CHECK(tap.sink_ml + tap.drained_ml == doctest::Approx(main_was - tap.liquid_ml).epsilon(0.001));
	CHECK(l->bench(why, lab::Lab::BenchForm::items).find("hangs") == std::string::npos); // (its tap written back as the user made it)
}


