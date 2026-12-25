// (Stage 1324) Puzzles 18 and 34 (GAME_SPEC §13.7 Puzzles; docs/roadmap/PUZZLE_WALKTHROUGHS.md, iteration 3): what a
// thing is shows in its weight for its size, not its weight alone; count the acid, not the water it is in. Each puzzle
// stage's tests in a file of their own.
#include "lab/lab.hpp"
#include "lab/conditions.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <memory>
#include <string>

namespace {

std::unique_ptr<lab::Lab> bench_of(const std::string &path) {
	std::string why;
	auto l = lab::Lab::open(pupil::read(path), why);
	REQUIRE_MESSAGE(l != nullptr, path << ": " << why);
	return l;
}
void must(lab::Lab &l, const nlohmann::json &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c.dump(), why), c.dump() << ": " << why);
}
nlohmann::json pour(const char *from, const char *to) {
	return nlohmann::json{ { "do", "pour" }, { "from", from }, { "to", to }, { "all", true } };
}
nlohmann::json wait_s(double s) {
	return nlohmann::json{ { "do", "wait" }, { "seconds", s } };
}
lab::ItemView item(const lab::Lab &l, const std::string &id) { // (a copy: view() is made anew each call)
	const lab::LabView v = l.view();
	const auto &items = v.items;
	const auto it = std::find_if(items.begin(), items.end(), [&](const lab::ItemView &x) { return x.id == id; });
	REQUIRE(it != items.end());
	return *it;
}
double grams_in(const lab::Lab &l, const std::string &id, const std::string &species) {
	return lab::grams(item(l, id), species);
}
bool all_met(const lab::Lab &l) {
	const auto &g = l.view().goals;
	return !g.empty() && std::all_of(g.begin(), g.end(), [](const lab::Goal &x) { return x.met; });
}

nlohmann::json tip(const char *from, const char *to, const char *species) {
	return nlohmann::json{ { "do", "tip" }, { "from", from }, { "to", to }, { "species", species }, { "all", true } };
}
nlohmann::json stir(const char *vessel, bool on) {
	return nlohmann::json{ { "do", "stir" }, { "vessel", vessel }, { "on", on } };
}

nlohmann::json pour_ml(const char *from, const char *to, double ml) {
	return nlohmann::json{ { "do", "pour" }, { "from", from }, { "to", to }, { "ml", ml } };
}
double read_ml(const lab::Lab &l, const char *id) {
	const auto r = item(l, id).read_ml;
	REQUIRE(r.has_value());
	return *r;
}

} // namespace

TEST_CASE("puzzles: 18, heavier for its size: sorted by weight the lumps go wrong; by weight over the water each raises they sort right (Stage 1324)") {
	const char *lumps[] = { "lump_1", "lump_2", "lump_3", "lump_4", "lump_5" };
	const char *metals[] = { "aluminium", "iron", "lead" };
	const auto metal_in = [&](const lab::Lab &l, const char *lump) -> const char * {
		for (const char *m : metals) {
			if (grams_in(l, lump, m) > 0.0) {
				return m;
			}
		}
		return nullptr;
	};
	auto weight = bench_of("data/puzzles/heavier_for_size.json"); // the two lightest, the two middle, the heaviest
	const char *by_weight[] = { "lump_3", "lump_1", "lump_4", "lump_5", "lump_2" };
	const char *trays_by_weight[] = { "tray_al", "tray_al", "tray_fe", "tray_fe", "tray_pb" };
	for (int i = 0; i < 5; ++i) {
		must(*weight, tip(by_weight[i], trays_by_weight[i], metal_in(*weight, by_weight[i])));
	}
	must(*weight, wait_s(5));
	CHECK_FALSE(all_met(*weight));

	auto l = bench_of("data/puzzles/heavier_for_size.json");
	for (const char *lump : lumps) {
		const char *m = metal_in(*l, lump);
		REQUIRE(m != nullptr);
		const double g = grams_in(*l, lump, m), before = read_ml(*l, "cylinder");
		must(*l, tip(lump, "cylinder", m));
		must(*l, wait_s(5));
		const double rise = read_ml(*l, "cylinder") - before, per_ml = g / rise;
		const char *tray = per_ml < 5.0 ? "tray_al" : (per_ml < 9.6 ? "tray_fe" : "tray_pb"); // between the labels
		MESSAGE(std::string(lump) << ": " << g << " g, the water up " << rise << " mL: " << per_ml << " g in each mL, to " << std::string(tray));
		must(*l, tip("cylinder", tray, m));
		must(*l, wait_s(5));
	}
	CHECK(all_met(*l));
}

TEST_CASE("puzzles: 34, count the acid: acid matched to the water leaves the small pile; the acid shared half and half takes both (Stage 1324)") {
	const auto finish = [](lab::Lab &l) {
		must(l, stir("small", true));
		must(l, stir("big", true));
		must(l, wait_s(900));
		MESSAGE("  chalk left: small " << grams_in(l, "small", "calcium_carbonate") << " g, big " << grams_in(l, "big", "calcium_carbonate") << " g");
	};
	auto matched = bench_of("data/puzzles/count_the_acid.json");
	must(*matched, pour("acid_small", "small"));
	must(*matched, pour("acid_big", "big"));
	finish(*matched);
	CHECK(grams_in(*matched, "small", "calcium_carbonate") > 0.5);
	CHECK_FALSE(all_met(*matched));
	auto l = bench_of("data/puzzles/count_the_acid.json");
	must(*l, pour_ml("acid_big", "acid_small", 7));
	must(*l, pour("acid_small", "small"));
	must(*l, pour("acid_big", "big"));
	finish(*l);
	CHECK(all_met(*l));
}
