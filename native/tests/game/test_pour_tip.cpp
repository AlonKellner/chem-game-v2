// (Stage 1625) The least a pour gives, off an outlet's own tip (GAME_SPEC §13 "A pour's least", §11 Drops, Stage 174): a pour
// request under one drop, from a vessel with a delivery outlet (a pipette, a burette), gives the drop that hangs from the outlet's tip (its
// bore and the glass about it, Tate's law with Harkins and Brown's factor), not the drop of a wide lip: one law for every delivery
// outlet, a finer tip a smaller drop; a funnel's stem is none, and a funnel's least is the lip's. Told as a warning once (warn, don't refuse). The expected drop is the law's own, from the glassware's tip.
#include <doctest/doctest.h>

#include <cmath>
#include <cstdlib>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>

#include <nlohmann/json.hpp>

#include "lab/drops.hpp"
#include "lab/glassware.hpp"
#include "lab/lab.hpp"

namespace {

using nlohmann::json;

constexpr double TIP_GLASS_CM = 0.1; // (the glass about a tip's bore, lab_impl.hpp's TIP_GLASS)

// 27a's bench with its pipette of `nominal` mL holding `g` grams of `liquid`, over a tube
std::unique_ptr<lab::Lab> bench(const std::string &kind, double nominal, const std::string &liquid, double g) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/data/puzzles/full_or_not.json");
	std::ostringstream text;
	text << in.rdbuf();
	json b = json::parse(text.str());
	json kept = json::array();
	for (json &i : b.at("items")) {
		if (i.at("id") == "pipette") {
			i["glassware"] = kind;
			i["volume_ml"] = nominal;
			i["contents"] = json{ { liquid, json{ { "g", g } } } };
			kept.push_back(i);
		} else if (i.at("id") == "t1") {
			kept.push_back(i);
		}
	}
	b["items"] = kept;
	b.erase("goals");
	std::string why;
	// (a taller pipette stands where its height fits the grid: the first row that opens)
	for (const int row : { 29, 26, 23, 20, 17, 14, 11, 8, 5, 2 }) {
		for (json &i : b.at("items")) {
			if (i.at("id") == "pipette") {
				i["at"] = json::array({ 30, row });
			}
		}
		if (auto l = lab::Lab::open(b.dump(), why)) {
			return l;
		}
	}
	FAIL("the pipette stands nowhere: " << why);
	return nullptr;
}
// the drop (mL) the lab says one pour under a drop gives from the pipette, and what left it (g)
struct Drop {
	double told_ml = 0.0, left_g = 0.0;
};
double grams_of(const lab::Lab &l, const std::string &id) {
	for (const lab::ItemView &v : l.view().items) {
		if (v.id == id) {
			double g = 0.0;
			for (const lab::SubstanceView &s : v.contents) {
				g += s.g;
			}
			return g;
		}
	}
	FAIL("no item " << id);
	return 0.0;
}
Drop drop_of(const std::string &kind, double nominal, const std::string &liquid, double g) {
	auto l = bench(kind, nominal, liquid, g);
	const double before = grams_of(*l, "pipette");
	std::string why;
	REQUIRE_MESSAGE(l->command(json{ { "do", "pour" }, { "from", "pipette" }, { "to", "t1" }, { "ml", 1e-5 } }.dump(), why), why);
	Drop d;
	d.left_g = before - grams_of(*l, "pipette");
	for (const lab::Notice &x : l->view().notices) {
		const size_t at = x.says.find("one drop: ");
		if (x.item == "pipette" && at != std::string::npos) {
			d.told_ml = std::atof(x.says.c_str() + at + 10);
		}
	}
	return d;
}
// Tate's law, corrected, at the glassware's own tip, for water at 20 C (72.8 mN/m, 998.2 kg/m3)
double law_ml(const std::string &kind, double nominal, double tension, double density) {
	const lab::glass::Vessel *g = lab::glass::find(kind, nominal);
	REQUIRE(g != nullptr);
	const lab::drops::Liquid of{ tension, density, 1.0e-3 };
	return lab::drops::drop_cm3(of, lab::drops::rim_cm(of, 0.5 * g->tip_bore + TIP_GLASS_CM));
}

} // namespace

TEST_CASE("pour tip: a pour under one drop from a delivery outlet gives the drop of its own tip, finer than a lip's: the four pipettes and the burette (Stage 1625)") {
	struct One {
		const char *kind;
		double nominal;
	};
	for (const One &o : { One{ "pipette", 0.2 }, One{ "pipette", 5.0 }, One{ "pipette", 10.0 }, One{ "pipette", 25.0 }, One{ "burette", 50.0 } }) {
		CAPTURE(o.kind);
		CAPTURE(o.nominal);
		const lab::glass::Vessel *g = lab::glass::find(o.kind, o.nominal);
		REQUIRE(g != nullptr);
		const Drop d = drop_of(o.kind, o.nominal, "water", 0.15);
		MESSAGE(o.kind << " " << o.nominal << " mL: tip bore " << g->tip_bore * 10.0 << " mm, drop told " << d.told_ml << " mL, left " << d.left_g * 1000.0 << " mg, law " << law_ml(o.kind, o.nominal, 0.0728, 998.2) << " mL");
		CHECK(d.told_ml > 0.0);
		CHECK(d.told_ml == doctest::Approx(law_ml(o.kind, o.nominal, 0.0728, 998.2)).epsilon(0.03));
		CHECK(d.left_g * 1000.0 == doctest::Approx(d.told_ml * 998.2e-3 * 1e3).epsilon(0.03)); // (the mass of the drop told: 998 mg per mL)
		CHECK(d.told_ml < 0.077); // (finer than water's drop off a beaker's lip, 0.0768 mL)
	}
}

TEST_CASE("pour tip: a funnel's stem is no delivery outlet: a funnel's least is the lip's 0.078 mL of water, as a beaker's (Stage 1625)") {
	// (a separating funnel tipped to pour leaves over its mouth; the review's finding)
	for (const char *kind : { "separating_funnel", "filter_funnel" }) {
		CAPTURE(kind);
		const double nominal = std::string(kind) == "separating_funnel" ? 250.0 : 100.0;
		const Drop d = drop_of(kind, nominal, "water", 20.0);
		MESSAGE(kind << ": drop told " << d.told_ml << " mL");
		CHECK(d.told_ml >= 0.0765);
		CHECK(d.told_ml <= 0.0805); // (the lip's drop of water as told, 0.077 to 0.078 mL: not the tip law's 0.086 and 0.099 a funnel's stem would give, nor a pipette's 0.042) 
	}
}

TEST_CASE("pour tip: ethanol's drop off the same tip is the law's, smaller than water's by its tension over its density (Stage 1625)") {
	const double water = drop_of("pipette", 0.2, "water", 0.15).told_ml;
	const Drop spirit = drop_of("pipette", 0.2, "ethanol", 0.12);
	MESSAGE("ethanol " << spirit.told_ml << " mL against water " << water << " mL");
	CHECK(spirit.told_ml == doctest::Approx(law_ml("pipette", 0.2, 0.0223, 789.0)).epsilon(0.05));
	CHECK(spirit.told_ml < water);
}

TEST_CASE("pour tip: the law at the pharmacopoeia's medicine dropper, a round tip 3 mm across outside, gives drops of water of 45 to 55 mg (Stage 1625)") {
	// (USP32-NF27 <1101> Medicine Droppers, p. 604: "constricted at the delivery end to a round opening having an external diameter of about
	// 3 mm" and "delivers water in drops each of which weighs between 45 mg and 55 mg", held vertically; no temperature given: water at
	// 20 C, 72.8 mN/m and 998.2 kg/m3. docs/DATA_SOURCES.md, "The medicine dropper")
	const lab::drops::Liquid water{ 0.0728, 998.2, 1.0e-3 };
	const double rim_cm = 0.5 * 0.30; // (the outside radius: a wetting liquid hangs from the outer rim, Harkins and Brown's own use)
	const double mg = lab::drops::drop_cm3(water, lab::drops::rim_cm(water, rim_cm)) * 998.2;
	MESSAGE("the medicine dropper's drop of water by the law: " << mg << " mg (USP: 45 to 55)");
	CHECK(mg >= 45.0);
	CHECK(mg <= 55.0);
}
