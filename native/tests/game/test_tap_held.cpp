// (Stage 1398, GAME_SPEC §13 water tap: a vessel held under it; docs/TDD_1398_TAP_HELD.md) the tap track's T4, the lab's
// half: `fill` from a tap into a vessel a hand holds under its spout (`item`), whose square on the bench is elsewhere;
// let go early, the tap shuts and what was held is no longer under it
#include <doctest/doctest.h>

#include "lab/lab.hpp"

#include <memory>
#include <string>

namespace {

std::unique_ptr<lab::Lab> bench() {
	std::string why;
	auto l = lab::Lab::open(R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "tap", "kind": "water_tap", "at": [20, 12], "hangs": true},
		{"id": "flask", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100, "at": [40, 20]},
		{"id": "shut", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100, "at": [46, 20]},
		{"id": "lid", "kind": "stopper", "lid_mm": 80, "wall": "latex", "wall_g": 8, "hold_n": 30, "at": [46, 19]}]})", why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l;
}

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

} // namespace

TEST_CASE("tap held: a beaker held under the spout, its square elsewhere, fills to the volume asked; the tap shuts and lets it go (Stage 1398)") {
	auto l = bench();
	CHECK(item(*l, "tap").runs_into.empty()); // (nothing stands under it)
	must(*l, R"({"do": "fill", "tap": "tap", "item": "flask", "to_ml": 150})");
	must(*l, R"({"do": "wait", "seconds": 1})");
	CHECK(item(*l, "tap").runs_into == "flask");
	must(*l, R"({"do": "wait", "seconds": 10})");
	const double got = item(*l, "flask").liquid_ml;
	CHECK(got == doctest::Approx(150.0).epsilon(0.004));
	CHECK(got <= 150.5);
	CHECK(item(*l, "tap").cap == doctest::Approx(0.0));
	CHECK(item(*l, "tap").runs_into.empty()); // (filled: let go of)
	CHECK(item(*l, "tap").sink_ml + item(*l, "tap").drained_ml < 0.5); // none missed it
}

TEST_CASE("tap held: let go early (its tap shut by the hand) it stops short, and nothing more runs into it (Stage 1398)") {
	auto l = bench();
	must(*l, R"({"do": "fill", "tap": "tap", "item": "flask", "to_ml": 200})");
	must(*l, R"({"do": "wait", "seconds": 0.8})");
	must(*l, R"({"do": "cap", "item": "tap", "to": 0})");
	must(*l, R"({"do": "wait", "seconds": 3})");
	const double got = item(*l, "flask").liquid_ml;
	CHECK(got > 20.0);
	CHECK(got < 150.0);
	CHECK(item(*l, "tap").runs_into.empty());
	must(*l, R"({"do": "wait", "seconds": 3})");
	CHECK(item(*l, "flask").liquid_ml == doctest::Approx(got));
}

TEST_CASE("tap held: a stoppered vessel is not held under it, nor over its brim; saved mid-fill, loaded it fills on alike (Stage 1398)") {
	auto l = bench();
	std::string why;
	must(*l, R"({"do": "attach", "item": "lid", "to": "shut"})");
	CHECK_FALSE(l->command(R"({"do": "fill", "tap": "tap", "item": "shut", "to_ml": 100})", why));
	CHECK_FALSE(l->command(R"({"do": "fill", "tap": "tap", "item": "flask", "to_ml": 900})", why));
	must(*l, R"({"do": "fill", "tap": "tap", "item": "flask", "to_ml": 120})");
	must(*l, R"({"do": "wait", "seconds": 0.5})");
	auto again = lab::Lab::load(l->save(), why);
	REQUIRE_MESSAGE(again != nullptr, why);
	must(*l, R"({"do": "wait", "seconds": 5})");
	must(*again, R"({"do": "wait", "seconds": 5})");
	CHECK(item(*again, "flask").liquid_ml == doctest::Approx(item(*l, "flask").liquid_ml));
	CHECK(again->digest() == l->digest());
}
