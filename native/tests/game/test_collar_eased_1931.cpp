// (Stage 1931, GAME_SPEC §12.5 "A flame comes and goes", §18 SM1) a flame's air comes to what its collar sets as its gas does: a
// collar opened by a click took the flame from a sooty yellow to blue in one frame.
#include "pupil.hpp"

#include "lab/lab.hpp"
#include "lab/play.hpp"
#include "lab/smooth_screen.hpp"
#include "lab/verify.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <memory>
#include <string>

TEST_CASE("collar: clicked open at a person's pace, a sooty flame goes blue over some frames and not at once (Stage 1931)") {
	const std::string bench = R"({"format": "chem-bench/2", "grid": [56, 30], "seed": 1, "room": {"celsius": 20, "air_mol": 1000}, "items": [{"id": "burner", "kind": "burner", "celsius": 1927, "conductance": 0.25, "at": [27, 22]}]})";
	const std::string tutorial = R"({"format": "chem-tutorial/1", "title": "The collar", "bench": "../benches/demo.json", "steps": [
		{"title": "Open", "text": "Open its collar.", "checks": [{"text": "open", "when": {"item": "burner", "collar_at_least": 0.9}}], "play": [{"click": "item:burner"}, {"click": "collar:burner@1"}]}]})";
	std::string why;
	auto p = lab::Pupil::open(bench, tutorial, true, why);
	REQUIRE_MESSAGE(p != nullptr, why);
	// (lit by its valve a fifth open, its air its gas's: sooty; two seconds of it)
	REQUIRE_MESSAGE(p->ui->lab().command(R"({"do": "valve", "burner": "burner", "to": 0.2})", why), why);
	p->ui->frame(1.0 / 60.0);
	(void)p->ui->optics();
	REQUIRE_MESSAGE(p->ui->lab().command(R"({"do": "wait", "seconds": 2})", why), why);
	for (int k = 0; k < 10; ++k) {
		p->ui->frame(1.0 / 60.0);
		(void)p->ui->optics();
	}
	REQUIRE(p->ui->lab().ticks() > lab::TICKS_PER_SECOND);
	double air = -1.0, last_air = -1.0;
	int at_once = 0, in_all = 0, turns = 0;
	std::unique_ptr<lab::SmoothPicture> before, last; // (the scene is made as it is read: read in every frame, as a screen does)
	int since = 0;
	const auto moved = [&](lab::SmoothPicture &a, lab::SmoothPicture b) {
		int most = 0;
		for (const lab::SmoothMove::Tile &t : lab::smooth_move(a, b, lab::SmoothMeasure{}, nullptr, lab::SmoothAbout::All).moved_tiles) {
			most = std::max(most, t.samples);
		}
		return most;
	};
	p->on_frame = [&](double seconds) {
		for (const lab::ItemView &v : p->ui->lab().view().items) {
			air = v.id == "burner" ? v.air : air;
		}
		if (last_air >= 0.0 && air > last_air + 0.5) { // (the collar opened by this frame's press: the last frame's picture, and a hair later)
			before = std::move(last);
			p->ui->frame(1e-8);
			at_once = moved(*before, lab::SmoothPicture(p->ui->optics()));
			++turns;
			since = 0;
		}
		last_air = air;
		p->ui->frame(seconds);
		last = std::make_unique<lab::SmoothPicture>(p->ui->optics());
		if (before && ++since == 40) {
			in_all = moved(*before, lab::SmoothPicture(p->ui->optics()));
		}
	};
	CHECK_MESSAGE(lab::play_as_person(*p, 120.0, why), why);
	for (int k = 0; k < 41; ++k) { // (the play ends as it is open)
		p->on_frame(1.0 / 60.0);
	}
	MESSAGE(turns << " turns; " << at_once << " samples of a tile moved at once, " << in_all << " after 40 frames");
	CHECK(turns == 1);
	CHECK(at_once <= lab::SmoothMeasure{}.most);
	CHECK(in_all > lab::SmoothMeasure{}.most);
}
