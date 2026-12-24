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

TEST_CASE("layers boil: the two-layer beaker on a lit burner at a person's pace boils with its bubbles drawn and moving, its surface moving by no more than SM1's pixel a frame, its layers not merging and parting frame to frame (Stage 1051)") {
	// the limits, set before the play was read: SM1's (GAME_SPEC §18, lab/smooth.hpp SmoothMeasure: reach_px 1, moved 4)
	const double SURFACE_PX = 1.0; // the drawn surface moves by a pixel a frame at most
	const double MOVED = 4.0; // a pixel about the surface, the mean scene, changes by this on the eye metric a frame at most
	const int SETTLE = 60; // a layer count that comes back to what it was within a second of frames oscillates
	const double REACH_CM = 1.0; // its lowest layer (some 2.4 cm of it) at its boiling point: its bubbles rise a centimetre at least
	const double DEPTH_CM = 0.1; // the depth its bubbles are reckoned in is the liquid's drawn to two pixels (0.046 cm each)
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read_bench("data/benches/layers.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->frame(1.0 / 60.0);
	// a person's: the burner from the cabinet put under the beaker, and opened full
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "heat", "burner": "burner", "vessel": "beaker"})", why), why);
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "valve", "burner": "burner", "to": 1.0})", why), why);
	// (Stage 1156) a person's clock: 60x while the lower layer warms, 1x from 90 C on, for its boiling at a person's pace
	// (6,000 frames of warming at 1x took main's ASan run past its time; its frames are held all the same)
	const auto press = [&](const char *control) {
		float x = 0.0f, y = 0.0f;
		REQUIRE_MESSAGE(ui->locate(control, x, y), control);
		ui->pointer(x, y, true);
		ui->pointer(x, y, false);
	};
	press("speed:60");
	bool slowed = false;

	namespace L = lab::optics_layout;
	struct Frame {
		int layers = 0, bands = 0;
		double drawn_cm = 0.0, px_cm = 0.0, low_c = 0.0, top_c = 0.0, liquid_ml = 0.0, band_top_cm = 0.0;
		bool boiling = false, still = false;
		float rect[4] = { 0.0f, 0.0f, 0.0f, 0.0f }; // where the beaker is drawn
		int changed = 0; // whether its layer count or its bands' changed this frame
		float phase = -1.0f;
		std::vector<lab::CieLab> column; // the pixels about the surface, from over it down, at rows relative to it
		double steepest = 0.0; // the steepest row-to-row change there
	};
	std::vector<Frame> frames;
	const int ABOUT = 12; // rows over and under the surface read
	const int PAIRS = 20; // the picture read in one pair of frames in this many, outside the moments that matter
	int shallow = 0, depth_wrong = 0;
	double most_depth = 0.0;
	std::ostringstream jumps; // the first colour jumps, where and when
	int nan_frames = 0, bubbles_missing = 0, bubbles_still = 0, boils_unseen = 0, bands_disordered = 0;
	int surface_jumps = 0, colour_jumps = 0, flips = 0, judged = 0;
	double most_surface = 0.0, most_colour = 0.0, most_steepest = 0.0;
	int first_boil = -1, first_jump = -1, first_colour = -1, first_flip = -1, low_boils = -1;
	std::ostringstream counts; // each change of the layer count
	int changes = 0;
	const int MOST_FRAMES = 60 * 60 * 6; // six minutes of frames at most
	for (int f = 0; f < MOST_FRAMES; ++f) {
		ui->frame(1.0 / 60.0);
		const lab::LabView view = ui->lab().view();
		if (!slowed && item_of(view, "beaker").layers.size() > 0 && item_of(view, "beaker").layers.back().celsius >= 90.0) {
			press("speed:1"); // (the next frame at 1x)
			slowed = true;
		}
		const lab::ItemView b = item_of(view, "beaker");
		Frame now;
		now.layers = static_cast<int>(b.layers.size());
		now.liquid_ml = b.liquid_ml;
		now.boiling = b.boiling;
		now.low_c = b.layers.empty() ? b.celsius : b.layers.back().celsius;
		now.top_c = b.layers.empty() ? b.celsius : b.layers.front().celsius;
		bool nan = !std::isfinite(b.liquid_ml) || !std::isfinite(b.celsius);
		for (const lab::LayerView &layer : b.layers) {
			nan = nan || !std::isfinite(layer.celsius) || !std::isfinite(layer.liquid_ml);
		}
		now.still = !ui->view_moving();
		const lab::OpticsScene &scene = ui->optics();
		now.phase = scene.phase;
		const int body = lab::optics_body(scene, "beaker");
		REQUIRE(body >= 0);
		const float *rect = &scene.table[static_cast<size_t>(L::HEADER_VECS + body * L::BODY_VECS) * 4];
		const float *form = &scene.table[static_cast<size_t>(L::HEADER_VECS + body * L::BODY_VECS + L::FORM) * 4];
		const float *steam = &scene.table[static_cast<size_t>(L::HEADER_VECS + body * L::BODY_VECS + L::STEAM_VEC) * 4];
		const float *drawn = &scene.table[static_cast<size_t>(L::HEADER_VECS + body * L::BODY_VECS + L::BUBBLES_DRAWN) * 4];
		const int set = static_cast<int>(scene.table[static_cast<size_t>(L::HEADER_VECS + body * L::BODY_VECS + L::SET) * 4]);
		const float *bands = &scene.rows[static_cast<size_t>((set * L::ROWS_PER_SET + L::BANDS_ROW) * L::ROW)];
		now.bands = static_cast<int>(bands[0]);
		std::copy(rect, rect + 4, now.rect);
		if (!frames.empty()) {
			now.changed = now.layers != frames.back().layers || now.bands != frames.back().bands ? 1 : 0;
		}
		double below = -1e9;
		for (int k = 0; k < now.bands; ++k) {
			const float *band = bands + 1 + L::BAND_STRIDE * k;
			if (!(band[1] <= band[2]) || band[1] < below - 1e-4) {
				++bands_disordered;
			}
			below = band[2];
			now.band_top_cm = band[2];
		}
		// the surface drawn, cm over the rectangle's foot (form y: cm a pixel), and a pixel in cm at the view now
		const double surface_px = form[2];
		const double floor_cm = scene.table[static_cast<size_t>(L::HEADER_VECS + body * L::BODY_VECS + L::REFRACT) * 4 + 2];
		now.px_cm = form[1];
		now.drawn_cm = (rect[1] + rect[3] - surface_px) * form[1];
		nan = nan || !std::isfinite(surface_px) || !std::isfinite(now.drawn_cm);
		nan_frames += nan ? 1 : 0;
		// the mean scene (as SM1 reads it: what the frame's phase draws, its mean), at rows relative to the surface
		const int x = static_cast<int>(rect[0] + rect[2] / 2.0f + rect[2] * 0.15f);
		const int at = static_cast<int>(std::lround(surface_px));
		// (the picture read in pairs of frames, one pair in PAIRS, and every frame of the first seconds, of boiling's first
		// seconds and of the lowest layer within a kelvin of its boiling point: a CI gate's 15 minutes; the kernel's every frame)
		const bool picture = f % PAIRS < 2 || f < 120 || (first_boil >= 0 && f < first_boil + 120) || now.low_c >= 99.0;
		lab::OpticsScene mean = picture ? scene : lab::OpticsScene{};
		mean.phase = -1.0f;
		mean.phase_span = 0.0f;
		mean.phase_moved = false;
		for (int y = at - ABOUT; picture && y <= at + ABOUT; ++y) {
			now.column.push_back(lab_at(mean, x, y));
			if (now.column.size() > 1) {
				now.steepest = std::max(now.steepest, lab::eye_difference(now.column[now.column.size() - 2], now.column.back()));
			}
		}
		most_steepest = std::max(most_steepest, now.steepest);
		if (!frames.empty() && now.still && frames.back().still) { // (its colours judged where both frames read them)
			++judged;
			const Frame &was = frames.back();
			const double moved = std::abs(now.drawn_cm - was.drawn_cm) / now.px_cm;
			most_surface = std::max(most_surface, moved);
			if (moved > SURFACE_PX) {
				++surface_jumps;
				first_jump = first_jump < 0 ? f : first_jump;
			}
			// (the beaker itself moving, set up on the burner's stand: what is behind it is another place, SM1's motion)
			const bool placed = std::equal(now.rect, now.rect + 4, was.rect) && now.column.size() == was.column.size();
			for (size_t k = 0; k < now.column.size(); ++k) {
				if (!placed || std::abs(static_cast<int>(k) - ABOUT) <= 1 || k == 0 || k + 1 == now.column.size()) {
					// (and the window's ends, which have no row past them to reach to)
					continue; // (the surface's own row, and those a pixel from it)
				}
				// (SM1's reach: what it shows lies within what the frame before showed a pixel from it or nearer: the rows are
				// read from the surface's pixel, which moves by a pixel now and then)
				double d = lab::eye_difference(now.column[k], was.column[k]);
				for (const size_t j : { k - 1, k + 1 }) {
					if (j < was.column.size()) {
						d = std::min(d, lab::eye_difference(now.column[k], was.column[j]));
					}
				}
				most_colour = std::max(most_colour, d);
				if (d > MOVED) {
					if (++colour_jumps <= 16) {
						jumps << " " << f << (now.changed ? "(layers " + std::to_string(was.layers) + "->" + std::to_string(now.layers) + ", bands " + std::to_string(was.bands) + "->" + std::to_string(now.bands) + ")" : std::string()) << "@" << static_cast<int>(k) - ABOUT << ":" << d << "(L* " << was.column[k].l << "->" << now.column[k].l << ")";
					}
					first_colour = first_colour < 0 ? f : first_colour;
				}
			}
		}
		if (!frames.empty() && now.layers != frames.back().layers) {
			if (++changes <= 24) {
				counts << " " << f << ":" << frames.back().layers << "->" << now.layers;
			}
			for (int k = static_cast<int>(frames.size()) - 2; k >= 0 && k >= static_cast<int>(frames.size()) - SETTLE; --k) {
				if (frames[static_cast<size_t>(k)].layers == now.layers) {
					++flips; // a layer count back to what it was within SETTLE frames: merged and parted
					first_flip = first_flip < 0 ? f : first_flip;
					break;
				}
			}
		}
		if (now.boiling) {
			first_boil = first_boil < 0 ? f : first_boil;
			if (drawn[0] <= 0.0f && steam[0] <= 0.0f) {
				++bubbles_missing;
			}
			if (!frames.empty() && frames.back().boiling && !(now.phase >= 0.0f && now.phase != frames.back().phase)) {
				++bubbles_still; // drawn, but not moving: the frame's phase stands
			}
		}
		// the liquid's depth its bubbles are reckoned in, against the column drawn (its floor's glass under it)
		const double column_cm = now.drawn_cm - floor_cm;
		if (b.boiling) {
			most_depth = std::max(most_depth, std::abs(b.depth_cm - column_cm));
			depth_wrong += std::abs(b.depth_cm - column_cm) > DEPTH_CM ? 1 : 0;
		}
		if (now.low_c >= b.floor_boils_c - 0.5) {
			shallow += b.bubbles_end_cm < REACH_CM ? 1 : 0;
			low_boils = low_boils < 0 ? f : low_boils;
			if (!now.boiling) {
				++boils_unseen; // its lowest layer at the boiling point, and no boiling said
			}
		}
		if (f % 600 == 0 || (low_boils >= 0 && f - low_boils < 3) || (f >= first_jump && first_jump >= 0 && f - first_jump < 3) ||
				(first_colour >= 0 && f - first_colour < 2)) {
			MESSAGE("frame " << f << std::string(now.still ? "" : " (view moving)") << ": layers " << now.layers << " bands " << now.bands << " top band " << now.band_top_cm << " cm; liquid "
							 << now.liquid_ml << " mL; drawn surface " << now.drawn_cm << " cm (" << surface_px << " px, a px " << now.px_cm << " cm); bottom " << now.low_c
							 << " C top " << now.top_c << " C floor " << b.floor_c << " boils at " << b.floor_boils_c << " boiling " << now.boiling << " bubbles "
							 << b.bubble_number << " drawn " << drawn[0] << "/" << steam[0] << " phase " << now.phase << " steepest " << now.steepest << "; bubbles to " << b.bubbles_end_cm
							 << " cm (surface " << b.bubbles_surface << "), depth " << b.depth_cm << " cm against the column's " << column_cm << " cm, the whole at "
							 << b.celsius << " C, subcooled " << b.subcooled_k << " K");
		}
		frames.push_back(std::move(now));
		if (low_boils >= 0 && f - low_boils >= 60 * 5) {
			break; // five seconds' frames past its lowest layer's boiling point
		}
	}
	MESSAGE(frames.size() << " frames (" << judged << " judged, the view still); boiling said from " << first_boil << ", its lowest layer at its boiling point from " << low_boils
						 << "; bubbles not drawn in " << bubbles_missing << ", not moving in " << bubbles_still << ", boiling not said in " << boils_unseen << "; surface jumps "
						 << surface_jumps << " (most " << most_surface << " px, first " << first_jump << "); colour jumps " << colour_jumps << " (most " << most_colour
						 << ", first " << first_colour << "; steepest row to row " << most_steepest << "); layer flips " << flips << " (first " << first_flip
						 << "); bands out of order " << bands_disordered << "; NaN in " << nan_frames << "; the layer count's changes:" << counts.str() << "; bubbles short of "
						 << REACH_CM << " cm in " << shallow << " frames of its lowest layer boiling; the depth off the column's by over " << DEPTH_CM << " cm in " << depth_wrong
						 << " (most " << most_depth << " cm); the first colour jumps (frame@row from the surface):" << jumps.str());
	CHECK(nan_frames == 0);
	CHECK(low_boils >= 0); // its lowest layer comes to its boiling point
	CHECK(boils_unseen == 0);
	CHECK(bubbles_missing == 0);
	CHECK(bubbles_still == 0);
	CHECK(shallow == 0);
	CHECK(depth_wrong == 0);
	CHECK(bands_disordered == 0);
	CHECK(surface_jumps == 0);
	CHECK(colour_jumps == 0);
	CHECK(flips == 0);
}
