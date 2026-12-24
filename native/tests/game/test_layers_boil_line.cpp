// The user's play (2026-12-24, Stage 1192): "Two layers" (data/benches/layers.json) on main with Stage 1077, a lit burner
// under the two-layer beaker: "it's as if it stops boiling at some hard line before reaching the surface". Their save
// (native/tests/data/two_layers_boil_hard_line.json) played on at a person's pace, frames of 1/60 s: where its bubbles
// end (GAME_SPEC §11), against its layers' boundary and its surface, and each layer's temperature.
#include "lab/lab.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>

namespace {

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

TEST_CASE("layers boil line: the user's two-layer beaker boiling on, each layer at its own boiling point, its bubbles reach its surface (Stage 1192)") {
	// the limits, set before the play was read (the first run, 2026-12-24: both layers at their own boiling points, the
	// upper at 100.4 C, its bubbles ending 1 to 1.5 cm under the surface for 45 s, at the boundary never)
	const double LINE_CM = 0.05; // bubbles that end within half a millimetre of the boundary end at it
	const double LINE_S = 30.0; // and do so for no more than half a minute of boiling
	const double SURFACE_S = 5.0; // the save is in a full boil: within seconds they reach it
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read_save("native/tests/data/two_layers_boil_hard_line.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	int boiling = 0, at_line = 0, first_surface = -1, short_of = 0, dry_boil = 0;
	const double DRY_G = 0.01; // a beaker holding under 10 mg of liquid water boils no bubbles a second it cannot make
	const int MOST = 60 * 60 * 8; // eight minutes of frames
	for (int f = 0; f < MOST; ++f) {
		ui->frame(1.0 / 60.0);
		const lab::LabView view = ui->lab().view();
		const lab::ItemView *b = beaker_of(view);
		REQUIRE(b != nullptr);
		// the boundary: the lower layer's solution's share of the column's liquid, up its depth
		double all = 0.0;
		for (const lab::LayerView &l : b->layers) {
			all += l.solution_ml();
		}
		const double boundary = b->layers.size() >= 2 && all > 0.0 ? b->depth_cm * b->layers.back().solution_ml() / all : -1.0;
		double water_g = 0.0;
		for (const lab::SubstanceView &x : b->contents) {
			water_g += x.species == "water" && x.phase == 'l' ? x.g : 0.0;
		}
		if (b->boiling && water_g < DRY_G) {
			++dry_boil; // (the user's play: dry salts at 540 C said boiling, 13,000 bubbles a second)
			continue;
		}
		if (b->boiling) {
			++boiling;
			const bool line = boundary > 0.0 && !b->bubbles_surface && std::abs(b->bubbles_end_cm - boundary) < LINE_CM;
			at_line += line ? 1 : 0;
			short_of += b->bubbles_surface ? 0 : 1; // (its depth_cm is the column swollen by its vapour, Stage 768: not where they end)
			if (b->bubbles_surface && first_surface < 0) {
				first_surface = boiling;
			}
		}
		if (f % 600 == 0) {
			std::ostringstream layers;
			for (const lab::LayerView &l : b->layers) {
				layers << " [" << l.solution_ml() << " mL " << l.celsius << " C]";
			}
			MESSAGE("frame " << f << ": boiling " << b->boiling << " floor " << b->floor_c << " C boils at " << b->floor_boils_c << " bubbles end " << b->bubbles_end_cm << " cm (surface "
							 << b->bubbles_surface << ") boundary " << boundary << " cm depth " << b->depth_cm << " cm subcooled " << b->subcooled_k << " K steam " << b->steam_per_s
							 << "/s; layers (top first)" << layers.str());
		}
	}
	MESSAGE(dry_boil << " frames boiling with under " << DRY_G << " g of water; " << boiling << " frames boiling; at the boundary in " << at_line << "; short of the surface in " << short_of << "; at the surface from boiling's frame " << first_surface);
	CHECK(boiling > 0);
	CHECK(dry_boil == 0);
	CHECK(at_line <= LINE_S * 60.0);
	CHECK(first_surface >= 0);
	CHECK(first_surface <= SURFACE_S * 60.0);
	CHECK(short_of <= SURFACE_S * 60.0);
}

TEST_CASE("layers boil mix: the user's two-layer beaker in a full boil, its bubbles stir its two layers into one within seconds (Stage 1192)") {
	// the limit, set before the play was read: a bubble column's stirring (MIXING_EFFICIENCY rho g Q h, Deckwer) against
	// the density step's potential energy (g drho V d) closes in about 0.02 s for the save's boil (some 350 W, 2.6e-4 m3/s of
	// steam, a step of some 100 kg/m3 over a centimetre): within ten lab seconds, the steps' own length the most of it
	const double MIXED_S = 10.0;
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read_save("native/tests/data/two_layers_boil_hard_line.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	const int64_t start = ui->lab().view().ticks;
	REQUIRE(beaker_of(ui->lab().view()) != nullptr);
	REQUIRE(beaker_of(ui->lab().view())->layers.size() >= 2);
	double one_at = -1.0;
	for (int f = 0; f < 60 * 60 && one_at < 0.0; ++f) {
		ui->frame(1.0 / 60.0);
		const lab::LabView view = ui->lab().view();
		const lab::ItemView *b = beaker_of(view);
		REQUIRE(b != nullptr);
		if (b->layers.size() < 2) {
			one_at = static_cast<double>(view.ticks - start) / chem::TICKS_PER_SECOND;
		}
	}
	MESSAGE("one layer after " << one_at << " lab s");
	CHECK(one_at >= 0.0);
	CHECK(one_at <= MIXED_S);
}
