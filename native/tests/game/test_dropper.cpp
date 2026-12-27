// (Stage 1631, GAME_SPEC §13 A dropper) A dropper's press: `drop` lets one drop go off its tip, the drop of the tip's law (Stage 1625), no
// warning; all it holds when that is less; an empty press warns and does nothing (warn, don't refuse); a vessel with no outlet has no tip.
#include <doctest/doctest.h>

#include <cmath>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>

#include <nlohmann/json.hpp>

#include "lab/drops.hpp"
#include "lab/glassware.hpp"
#include "lab/lab.hpp"

#ifndef CHEM_REPO_ROOT
#error "CHEM_REPO_ROOT must name the repository"
#endif

namespace {

using nlohmann::json;

constexpr double TIP_GLASS_CM = 0.1; // (the glass about a tip's bore, lab_impl.hpp's TIP_GLASS)

// 27a's bench with its pipette made a dropper of `g` grams of water, over tube t1 (and the bench's salt jar as a vessel with no outlet)
std::unique_ptr<lab::Lab> bench(double g) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/data/puzzles/full_or_not.json");
	std::ostringstream text;
	text << in.rdbuf();
	json b = json::parse(text.str());
	json kept = json::array();
	for (json &i : b.at("items")) {
		if (i.at("id") == "pipette") {
			i["glassware"] = "dropper";
			i["volume_ml"] = 1.0;
			if (g > 0.0) {
				i["contents"] = json{ { "water", json{ { "g", g } } } };
			} else {
				i.erase("contents");
			}
			i["at"] = json::array({ 30, 20 });
			kept.push_back(i);
		} else if (i.at("id") == "t1") {
			kept.push_back(i);
		}
	}
	b["items"] = kept;
	b.erase("goals");
	std::string why;
	auto l = lab::Lab::open(b.dump(), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l;
}
double grams_of(const lab::Lab &l, const std::string &id) {
	for (const lab::ItemView &v : l.view().items) {
		if (v.id == id) {
			double g = 0.0;
			for (const lab::SubstanceView &s : v.contents) {
				g += s.wall ? 0.0 : s.g; // (the glass is no part of what it holds)
			}
			return g;
		}
	}
	FAIL("no item " << id);
	return 0.0;
}
bool told(const lab::Lab &l, const std::string &item, const std::string &part) {
	for (const lab::Notice &x : l.view().notices) {
		if (x.item == item && x.says.find(part) != std::string::npos) {
			return true;
		}
	}
	return false;
}
double law_g(const lab::glass::Vessel &g) {
	const lab::drops::Liquid of{ 0.0728, 998.2, 1.0e-3 };
	return lab::drops::drop_cm3(of, lab::drops::rim_cm(of, 0.5 * g.tip_bore + TIP_GLASS_CM)) * 0.9982;
}

} // namespace

TEST_CASE("dropper: each press lets one drop of the tip's law go, told nothing (Stage 1631)") {
	const lab::glass::Vessel *g = lab::glass::find("dropper", 1.0);
	REQUIRE(g != nullptr);
	CHECK(g->outlet);
	auto l = bench(0.5);
	const double one = law_g(*g);
	MESSAGE("dropper tip bore " << g->tip_bore * 10.0 << " mm, a drop of water by the law " << one * 1000.0 << " mg");
	CHECK(one * 1000.0 > 25.0);
	CHECK(one * 1000.0 < 60.0);
	std::string why;
	double there = grams_of(*l, "pipette");
	const double tube0 = grams_of(*l, "t1"), start = there;
	for (int press = 1; press <= 5; ++press) {
		CAPTURE(press);
		REQUIRE_MESSAGE(l->command(json{ { "do", "drop" }, { "from", "pipette" }, { "to", "t1" } }.dump(), why), why);
		const double now = grams_of(*l, "pipette");
		CHECK(there - now == doctest::Approx(one).epsilon(0.03));
		CHECK(grams_of(*l, "t1") - tube0 == doctest::Approx(start - now).epsilon(0.03)); // (what the dropper lost is what the tube has)
		CHECK_FALSE(told(*l, "pipette", "one drop"));
		CHECK_FALSE(told(*l, "pipette", "empty"));
		there = now;
	}
}

TEST_CASE("dropper: the last drop is all it holds; an empty press warns and does nothing (Stage 1631)") {
	auto l = bench(0.01); // less than one drop
	std::string why;
	const double tube0 = grams_of(*l, "t1");
	REQUIRE_MESSAGE(l->command(json{ { "do", "drop" }, { "from", "pipette" }, { "to", "t1" } }.dump(), why), why);
	MESSAGE("after the last drop: the dropper holds " << grams_of(*l, "pipette") << " g, the tube gained " << grams_of(*l, "t1") - tube0 << " g");
	CHECK(grams_of(*l, "pipette") < 0.005); // (a film the glass keeps, 3.5 mg: Stage 85's drain; under a drop's 46 mg by a tenth)
	CHECK(grams_of(*l, "t1") - tube0 == doctest::Approx(0.01).epsilon(0.05));
	const double tube = grams_of(*l, "t1");
	REQUIRE_MESSAGE(l->command(json{ { "do", "drop" }, { "from", "pipette" }, { "to", "t1" } }.dump(), why), why); // warned, not refused
	CHECK(told(*l, "pipette", "empty"));
	CHECK(grams_of(*l, "t1") == doctest::Approx(tube));
}

TEST_CASE("dropper: a vessel with no outlet has no tip to drop from (Stage 1631)") {
	auto l = bench(0.5);
	std::string why;
	CHECK_FALSE(l->command(json{ { "do", "drop" }, { "from", "t1" }, { "to", "pipette" } }.dump(), why));
	CHECK(!why.empty());
}
