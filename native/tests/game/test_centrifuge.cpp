// A bench centrifuge (GAME_SPEC §13 centrifuge, §6 Its field, §11 In a field; Stage 468, T-SEP-3;
// docs/TDD_468_BENCH_CENTRIFUGE.md): its rotor's numbers, its run's closed form, the field on a tube it holds (CF1),
// loading and its lid, settling in its field, its imbalance and its windage.
#include "lab/centrifuge.hpp"
#include "lab/glassware.hpp"
#include "lab/lab.hpp"
#include "lab/optics_scene.hpp"
#include "lab/ui.hpp"
#include "reach.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <thread>
#include <memory>
#include <string>
#include <vector>

namespace {

using nlohmann::json;
namespace cf = lab::centrifuge;

constexpr double G = 9.80665;

std::string tube(const std::string &id, int col, const std::string &contents) {
	return R"({"id": ")" + id + R"(", "kind": "vessel", "glassware": "centrifuge_tube", "volume_ml": 15, "wall": "glass", "wall_g": 15, "at": [)" + std::to_string(col) +
		R"(, 8], "contents": )" + contents + "}";
}
// a bench of a centrifuge and the items given
std::string bench(const std::string &items) {
	return R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [{"id": "spinner", "kind": "centrifuge", "at": [1, 7]}, )" + items + "]}";
}
std::unique_ptr<lab::Lab> open(const std::string &text) {
	std::string why;
	auto l = lab::Lab::open(text, why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l;
}
void ok(lab::Lab &l, const json &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c.dump(), why), c.dump() << ": " << why);
}
std::string refused(lab::Lab &l, const json &c) {
	std::string why;
	const std::string before = l.digest();
	CHECK_MESSAGE(!l.command(c.dump(), why), c.dump());
	CHECK(l.digest() == before);
	return why;
}
void wait(lab::Lab &l, double seconds) {
	ok(l, json{ { "do", "wait" }, { "seconds", seconds } });
}
lab::ItemView item(const lab::Lab &l, const std::string &id) {
	for (const lab::ItemView &v : l.view().items) {
		if (v.id == id) {
			return v;
		}
	}
	FAIL("no item " << id);
	return {};
}
// the top of what it holds up, a share of its condensed height (as test_flocs_lab.cpp's)
double cloud_top(const lab::ItemView &v) {
	if (v.held_by_height.empty()) {
		return v.suspended > 0.0 ? 1.0 : 0.0;
	}
	for (size_t k = v.held_by_height.size(); k-- > 0;) {
		if (v.held_by_height[k] > 0.05f) {
			return static_cast<double>(k + 1) / static_cast<double>(v.held_by_height.size());
		}
	}
	return 0.0;
}

} // namespace

TEST_CASE("measured: the centrifuge's rotor, the maker's ROTOFIX 32 A with rotor 1619: 2701 x g at its tubes' tip at 4000 rpm, 97 % of it 22 s from the start, to rest in 25 s (Stage 468)") {
	const cf::Rotor &r = cf::rotor();
	CHECK(r.places == 6);
	CHECK(r.tip_m == doctest::Approx(0.151));
	// its force at its tip, omega^2 r / g: the maker's 2701 (its 1.118e-5 r n^2 rounded)
	CHECK(std::abs(cf::rcf(cf::omega2_of(r.most_rpm)) - r.rcf_at_tip) < 1.0);
	// run up: 97 % of its most at 22 s, at a constant rate
	const cf::Run full{ 4000.0, 0.0, -1.0, false };
	CHECK(cf::rpm_at(full, 22.0) == doctest::Approx(0.97 * 4000.0).epsilon(1e-12));
	CHECK(cf::rpm_at(full, 11.0) == doctest::Approx(0.97 * 2000.0).epsilon(1e-12));
	CHECK(cf::rpm_at(full, 60.0) == 4000.0);
	// run down from 4000 rpm: at rest 25 s after its stop, braked; 120 s, its drive cut out
	cf::Run stopped = full;
	stopped.stop_s = 100.0;
	CHECK(cf::rests_at(stopped) == doctest::Approx(125.0));
	CHECK(cf::rpm_at(stopped, 112.5) == doctest::Approx(2000.0));
	CHECK(cf::rpm_at(stopped, 130.0) == 0.0);
	cf::Run tripped = stopped;
	tripped.coast = true;
	CHECK(cf::rests_at(tripped) == doctest::Approx(220.0));
	// its timer, from its start
	const cf::Run timed{ 2000.0, 300.0, -1.0, false };
	CHECK(cf::stops_at(timed) == 300.0);
	CHECK(cf::rests_at(timed) == doctest::Approx(312.5));
	// still, a tube's field is g and none, exactly
	const cf::Field still = cf::field(0.0, 0.05, 0.067);
	CHECK(still.surface == G);
	CHECK(still.gradient == 0.0);
	CHECK(cf::mean_omega2(cf::Run{}, 0.0, 10.0) == 0.0);
}

TEST_CASE("centrifuge: its run's mean omega^2 over any step is the integral of its speed's square, its events where its speed bends (Stage 468)") {
	cf::Run run{ 3000.0, 0.0, -1.0, false };
	run.stop_s = 40.0;
	const double up = 3000.0 / cf::rotor().run_up_rpm_s(), rest = cf::rests_at(run);
	CHECK(cf::next_event(run, 0.0) == doctest::Approx(up));
	CHECK(cf::next_event(run, up) == 40.0);
	CHECK(cf::next_event(run, 40.0) == doctest::Approx(rest));
	CHECK(cf::next_event(run, rest) == cf::NEVER);
	CHECK(cf::running_up(run, 1.0));
	CHECK(!cf::running_up(run, up + 1.0));
	// against a fine sum, over steps across each bend
	for (const auto &[a, b] : std::vector<std::pair<double, double>>{ { 0.0, 5.0 }, { 3.0, 30.0 }, { 10.0, 45.0 }, { 39.0, 41.0 }, { 0.0, 80.0 }, { 50.0, 60.0 } }) {
		const int n = 200000;
		double sum = 0.0;
		for (int k = 0; k < n; ++k) {
			const double t = a + (b - a) * (k + 0.5) / n;
			sum += cf::omega2_of(cf::rpm_at(run, t));
		}
		CAPTURE(a);
		CAPTURE(b);
		CHECK(cf::mean_omega2(run, a, b) == doctest::Approx(sum / n).epsilon(1e-6));
	}
}

TEST_CASE("CF1: a held tube's field is its rotor's, its bucket along the resultant at its middle, linear in depth; fires on a field not its rotor's (Stage 468)") {
	for (const double rpm : { 50.0, 300.0, 500.0, 1200.0, 4000.0 }) {
		const double w2 = cf::omega2_of(rpm);
		for (const double liquid : { 0.0, 0.03, 0.1 }) {
			const cf::Field f = cf::field(w2, liquid, 0.067);
			CAPTURE(rpm);
			CAPTURE(liquid);
			CHECK(cf::check_CF1(w2, f, liquid, 0.067, 1e-9) == "");
			// the surface's field at least g, rising with depth; at 4000 rpm about the tip's force at the surface's radius
			CHECK(f.surface >= G);
			CHECK(f.gradient > 0.0);
			if (rpm == 4000.0) {
				CHECK(f.surface == doctest::Approx(w2 * (0.151 - liquid)).epsilon(1e-3));
			}
			// corrupted: g's left on a spun tube, its surface's moved, its gradient another speed's
			CHECK(cf::check_CF1(w2, cf::Field{ G, 0.0 }, liquid, 0.067, 1e-9).rfind("CF1", 0) == 0);
			CHECK(cf::check_CF1(w2, cf::Field{ f.surface * (1.0 + 1e-6), f.gradient }, liquid, 0.067, 1e-9).rfind("CF1", 0) == 0);
			CHECK(cf::check_CF1(w2, cf::Field{ f.surface, f.gradient * 1.01 }, liquid, 0.067, 1e-9).rfind("CF1", 0) == 0);
		}
	}
	CHECK(cf::check_CF1(0.0, cf::Field{ G, 0.0 }, 0.05, 0.067, 1e-9) == "");
	CHECK(cf::check_CF1(0.0, cf::Field{ 2.0 * G, 0.0 }, 0.05, 0.067, 1e-9).rfind("CF1", 0) == 0);
}

TEST_CASE("centrifuge: tubes are loaded with its lid open and held inside, off the bench; its lid is locked while it turns; spun, each tube's field is its rotor's (CF1); unloaded, g again (Stage 468)") {
	const std::string water = R"({"water": {"g": 10}})";
	auto l = open(bench(tube("a", 14, water) + ", " + tube("b", 16, water) + R"(, {"id": "beaker", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [21, 7]})"));
	CHECK(item(*l, "spinner").spin.lid_open);
	ok(*l, { { "do", "knob" }, { "id", "rotor.windage" }, { "on", false } }); // (its liquid's level as it was over each step: CF1 read after it)
	CHECK(refused(*l, { { "do", "load" }, { "centrifuge", "spinner" }, { "item", "beaker" } }).find("centrifuge tubes") != std::string::npos);
	ok(*l, { { "do", "load" }, { "centrifuge", "spinner" }, { "item", "a" } });
	ok(*l, { { "do", "load" }, { "centrifuge", "spinner" }, { "item", "b" }, { "place", 4 } });
	CHECK(item(*l, "a").place == "held");
	CHECK(item(*l, "a").held_at == 1);
	CHECK(item(*l, "b").held_at == 4);
	REQUIRE(item(*l, "spinner").places.size() == 6);
	CHECK(refused(*l, { { "do", "place" }, { "item", "a" }, { "at", { 14, 11 } } }).find("unload it first") != std::string::npos);
	CHECK(refused(*l, { { "do", "pour" }, { "from", "b" }, { "to", "beaker" }, { "ml", 1 } }).find("in a centrifuge") != std::string::npos);
	CHECK(refused(*l, { { "do", "stir" }, { "vessel", "a" }, { "on", true } }) != "");
	CHECK(refused(*l, { { "do", "move" }, { "items", { "a" } }, { "by", { 1, 0 } } }) != "");
	CHECK(refused(*l, { { "do", "spin" }, { "centrifuge", "spinner" }, { "rpm", 4000 } }).find("lid is open") != std::string::npos);
	ok(*l, { { "do", "lid" }, { "centrifuge", "spinner" }, { "open", false } });
	CHECK(refused(*l, { { "do", "load" }, { "centrifuge", "spinner" }, { "item", "beaker" } }).find("lid is shut") != std::string::npos);
	CHECK(refused(*l, { { "do", "spin" }, { "centrifuge", "spinner" }, { "rpm", 4050 } }).find("steps of 100") != std::string::npos);
	CHECK(refused(*l, { { "do", "spin" }, { "centrifuge", "spinner" }, { "rpm", 4000 }, { "seconds", 30 } }).find("timer") != std::string::npos);
	ok(*l, { { "do", "spin" }, { "centrifuge", "spinner" }, { "rpm", 4000 }, { "seconds", 120 } });
	CHECK(refused(*l, { { "do", "lid" }, { "centrifuge", "spinner" }, { "open", true } }).find("locked") != std::string::npos);
	wait(*l, 10.0);
	const lab::ItemView up = item(*l, "spinner");
	CHECK(up.spin.turning);
	CHECK(up.spin.rpm == doctest::Approx(10.0 * cf::rotor().run_up_rpm_s()));
	wait(*l, 40.0);
	const lab::ItemView at = item(*l, "spinner");
	CHECK(at.spin.rpm == 4000.0);
	CHECK(at.spin.rcf == doctest::Approx(cf::rcf(cf::omega2_of(4000.0))));
	REQUIRE(at.spin.left_s);
	CHECK(*at.spin.left_s == doctest::Approx(70.0).epsilon(1e-9));
	// the step at full speed: each tube's field its rotor's at 4000 rpm (its liquid's height, its middle's)
	for (const char *id : { "a", "b" }) {
		const lab::ItemView v = item(*l, id);
		const lab::glass::Vessel *g = lab::glass::find("centrifuge_tube", 15.0);
		REQUIRE(g != nullptr);
		CAPTURE(id);
		CHECK(cf::check_CF1(cf::omega2_of(4000.0), cf::Field{ v.field, v.field_gradient }, g->level(v.liquid_ml) * 1e-2, 0.5 * g->height * 1e-2, 1e-5) == ""); // (its liquid read after the step its field was set for: a millionth's drift)
		CHECK(v.field > 1000.0 * G); // (at its liquid's surface, 7.7 cm in from its tip's 2701 x g)
	}
	CHECK(item(*l, "beaker").field == G);
	// its timer ends at 120 s; at rest 25 s later its lid opens
	wait(*l, 94.0);
	CHECK(item(*l, "spinner").spin.turning);
	wait(*l, 2.0);
	CHECK(!item(*l, "spinner").spin.turning);
	ok(*l, { { "do", "lid" }, { "centrifuge", "spinner" }, { "open", true } });
	ok(*l, { { "do", "unload" }, { "centrifuge", "spinner" }, { "place", 1 } });
	CHECK(item(*l, "a").place == "bench");
	wait(*l, 1.0);
	CHECK(item(*l, "a").field == G);
	CHECK(item(*l, "a").field_gradient == 0.0);
	CHECK(item(*l, "b").field == G); // (still, held)
}

TEST_CASE("centrifuge: a save mid-run resumes it as it was; stowed, what it holds goes to storage (Stage 468)") {
	const std::string water = R"({"water": {"g": 10}})";
	auto l = open(bench(tube("a", 14, water) + ", " + tube("b", 16, water)));
	ok(*l, { { "do", "load" }, { "centrifuge", "spinner" }, { "item", "a" } });
	ok(*l, { { "do", "load" }, { "centrifuge", "spinner" }, { "item", "b" }, { "place", 4 } });
	ok(*l, { { "do", "lid" }, { "centrifuge", "spinner" }, { "open", false } });
	ok(*l, { { "do", "spin" }, { "centrifuge", "spinner" }, { "rpm", 2500 } });
	wait(*l, 7.5);
	std::string why;
	auto again = lab::Lab::load(l->save(), why);
	REQUIRE_MESSAGE(again != nullptr, why);
	CHECK(again->digest() == l->digest());
	wait(*l, 30.0);
	wait(*again, 30.0);
	CHECK(again->digest() == l->digest());
	CHECK(item(*again, "spinner").spin.rpm == 2500.0);
	ok(*l, { { "do", "stop" }, { "centrifuge", "spinner" } });
	CHECK(refused(*l, { { "do", "stop" }, { "centrifuge", "spinner" } }).find("not running") != std::string::npos);
	wait(*l, 30.0);
	ok(*l, { { "do", "lid" }, { "centrifuge", "spinner" }, { "open", true } });
	ok(*l, { { "do", "stow" }, { "item", "spinner" } });
	CHECK(item(*l, "a").place == "outbox");
	CHECK(item(*l, "a").held_by == -1);
	CHECK(item(*l, "b").place == "outbox");
}

TEST_CASE("centrifuge: out of balance it shakes, warned of; past its trip its drive cuts out on the way up and it coasts to rest, never refused (Stage 468)") {
	auto l = open(bench(tube("full", 14, R"({"water": {"g": 12}})") + ", " + tube("light", 16, R"({"water": {"g": 9}})") + ", " + tube("lone", 18, R"({"water": {"g": 12}})")));
	ok(*l, { { "do", "load" }, { "centrifuge", "spinner" }, { "item", "full" } });
	ok(*l, { { "do", "load" }, { "centrifuge", "spinner" }, { "item", "light" }, { "place", 4 } });
	ok(*l, { { "do", "lid" }, { "centrifuge", "spinner" }, { "open", false } });
	ok(*l, { { "do", "spin" }, { "centrifuge", "spinner" }, { "rpm", 3000 } });
	wait(*l, 20.0);
	CHECK(item(*l, "spinner").spin.shaking);
	CHECK(item(*l, "spinner").spin.imbalance_g == doctest::Approx(3.0).epsilon(0.02));
	CHECK(item(*l, "spinner").spin.rpm == 3000.0);
	ok(*l, { { "do", "stop" }, { "centrifuge", "spinner" } });
	wait(*l, 30.0);
	ok(*l, { { "do", "lid" }, { "centrifuge", "spinner" }, { "open", true } });
	ok(*l, { { "do", "unload" }, { "centrifuge", "spinner" }, { "item", "light" } });
	ok(*l, { { "do", "lid" }, { "centrifuge", "spinner" }, { "open", false } });
	ok(*l, { { "do", "spin" }, { "centrifuge", "spinner" }, { "rpm", 4000 } }); // (one tube alone: over its trip)
	const lab::ItemView tripped = item(*l, "spinner");
	wait(*l, 2.0);
	CHECK(item(*l, "spinner").spin.tripped);
	CHECK(item(*l, "spinner").spin.rpm < 500.0);
	wait(*l, 20.0);
	CHECK(!item(*l, "spinner").spin.turning);
	bool warned = false;
	for (const lab::Notice &n : l->view().notices) {
		warned = warned || n.says.find("error -3-") != std::string::npos;
	}
	CHECK(warned);
	(void)tripped;
}

TEST_CASE("centrifuge: copper hydroxide spun at 4000 rpm is down in seconds, where in a tube beside it on the bench it is still a loose network through most of it (Stage 468)") {
	const std::string copper = R"({"water": {"g": 8}, "copper_sulfate_aq": {"mol": 0.0016}})";
	auto l = open(bench(tube("a", 14, copper) + ", " + tube("b", 16, copper) + ", " + tube("c", 18, copper) +
		R"(, {"id": "base", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [22, 7], "contents": {"water": {"g": 25}, "sodium_hydroxide_aq": {"mol": 0.025}}})"));
	for (const char *id : { "a", "b", "c" }) {
		ok(*l, { { "do", "pour" }, { "from", "base" }, { "to", id }, { "ml", 2 } });
	}
	wait(*l, 5.0);
	ok(*l, { { "do", "load" }, { "centrifuge", "spinner" }, { "item", "a" } });
	ok(*l, { { "do", "load" }, { "centrifuge", "spinner" }, { "item", "b" }, { "place", 4 } });
	ok(*l, { { "do", "lid" }, { "centrifuge", "spinner" }, { "open", false } });
	const double held = cloud_top(item(*l, "c"));
	MESSAGE("held up before: a " << cloud_top(item(*l, "a")) << ", c " << held);
	ok(*l, { { "do", "spin" }, { "centrifuge", "spinner" }, { "rpm", 4000 }, { "seconds", 60 } });
	wait(*l, 90.0);
	const double spun = cloud_top(item(*l, "a")), beside = cloud_top(item(*l, "c"));
	MESSAGE("held up after 90 s: spun " << spun << ", beside " << beside << "; suspended " << item(*l, "a").suspended << " and " << item(*l, "c").suspended);
	// (Stage 485: its fronts move over the tube's own section, not its tip's) the precipitate's flocs fill their liquid
	// near their gel share: a loose network, a bed through most of the tube beside, which packs to a sliver spun
	MESSAGE("beds: spun " << item(*l, "a").bed_ml() << " mL, beside " << item(*l, "c").bed_ml() << " mL");
	CHECK(item(*l, "a").suspended < 0.01);
	CHECK(item(*l, "a").bed_ml() < 0.2);
	CHECK(item(*l, "c").bed_ml() > 5.0);
}

TEST_CASE("measured: a 15 mL tube of water spun at 4000 rpm warms by its windage 10 K in an hour, as the maker's ROTOFIX 32 A without cooling; none with its knob off (Stage 468)") {
	// two tubes of 15 g of water, capped, across the rotor; continuous at 4000 rpm for an hour
	const std::string water = R"({"water": {"g": 15}})";
	for (const bool windage : { true, false }) {
		auto l = open(bench(tube("a", 14, water) + ", " + tube("b", 16, water)));
		if (!windage) {
			ok(*l, { { "do", "knob" }, { "id", "rotor.windage" }, { "on", false } });
		}
		for (const char *id : { "a", "b" }) {
			ok(*l, { { "do", "cap" }, { "item", id }, { "to", 0 } });
		}
		ok(*l, { { "do", "load" }, { "centrifuge", "spinner" }, { "item", "a" } });
		ok(*l, { { "do", "load" }, { "centrifuge", "spinner" }, { "item", "b" }, { "place", 4 } });
		ok(*l, { { "do", "lid" }, { "centrifuge", "spinner" }, { "open", false } });
		const double before = item(*l, "a").celsius;
		ok(*l, { { "do", "spin" }, { "centrifuge", "spinner" }, { "rpm", 4000 } });
		// (Stage 692) the hour in waits of 10 s: the tube's losses are explicit over each step, so the guide's own steps
		// of a minute or more warm it 13 % more (11.31 K in one wait of an hour) (docs/TDD_692_WALL_VAPOUR_HEAT.md)
		for (int k = 0; k < 360; ++k) {
			wait(*l, 10.0);
		}
		const double warmed = item(*l, "a").celsius - before;
		MESSAGE(std::string(windage ? "windage on: " : "windage off: ") << warmed << " K in an hour (b: " << item(*l, "b").celsius - before << " K) in " << l->view().step << " steps");
		if (windage) {
			// (windage_w read off this run, Stage 692: docs/TDD_468_BENCH_CENTRIFUGE.md, docs/TDD_692_WALL_VAPOUR_HEAT.md)
			CHECK(warmed == doctest::Approx(cf::rotor().warmed_k).epsilon(0.05));
		} else {
			CHECK(std::abs(warmed) < 0.05);
		}
	}
}

TEST_CASE("centrifuge: rigged, a signal starts it at a share of its most speed and stops it; the rig word spin (Stage 468)") {
	const std::string water = R"({"water": {"g": 10}})";
	auto l = open(bench(tube("a", 14, water) + ", " + tube("b", 16, water)));
	ok(*l, { { "do", "load" }, { "centrifuge", "spinner" }, { "item", "a" } });
	ok(*l, { { "do", "load" }, { "centrifuge", "spinner" }, { "item", "b" }, { "place", 4 } });
	ok(*l, { { "do", "lid" }, { "centrifuge", "spinner" }, { "open", false } });
	ok(*l, { { "do", "part" }, { "kind", "timer" }, { "at", { 0, 0 } } });
	ok(*l, { { "do", "set" }, { "part", "timer1" }, { "seconds", 5 } });
	ok(*l, { { "do", "rig" }, { "from", "timer1" }, { "item", "spinner" }, { "control", "spin" }, { "on", 0.5 } });
	ok(*l, { { "do", "part" }, { "kind", "timer" }, { "at", { 1, 0 } } });
	ok(*l, { { "do", "set" }, { "part", "timer2" }, { "seconds", 60 } });
	ok(*l, { { "do", "rig" }, { "from", "timer2" }, { "item", "spinner" }, { "control", "spin" }, { "on", 0 } });
	wait(*l, 4.0);
	CHECK(!item(*l, "spinner").spin.turning);
	wait(*l, 30.0);
	CHECK(item(*l, "spinner").spin.rpm == 2000.0);
	wait(*l, 30.0); // (the second timer's end: it runs down, 2000 rpm in 12.5 s)
	CHECK(item(*l, "spinner").spin.rpm < 2000.0);
	wait(*l, 15.0);
	CHECK(!item(*l, "spinner").spin.turning);
}

TEST_CASE("centrifuge: by hand at a person's pace: two tubes carried onto it are loaded, its lid shut, its speed and timer set, started; it runs its minute, and opened its tubes come out (Stage 468)") {
	const std::string water = R"({"water": {"g": 10}})";
	std::string why;
	auto ui = lab::Ui::open(bench(tube("a", 14, water) + ", " + tube("b", 16, water)), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->whole_view();
	const auto at = [&](const std::string &what, float &x, float &y) { REQUIRE_MESSAGE(reach::locate(*ui, what, x, y), "not on the screen: " << what); };
	const auto click = [&](const std::string &what) {
		float x = 0, y = 0;
		at(what, x, y);
		ui->pointer(x, y, false);
		ui->frame(1.0 / 30.0);
		ui->pointer(x, y, true);
		ui->pointer(x, y, false);
		for (int k = 0; k < 10; ++k) { // (a third of a second between a person's clicks)
			ui->frame(1.0 / 30.0);
		}
	};
	// a click to pick it up, frames while it is carried, a click to put it down (as test_rack.cpp's)
	const auto carry = [&](const std::string &what, const std::string &to) {
		float x0 = 0, y0 = 0, x1 = 0, y1 = 0;
		at(what, x0, y0);
		at(to, x1, y1);
		ui->pointer(x0, y0, false);
		ui->pointer(x0, y0, true);
		ui->pointer(x0, y0, false);
		for (int k = 1; k <= 20; ++k) {
			const float s = static_cast<float>(k) / 20.0f;
			ui->pointer(x0 + s * (x1 - x0), y0 + s * (y1 - y0), false);
			ui->frame(1.0 / 30.0);
		}
		ui->pointer(x1, y1, true);
		ui->pointer(x1, y1, false);
		ui->frame(1.0 / 30.0);
	};
	carry("item:a", "item:spinner");
	carry("item:b", "item:spinner");
	CHECK(item(ui->lab(), "a").place == "held");
	CHECK(item(ui->lab(), "b").place == "held");
	CHECK(item(ui->lab(), "b").held_at == 4); // (Stage 474: opposite the first, where it balances it)
	float x = 0, y = 0;
	CHECK_FALSE(ui->locate("item:a", x, y)); // (inside it, out of sight)
	click("item:spinner");
	click("lid:spinner");
	CHECK_FALSE(item(ui->lab(), "spinner").spin.lid_open);
	click("rpm:spinner:-");
	click("rpm:spinner:-");
	click("timer:spinner:+");
	click("spin:spinner");
	const lab::ItemView started = item(ui->lab(), "spinner");
	CHECK(started.spin.turning);
	CHECK(started.spin.set_rpm == 3000.0);
	CHECK(started.spin.timer_s == 60.0);
	// at 1x for two seconds: running up, its speed rising frame by frame, never back
	double last = 0.0;
	for (int k = 0; k < 60; ++k) {
		ui->frame(1.0 / 30.0);
		const double rpm = item(ui->lab(), "spinner").spin.rpm;
		CHECK(rpm >= last);
		last = rpm;
	}
	CHECK(last > 100.0);
	CHECK(last < 3000.0);
	click("lid:spinner"); // (locked while it turns: refused, said)
	CHECK_FALSE(item(ui->lab(), "spinner").spin.lid_open);
	std::string w;
	REQUIRE(ui->lab().command(R"({"do": "wait", "seconds": 90})", w));
	CHECK_FALSE(item(ui->lab(), "spinner").spin.turning);
	click("lid:spinner");
	click("unload:spinner");
	click("unload:spinner");
	CHECK(item(ui->lab(), "a").place == "bench");
	CHECK(item(ui->lab(), "b").place == "bench");
	CHECK(reach::locate(*ui, "item:a", x, y));
}

TEST_CASE("centrifuge: a picture of it, its lid open beside one shut and turning, by the truth's own rays (written where LAB_PICTURE names a file, as a PPM) (Stage 468)") {
	const char *path = std::getenv("LAB_PICTURE");
	if (path == nullptr) {
		return;
	}
	std::string why;
	auto ui = lab::Ui::open(R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [{"id": "open", "kind": "centrifuge", "at": [1, 7]}, {"id": "shut", "kind": "centrifuge", "at": [14, 7]}, )" +
		tube("a", 26, R"({"water": {"g": 10}})") + "]}", why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->whole_view();
	ok(ui->lab(), { { "do", "lid" }, { "centrifuge", "shut" }, { "open", false } });
	ok(ui->lab(), { { "do", "spin" }, { "centrifuge", "shut" }, { "rpm", 4000 } });
	for (int k = 0; k < 10; ++k) {
		ui->frame(1.0 / 60.0);
	}
	std::string waited;
	REQUIRE(ui->lab().command(R"({"do": "wait", "seconds": 30})", waited));
	ui->frame(1.0 / 60.0);
	float rx = 0, ry = 0, sx = 0, sy = 0;
	REQUIRE(reach::locate(*ui, "item:open", rx, ry));
	REQUIRE(reach::locate(*ui, "item:shut", sx, sy));
	const lab::OpticsScene scene = ui->optics();
	const int w = static_cast<int>(sx - rx) + 560, h = 420, x0 = static_cast<int>(rx) - 280, y0 = static_cast<int>(ry) - 220;
	std::vector<double> rgb(static_cast<size_t>(w) * h * 3, 0.0);
	std::vector<std::thread> threads;
	std::atomic<int> next{ 0 };
	for (unsigned t = 0; t < std::max(1u, std::thread::hardware_concurrency()); ++t) {
		threads.emplace_back([&] {
			for (int y = next.fetch_add(1); y < h; y = next.fetch_add(1)) {
				for (int x = 0; x < w; ++x) {
					lab::optics_area_truth(scene, x0 + x, y0 + y, 1, &rgb[(static_cast<size_t>(y) * w + x) * 3]);
				}
			}
		});
	}
	for (std::thread &t : threads) {
		t.join();
	}
	std::FILE *out = std::fopen(path, "wb");
	REQUIRE(out != nullptr);
	std::fprintf(out, "P6\n%d %d\n255\n", w, h);
	for (size_t i = 0; i < rgb.size(); ++i) {
		const double v = std::min(std::max(rgb[i], 0.0), 1.0), encoded = v <= 0.0031308 ? 12.92 * v : 1.055 * std::pow(v, 1.0 / 2.4) - 0.055;
		std::fputc(static_cast<int>(encoded * 255.0 + 0.5), out);
	}
	std::fclose(out);
}
