// (Stage 1806; the user's list, "unseeded", 2026-12-29: the riddle must need its premise) "Where a crystal starts" is won with its seed and
// not without: the water is thin enough, and the ice little enough, that the bath warms before a crystal starts by itself. The edge is the
// first-speck law's (a stand-in, data/estimators.json): a law that moves it fails here, and the bench is measured again.
#include "lab/conditions.hpp"
#include "lab/lab.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <memory>
#include <optional>
#include <string>

namespace {

using nlohmann::json;

// the puzzle's bench, its ice times `ice`
std::unique_ptr<lab::Lab> bench(double ice = 1.0) {
	json b = json::parse(pupil::read("data/puzzles/first_crystal.json"));
	for (json &i : b.at("items")) {
		if (i.at("id") == "bath") {
			json &g = i.at("contents").at("ice").at("g");
			g = g.get<double>() * ice;
		}
	}
	std::string why;
	auto l = lab::Lab::open(b.dump(), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l;
}
void run(lab::Lab &l, const json &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c.dump(), why), c.dump() << ": " << why);
}
json wait_s(double s) {
	return { { "do", "wait" }, { "seconds", s } };
}
double solid(const lab::Lab &l, const std::string &id) {
	for (const lab::ItemView &i : l.view().items) {
		if (i.id == id) {
			return lab::grams(i, "potassium_nitrate");
		}
	}
	return -1.0;
}
bool met(const lab::Lab &l, const std::string &id) {
	for (const lab::Goal &g : l.view().goals) {
		if (g.id == id) {
			return g.met;
		}
	}
	FAIL("no goal " << id);
	return false;
}
// into the ice, cooled so long, a dish tipped in (or none), stirred from then on
std::unique_ptr<lab::Lab> started(double cool_s, const char *dish, double ice = 1.0) {
	auto l = bench(ice);
	run(*l, { { "do", "stand" }, { "item", "cup" }, { "in", "bath" } });
	if (cool_s > 0.0) {
		run(*l, wait_s(cool_s));
	}
	if (dish != nullptr) {
		run(*l, { { "do", "tip" }, { "from", dish }, { "to", "cup" }, { "species", std::string(dish) == "salt_grain" ? "sodium_chloride" : "potassium_nitrate" }, { "all", true } });
	}
	run(*l, { { "do", "stir" }, { "vessel", "cup" }, { "on", true } });
	return l;
}

} // namespace

// ctest: threads 1
TEST_CASE("puzzle Where a crystal starts: no seed, or the table salt, and two hours of stirring: never 0.1 g, with a tenth more ice too (Stage 1806)") {
	for (const double ice : { 1.0, 1.1 }) {
		for (const auto &[cool, dish] : { std::pair<double, const char *>{ 0.0, nullptr }, { 600.0, nullptr }, { 600.0, "salt_grain" } }) {
			auto l = started(cool, dish, ice);
			double most = 0.0;
			for (int k = 0; k < 24; ++k) {
				run(*l, wait_s(300));
				most = std::max(most, solid(*l, "cup"));
			}
			MESSAGE("ice times " << ice << ", cooled " << cool << " s, " << std::string(dish == nullptr ? "no seed" : dish) << ": at most " << most << " g");
			CHECK(most < 0.1);
			CHECK_FALSE(met(*l, "grown"));
		}
	}
}

TEST_CASE("puzzle Where a crystal starts: seeded after 5, 10 or 20 minutes of cold and stirred 15 to 40, both goals are met with a fifth to spare, the cup poured in one go (Stage 1806)") {
	for (const double cool : { 300.0, 600.0, 1200.0 }) {
		for (const double stirred : { 900.0, 1500.0, 2400.0 }) {
			CAPTURE(cool);
			CAPTURE(stirred);
			auto l = started(cool, "saltpetre_grain");
			run(*l, wait_s(stirred));
			run(*l, { { "do", "stir" }, { "vessel", "cup" }, { "on", false } });
			const double came = solid(*l, "cup");
			CHECK(came > 1.2 * 2.0); // (2.0 and 1.4 g were the goals; 1.4 and 1.2 since Stage 1816)
			CHECK(met(*l, "grown"));
			run(*l, { { "do", "place" }, { "item", "cup" }, { "at", { 5, 22 } } });
			run(*l, { { "do", "attach" }, { "item", "funnel" }, { "to", "flask" } });
			run(*l, { { "do", "pour" }, { "from", "cup" }, { "to", "funnel" }, { "all", true } });
			if (solid(*l, "cup") > 0.01) {
				run(*l, { { "do", "tip" }, { "from", "cup" }, { "to", "funnel" }, { "species", "potassium_nitrate" }, { "all", true } });
			}
			run(*l, wait_s(120));
			const double pure = lab::measure(l->view(), lab::Quantity{ "funnel", "potassium_nitrate", "purity" }).value_or(0.0);
			MESSAGE("cooled " << cool << " s, stirred " << stirred << " s: " << came << " g grown, " << solid(*l, "funnel") << " g on the paper, " << pure << " %");
			CHECK(solid(*l, "funnel") > 1.4 * 1.4);
			CHECK(pure > 1.2 * 40.0);
			CHECK(met(*l, "grown"));
			CHECK(met(*l, "crystals"));
		}
	}
}

TEST_CASE("puzzle Where a crystal starts: an hour in the bath is not too long for a seeded cup; the seed in warm water dissolves, and the cup can still be won (Stage 1806)") {
	for (const double cool : { 300.0, 600.0, 1200.0 }) {
		CAPTURE(cool);
		auto l = started(cool, "saltpetre_grain");
		run(*l, wait_s(3600.0 - cool));
		MESSAGE("an hour in the bath, seeded at " << cool << " s: " << solid(*l, "cup") << " g");
		CHECK(met(*l, "grown"));
	}
	auto warm = started(0.0, "saltpetre_grain");
	run(*warm, wait_s(900));
	CHECK(solid(*warm, "cup") < 0.01);
	bool came = false;
	for (int k = 0; k < 12; ++k) {
		run(*warm, wait_s(300));
		came = came || met(*warm, "grown");
	}
	CHECK(came);
}

TEST_CASE("puzzle Where a crystal starts: with the lower share asked on the paper, no cup without the seed meets either goal once it is filtered: still or stirred, with the table salt or not, 15 minutes to an hour (Stage 1822)") {
	struct Way {
		const char *dish;
		bool stirred;
		double seconds;
	};
	for (const Way &w : { Way{ nullptr, false, 900 }, Way{ nullptr, false, 3600 }, Way{ nullptr, true, 1800 }, Way{ nullptr, true, 3600 }, Way{ "salt_grain", true, 900 }, Way{ "salt_grain", true, 3600 } }) {
		auto l = started(600.0, w.dish);
		const json off = { { "do", "stir" }, { "vessel", "cup" }, { "on", false } };
		if (!w.stirred) { // (started() stirs)
			run(*l, off);
		}
		run(*l, wait_s(w.seconds));
		if (w.stirred) {
			run(*l, off);
		}
		run(*l, { { "do", "place" }, { "item", "cup" }, { "at", { 5, 22 } } });
		run(*l, { { "do", "attach" }, { "item", "funnel" }, { "to", "flask" } });
		run(*l, { { "do", "pour" }, { "from", "cup" }, { "to", "funnel" }, { "all", true } });
		run(*l, wait_s(120)); // (as the seeded cups' paper; about 25 minutes there trip T1, a fault of the kernel's: the error ledger, 2027-01-01)
		CHECK_FALSE(met(*l, "grown"));
		CHECK_FALSE(met(*l, "crystals"));
		const double pure = lab::measure(l->view(), lab::Quantity{ "funnel", "potassium_nitrate", "purity" }).value_or(0.0);
		MESSAGE(std::string(w.dish == nullptr ? "no seed" : w.dish) << (w.stirred ? ", stirred " : ", still ") << w.seconds << " s: " << solid(*l, "funnel") << " g on the paper, " << pure << " %");
	}
}
