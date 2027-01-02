// (Stage 1920, GAME_SPEC §6 Seen, §18 SM1) a layer on top thinner than a pixel is drawn a pixel thick, as much of it in that as
// it is. A dark oil coming onto water was seen at once: what climbs the glass at its first trace, a row of pixels further on.
#include "pupil.hpp"

#include "lab/lab.hpp"
#include "lab/smooth_screen.hpp"

#include "sm1_walk.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <memory>
#include <string>

TEST_CASE("layers: a dark oil poured onto water, its first trace is not drawn as the whole ring of water that climbs the glass (Stage 1920)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/benches/triiodide.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "pour", "from": "water", "to": "funnel_1", "ml": 50})", why), why);
	for (int k = 0; k < 60; ++k) {
		ui->frame(1.0 / 60.0);
	}
	float cx = 0.0f, cy = 0.0f;
	REQUIRE(ui->locate("item:funnel_1", cx, cy));
	const auto about = [&](lab::SmoothPicture &a, lab::SmoothPicture b) { // (the most moved samples of a tile about the funnel)
		int most = 0;
		for (const lab::SmoothMove::Tile &t : lab::smooth_move(a, b, lab::SmoothMeasure{}, nullptr, lab::SmoothAbout::All).moved_tiles) {
			if (std::fabs(static_cast<float>(t.x) + 16.0f - cx) < 160.0f && std::fabs(static_cast<float>(t.y) + 16.0f - cy) < 200.0f) {
				most = std::max(most, t.samples);
			}
		}
		return most;
	};
	lab::SmoothPicture before(ui->optics());
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "pour", "from": "iodine", "to": "funnel_1", "ml": 10})", why), why);
	ui->frame(1e-8);
	size_t layers = 0;
	for (const lab::ItemView &v : ui->lab().view().items) {
		layers = v.id == "funnel_1" ? v.layers.size() : layers;
	}
	const int at_once = about(before, lab::SmoothPicture(ui->optics()));
	for (int k = 0; k < 40; ++k) {
		ui->frame(1.0 / 60.0);
	}
	const int in_all = about(before, lab::SmoothPicture(ui->optics()));
	MESSAGE(layers << " layers; " << at_once << " samples of a tile about the funnel moved at once, " << in_all << " by the end");
	CHECK(layers == 3);
	CHECK(at_once <= lab::SmoothMeasure{}.most);
	CHECK(in_all > lab::SmoothMeasure{}.most);
}

TEST_CASE("triiodide: the iodine poured onto the funnel's water at a person's pace changes nothing at once (Stage 1920)") {
	// (main: as step 4 begins, the pour's first oil in the funnel: 10 samples of a tile by 24.4)
	const sm1::Walked w = sm1::walked("data/benches/triiodide.json", "data/tutorials/triiodide.json", 3, 0.0, 4, 4.5); // (from before the pour: step 4 begins with its first oil in)
	CHECK(w.report.shown > 0);
	CHECK(w.report.unresolved == 0);
	CHECK(w.failure.empty());
	CHECK_MESSAGE(w.verdict.empty(), w.verdict);
}
