// (Stage 1373, GAME_SPEC §13 water tap: its sink; docs/TDD_1373_TAP_SINK.md) the user's: "a sink under the tap catching
// excess liquid", a vessel with a drain; what runs into it goes down its drain, counted, the water main's loss all
// accounted for
#include <doctest/doctest.h>

#include "lab/conditions.hpp"
#include "lab/lab.hpp"

#include <memory>
#include <string>

namespace {

// a tap at column 5 (its foot 3 squares, its spout 3 past it, at column 11), a 250 mL beaker in its sink under the
// spout, a 1000 mL beaker away from it
std::unique_ptr<lab::Lab> bench() {
	std::string why;
	auto l = lab::Lab::open(R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "tap", "kind": "water_tap", "at": [5, 18]},
		{"id": "dish", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100, "at": [10, 22]},
		{"id": "big", "kind": "vessel", "glassware": "beaker", "volume_ml": 1000, "wall": "glass", "wall_g": 350, "at": [25, 22]}]})", why);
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

double floor_ml(const lab::Lab &l) {
	double ml = 0.0;
	for (const lab::LabView::PuddleView &p : l.view().puddles) {
		ml += p.made.liquid_ml;
	}
	return ml;
}

} // namespace

TEST_CASE("tap sink: with nothing under the spout its water runs into the sink and down its drain, none on the floor, the main's loss all counted (Stage 1373)") {
	auto l = bench();
	must(*l, R"({"do": "place", "item": "dish", "at": [40, 22]})");
	const double main_was = item(*l, "tap").liquid_ml;
	must(*l, R"({"do": "cap", "item": "tap", "to": 1})");
	must(*l, R"({"do": "wait", "seconds": 10})");
	const lab::ItemView open = item(*l, "tap");
	CHECK(open.sink_ml < 150.0); // its drain keeps up: at a full tap's 100 mL a second, a millimetre or so over its floor
	CHECK(open.drained_ml > 800.0);
	must(*l, R"({"do": "cap", "item": "tap", "to": 0})");
	must(*l, R"({"do": "wait", "seconds": 30})");
	const lab::ItemView shut = item(*l, "tap");
	CHECK(shut.sink_ml < 5.0); // drained
	CHECK(floor_ml(*l) == doctest::Approx(0.0));
	CHECK(main_was - shut.liquid_ml == doctest::Approx(1000.0).epsilon(0.01));
	CHECK(shut.sink_ml + shut.drained_ml == doctest::Approx(main_was - shut.liquid_ml).epsilon(0.001));
}

TEST_CASE("tap sink: a beaker left filling in the sink runs over into the sink, not onto the floor (Stage 1373)") {
	auto l = bench();
	const double main_was = item(*l, "tap").liquid_ml;
	must(*l, R"({"do": "cap", "item": "tap", "to": 1})");
	must(*l, R"({"do": "wait", "seconds": 5})"); // 500 mL into a beaker of 250
	must(*l, R"({"do": "cap", "item": "tap", "to": 0})");
	must(*l, R"({"do": "wait", "seconds": 30})");
	const lab::ItemView tap = item(*l, "tap"), dish = item(*l, "dish");
	CHECK(floor_ml(*l) == doctest::Approx(0.0));
	CHECK(dish.liquid_ml > 250.0);
	CHECK(tap.drained_ml > 120.0); // (the rest of the 250 run over, less the film its floor keeps)
	CHECK(dish.liquid_ml + tap.sink_ml + tap.drained_ml == doctest::Approx(main_was - tap.liquid_ml).epsilon(0.005));
}

TEST_CASE("tap sink: what is spilt away from the sink is on the floor as before (Stage 1373)") {
	auto l = bench();
	must(*l, R"({"do": "place", "item": "dish", "at": [40, 22]})");
	must(*l, R"({"do": "place", "item": "big", "at": [10, 20]})");
	must(*l, R"({"do": "cap", "item": "tap", "to": 1})");
	must(*l, R"({"do": "wait", "seconds": 4})");
	must(*l, R"({"do": "cap", "item": "tap", "to": 0})");
	must(*l, R"({"do": "wait", "seconds": 5})");
	const double drained = item(*l, "tap").drained_ml;
	must(*l, R"({"do": "place", "item": "big", "at": [30, 20]})");
	must(*l, R"({"do": "pour", "from": "big", "to": "dish", "all": true})"); // 400 mL into a beaker of 250, away from the sink
	must(*l, R"({"do": "wait", "seconds": 20})");
	CHECK(floor_ml(*l) > 20.0);
	CHECK(item(*l, "tap").drained_ml == doctest::Approx(drained).epsilon(0.01));
}

TEST_CASE("tap sink: saved while it drains, the lab loaded goes on as the one not saved (Stage 1373)") {
	auto l = bench();
	must(*l, R"({"do": "place", "item": "dish", "at": [40, 22]})");
	must(*l, R"({"do": "cap", "item": "tap", "to": 1})");
	must(*l, R"({"do": "wait", "seconds": 2})");
	std::string why;
	auto again = lab::Lab::load(l->save(), why);
	REQUIRE_MESSAGE(again != nullptr, why);
	must(*l, R"({"do": "wait", "seconds": 3})");
	must(*again, R"({"do": "wait", "seconds": 3})");
	CHECK(item(*again, "tap").drained_ml == doctest::Approx(item(*l, "tap").drained_ml));
	CHECK(again->digest() == l->digest());
}

namespace {

// a tap, a 250 mL beaker in its sink under the spout holding `contents` (a bench's "contents")
std::unique_ptr<lab::Lab> salted(const std::string &contents) {
	std::string why;
	auto l = lab::Lab::open(R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "tap", "kind": "water_tap", "at": [5, 18]},
		{"id": "dish", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100, "at": [10, 22], "contents": )" + contents + "}]}", why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l;
}

} // namespace

TEST_CASE("tap sink: what runs over into the sink and goes down its drain is read by species, the salt dissolved in it counted, none lost (Stage 1682)") {
	auto l = salted(R"({"water": {"g": 200}, "sodium_chloride": {"g": 5}})");
	const lab::ItemView before = item(*l, "dish");
	const double salt = lab::grams(before, "sodium_chloride");
	REQUIRE(salt == doctest::Approx(5.0).epsilon(0.001));
	must(*l, R"({"do": "stir", "vessel": "dish", "on": true})"); // (stirred, what runs over is the brine thinned, not only the fresh water laid over it)
	must(*l, R"({"do": "cap", "item": "tap", "to": 1})");
	must(*l, R"({"do": "wait", "seconds": 5})"); // 500 mL into a beaker of 250: the brine runs over, thinner
	must(*l, R"({"do": "cap", "item": "tap", "to": 0})");
	must(*l, R"({"do": "wait", "seconds": 30})");
	const lab::ItemView tap = item(*l, "tap");
	const double down = lab::grams_in(tap, "drain", "sodium_chloride"), sink = lab::grams_in(tap, "sink", "sodium_chloride");
	const lab::ItemView left = item(*l, "dish");
	const double dish = lab::grams(left, "sodium_chloride") + lab::grams_on_walls(left, "sodium_chloride"); // (what its walls hold is its too)
	for (const char *part : { "sink", "drain" }) {
		std::string rows;
		for (const lab::SubstanceView &r : std::string(part) == "sink" ? tap.sink_contents : tap.drain_contents) {
			rows += " " + r.species + "/" + r.phase + ":" + std::to_string(r.mol) + "mol";
		}
		MESSAGE("DIAG " << part << rows);
	}
	MESSAGE("DIAG dish " << dish << " sink " << sink << " drain " << down << " floor mL " << floor_ml(*l));
	CHECK(down > 0.5); // what ran over went down its drain, dissolved: counted there
	CHECK(down + sink + dish == doctest::Approx(salt).epsilon(1e-6)); // none lost, by species
	CHECK(lab::grams_in(tap, "", "sodium_chloride") == 0.0); // the tap's own main holds none
}

TEST_CASE("tap sink: a solid run over with the brine is read where it went, in the sink or its drain, none lost (Stage 1682)") {
	auto l = salted(R"({"water": {"g": 100}, "sodium_chloride": {"g": 60}})"); // 36 g dissolve at 20 C; the rest lies solid
	const double salt = lab::grams(item(*l, "dish"), "sodium_chloride");
	CHECK(salt > 59.0);
	must(*l, R"({"do": "cap", "item": "tap", "to": 1})");
	must(*l, R"({"do": "wait", "seconds": 5})");
	must(*l, R"({"do": "cap", "item": "tap", "to": 0})");
	must(*l, R"({"do": "wait", "seconds": 30})");
	const lab::ItemView tap = item(*l, "tap");
	const double down = lab::grams_in(tap, "drain", "sodium_chloride"), sink = lab::grams_in(tap, "sink", "sodium_chloride");
	const lab::ItemView left = item(*l, "dish");
	const double dish = lab::grams(left, "sodium_chloride") + lab::grams_on_walls(left, "sodium_chloride"); // (what its walls hold is its too)
	double solid_out = 0.0;
	for (const lab::SubstanceView &s : tap.sink_contents) {
		solid_out += s.species == "sodium_chloride" && s.phase == 's' ? s.g : 0.0;
	}
	MESSAGE("salt " << salt << " g: dish " << dish << ", sink " << sink << " (solid " << solid_out << "), drain " << down);
	CHECK(down + sink + dish == doctest::Approx(salt).epsilon(1e-6));
}
