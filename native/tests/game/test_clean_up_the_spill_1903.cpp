// (Stage 1903, docs/TDD_1903_CLEAN_UP_THE_SPILL.md) puzzle 42: acid spilled on sand, rinsed out a little at a time, used up by a powder whose
// spare is filtered off, and boiled to a dry salt. The written way wins with room; each slip fails by its own figure.
#include "lab/lab.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <memory>
#include <string>
#include <vector>

namespace {

using json = nlohmann::json;

struct Way {
	std::vector<double> rinses = { 20, 20, 20 };
	double powder_g = 8; // of 8
	bool filtered = true;
	double boiled_s = 900, valve = 1; // (the gentle flame is the written solution's: PZ1 plays it)
};

void must(lab::Lab &l, const json &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c.dump(), why), c.dump() << ": " << why);
}
double grams(const lab::Lab &l, const std::string &id, const std::string &species) {
	for (const lab::ItemView &v : l.view().items) {
		if (v.id == id) {
			return lab::grams(v, species);
		}
	}
	FAIL("no " << id);
	return 0.0;
}
bool met(const lab::Lab &l, const std::string &goal) {
	for (const lab::Goal &g : l.view().goals) {
		if (g.id == goal) {
			return g.met;
		}
	}
	FAIL("no goal " << goal);
	return false;
}
bool told(const lab::Lab &l, const std::string &spoil) {
	for (const lab::Goal &s : l.view().spoils) {
		if (s.id == spoil) {
			return s.met || s.reached;
		}
	}
	FAIL("no spoil " << spoil);
	return false;
}
void wait(lab::Lab &l, double s) {
	must(l, { { "do", "wait" }, { "seconds", s } });
}
std::unique_ptr<lab::Lab> rinsed(const std::vector<double> &rinses) {
	std::string why;
	auto l = lab::Lab::open(pupil::read("data/puzzles/clean_up_the_spill.json"), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	must(*l, { { "do", "attach" }, { "item", "funnel" }, { "to", "flask" } });
	must(*l, { { "do", "pour" }, { "from", "spill" }, { "to", "funnel" }, { "all", true } });
	must(*l, { { "do", "tip" }, { "from", "spill" }, { "to", "funnel" }, { "species", "quartz" }, { "all", true } });
	wait(*l, 60);
	for (const double ml : rinses) {
		must(*l, { { "do", "pour" }, { "from", "water" }, { "to", "funnel" }, { "ml", ml } });
		wait(*l, 60);
	}
	return l;
}
std::unique_ptr<lab::Lab> played(const Way &way) {
	auto l = rinsed(way.rinses);
	must(*l, { { "do", "detach" }, { "item", "funnel" } });
	must(*l, { { "do", "tip" }, { "from", "powder" }, { "to", "flask" }, { "species", "magnesium_carbonate" }, { "g", way.powder_g } });
	must(*l, { { "do", "stir" }, { "vessel", "flask" }, { "on", true } });
	wait(*l, 300);
	if (way.filtered) {
		must(*l, { { "do", "attach" }, { "item", "funnel_2" }, { "to", "dish" } });
		must(*l, { { "do", "pour" }, { "from", "flask" }, { "to", "funnel_2" }, { "all", true } });
		wait(*l, 200);
		must(*l, { { "do", "detach" }, { "item", "funnel_2" } });
	} else {
		must(*l, { { "do", "pour" }, { "from", "flask" }, { "to", "dish" }, { "all", true } });
		must(*l, { { "do", "tip" }, { "from", "flask" }, { "to", "dish" }, { "species", "magnesium_carbonate" }, { "all", true } });
	}
	must(*l, { { "do", "heat" }, { "burner", "burner" }, { "vessel", "dish" } });
	must(*l, { { "do", "valve" }, { "burner", "burner" }, { "to", way.valve } });
	wait(*l, way.boiled_s);
	return l;
}

} // namespace

TEST_CASE("clean up the spill: rinsed little and often, the spare powder filtered off and boiled dry wins, each limit with half as much room again; the flame left on full changes nothing (Stage 1903)") {
	auto l = played(Way{});
	CHECK(met(*l, "sand"));
	CHECK(met(*l, "salt"));
	CHECK_FALSE(told(*l, "water_used"));
	CHECK(1.5 * grams(*l, "funnel", "sulfuric_acid_aq") < 0.065);
	CHECK(grams(*l, "dish", "magnesium_sulfate_monohydrate") > 2.6);
	// (spare powder, dried: hydroxide, and oxide from it where the flame stays on)
	CHECK(1.49 * (grams(*l, "dish", "magnesium_hydroxide") + 1.447 * grams(*l, "dish", "magnesium_oxide")) < 0.53);
	CHECK(grams(*rinsed({ 10, 10, 10, 10, 10, 10 }), "funnel", "sulfuric_acid_aq") < 0.02); // more often still: cleaner
}

TEST_CASE("clean up the spill: the water in one rinse or two leaves acid in the sand, and the water used up is told (Stage 1903)") {
	for (const std::vector<double> &rinses : { std::vector<double>{ 60 }, std::vector<double>{ 30, 30 } }) {
		auto l = rinsed(rinses);
		wait(*l, 60);
		CAPTURE(rinses.size());
		CHECK_FALSE(met(*l, "sand"));
		CHECK(grams(*l, "funnel", "sulfuric_acid_aq") > 1.15 * 0.065);
		CHECK(told(*l, "water_used"));
	}
}

TEST_CASE("clean up the spill: too little powder, its spare left in, or stopped before it is dry is no clean dry salt (Stage 1903)") {
	Way way;
	way.powder_g = 2;
	auto little = played(way);
	CHECK_FALSE(met(*little, "salt"));
	CHECK(grams(*little, "dish", "sulfuric_acid_aq") > 0.3); // acid yet

	for (const double powder : { 4.0, 8.0 }) {
		CAPTURE(powder);
		Way all;
		all.powder_g = powder;
		all.filtered = false;
		auto l = played(all);
		CHECK(grams(*l, "dish", "water") < 0.05); // dry, and still
		CHECK_FALSE(met(*l, "salt"));
	}

	Way wet;
	wet.boiled_s = 60;
	auto early = played(wet);
	CHECK_FALSE(met(*early, "salt"));
	CHECK(grams(*early, "dish", "water") > 20.0);
}
