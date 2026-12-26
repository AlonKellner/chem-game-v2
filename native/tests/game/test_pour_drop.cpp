// (Stage 1561) The least a hand's pour gives (GAME_SPEC §13, §11 Drops): nothing smaller than one pourable drop of that liquid
// off that lip (Tate's law, Stage 174, `lip_drop_m3`). A request under it pours the drop (or all there is), told as a
// warning once, not refused (the user's rule: warn, don't refuse); a request over it is poured as asked (a floor, not whole
// drops); matter is conserved. The drop follows the liquid: its surface tension, its density, at its own temperature.
#include <doctest/doctest.h>

#include <cmath>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>

#include <nlohmann/json.hpp>

#include "lab/contents.hpp"
#include "lab/lab.hpp"

namespace {

using nlohmann::json;

// ammine's bench: a bottle of water and one of ethanol over an empty flask; `celsius` is what the bottles stand at
std::unique_ptr<lab::Lab> bench(double celsius) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/data/benches/ammine.json");
	std::ostringstream text;
	text << in.rdbuf();
	json b = json::parse(text.str());
	for (json &i : b.at("items")) {
		if (i.at("id") == "water" || i.at("id") == "ethanol") {
			i["celsius"] = celsius;
		}
	}
	std::string why;
	auto l = lab::Lab::open(b.dump(), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l;
}
void ok(lab::Lab &l, const json &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c.dump(), why), c.dump() << ": " << why);
}
double grams(const lab::Lab &l, const std::string &id, const std::string &species) {
	for (const lab::ItemView &v : l.view().items) {
		if (v.id == id) {
			double g = 0.0;
			for (const lab::SubstanceView &s : v.contents) {
				g += s.species == species ? s.g : 0.0;
			}
			return g;
		}
	}
	FAIL("no item " << id);
	return 0.0;
}
// the grams of a species that a pour of `ml` from `from` puts in the flask
double poured(double celsius, const std::string &from, const std::string &species, double ml, int times = 1) {
	auto l = bench(celsius);
	for (int k = 0; k < times; ++k) {
		ok(*l, { { "do", "pour" }, { "from", from }, { "to", "flask" }, { "ml", ml } });
	}
	return grams(*l, "flask", species);
}
double notices_about(const lab::Lab &l, const std::string &item) {
	double n = 0.0;
	for (const lab::Notice &x : l.view().notices) {
		n += x.item == item && x.says.find("one drop") != std::string::npos ? 1.0 : 0.0;
	}
	return n;
}

} // namespace

TEST_CASE("pour drop: a pour under one drop gives one drop of that liquid off its lip, not nothing and not what was asked (Stage 1561)") {
	// (a water drop off a bottle's lip is a few hundredths of a mL: 0.079 mL at a brim; 20 C, 0.998 g/mL)
	const double least = poured(20.0, "water", "water", 0.01);
	MESSAGE("a bottle's lip: water 20 C one drop = " << least / 0.9982 << " mL");
	CHECK(least / 0.9982 == doctest::Approx(0.079).epsilon(0.05)); // (Chem: 0.079 mL of water at a brim)
	CHECK(poured(20.0, "water", "water", 0.05) == doctest::Approx(least).epsilon(1e-6)); // anything under a drop is one drop
	CHECK(poured(20.0, "water", "water", 0.02) == doctest::Approx(least).epsilon(1e-6));
}

TEST_CASE("pour drop: the drop follows the liquid and its temperature: spirit's is under water's, and hot water's under cold's (Stage 1561)") {
	const double water = poured(20.0, "water", "water", 0.001);
	const double spirit = poured(20.0, "ethanol", "ethanol", 0.001);
	MESSAGE("ethanol 20 C one drop = " << spirit / 0.7893 << " mL, water 60 C " << poured(60.0, "water", "water", 0.001) / 0.9832 << " mL");
	CHECK(spirit > 0.0);
	CHECK(spirit < water * 0.7); // (a spirit's drop is under half of water's: its tension 22 against 72 mN/m, its density 0.79)
	// (60 C is under ethanol's boiling point, 78.4 C; both at 20 and at 60)
	CHECK(poured(60.0, "water", "water", 0.001) < water);
	CHECK(poured(60.0, "ethanol", "ethanol", 0.001) < spirit);
}

TEST_CASE("pour drop: a floor, not whole drops: a request over a drop is poured as asked; a hair under it is the drop (Stage 1561)") {
	const double drop = poured(20.0, "water", "water", 0.001);
	CHECK(poured(20.0, "water", "water", 0.1) == doctest::Approx(0.1 * 0.9982).epsilon(0.03)); // 0.1 mL is 0.1 mL (a hand's wet lip keeps a hair), though 1.3 drops
	CHECK(poured(20.0, "water", "water", 2.0) == doctest::Approx(2.0 * 0.9982).epsilon(0.03));
	CHECK(poured(20.0, "water", "water", drop / 0.9982 * (1.0 + 1e-6)) == doctest::Approx(drop).epsilon(1e-4)); // exactly a drop is a drop
}

TEST_CASE("pour drop: told once as a warning, folded (14 pours are one line), and matter is conserved (Stage 1561)") {
	auto l = bench(20.0);
	const double before = grams(*l, "water", "water") + grams(*l, "flask", "water");
	for (int k = 0; k < 14; ++k) {
		ok(*l, { { "do", "pour" }, { "from", "water" }, { "to", "flask" }, { "ml", 0.05 } });
	}
	CHECK(notices_about(*l, "water") == 1.0);
	CHECK(grams(*l, "water", "water") + grams(*l, "flask", "water") == doctest::Approx(before).epsilon(1e-4)); // (what wets the lip and the air is not in the glasses)
	CHECK(grams(*l, "flask", "water") > 14 * 0.04);
}

TEST_CASE("pour drop: a vessel holding less than one drop gives what it has, and an \"all\" pour is left as it was (Stage 1561)") {
	auto l = bench(20.0);
	ok(*l, { { "do", "pour" }, { "from", "water" }, { "to", "flask" }, { "ml", 290.0 } });
	const double left = grams(*l, "water", "water"); // (a few mL of water, more than a drop)
	REQUIRE(left > 1.0);
	ok(*l, { { "do", "pour" }, { "from", "water" }, { "to", "flask" }, { "all", true } });
	CHECK(grams(*l, "water", "water") == doctest::Approx(0.0).epsilon(1e-9));
	CHECK(grams(*l, "flask", "water") == doctest::Approx(290.0 * 0.9982 + left).epsilon(0.02));
	CHECK(notices_about(*l, "water") == 0.0); // "all" is no request under a drop
}

TEST_CASE("pour drop: less than a drop left in the vessel, a small request gives what is there and no more (Stage 1561)") {
	auto l = bench(20.0);
	ok(*l, { { "do", "pour" }, { "from", "water" }, { "to", "flask" }, { "ml", 300.0 / 0.9982 - 0.02 / 0.9982 - 0.001 } });
	const double left = grams(*l, "water", "water");
	REQUIRE(left > 0.0);
	REQUIRE(left < 0.04); // (under one drop)
	const double all = grams(*l, "water", "water") + grams(*l, "flask", "water");
	ok(*l, { { "do", "pour" }, { "from", "water" }, { "to", "flask" }, { "ml", 0.01 } });
	CHECK(grams(*l, "water", "water") == doctest::Approx(0.0).epsilon(1e-9));
	CHECK(grams(*l, "flask", "water") == doctest::Approx(all).epsilon(1e-9)); // all there was, conserved
}
