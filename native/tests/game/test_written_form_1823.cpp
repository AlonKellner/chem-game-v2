// (Stage 1823, docs/TDD_1823_WRITTEN_FORM.md) The puzzles brought to their written form (docs/roadmap/PUZZLE_WALKTHROUGHS.md;
// the Judge's rulings, request 2225): 43's order is asked by its goals, 74 has one acid, 76 no burner, 71 and 72 their gear,
// 58 hides what forms, 75's label names magnesium's nature, 40's goal its formula, 38 and 41 a pipette.
#include "lab/conditions.hpp"
#include "lab/lab.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <memory>
#include <string>
#include <vector>

namespace {

std::unique_ptr<lab::Lab> bench_of(const std::string &id) {
	std::string why;
	auto l = lab::Lab::open(pupil::read("data/puzzles/" + id + ".json"), why);
	REQUIRE_MESSAGE(l != nullptr, id << ": " << why);
	return l;
}
void must(lab::Lab &l, const nlohmann::json &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c.dump(), why), c.dump() << ": " << why);
}
// poured into 43's cup, and half a minute for the colour
void pour_in(lab::Lab &l, const char *from, double ml) {
	must(l, { { "do", "pour" }, { "from", from }, { "to", "cup" }, { "ml", ml } });
	must(l, { { "do", "wait" }, { "seconds", 30 } });
}
// which of the goals are met, in their order: "x" met, "." not
std::string met(const lab::Lab &l) {
	std::string out;
	for (const lab::Goal &g : l.view().goals) {
		out += g.met ? "x" : ".";
	}
	return out;
}
bool spoilt(const lab::Lab &l) {
	const auto s = l.view().spoils;
	return std::any_of(s.begin(), s.end(), [](const lab::Goal &g) { return g.spoilt; });
}
nlohmann::json file_of(const std::string &id) {
	return nlohmann::json::parse(pupil::read("data/puzzles/" + id + ".json"));
}

} // namespace

TEST_CASE("puzzles: 43 asks blue, then yellow, then blue again, each in its turn; the first two stay met once met (Stage 1823)") {
	auto l = bench_of("blue_yellow_blue");
	CHECK(met(*l) == "...");
	pour_in(*l, "soda", 4);
	CHECK(met(*l) == "x..");
	pour_in(*l, "acid", 6);
	CHECK(met(*l) == "xx.");
	pour_in(*l, "soda", 4);
	CHECK(met(*l) == "xxx");
	CHECK_FALSE(spoilt(*l));
}

TEST_CASE("puzzles: 43 with a little acid first never solves, whatever follows, and the bench says so; a drop of acid after the blue does not spoil it (Stage 1823)") {
	auto l = bench_of("blue_yellow_blue");
	pour_in(*l, "acid", 2);
	CHECK(spoilt(*l));
	pour_in(*l, "soda", 4);
	CHECK(met(*l) == ".xx"); // (yellow with acid, then blue with acid: the blue before any acid is what is missing)
	pour_in(*l, "acid", 4);
	pour_in(*l, "soda", 4);
	CHECK(met(*l) == ".xx");
	// blue, and a drop of acid that does not turn it: no goal is lost, the yellow is still to come
	auto drop = bench_of("blue_yellow_blue");
	pour_in(*drop, "soda", 4);
	pour_in(*drop, "acid", 0.5);
	CHECK(met(*drop) == "x..");
	CHECK_FALSE(spoilt(*drop));
	pour_in(*drop, "acid", 5);
	pour_in(*drop, "soda", 4);
	CHECK(met(*drop) == "xxx");
}

TEST_CASE("puzzles: the written benches: 74 has one acid, of 1 M; 76 no burner; 71 and 72 their gear; 58 hides what forms; 38 and 41 a pipette; 75's label tells of magnesium (Stage 1823)") {
	const nlohmann::json red = file_of("red_out_of_black");
	int acids = 0;
	for (const auto &i : red.at("items")) {
		if (i.value("label", "").find("acid") == std::string::npos) {
			continue;
		}
		++acids;
		const auto &c = i.at("contents");
		CHECK(c.at("hydrochloric_acid_aq").at("mol").get<double>() / (c.at("water").at("g").get<double>() / 1000.0) == doctest::Approx(1.0));
	}
	CHECK(acids == 1);
	const nlohmann::json metals = file_of("three_metals"), not_that = file_of("not_that_one"); // (named: a loop over a temporary's part reads what is gone)
	REQUIRE(metals.at("items").size() > 3);
	for (const auto &i : metals.at("items")) {
		CHECK(i.at("kind") != "burner");
	}
	for (const char *id : { "base_leaves", "ammonia_keeps_copper" }) {
		CAPTURE(id);
		auto l = bench_of(id);
		CHECK(l->view().gear.size() == 4);
		must(*l, { { "do", "wear" }, { "gear", "gas_mask" } });
	}
	CHECK(bench_of("four_salts")->view().products_hidden);
	for (const char *id : { "acid_water_base", "four_clear_cups" }) {
		CAPTURE(id);
		const auto items = bench_of(id)->view().items;
		CHECK(std::count_if(items.begin(), items.end(), [](const lab::ItemView &i) { return i.glassware == "pipette"; }) == 1);
	}
	int told = 0;
	for (const auto &i : not_that.at("items")) {
		told += i.dump().find("magnesium: like iron in acid") != std::string::npos ? 1 : 0;
	}
	CHECK(told == 2);
}
