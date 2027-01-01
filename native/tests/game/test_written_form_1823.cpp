// (Stage 1823, docs/TDD_1823_WRITTEN_FORM.md) The puzzles brought to their written form (docs/roadmap/PUZZLE_WALKTHROUGHS.md;
// the Judge's rulings, request 2225): 74 has one acid, 76 no burner, 71 and 72 their gear,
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
nlohmann::json file_of(const std::string &id) {
	return nlohmann::json::parse(pupil::read("data/puzzles/" + id + ".json"));
}

} // namespace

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
