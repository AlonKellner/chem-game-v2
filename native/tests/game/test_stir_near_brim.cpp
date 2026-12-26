// (Stage 1464, GAME_SPEC §6 A stir near the brim) the user's, of puzzle 4: "can we stir with a full cup? I think the stir
// should happen, but be constrained to some margin from the brim, so a cup almost full could not get the full power of a
// stir. If the liquid is close to the brim, we should fallback into a gentle stir, which doesn't change the liquid surface
// geometry". A cup's vortex keeps its rim a capillary length under the lip, and its bar turns no faster than makes it.
#include "lab/contents.hpp"
#include "lab/glassware.hpp"
#include "lab/lab.hpp"
#include "lab/smooth.hpp"
#include "lab/smooth_screen.hpp"
#include "lab/ui.hpp"
#include "reach.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <array>
#include <fstream>
#include <functional>
#include <sstream>
#include <utility>
#include <vector>
#include <cmath>
#include <memory>
#include <string>

namespace {

std::unique_ptr<lab::Lab> bench(const std::string &text) {
	std::string why;
	auto l = lab::Lab::open(text, why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l;
}
void must(lab::Lab &l, const nlohmann::json &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c.dump(), why), c.dump() << ": " << why);
}
lab::ItemView item(const lab::Lab &l, const std::string &id) {
	const lab::LabView v = l.view();
	const auto it = std::find_if(v.items.begin(), v.items.end(), [&](const lab::ItemView &x) { return x.id == id; });
	REQUIRE(it != v.items.end());
	return *it;
}
double water_g(const lab::Lab &l, const std::string &id) {
	return lab::grams(item(l, id), "water");
}
nlohmann::json stir(const char *vessel) {
	return nlohmann::json{ { "do", "stir" }, { "vessel", vessel }, { "on", true } };
}
nlohmann::json wait_s(double s) {
	return nlohmann::json{ { "do", "wait" }, { "seconds", s } };
}

// a 50 mL beaker of 40 g of water beside a 250 mL one of 100 g to fill it from
const char *FILLING = R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20}, "items": [
	{"id": "cup", "kind": "vessel", "glassware": "beaker", "volume_ml": 50, "wall": "glass", "wall_g": 40, "at": [10, 23],
	 "contents": {"water": {"g": 40}}},
	{"id": "jug", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [26, 22],
	 "contents": {"water": {"g": 100}}}]})";


// A hand at a person's pace (as test_ui_candle.cpp's, Stage 783): the pointer glides over frames of 1/60 s, rests about a
// second between gestures, holds its button a tenth of a second in a click. `frame` plays one frame.
struct PacedHand {
	static constexpr int GLIDE = 45, REST = 60, PRESS = 6;
	lab::Ui &ui;
	std::function<void()> frame;
	float x = 960.0f, y = 20.0f;
	bool down = false;
	int mods = 0;

	PacedHand(lab::Ui &screen, std::function<void()> play) :
			ui(screen), frame(std::move(play)) {}

	void frames(int n) {
		for (int k = 0; k < n; ++k) {
			ui.pointer(x, y, down, mods);
			frame();
			REQUIRE_MESSAGE(!ui.lab().failed(), ui.message());
		}
	}
	void rest() { frames(REST); }
	void glide_to(float to_x, float to_y) {
		const float from_x = x, from_y = y;
		for (int k = 1; k <= GLIDE; ++k) {
			const float t = static_cast<float>(k) / static_cast<float>(GLIDE);
			x = from_x + (to_x - from_x) * t;
			y = from_y + (to_y - from_y) * t;
			frames(1);
		}
	}
	void glide(const std::string &what) {
		std::vector<std::array<float, 2>> way;
		REQUIRE_MESSAGE(reach::way_to(ui, what, x, y, down, way), "not on the screen: " << what);
		for (const auto &point : way) {
			glide_to(point[0], point[1]);
		}
	}
	void press(bool held, int with = 0) {
		down = held;
		mods = with;
		frames(1);
	}
	void click_here(int with = 0) {
		press(true, with);
		frames(PRESS);
		press(false, with);
		mods = 0;
	}
	void click(const std::string &what, int with = 0) {
		rest();
		glide(what);
		frames(PRESS);
		click_here(with);
	}
};

std::string repo_text(const std::string &relative) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/" + relative);
	REQUIRE_MESSAGE(static_cast<bool>(in), relative);
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
}

// a 50 mL beaker of 64 g of water, its stirred vortex clear of its margin, beside a 250 mL one of 100 g to fill it from
const char *NEAR = R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20}, "items": [
	{"id": "cup", "kind": "vessel", "glassware": "beaker", "volume_ml": 50, "wall": "glass", "wall_g": 40, "at": [10, 23],
	 "contents": {"water": {"g": 64}}},
	{"id": "jug", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [26, 22],
	 "contents": {"water": {"g": 100}}}]})";
const char *NEAR_FULL = R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20}, "items": [
	{"id": "cup", "kind": "vessel", "glassware": "beaker", "volume_ml": 50, "wall": "glass", "wall_g": 40, "at": [10, 23],
	 "contents": {"water": {"g": 74}}},
	{"id": "jug", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [26, 22],
	 "contents": {"water": {"g": 100}}}]})";

} // namespace

// how far a 50 mL beaker's liquid's rim stands over its lip, cm (under it: less than nought), its vortex's share as drawn
double over_lip_cm(const lab::ItemView &v, double vortex) {
	const lab::glass::Vessel *g = lab::glass::find("beaker", 50.0);
	REQUIRE(g != nullptr);
	const double sediment = v.sediment_ml(), mixture = v.liquid_ml + v.solid_ml - sediment;
	const lab::contents::Lying l = lab::contents::lying(*g, 0.0, mixture, sediment, vortex, 1);
	return l.liquid_level - l.lip_level;
}

// (the limits, set before the numbers were read: the user's words, as Chem put them, 2026-12-25)
constexpr double MARGIN_CM = 0.25; // its rim no nearer the lip than water's capillary length (2.7 mm), less a twentieth
constexpr double WAITS_S = 60.0; // what a player would wait for its chalk to be up

TEST_CASE("stir near the brim: puzzle 4's cup A, as set (70 g of water over its chalk, 3 mm under the lip), stirred: none of its water goes over, its rim climbs no nearer the lip than water's capillary length, and its chalk is up in a minute (Stage 1464)") {
	auto l = bench(pupil::read("data/puzzles/no_room.json"));
	const double before = water_g(*l, "cup_a");
	const double still = over_lip_cm(item(*l, "cup_a"), 0.0);
	must(*l, stir("cup_a"));
	double deepest = 0.0, nearest = -1e9, up_s = -1.0, most_j = 0.0;
	for (int f = 0; f < 60 * 120; ++f) {
		must(*l, wait_s(1.0 / 60.0));
		const lab::ItemView a = item(*l, "cup_a");
		deepest = std::max(deepest, a.vortex);
		nearest = std::max(nearest, over_lip_cm(a, a.vortex));
		most_j = std::max(most_j, a.swirl_j);
		if (up_s < 0.0 && a.suspended >= 0.5) {
			up_s = (f + 1) / 60.0;
		}
	}
	const double after = water_g(*l, "cup_a");
	MESSAGE("cup A: " << before << " g of water, " << after << " g after two minutes stirred; still, its surface " << -10.0 * still << " mm under the lip; stirred, its rim at the nearest " << -10.0 * nearest << " mm under it (it climbed " << 10.0 * (nearest - still) << " mm); its vortex's share at most " << deepest << ", its turning at most " << most_j << " J; half its chalk up at " << up_s << " s");
	CHECK(after > before - 0.05); // (what two minutes' evaporation takes is milligrams; over the lip, grams)
	CHECK(nearest <= -MARGIN_CM);
	CHECK(up_s > 0.0);
	CHECK(up_s <= WAITS_S);
}

TEST_CASE("stir near the brim: a 50 mL cup filled to its brim, stirred a minute, keeps all of its water and a flat surface, and is stirred (Stage 1464)") {
	auto l = bench(FILLING);
	must(*l, nlohmann::json{ { "do", "pour" }, { "from", "jug" }, { "to", "cup" }, { "ml", 34.2 } });
	const double before = water_g(*l, "cup");
	REQUIRE(before >= 74.0);
	must(*l, stir("cup"));
	double deepest = 0.0, most_j = 0.0;
	for (int s = 0; s < 60; ++s) {
		must(*l, wait_s(1.0));
		const lab::ItemView c = item(*l, "cup");
		deepest = std::max(deepest, c.vortex);
		most_j = std::max(most_j, c.swirl_j);
	}
	const double after = water_g(*l, "cup");
	MESSAGE("the cup at its brim: " << before << " g of water, " << after << " g after a minute stirred; its vortex's share at most " << deepest << ", its turning " << most_j << " J");
	CHECK(after > before - 0.05);
	CHECK(deepest < 1e-3);
	CHECK(most_j > 0.0);
}

// its vortex's depth as drawn, cm
double vortex_cm(const lab::ItemView &v) {
	const lab::glass::Vessel *g = lab::glass::find("beaker", 50.0);
	REQUIRE(g != nullptr);
	const double sediment = v.sediment_ml(), mixture = v.liquid_ml + v.solid_ml - sediment;
	return lab::contents::lying(*g, 0.0, mixture, sediment, v.vortex, 1).vortex.height;
}

// (the step's limit, set before its numbers were read (a second time: the first was on the vortex's share, which is of
// its energy, and goes to nought as the root of the room left while what is drawn goes as the room): what is drawn moves
// in a frame by no more than half a millimetre past what the pour itself moved the surface by (a pixel of the bench
// is 0.8 mm)
constexpr double STEP_CM = 0.05;

TEST_CASE("stir near the brim: a 50 mL cup filled slowly while stirred from 40 g to 48 g: at every frame, a pour's first among them, its rim keeps the margin under its lip (Stage 1464)") {
	// (the third gate's failure, 9e67b08e9: at 47 g, a pour's first frame, its rim stood at the lip)
	auto l = bench(FILLING);
	must(*l, stir("cup"));
	must(*l, wait_s(10.0));
	double nearest = -1e9, at_g = 0.0;
	int at_frame = -1;
	for (int pours = 0; pours < 60 && water_g(*l, "cup") < 48.0; ++pours) {
		must(*l, nlohmann::json{ { "do", "pour" }, { "from", "jug" }, { "to", "cup" }, { "ml", 0.2 } });
		for (int f = 0; f < 15; ++f) {
			must(*l, wait_s(1.0 / 60.0));
			const lab::ItemView c = item(*l, "cup");
			const double past = over_lip_cm(c, c.vortex) - std::max(over_lip_cm(c, 0.0), -MARGIN_CM);
			if (past > nearest) {
				nearest = past;
				at_g = water_g(*l, "cup");
				at_frame = f;
			}
		}
	}
	MESSAGE("its rim at the most " << 10.0 * nearest << " mm past the margin, at " << at_g << " g, a pour's frame " << at_frame);
	CHECK(water_g(*l, "cup") >= 48.0);
	CHECK(nearest <= 0.0);
}

TEST_CASE("stir near the brim: a 50 mL cup filled slowly while stirred: its vortex as before while it has room, less as it fills, none at the brim, and what is drawn never steps; nothing goes over its lip (Stage 1464)") {
	auto l = bench(FILLING);
	must(*l, stir("cup"));
	must(*l, wait_s(10.0));
	const lab::ItemView first = item(*l, "cup");
	const double roomy = first.vortex;
	double share = roomy, depth = vortex_cm(first), rim = over_lip_cm(first, first.vortex), still = over_lip_cm(first, 0.0);
	double share_step = 0.0, depth_step = 0.0, rim_step = 0.0, lost = 0.0, nearest = -1e9;
	int pours = 0;
	for (; pours < 200 && water_g(*l, "cup") < 74.0; ++pours) {
		const double was = water_g(*l, "cup");
		must(*l, nlohmann::json{ { "do", "pour" }, { "from", "jug" }, { "to", "cup" }, { "ml", 0.2 } });
		const double poured = water_g(*l, "cup") - was;
		for (int f = 0; f < 15; ++f) {
			must(*l, wait_s(1.0 / 60.0));
			const lab::ItemView c = item(*l, "cup");
			const double d = vortex_cm(c), r = over_lip_cm(c, c.vortex), s0 = over_lip_cm(c, 0.0);
			if (std::fabs(d - depth) > 0.5 * STEP_CM || std::fabs((r - rim) - (s0 - still)) > 0.5 * STEP_CM) {
				MESSAGE("at " << water_g(*l, "cup") << " g, pour " << pours << " frame " << f << ": its share " << share << " to " << c.vortex << ", its depth " << 10.0 * depth << " to " << 10.0 * d << " mm, its rim " << -10.0 * rim << " to " << -10.0 * r << " mm under the lip (still, " << -10.0 * still << " to " << -10.0 * s0 << ")");
			}
			share_step = std::max(share_step, std::fabs(c.vortex - share));
			depth_step = std::max(depth_step, std::fabs(d - depth));
			rim_step = std::max(rim_step, std::fabs((r - rim) - (s0 - still)));
			nearest = std::max(nearest, r - std::max(s0, -MARGIN_CM)); // (its rim past the margin, or past the still surface where that is over it)
			share = c.vortex;
			depth = d;
			rim = r;
			still = s0;
		}
		lost = std::max(lost, was + poured - water_g(*l, "cup"));
	}
	MESSAGE("with room, its vortex's share " << roomy << " (" << 10.0 * vortex_cm(first) << " mm deep); at " << water_g(*l, "cup") << " g after " << pours << " pours, " << share << "; its largest steps in a sixtieth of a second: the share " << share_step << ", the depth " << 10.0 * depth_step << " mm, the rim past the surface's own " << 10.0 * rim_step << " mm; its rim's climb at the most " << 10.0 * nearest << " mm past the margin (or the still surface over it); the most a pour's quarter second lost " << lost << " g");
	CHECK(roomy > 0.5);
	CHECK(water_g(*l, "cup") >= 74.0);
	CHECK(share < 1e-3);
	// (the depth's and the rim's steps are said, not held: a pour set down in one frame moves the surface at once itself, and
	// what is seen is held by SM1 over a pour at a person's pace, below, as Chem had it)
	CHECK(nearest <= 0.0);
	CHECK(lost < 0.01);
}

namespace {
// (Stage 1464) a stirred 50 mL cup on the screen, walked by SM1 at a person's pace: filled from the jug held over it, from
// 64 g (clear of its margin) to its brim; or, at its brim, poured into the jug to 64 g. Two walks, each its own entry (a
// walk is dear: the one walk over both took the gate past its fifteen minutes)
void stirred_walk(bool filling) {
	std::vector<lab::SmoothExcluded> declared;
	std::vector<std::string> excluded;
	std::string refused;
	REQUIRE_MESSAGE(lab::smooth_excluded(repo_text("data/smooth.json"), declared, refused), refused);
	for (const lab::SmoothExcluded &e : declared) {
		excluded.push_back(e.id);
	}
	double clock_ms = 0.0;
	const auto clock = [&clock_ms] { return clock_ms += 0.25; };
	const auto open = [&] {
		std::string why;
		auto u = lab::Ui::open(filling ? NEAR : NEAR_FULL, why);
		REQUIRE_MESSAGE(u != nullptr, why);
		u->set_clock(clock);
		return u;
	};
	auto ui = open();
	std::unique_ptr<lab::SmoothScreen> screen;
	std::unique_ptr<lab::SmoothWalk> walk;
	bool walking = false;
	int played = 0;
	double was_share = -1.0;
	PacedHand hand(*ui, [&] {
		if (walking) {
			walk->frame(1.0 / 60.0);
		} else {
			ui->frame(1.0 / 60.0);
		}
		++played;
		// (said, not held: a frame where the cup's drawn vortex steps by over a tenth of its share)
		const lab::ItemView c = item(ui->lab(), "cup");
		if (was_share >= 0.0 && std::fabs(c.vortex - was_share) > 0.1) {
			MESSAGE("frame " << played << " (" << played / 60.0 << " s): the cup's vortex " << was_share << " to " << c.vortex << " at " << lab::grams(c, "water") << " g, tilted " << c.tilt << ", " << c.place);
		}
		was_share = c.vortex;
	});
	REQUIRE(ui->speed() == 1.0);
	hand.click("item:cup", lab::Ui::ModRight); // (an item's controls are shown for the item chosen, Stage 22)
	hand.click("stir:cup");
	hand.frames(10 * 60); // (its vortex turned up)
	REQUIRE(item(ui->lab(), "cup").stirred);
	const lab::ItemView roomy = item(ui->lab(), "cup");
	ui->key(lab::Ui::KeyEscape); // (the cup let go of as chosen: its details closed)
	hand.rest();
	REQUIRE_FALSE(ui->hand_busy()); // (a walk begins where its screen can be placed: nothing yet in hand)
	screen = std::make_unique<lab::SmoothScreen>(*ui, open);
	walk = std::make_unique<lab::SmoothWalk>(*screen, lab::SmoothMeasure{}, excluded);
	walking = true;
	const int walked_from = played;
	double filled_g = 0.0, filled_s = 0.0, emptied_g = 0.0, emptied_s = 0.0, let_go_s = -1.0;
	lab::ItemView full;
	if (filling) {
		hand.click("item:jug");
		hand.rest();
		hand.glide("item:cup");
		hand.press(true);
		// the limit, set before any reading: a minute of the screen held to fill it
		const int pressed = played;
		while (played - pressed < 60 * 60 && water_g(ui->lab(), "cup") < 74.0) {
			hand.frames(1);
		}
		filled_g = water_g(ui->lab(), "cup");
		filled_s = (played - pressed) / 60.0;
		let_go_s = (played - walked_from) / 60.0;
		hand.press(false);
		hand.frames(60);
		full = item(ui->lab(), "cup");
	} else {
		// at its brim, poured into the jug to clear of its margin (the same minute's limit)
		hand.click("item:cup");
		hand.rest();
		hand.glide("item:jug");
		hand.press(true);
		const int tipped = played;
		while (played - tipped < 60 * 60 && water_g(ui->lab(), "cup") > 64.0) {
			hand.frames(1);
		}
		emptied_g = water_g(ui->lab(), "cup");
		emptied_s = (played - tipped) / 60.0;
		hand.press(false);
		hand.frames(60);
	}
	walk->finish();
	walking = false;
	const lab::SmoothReport &report = walk->report();
	for (const lab::SmoothFound &f : report.found) {
		MESSAGE("changed at once at " << f.screen_s << " s (lab " << f.lab_s << "): the tile at " << f.move.x << "," << f.move.y << ", " << f.move.tiles << " tiles, body " << f.move.body);
	}
	MESSAGE("before, its vortex's share " << roomy.vortex << " at " << lab::grams(roomy, "water") << " g; filled to " << filled_g << " g in " << filled_s << " s held; a second after, " << full.vortex << " and " << lab::grams(full, "water") << " g; poured to " << emptied_g << " g in " << emptied_s << " s held; " << report.frames << " frames walked, " << report.found.size() << " found, " << report.unresolved << " unresolved");
	if (filling) {
		CHECK(roomy.vortex > 0.5);
		CHECK(filled_g >= 74.0);
		CHECK(lab::grams(full, "water") > filled_g - 0.05);
		CHECK(full.vortex < 1e-3);
	} else {
		CHECK(roomy.vortex < 1e-3);
		CHECK(emptied_g <= 64.0);
	}
	CHECK(screen->failure() == "");
	CHECK(report.shown > 0);
	// (main's own, not the stir's: the jug's press let go over the cup, its stream's tail ends in the cup's picture at once,
	// the same row at the same moment on main's code (some 0.35 s after the press is let go: TDD §4); Screen's Stage 1534
	// makes it smooth and takes this out. Any other row is this stage's)
	size_t own = 0;
	for (const lab::SmoothFound &f : report.found) {
		own += filling && f.screen_s >= let_go_s && f.screen_s <= let_go_s + 1.0 ? 0 : 1;
	}
	MESSAGE("the press let go at " << let_go_s << " s of the walk");
	CHECK(own == 0);
}
} // namespace

TEST_CASE("stir near the brim: on the screen, a stirred 50 mL cup filled from a jug held over it at a person's pace, from clear of its margin to its brim: nothing on the bench changes at once (SM1), and nothing goes over its lip (Stage 1464)") {
	stirred_walk(true);
}

TEST_CASE("stir near the brim: on the screen, a stirred 50 mL cup at its brim poured into a jug at a person's pace to clear of its margin: nothing on the bench changes at once (SM1) (Stage 1464)") {
	stirred_walk(false);
}

TEST_CASE("stir near the brim: puzzle 4 solved with cup A stirred all along: its water poured off into B, the acid onto the chalk, both goals, and in what time (Stage 1464)") {
	auto l = bench(pupil::read("data/puzzles/no_room.json"));
	must(*l, stir("cup_a"));
	must(*l, wait_s(10.0));
	must(*l, nlohmann::json{ { "do", "pour" }, { "from", "cup_a" }, { "to", "cup_b" }, { "all", true } });
	must(*l, nlohmann::json{ { "do", "pour" }, { "from", "acid" }, { "to", "cup_a" }, { "all", true } });
	double met_s = -1.0;
	for (int s = 1; s <= 600 && met_s < 0.0; ++s) {
		must(*l, wait_s(1.0));
		const auto &goals = l->view().goals;
		if (!goals.empty() && std::all_of(goals.begin(), goals.end(), [](const lab::Goal &g) { return g.met; })) {
			met_s = s;
		}
	}
	MESSAGE("puzzle 4, cup A stirred: both goals met " << met_s << " s after the acid went onto the chalk");
	CHECK(met_s > 0.0); // (the limit, set before the reading: the puzzle's own test's ten minutes)
}


TEST_CASE("stir near the brim: a 50 mL beaker stirred at 60, 75 and 90 % of its 74.5 mL: how long its liquid takes to blend, and its vortex, said (Stage 1464)") {
	for (const double full : { 0.60, 0.75, 0.90 }) {
		const std::string text = std::string(R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20}, "items": [
			{"id": "cup", "kind": "vessel", "glassware": "beaker", "volume_ml": 50, "wall": "glass", "wall_g": 40, "at": [10, 23],
			 "contents": {"water": {"g": )") + std::to_string(0.998 * full * 74.5) + "}}}]}";
		auto l = bench(text);
		must(*l, stir("cup"));
		must(*l, wait_s(10.0));
		const lab::ItemView c = item(*l, "cup");
		MESSAGE((100.0 * full) << " % full (" << lab::grams(c, "water") << " g): blends in " << c.blend_s << " s; its vortex's share " << c.vortex << ", " << 10.0 * vortex_cm(c) << " mm deep, its rim " << -10.0 * over_lip_cm(c, c.vortex) << " mm under the lip (still, " << -10.0 * over_lip_cm(c, 0.0) << ")");
		CHECK(c.blend_s > 0.0);
	}
}

TEST_CASE("stir near the brim: a save gains the brim and the swirl's signature where its brim is near; one made before, without them, still opens and stirs on, flat at its brim (Stage 1464)") {
	auto l = bench(FILLING);
	must(*l, nlohmann::json{ { "do", "pour" }, { "from", "jug" }, { "to", "cup" }, { "ml", 34.2 } });
	must(*l, stir("cup"));
	must(*l, wait_s(5.0));
	nlohmann::json save = nlohmann::json::parse(l->save());
	nlohmann::json *cup = nullptr;
	for (nlohmann::json &i : save["bench"]["items"]) {
		if (i.value("id", "") == "cup") {
			cup = &i;
		}
	}
	REQUIRE(cup != nullptr);
	CHECK(cup->contains("brim"));
	CHECK(cup->contains("swirl_holds"));
	// as a save made before this stage holds it: neither
	cup->erase("brim");
	cup->erase("swirl_holds");
	std::string why;
	auto old = lab::Lab::load(save.dump(), why);
	REQUIRE_MESSAGE(old != nullptr, why);
	double deepest = 0.0;
	for (int s = 0; s < 10; ++s) {
		must(*old, wait_s(1.0));
		deepest = std::max(deepest, item(*old, "cup").vortex);
	}
	MESSAGE("an older save stirred on ten seconds: its vortex's share at most " << deepest);
	CHECK(item(*old, "cup").stirred);
	CHECK(deepest < 1e-3);
}
