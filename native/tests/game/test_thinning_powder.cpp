// A powder held up in a liquid, dissolving (Stage 1887, GAME_SPEC §12.3 "Drawn as it was until it moves visibly";
// docs/TDD_1887_A_THINNING_POWDER.md): every pixel that sees it is told that it thins, those over the liquid's own surface too.
#include "lab/lab.hpp"
#include "lab/optics_scene.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <memory>

namespace {
namespace L = lab::optics_layout;
constexpr int ROWS = 20; // (a column of the cup, from its rim to its foot)
} // namespace

TEST_CASE("thinning powder: two salts stirred to their last grain in a small cup clear as they thin, on every row of the cup, none of it at once when the last grain goes (Stage 1887)") {
	// the user's play of 2026-12-31 ("13 Full, but not for that"): at 99 to 100 % dissolved the cup's foot cleared at once and
	// then its top. Before this stage rows stood 25 levels of 255 from the truth to the last grain, and came to it in a frame.
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/puzzles/two_small_cups.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	const auto must = [&](const nlohmann::json &c) { REQUIRE_MESSAGE(ui->lab().command(c.dump(), why), why); };
	for (int k = 0; k < 60; ++k) {
		ui->frame(1.0 / 60.0);
	}
	must({ { "do", "tip" }, { "from", "salt" }, { "to", "cup_1" }, { "species", "sodium_chloride" }, { "g", 6 } });
	must({ { "do", "tip" }, { "from", "saltpetre" }, { "to", "cup_1" }, { "species", "potassium_nitrate" }, { "g", 4 } });
	must({ { "do", "stir" }, { "vessel", "cup_1" }, { "on", true } });
	const auto solid_ml = [&] {
		for (const lab::ItemView &i : ui->lab().view().items) {
			if (i.id == "cup_1") {
				return i.solid_ml;
			}
		}
		return -1.0;
	};
	std::unique_ptr<lab::OpticsFrames> pass;
	int x = 0, y0 = 0, apart = 0, drawn = 0, gone = 0, thinned = 0;
	std::array<double, ROWS> was{};
	double most_step = 0.0, most_off = 0.0, hazed = -1.0;
	for (int f = 0; f < 60 * 60 && gone < 30; ++f) {
		ui->frame(1.0 / 60.0);
		const double ml = solid_ml();
		REQUIRE(ml >= 0.0);
		if (f < 60 || ml > 0.05) {
			continue;
		}
		gone += ml > 0.0 ? 0 : 1;
		const lab::OpticsScene scene = ui->optics();
		const int b = lab::optics_body(scene, "cup_1");
		REQUIRE(b >= 0);
		const size_t at = static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS) * 4;
		if (pass == nullptr) {
			x = static_cast<int>(scene.table[at] + 0.5f * scene.table[at + 2]) - 15;
			y0 = static_cast<int>(scene.table[at + 1]);
			apart = std::max(static_cast<int>(scene.table[at + 3]) / ROWS, 1);
			pass = std::make_unique<lab::OpticsFrames>(x, y0, 1, ROWS, 16.0, apart);
		}
		const double haze = static_cast<double>(scene.table[at + L::MORE * 4]);
		if (haze > 0.0) {
			thinned += hazed > 0.0 && haze != hazed ? 1 : 0;
			hazed = haze;
			// (O43's self-test: what is mixed through, drawn a tenth thicker than it is)
			if (drawn == 0) {
				CHECK(lab::check_O43(scene, scene) == "");
				lab::OpticsScene off = scene;
				off.table[at + L::MORE * 4] *= 1.1f;
				CHECK(lab::check_O43(off, scene).find("mixed through") != std::string::npos);
			}
		}
		pass->frame(scene);
		++drawn;
		for (int k = 0; k < ROWS; ++k) {
			double c[4];
			pass->shown(scene, x, y0 + k * apart, c);
			const double now = 255.0 * c[1];
			if (drawn > 60) { // (its first frames gather their samples)
				most_step = std::max(most_step, std::abs(now - was[static_cast<size_t>(k)]));
			}
			was[static_cast<size_t>(k)] = now;
			if (drawn > 60 && drawn % 60 == 0) {
				const double off = std::abs(now - static_cast<double>(lab::optics_picture(scene, x, y0 + k * apart, 1, 1)[1]));
				most_off = std::max(most_off, off);
				CHECK_MESSAGE(off <= 8.0, "frame " << f << ", row " << k << ": drawn " << now << ", " << off << " from the truth, " << ml << " mL left");
			}
		}
	}
	MESSAGE(drawn << " frames, its haze drawn anew in " << thinned << "; a row's green moved by at most " << most_step << " of 255 in a frame, and stood at most " << most_off << " from the truth");
	CHECK(gone == 30);
	CHECK(drawn > 300);
	// (drawn as it was until it moves visibly: not at every frame, and not never)
	CHECK(thinned > 10);
	CHECK(thinned * 2 < drawn);
	CHECK(most_step <= 4.0); // (limits set before the numbers, 2027-01-02: 8 from the truth, 4 a frame)
}
