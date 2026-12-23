// A match struck at a spirit burner on the bench, walked for what changes at once (GAME_SPEC §12.8, §18 SM1; Stage 1014):
// the hand at a person's pace, the frames from the strike to some seconds after alone walked.
#include "lab/smooth_screen.hpp"
#include "lab/ui.hpp"

#include "reach.hpp"

#include <doctest/doctest.h>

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

TEST_CASE("smooth: a match struck at a spirit burner on the bench at a persons pace, nothing changes at once from the strike to three seconds after (Stage 1014)") {
	const std::string bench = R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000}, "items": [{"id": "lamp", "kind": "spirit_burner", "fuel_g": 30, "at": [28, 22]}]})";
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
		ui->whole_view();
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
		float to_x = 0.0f, to_y = 0.0f;
		REQUIRE_MESSAGE(reach::locate(*ui, what, to_x, to_y), what);
		const float from_x = x, from_y = y;
		for (int k = 1; k <= 45; ++k) {
			x = from_x + (to_x - from_x) * static_cast<float>(k) / 45.0f;
			y = from_y + (to_y - from_y) * static_cast<float>(k) / 45.0f;
			frames(1, false, 0);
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
