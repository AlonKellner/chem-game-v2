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
// so much of a liquid into a cup, stirred three minutes, and the cup with its sand over the paper
std::vector<J> taken(const char *liquid, const char *cup, double ml = 50) {
	return { pour(liquid, cup, ml), stir(cup, true), wait(180), stir(cup, false), { { "do", "pour" }, { "from", cup }, { "to", "funnel" }, { "all", true } },
		tip(cup, "funnel", "quartz"), wait(120) };
}
std::vector<J> rinsed(const char *liquid = "water") {
	return { pour(liquid, "funnel", 20), wait(120) };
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
			CHECK(lab::grams(i, "sodium_chloride") + lab::grams(i, "calcium_carbonate") > 1.9);
		}
	}
	CHECK(all > 1.2 * asked->at("value").get<double>()); // (a hand leaves 3 % of it behind: a fifth to spare)
}

TEST_CASE("puzzle nothing_takes: won where water took the salt and acid the chalk, in either order, and where acid took both and water rinsed them (Stage 1801)") {
	const std::vector<J> on{ SET_UP };
	CHECK(won(*played(on + taken("water", "salty") + taken("acid", "chalky") + rinsed())));
	CHECK(won(*played(on + taken("acid", "chalky") + taken("water", "salty") + rinsed())));
	CHECK(won(*played(on + taken("acid", "chalky") + taken("acid", "salty", 40) + rinsed()))); // (the sand was left by it, and the water was needed)
	// both piles in one cup, the acid over them
	CHECK(won(*played(on + std::vector<J>{ tip("salty", "chalky", "quartz"), tip("salty", "chalky", "sodium_chloride") } + taken("acid", "chalky") + rinsed())));
}

TEST_CASE("puzzle nothing_takes: not won by one cup alone, by the dry piles, by water alone, or with each liquid in the other's cup (Stage 1801)") {
	const std::vector<J> on{ SET_UP };
	CHECK_FALSE(won(*played(on + taken("water", "salty") + rinsed())));
	CHECK_FALSE(won(*played(on + taken("acid", "chalky") + rinsed())));
	CHECK_FALSE(won(*played(on + std::vector<J>{ tip("salty", "funnel", "quartz"), tip("salty", "funnel", "sodium_chloride"), tip("chalky", "funnel", "quartz"), tip("chalky", "funnel", "calcium_carbonate"), wait(5) })));
	// (a hand tips a dry mixture over whole, "tip in the solid": the chalk comes with its sand)
	const std::vector<J> chalk_over{ tip("chalky", "funnel", "calcium_carbonate") };
	CHECK_FALSE(won(*played(on + taken("water", "salty") + taken("water", "chalky") + chalk_over + rinsed())));
	CHECK_FALSE(won(*played(on + taken("acid", "salty") + taken("water", "chalky") + chalk_over + rinsed())));
}

// (the user, 2026-12-27: "the salt does dissolve in the acid [...] It kind of defeats the purpose of having both water and acid.")
TEST_CASE("puzzle nothing_takes: acid alone does not win, nor does any way unrinsed or rinsed with the acid; the water has its own work (Stage 1801, the point of Stage 1677)") {
	const std::vector<J> on{ SET_UP };
	const double most = 0.04; // g of chloride: the goal's own limit, held to the bench below
	const J terms = J::parse(pupil::read("data/puzzles/nothing_takes.json")).at("goals").at(0).at("terms");
	CHECK(std::any_of(terms.begin(), terms.end(), [&](const J &t) { return t.at("quantity").at("what") == "chloride_ion" && t.at("compare") == "at_most" && t.at("value") == most; }));
	const std::vector<std::vector<J>> ways{
		taken("water", "salty") + taken("acid", "chalky"),
		taken("acid", "chalky") + taken("water", "salty"),
		taken("acid", "salty", 30) + taken("acid", "chalky"),
	};
	for (const std::vector<J> &way : ways) {
		for (const char *by : { "nothing", "acid", "water" }) {
			CAPTURE(by);
			const auto l = played(on + way + (std::string(by) == "nothing" ? std::vector<J>{} : rinsed(by)));
			const bool water = std::string(by) == "water";
			CHECK(won(*l) == water);
			CHECK(on_paper(*l, "quartz") > 4.0); // (the sand is all there: what is left in it decides)
			CHECK((water ? on_paper(*l, "chloride_ion") * 1.5 < most : on_paper(*l, "chloride_ion") > 1.5 * most));
		}
	}
}
