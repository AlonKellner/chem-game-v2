// A separating funnel (GAME_SPEC §13 An outlet; Stage 569, docs/TDD_569_SEPARATING_FUNNEL.md): two liquids parted through the tap at
// its foot, the heavier first; held up while its mouth is shut.
#include "chem/world.hpp"
#include "lab/glassware.hpp"
#include "lab/lab.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <memory>
#include <string>

namespace {

// a funnel of 60 mL of water and 25 mL of cyclohexane, a flask to run it into, a stopper
std::unique_ptr<lab::Lab> bench() {
	std::string why;
	auto l = lab::Lab::open(R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "funnel", "kind": "vessel", "glassware": "separating_funnel", "volume_ml": 250, "wall": "glass", "wall_g": 180, "at": [3, 3],
			"contents": {"water": {"g": 60}, "cyclohexane": {"g": 19.5}}},
		{"id": "flask", "kind": "vessel", "glassware": "conical_flask", "volume_ml": 250, "wall": "glass", "wall_g": 120, "at": [12, 8]},
		{"id": "stopper", "kind": "stopper", "wall": "latex", "wall_g": 8, "hold_n": 30, "loss": 0.1, "at": [20, 12]}]})",
			why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l;
}
void ok(lab::Lab &l, const std::string &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c, why), c << ": " << why);
}
void run(lab::Lab &l, double seconds) {
	std::string why;
	REQUIRE_MESSAGE(l.run(std::llround(seconds * chem::TICKS_PER_SECOND), why), why);
}
lab::ItemView item(const lab::Lab &l, const std::string &id) {
	const lab::LabView view = l.view();
	for (const lab::ItemView &v : view.items) {
		if (v.id == id) {
			return v;
		}
	}
	FAIL("no " << id);
	return view.items[0];
}
double grams(const lab::Lab &l, const std::string &id, const std::string &species) {
	double g = 0.0;
	const lab::ItemView v = item(l, id);
	for (const lab::SubstanceView &s : v.contents) {
		g += s.species == species ? s.g : 0.0;
	}
	return g;
}

} // namespace

TEST_CASE("glassware: a separating funnel is Corning's 250 mL pear: 76 mm across, its nominal volume up to its neck, its liquid over its tap, its wall as thick all round (Stage 569)") {
	const lab::glass::Vessel *g = lab::glass::find("separating_funnel", 250.0);
	REQUIRE(g != nullptr);
	CHECK(2.0 * g->widest() == doctest::Approx(7.6).epsilon(1e-3));
	CHECK(g->height == doctest::Approx(28.5));
	MESSAGE("capacity " << g->capacity() << " mL, 250 mL at " << g->level(250.0) << " cm, 60 mL at " << g->level(60.0) << " cm");
	CHECK(g->capacity() > 255.0);
	CHECK(g->capacity() < 300.0);
	CHECK(g->level(0.0) == doctest::Approx(g->tap).epsilon(1e-3));
	CHECK(g->stopcock());
	CHECK(2.0 * g->mouth() <= lab::glass::seals());
	double last = 0.0;
	for (double y = g->floor + 0.05; y < g->height - 0.05; y += 0.05) {
		const double in = g->radius_inside(y), out = g->radius_outside(y);
		CHECK(out - in > 0.15);
		CHECK(std::fabs(in - last) < (last > 0.0 ? 0.5 : 1.0e9)); // (one line, no step)
		last = in;
	}
}

TEST_CASE("separating funnel: run off, the heavier liquid leaves first, all of it and then the lighter (Stage 569)") {
	auto l = bench();
	ok(*l, R"({"do": "attach", "item": "funnel", "to": "flask"})");
	run(*l, 1.0);
	CHECK(grams(*l, "flask", "water") < 1e-3); // (its tap shut)
	ok(*l, R"({"do": "cap", "item": "funnel", "to": 0.5})");
	double t = 0.0, water_out = 0.0;
	for (; t < 120.0 && grams(*l, "flask", "cyclohexane") < 0.05; t += 0.1) {
		run(*l, 0.1);
		water_out = grams(*l, "flask", "water");
	}
	MESSAGE("the oil comes after " << t << " s, with " << water_out << " g of water out");
	CHECK(water_out > 59.0);
	CHECK(t > 2.0);
	CHECK(t < 60.0);
	run(*l, 60.0);
	MESSAGE("left " << grams(*l, "funnel", "cyclohexane") << " g of oil, " << grams(*l, "funnel", "water") << " g of water");
	CHECK(grams(*l, "funnel", "cyclohexane") < 0.5);
}

TEST_CASE("separating funnel: stoppered, its tap runs a little and stops, the thinner gas holding its liquid up; unstoppered it runs (Stage 569)") {
	auto l = bench();
	ok(*l, R"({"do": "attach", "item": "stopper", "to": "funnel"})");
	ok(*l, R"({"do": "attach", "item": "funnel", "to": "flask"})");
	ok(*l, R"({"do": "cap", "item": "funnel", "to": 1})");
	run(*l, 5.0);
	const double held = grams(*l, "flask", "water"), kpa = item(*l, "funnel").pressure_kpa;
	run(*l, 10.0);
	MESSAGE("stoppered: " << held << " g, then " << grams(*l, "flask", "water") << " g out, " << kpa << " kPa in it");
	CHECK(held > 0.2);
	CHECK(grams(*l, "flask", "water") < 5.0);
	CHECK(kpa < 101.2);
	ok(*l, R"({"do": "detach", "item": "stopper"})");
	run(*l, 10.0);
	CHECK(grams(*l, "flask", "water") > 30.0);
}

TEST_CASE("separating funnel: shaken, what its swirl could hold is kept and saved, and a lab saved mid-shake goes on as the one that was not (Stage 890)") {
	// (Stage 830 forgot it in any vessel with no swirl and nothing held up, a shaken one with them: worked out again every
	// step, its brim with it (Stage 1464), the tutorial's shake took 1.43 times its instructions. Kept while shaken, the
	// save tells of it then, D2)
	auto l = bench();
	ok(*l, R"({"do": "attach", "item": "stopper", "to": "funnel"})");
	ok(*l, R"({"do": "shake", "vessel": "funnel"})");
	ok(*l, R"({"do": "wait", "seconds": 2})");
	std::string why;
	auto loaded = lab::Lab::load(l->save(), why);
	REQUIRE_MESSAGE(loaded != nullptr, why);
	CHECK(loaded->save() == l->save());
	for (lab::Lab *x : { l.get(), loaded.get() }) {
		ok(*x, R"({"do": "wait", "seconds": 3})");
		ok(*x, R"({"do": "shake", "vessel": "funnel", "on": false})");
		ok(*x, R"({"do": "wait", "seconds": 2})");
	}
	CHECK(loaded->save() == l->save());
	CHECK(loaded->digest() == l->digest());
}
