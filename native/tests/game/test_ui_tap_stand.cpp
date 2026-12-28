// (Stage 1400, GAME_SPEC §13 water tap: hands-free; docs/TDD_1400_TAP_STAND.md) the tap track's T5 at a person's pace: a
// beaker standing under the tap, nothing in hand: the pointer rested on it shows its fill bar beside it, a press on the
// bar fills it to that height and the tap shuts itself, said once; by the keys (session Screen's): the focus on its
// square shows it, Tab reaches its stop `fill:<id>`, Up a mark, Enter fills
#include "lab/conditions.hpp"
#include "lab/hand.hpp"
#include "lab/lab.hpp"
#include "lab/play.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include <nlohmann/json.hpp>

#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <memory>
#include <string>

using nlohmann::json;

namespace {

constexpr int JARCOL = 25; // (the grid column of a jar that stands under the bar's layers' column)

struct Bench {
	std::unique_ptr<lab::Ui> ui;
	lab::hand::Point at{ 960.0f, 1000.0f };
	uint32_t nth = 0;
	std::string said;
	explicit Bench(int jar_col = -1) {
		const json items = json::array({ { { "id", "water_tap" }, { "kind", "water_tap" }, { "at", { 20, 12 } }, { "hangs", true } },
			{ { "id", "beaker" }, { "kind", "vessel" }, { "glassware", "beaker" }, { "volume_ml", 250 }, { "wall", "glass" }, { "wall_g", 100 }, { "at", { 21, 16 } } } });
		json all = items;
		if (jar_col >= 0) { // (Stage 1665) a vessel to stand under the bar's second column: a press not taken would choose it
			all.push_back({ { "id", "jar" }, { "kind", "vessel" }, { "glassware", "beaker" }, { "volume_ml", 250 }, { "wall", "glass" }, { "wall_g", 100 }, { "at", { jar_col, 16 } } });
		}
		const json bench = { { "format", "chem-bench/2" }, { "grid", { 56, 30 } }, { "room", { { "celsius", 20 }, { "air_mol", 1000 } } }, { "items", all } };
		std::string why;
		ui = lab::Ui::open(bench.dump(), why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		frames(10);
		REQUIRE(item("water_tap").runs_into == "beaker");
	}
	explicit Bench(const std::string &file) { // (Stage 1412) a shipped bench
		std::ifstream f(std::string(CHEM_REPO_ROOT) + "/" + file);
		const std::string text((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
		std::string why;
		ui = lab::Ui::open(text, why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		frames(10);
	}
	void frames(int n) {
		for (int k = 0; k < n; ++k) {
			ui->frame(lab::hand::FRAME_S);
			said += ui->take_spoken();
		}
	}
	void go(float x, float y, bool down) { // a person's reach, a frame at a time
		for (const lab::hand::Point &p : lab::hand::reach(at, { x, y }, { 24.0f, 0.0, nth++ })) {
			ui->pointer(p.x, p.y, down);
			frames(1);
			at = p;
		}
	}
	lab::ItemView item(const std::string &id) const {
		const lab::LabView view = ui->lab().view();
		const lab::ItemView *v = lab::item_of(view, id);
		REQUIRE_MESSAGE(v != nullptr, id);
		return *v;
	}
	bool shown() const {
		float x = 0.0f, y = 0.0f;
		return ui->locate("bar:tap", x, y);
	}
	// the volume said as it stopped: "Filled from the tap to N mL"
	double said_ml() const {
		const std::string key = "Filled from the tap to ";
		const size_t found = said.find(key);
		return found == std::string::npos ? -1.0 : std::atof(said.c_str() + found + key.size());
	}
	int times_said() const {
		int n = 0;
		for (size_t k = said.find("Filled from the tap"); k != std::string::npos; k = said.find("Filled from the tap", k + 1)) {
			++n;
		}
		return n;
	}
};

} // namespace

TEST_CASE("tap stand: the pointer rested on the beaker under the tap shows its bar; a press on the bar fills it to that height and the tap shuts itself, said once (Stage 1400)") {
	Bench b;
	float bx = 0.0f, by = 0.0f;
	REQUIRE(b.ui->locate("item:beaker", bx, by));
	CHECK_FALSE(b.shown()); // (the hand elsewhere: none)
	b.go(bx, by, false);
	b.frames(30); // rested on it
	REQUIRE(b.shown());
	CHECK_FALSE(b.ui->locate("bar:pour", bx, by));
	float tx = 0.0f, ty = 0.0f;
	REQUIRE(b.ui->locate("bar:tap", tx, ty)); // (its middle: half its brim)
	b.go(tx, ty, false); // over to it
	b.frames(10);
	CHECK(b.shown());
	CHECK(b.item("water_tap").cap == 0.0); // (over it: nothing yet)
	b.ui->pointer(tx, ty, true);
	b.frames(2);
	b.ui->pointer(tx, ty, false);
	b.go(tx + 300.0f, ty + 200.0f, false); // and the hand goes away: hands-free, it fills on
	b.frames(600);
	CAPTURE(b.said);
	const double got = b.item("beaker").liquid_ml;
	CHECK(b.item("water_tap").cap == 0.0);
	CHECK(b.times_said() == 1);
	CHECK(b.said_ml() > 60.0);
	CHECK(got * b.item("beaker").print_scale == doctest::Approx(b.said_ml()).epsilon(0.01)); // (as its marks read it)
	CHECK_FALSE(b.shown()); // (done, the hand away: its bar gone)
	b.frames(120);
	CHECK(b.item("beaker").liquid_ml == doctest::Approx(got));
}

TEST_CASE("tap stand: by the keys, the focus on its square shows its bar, Tab reaches its stop, Up a mark at a time, Enter fills; Esc back to the square (Stage 1400, §13.18)") {
	Bench b;
	b.ui->focus("square:21,16");
	b.frames(4);
	REQUIRE(b.ui->focus_means() == "item:beaker");
	CHECK(b.shown()); // (at once for the keys)
	for (int k = 0; k < 6 && b.ui->focused() != "fill:beaker"; ++k) {
		b.ui->key(lab::Ui::KeyTab);
		b.frames(4);
	}
	REQUIRE(b.ui->focused() == "fill:beaker");
	b.ui->key(lab::Ui::KeyUp);
	b.frames(10);
	b.ui->key(lab::Ui::KeyUp);
	b.frames(10);
	CHECK(b.item("water_tap").cap == 0.0); // (stepping: nothing yet)
	b.ui->key(lab::Ui::KeyEnter);
	b.frames(600);
	CAPTURE(b.said);
	CHECK(b.times_said() == 1);
	CHECK(b.said_ml() > 10.0);
	CHECK(b.item("beaker").liquid_ml * b.item("beaker").print_scale == doctest::Approx(b.said_ml()).epsilon(0.01));
	CHECK(b.item("water_tap").cap == 0.0);
	b.ui->key(lab::Ui::KeyEscape);
	b.frames(4);
	CHECK(b.ui->focused() == "square:21,16");
}

TEST_CASE("tap stand: by the keys, Enter on its stop while it fills stops it short of the line, said once (Stage 1400, Screen's)") {
	Bench b;
	b.ui->focus("square:21,16");
	b.frames(4);
	for (int k = 0; k < 6 && b.ui->focused() != "fill:beaker"; ++k) {
		b.ui->key(lab::Ui::KeyTab);
		b.frames(4);
	}
	REQUIRE(b.ui->focused() == "fill:beaker");
	for (int k = 0; k < 20; ++k) { // up to its brim
		b.ui->key(lab::Ui::KeyUp);
		b.frames(2);
	}
	b.ui->key(lab::Ui::KeyEnter);
	b.frames(30); // half a second
	REQUIRE(b.item("water_tap").cap > 0.0);
	b.ui->key(lab::Ui::KeyEnter); // stopped
	b.frames(6);
	CHECK(b.item("water_tap").cap == 0.0);
	b.frames(120);
	CAPTURE(b.said);
	const double got = b.item("beaker").liquid_ml;
	CHECK(got > 1.0);
	CHECK(got < 100.0);
	CHECK(b.said.find("The tap stopped") != std::string::npos);
	CHECK(b.said.find("The tap stopped") == b.said.rfind("The tap stopped"));
	CHECK(b.times_said() == 0); // (not filled to its line)
	b.frames(120);
	CHECK(b.item("beaker").liquid_ml == doctest::Approx(got));
}

TEST_CASE("tap stand: a play's click on `fill:<id>@<mL>` rests on the vessel, then presses its bar at that mark, as a hand does: filled to it (Stage 1412)") {
	Bench b;
	float x = 0, y = 0; // (Screen's check) no bar shown: neither its own nor another vessel's mark is located
	CHECK_FALSE(b.ui->locate("fill:beaker@175", x, y));
	CHECK_FALSE(b.ui->locate("fill:nothing@50", x, y));
	std::string missed;
	REQUIRE_MESSAGE(lab::tap(*b.ui, "fill:beaker@175", missed), missed);
	CHECK_FALSE(b.ui->locate("fill:nothing@50", x, y)); // (its bar shown, or its fill under way: another's still none)
	b.frames(60 * 8);
	CHECK(b.item("beaker").liquid_ml * b.item("beaker").print_scale == doctest::Approx(175.0).epsilon(0.02));
	CHECK(b.times_said() == 1);
}

TEST_CASE("tap stand: by the keys, a beaker taken up while its fill runs and set down away gets no more than its line: the tap shut as it is taken (Stage 1412)") {
	Bench b;
	b.ui->focus("square:21,16");
	b.frames(4);
	for (int k = 0; k < 6 && b.ui->focused() != "fill:beaker"; ++k) {
		b.ui->key(lab::Ui::KeyTab);
		b.frames(4);
	}
	REQUIRE(b.ui->focused() == "fill:beaker");
	for (int k = 0; k < 4; ++k) { // 100 by its marks
		b.ui->key(lab::Ui::KeyUp);
		b.frames(4);
	}
	b.ui->key(lab::Ui::KeyEnter);
	b.frames(20);
	REQUIRE(b.item("water_tap").cap > 0.0);
	b.ui->key(lab::Ui::KeyEscape); // to its square,
	b.frames(4);
	b.ui->key(lab::Ui::KeyEnter); // taken up,
	b.frames(4);
	for (int k = 0; k < 10; ++k) { // carried away along the bench,
		b.ui->key(lab::Ui::KeyRight);
		b.frames(6);
	}
	b.ui->key(lab::Ui::KeyEnter); // and set down
	b.frames(600);
	CAPTURE(b.said);
	CHECK(b.item("beaker").col > 25);
	CHECK(b.item("beaker").liquid_ml * b.item("beaker").print_scale <= 101.0);
	CHECK(b.item("water_tap").cap == 0.0);
}

TEST_CASE("tap stand: the tap's experiment by the keys: its big beaker filled to 500 by its marks, taken up a second and a half on and carried away, gets no more than its line (Stage 1412)") {
	Bench b("data/benches/tap.json");
	b.ui->focus("square:20,16");
	b.frames(4);
	for (int k = 0; k < 6 && b.ui->focused() != "fill:beaker_1000ml"; ++k) {
		b.ui->key(lab::Ui::KeyTab);
		b.frames(4);
	}
	REQUIRE(b.ui->focused() == "fill:beaker_1000ml");
	for (int k = 0; k < 5; ++k) {
		b.ui->key(lab::Ui::KeyUp);
		b.frames(4);
	}
	b.ui->key(lab::Ui::KeyEnter);
	b.frames(90);
	REQUIRE(b.item("water_tap").cap > 0.0);
	b.ui->key(lab::Ui::KeyEscape);
	b.frames(4);
	b.ui->key(lab::Ui::KeyEnter);
	b.frames(4);
	for (int k = 0; k < 20; ++k) {
		b.ui->key(lab::Ui::KeyRight);
		b.frames(6);
	}
	b.ui->key(lab::Ui::KeyEnter);
	b.frames(600);
	CAPTURE(b.said);
	CHECK(b.item("beaker_1000ml").col > 30);
	CHECK(b.item("beaker_1000ml").liquid_ml * b.item("beaker_1000ml").print_scale <= 501.0);
	CHECK(b.item("water_tap").cap == 0.0);
}

TEST_CASE("tap stand: the pointer reached at a person's pace to the beaker, a hand on the bar is named as `locate` puts it there: `fill:<id>@<mark>`, so a recorded click keeps its mark (Stage 1573)") {
	Bench b;
	// the pointer rested on the beaker shows its bar (Stage 1400); then each mark `locate` finds is named by name_at as it is asked
	const lab::ItemView v = b.item("beaker");
	float bx = 0.0f, by = 0.0f;
	REQUIRE(b.ui->locate("item:beaker", bx, by));
	b.go(bx, by, false);
	b.frames(30);
	REQUIRE(b.shown());
	for (const int mark : { 0, 50, 100, 175, 250 }) {
		float x = 0.0f, y = 0.0f;
		const std::string asked = "fill:beaker@" + std::to_string(mark);
		REQUIRE_MESSAGE(b.ui->locate(asked, x, y), asked);
		CHECK_MESSAGE(b.ui->name_at(x, y) == asked, asked << " named " << b.ui->name_at(x, y));
	}
	// and the other way (Screen's): a pixel on the bar is named a mark, and `locate` puts that mark within half a mark's height of it
	float top = 0.0f, foot = 0.0f, tx = 0.0f;
	REQUIRE(b.ui->locate("fill:beaker@250", tx, top));
	REQUIRE(b.ui->locate("fill:beaker@0", tx, foot));
	for (const float t : { 0.13f, 0.38f, 0.61f, 0.87f }) {
		const float py = foot + (top - foot) * t;
		const std::string named = b.ui->name_at(tx, py);
		REQUIRE_MESSAGE(named.rfind("fill:beaker@", 0) == 0, named);
		float qx = 0.0f, qy = 0.0f;
		REQUIRE(b.ui->locate(named, qx, qy));
		CHECK(std::fabs(qy - py) <= std::fabs(top - foot) / 250.0f * 0.5f + 0.01f);
	}
	// off the bar, it is no mark; and without its bar shown none is named
	float x = 0.0f, y = 0.0f;
	REQUIRE(b.ui->locate("fill:beaker@100", x, y));
	CHECK(b.ui->name_at(x - 300.0f, y).rfind("fill:", 0) != 0);
	(void)v;
}

TEST_CASE("tap stand: by the keys at a person's pace, the tap stopped by its stop says the mL the beaker holds, read before the view is made again (Stage 1582)") {
	// (the use-after-free ASan found in `stand_fill`: it read the old view's items after `act` made it again; the figure it
	// speaks is what the beaker held as the key was pressed, by the beaker's print)
	Bench b;
	b.ui->focus("square:21,16");
	b.frames(4);
	for (int k = 0; k < 6 && b.ui->focused() != "fill:beaker"; ++k) {
		b.ui->key(lab::Ui::KeyTab);
		b.frames(4);
	}
	REQUIRE(b.ui->focused() == "fill:beaker");
	for (int k = 0; k < 20; ++k) {
		b.ui->key(lab::Ui::KeyUp);
		b.frames(6); // a key a tenth of a second
	}
	b.ui->key(lab::Ui::KeyEnter);
	b.frames(45);
	REQUIRE(b.item("water_tap").cap > 0.0);
	b.ui->key(lab::Ui::KeyEnter); // stopped
	b.frames(2);
	const double held_then = b.item("beaker").held_ml() * b.item("beaker").print_scale;
	b.frames(180);
	const std::string key = "The tap stopped: ";
	const size_t at = b.said.find(key);
	REQUIRE_MESSAGE(at != std::string::npos, b.said);
	const double spoken = std::atof(b.said.c_str() + at + key.size());
	CHECK(spoken > 1.0);
	CHECK(std::fabs(spoken - held_then) <= 0.05 * held_then + 2.0);
	CHECK(b.times_said() == 0); // (the fill line is not said: it was stopped short)
}

TEST_CASE("tap stand: at a person's pace, a press on the layers' column (the second side of its bar) is taken from what lies under it and fills (an empty vessel's layers' scale is one slot, so as the mL column's; the layers' scale itself is tested on the pour's bars) (Stages 1665, 1678)") {
	Bench b(JARCOL);
	float bx = 0.0f, by = 0.0f;
	REQUIRE(b.ui->locate("item:beaker", bx, by));
	b.go(bx, by, false);
	b.frames(60);
	REQUIRE(b.shown());
	float tx = 0.0f, ty = 0.0f;
	REQUIRE(b.ui->locate("bar:tap", tx, ty)); // (the mL column's middle: 14 px in; the layers' column starts 36 px in)
	const float layers_x = tx + 24.0f; // (2 px into the layers' column)
	float jx = 0.0f, jy = 0.0f;
	REQUIRE(b.ui->locate("item:jar", jx, jy));
	REQUIRE_MESSAGE(std::fabs(jx - layers_x) < 30.0f, "the jar stands under the layers' column: its middle ", jx, ", the press ", layers_x, ", the beaker ", bx, ", the bar ", tx);
	b.go(layers_x, ty, false);
	b.frames(10);
	b.ui->pointer(layers_x, ty, true);
	b.frames(2);
	b.ui->pointer(layers_x, ty, false);
	b.go(layers_x + 300.0f, ty + 200.0f, false);
	b.frames(600);
	CHECK_MESSAGE(b.ui->selected() != "jar", "the press on the layers' column is taken, not passed to what lies under it, selected: ", b.ui->selected());
	CHECK_MESSAGE(b.item("beaker").liquid_ml > 10.0, "the press on the layers' column fills it (Stage 1678: read by the layers' column)");
}

TEST_CASE("tap stand: at a person's pace, an empty vessel pressed on the layers' column and drawn up there fills as one pressed on the mL column and drawn up as far (one slot: the two scales agree) (Stage 1678)") {
	const auto filled = [&](float column_off, float up) {
		Bench b(JARCOL);
		float bx = 0.0f, by = 0.0f;
		REQUIRE(b.ui->locate("item:beaker", bx, by));
		b.go(bx, by, false);
		b.frames(60);
		REQUIRE(b.shown());
		float tx = 0.0f, ty = 0.0f;
		REQUIRE(b.ui->locate("bar:tap", tx, ty));
		b.go(tx + column_off, ty, false);
		b.frames(10);
		b.ui->pointer(tx + column_off, ty, true);
		b.frames(2);
		b.ui->pointer(tx + column_off, ty, false);
		b.go(tx + column_off, ty - up, false);
		b.frames(600);
		return b.item("beaker").liquid_ml;
	};
	for (const float up : { 0.0f, 40.0f }) {
		const double on_ml = filled(0.0f, up), on_layers = filled(24.0f, up);
		CHECK_MESSAGE(on_ml > 1.0, "the mL column's press fills (", on_ml, " mL, drawn up ", up, ")");
		CHECK_MESSAGE(std::fabs(on_layers - on_ml) < 6.0, "the layers' column's press fills as it does, within a whole percent of the vessel and the mL column's mark snaps: ", on_layers, " against ", on_ml, " mL, drawn up ", up);
	}
}

TEST_CASE("tap stand: at a person's pace, a standing vessel's bar eases its layers' slots as the liquid appears in it, no frame changing the coloured height by 12 px (SM1, Stages 1665, 1678)") {
	Bench b(JARCOL);
	float bx = 0.0f, by = 0.0f;
	REQUIRE(b.ui->locate("item:beaker", bx, by));
	b.go(bx, by, false);
	b.frames(60);
	REQUIRE(b.shown());
	float tx = 0.0f, ty = 0.0f;
	REQUIRE(b.ui->locate("bar:tap", tx, ty));
	const auto coloured = [&]() { // (the layers' column's coloured height)
		float h = 0.0f;
		for (const lab::DrawCommand &c : b.ui->draw().commands) {
			if (c.type == lab::DrawCommand::Rect && std::fabs(c.x - (tx + 23.0f)) < 1.5f && std::fabs(c.w - 26.0f) < 0.01f && c.h > 1.5f) {
				h += c.h;
			}
		}
		return h;
	};
	b.go(tx, ty - 40.0f, false);
	b.frames(10);
	b.ui->pointer(tx, ty - 40.0f, true);
	float last = coloured(), biggest = 0.0f, most = last;
	int moving = 0;
	for (int k = 0; k < 900; ++k) {
		if (k == 2) {
			b.ui->pointer(tx, ty - 40.0f, false);
		}
		b.frames(1);
		const float now = coloured();
		if (k > 2) { // (the bar's own appearance at the press is not the slot's)
			biggest = std::max(biggest, std::fabs(now - last));
			moving += std::fabs(now - last) > 1.0f ? 1 : 0;
		}
		most = std::max(most, now);
		last = now;
	}
	CHECK_MESSAGE(b.item("beaker").liquid_ml > 10.0, "the press filled it");
	CHECK_MESSAGE(most > 20.0f, "the liquid's slot appeared: ", most);
	// (the one slot of the empty vessel's bar eases into the two: 150 px over SLOT_EASE_S, a smoothstep's peak 9.4 px a frame; at once it is 150)
	CHECK_MESSAGE(biggest < 12.0f, "no frame changes the coloured height by 12 px or more as the slot appears: ", biggest);
	CHECK_MESSAGE(moving >= 15, "it eases over frames: ", moving);
}
