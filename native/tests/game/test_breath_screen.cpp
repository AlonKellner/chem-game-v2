// The person's two bars on the screen (GAME_SPEC §13.24, Stage 1220): seen as a person sees them, frame by frame,
// while ammonia boils in the open beside them.
#include "lab/breath.hpp"
#include "lab/hand.hpp"
#include "chem/world.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <memory>
#include <string>

namespace {

const char *BENCH = R"({"format": "chem-bench/2", "room": {"celsius": 20, "air_mol": 1000}, "items": [
	{"id": "pot", "at": [8, 7], "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80,
		"contents": {"water": {"g": 100}, "ammonia_aq": {"mol": 1.0}}},
	{"id": "burner", "kind": "burner", "celsius": 1927, "conductance": 0.25}]})";

// the same bench with nothing in the beaker but water: its air stays the room's own (an open ammonia solution scents
// a room as soon as it stands in it, so a bench holding one is no test of a full bar)
const char *CLEAN = R"({"format": "chem-bench/2", "room": {"celsius": 20, "air_mol": 1000}, "items": [
	{"id": "pot", "at": [8, 7], "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80,
		"contents": {"water": {"g": 100}}},
	{"id": "burner", "kind": "burner", "celsius": 1927, "conductance": 0.25}]})";

// the bar painted for the person now, found where the screen says it is (Ui::locate): the track it is drawn in (the
// widest rectangle the bar's middle stands in) and, in that track, the filled part painted over it
struct Bar {
	float wide = -1.0f, track = -1.0f;
	uint32_t colour = 0;
};

Bar painted(lab::Ui &ui, const std::string &name) {
	float x = 0.0f, y = 0.0f;
	REQUIRE_MESSAGE(ui.locate(name, x, y), name);
	// the bar's own track: the first rectangle of a bar's height the middle stands in, which is painted before its fill
	// (a whole screen's background stands there too, and is no bar)
	const lab::DrawCommand *track = nullptr;
	for (const lab::DrawCommand &c : ui.draw().commands) {
		if (c.type == lab::DrawCommand::Rect && c.h <= 32.0f && y > c.y && y < c.y + c.h && x > c.x && x < c.x + c.w) {
			track = &c;
			break;
		}
	}
	if (track == nullptr) {
		return {};
	}
	Bar out{ 0.0f, track->w, 0 };
	for (const lab::DrawCommand &c : ui.draw().commands) { // the filled part: the same corner and height, painted over it
		if (c.type == lab::DrawCommand::Rect && c.x == doctest::Approx(track->x) && c.y == doctest::Approx(track->y) && c.h == doctest::Approx(track->h) &&
				c.w <= track->w + 0.5f && &c != track) {
			out.wide = c.w;
			out.colour = c.color;
		}
	}
	return out;
}

} // namespace

TEST_CASE("breath: at a person's pace, both bars full, and the room's own emptying as ammonia boils in the open beside it (Stage 1220)") {
	std::string why;
	// a person's second at a clean bench, sixty frames of it: both bars whole, and painted as one another
	auto clean = lab::Ui::open(CLEAN, why);
	REQUIRE_MESSAGE(clean != nullptr, why);
	for (int f = 0; f < 60; ++f) {
		clean->frame(lab::hand::FRAME_S);
	}
	const Bar clean_lungs = painted(*clean, "safety:lungs"), clean_room = painted(*clean, "safety:room");
	MESSAGE("at a clean bench: the lungs " << clean_lungs.wide << " px, the room " << clean_room.wide << " px of " << clean_room.track);
	REQUIRE(clean_room.track > 0.0f);
	CHECK(clean_lungs.wide == doctest::Approx(clean_lungs.track));
	CHECK(clean_room.wide == doctest::Approx(clean_room.track));
	CHECK(clean_lungs.colour == clean_room.colour); // both well: one colour
	// and the same second at the bench of ammonia solution: its room is scented by the open beaker alone, all but whole
	auto ui = lab::Ui::open(BENCH, why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	for (int f = 0; f < 60; ++f) {
		ui->frame(lab::hand::FRAME_S);
	}
	const Bar lungs = painted(*ui, "safety:lungs"), room = painted(*ui, "safety:room");
	MESSAGE("beside the open ammonia: the lungs " << lungs.wide << " px, the room " << room.wide << " px of " << room.track);
	REQUIRE(room.track > 0.0f);
	CHECK(lungs.wide == doctest::Approx(lungs.track)); // nothing is breathed in that second worth a pixel
	CHECK(room.wide < room.track);                     // the solution alone is in the air
	CHECK(room.wide > 0.9f * room.track);
	CHECK(room.colour == clean_room.colour); // and no warning of it yet
	// the burner lit under the open beaker, at six hundred times (a person watching the bars, not the clock)
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "heat", "burner": "burner", "vessel": "pot"})", why), why);
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "valve", "burner": "burner", "to": 0.5})", why), why);
	{ // the speed's slider pressed where it stands, as a hand presses it (a key press focuses a stop, it does not take it)
		float sx = 0.0f, sy = 0.0f;
		REQUIRE(ui->locate("booknote:clock", sx, sy)); // (Stage 779) the speed's slider in the clock's menu: the hand by its pill first
		ui->pointer(sx, sy, false);
		for (int k = 0; k < 12; ++k) { // (Stage 1326: rested on, as a hand rests, it opens)
			ui->frame(1.0 / 60.0);
		}
		ui->pointer(sx, sy + 40.0f, false);
		ui->frame(1.0 / 60.0);
		REQUIRE(ui->locate("speed:600", sx, sy));
		ui->pointer(sx, sy, true);
		ui->pointer(sx, sy, false);
	}
	REQUIRE(ui->speed() == doctest::Approx(600.0));
	float narrowest = room.track;
	uint32_t last = 0;
	const int64_t began = ui->lab().ticks();
	for (int second = 0; second < 20 && narrowest > 0.0f; ++second) {
		for (int f = 0; f < 60; ++f) {
			ui->frame(lab::hand::FRAME_S);
		}
		const Bar now = painted(*ui, "safety:room");
		REQUIRE(now.wide >= 0.0f);
		CHECK(now.wide <= narrowest + 0.5f); // it never fills again while the room only gathers more
		narrowest = std::min(narrowest, now.wide);
		last = now.colour;
	}
	MESSAGE("after the person's twenty seconds at the screen (" << chem::ticks_seconds(ui->lab().ticks() - began)
			<< " s of the lab's own, " << ui->achieved() << "x achieved) the room's bar is " << narrowest << " px of " << room.track);
	CHECK(narrowest < room.track);
	CHECK(last != room.colour); // it is not painted as it was while it was whole
}
