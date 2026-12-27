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

#include "lab/optics_scene.hpp"
#include "lab/verify.hpp"
#include "pupil.hpp"

namespace {

// (Stage 1616) an experiment played as a person to its step `last`: on each frame where the last body on the hand's layer
// leaves it (the scene's nearest layer goes down: a landing's end, nothing moving on it), the most samples of a tile
// changed at once (the walk's measure); and how many such frames there were
std::pair<int, int> landing_ends(const char *bench, const char *tutorial, int last) {
	pupil::Pupil p(bench, tutorial);
	std::unique_ptr<lab::SmoothPicture> was;
	float nearest = 0.0f;
	int most = 0, ends = 0;
	p.on_frame = [&](double s) {
		p.ui->frame(s);
		auto now = std::make_unique<lab::SmoothPicture>(p.ui->optics());
		const float is = now->scene().table[3 * 4 + 1];
		if (was != nullptr && is < nearest) {
			++ends;
			const lab::SmoothMove m = lab::smooth_move(*was, *now, lab::SmoothMeasure{}, nullptr, lab::SmoothAbout::All);
			for (const lab::SmoothMove::Tile &t : m.moved_tiles) {
				if (t.samples > lab::SmoothMeasure{}.most) {
					MESSAGE(std::string(bench) << ": a landing's end at " << p.screen_s << " s: " << t.samples << " samples of the tile at (" << t.x << ", " << t.y << ")");
				}
				most = std::max(most, t.samples);
			}
		}
		nearest = is;
		was = std::move(now);
	};
	std::string why;
	p.last_step = last;
	CHECK_MESSAGE(lab::play_as_person(p, 3600, why), why);
	return { most, ends };
}

} // namespace

// (Stage 1616) where the walk found it: peroxide's syringes put on their flasks and its tubes set down (steps 1 to 4; the
// walk's rows at 21.27, 32.51 and 43.74 s, 73.5 to 75 in one tile by a clamp's bar, and t3's at 38.97 s, each a frame
// where a landing ends). On main every landing's end there changes a tile at once (5 to 8 samples).
TEST_CASE("smooth: as a person plays peroxide, a landing's end (the last body leaving the hand's layer) changes no tile at once (Stage 1616)") {
	const auto [most, ends] = landing_ends("data/benches/peroxide.json", "data/tutorials/peroxide.json", 5);
	CHECK(ends > 0);
	CHECK(most <= lab::SmoothMeasure{}.most);
}

// (Stage 1616) a tube let go stands as far back as the bench to its landing's last frame on the hand's layer (its ease
// toward the bench kept while it lands): crystal_violet's t2 (the walk's row at its step 6) and seed's tubes
TEST_CASE("smooth: as a person plays crystal_violet and seed, a tube's landing's end changes no tile at once (Stage 1616)") {
	for (const auto &[bench, tutorial, last] : { std::tuple{ "data/benches/crystal_violet.json", "data/tutorials/crystal_violet.json", 7 }, std::tuple{ "data/benches/seed.json", "data/tutorials/seed.json", 99 } }) {
		CAPTURE(bench);
		const auto [most, ends] = landing_ends(bench, tutorial, last);
		CHECK(ends > 0);
		CHECK(most <= lab::SmoothMeasure{}.most);
	}
}
