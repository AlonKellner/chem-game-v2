// A stoppered vessel shaken by hand (GAME_SPEC §13 Shaken by hand, §6 Drops; Stage 560, docs/TDD_560_DROPS_THAT_PART.md): a cloud of
// drops, its size by how hard and how long, its edge read on the cylinder's scale as it clears.
#include "chem/world.hpp"
#include "lab/conditions.hpp"
#include "lab/lab.hpp"
#include "lab/ui.hpp"
#include "reach.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <cmath>
#include <memory>
#include <string>

namespace {

using nlohmann::json;

// a stoppered cylinder of 60 mL of water and 25 mL of an oil
std::string bench(const std::string &more = "") {
	return R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "readings": "instruments",)" + more +
					R"("items": [{"id": "tube", "kind": "vessel", "glassware": "measuring_cylinder", "volume_ml": 100, "wall": "glass", "wall_g": 120, "at": [8, 3],
		"contents": {"water": {"g": 60}, "cyclohexane": {"g": 19.5}}}, {"id": "stopper", "kind": "stopper", "wall": "latex", "wall_g": 8, "hold_n": 30, "loss": 0.1, "at": [16, 12]}]})";
}
std::unique_ptr<lab::Lab> shaker(const std::string &more = "", bool stoppered = true) {
	std::string why;
	auto l = lab::Lab::open(bench(more), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	if (stoppered) {
		REQUIRE_MESSAGE(l->command(R"({"do": "attach", "item": "stopper", "to": "tube"})", why), why);
	}
	return l;
}
void ok(lab::Lab &l, const std::string &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c, why), c << ": " << why);
}
void run(lab::Lab &l, double seconds) {
	std::string why;
	REQUIRE_MESSAGE(l.run(std::llround(seconds * chem::TICKS_PER_SECOND), why), why);
}
lab::ItemView tube(const lab::Lab &l) {
	return l.view().items.at(0);
}
// shaken, then let be: the seconds until it is clear again
double clears(lab::Lab &l, const std::string &shake, double seconds) {
	ok(l, shake);
	run(l, seconds);
	ok(l, R"({"do": "shake", "vessel": "tube", "on": false})");
	run(l, 1.0 / 60.0);
	double s = 1.0 / 60.0;
	for (; s < 600.0 && tube(l).drops; s += 0.25) {
		run(l, 0.25);
	}
	return s;
}

} // namespace

TEST_CASE("shaken: an open vessel in hand spills instead of being refused (Stage 1637); a stoppered one's oil is drops of a size, and its clear water's level rises on its scale until it stands as two liquids again (Stage 560)") {
	std::string why;
	{
		// (Stage 1637) THIS USED TO BE A REFUSAL: "\"tube\" is open: shaken, it would spill; a stopper in its mouth
		// first". The lab could not keep that promise, because nothing modelled the spill. It keeps it now -- an open
		// vessel moved by hand tilts its liquid by atan(a / g) and loses what rides over its lip -- so the command is
		// taken and the refusal is gone. What it then loses is test_spill.cpp's (Stage 1637).
		auto l = shaker("", false);
		// at the KEY'S OWN BOUND, 20 m/s^2 -- a tilt of 63.9 deg. At 1 m/s^2 (5.8 deg) a cylinder 85 % full loses
		// nothing, and a check that it loses something then passes on EVAPORATION: 7.3e-5 mL over two seconds, which is
		// what my first mend of this very check measured and called a spill. A test must fail for the thing it names.
		CHECK(l->command(R"({"do": "shake", "vessel": "tube", "m_s2": 20.0, "for_s": 2.0})", why));
		// NOT `why.find("stopper")`: a command that is TAKEN leaves `why` as it was, so that check passes for every
		// success and could never have failed -- it read as a guard and guarded nothing (Watch's review of Stage 1637).
		// What the reversal promised is that the vessel SPILLS, so the thing to read is the liquid it has left.
		CHECK_MESSAGE(why.empty(), "the command was taken and still said something: " << why);
		const double before = tube(*l).liquid_ml;
		run(*l, 2.0);
		const double after = tube(*l).liquid_ml;
		MESSAGE("the open tube held " << before << " mL and holds " << after << " mL after two seconds at 20 m/s^2");
		// WHAT IS TRUE HERE, measured rather than wished for: this tube is a 100 mL measuring cylinder, whose profile
		// still holds 105.67 mL at 63.9 degrees (test_spill.cpp, Stage 1663), so 85 mL in it sheds NOTHING. My first
		// mend of this check asked for a loss over 1e-6 and passed on the 7.3e-5 mL the cylinder evaporates in two
		// seconds -- the same vacuity in a new coat. The spill itself is measured where a vessel can spill: a beaker.
		CHECK_MESSAGE(after > before - 0.01, "the cylinder shed liquid at 63.9 deg, where its profile says it holds 105.67 mL");
		CHECK_MESSAGE(!l->failed(), "the lab stopped: " << l->failure());
	}
	auto l = shaker();
	run(*l, 2.0);
	CHECK_FALSE(tube(*l).drops);
	ok(*l, R"({"do": "shake", "vessel": "tube"})");
	run(*l, 5.0);
	REQUIRE(tube(*l).drops);
	CHECK(tube(*l).shaken_w_kg == doctest::Approx(10.24));
	const lab::ItemView::Drops at = *tube(*l).drops;
	MESSAGE("drops of " << at.drop_mm << " mm, " << at.share * 100.0 << " % of " << at.ml() << " mL, front " << at.front_mm_s << " mm/s");
	CHECK(at.rising);
	CHECK(lab::measure(l->view(), lab::Quantity{ "tube", "liquids", "g" }).value_or(0.0) == 2.0);
	CHECK(at.drop_mm > 0.5);
	CHECK(at.drop_mm < 2.0);
	CHECK(at.share == doctest::Approx(0.295).epsilon(0.02));
	CHECK(at.ml() == doctest::Approx(tube(*l).liquid_ml).epsilon(0.01));
	ok(*l, R"({"do": "shake", "vessel": "tube", "on": false})");
	// its edge climbs, never back, and no step of a frame moves it by more than a hair
	double last = -1.0, most = 0.0, s = 0.0;
	for (; s < 600.0; s += 1.0 / 60.0) {
		run(*l, 1.0 / 60.0);
		if (!tube(*l).drops) {
			break;
		}
		const double edge = tube(*l).boundary_ml;
		REQUIRE(edge >= last - 1e-6);
		most = last >= 0.0 ? std::max(most, edge - last) : most;
		last = edge;
		REQUIRE(tube(*l).read_boundary_ml);
		CHECK(std::fabs(*tube(*l).read_boundary_ml - edge) < 1.5);
	}
	MESSAGE("clear after " << s << " s; the edge's largest move in a frame " << most << " mL, its last at " << last);
	CHECK(s > 5.0);
	CHECK(s < 120.0);
	CHECK(most < 0.2);
	CHECK(last == doctest::Approx(60.1).epsilon(0.03));
	run(*l, 1.0); // (its last drops' layers join those over and under)
	const auto liquids = lab::measure(l->view(), lab::Quantity{ "tube", "liquids", "g" });
	REQUIRE(liquids);
	CHECK(*liquids == 2.0);
}

TEST_CASE("shaken: harder and longer, its drops are smaller and it clears later; saved in the middle, it clears as it would have; with its knob off it never clouds (Stage 560)") {
	auto soft = shaker(), hard = shaker(), brief = shaker();
	const double a = clears(*soft, R"({"do": "shake", "vessel": "tube", "m_s": 1.0, "per_s": 3})", 6.0);
	const double b = clears(*hard, R"({"do": "shake", "vessel": "tube"})", 6.0);
	const double c = clears(*brief, R"({"do": "shake", "vessel": "tube"})", 0.5);
	MESSAGE("clear after " << a << " s (gently), " << b << " s (hard), " << c << " s (hard, half a second)");
	CHECK(b > 1.05 * a);
	CHECK(c < b);

	auto l = shaker();
	ok(*l, R"({"do": "shake", "vessel": "tube"})");
	run(*l, 3.0);
	std::string why;
	auto again = lab::Lab::load(l->save(), why);
	REQUIRE_MESSAGE(again != nullptr, why);
	for (lab::Lab *x : { l.get(), again.get() }) {
		run(*x, 1.0);
		ok(*x, R"({"do": "shake", "vessel": "tube", "on": false})");
		run(*x, 4.0);
	}
	CHECK(l->digest() == again->digest());

	auto ideal = shaker(R"("knobs": {"mixing.parting": false},)");
	ok(*ideal, R"({"do": "shake", "vessel": "tube"})");
	run(*ideal, 3.0);
	CHECK_FALSE(tube(*ideal).drops);

	// opened, the shake is over
	ok(*hard, R"({"do": "shake", "vessel": "tube"})");
	run(*hard, 0.5);
	ok(*hard, R"({"do": "detach", "item": "stopper"})");
	run(*hard, 0.1);
	CHECK(tube(*hard).shaken_w_kg == 0.0);
}

TEST_CASE("shaken by hand: the cylinder in hand moved quickly up and down clouds, carried slowly it does not; let be it clears; the S key shakes it the same; open, the key says why not (Stage 560)") {
	std::string why;
	const auto held = lab::Ui::open(bench(), why);
	REQUIRE_MESSAGE(held != nullptr, why);
	lab::Ui &ui = *held;
	ok(ui.lab(), R"({"do": "attach", "item": "stopper", "to": "tube"})");
	ui.whole_view();
	constexpr double FRAME = 1.0 / 60.0;
	for (int k = 0; k < 30; ++k) {
		ui.frame(FRAME);
	}
	float x = 0.0f, y = 0.0f;
	REQUIRE(reach::locate(ui, "item:tube", x, y));
	const auto pick = [&](float at_x, float at_y) {
		ui.pointer(at_x, at_y, false);
		ui.pointer(at_x, at_y, true);
		ui.pointer(at_x, at_y, false);
	};
	pick(x, y);
	// so many pixels each way, so many times a second
	const auto moved = [&](double px, double per_s, double seconds) {
		for (double t = 0.0; t < seconds; t += FRAME) {
			ui.pointer(x, y - static_cast<float>(px * std::sin(2.0 * 3.14159265358979 * per_s * t)), false);
			ui.frame(FRAME);
		}
	};
	moved(60.0, 0.5, 4.0);
	CHECK_FALSE(tube(ui.lab()).drops);
	CHECK(tube(ui.lab()).shaken_w_kg == 0.0);
	moved(40.0, 4.0, 4.0);
	CHECK(tube(ui.lab()).shaken_w_kg > 1.0);
	REQUIRE(tube(ui.lab()).drops);
	MESSAGE("by hand: " << tube(ui.lab()).shaken_w_kg << " W/kg, drops of " << tube(ui.lab()).drops->drop_mm << " mm");
	CHECK(tube(ui.lab()).drops->drop_mm < 4.0);
	moved(0.0, 1.0, 1.0);
	CHECK(tube(ui.lab()).shaken_w_kg == 0.0);
	CHECK(tube(ui.lab()).drops);
	// the key: a second each
	ui.key(lab::Ui::KeyText, 's');
	ui.key(lab::Ui::KeyText, 's');
	double shook = 0.0;
	for (int k = 0; k < 240; ++k) {
		ui.frame(FRAME);
		shook += tube(ui.lab()).shaken_w_kg > 0.0 ? FRAME : 0.0;
		CHECK((tube(ui.lab()).shaken_w_kg == 0.0 || std::fabs(tube(ui.lab()).shaken_w_kg - 10.24) < 1e-9));
	}
	CHECK(shook == doctest::Approx(2.0).epsilon(0.3));
	// put down in the middle of a shake: over
	ui.key(lab::Ui::KeyText, 's');
	ui.frame(FRAME);
	ui.frame(FRAME);
	CHECK(tube(ui.lab()).shaken_w_kg > 0.0);
	pick(x, y);
	ui.frame(FRAME);
	ui.frame(FRAME);
	CHECK(tube(ui.lab()).shaken_w_kg == 0.0);

	const auto other = lab::Ui::open(bench(), why);
	REQUIRE_MESSAGE(other != nullptr, why);
	lab::Ui &open = *other;
	open.whole_view();
	open.frame(FRAME);
	REQUIRE(reach::locate(open, "item:tube", x, y));
	open.pointer(x, y, false);
	open.pointer(x, y, true);
	open.pointer(x, y, false);
	open.key(lab::Ui::KeyText, 's');
	// (Stage 1637) and the key says no more about stoppers either: one motion cannot be a refusal by key and a spill by
	// hand. Pressing s on an open vessel shakes it, and what rides over its lip is lost.
	// (Stage 1663) `message().find("stopper")` passes on SILENCE as well as on a shake, so it cannot tell the reversal
	// from a key that does nothing -- which is the very thing Watch's play of Stage 1637 found twice. The press must
	// leave the vessel shaken, so the lab's own record of the hand's motion is read: `cmd_shake` writes "carry" for an
	// OPEN vessel (and "shake" only for a shut one, which is why `shaken_w_kg` reads 0 here and cannot be the test).
	CHECK(open.message().find("stopper") == std::string::npos);
	double shake_work = 0.0;
	for (const lab::ControlSetting &c : open.lab().view().controls) {
		if (c.item == "tube" && (c.control == "carry" || c.control == "shake")) {
			shake_work = std::max(shake_work, c.value);
		}
	}
	CHECK_MESSAGE(shake_work > 0.0, "s on the open tube left no motion in the lab's own record: a dead key would pass the rest of this case");
	double was = 0.0;
	for (const lab::ItemView &v : open.lab().view().items) {
		was = v.id == "tube" ? v.liquid_ml : was;
	}
	for (int f = 0; f < 120; ++f) {
		open.frame(FRAME);
	}
	double now = 0.0;
	for (const lab::ItemView &v : open.lab().view().items) {
		now = v.id == "tube" ? v.liquid_ml : now;
	}
	MESSAGE("s pressed on the open tube: " << was << " mL before, " << now << " mL after two seconds");
	// and the same honesty as above: this tube cannot spill at this fill, so what the press leaves is a vessel holding
	// what it held. The press's own effect is read where it can be: an open BEAKER, in test_spill.cpp (Stage 1637).
	// A check for a loss here would pass only on evaporation, which is what it would really be reading.
	CHECK_MESSAGE(now > was - 0.01, "the cylinder shed liquid at 63.9 deg, where its profile says it holds 105.67 mL");
	CHECK_MESSAGE(!open.lab().failed(), "the lab stopped: " << open.lab().failure());
}

TEST_CASE("shaken with a salt in its water, then let be in one run: the first film of oil to clear in a stoppered vessel has a temperature, every invariant held on the way (Stage 560)") {
	std::string why;
	auto l = lab::Lab::open(R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "readings": "instruments",
		"items": [{"id": "tube", "kind": "vessel", "glassware": "measuring_cylinder", "volume_ml": 100, "wall": "glass", "wall_g": 120, "at": [8, 3],
		"contents": {"water": {"g": 50}, "copper_sulfate_aq": {"mol": 0.01}, "cyclohexane": {"g": 19.5}}}, {"id": "stopper", "kind": "stopper", "wall": "latex", "wall_g": 8, "hold_n": 30, "loss": 0.1, "at": [16, 12]}]})", why);
	REQUIRE_MESSAGE(l != nullptr, why);
	ok(*l, R"({"do": "attach", "item": "stopper", "to": "tube"})");
	run(*l, 1.0);
	for (const double seconds : { 5.2, 1.0 }) {
		ok(*l, R"({"do": "shake", "vessel": "tube"})");
		run(*l, seconds);
		ok(*l, R"({"do": "shake", "vessel": "tube", "on": false})");
		run(*l, 75.0);
		CHECK_FALSE(tube(*l).drops);
		CHECK(tube(*l).celsius == doctest::Approx(20.0).epsilon(0.05));
	}
}

TEST_CASE("the S key with a stoppered cylinder chosen where it stands: shaken there, lifted and set down again, no hand on it; an open one says why not (Stage 560)") {
	std::string why;
	const auto held = lab::Ui::open(bench(), why);
	REQUIRE_MESSAGE(held != nullptr, why);
	lab::Ui &ui = *held;
	ui.whole_view();
	ui.frame(1.0 / 60.0);
	float x = 0.0f, y = 0.0f;
	REQUIRE(reach::locate(ui, "item:tube", x, y));
	const auto chosen = [&] {
		ui.pointer(x, y, false, lab::Ui::ModRight);
		ui.pointer(x, y, true, lab::Ui::ModRight);
		ui.pointer(x, y, false, lab::Ui::ModRight);
	};
	chosen();
	ui.key(lab::Ui::KeyText, 's');
	ui.frame(1.0 / 60.0);
	CHECK(tube(ui.lab()).shaken_w_kg == 0.0); // open
	ok(ui.lab(), R"({"do": "attach", "item": "stopper", "to": "tube"})");
	ui.frame(1.0 / 60.0);
	chosen();
	ui.key(lab::Ui::KeyText, 's');
	ui.key(lab::Ui::KeyText, 's');
	CHECK(tube(ui.lab()).shaken_w_kg == doctest::Approx(10.24));
	for (int k = 0; k < 110; ++k) {
		ui.frame(1.0 / 60.0);
	}
	CHECK(tube(ui.lab()).shaken_w_kg == doctest::Approx(10.24));
	CHECK(tube(ui.lab()).drops);
	for (int k = 0; k < 20; ++k) {
		ui.frame(1.0 / 60.0);
	}
	CHECK(tube(ui.lab()).shaken_w_kg == 0.0);
	CHECK(tube(ui.lab()).place == "bench");
}

TEST_CASE("shaken, the cloud spreads from the boundary into both liquids, the clear water's mark falling to the floor over some tenths of a second and by no step at once; shaken gently it takes longer (Stage 560)") {
	double took[2] = { 0.0, 0.0 };
	for (int gentle = 0; gentle < 2; ++gentle) {
		auto l = shaker();
		run(*l, 1.0);
		double was = tube(*l).boundary_ml, most = 0.0;
		ok(*l, gentle ? R"({"do": "shake", "vessel": "tube", "m_s": 0.6, "per_s": 3})" : R"({"do": "shake", "vessel": "tube"})");
		for (int k = 0; k < 120 && !(was <= 0.0); ++k) {
			run(*l, 1.0 / 60.0);
			REQUIRE(tube(*l).drops);
			const double now = tube(*l).boundary_ml;
			CHECK(now <= was + 1e-6);
			most = std::max(most, was - now);
			was = now;
			took[gentle] += 1.0 / 60.0;
		}
		MESSAGE("the cloud spread in " << took[gentle] << " s, at most " << most << " mL of the mark in a sixtieth");
		CHECK(was <= 0.0);
		CHECK(most < 8.0);
	}
	CHECK(took[0] > 0.15);
	CHECK(took[0] < 0.5);
	CHECK(took[1] > 1.5 * took[0]);
}

TEST_CASE("a stopper stays in the mouth of the cylinder a hand takes, carries and puts down, drawn over its glass all the way (Stage 560)") {
	std::string why;
	const auto held = lab::Ui::open(bench(), why);
	REQUIRE_MESSAGE(held != nullptr, why);
	lab::Ui &ui = *held;
	ok(ui.lab(), R"({"do": "attach", "item": "stopper", "to": "tube"})");
	ui.whole_view();
	constexpr double FRAME = 1.0 / 60.0;
	constexpr float width = 32.7279f; // the stopper's in that mouth
	// how far the stopper's middle is from the cylinder's and its top from its rim, pixels; whether it is drawn after it: the
	// cylinder is the tallest body, its stopper the narrow one lying nearest over its rim
	struct Seen {
		float dx = 1e9f, up = 1e9f, x = 0.0f, y = 0.0f;
		bool after = false;
	};
	const auto seen = [&] {
		namespace L = lab::optics_layout;
		const lab::OpticsScene &s = ui.optics();
		const int n = static_cast<int>(s.table.at(0));
		const auto r = [&](int b) { return &s.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS + L::RECT) * 4]; };
		int tall = 0;
		for (int b = 0; b < n; ++b) {
			tall = r(b)[3] > r(tall)[3] ? b : tall;
		}
		Seen out;
		out.x = r(tall)[0] + r(tall)[2] / 2;
		out.y = r(tall)[1];
		for (int b = 0; b < n; ++b) {
			if (std::fabs(r(b)[2] - width) < 0.5f && std::fabs(r(b)[3] - 16.0f) < 0.5f) {
				out.dx = r(b)[0] + r(b)[2] / 2 - out.x;
				out.up = out.y - r(b)[1];
				out.after = b > tall;
			}
		}
		return out;
	};
	for (int k = 0; k < 30; ++k) {
		ui.frame(FRAME);
	}
	const Seen stood = seen();
	CHECK(std::fabs(stood.dx) < 0.5f);
	CHECK(stood.up == doctest::Approx(8.0).epsilon(0.1));
	CHECK(stood.after);
	const auto stays = [&] {
		const Seen now = seen();
		CHECK(std::fabs(now.dx) < 1.0f);
		CHECK(std::fabs(now.up - stood.up) < 1.0f);
		CHECK(now.after);
		return now;
	};
	float x = 0.0f, y = 0.0f;
	REQUIRE(reach::locate(ui, "item:tube", x, y));
	const auto pick = [&](float at_x, float at_y) {
		ui.pointer(at_x, at_y, false);
		ui.pointer(at_x, at_y, true);
		ui.frame(FRAME);
		stays(); // pressed
		ui.pointer(at_x, at_y, false);
	};
	pick(x, y);
	float to = x;
	for (int k = 0; k < 60; ++k) {
		to = x + 3.0f * static_cast<float>(k);
		ui.pointer(to, y - 40.0f, false);
		ui.frame(FRAME);
		stays();
	}
	CHECK(seen().x > stood.x + 100.0f); // (it went)
	pick(to, y - 40.0f);
	for (int k = 0; k < 60; ++k) {
		ui.frame(FRAME);
		stays();
	}
	CHECK(ui.lab().view().items[0].place == "bench");
	CHECK(seen().x > stood.x + 100.0f);
}

TEST_CASE("a tube standing in a beaker goes with it when a hand takes it and carries it, and back with it when the lab refuses the move (Stage 560)") {
	std::string why;
	const auto held = lab::Ui::open(R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "beaker", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100, "at": [8, 8], "contents": {"water": {"g": 60}}},
		{"id": "in_it", "kind": "vessel", "glassware": "test_tube", "volume_ml": 18, "wall": "glass", "wall_g": 25, "at": [16, 8], "contents": {"water": {"g": 5}}}]})",
			why);
	REQUIRE_MESSAGE(held != nullptr, why);
	lab::Ui &ui = *held;
	ok(ui.lab(), R"({"do": "stand", "item": "in_it", "in": "beaker"})");
	ui.whole_view();
	constexpr double FRAME = 1.0 / 60.0;
	// the tube's middle from the beaker's and its top from its rim, and where the beaker is: the two told by their shapes
	struct Seen {
		float dx = 1e9f, up = 1e9f, x = 0.0f;
	};
	const auto seen = [&] {
		namespace L = lab::optics_layout;
		const lab::OpticsScene &s = ui.optics();
		const auto find = [&](float w, float h) -> const float * {
			for (int b = 0; b < static_cast<int>(s.table.at(0)); ++b) {
				const float *r = &s.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS + L::RECT) * 4];
				if (std::fabs(r[2] - w) < 0.1f && std::fabs(r[3] - h) < 0.1f) {
					return r;
				}
			}
			return nullptr;
		};
		const float *b = find(90.475f, 111.625f), *t = find(18.8f, 176.25f);
		REQUIRE(b != nullptr);
		REQUIRE(t != nullptr);
		return Seen{ t[0] + t[2] / 2 - b[0] - b[2] / 2, b[1] - t[1], b[0] };
	};
	for (int k = 0; k < 30; ++k) {
		ui.frame(FRAME);
	}
	const Seen stood = seen();
	const auto stays = [&] {
		const Seen now = seen();
		CHECK(std::fabs(now.dx - stood.dx) < 1.0f);
		CHECK(std::fabs(now.up - stood.up) < 1.0f);
	};
	float x = 0.0f, y = 0.0f;
	REQUIRE(reach::locate(ui, "item:beaker", x, y));
	const auto pick = [&](float at_x, float at_y) {
		ui.pointer(at_x, at_y, false);
		ui.pointer(at_x, at_y, true);
		ui.pointer(at_x, at_y, false);
	};
	pick(x + 30.0f, y + 20.0f);
	for (int k = 0; k < 60; ++k) {
		ui.pointer(x + 30.0f + 3.0f * static_cast<float>(k), y - 20.0f, false);
		ui.frame(FRAME);
		stays();
	}
	CHECK(seen().x > stood.x + 100.0f);
	pick(x + 207.0f, y - 20.0f);
	CHECK(ui.message().find("depends on where it stands") != std::string::npos); // (the lab's rule: the two go back, together)
	for (int k = 0; k < 60; ++k) {
		ui.frame(FRAME);
		stays();
	}
	CHECK(std::fabs(seen().x - stood.x) < 1.0f);
}
