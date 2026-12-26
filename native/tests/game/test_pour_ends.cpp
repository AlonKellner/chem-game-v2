// (Stage 1572, GAME_SPEC §18 SM1; Screen's 1534 with it) A pour's end: the vessel eases back upright and the stream's last
// liquid falls on as a tail, never stood upright or cleared in a frame. Main's walk found gravimetric's and sulfate's
// wash bottle (10 mL typed, "pour") stood up at once as its pour ended, its stream gone with it (steps 17 and 19, 78 by
// eye over 23 tiles). Walked here at a person's pace, frames of 1/60 s, at 1x, at 60x and with the clock stood at the end.
#include "lab/lab.hpp"
#include "lab/conditions.hpp"
#include "lab/smooth.hpp"
#include "lab/smooth_screen.hpp"
#include "lab/ui.hpp"
#include "lab/verify.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <memory>
#include <string>

namespace {

// gravimetric's wash bottle (500 mL, 400 g of water) beside a 250 mL beaker
const char *WASH = R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20}, "items": [
	{"id": "water", "kind": "vessel", "glassware": "bottle", "volume_ml": 500, "wall": "glass", "wall_g": 300, "at": [14, 22],
	 "contents": {"water": {"g": 400}}},
	{"id": "beaker", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [24, 22]}]})";

// the play, a step at a time as a lesson's (a person's pace: lab::play_as_person): the bottle dragged over the beaker, 10
// typed and poured, at `speed` first where it is not 1x; and, `stood`, the clock stood as the pour ends and set going
// again a step later; then a step of the hand's own (the slider set back) for the frames after
std::string lesson(const std::string &speed, bool stood) {
	nlohmann::json play = nlohmann::json::array();
	if (speed != "speed:1") {
		play.push_back({ { "click", speed } });
	}
	play.push_back({ { "drag", { "item:water", "item:beaker" } } });
	play.push_back({ { "type", "10" } });
	play.push_back({ { "click", "panel:pour" } });
	const nlohmann::json poured = { { "text", "poured" }, { "when", { { "item", "beaker" }, { "species", "water" }, { "above_g", 9.9 } } } };
	nlohmann::json steps = nlohmann::json::array();
	steps.push_back({ { "title", "Pour" }, { "text", "Pour 10 mL into the beaker." }, { "checks", { poured } }, { "play", play } });
	if (stood) {
		steps.push_back({ { "title", "Stand" }, { "text", "Stand the clock." }, { "checks", { poured } }, { "play", { { { "click", "pause" } } } } });
		steps.push_back({ { "title", "Go on" }, { "text", "Set it going." }, { "checks", { poured } }, { "play", { { { "click", "pause" } } } } });
	}
	steps.push_back({ { "title", "After" }, { "text", "Set the clock to 1x." }, { "checks", { poured } }, { "play", { { { "click", "speed:1" } } } } });
	return nlohmann::json{ { "format", "chem-tutorial/1" }, { "title", "pour ends" }, { "steps", steps } }.dump();
}

// walked as main's walk walks a lesson (chem_tool smooth: lab::Pupil, frames of 1/60 s), what SM1 finds; the beaker's water
lab::SmoothReport poured(const std::string &speed, bool stood, double &got_g) {
	const std::string tutorial = lesson(speed, stood);
	std::string why;
	std::unique_ptr<lab::Pupil> pupil = lab::Pupil::open(WASH, tutorial, true, why);
	REQUIRE_MESSAGE(pupil != nullptr, why);
	double clock_ms = 0.0;
	const auto clock = [&clock_ms] { return clock_ms += 0.25; };
	pupil->ui->set_clock(clock);
	lab::SmoothScreen screen(*pupil->ui, [&] {
		std::string refused;
		std::unique_ptr<lab::Pupil> other = lab::Pupil::open(WASH, tutorial, true, refused);
		std::unique_ptr<lab::Ui> ui = other ? std::move(other->ui) : nullptr;
		if (ui) {
			ui->set_clock(clock);
		}
		return ui;
	});
	lab::SmoothWalk walk(screen, lab::SmoothMeasure{});
	pupil->on_frame = [&](double seconds) { walk.frame(seconds); };
	const bool played = lab::play_as_person(*pupil, 60.0, why);
	walk.finish();
	REQUIRE_MESSAGE(played, why);
	got_g = 0.0;
	for (const lab::ItemView &v : pupil->ui->lab().view().items) {
		if (v.id == "beaker") {
			got_g = lab::grams(v, "water");
		}
	}
	const lab::SmoothReport &r = walk.report();
	for (const lab::SmoothFound &f : r.found) {
		MESSAGE(speed << ": changed at once at " << f.screen_s << " s (lab " << f.lab_s << "): the tile at " << f.move.x << "," << f.move.y << ", " << f.move.tiles << " tiles, body " << f.move.body);
	}
	MESSAGE(speed << std::string(stood ? ", stood" : "") << ": " << got_g << " g in the beaker; " << r.frames << " frames walked, " << r.found.size() << " found");
	CHECK(screen.failure() == "");
	CHECK(r.shown > 0);
	return r;
}

} // namespace

TEST_CASE("pour ends: 10 mL poured from the wash bottle at 1x: the bottle eases back and its stream's tail falls on; nothing changes at once, and the beaker gets its 10 mL (Stage 1572)") {
	double got = 0.0;
	const lab::SmoothReport r = poured("speed:1", false, got);
	CHECK(r.found.empty());
	CHECK(got == doctest::Approx(10.0).epsilon(0.02));
}

TEST_CASE("pour ends: the same at 60x: its tail, under a frame long, changes nothing at once (Stage 1572)") {
	double got = 0.0;
	const lab::SmoothReport r = poured("speed:60", false, got);
	CHECK(r.found.empty());
	CHECK(got == doctest::Approx(10.0).epsilon(0.02));
}

TEST_CASE("pour ends: the same with the clock stood as it ends: nothing falls while it stands, and nothing changes at once as it goes on (Stage 1572)") {
	double got = 0.0;
	const lab::SmoothReport r = poured("speed:1", true, got);
	CHECK(r.found.empty());
	CHECK(got == doctest::Approx(10.0).epsilon(0.02));
}
