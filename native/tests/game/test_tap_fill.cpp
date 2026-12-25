// (Stage 1378, GAME_SPEC §13 water tap: filling to a volume; docs/TDD_1378_TAP_FILL.md) the tap track's T2: `fill` from a
// tap to a volume in the vessel under its spout, shut as it is reached, what is still in the air counted, no overshoot
#include <doctest/doctest.h>

#include "lab/lab.hpp"

#include <memory>
#include <string>

namespace {

std::unique_ptr<lab::Lab> bench() {
	std::string why;
	auto l = lab::Lab::open(R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "tap", "kind": "water_tap", "at": [5, 18]},
		{"id": "big", "kind": "vessel", "glassware": "beaker", "volume_ml": 1000, "wall": "glass", "wall_g": 350, "at": [10, 20]},
		{"id": "dish", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100, "at": [30, 22]}]})", why);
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

int said(const lab::Lab &l, const std::string &says) {
	int n = 0;
	for (const lab::Notice &x : l.view().notices) {
		n += x.says == says ? 1 : 0;
	}
	return n;
}

} // namespace

TEST_CASE("tap fill: full open it fills the beaker under it to the volume asked, shuts itself, and nothing more lands after (Stage 1378)") {
	auto l = bench();
	must(*l, R"({"do": "fill", "tap": "tap", "to_ml": 600})");
	must(*l, R"({"do": "wait", "seconds": 2})");
	CHECK(item(*l, "tap").cap == doctest::Approx(1.0)); // far from it: full open
	must(*l, R"({"do": "wait", "seconds": 20})");
	const double got = item(*l, "big").liquid_ml;
	CHECK(got == doctest::Approx(600.0).epsilon(0.002)); // within 1.2 mL
	CHECK(got <= 600.5);
	CHECK(item(*l, "tap").cap == doctest::Approx(0.0));
	CHECK(said(*l, "big filled to 600 mL from tap") == 1);
	must(*l, R"({"do": "wait", "seconds": 10})");
	CHECK(item(*l, "big").liquid_ml == doctest::Approx(got).epsilon(1e-4));
	CHECK(item(*l, "tap").drained_ml < 1.0); // none missed it
}

// (at 10 mL a second, and since Chem's Stage 1384 mended T2 for a tap open 2 to 5 % over a dry beaker, at 5 mL a
// second too: Stage 1406, docs/TDD_1378_TAP_FILL.md; the limits the 10 mL a second case's, set before either ran)
TEST_CASE("tap fill: at a trickle it fills as close, slower (Stage 1378, 1406)") {
	for (const double rate : { 0.1, 0.05 }) { // 10 and 5 mL a second at most
		CAPTURE(rate);
		auto l = bench();
		must(*l, R"({"do": "fill", "tap": "tap", "to_ml": 40, "rate": )" + std::to_string(rate) + "}");
		must(*l, R"({"do": "wait", "seconds": 2})");
		CHECK(item(*l, "tap").cap <= rate + 1e-9);
		must(*l, R"({"do": "wait", "seconds": 20})");
		const double got = item(*l, "big").liquid_ml;
		CHECK(got == doctest::Approx(40.0).epsilon(0.01));
		CHECK(got <= 40.2);
		CHECK(item(*l, "tap").cap == doctest::Approx(0.0));
	}
}

TEST_CASE("tap fill: with nothing under it, or a vessel over it already, it is refused; the beaker taken away shuts it; turned by hand, the fill is let go (Stage 1378)") {
	auto l = bench();
	std::string why;
	must(*l, R"({"do": "place", "item": "big", "at": [40, 20]})");
	CHECK_FALSE(l->command(R"({"do": "fill", "tap": "tap", "to_ml": 100})", why));
	must(*l, R"({"do": "place", "item": "big", "at": [10, 20]})");
	CHECK_FALSE(l->command(R"({"do": "fill", "tap": "tap", "to_ml": 2000})", why)); // over its brim
	must(*l, R"({"do": "fill", "tap": "tap", "to_ml": 500})");
	must(*l, R"({"do": "wait", "seconds": 1})");
	must(*l, R"({"do": "place", "item": "big", "at": [40, 20]})");
	must(*l, R"({"do": "wait", "seconds": 1})");
	CHECK(item(*l, "tap").cap == doctest::Approx(0.0));
	must(*l, R"({"do": "place", "item": "big", "at": [10, 20]})");
	must(*l, R"({"do": "fill", "tap": "tap", "to_ml": 500})");
	must(*l, R"({"do": "wait", "seconds": 1})");
	must(*l, R"({"do": "cap", "item": "tap", "to": 0.3})"); // the hand on its handle
	must(*l, R"({"do": "wait", "seconds": 10})");
	CHECK(item(*l, "tap").cap == doctest::Approx(0.3)); // as the hand left it, not shut at 500
}

TEST_CASE("tap fill: saved mid-fill, the loaded lab fills on as the one not saved (Stage 1378)") {
	auto l = bench();
	must(*l, R"({"do": "fill", "tap": "tap", "to_ml": 300})");
	must(*l, R"({"do": "wait", "seconds": 1.5})");
	std::string why;
	auto again = lab::Lab::load(l->save(), why);
	REQUIRE_MESSAGE(again != nullptr, why);
	must(*l, R"({"do": "wait", "seconds": 10})");
	must(*again, R"({"do": "wait", "seconds": 10})");
	CHECK(item(*again, "big").liquid_ml == doctest::Approx(item(*l, "big").liquid_ml));
	CHECK(again->digest() == l->digest());
}
