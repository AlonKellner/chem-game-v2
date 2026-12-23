// The user's play (2026-12-23 19:55, Stage 1051): "Two layers" (data/benches/layers.json), a burner put under the
// two-layer beaker and turned on: "The beaker did not animate the bubbles, the rendering went crazy around the surface."
// Played at a person's pace (frames of 1/60 s, the bench's clock), each frame read: the lab's layers (GAME_SPEC §6), its
// boiling (§11), and the picture about the surface (§12.3), held to SM1 (§18: a pixel's reach, 4 on the eye metric).
#include "chem/optics.hpp"
#include "lab/colour.hpp"
#include "lab/lab.hpp"
#include "lab/optics_scene.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

namespace {

std::string read_bench(const std::string &relative) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/" + relative);
	REQUIRE_MESSAGE(static_cast<bool>(in), relative);
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
}

lab::ItemView item_of(const lab::LabView &v, const std::string &id) {
	for (const lab::ItemView &i : v.items) {
		if (i.id == id) {
			return i;
		}
	}
	FAIL("no " << id);
	return lab::ItemView{};
}

lab::CieLab lab_at(const lab::OpticsScene &scene, int x, int y) {
	double rgb[3];
	lab::optics_truth(scene, x, y, rgb);
	return lab::to_lab(chem::optics::Xyz{ 0.4124564 * rgb[0] + 0.3575761 * rgb[1] + 0.1804375 * rgb[2], 0.2126729 * rgb[0] + 0.7151522 * rgb[1] + 0.0721750 * rgb[2],
		0.0193339 * rgb[0] + 0.1191920 * rgb[1] + 0.9503041 * rgb[2] });
}

} // namespace

TEST_CASE("layers boil: the two-layer beaker on a lit burner at a person's pace boils with its bubbles drawn, its surface moving by no more than SM1's pixel a frame, its layers not merging and parting frame to frame (Stage 1051)") {
	// the limits, set before the play was read: SM1's (GAME_SPEC §18, lab/smooth.hpp SmoothMeasure: reach_px 1, moved 4)
	const double SURFACE_PX = 1.0; // the drawn surface moves by a pixel a frame at most
	const double MOVED = 4.0; // a pixel about the surface, the mean scene, changes by this on the eye metric a frame at most
	const int SETTLE = 60; // a layer count that comes back to what it was within a second of the clock's frames oscillates
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read_bench("data/benches/layers.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->frame(1.0 / 60.0);
	// a person's: the burner from the cabinet put under the beaker, and opened full
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "heat", "burner": "burner", "vessel": "beaker"})", why), why);
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "valve", "burner": "burner", "to": 1.0})", why), why);

	namespace L = lab::optics_layout;
	struct Frame {
		int layers = 0, bands = 0;
		double surface_px = 0.0, depth_cm = 0.0, low_c = 0.0, top_c = 0.0, liquid_ml = 0.0;
		bool boiling = false;
		double bubble_number = 0.0, drawn_bubbles = 0.0, drawn_extinction = 0.0;
		std::vector<lab::CieLab> column; // the pixels about the surface, from over it down
		double steepest = 0.0; // the steepest row-to-row change there
	};
	std::vector<Frame> frames;
	const int ABOUT = 12; // rows over and under the surface read
	int fixed_x = -1, fixed_y = -1;
	int boiled_frames = 0, nan_frames = 0, bubbles_missing = 0, boils_unseen = 0;
	int surface_jumps = 0, colour_jumps = 0, flips = 0;
	double most_surface = 0.0, most_colour = 0.0;
	int first_boil = -1, first_jump = -1, first_colour = -1, first_flip = -1;
	const int MOST_FRAMES = 60 * 60 * 6; // six minutes of the clock's frames at most
	for (int f = 0; f < MOST_FRAMES; ++f) {
		ui->frame(1.0 / 60.0);
		const lab::LabView view = ui->lab().view();
		const lab::ItemView b = item_of(view, "beaker");
		Frame now;
		now.layers = static_cast<int>(b.layers.size());
		now.depth_cm = b.depth_cm;
		now.liquid_ml = b.liquid_ml;
		now.boiling = b.boiling;
		now.bubble_number = b.bubble_number;
		now.low_c = b.layers.empty() ? b.celsius : b.layers.back().celsius;
		now.top_c = b.layers.empty() ? b.celsius : b.layers.front().celsius;
		bool nan = !std::isfinite(b.liquid_ml) || !std::isfinite(b.celsius) || !std::isfinite(b.depth_cm);
		for (const lab::LayerView &layer : b.layers) {
			nan = nan || !std::isfinite(layer.celsius) || !std::isfinite(layer.liquid_ml);
		}
		const lab::OpticsScene &scene = ui->optics();
		const int body = lab::optics_body(scene, "beaker");
		REQUIRE(body >= 0);
		const float *rect = &scene.table[static_cast<size_t>(L::HEADER_VECS + body * L::BODY_VECS) * 4];
		const float *form = &scene.table[static_cast<size_t>(L::HEADER_VECS + body * L::BODY_VECS + L::FORM) * 4];
		const float *steam = &scene.table[static_cast<size_t>(L::HEADER_VECS + body * L::BODY_VECS + L::STEAM_VEC) * 4];
		const float *drawn = &scene.table[static_cast<size_t>(L::HEADER_VECS + body * L::BODY_VECS + L::BUBBLES_DRAWN) * 4];
		const int set = static_cast<int>(scene.table[static_cast<size_t>(L::HEADER_VECS + body * L::BODY_VECS + L::SET) * 4]);
		now.bands = static_cast<int>(scene.rows[static_cast<size_t>((set * L::ROWS_PER_SET + L::BANDS_ROW) * L::ROW)]);
		now.surface_px = form[2];
		now.drawn_bubbles = drawn[0];
		now.drawn_extinction = steam[0];
		nan = nan || !std::isfinite(now.surface_px);
		nan_frames += nan ? 1 : 0;
		if (fixed_x < 0) {
			fixed_x = static_cast<int>(rect[0] + rect[2] / 2.0f + rect[2] * 0.15f);
			fixed_y = static_cast<int>(std::lround(now.surface_px));
		}
		// the mean scene (as SM1 reads it: what the frame's phase draws, its mean)
		lab::OpticsScene mean = scene;
		mean.phase = -1.0f;
		mean.phase_span = 0.0f;
		mean.phase_moved = false;
		for (int y = fixed_y - ABOUT; y <= fixed_y + ABOUT; ++y) {
			now.column.push_back(lab_at(mean, fixed_x, y));
			if (now.column.size() > 1) {
				now.steepest = std::max(now.steepest, lab::eye_difference(now.column[now.column.size() - 2], now.column.back()));
			}
		}
		if (!frames.empty()) {
			const Frame &was = frames.back();
			const double moved = std::abs(now.surface_px - was.surface_px);
			most_surface = std::max(most_surface, moved);
			if (moved > SURFACE_PX) {
				++surface_jumps;
				first_jump = first_jump < 0 ? f : first_jump;
			}
			// the pixels a pixel or more from either surface, which no surface's move of a pixel passes
			for (size_t k = 0; k < now.column.size(); ++k) {
				const int y = fixed_y - ABOUT + static_cast<int>(k);
				const double lo = std::min(now.surface_px, was.surface_px) - 1.5, hi = std::max(now.surface_px, was.surface_px) + 1.5;
				if (y >= lo && y <= hi) {
					continue;
				}
				const double d = lab::eye_difference(now.column[k], was.column[k]);
				most_colour = std::max(most_colour, d);
				if (d > MOVED) {
					++colour_jumps;
					first_colour = first_colour < 0 ? f : first_colour;
				}
			}
		}
		// a layer count back to what it was within SETTLE frames, having changed: merged and parted (or parted and merged)
		if (frames.size() >= 2 && now.layers != frames.back().layers) {
			for (int k = static_cast<int>(frames.size()) - 1; k >= 0 && k >= static_cast<int>(frames.size()) - SETTLE; --k) {
				if (frames[static_cast<size_t>(k)].layers == now.layers && k < static_cast<int>(frames.size()) - 1) {
					++flips;
					first_flip = first_flip < 0 ? f : first_flip;
					break;
				}
			}
		}
		if (now.boiling) {
			++boiled_frames;
			first_boil = first_boil < 0 ? f : first_boil;
			if (now.drawn_bubbles <= 0.0 && now.drawn_extinction <= 0.0) {
				++bubbles_missing;
			}
		}
		if (now.low_c >= b.floor_boils_c + 2.0 && !now.boiling) {
			++boils_unseen; // its lowest layer well past the boiling point at the floor, and no boiling said
		}
		if (f % 300 == 0 || (first_boil >= 0 && f - first_boil < 3)) {
			MESSAGE("frame " << f << ": layers " << now.layers << " bands " << now.bands << " liquid " << now.liquid_ml << " mL depth " << now.depth_cm << " cm surface "
							 << now.surface_px << " px; bottom " << now.low_c << " C top " << now.top_c << " C floor " << b.floor_c << " boils at " << b.floor_boils_c
							 << " boiling " << now.boiling << " bubbles " << now.bubble_number << " drawn " << now.drawn_bubbles << "/" << now.drawn_extinction
							 << " steepest " << now.steepest);
		}
		frames.push_back(std::move(now));
		if (first_boil >= 0 && f - first_boil >= 60 * 20) {
			break; // twenty seconds' frames of boiling
		}
	}
	MESSAGE(frames.size() << " frames; boiled from " << first_boil << " for " << boiled_frames << "; bubbles not drawn in " << bubbles_missing << ", boiling not said in "
						 << boils_unseen << "; surface jumps " << surface_jumps << " (most " << most_surface << " px, first " << first_jump << "); colour jumps " << colour_jumps
						 << " (most " << most_colour << ", first " << first_colour << "); layer flips " << flips << " (first " << first_flip << "); NaN in " << nan_frames);
	CHECK(nan_frames == 0);
	CHECK(first_boil >= 0); // it boils
	CHECK(boils_unseen == 0);
	CHECK(bubbles_missing == 0);
	CHECK(surface_jumps == 0);
	CHECK(colour_jumps == 0);
	CHECK(flips == 0);
}
