// (Stage 1991, docs/TDD_1991_THE_STUBBORN_CUP.md) puzzle 54b: vinegar half spent keeps its pH against a strong acid and then a strong base
#include "lab/conditions.hpp"
#include "lab/lab.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <memory>
#include <string>

using nlohmann::json;

namespace {

struct Cup {
	std::unique_ptr<lab::Lab> l;
	Cup() {
		std::string why;
		l = lab::Lab::open(pupil::read("data/puzzles/stubborn_cup.json"), why);
		REQUIRE_MESSAGE(l != nullptr, why);
	}
	void must(const json &c) {
		std::string why;
		REQUIRE_MESSAGE(l->command(c.dump(), why), c.dump() << ": " << why);
	}
	void pour(const char *from, double ml = 0.0) {
		json c = { { "do", "pour" }, { "from", from }, { "to", "cup" } };
		if (ml > 0.0) {
			c["ml"] = ml;
		} else {
			c["all"] = true;
		}
		must(c);
		must({ { "do", "wait" }, { "seconds", 5 } });
	}
	void begin(double soda_ml) {
		pour("vinegar", 25.0);
		if (soda_ml > 0.0) {
			pour("soda", soda_ml);
		}
		must({ { "do", "stir" }, { "vessel", "cup" }, { "on", true } });
		must({ { "do", "wait" }, { "seconds", 5 } });
	}
	// which of its two goals are met: "", "A", "B" or "AB"
	std::string met() const {
		const lab::LabView v = l->view();
		REQUIRE(v.goals.size() == 2);
		return std::string(v.goals[0].met ? "A" : "") + (v.goals[1].met ? "B" : "");
	}
};

} // namespace

TEST_CASE("stubborn cup: vinegar with half the soda it can take holds against the acid, and then against the base (Stage 1991)") {
	for (const double soda : { 9.0, 10.0, 11.0 }) {
		CAPTURE(soda);
		Cup c;
		c.begin(soda);
		CHECK(c.met() == "");
		c.pour("dose_acid");
		CHECK(c.met() == "A");
		c.pour("dose_base");
		CHECK(c.met() == "AB");
	}
}

TEST_CASE("stubborn cup: vinegar alone falls to the acid and is not saved by the base; with all its soda it falls to the base (Stage 1991)") {
	for (const double soda : { 0.0, 5.0, 7.0 }) {
		CAPTURE(soda);
		Cup c;
		c.begin(soda);
		c.pour("dose_acid");
		CHECK(c.met() == "");
		c.pour("dose_base");
		CHECK(c.met() == "");
	}
	for (const double soda : { 13.0, 16.0 }) {
		CAPTURE(soda);
		Cup c;
		c.begin(soda);
		c.pour("dose_acid");
		CHECK(c.met() == "A");
		c.pour("dose_base");
		CHECK(c.met() == "A");
	}
}

TEST_CASE("stubborn cup: no dose left out, none in the other order, and soda is not the strong base (Stage 1991)") {
	{
		Cup c;
		c.begin(10.0);
		c.pour("dose_base");
		CHECK(c.met() == "");
		c.pour("dose_acid");
		CHECK(c.met() == "");
	}
	for (const double soda : { 15.0, 17.0, 19.0 }) {
		CAPTURE(soda);
		Cup c;
		c.begin(soda);
		c.pour("dose_acid");
		CHECK(c.met() == "A");
	}
}

TEST_CASE("stubborn cup: with dye in it neither goal is met, and its pH and what it holds are not told (Stage 1991)") {
	Cup c;
	c.begin(10.0);
	c.pour("dye", 1.0);
	c.pour("dose_acid");
	c.pour("dose_base");
	CHECK(c.met() == "");
	const json b = json::parse(pupil::read("data/puzzles/stubborn_cup.json"));
	const json hides = b.at("limits").at("secret").at(0).at("hides");
	for (const char *what : { "contents", "ph", "conductivity" }) {
		CHECK_MESSAGE(std::find(hides.begin(), hides.end(), what) != hides.end(), what);
	}
	CHECK(std::find(hides.begin(), hides.end(), "volume") == hides.end()); // (the burette's scale is the means)
}
