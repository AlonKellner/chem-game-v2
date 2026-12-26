// (Stage 1572, GAME_SPEC §18 SM1; Screen's 1534 with it) A pour's end: the vessel eases back upright and the stream's last
// liquid falls on as a tail, never stood upright or cleared in a frame. Main's walk found gravimetric's and sulfate's
// wash bottle (10 mL typed, "pour") stood up at once as its pour ended, its stream gone with it (steps 17 and 19, 78 by
// eye over 23 tiles). Walked here at a person's pace, frames of 1/60 s, at 1x, at 60x and with the clock stood at the end.
#include "lab/lab.hpp"
#include "lab/conditions.hpp"
#include "lab/smooth.hpp"
#include "lab/smooth_screen.hpp"
#include "lab/ui.hpp"
#include "paced_hand.hpp"

#include <doctest/doctest.h>

#include <memory>
#include <string>

namespace {

// gravimetric's wash bottle (500 mL, 400 g of water) beside a 250 mL beaker
const char *WASH = R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20}, "items": [
	{"id": "water", "kind": "vessel", "glassware": "bottle", "volume_ml": 500, "wall": "glass", "wall_g": 300, "at": [14, 22],
	 "contents": {"water": {"g": 400}}},
	{"id": "beaker", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [24, 22]}]})";

double water_g(lab::Ui &ui, const std::string &id) {
	for (const lab::ItemView &v : ui.lab().view().items) {
		if (v.id == id) {
			return lab::grams(v, "water");
		}
	}
	FAIL("no item " << id);
	return 0.0;
}

// 10 mL typed and poured from the bottle into the beaker, walked from before the drag to `after_s` past the pour's end;
// at `speed` (the slider's), and with the clock stood `stood_s` from the pour's end (and set going again after)
lab::SmoothReport poured(const std::string &speed, double stood_s, double after_s, double &got_g) {
	double clock_ms = 0.0;
	const auto clock = [&clock_ms] { return clock_ms += 0.25; };
	const auto open = [&] {
		std::string why;
		auto u = lab::Ui::open(WASH, why);
		REQUIRE_MESSAGE(u != nullptr, why);
		u->set_clock(clock);
		return u;
	};
	auto ui = open();
	lab::SmoothScreen screen(*ui, open);
	lab::SmoothWalk walk(screen, lab::SmoothMeasure{});
	PacedHand hand(*ui, [&] {
		walk.frame(1.0 / 60.0);
		REQUIRE(ui->lab().failure().empty());
	});
	if (speed != "speed:1") {
		hand.click(speed);
	}
	hand.drag("item:water", "item:beaker");
	hand.rest();
	hand.type("10");
	hand.click("panel:pour");
	// the limit, set before any reading: a minute of the screen for the pour
	for (int f = 0; f < 60 * 60 && water_g(*ui, "beaker") < 9.9; ++f) {
		hand.frames(1);
	}
	REQUIRE(water_g(*ui, "beaker") >= 9.9);
	if (stood_s > 0.0) {
		hand.click("pause");
		hand.frames(static_cast<int>(stood_s * 60.0));
		hand.click("pause");
	}
	hand.frames(static_cast<int>(after_s * 60.0));
	walk.finish();
	got_g = water_g(*ui, "beaker");
	const lab::SmoothReport &r = walk.report();
	for (const lab::SmoothFound &f : r.found) {
		MESSAGE(speed << ": changed at once at " << f.screen_s << " s (lab " << f.lab_s << "): the tile at " << f.move.x << "," << f.move.y << ", " << f.move.tiles << " tiles, body " << f.move.body);
	}
	MESSAGE(speed << (stood_s > 0.0 ? ", stood" : "") << ": " << got_g << " g in the beaker; " << r.frames << " frames walked, " << r.found.size() << " found");
	CHECK(screen.failure() == "");
	CHECK(r.shown > 0);
	return r;
}

} // namespace

TEST_CASE("pour ends: 10 mL poured from the wash bottle at 1x: the bottle eases back and its stream's tail falls on; nothing changes at once, and the beaker gets its 10 mL (Stage 1572)") {
	double got = 0.0;
	const lab::SmoothReport r = poured("speed:1", 0.0, 3.0, got);
	CHECK(r.found.empty());
	CHECK(got == doctest::Approx(10.0).epsilon(0.02));
}

TEST_CASE("pour ends: the same at 60x: its tail, under a frame long, changes nothing at once (Stage 1572)") {
	double got = 0.0;
	const lab::SmoothReport r = poured("speed:60", 0.0, 3.0, got);
	CHECK(r.found.empty());
	CHECK(got == doctest::Approx(10.0).epsilon(0.02));
}

TEST_CASE("pour ends: the same with the clock stood two seconds as it ends: nothing falls while it stands, and nothing changes at once as it goes on (Stage 1572)") {
	double got = 0.0;
	const lab::SmoothReport r = poured("speed:1", 2.0, 3.0, got);
	CHECK(r.found.empty());
	CHECK(got == doctest::Approx(10.0).epsilon(0.02));
}
