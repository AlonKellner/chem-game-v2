// (Stage 1801, the user, 2026-12-31: "The player may win without ever learning that sand doesn't dissolve in anything [...] Perhaps the
// sand should be split and mixed in the salt and the chalk? Then the puzzle is to dissolve each, bring back, and then merge the sand")
// Puzzle nothing_takes: sand mixed into salt and into chalk, one goal on the paper. Won only where a liquid took each partner and left the
// sand: played here each way that does, and each way round it.
#include "lab/lab.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <memory>
#include <string>
#include <vector>

namespace {

using J = nlohmann::json;

std::unique_ptr<lab::Lab> played(const std::vector<J> &steps) {
	std::string why;
	auto l = lab::Lab::open(pupil::read("data/puzzles/nothing_takes.json"), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	REQUIRE_MESSAGE(l->command(R"({"do": "line", "item": "paper", "in": "funnel"})", why), why); // (Stage 1926: its funnel starts bare)
	for (const J &c : steps) {
		REQUIRE_MESSAGE(l->command(c.dump(), why), c.dump() << ": " << why);
	}
	return l;
}
double on_paper(const lab::Lab &l, const char *species) {
	for (const auto &i : l.view().items) {
		if (i.id == "funnel") {
			return lab::grams(i, species);
		}
	}
	return -1;
}
bool won(const lab::Lab &l) {
	MESSAGE("on the paper: sand " << on_paper(l, "quartz") << " g, salt " << on_paper(l, "sodium_chloride") << " g, chalk " << on_paper(l, "calcium_carbonate")
								  << " g, chloride " << on_paper(l, "chloride_ion") << " g");
	REQUIRE(l.view().goals.size() == 1);
	return l.view().goals.front().met;
}

J pour(const char *from, const char *to, double ml) {
	return { { "do", "pour" }, { "from", from }, { "to", to }, { "ml", ml } };
}
J tip(const char *from, const char *to, const char *species) {
	return { { "do", "tip" }, { "from", from }, { "to", to }, { "species", species }, { "all", true } };
}
J stir(const char *vessel, bool on) {
	return { { "do", "stir" }, { "vessel", vessel }, { "on", on } };
}
J wait(double s) {
	return { { "do", "wait" }, { "seconds", s } };
}
const J SET_UP = { { "do", "attach" }, { "item", "funnel" }, { "to", "flask" } };

std::vector<J> operator+(std::vector<J> a, const std::vector<J> &b) {
	a.insert(a.end(), b.begin(), b.end());
	return a;
}
// a cup's liquid over the paper, no more at once than the paper holds, and its sand after it
std::vector<J> through(const char *cup, double ml) {
	std::vector<J> out;
	for (; ml > 60; ml -= 50) {
		out.insert(out.end(), { pour(cup, "funnel", 50), wait(60) });
	}
	return out + std::vector<J>{ { { "do", "pour" }, { "from", cup }, { "to", "funnel" }, { "all", true } }, wait(60), tip(cup, "funnel", "quartz"), wait(180) };
}
// (Stage 1877: a tap and its sink in place of the beaker of water) a cup under the tap, `ml` of water run into it, and back to its place
std::vector<J> watered(const std::string &cup, double ml) {
	return { { { "do", "place" }, { "item", cup }, { "at", { 31, 22 } } }, { { "do", "fill" }, { "tap", "tap" }, { "to_ml", ml } }, wait(10), { { "do", "place" }, { "item", cup }, { "at", { cup == "salty" ? 14 : 18, 22 } } } };
}
// so much of a liquid into a cup, stirred four minutes, and the cup with its sand over the paper
std::vector<J> taken(const char *liquid, const char *cup, double ml) {
	return (std::string(liquid) == "water" ? watered(cup, ml) : std::vector<J>{ pour(liquid, cup, ml) }) + std::vector<J>{ stir(cup, true), wait(240), stir(cup, false) } + through(cup, ml);
}
// (Stage 1824) the user's own way, 2027-01-01: "pouring the chalk mix to acid, the salt mix to water, and then pouring both through the funnel"
std::vector<J> put_in(const char *cup, const char *partner, const char *liquid) {
	return { tip(cup, liquid, "quartz"), tip(cup, liquid, partner), stir(liquid, true), wait(240), stir(liquid, false) };
}
constexpr double ACID = 69.0; // all of it but what its cup's wall keeps
std::vector<J> rinsed() { // (the salt's cup, empty by then, filled again at the tap)
	return watered("salty", 21) + std::vector<J>{ pour("salty", "funnel", 20), wait(120) };
}

} // namespace

TEST_CASE("puzzle nothing_takes: no clean sand stands anywhere, and no one cup holds what the goal asks (Stage 1801)") {
	const auto l = played({});
	const J bench = J::parse(pupil::read("data/puzzles/nothing_takes.json"));
	const J &terms = bench.at("goals").at(0).at("terms");
	const auto asked = std::find_if(terms.begin(), terms.end(), [](const J &t) { return t.at("compare") == "at_least"; });
	REQUIRE(asked != terms.end());
	double all = 0.0;
	for (const auto &i : l->view().items) {
		const double sand = lab::grams(i, "quartz");
		all += sand;
		CHECK(sand < 0.8 * asked->at("value").get<double>());
		if (sand > 0.0) {
			CHECK(lab::grams(i, "sodium_chloride") + lab::grams(i, "calcium_carbonate") > 1.4);
		}
	}
	CHECK(all > 1.2 * asked->at("value").get<double>()); // (a hand leaves 3 % of it behind: a fifth to spare)
}

TEST_CASE("puzzle nothing_takes: won where water took the salt and acid the chalk, in either order, and where acid took both and water rinsed them (Stage 1801)") {
	const std::vector<J> on{ SET_UP };
	CHECK(won(*played(on + taken("water", "salty", 75) + taken("acid", "chalky", ACID) + rinsed())));
	CHECK(won(*played(on + taken("acid", "chalky", ACID) + taken("water", "salty", 75) + rinsed())));
	// both piles in one cup, the acid over them
	CHECK(won(*played(on + std::vector<J>{ tip("salty", "chalky", "quartz"), tip("salty", "chalky", "sodium_chloride") } + taken("acid", "chalky", ACID) + rinsed()))); // (the sand was left by it, and the water was needed)
}

TEST_CASE("puzzle nothing_takes: not won by one cup alone, by the dry piles, by water alone, or with each liquid in the other's cup (Stage 1801)") {
	const std::vector<J> on{ SET_UP };
	CHECK_FALSE(won(*played(on + taken("water", "salty", 75) + rinsed())));
	CHECK_FALSE(won(*played(on + taken("acid", "chalky", ACID) + rinsed())));
	CHECK_FALSE(won(*played(on + std::vector<J>{ tip("salty", "funnel", "quartz"), tip("salty", "funnel", "sodium_chloride"), tip("chalky", "funnel", "quartz"), tip("chalky", "funnel", "calcium_carbonate"), wait(5) })));
	// (a hand tips a dry mixture over whole, "tip in the solid": the chalk comes with its sand)
	const std::vector<J> chalk_over{ tip("chalky", "funnel", "calcium_carbonate") };
	CHECK_FALSE(won(*played(on + taken("water", "salty", 75) + taken("water", "chalky", 50) + chalk_over + rinsed())));
	CHECK_FALSE(won(*played(on + taken("acid", "salty", 50) + taken("water", "chalky", 50) + chalk_over + rinsed())));
}

// (the user, 2027-01-01: "the targets are not forgiving enough. Currently I can't manage to solve the puzzle by simply pouring the chalk mix to
// acid, the salt mix to water, and then pouring both through the funnel") the plain way wins with no rinse, a third to spare on each term
TEST_CASE("puzzle nothing_takes: each pile put into its own liquid, or the liquid onto it, and both through the paper win unrinsed, in either order, a third to spare (Stage 1824)") {
	const J terms = J::parse(pupil::read("data/puzzles/nothing_takes.json")).at("goals").at(0).at("terms");
	const std::vector<J> both = std::vector<J>{ SET_UP } + put_in("chalky", "calcium_carbonate", "acid"); // (the chalk's put into the acid, the salt's given its water at the tap)
	const std::vector<J> salt_first = std::vector<J>{ SET_UP } + taken("water", "salty", 120) + taken("acid", "chalky", ACID);
	const std::vector<J> chalk_first = std::vector<J>{ SET_UP } + taken("acid", "chalky", ACID) + taken("water", "salty", 120);
	for (const std::vector<J> &way : { both + taken("water", "salty", 150) + through("acid", 70), both + through("acid", 70) + taken("water", "salty", 150), salt_first, chalk_first }) {
		const auto l = played(way);
		CHECK(won(*l));
		for (const J &t : terms) {
			const std::string what = t.at("quantity").at("what");
			const double limit = t.at("value"), has = on_paper(*l, what.c_str());
			CAPTURE(what);
			CHECK((t.at("compare") == "at_least" ? has > 1.25 * limit : has * 4.0 / 3.0 < limit));
		}
	}
	// 100 mL of water is enough too, with less to spare
	CHECK(won(*played(std::vector<J>{ SET_UP } + taken("acid", "chalky", ACID) + taken("water", "salty", 100))));
}

// (the user, 2026-12-27: "the salt does dissolve in the acid [...] It kind of defeats the purpose of having both water and acid.")
TEST_CASE("puzzle nothing_takes: acid alone does not win, however it is shared out, until water rinses the sand (Stage 1801, the point of Stage 1677; Stage 1824)") {
	const std::vector<J> on{ SET_UP };
	const J terms = J::parse(pupil::read("data/puzzles/nothing_takes.json")).at("goals").at(0).at("terms");
	const auto limit = [&](const char *what) {
		const auto t = std::find_if(terms.begin(), terms.end(), [&](const J &x) { return x.at("quantity").at("what") == what; });
		REQUIRE(t != terms.end());
		return t->at("value").get<double>();
	};
	struct Way {
		std::vector<J> steps;
		bool by_chloride; // what stops it: the chloride left, or chalk the acid was too little for
	};
	const std::vector<J> one = put_in("salty", "sodium_chloride", "acid") + put_in("chalky", "calcium_carbonate", "acid") + through("acid", 70);
	const std::vector<J> spent = { pour("acid", "chalky", ACID), stir("chalky", true), wait(240), stir("chalky", false), { { "do", "pour" }, { "from", "chalky" }, { "to", "salty" }, { "all", true } }, tip("chalky", "funnel", "quartz"), stir("salty", true), wait(240), stir("salty", false) };
	// (a hand tips a cup's solids together, GAME_SPEC §13: the chalk the acid was too little for comes over with its sand)
	const std::vector<J> short_of = taken("acid", "salty", 20) + taken("acid", "chalky", 49) + std::vector<J>{ tip("chalky", "funnel", "calcium_carbonate") };
	const std::vector<Way> ways{ { one, true }, { spent + through("salty", 69), true }, { short_of, false } };
	for (const Way &way : ways) {
		const auto l = played(on + way.steps);
		CHECK_FALSE(won(*l));
		CHECK(on_paper(*l, "quartz") > 4.0); // (the sand is all there: what is left in it decides)
		double chalk = 0.0;
		for (const auto &i : l->view().items) {
			chalk += i.id == "funnel" || i.id == "chalky" ? lab::grams(i, "calcium_carbonate") : 0.0;
		}
		MESSAGE("chalk left on the paper and in its cup: " << chalk << " g");
		CHECK((way.by_chloride ? on_paper(*l, "chloride_ion") > 1.5 * limit("chloride_ion") : chalk > 5.0 * limit("calcium_carbonate")));
		if (way.by_chloride) {
			CHECK(won(*played(on + way.steps + rinsed())));
		}
	}
}
