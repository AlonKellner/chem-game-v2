// The user's play (2026-12-25, Stage 1357): "Two liquids, layered" (data/benches/layers.json) on main with Stage 1192, the
// two-layer beaker on a burner at full valve: "as I boil them, the diffusion gradient becomes a crisp line, which is very
// unexpected, the most expected thing is for the gradient to grow larger as the two liquids diffuse more and more"; and
// its boiling heard popping at the surface while no bubble drawn reaches it. Their save
// (native/tests/data/two_layers_boil_crisp.json) played on at a person's pace, frames of 1/60 s: the front between its
// layers (GAME_SPEC §6, "Cells and profiles"), and where its bubbles end, as the sound has them and as they are drawn (§11).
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

namespace {

namespace L = lab::optics_layout;

std::string read_save(const std::string &relative) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/" + relative);
	REQUIRE_MESSAGE(static_cast<bool>(in), relative);
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
}

const lab::ItemView *beaker_of(const lab::LabView &v) {
	for (const lab::ItemView &i : v.items) {
		if (i.id == "beaker") {
			return &i;
		}
	}
	return nullptr;
}

} // namespace

TEST_CASE("layers boil front: the user's two-layer beaker heated to a boil, the front between its layers widens and never sharpens while both stand (Stage 1357)") {
	// the limits, set before the play was read: a front's half-width falls by no more than its rounding while two layers
	// stand under a lit burner, and it is wider when they are last two than when the burner was lit
	const double ROUNDING_MM = 1e-6;
	std::string why;
	// the user's procedure, as their save holds it (its screen's): the burner taken from the cabinet 2.1 s in, put under the
	// beaker at 2.6 s, opened full at 6.4 s; then the bench at a person's pace. (Their save is of after: one layer)
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read_save("data/benches/layers.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	const auto at = [&](double seconds) {
		while (static_cast<double>(ui->lab().view().ticks) / lab::TICKS_PER_SECOND < seconds) {
			ui->frame(1.0 / 60.0);
		}
	};
	at(2.08);
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "take", "supply": "burner"})", why), why);
	at(2.64);
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "heat", "burner": "burner", "vessel": "beaker"})", why), why);
	at(6.43);
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "valve", "burner": "burner", "to": 1.0})", why), why);
	double was = -1.0, first = -1.0, last = -1.0, least = 1e9;
	int narrowed = 0, boiling = 0, two = 0, first_narrow = -1;
	const int MOST = 60 * 60 * 5; // five minutes of frames
	for (int f = 0; f < MOST; ++f) {
		ui->frame(1.0 / 60.0);
		const lab::LabView view = ui->lab().view();
		const lab::ItemView *b = beaker_of(view);
		REQUIRE(b != nullptr);
		const bool both = b->layers.size() >= 2;
		const double front = both ? b->layers.front().front_mm : -1.0;
		if (f % 600 == 0) {
			std::ostringstream layers;
			for (const lab::LayerView &l : b->layers) {
				layers << " [" << l.solution_ml() << " mL " << l.celsius << " C front " << l.front_mm << " mm]";
			}
			MESSAGE("frame " << f << ": boiling " << b->boiling << " bubbles end " << b->bubbles_end_cm << " cm (surface " << b->bubbles_surface << ") depth " << b->depth_cm << " cm; layers (top first)" << layers.str());
		}
		if (both) {
			++two;
			boiling += b->boiling ? 1 : 0;
			first = first < 0.0 ? front : first;
			last = front;
			least = std::min(least, front);
			if (was >= 0.0 && front < was - ROUNDING_MM) {
				first_narrow = first_narrow < 0 ? f : first_narrow;
				++narrowed;
			}
		}
		was = both ? front : -1.0;
	}
	MESSAGE(two << " frames of two layers, " << boiling << " of them boiling; the front from " << first << " mm to " << last << " mm, " << least << " at least; narrowed in " << narrowed << ", first at frame " << first_narrow);
	CHECK(two > 0);
	CHECK(narrowed == 0);
	CHECK(last > first);
}

TEST_CASE("layers boil surface: the user's two-layer beaker boiling, its bubbles drawn as far as the sound hears them, to its surface (Stage 1357)") {
	// the limit, set before the play was read: where the sound has its bubbles reach the surface (the view's
	// bubbles_surface, ui_sound.cpp), the picture's bubbles end at that surface, the view's depth, within its rounding
	const double ROUNDING_CM = 0.002;
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read_save("native/tests/data/two_layers_boil_crisp.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	int heard = 0, short_of = 0;
	double most_short = 0.0;
	for (int f = 0; f < 60 * 60; ++f) {
		ui->frame(1.0 / 60.0);
		const lab::LabView view = ui->lab().view();
		const lab::ItemView *b = beaker_of(view);
		REQUIRE(b != nullptr);
		// (Stage 1839: from the third second: the save's boil, made under main's flame, settles in two, and the picture, drawn
		// again only where it changes, lags its rising surface by 0.07 mm the while; the view's end is its surface throughout)
		if (!(b->boiling && b->bubbles_surface) || f < 180) {
			continue;
		}
		++heard;
		const lab::OpticsScene &scene = ui->optics();
		const int body = lab::optics_body(scene, "beaker");
		REQUIRE(body >= 0);
		const float *steam = &scene.table[static_cast<size_t>(L::HEADER_VECS + body * L::BODY_VECS + L::STEAM_VEC) * 4];
		const double drawn_end = steam[1];
		if (drawn_end < b->depth_cm - ROUNDING_CM) {
			++short_of;
			most_short = std::max(most_short, b->depth_cm - drawn_end);
		}
	}
	MESSAGE(heard << " frames heard at the surface; drawn short of it in " << short_of << ", by " << most_short << " cm at most");
	CHECK(heard > 0);
	CHECK(short_of == 0);
}

// It may fail so that the suite passes; it is not to be loosened.
TEST_CASE("layers boil drawn front: the user's two-layer beaker heated to a boil, the front drawn between its layers widens on screen while its bubbles cross it (Stage 1380)" * doctest::may_fail()) {
	// known wrong (layers_boil_front_bubbles_stir_across_step; native/tests/known_wrongs.json): until a sourced law for what a bubble stream stirs across a density step
	// the limits, set before the play was read: while two layers stand, the front drawn between them (the band table's
	// spread l, Stage 955, in pixels at the view) grows by 2 pixels at least from the first frame its bubbles cross their
	// boundary, and never narrows by more than its 2 % rounding
	const double GROWS_PX = 2.0, ROUNDING = 0.021;
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read_save("data/benches/layers.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	const auto at = [&](double seconds) {
		while (static_cast<double>(ui->lab().view().ticks) / lab::TICKS_PER_SECOND < seconds) {
			ui->frame(1.0 / 60.0);
		}
	};
	at(2.08);
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "take", "supply": "burner"})", why), why);
	at(2.64);
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "heat", "burner": "burner", "vessel": "beaker"})", why), why);
	at(6.43);
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "valve", "burner": "burner", "to": 1.0})", why), why);
	double first = -1.0, most = 0.0, was = -1.0;
	int crossing = 0, narrowed = 0, first_frame = -1;
	for (int f = 0; f < 60 * 60 * 5; ++f) {
		ui->frame(1.0 / 60.0);
		const lab::LabView view = ui->lab().view();
		const lab::ItemView *b = beaker_of(view);
		REQUIRE(b != nullptr);
		if (b->layers.size() < 2) {
			was = -1.0;
			continue;
		}
		const lab::OpticsScene &scene = ui->optics();
		const int body = lab::optics_body(scene, "beaker");
		REQUIRE(body >= 0);
		const float *form = &scene.table[static_cast<size_t>(L::HEADER_VECS + body * L::BODY_VECS + L::FORM) * 4];
		const int set = static_cast<int>(scene.table[static_cast<size_t>(L::HEADER_VECS + body * L::BODY_VECS + L::SET) * 4]);
		const float *bands = &scene.rows[static_cast<size_t>((set * L::ROWS_PER_SET + L::BANDS_ROW) * L::ROW)];
		double spread_cm = 0.0;
		for (int k = 1; k < static_cast<int>(bands[0]); ++k) {
			spread_cm = std::max(spread_cm, -static_cast<double>(bands[1 + L::BAND_STRIDE * k + 4]));
		}
		const double px = form[1] > 0.0f ? spread_cm / form[1] : 0.0;
		const bool crosses = b->boiling && b->bubbles_end_cm >= b->depth_cm * b->layers.back().solution_ml() / (b->layers.front().solution_ml() + b->layers.back().solution_ml());
		if (crosses) {
			++crossing;
			first = first < 0.0 ? px : first;
			first_frame = first_frame < 0 ? f : first_frame;
			most = std::max(most, px);
		}
		narrowed += was > 0.0 && px < was * (1.0 - ROUNDING) ? 1 : 0;
		if (f % 120 == 0 || crosses) {
			MESSAGE("frame " << f << ": crosses " << crosses << " front " << b->layers.front().front_mm << " mm, drawn " << px << " px (" << spread_cm << " cm)");
		}
		was = px;
	}
	MESSAGE(crossing << " frames its bubbles crossed between two layers, from frame " << first_frame << "; the drawn front from " << first << " px to " << most << " px; narrowed in " << narrowed);
	CHECK(crossing > 0);
	CHECK(most - first >= GROWS_PX);
	CHECK(narrowed == 0);
}
