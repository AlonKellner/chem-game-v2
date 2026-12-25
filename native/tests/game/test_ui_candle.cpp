// A spirit burner carried onto a vessel with the right button (GAME_SPEC §13; Stage 783): the vessel-on-vessel panel
// with "stand it in" and "heat"; its plain drop heats, as before.
#include "lab/lab.hpp"
#include "lab/smooth_screen.hpp"
#include "lab/ui.hpp"

#include "reach.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <array>
#include <fstream>
#include <functional>
#include <memory>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace {

// a vessel of `glassware` and a spirit burner beside it
std::unique_ptr<lab::Ui> candle_screen(const char *glassware, int volume_ml) {
	std::string why;
	auto ui = lab::Ui::open(R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000}, "items": [)"
		R"({"id": "catch", "kind": "vessel", "glassware": ")" + std::string(glassware) + R"(", "volume_ml": )" + std::to_string(volume_ml) + R"(, "wall": "glass", "wall_g": 180, "at": [30, 22]},)"
		R"({"id": "lamp", "kind": "spirit_burner", "fuel_g": 30, "at": [44, 22]}]})", why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->whole_view();
	return ui;
}

lab::ItemView of(lab::Ui &ui, const char *id) {
	for (const lab::ItemView &v : ui.lab().view().items) {
		if (v.id == id) {
			return v;
		}
	}
	FAIL("no item " << id);
	return {};
}

void click(lab::Ui &ui, const std::string &what, int mods = 0) {
	float x = 0, y = 0;
	REQUIRE_MESSAGE(ui.locate(what, x, y), "not on the screen: " << what);
	ui.pointer(x, y, false, mods);
	ui.pointer(x, y, true, mods);
	ui.pointer(x, y, false, mods);
}

// the burner picked up, and put down on the beaker
void carry(lab::Ui &ui, int mods) {
	click(ui, "item:lamp");
	click(ui, "item:catch", mods);
}

// A hand at a person's pace: the pointer glides over frames of 1/60 s, rests about a second between gestures, holds its
// button a tenth of a second in a click; the screen's clock runs as it opens (1x). `frame` plays one frame.
struct PacedHand {
	static constexpr int GLIDE = 45, REST = 60, PRESS = 6;
	lab::Ui &ui;
	std::function<void()> frame;
	float x = 960.0f, y = 20.0f;
	bool down = false;
	int mods = 0;

	PacedHand(lab::Ui &screen, std::function<void()> play) :
			ui(screen), frame(std::move(play)) {}

	void frames(int n) {
		for (int k = 0; k < n; ++k) {
			ui.pointer(x, y, down, mods);
			frame();
			REQUIRE_MESSAGE(!ui.lab().failed(), ui.message());
		}
	}
	void rest() { frames(REST); }
	void glide_to(float to_x, float to_y) {
		const float from_x = x, from_y = y;
		for (int k = 1; k <= GLIDE; ++k) {
			const float t = static_cast<float>(k) / static_cast<float>(GLIDE);
			x = from_x + (to_x - from_x) * t;
			y = from_y + (to_y - from_y) * t;
			frames(1);
		}
	}
	// (Stage 679) to a named thing as a hand reaches it: a shut panel opened by its booknote on the way (reach.hpp)
	void glide(const std::string &what) {
		std::vector<std::array<float, 2>> way;
		REQUIRE_MESSAGE(reach::way_to(ui, what, x, y, down, way), "not on the screen: " << what);
		for (const auto &point : way) {
			glide_to(point[0], point[1]);
		}
	}
	void press(bool held, int with = 0) {
		down = held;
		mods = with;
		frames(1);
	}
	void click_here(int with = 0) {
		press(true, with);
		frames(PRESS);
		press(false, with);
		mods = 0;
	}
	// read, reach, click
	void click(const std::string &what, int with = 0) {
		rest();
		glide(what);
		frames(PRESS);
		click_here(with);
	}
};

std::string repo_text(const std::string &relative) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/" + relative);
	REQUIRE_MESSAGE(static_cast<bool>(in), relative);
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
}

} // namespace

TEST_CASE("a candle on the screen: a spirit burner right-dropped on a beaker opens the panel, and stands in it (Stage 783)") {
	auto ui = candle_screen("beaker", 1000);
	carry(*ui, lab::Ui::ModRight);
	float x = 0, y = 0;
	CHECK(ui->locate("panel:heat", x, y));
	CHECK_FALSE(ui->locate("panel:pour", x, y));
	CHECK_FALSE(ui->locate("panel:invert", x, y));
	CHECK_FALSE(ui->locate("panel:amount", x, y));
	CHECK(of(*ui, "lamp").place == "bench");
	click(*ui, "panel:stand");
	CHECK(of(*ui, "lamp").place == "in");
	CHECK(of(*ui, "lamp").stands_in == "catch");
	CHECK_FALSE(ui->locate("panel:cancel", x, y));
}

TEST_CASE("a candle on the screen: the panel's heat puts the burner under the beaker (Stage 783)") {
	auto ui = candle_screen("beaker", 1000);
	carry(*ui, lab::Ui::ModRight);
	click(*ui, "panel:heat");
	CHECK(of(*ui, "lamp").place == "under");
}

TEST_CASE("a candle on the screen: a burner's plain drop on a beaker heats it, with no panel (Stage 783)") {
	auto ui = candle_screen("beaker", 1000);
	carry(*ui, 0);
	float x = 0, y = 0;
	CHECK_FALSE(ui->locate("panel:stand", x, y));
	CHECK(of(*ui, "lamp").place == "under");
}

TEST_CASE("a candle on the screen: a burner that does not fit is told why, the panel left open (Stage 783)") {
	auto ui = candle_screen("test_tube", 18);
	carry(*ui, lab::Ui::ModRight);
	click(*ui, "panel:stand");
	CHECK(of(*ui, "lamp").place == "bench");
	float x = 0, y = 0;
	CHECK(ui->locate("panel:stand", x, y));
	CHECK_MESSAGE(ui->message().find("does not fit") != std::string::npos, ui->message());
}

TEST_CASE("a candle on the screen: a spirit burner picked up and right-dropped on a beaker at a persons pace opens the panel, and stands in it (Stage 783)") {
	auto ui = candle_screen("beaker", 1000);
	PacedHand hand(*ui, [&] { ui->frame(1.0 / 60.0); });
	hand.click("item:lamp");
	hand.click("item:catch", lab::Ui::ModRight);
	hand.rest();
	float x = 0, y = 0;
	CHECK(ui->locate("panel:stand", x, y));
	CHECK(ui->locate("panel:heat", x, y));
	CHECK_FALSE(ui->locate("panel:pour", x, y));
	CHECK_FALSE(ui->locate("panel:invert", x, y));
	CHECK_FALSE(ui->locate("panel:amount", x, y));
	CHECK(of(*ui, "lamp").place == "bench");
	hand.click("panel:stand");
	hand.rest();
	CHECK(of(*ui, "lamp").place == "in");
	CHECK(of(*ui, "lamp").stands_in == "catch");
	CHECK_FALSE(ui->locate("panel:cancel", x, y));
}

TEST_CASE("a candle on the screen: a burners plain drop on a beaker at a persons pace goes under it and heats, its chips shown and none pressed (Stage 783)") {
	auto ui = candle_screen("beaker", 1000);
	PacedHand hand(*ui, [&] { ui->frame(1.0 / 60.0); });
	hand.click("item:lamp");
	hand.rest();
	hand.glide("item:catch");
	hand.rest();
	float x = 0, y = 0;
	CHECK(ui->locate("panel:heat", x, y)); // (Stage 738: the pair's chips, hovered)
	CHECK(ui->locate("panel:stand", x, y));
	CHECK(of(*ui, "lamp").place == "bench");
	float cx = 0, cy = 0;
	REQUIRE(ui->locate("item:catch", cx, cy));
	hand.click_here(); // on the element in the ring: its drop, as before
	hand.rest();
	CHECK_FALSE(ui->locate("panel:stand", x, y));
	CHECK_FALSE(ui->locate("panel:cancel", x, y));
	CHECK(of(*ui, "lamp").place == "under");
}

TEST_CASE("a candle on the screen: the experiment played at a persons pace, the burner stood in the beaker and lit, the carbon dioxide poured over it by hand puts it out, nothing changing at once from the match to the flame out (Stage 783)") {
	const std::string bench = repo_text("data/benches/candle.json");
	std::vector<lab::SmoothExcluded> declared;
	std::vector<std::string> excluded;
	std::string refused;
	REQUIRE_MESSAGE(lab::smooth_excluded(repo_text("data/smooth.json"), declared, refused), refused);
	for (const lab::SmoothExcluded &e : declared) {
		excluded.push_back(e.id);
	}
	// the screens' clock, the same each run (as chem_tool smooth's)
	double clock_ms = 0.0;
	const auto clock = [&clock_ms] { return clock_ms += 0.25; };
	const auto open = [&] {
		std::string why;
		auto ui = lab::Ui::open(bench, why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		ui->set_clock(clock);
		return ui;
	};
	auto ui = open();
	// (the walk, over the frames that matter alone: from the match struck to the flame out, the window it is made in)
	std::unique_ptr<lab::SmoothScreen> screen;
	std::unique_ptr<lab::SmoothWalk> walk;
	bool walking = false;
	int played = 0, walked_from = 0, walked_to = 0;
	std::vector<std::pair<double, std::string>> doing;
	const auto now = [&](const char *what) { doing.emplace_back(played / 60.0, what); };
	PacedHand hand(*ui, [&] {
		if (walking) {
			walk->frame(1.0 / 60.0);
		} else {
			ui->frame(1.0 / 60.0);
		}
		++played;
	});
	REQUIRE(ui->speed() == 1.0);

	now("the burner picked up and stood in the beaker");
	hand.click("item:lamp");
	hand.rest();
	hand.glide("item:catch");
	hand.rest(); // (Stage 738: rested on it, the pair's chips are held about it)
	hand.click("panel:stand");
	hand.rest();
	REQUIRE(of(*ui, "lamp").place == "in");
	REQUIRE(of(*ui, "lamp").stands_in == "catch");

	now("the burner chosen and lit");
	hand.click("item:lamp", lab::Ui::ModRight);
	hand.rest();
	hand.glide("light:lamp");
	hand.rest();
	REQUIRE_FALSE(ui->hand_busy()); // (a walk begins where its screen can be placed)
	screen = std::make_unique<lab::SmoothScreen>(*ui, open);
	walk = std::make_unique<lab::SmoothWalk>(*screen, lab::SmoothMeasure{}, excluded);
	walking = true;
	walked_from = played;
	hand.click_here();
	hand.frames(5 * 60); // five seconds of its burning
	REQUIRE(of(*ui, "lamp").lit);

	now("the jar picked up and carried over the beaker");
	float jar_x = 0, jar_y = 0;
	REQUIRE(ui->locate("item:jar", jar_x, jar_y));
	hand.click("item:jar");
	hand.rest();
	hand.glide("item:catch");
	hand.frames(PacedHand::PRESS);
	REQUIRE(of(*ui, "lamp").lit);

	now("held over the beaker: poured");
	const auto lab_s = [&] { return static_cast<double>(ui->lab().view().ticks) / 6.0e7; };
	const double pressed_at = lab_s();
	const int pressed_frame = played;
	hand.press(true);
	// the limit, set before any reading: thirty seconds of the screen held (the lab test's own, at 1x)
	int out_frame = -1;
	double out_at = -1.0, most_tilt = 0.0;
	bool into_catch = false;
	while (played - pressed_frame < 30 * 60 && out_frame < 0) {
		hand.frames(1);
		const lab::ItemView jar = of(*ui, "jar");
		most_tilt = std::max(most_tilt, jar.tilt);
		into_catch = into_catch || (jar.pours_into >= 0 && ui->lab().view().items[static_cast<size_t>(jar.pours_into)].id == "catch");
		if (!of(*ui, "lamp").lit) {
			out_frame = played;
			out_at = lab_s();
		}
	}
	MESSAGE("held: the jar tilted to " << most_tilt << " of its full, into the beaker " << into_catch << "; the flame out "
			<< (out_frame < 0 ? -1.0 : (out_frame - pressed_frame) / 60.0) << " s of the screen after the press, " << (out_frame < 0 ? -1.0 : out_at - pressed_at) << " s of the lab");
	CHECK(into_catch);
	CHECK(out_frame >= 0);

	walk->finish();
	walking = false;
	walked_to = played;

	now("let go, and the jar put back");
	hand.rest();
	hand.press(false);
	hand.frames(3 * 60);
	CHECK(of(*ui, "jar").pours_into < 0);
	hand.glide_to(jar_x, jar_y);
	hand.frames(PacedHand::PRESS);
	hand.click_here();
	hand.frames(2 * 60);
	CHECK(of(*ui, "jar").place == "bench");
	CHECK_FALSE(of(*ui, "lamp").lit);

	const lab::SmoothReport &report = walk->report();
	for (const lab::SmoothFound &f : report.found) {
		std::string step, causes;
		for (const auto &d : doing) {
			step = d.first <= f.screen_s + 1.0e-9 ? d.second : step;
		}
		for (const std::string &c : f.causes) {
			causes += " " + c;
		}
		MESSAGE("changed at once at " << f.screen_s << " s (" << step << "), a frame of " << f.frame_s << " s: the tile at " << f.move.x << "," << f.move.y << ", "
				<< f.move.samples << " samples, " << f.move.eye << " on the eye, body " << f.move.body << "; causes:" << causes << "; excluded: " << f.excluded);
	}
	MESSAGE(played << " frames played, of them " << walked_to - walked_from << " from the match to the flame out in " << report.frames << " walked; " << report.violations() << " violations, " << report.unresolved << " unresolved");
	CHECK(screen->failure() == "");
	CHECK(report.shown > 0);
	CHECK(lab::check_SM1(report) == "");
}

TEST_CASE("a candle on the screen: the hand rests over the beaker and presses the heat chip at a persons pace, and the burner goes under it (Stage 783)") {
	auto ui = candle_screen("beaker", 1000);
	PacedHand hand(*ui, [&] { ui->frame(1.0 / 60.0); });
	hand.click("item:lamp");
	hand.rest();
	hand.glide("item:catch");
	hand.rest();
	hand.click("panel:heat");
	hand.rest();
	CHECK(of(*ui, "lamp").place == "under");
}
