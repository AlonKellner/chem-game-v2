// (Stage 1763) Puzzles 17 and 20 (GAME_SPEC §13.7 Puzzles; docs/roadmap/PUZZLE_WALKTHROUGHS.md, iteration 3): up to the mark, the balloon on
// the empty flask. Each one's solution, its room, and its wrong ways.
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

std::unique_ptr<lab::Lab> bench(const char *id) {
	std::string why;
	auto l = lab::Lab::open(pupil::read(std::string("data/puzzles/") + id + ".json"), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l;
}
void must(lab::Lab &l, const json &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c.dump(), why), c.dump() << ": " << why);
}
lab::ItemView item(const lab::Lab &l, const std::string &id) {
	const lab::LabView v = l.view();
	const auto it = std::find_if(v.items.begin(), v.items.end(), [&](const lab::ItemView &x) { return x.id == id; });
	REQUIRE(it != v.items.end());
	return *it;
}
bool all_met(const lab::Lab &l) {
	const auto &g = l.view().goals;
	return !g.empty() && std::all_of(g.begin(), g.end(), [](const lab::Goal &x) { return x.met; });
}
void wait_s(lab::Lab &l, double s) {
	must(l, { { "do", "wait" }, { "seconds", s } });
}
void beads(lab::Lab &l, double g) {
	must(l, { { "do", "tip" }, { "from", "beads" }, { "to", "glass" }, { "g", g } });
	wait_s(l, 10);
}
double off_mark(const lab::Lab &l) {
	const std::optional<double> ml = lab::measure(l.view(), lab::Quantity{ "glass", "mark_off_ml", "g" });
	REQUIRE(ml.has_value());
	return ml.value_or(0.0);
}
double in_balloon(const lab::Lab &l, const char *what) {
	return lab::measure(l.view(), lab::Quantity{ "balloon", what, "g" }).value_or(0.0);
}
// the balloon on FLASK, the burner under it at VALVE until the flask is at C
void heated(lab::Lab &l, const char *flask, double valve, double c) {
	must(l, { { "do", "attach" }, { "item", "balloon" }, { "to", flask } });
	must(l, { { "do", "heat" }, { "burner", "burner" }, { "vessel", flask } });
	must(l, { { "do", "valve" }, { "burner", "burner" }, { "to", valve } });
	must(l, { { "do", "wait_until" }, { "item", flask }, { "above_c", c }, { "timeout", 3000 } });
}

} // namespace

TEST_CASE("puzzles: 17, up to the mark: beads push the water up by their own room, to the mark and past it (Stage 1763)") {
	auto l = bench("up_to_the_mark");
	CHECK(off_mark(*l) == doctest::Approx(-9.84).epsilon(0.02));
	CHECK_FALSE(all_met(*l));
	beads(*l, 20);
	CHECK(off_mark(*l) == doctest::Approx(-9.84 + 20 / 2.70).epsilon(0.05));
	CHECK_FALSE(all_met(*l));
	beads(*l, 5);
	CHECK_FALSE(all_met(*l));
	beads(*l, 1);
	beads(*l, 0.5);
	MESSAGE("26.5 g: " << off_mark(*l) << " mL off the mark");
	CHECK(all_met(*l));
	beads(*l, 2); // (a handful too many)
	CHECK(off_mark(*l) > 0.3);
	CHECK_FALSE(all_met(*l));
}

TEST_CASE("puzzles: 20, the balloon on the empty flask: the air in it swells past the goal well before the glass or the balloon is at risk, and falls back (Stage 1763)") {
	auto l = bench("empty_flask");
	CHECK_FALSE(all_met(*l));
	heated(*l, "empty", 0.1, 90);
	MESSAGE("90 C: " << item(*l, "balloon").gas_ml << " mL");
	CHECK(item(*l, "balloon").gas_ml > 64.0);
	CHECK(all_met(*l));
	wait_s(*l, 1800); // left on the flame
	MESSAGE(item(*l, "empty").celsius << " C: " << item(*l, "balloon").gas_ml << " mL");
	CHECK(item(*l, "balloon").gas_ml < 167.0); // (two thirds of the 250 it holds; the user, 2027-01-02, Stage 1839: 150 until then)
	CHECK(all_met(*l));
	must(*l, { { "do", "valve" }, { "burner", "burner" }, { "to", 0 } });
	must(*l, { { "do", "unheat" }, { "burner", "burner" } });
	wait_s(*l, 3600);
	CHECK(item(*l, "balloon").gas_ml < 10.0);
}

TEST_CASE("puzzles: 20, the balloon on the empty flask: on the water it grows half as much, and boiled it holds steam: not the goal (Stage 1763)") {
	auto l = bench("empty_flask");
	heated(*l, "water", 0.3, 90);
	MESSAGE("90 C: " << item(*l, "balloon").gas_ml << " mL");
	CHECK(item(*l, "balloon").gas_ml < 45.0);
	CHECK_FALSE(all_met(*l));
	double most = 0;
	int wet = 0;
	for (int k = 0; k < 240; ++k) { // boiled, looked at twice a second, until the balloon bursts
		wait_s(*l, 0.5);
		CHECK_FALSE(all_met(*l));
		if (item(*l, "balloon").burst) {
			break;
		}
		const double ml = item(*l, "balloon").gas_ml;
		most = std::max(most, ml);
		if (ml > 60.0) { // (big enough, and what the goal does not take is in it)
			++wet;
			CHECK(in_balloon(*l, "water") + in_balloon(*l, "steam") > 0.02);
		}
	}
	MESSAGE("boiled: " << most << " mL at most, " << wet << " looks past 60 mL");
	CHECK(most > 60.0);
	CHECK(item(*l, "water").celsius > 99.0);
}

TEST_CASE("puzzles: 20 and 35, the balloon: it lies on the row its flask stands on, not under the picture's edge (Stage 1766)") {
	for (const auto &[bench_id, flask] : { std::pair{ "empty_flask", "empty" }, std::pair{ "balloon_full", "flask" } }) {
		CAPTURE(bench_id);
		const auto l = bench(bench_id);
		const lab::ItemView balloon = item(*l, "balloon"), stands = item(*l, flask);
		CHECK(balloon.row + balloon.h == stands.row + stands.h);
	}
}
