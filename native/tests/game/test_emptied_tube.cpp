// (Stage 1616, GAME_SPEC §18 SM1) a tube emptied at once is drawn emptying to nothing: no frame of a person's 60 Hz
// changes a tile about it at once, as the smooth walk asks it (crystal_violet's step 6: t2's last drop at its foot went in
// one frame, 7 samples of a tile, as the 0.3 s ease of what went ended)
#include "lab/smooth.hpp"
#include "lab/ui.hpp"
#include <doctest/doctest.h>
#include <algorithm>
#include <cmath>
#include <memory>
#include <string>

namespace {

// the most samples of one tile about the tube a frame changed at once (the walk's measure), over `frames` after `act`
int most_at_once(lab::Ui &ui, const char *id, const char *act, int frames) {
	std::string why;
	for (int k = 0; k < 30; ++k) {
		ui.frame(1.0 / 60.0);
	}
	float cx = 0.0f, cy = 0.0f;
	REQUIRE(ui.locate(std::string("item:") + id, cx, cy));
	lab::SmoothPicture was(ui.optics());
	REQUIRE_MESSAGE(ui.lab().command(act, why), why);
	int most = 0;
	for (int k = 0; k < frames; ++k) {
		ui.frame(1.0 / 60.0);
		lab::SmoothPicture now(ui.optics());
		const lab::SmoothMove m = lab::smooth_move(was, now, lab::SmoothMeasure{}, nullptr, lab::SmoothAbout::All);
		for (const lab::SmoothMove::Tile &t : m.moved_tiles) {
			if (std::fabs(static_cast<float>(t.x) + 16.0f - cx) < 80.0f && std::fabs(static_cast<float>(t.y) + 16.0f - cy) < 200.0f) {
				if (t.samples > most) {
					MESSAGE("frame " << k << ": " << t.samples << " samples of the tile at (" << t.x << ", " << t.y << ")");
				}
				most = std::max(most, t.samples);
			}
		}
		was = std::move(now);
	}
	return most;
}

} // namespace

TEST_CASE("smooth: a test tube of a millilitre emptied at once is drawn emptying to nothing, its last drop going with no frame's change at once (Stage 1616)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(R"({"format": "chem-bench/2", "grid": [56, 30], "seed": 1, "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "tube", "kind": "vessel", "glassware": "test_tube", "volume_ml": 18, "wall": "glass", "wall_g": 25, "at": [22, 9], "contents": {"water": {"g": 1}}},
		{"id": "cup", "kind": "vessel", "glassware": "test_tube", "volume_ml": 18, "wall": "glass", "wall_g": 25, "at": [30, 9], "contents": {"water": {"g": 1}}}]})", why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	const int most = most_at_once(*ui, "tube", R"({"do": "pour", "from": "tube", "to": "cup", "all": true})", 60);
	CHECK(most <= lab::SmoothMeasure{}.most);
}

#include "lab/verify.hpp"
#include "pupil.hpp"

// (Stage 1616) where the walk found it: crystal_violet played as a person, its step 6 ("The hydroxide in, stirred"):
// t2 poured into c2 from the hand and set down; no frame of the second after it changes a tile about t2 at once
TEST_CASE("smooth: crystal_violet's t2, poured from the hand and set down, is drawn emptying to nothing, no frame changing a tile about it at once (Stage 1616)") {
	pupil::Pupil p("data/benches/crystal_violet.json", "data/tutorials/crystal_violet.json");
	std::unique_ptr<lab::SmoothPicture> was;
	double emptied = -1.0;
	int most = 0;
	p.on_frame = [&](double s) {
		p.ui->frame(s);
		const lab::LabView v = p.ui->lab().view();
		const auto t2 = std::find_if(v.items.begin(), v.items.end(), [](const lab::ItemView &x) { return x.id == "t2"; });
		REQUIRE(t2 != v.items.end());
		if (emptied < 0.0 && !(t2->liquid_ml > 0.0)) {
			emptied = p.screen_s;
		}
		if (emptied < 0.0 || p.screen_s > emptied + 1.0) {
			was.reset();
			return;
		}
		auto now = std::make_unique<lab::SmoothPicture>(p.ui->optics());
		float cx = 0.0f, cy = 0.0f;
		if (was != nullptr && p.ui->locate("item:t2", cx, cy)) {
			const lab::SmoothMove m = lab::smooth_move(*was, *now, lab::SmoothMeasure{}, nullptr, lab::SmoothAbout::All);
			for (const lab::SmoothMove::Tile &t : m.moved_tiles) {
				if (t.samples > lab::SmoothMeasure{}.most && t.y >= 928) {
					MESSAGE("t2 at (" << cx << ", " << cy << ") at " << p.screen_s - emptied << " s after t2 emptied: " << t.samples << " samples of the tile at (" << t.x << ", " << t.y << ")");
					most = std::max(most, t.samples);
				}
			}
		}
		was = std::move(now);
	};
	std::string why;
	p.last_step = 6;
	CHECK_MESSAGE(lab::play_as_person(p, 3600, why), why);
	CHECK(emptied > 0.0);
	CHECK(most <= lab::SmoothMeasure{}.most);
}
