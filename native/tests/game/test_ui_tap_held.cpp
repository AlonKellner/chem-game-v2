// (Stage 1398, GAME_SPEC §13 water tap: a vessel held under it; docs/TDD_1398_TAP_HELD.md) the tap track's T4 at a
// person's pace (session Screen's tests): a vessel in hand pressed over the tap goes under its nozzle over frames; its
// bar's line raised from what it holds and held still a second, the tap fills it to the line and shuts itself, said
// once; moved meanwhile, the tap shut until it is still again; let go early, it stops short and the vessel goes back to
// the hand over frames, never at once (SM1)
#include "lab/conditions.hpp"
#include "lab/hand.hpp"
#include "lab/lab.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <memory>
#include <string>

using nlohmann::json;

namespace {

struct Bench {
	std::unique_ptr<lab::Ui> ui;
	lab::hand::Point at{ 960.0f, 1000.0f };
	uint32_t nth = 0;
	lab::hand::Point last{ -1.0f, -1.0f };
	float most_jump = 0.0f; // the vessel's drawn place, the most it moved in a frame
	std::string said;
	explicit Bench(double water_g = 0.0, bool cup = false) {
		json beaker = { { "id", "beaker" }, { "kind", "vessel" }, { "glassware", "beaker" }, { "volume_ml", 250 }, { "wall", "glass" }, { "wall_g", 100 }, { "at", { 40, 16 } } };
		if (water_g > 0.0) { // (part-filled to begin with: a hold takes its scale at the first painted frame)
			beaker["contents"] = { { "water", { { "g", water_g } } } };
		}
		json items = json::array({ { { "id", "water_tap" }, { "kind", "water_tap" }, { "at", { 20, 12 } }, { "hangs", true } }, beaker });
		if (cup) {
			items.push_back({ { "id", "cup" }, { "kind", "vessel" }, { "glassware", "beaker" }, { "volume_ml", 250 }, { "wall", "glass" }, { "wall_g", 100 }, { "at", { 48, 16 } } });
		}
		const json bench = { { "format", "chem-bench/2" }, { "grid", { 56, 30 } }, { "room", { { "celsius", 20 }, { "air_mol", 1000 } } }, { "items", items } };
		std::string why;
		ui = lab::Ui::open(bench.dump(), why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		frames(10);
	}
	void frames(int n) {
		for (int k = 0; k < n; ++k) {
			ui->frame(lab::hand::FRAME_S);
			ui->draw(); // (as the game: a painted frame follows each, the scale is taken at the first)
			said += ui->take_spoken();
			float x = 0.0f, y = 0.0f;
			if (ui->locate("held:beaker", x, y)) {
				if (last.x >= 0.0f) {
					most_jump = std::max(most_jump, std::hypot(x - last.x, y - last.y));
				}
				last = { x, y };
			}
		}
	}
	void go(float x, float y, bool down) { // a person's reach, a frame at a time
		for (const lab::hand::Point &p : lab::hand::reach(at, { x, y }, { 24.0f, 0.0, nth++ })) {
			ui->pointer(p.x, p.y, down);
			frames(1);
			at = p;
		}
	}
	void press(float x, float y) {
		go(x, y, false);
		frames(8);
		ui->pointer(x, y, true);
		frames(4);
		ui->pointer(x, y, false);
		frames(8);
	}
	lab::ItemView item(const std::string &id) const {
		const lab::LabView view = ui->lab().view();
		const lab::ItemView *v = lab::item_of(view, id);
		REQUIRE_MESSAGE(v != nullptr, id);
		return *v;
	}
	lab::hand::Point where(const std::string &name) const {
		float x = 0.0f, y = 0.0f;
		REQUIRE_MESSAGE(ui->locate(name, x, y), name);
		return { x, y };
	}
	// taken in hand, carried over the tap and pressed there, held down
	void held_under() {
		const lab::hand::Point from = where("item:beaker");
		press(from.x, from.y);
		const lab::hand::Point tap = where("item:water_tap");
		go(tap.x, tap.y - 10.0f, false);
		frames(8);
		most_jump = 0.0f;
		ui->pointer(at.x, at.y, true);
		frames(30);
	}
};

} // namespace

TEST_CASE("tap held: a beaker carried to the tap and pressed over it goes under its nozzle over frames; its line raised and held still, it fills to it and the tap shuts itself, said once (Stage 1398)") {
	Bench b;
	b.held_under();
	const lab::hand::Point tap = b.where("item:water_tap"), under = b.where("held:beaker");
	CHECK(std::fabs(under.x - tap.x) < 4.0f); // (its mouth under the nozzle, at the tap's middle)
	CHECK(under.y > tap.y);
	CHECK(b.most_jump < 60.0f); // (over HAND_S, never at once: the way is ~400 px)
	float bx = 0.0f, by = 0.0f;
	CHECK(b.ui->locate("bar:tap", bx, by)); // its fill bar, told by that name (§13.18)
	CHECK_FALSE(b.ui->locate("bar:pour", bx, by));
	CHECK(bx > under.x); // (beside it, away from the pillar behind the nozzle)
	b.frames(90); // held still at the press: its line at what it holds, nothing to fill
	CHECK(b.item("water_tap").cap == 0.0);
	CHECK(b.item("beaker").liquid_ml == 0.0);
	b.go(b.at.x, b.at.y - 90.0f, true); // the line raised, held down
	b.frames(15); // (moved within its half second: not yet)
	CHECK(b.item("water_tap").cap == 0.0);
	b.frames(420);
	const double got = b.item("beaker").liquid_ml;
	CAPTURE(b.said);
	CHECK(got > 40.0);
	CHECK(got < 120.0);
	CHECK(b.item("water_tap").cap == 0.0); // (shut itself at the line)
	CHECK(b.said.find("Filled from the tap to") != std::string::npos);
	b.frames(120);
	CHECK(b.item("beaker").liquid_ml == doctest::Approx(got)); // nothing more runs, held there still
	CHECK(b.said.find("Filled from the tap") == b.said.rfind("Filled from the tap")); // (said once)
	b.ui->key(lab::Ui::KeyUp); // its line a mark up by the keys, its second again
	b.frames(420);
	CHECK(b.item("beaker").liquid_ml > got + 5.0);
	b.ui->pointer(b.at.x, b.at.y, false);
	b.frames(30);
	CHECK(b.item("water_tap").runs_into.empty());
}

TEST_CASE("tap held: moved mid-fill the tap shuts until it is still again; let go early it stops short and the beaker goes back to the hand over frames (Stage 1398, SM1)") {
	Bench b;
	b.held_under();
	b.go(b.at.x, b.at.y - 200.0f, true); // (well up its bar: some 170 mL)
	b.frames(75);
	REQUIRE(b.item("water_tap").cap > 0.0);
	b.go(b.at.x, b.at.y + 20.0f, true); // moved: shut
	b.frames(3);
	CHECK(b.item("water_tap").cap == 0.0);
	const double moved = b.item("beaker").liquid_ml;
	b.frames(45); // still again: filling on
	CHECK(b.item("water_tap").cap > 0.0);
	CHECK(b.item("beaker").liquid_ml > moved + 1.0);
	b.most_jump = 0.0f;
	b.ui->pointer(b.at.x, b.at.y, false); // let go early
	b.frames(3);
	CHECK(b.item("water_tap").cap == 0.0);
	b.frames(60);
	const double left = b.item("beaker").liquid_ml;
	CHECK(left < 160.0);
	b.frames(60);
	CHECK(b.item("beaker").liquid_ml == doctest::Approx(left));
	CHECK(b.most_jump < 60.0f); // (back to the hand over HAND_S)
	const lab::hand::Point back = b.where("held:beaker");
	CHECK(std::hypot(back.x - b.at.x, back.y - b.at.y) < 120.0f); // (in the hand again)
}

TEST_CASE("tap held: Esc mid-fill shuts the tap and puts the beaker back; taken up again it is at the hand, not the nozzle; a reset mid-fill ends it too (Stage 1398, Screen's review)") {
	Bench b;
	b.held_under();
	b.go(b.at.x, b.at.y - 200.0f, true);
	b.frames(75);
	REQUIRE(b.item("water_tap").cap > 0.0);
	b.ui->key(lab::Ui::KeyEscape); // put back where it was, mid-fill
	b.frames(3);
	CHECK(b.item("water_tap").cap == 0.0);
	float x = 0.0f, y = 0.0f;
	CHECK_FALSE(b.ui->locate("held:beaker", x, y)); // (not in hand)
	b.ui->pointer(b.at.x, b.at.y, false);
	b.frames(60);
	const double left = b.item("beaker").liquid_ml;
	b.frames(60);
	CHECK(b.item("beaker").liquid_ml == doctest::Approx(left));
	CHECK(b.item("water_tap").runs_into.empty());
	const lab::hand::Point from = b.where("item:beaker");
	b.press(from.x, from.y); // taken up again: held at the hand, not at the nozzle
	b.go(from.x + 100.0f, from.y - 50.0f, false);
	b.frames(30);
	const lab::hand::Point held = b.where("held:beaker");
	CHECK(std::hypot(held.x - b.at.x, held.y - b.at.y) < 120.0f);
	// a reset mid-fill: the hand empty, the tap of the lab opened again shut
	b.held_under();
	b.go(b.at.x, b.at.y - 100.0f, true);
	b.frames(75);
	b.ui->pointer(b.at.x, b.at.y, false);
	b.frames(2);
	// (Stage 779) reset is in the clock's menu: the hand, the beaker still in it, rests on the clock's pill first, as a
	// person's does; that ends no fill and drops nothing
	const bool held_before = b.ui->locate("held:beaker", x, y);
	const double cap_before = b.item("water_tap").cap;
	const lab::hand::Point pill = b.where("booknote:clock");
	b.go(pill.x, pill.y, false);
	b.frames(40);
	CHECK(b.ui->locate("held:beaker", x, y) == held_before);
	CHECK(b.item("water_tap").cap == doctest::Approx(cap_before));
	float rx = 0.0f, ry = 0.0f;
	REQUIRE(b.ui->locate("reset", rx, ry));
	b.press(rx, ry);
	b.frames(30);
	CHECK_FALSE(b.ui->locate("held:beaker", x, y));
	CHECK(b.item("water_tap").cap == 0.0);
}

TEST_CASE("tap held: Backspace mid-fill, the button still held, puts the beaker in the trash: the tap shut, nothing held at the nozzle (Stage 1398, Screen's review)") {
	Bench b;
	b.held_under();
	b.go(b.at.x, b.at.y - 200.0f, true);
	b.frames(75);
	REQUIRE(b.item("water_tap").cap > 0.0);
	b.ui->key(lab::Ui::KeyBackspace);
	b.frames(3);
	CHECK(b.item("water_tap").cap == 0.0);
	CHECK(b.item("beaker").place == "trash");
	float x = 0.0f, y = 0.0f;
	CHECK_FALSE(b.ui->locate("held:beaker", x, y));
	b.ui->pointer(b.at.x, b.at.y, false);
	b.frames(30);
	CHECK(b.item("water_tap").cap == 0.0);
}

TEST_CASE("tap held: at a person's pace, a part-filled beaker's line set on the layers' column fills by the layers' scale, at the bar's height and above it, not by the mL column's (Stage 1678)") {
	double got[2][2] = {};
	double first = 0.0;
	for (int c = 0; c < 2; ++c) { // (0: the mL column, 1: the layers')
		for (int h = 0; h < 2; ++h) { // (0: at the bar's height, 1: above its top)
			Bench b(80.0);
			b.held_under();
			first = b.item("beaker").liquid_ml;
			REQUIRE_MESSAGE(first > 60.0, "the part-filled beaker: ", first);
			b.frames(10);
			float bx = 0.0f, by = 0.0f;
			REQUIRE(b.ui->locate("bar:tap", bx, by));
			b.go(bx + (c == 1 ? 36.0f : 0.0f), h == 0 ? 304.0f : 200.0f, true);
			float top = 1.0e9f; // (the layers' column, drawn as the liquid rises into the air's slot: its fill's top above the first slot's, mid-fill)
			for (int k = 0; k < 600; ++k) {
				b.frames(1);
				for (const lab::DrawCommand &r : b.ui->draw().commands) {
					if (c == 1 && h == 0 && r.type == lab::DrawCommand::Rect && std::fabs(r.x - (bx + 23.0f)) < 0.6f && std::fabs(r.w - 26.0f) < 0.01f && r.h > 1.5f) {
						top = std::min(top, r.y);
					}
				}
			}
			got[c][h] = b.item("beaker").liquid_ml;
			if (c == 1 && h == 0) {
				CHECK_MESSAGE(top < 379.0f - 5.0f, "the filled liquid's top on the layers' column rose past its first slot: ", top);
			}
		}
	}
	// (the layers' scale has two slots, the liquid's and the air's, of a half each: a height in the air's is a share of what is left of the
	// beaker; the mL column's is a share of the whole)
	CHECK_MESSAGE(got[1][0] > got[0][0] + 30.0, "at the bar's height the layers' column puts the line higher than the mL column: ", got[1][0], " against ", got[0][0], " (first ", first, ")");
	CHECK_MESSAGE(got[1][1] > got[0][1] + 20.0, "above the bar's top the layers' column fills at least to the brim, the mL column's below it: ", got[1][1], " against ", got[0][1]);
}

TEST_CASE("tap held: at a person's pace, a hand's sideways pixel within a column, the button held, moves no line: the fill is the same as a hand without it (Stage 1678, review)") {
	double got[2] = {};
	for (int shake = 0; shake < 2; ++shake) {
		Bench b;
		b.held_under();
		b.frames(10);
		float bx = 0.0f, by = 0.0f;
		REQUIRE(b.ui->locate("bar:tap", bx, by));
		b.go(bx, b.at.y - 90.0f, true);
		for (int k = 0; k < 400; ++k) {
			if (shake == 1) {
				b.ui->pointer(b.at.x + static_cast<float>(k % 2), b.at.y, true); // (one pixel to and fro, within the mL column)
			}
			b.frames(1);
		}
		got[shake] = b.item("beaker").liquid_ml;
	}
	REQUIRE_MESSAGE(got[0] > 20.0, "the fill: ", got[0]);
	CHECK_MESSAGE(std::fabs(got[1] - got[0]) < 3.0, "a pixel's shake fills the same: ", got[1], " against ", got[0]);
}

TEST_CASE("tap held: the fill bar's words stand on the mL side, its target told in mL after the fill, never as a share of a layer (Stage 1685: the pour bars' side is the pour pair's own)") {
	Bench b;
	b.held_under();
	b.go(b.at.x, b.at.y - 90.0f, true); // the line raised, held down
	b.frames(10);
	const lab::DrawList &d = b.ui->draw();
	bool ml = false, share = false;
	for (const lab::DrawCommand &c : d.commands) {
		if (c.type == lab::DrawCommand::Text && c.first >= 0 && static_cast<size_t>(c.first) < d.text.size()) {
			const std::string w(d.text.c_str() + c.first);
			ml = ml || w.find(" mL after") != std::string::npos;
			share = share || w.find("of the layer") != std::string::npos;
		}
	}
	CHECK_MESSAGE(ml, "the tap's fill bar words its target in mL after the fill");
	CHECK_MESSAGE(!share, "and never as a share of a layer");
}

// (review of 041e9fc22, blocker; Judge's request) a tap's fill press begins the bar's press as a pour's does: a hand's 1-3 px tremor at the press chooses
// nothing, and a real move past SNAP_PX sets the line; also straight after a pour begun at another height, where a stale press height would show
TEST_CASE("tap held: at a person's pace, a hand's 1 to 3 px tremor at the press chooses no line, a real move does, also after a pour at another height (Stage 1745)") {
	for (const bool after_pour : { false, true }) {
		for (const float tremor : { 1.0f, 3.0f }) {
			CAPTURE(after_pour);
			CAPTURE(tremor);
			Bench b(100.0, after_pour);
			if (after_pour) {
				const lab::hand::Point from = b.where("item:beaker");
				b.press(from.x, from.y); // in hand
				const lab::hand::Point cup = b.where("item:cup");
				b.go(cup.x, cup.y - 40.0f, false);
				b.frames(8);
				b.ui->pointer(b.at.x, b.at.y, true); // a pour begun, its bar at this height
				b.frames(20);
				b.ui->pointer(b.at.x, b.at.y, false); // let go: the pour ends, the vessel stays in hand
				b.frames(30);
			}
			if (!after_pour) {
				b.held_under();
			} else {
				const lab::hand::Point tap = b.where("item:water_tap");
				b.go(tap.x, tap.y - 10.0f, false);
				b.frames(8);
				b.ui->pointer(b.at.x, b.at.y, true);
				b.frames(30);
			}
			float bx = 0.0f, by = 0.0f;
			REQUIRE(b.ui->locate("bar:tap", bx, by));
			const double before = b.item("beaker").liquid_ml;
			b.ui->pointer(b.at.x, b.at.y - tremor, true); // (up: an armed line would rise and fill)
			b.frames(400);
			CHECK_MESSAGE(b.item("beaker").liquid_ml == doctest::Approx(before), "after_pour ", after_pour, " tremor ", tremor, " px: nothing is chosen: ", b.item("beaker").liquid_ml, " against ", before);
			b.go(b.at.x, b.at.y - 90.0f, true);
			b.frames(420);
			CHECK_MESSAGE(b.item("beaker").liquid_ml > before + 5.0, "a real move sets the line: ", b.item("beaker").liquid_ml);
		}
	}
}
