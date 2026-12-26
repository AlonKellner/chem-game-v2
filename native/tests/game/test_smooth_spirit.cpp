// A match struck at a spirit burner on the bench, walked for what changes at once (GAME_SPEC §12.8, §18 SM1; Stage 1014):
// the hand at a person's pace, the frames from the strike to some seconds after alone walked.
#include "lab/smooth_screen.hpp"
#include "lab/ui.hpp"

#include "reach.hpp"

#include <doctest/doctest.h>

#include <array>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

namespace {

std::string repo_text(const std::string &relative) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/" + relative);
	REQUIRE_MESSAGE(static_cast<bool>(in), relative);
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
}

} // namespace

TEST_CASE("smooth: a match struck at a spirit burner on the bench, person-paced, nothing changes at once from the strike to three seconds after (Stage 1014)") {
	// the candle's bench (Stage 783), where it was found: the burner right of an empty 1 L beaker and a jar
	const std::string bench = R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000}, "items": [{"id": "jar", "kind": "vessel", "glassware": "beaker", "volume_ml": 2000, "wall": "glass", "wall_g": 600, "at": [14, 22], "contents": {"carbon_dioxide": {"mol": 0.06}}}, {"id": "catch", "kind": "vessel", "glassware": "beaker", "volume_ml": 1000, "wall": "glass", "wall_g": 350, "at": [30, 22]}, {"id": "lamp", "kind": "spirit_burner", "fuel_g": 30, "at": [44, 22]}]})";
	std::vector<lab::SmoothExcluded> declared;
	std::vector<std::string> excluded;
	std::string refused;
	REQUIRE_MESSAGE(lab::smooth_excluded(repo_text("data/smooth.json"), declared, refused), refused);
	for (const lab::SmoothExcluded &e : declared) {
		excluded.push_back(e.id);
	}
	// the screens' clock, the same each run (as chem_tool smooth's)
	double clock_ms = 0.0;
	const auto open = [&] {
		std::string why;
		auto ui = lab::Ui::open(bench, why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		ui->set_clock([&clock_ms] { return clock_ms += 0.25; });
		return ui;
	};
	auto ui = open();
	std::unique_ptr<lab::SmoothScreen> screen;
	std::unique_ptr<lab::SmoothWalk> walk;
	float x = 960.0f, y = 20.0f;
	const auto frames = [&](int n, bool down, int mods) {
		for (int k = 0; k < n; ++k) {
			ui->pointer(x, y, down, mods);
			walk ? walk->frame(1.0 / 60.0) : ui->frame(1.0 / 60.0);
		}
	};
	const auto glide = [&](const std::string &what) {
		// (as a hand reaches it: a shut panel by its booknote on the way, reach.hpp)
		std::vector<std::array<float, 2>> way;
		REQUIRE_MESSAGE(reach::way_to(*ui, what, x, y, false, way), "not on the screen: " << what);
		for (const auto &to : way) {
			const float from_x = x, from_y = y;
			for (int k = 1; k <= 45; ++k) {
				x = from_x + (to[0] - from_x) * static_cast<float>(k) / 45.0f;
				y = from_y + (to[1] - from_y) * static_cast<float>(k) / 45.0f;
				frames(1, false, 0);
			}
		}
		frames(60, false, 0); // (rested on it)
	};
	glide("item:lamp");
	frames(1, true, lab::Ui::ModRight); // (chosen by the right button)
	frames(6, true, lab::Ui::ModRight);
	frames(1, false, lab::Ui::ModRight);
	frames(60, false, 0);
	glide("light:lamp");
	REQUIRE_FALSE(ui->hand_busy()); // (a walk begins where its screen can be placed)
	screen = std::make_unique<lab::SmoothScreen>(*ui, open);
	walk = std::make_unique<lab::SmoothWalk>(*screen, lab::SmoothMeasure{}, excluded);
	REQUIRE_MESSAGE(ui->name_at(x, y) == "light:lamp", "under the hand: '" << ui->name_at(x, y) << "'");
	frames(1, true, 0); // the strike
	frames(6, true, 0);
	frames(1, false, 0);
	frames(3 * 60, false, 0);
	walk->finish();
	bool lit = false;
	for (const lab::ItemView &v : ui->lab().view().items) {
		lit = lit || (v.id == "lamp" && v.lit);
	}
	CHECK(lit);
	const lab::SmoothReport &report = walk->report();
	for (const lab::SmoothFound &f : report.found) {
		std::string causes;
		for (const std::string &c : f.causes) {
			causes += " " + c;
		}
		MESSAGE("changed at once at " << f.screen_s << " s after the strike, a frame of " << f.frame_s << " s: the tile at " << f.move.x << "," << f.move.y << ", "
				<< f.move.samples << " samples, " << f.move.eye << " on the eye, body " << f.move.body << "; causes:" << causes << "; excluded: " << f.excluded);
	}
	MESSAGE(report.frames << " frames walked; " << report.violations() << " violations, " << report.unresolved << " unresolved");
	CHECK(screen->failure() == "");
	CHECK(report.shown > 0);
	CHECK(lab::check_SM1(report) == "");
}

// (Stage 1473; combustion_ideal's SM1 row 5 "Cap it", lamp/flame) a lit spirit burner capped by the hand: its cap comes
// over the mouth as a screw cap does (CAP_S), and its flame goes as it comes (FLAME_S), as a flame put out does: before,
// the cap stood whole and the flame was gone in one frame. The frames from the press to two seconds after walked.
TEST_CASE("smooth: a lit spirit burner capped at a person's pace, its cap comes and its flame goes, nothing at once from the press to two seconds after (Stage 1473)") {
	const std::string bench = R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000}, "items": [{"id": "lamp", "kind": "spirit_burner", "fuel_g": 30, "at": [24, 22]}]})";
	std::vector<lab::SmoothExcluded> declared;
	std::vector<std::string> excluded;
	std::string refused;
	REQUIRE_MESSAGE(lab::smooth_excluded(repo_text("data/smooth.json"), declared, refused), refused);
	for (const lab::SmoothExcluded &e : declared) {
		excluded.push_back(e.id);
	}
	double clock_ms = 0.0;
	const auto open = [&] {
		std::string why;
		auto ui = lab::Ui::open(bench, why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		ui->set_clock([&clock_ms] { return clock_ms += 0.25; });
		return ui;
	};
	auto ui = open();
	std::unique_ptr<lab::SmoothScreen> screen;
	std::unique_ptr<lab::SmoothWalk> walk;
	float x = 960.0f, y = 20.0f;
	const auto frames = [&](int n, bool down, int mods) {
		for (int k = 0; k < n; ++k) {
			ui->pointer(x, y, down, mods);
			walk ? walk->frame(1.0 / 60.0) : ui->frame(1.0 / 60.0);
		}
	};
	const auto glide = [&](const std::string &what) {
		std::vector<std::array<float, 2>> way;
		REQUIRE_MESSAGE(reach::way_to(*ui, what, x, y, false, way), "not on the screen: " << what);
		for (const auto &to : way) {
			const float from_x = x, from_y = y;
			for (int k = 1; k <= 45; ++k) {
				x = from_x + (to[0] - from_x) * static_cast<float>(k) / 45.0f;
				y = from_y + (to[1] - from_y) * static_cast<float>(k) / 45.0f;
				frames(1, false, 0);
			}
		}
		frames(60, false, 0); // (rested on it)
	};
	const auto click = [&] {
		frames(1, true, 0);
		frames(6, true, 0);
		frames(1, false, 0);
	};
	const auto lamp = [&]() -> lab::ItemView {
		for (const lab::ItemView &v : ui->lab().view().items) {
			if (v.id == "lamp") {
				return v;
			}
		}
		FAIL("no lamp");
		return {};
	};
	glide("item:lamp");
	frames(1, true, lab::Ui::ModRight); // (chosen by the right button)
	frames(6, true, lab::Ui::ModRight);
	frames(1, false, lab::Ui::ModRight);
	frames(60, false, 0);
	glide("light:lamp");
	click();
	frames(2 * 60, false, 0); // (burning)
	REQUIRE(lamp().lit);
	glide("snuff:lamp");
	REQUIRE_FALSE(ui->hand_busy());
	screen = std::make_unique<lab::SmoothScreen>(*ui, open);
	walk = std::make_unique<lab::SmoothWalk>(*screen, lab::SmoothMeasure{}, excluded);
	REQUIRE_MESSAGE(ui->name_at(x, y) == "snuff:lamp", "under the hand: '" << ui->name_at(x, y) << "'");
	frames(10, false, 0); // (walked from before the press: its first frame's picture is the walk's first)
	click(); // the cap put on
	frames(2 * 60, false, 0);
	walk->finish();
	CHECK(lamp().capped);
	CHECK_FALSE(lamp().lit);
	const lab::SmoothReport &report = walk->report();
	for (const lab::SmoothFound &f : report.found) {
		MESSAGE("changed at once at " << f.screen_s << " s after the press, a frame of " << f.frame_s << " s: the tile at " << f.move.x << "," << f.move.y << ", " << f.move.samples << " samples, "
				<< f.move.eye << " on the eye, body " << f.move.body << "; excluded: " << f.excluded);
	}
	MESSAGE(report.frames << " frames walked, " << report.refined << " the halvings', " << report.large << " large, " << report.afresh << " afresh; " << report.violations() << " violations, " << report.unresolved << " unresolved");
	CHECK(screen->failure() == "");
	CHECK(report.shown > 0);
	CHECK(lab::check_SM1(report) == "");
}
