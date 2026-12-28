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

// a tap, a 250 mL beaker in its sink under the spout holding `contents` (a bench's "contents"), and `more`: other keys of the bench
std::unique_ptr<lab::Lab> salted(const std::string &contents, const std::string &more = std::string()) {
	std::string why;
	auto l = lab::Lab::open(R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "tap", "kind": "water_tap", "at": [5, 18]},
		{"id": "dish", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100, "at": [10, 22], "contents": )" + contents + "}]" + more + "}", why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l;
}

double mol_in(const std::vector<lab::SubstanceView> &rows, const std::string &species) {
	double mol = 0.0;
	for (const lab::SubstanceView &r : rows) {
		mol += r.species == species ? r.mol : 0.0;
	}
	return mol;
}

} // namespace

TEST_CASE("tap sink: the salt dissolved in what ran over is read where it went, down the drain, by its ions, and a goal of the bench on the tap is met by it (Stage 1682)") {
	// a goal on the tap itself: its drain holds sodium (note 17's: what was dissolved went down the sink)
	auto l = salted(R"({"water": {"g": 200}, "sodium_ion": {"mol": 0.0856}, "chloride_ion": {"mol": 0.0856}})", R"(, "goals": [{"id": "down", "name": "salt down the drain", "slot": 1, "item": "tap", "terms": [
		{"quantity": {"what": "sodium_ion", "measure": "drain_g"}, "compare": "above", "value": 0.003}]}])");
	REQUIRE(l->view().goals.size() == 1);
	CHECK_FALSE(l->view().goals[0].met);
	const lab::ItemView start = item(*l, "dish");
	const double na_g = lab::grams(start, "sodium_ion") + mol_in(start.contents, "sodium_chloride") * 22.98977;
	REQUIRE(na_g > 1.9); // (salt already dissolved: its ions, not a lump)
	must(*l, R"({"do": "stir", "vessel": "dish", "on": true})"); // (stirred, what runs over is the brine thinned, not only the fresh water laid over it)
	must(*l, R"({"do": "cap", "item": "tap", "to": 1})");
	must(*l, R"({"do": "wait", "seconds": 5})"); // 500 mL into a beaker of 250
	must(*l, R"({"do": "cap", "item": "tap", "to": 0})");
	must(*l, R"({"do": "wait", "seconds": 30})");
	const lab::ItemView tap = item(*l, "tap"), dish = item(*l, "dish");
	// dissolved salt is its ions (sodium chloride, the solid, is only what lies undissolved): a goal names sodium_ion
	const double down = lab::grams_in(tap, "drain", "sodium_ion"), sink = lab::grams_in(tap, "sink", "sodium_ion");
	const double beaker = lab::grams(dish, "sodium_ion") + mol_in(dish.contents, "sodium_chloride") * 22.98977;
	// the sodium put in is in the beaker, the sink and the drain, all of it
	CHECK(beaker + sink + down == doctest::Approx(na_g).epsilon(1e-4));
	// a stirred beaker of 250 mL with about its own volume run through it (500 mL in, over its brim) keeps 1/e of its salt, as a
	// mixed vessel does, and sends 1 - 1/e = 63 % down (measured: 1.233 of 1.968 g)
	CHECK(down > 0.5 * na_g);
	CHECK(down < 0.75 * na_g);
	CHECK(l->view().goals[0].met); // the goal on the tap reads the drain
	CHECK(lab::grams_in(tap, "", "sodium_ion") == 0.0); // the tap's own main holds none
	CHECK(lab::grams_in(tap, "drain", "chloride_ion") > 0.0);
}

TEST_CASE("tap sink: the same dissolved brine, not stirred, sends down its share too: the fresh water laid on it leaves first (Stage 1682)") {
	auto l = salted(R"({"water": {"g": 200}, "sodium_ion": {"mol": 0.0856}, "chloride_ion": {"mol": 0.0856}})");
	const lab::ItemView start = item(*l, "dish");
	const double na_g = lab::grams(start, "sodium_ion");
	must(*l, R"({"do": "cap", "item": "tap", "to": 1})");
	must(*l, R"({"do": "wait", "seconds": 5})");
	must(*l, R"({"do": "cap", "item": "tap", "to": 0})");
	must(*l, R"({"do": "wait", "seconds": 30})");
	const lab::ItemView tap = item(*l, "tap");
	const double down = lab::grams_in(tap, "drain", "sodium_ion") + lab::grams_in(tap, "sink", "sodium_ion");
	MESSAGE("DIAG unstirred: sodium " << na_g << " g, down " << down << " g, beaker " << lab::grams(item(*l, "dish"), "sodium_ion") << " g");
	CHECK(down > 0.0);
}

TEST_CASE("tap sink: a solid left in a beaker that runs over stays in it, none carried into the sink or its drain (Stage 1682)") {
	auto l = salted(R"({"water": {"g": 100}, "sodium_chloride": {"g": 60}})"); // 36 g dissolve at 20 C; the rest lies solid
	must(*l, R"({"do": "cap", "item": "tap", "to": 1})");
	must(*l, R"({"do": "wait", "seconds": 5})");
	must(*l, R"({"do": "cap", "item": "tap", "to": 0})");
	must(*l, R"({"do": "wait", "seconds": 30})");
	const lab::ItemView tap = item(*l, "tap");
	CHECK(lab::grams_in(tap, "sink", "sodium_chloride") == 0.0);
	CHECK(lab::grams_in(tap, "drain", "sodium_chloride") == 0.0);
	CHECK(lab::grams(item(*l, "dish"), "sodium_chloride") > 20.0); // it lies in the beaker still
}

TEST_CASE("tap sink: a goal reads a sink or drain only of a water tap: a tap's is met, a vessel's reads nothing and is not (Stage 1682)") {
	const std::string goal = R"(, "goals": [{"id": "g", "name": "n", "slot": 1, "item": ")";
	const std::string term = R"(", "terms": [{"quantity": {"what": "sodium_ion", "measure": "sink_g"}, "compare": "below", "value": 1}]}])";
	auto tap = salted(R"({"water": {"g": 10}})", goal + "tap" + term);
	auto dish = salted(R"({"water": {"g": 10}})", goal + "dish" + term);
	must(*tap, R"({"do": "wait", "seconds": 1})");
	must(*dish, R"({"do": "wait", "seconds": 1})");
	CHECK(tap->view().goals[0].met); // a tap's sink holds none of it
	CHECK_FALSE(dish->view().goals[0].met); // a vessel has no sink: it reads nothing, never met
}
