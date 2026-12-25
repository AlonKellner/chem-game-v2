// (Stage 1316) Puzzles 65, 67, 68 and 69 (GAME_SPEC §13.7 Puzzles; docs/roadmap/PUZZLE_WALKTHROUGHS.md, iteration 3): a
// base brings metals out of water and acid puts them back; some solids live only in between; a weak base cannot
// overshoot. Each puzzle stage's tests in a file of their own.
#include "lab/lab.hpp"
#include "lab/conditions.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <memory>
#include <string>

namespace {

std::unique_ptr<lab::Lab> bench_of(const std::string &path) {
	std::string why;
	auto l = lab::Lab::open(pupil::read(path), why);
	REQUIRE_MESSAGE(l != nullptr, path << ": " << why);
	return l;
}
void must(lab::Lab &l, const nlohmann::json &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c.dump(), why), c.dump() << ": " << why);
}
nlohmann::json pour(const char *from, const char *to) {
	return nlohmann::json{ { "do", "pour" }, { "from", from }, { "to", to }, { "all", true } };
}
nlohmann::json wait_s(double s) {
	return nlohmann::json{ { "do", "wait" }, { "seconds", s } };
}
lab::ItemView item(const lab::Lab &l, const std::string &id) { // (a copy: view() is made anew each call)
	const lab::LabView v = l.view();
	const auto &items = v.items;
	const auto it = std::find_if(items.begin(), items.end(), [&](const lab::ItemView &x) { return x.id == id; });
	REQUIRE(it != items.end());
	return *it;
}
double grams_in(const lab::Lab &l, const std::string &id, const std::string &species) {
	return lab::grams(item(l, id), species);
}
bool all_met(const lab::Lab &l) {
	const auto &g = l.view().goals;
	return !g.empty() && std::all_of(g.begin(), g.end(), [](const lab::Goal &x) { return x.met; });
}




nlohmann::json stir(const char *vessel, bool on) {
	return nlohmann::json{ { "do", "stir" }, { "vessel", vessel }, { "on", on } };
}



nlohmann::json pour_ml(const std::string &from, const std::string &to, double ml) {
	return nlohmann::json{ { "do", "pour" }, { "from", from }, { "to", to }, { "ml", ml } };
}
void attach(lab::Lab &l, const std::string &funnel, const std::string &flask) {
	must(l, nlohmann::json{ { "do", "attach" }, { "item", funnel }, { "to", flask } });
}
// stirred, then poured by hand through a funnel's paper, the flakes going over with the liquid: a second at a time, the
// paper let drain between, as a funnel of 100 mL takes a beaker of more only so
void filter(lab::Lab &l, const char *from, const std::string &funnel, const std::string &flask) {
	attach(l, funnel, flask);
	must(l, stir(from, true));
	must(l, wait_s(10));
	must(l, nlohmann::json{ { "do", "hold" }, { "item", from }, { "over", funnel } });
	for (int k = 0; k < 10; ++k) {
		must(l, nlohmann::json{ { "do", "pour" }, { "from", from }, { "rate", 1 } });
		must(l, wait_s(1));
		must(l, nlohmann::json{ { "do", "pour" }, { "from", from }, { "rate", 0 } });
		must(l, wait_s(30));
	}
	must(l, nlohmann::json{ { "do", "unpour" }, { "item", from } });
	must(l, wait_s(300));
}

// acid a little at a time while the white grows; stopped where it is thickest (its last step undone by none: the step
// that thinned it is the one to keep small)
void acid_till_thickest(lab::Lab &l, const char *acid, const char *cup, const char *white, double ml) {
	double best = grams_in(l, cup, white);
	for (int k = 0; k < 40 && grams_in(l, acid, "water") > ml + 1.0; ++k) { // while the acid lasts
		must(l, pour_ml(acid, cup, ml));
		must(l, wait_s(120));
		const double now = grams_in(l, cup, white);
		MESSAGE("  acid " << (k + 1) * ml << " mL: " << now << " g of the white, pH " << item(l, cup).ph.value_or(-1));
		if (now < best - 0.005) {
			break;
		}
		best = std::max(best, now);
	}
}

} // namespace

TEST_CASE("puzzles: 65, the blue out of the water: the paper lets the blue through; caustic soda brings it out as flakes, and the water runs clear (Stage 1316)") {
	auto paper = bench_of("data/puzzles/blue_out.json");
	attach(*paper, "funnel", "flask");
	must(*paper, pour("blue", "funnel"));
	must(*paper, wait_s(300));
	MESSAGE("the paper alone: the flask " << grams_in(*paper, "flask", "copper_ion") << " g of copper");
	CHECK(grams_in(*paper, "flask", "copper_ion") > 0.2);
	CHECK_FALSE(all_met(*paper));
	auto l = bench_of("data/puzzles/blue_out.json");
	must(*l, pour("soda", "blue"));
	must(*l, wait_s(300));
	filter(*l, "blue", "funnel", "flask");
	MESSAGE("the soda: " << grams_in(*l, "funnel", "copper_hydroxide") << " g of flakes on the paper; the flask " << grams_in(*l, "flask", "copper_ion") << " g of copper, pH " << item(*l, "flask").ph.value_or(-1));
	CHECK(all_met(*l));
}

TEST_CASE("puzzles: 67, the white that vanishes: all of the caustic soda takes the white away again; a little acid brings it back (Stage 1316)") {
	const auto start = [](lab::Lab &l) {
		must(l, pour("soda", "zinc"));
		must(l, stir("zinc", true));
		must(l, wait_s(300));
		MESSAGE("all of the soda: " << grams_in(l, "zinc", "zinc_hydroxide") << " g of the white, pH " << item(l, "zinc").ph.value_or(-1));
	};
	auto gone = bench_of("data/puzzles/white_vanishes.json");
	start(*gone);
	filter(*gone, "zinc", "funnel", "flask");
	CHECK(grams_in(*gone, "funnel", "zinc_hydroxide") < 0.1);
	CHECK_FALSE(all_met(*gone));
	auto l = bench_of("data/puzzles/white_vanishes.json");
	start(*l);
	acid_till_thickest(*l, "acid", "zinc", "zinc_hydroxide", 2);
	filter(*l, "zinc", "funnel", "flask");
	MESSAGE("the acid back: " << grams_in(*l, "funnel", "zinc_hydroxide") << " g of the white on the paper");
	CHECK(all_met(*l));
}

TEST_CASE("puzzles: 68, too much on purpose: the soda with care brings both down as one mud; all of it keeps the rust and takes the white, and acid gives the white back (Stage 1316)") {
	auto mud = bench_of("data/puzzles/too_much.json");
	must(*mud, pour_ml("soda", "water", 20));
	must(*mud, stir("water", true));
	must(*mud, wait_s(300));
	filter(*mud, "water", "funnel_1", "flask_1");
	MESSAGE("with care: the first paper " << grams_in(*mud, "funnel_1", "iron_iii_hydroxide") << " g of rust, " << grams_in(*mud, "funnel_1", "zinc_hydroxide") << " g of white");
	CHECK(grams_in(*mud, "funnel_1", "zinc_hydroxide") > 0.1);
	CHECK_FALSE(all_met(*mud));
	auto l = bench_of("data/puzzles/too_much.json");
	must(*l, pour("soda", "water"));
	must(*l, stir("water", true));
	must(*l, wait_s(600));
	filter(*l, "water", "funnel_1", "flask_1");
	MESSAGE("all of the soda: the first paper " << grams_in(*l, "funnel_1", "iron_iii_hydroxide") << " g of rust, " << grams_in(*l, "funnel_1", "zinc_hydroxide") << " g of white");
	must(*l, nlohmann::json{ { "do", "detach" }, { "item", "funnel_1" } });
	must(*l, wait_s(30)); // a fault in the engine, not the puzzle (Watch's ledger, 12-25): a pour just after a detach trips lab_puddles.cpp:277 and :279 (puddle_at adds a cell inside the pour's step); out when that is mended
	must(*l, stir("flask_1", true));
	must(*l, pour_ml("acid", "flask_1", 24)); // most of the way at once, then a little at a time
	must(*l, wait_s(120));
	acid_till_thickest(*l, "acid", "flask_1", "zinc_hydroxide", 1);
	filter(*l, "flask_1", "funnel_2", "flask_2");
	MESSAGE("the acid back: the second paper " << grams_in(*l, "funnel_2", "zinc_hydroxide") << " g of white, " << grams_in(*l, "funnel_2", "iron_iii_hydroxide") << " g of rust");
	CHECK(all_met(*l));
}

TEST_CASE("puzzles: 69, the base that cannot go too far: all of the caustic soda takes the white back; all of the ammonia cannot (Stage 1316)") {
	const auto play = [](const char *base) {
		auto l = bench_of("data/puzzles/weak_base.json");
		must(*l, pour(base, "water"));
		must(*l, stir("water", true));
		must(*l, wait_s(600));
		MESSAGE("all of the " << std::string(base) << ": pH " << item(*l, "water").ph.value_or(-1));
		filter(*l, "water", "funnel", "flask");
		MESSAGE("  the paper " << grams_in(*l, "funnel", "aluminium_hydroxide") << " g of white, " << grams_in(*l, "funnel", "iron_iii_hydroxide") << " g of rust");
		return l;
	};
	auto soda = play("soda");
	CHECK(grams_in(*soda, "funnel", "aluminium_hydroxide") < 0.05);
	CHECK_FALSE(all_met(*soda));
	auto ammonia = play("ammonia");
	CHECK(all_met(*ammonia));
}
