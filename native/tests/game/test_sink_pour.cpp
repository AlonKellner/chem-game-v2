// (Stage 1844, GAME_SPEC §13 water tap: its sink; docs/TDD_1844_SINK_IN_HAND.md) the user, 2026-12-27: "Holding over the
// sink should trigger a pour interaction where the held object is pouring, holding over the tap itself should trigger a
// pour interaction where the held object is the target."
#include <doctest/doctest.h>

#include "lab/hand.hpp"
#include "lab/lab.hpp"
#include "lab/play.hpp"
#include "lab/ui.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <memory>
#include <string>

using nlohmann::json;

namespace {

// (Stage 1930) a second vessel beside the sink, empty, to pour into first
std::string bench_of_two();

std::string bench(double salt_g = 0.0) {
	json contents = { { "water", { { "g", 150 } } } };
	if (salt_g > 0.0) {
		contents["sodium_chloride"] = { { "g", salt_g } };
	}
	return json{ { "format", "chem-bench/2" }, { "grid", { 56, 30 } }, { "room", { { "celsius", 20 }, { "air_mol", 1000 } } },
		{ "items", { { { "id", "water_tap" }, { "kind", "water_tap" }, { "at", { 20, 12 } }, { "hangs", true } }, { { "id", "beaker" }, { "kind", "vessel" }, { "glassware", "beaker" }, { "volume_ml", 250 }, { "wall", "glass" }, { "wall_g", 100 }, { "at", { 40, 16 } }, { "contents", contents } } } } }
			.dump();
}

std::string bench_of_two() {
	json b = json::parse(bench());
	b["items"].push_back({ { "id", "other" }, { "kind", "vessel" }, { "glassware", "beaker" }, { "volume_ml", 250 }, { "wall", "glass" }, { "wall_g", 100 }, { "at", { 29, 16 } }, { "contents", json::object() } });
	return b.dump();
}

lab::ItemView item(const lab::Lab &l, const std::string &id) {
	for (const lab::ItemView &v : l.view().items) {
		if (v.id == id) {
			return v;
		}
	}
	FAIL("no item " << id);
	return lab::ItemView{};
}

double floor_ml(const lab::Lab &l) {
	double ml = 0.0;
	for (const lab::LabView::PuddleView &p : l.view().puddles) {
		ml += p.made.liquid_ml;
	}
	return ml;
}

double gone_ml(const lab::Lab &l) { return item(l, "water_tap").sink_ml + item(l, "water_tap").drained_ml; }

void must(lab::Lab &l, const std::string &command) {
	std::string why;
	REQUIRE_MESSAGE(l.command(command, why), command << ": " << why);
	REQUIRE_FALSE(l.failed());
}

struct Hand {
	std::unique_ptr<lab::Ui> ui;
	float x = 960.0f, y = 1000.0f;
	float last_x = -1.0f, last_y = -1.0f, most_jump = 0.0f;
	std::string said;
	explicit Hand(const std::string &b) {
		std::string why;
		ui = lab::Ui::open(b, why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		frames(10);
	}
	void frames(int n) {
		for (int k = 0; k < n; ++k) {
			ui->frame(lab::hand::FRAME_S);
			ui->draw();
			said += ui->take_spoken();
			float ax = 0.0f, ay = 0.0f;
			if (ui->locate("held:beaker", ax, ay)) {
				most_jump = last_x >= 0.0f ? std::max(most_jump, std::hypot(ax - last_x, ay - last_y)) : most_jump;
				last_x = ax;
				last_y = ay;
			}
		}
	}
	void glide(float tx, float ty, bool down, int n = 30) {
		const float fx = x, fy = y;
		for (int k = 1; k <= n; ++k) {
			x = fx + (tx - fx) * static_cast<float>(k) / static_cast<float>(n);
			y = fy + (ty - fy) * static_cast<float>(k) / static_cast<float>(n);
			ui->pointer(x, y, down);
			frames(1);
		}
	}
	void press(int n) {
		ui->pointer(x, y, true);
		frames(n);
	}
	void release(int n) {
		ui->pointer(x, y, false);
		frames(n);
	}
	void take_to_sink() { // picked up by a click, carried to half way between what hangs and the sink
		float bx = 0.0f, by = 0.0f, tx = 0.0f, ty = 0.0f, sx = 0.0f, sy = 0.0f;
		REQUIRE(ui->locate("item:beaker", bx, by));
		REQUIRE(ui->locate("item:water_tap", tx, ty));
		REQUIRE(ui->locate("square:22,20", sx, sy));
		glide(bx, by, false);
		press(3);
		release(3);
		glide(tx, sy, false);
		frames(20);
	}
	lab::ItemView of(const std::string &id) const { return item(ui->lab(), id); }
};

} // namespace

TEST_CASE("sink: a vessel held over a tap's sink pours into it, salt and water, and what it lost is in the sink and down its drain, none on the floor (Stage 1844)") {
	std::string why;
	auto l = lab::Lab::open(bench(20.0), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	must(*l, R"({"do": "wait", "seconds": 120})");
	const double was = item(*l, "beaker").liquid_ml, gone_was = gone_ml(*l);
	must(*l, R"({"do": "hold", "item": "beaker", "over": "water_tap"})");
	must(*l, R"({"do": "pour", "from": "beaker", "rate": 0.9})");
	must(*l, R"({"do": "wait", "seconds": 6})");
	const double left = item(*l, "beaker").liquid_ml;
	MESSAGE(was << " mL, " << left << " left, " << gone_ml(*l) - gone_was << " gone down the sink");
	CHECK(left < was - 50.0);
	CHECK(gone_ml(*l) - gone_was == doctest::Approx(was - left).epsilon(0.05));
	CHECK(floor_ml(*l) < 0.01);
	// saved as it pours, it goes on as the one not saved
	auto again = lab::Lab::load(l->save(), why);
	REQUIRE_MESSAGE(again != nullptr, why);
	must(*l, R"({"do": "wait", "seconds": 1})");
	must(*again, R"({"do": "wait", "seconds": 1})");
	CHECK(again->digest() == l->digest());
	must(*l, R"({"do": "unpour", "item": "beaker"})");
	must(*l, R"({"do": "wait", "seconds": 5})");
	CHECK(floor_ml(*l) < 0.01);
}

TEST_CASE("sink: a scripted amount goes into it, and a tap with nothing to pour into is refused upside down (Stage 1844)") {
	std::string why;
	auto l = lab::Lab::open(bench(), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	must(*l, R"({"do": "wait", "seconds": 1})");
	const double was = item(*l, "beaker").liquid_ml;
	CHECK_FALSE(l->command(R"({"do": "invert", "item": "beaker", "over": "water_tap"})", why));
	must(*l, R"({"do": "pour", "from": "beaker", "to": "water_tap", "ml": 50})");
	CHECK(item(*l, "beaker").liquid_ml == doctest::Approx(was - 50.0).epsilon(0.02));
	CHECK(gone_ml(*l) == doctest::Approx(50.0).epsilon(0.05));
}

TEST_CASE("sink: at a person's pace, a beaker held over the sink with the button pours into it to its bar's line, comes back to the hand, and nothing jumps (Stage 1844)") {
	Hand h(bench());
	h.take_to_sink();
	REQUIRE(h.of("beaker").in_hand);
	const double was = h.of("beaker").liquid_ml;
	h.press(25);
	float bx = 0.0f, by = 0.0f;
	CHECK(h.ui->locate("bar:pour", bx, by));
	h.glide(h.x, h.y + 90.0f, true);
	h.press(600);
	const double left = h.of("beaker").liquid_ml;
	h.release(120);
	MESSAGE(was << " mL, " << left << " left; the most it moved in a frame " << h.most_jump << " px; said: " << h.said);
	CHECK(left < was - 20.0);
	CHECK(gone_ml(h.ui->lab()) == doctest::Approx(was - h.of("beaker").liquid_ml).epsilon(0.05));
	CHECK(floor_ml(h.ui->lab()) < 0.01);
	CHECK(h.said.find("poured into the sink") != std::string::npos);
	CHECK(h.of("beaker").in_hand);
	CHECK(h.most_jump < 60.0f); // (Stage 1398's own bound, a hand's way)
}

TEST_CASE("sink: a click there stands the beaker under the tap, as it did, and poured from it is nothing (Stage 1844)") {
	Hand h(bench());
	h.take_to_sink();
	const double was = h.of("beaker").liquid_ml;
	h.press(6);
	h.release(120);
	CHECK_FALSE(h.of("beaker").in_hand);
	CHECK(h.of("beaker").place == "bench");
	CHECK(h.of("beaker").col < 30);
	CHECK(h.of("water_tap").runs_into == "beaker");
	CHECK(h.of("beaker").liquid_ml == doctest::Approx(was).epsilon(0.001));
	CHECK(gone_ml(h.ui->lab()) < 0.01);
}

TEST_CASE("sink: let go over a beaker and pressed again over the sink while the glass is still on its way back, it pours into the sink, never on into the beaker it left (Stage 1930)") {
	Hand h(bench_of_two());
	float bx = 0.0f, by = 0.0f, ox = 0.0f, oy = 0.0f, tx = 0.0f, ty = 0.0f, sx = 0.0f, sy = 0.0f;
	REQUIRE(h.ui->locate("item:beaker", bx, by));
	REQUIRE(h.ui->locate("item:other", ox, oy));
	REQUIRE(h.ui->locate("item:water_tap", tx, ty));
	REQUIRE(h.ui->locate("square:22,20", sx, sy));
	h.glide(bx, by, false);
	h.press(3);
	h.release(3);
	h.glide(ox, oy, false);
	h.frames(20);
	h.press(40);
	h.glide(h.x, h.y + 60.0f, true);
	while (h.of("other").liquid_ml < 20.0 && h.of("beaker").liquid_ml > 100.0) {
		h.press(1);
	}
	h.release(1);
	h.glide(tx, sy, false, 12); // (a fifth of a second: a quick hand, the glass not back yet)
	REQUIRE(h.ui->lab().view().items.size() > 0);
	h.press(30);
	const double other = h.of("other").liquid_ml, sunk = gone_ml(h.ui->lab());
	h.press(300);
	const double other_after = h.of("other").liquid_ml, sunk_after = gone_ml(h.ui->lab());
	h.release(120);
	MESSAGE("the other beaker " << other << " mL, then " << other_after << "; the sink " << sunk << " mL, then " << sunk_after << "; the most it moved in a frame " << h.most_jump);
	CHECK(other > 5.0);
	CHECK(other_after < other + 2.0); // (what was in the air as the press came)
	CHECK(sunk_after > sunk + 10.0);
	CHECK(floor_ml(h.ui->lab()) < 0.01);
	CHECK(h.most_jump < 60.0f);
}

TEST_CASE("sink: by keys, the menu key over the sink with a beaker in the hand holds the usual pour there, the arrows its line, Enter lets go; no panel (Stage 1930; the user, 2027-01-02)") {
	Hand h(bench());
	h.ui->focus("square:41,18");
	h.frames(4);
	REQUIRE(h.ui->focus_means() == "item:beaker");
	h.ui->key(lab::Ui::KeyEnter);
	h.frames(10);
	h.ui->focus("square:22,20");
	h.frames(10);
	const double was = h.of("beaker").liquid_ml;
	h.ui->key(lab::Ui::KeyMenu);
	h.frames(4);
	float x = 0.0f, y = 0.0f;
	CHECK_FALSE(h.ui->locate("panel:pour", x, y));
	CHECK(h.ui->locate("bar:pour", x, y));
	h.ui->key(lab::Ui::KeyUp); // (its first mark over nothing)
	h.frames(700);
	const double left = h.of("beaker").liquid_ml;
	MESSAGE(was << " mL, " << left << " left at its line; " << gone_ml(h.ui->lab()) << " in the sink");
	CHECK(left > 5.0);
	CHECK(left < was - 5.0);
	CHECK(gone_ml(h.ui->lab()) == doctest::Approx(was - left).epsilon(0.05));
	h.ui->key(lab::Ui::KeyEnter);
	h.frames(120);
	CHECK_FALSE(h.ui->locate("bar:pour", x, y));
	CHECK(h.of("beaker").in_hand);
	CHECK(h.of("beaker").liquid_ml == doctest::Approx(left).epsilon(0.02));
	CHECK(floor_ml(h.ui->lab()) < 0.01);
}

TEST_CASE("sink: the right button held over it pours by the same bars, and opens no panel (Stage 1930; the user, 2027-01-02)") {
	Hand h(bench());
	h.take_to_sink();
	const double was = h.of("beaker").liquid_ml;
	float x = 0.0f, y = 0.0f;
	h.ui->pointer(h.x, h.y, true, lab::Ui::ModRight);
	h.press(25);
	CHECK(h.ui->locate("bar:pour", x, y));
	CHECK_FALSE(h.ui->locate("panel:pour", x, y));
	h.press(600);
	h.release(120);
	CHECK(h.of("beaker").liquid_ml < was - 20.0);
	CHECK(h.of("beaker").in_hand);
	CHECK(floor_ml(h.ui->lab()) < 0.01);
	CHECK(h.most_jump < 60.0f);
}

TEST_CASE("sink: rested over it, the faint pair of bars stands as over a vessel, and a press on it pours to that height (Stage 1930; the user, 2027-01-02)") {
	Hand h(bench());
	h.take_to_sink();
	h.release(60); // (at rest over it)
	float l = 0.0f, top = 0.0f, r = 0.0f, foot = 0.0f, none = 0.0f;
	REQUIRE(h.ui->locate("panel:pair:tl", l, top));
	REQUIRE(h.ui->locate("panel:pair:br", r, foot));
	REQUIRE(foot > top + 50.0f);
	const float x = 0.5f * (l + r), y = foot - 0.2f * (foot - top); // (under its liquid's level, 150 mL of the bar's 300)
	CHECK_FALSE(h.ui->locate("panel:cancel", none, none));
	const double was = h.of("beaker").liquid_ml;
	h.glide(x, y, false);
	h.press(600); // (a fifth up the bar: some stays)
	const double left = h.of("beaker").liquid_ml;
	h.release(120);
	MESSAGE(was << " mL, " << left << " left");
	CHECK(left < was - 5.0);
	CHECK(left > 20.0);
	CHECK(gone_ml(h.ui->lab()) == doctest::Approx(was - h.of("beaker").liquid_ml).epsilon(0.05));
	CHECK(h.most_jump < 60.0f);
}

TEST_CASE("sink: a tap put down with the clock standing takes a pour at once (Stage 1930)") {
	std::string why;
	auto l = lab::Lab::open(bench(), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	CHECK_MESSAGE(l->command(R"({"do": "hold", "item": "beaker", "over": "water_tap"})", why), why);
}

TEST_CASE("sink: the bar's line is kept: dragged up to a quarter of the bar, what is under the line stays in the beaker (Stage 1930)") {
	Hand h(bench());
	h.take_to_sink();
	const double was = h.of("beaker").liquid_ml;
	const float foot = h.y; // (the bar's foot stands at the press)
	h.press(25);
	float bx = 0.0f, by = 0.0f;
	REQUIRE(h.ui->locate("bar:pour", bx, by));
	REQUIRE(by < foot - 20.0f);
	h.glide(h.x, foot - 0.5f * (foot - by), true);
	h.press(600);
	const double left = h.of("beaker").liquid_ml;
	h.press(300);
	MESSAGE(was << " mL, " << left << " left, then " << h.of("beaker").liquid_ml);
	CHECK(left > 30.0);
	CHECK(left < was - 30.0);
	CHECK(h.of("beaker").liquid_ml == doctest::Approx(left).epsilon(0.01)); // (held on, no more goes)
	h.release(120);
	CHECK(h.of("beaker").liquid_ml == doctest::Approx(left).epsilon(0.02));
}

TEST_CASE("sink: an empty beaker held there pours nothing: it is stood under the tap (Stage 1930)") {
	json b = json::parse(bench());
	b["items"][1]["contents"] = json::object();
	Hand h(b.dump());
	h.take_to_sink();
	h.press(60);
	float x = 0.0f, y = 0.0f;
	CHECK_FALSE(h.ui->locate("bar:pour", x, y));
	h.release(120);
	CHECK_FALSE(h.of("beaker").in_hand);
	CHECK(h.of("water_tap").runs_into == "beaker");
}

TEST_CASE("sink: a beaker taken straight from Storage is poured into it (Stage 1930)") {
	Hand h(bench());
	float bx = 0.0f, by = 0.0f, tx = 0.0f, ty = 0.0f, sx = 0.0f, sy = 0.0f;
	REQUIRE(h.ui->locate("item:water_tap", tx, ty));
	REQUIRE(h.ui->locate("square:22,20", sx, sy));
	must(h.ui->lab(), R"({"do": "stow", "item": "beaker"})");
	h.frames(30);
	REQUIRE(h.of("beaker").place == "outbox");
	REQUIRE(lab::bring_into_sight(*h.ui, "item:beaker"));
	REQUIRE(h.ui->locate("item:beaker", bx, by));
	h.x = bx;
	h.y = by;
	h.press(3);
	h.release(3);
	h.glide(960.0f, sy - 200.0f, false); // (off the panel, which shuts: it stood over this sink)
	h.frames(60);
	REQUIRE(h.ui->name_at(tx, sy) != "outbox");
	h.glide(tx, sy, false);
	h.frames(40);
	h.press(25);
	h.glide(h.x, h.y + 90.0f, true);
	h.press(300);
	const double sunk = gone_ml(h.ui->lab());
	h.release(120);
	CHECK(sunk > 20.0);
	CHECK(floor_ml(h.ui->lab()) < 0.01);
}

TEST_CASE("sink: what the notices say of a pour into it names the sink, not the tap (Stage 1930)") {
	std::string why;
	auto l = lab::Lab::open(bench(), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	must(*l, R"({"do": "wait", "seconds": 1})");
	must(*l, R"({"do": "pour", "from": "beaker", "to": "water_tap", "ml": 50})");
	must(*l, R"({"do": "hold", "item": "beaker", "over": "water_tap"})");
	must(*l, R"({"do": "pour", "from": "beaker", "rate": 1})");
	must(*l, R"({"do": "wait", "seconds": 60})");
	bool named = false;
	for (const lab::Notice &n : l->view().notices) {
		MESSAGE(n.says);
		CHECK_MESSAGE(n.says.find("into water_tap") == std::string::npos, n.says);
		named = named || n.says.find("into the sink") != std::string::npos;
	}
	CHECK(named);
}

TEST_CASE("sink: a mouse at rest, told of every frame, does not let go of the pour the keys hold; moved, it does (Stage 1930)") {
	for (const float moved : { 0.0f, 3.0f, 60.0f }) {
		Hand h(bench());
		const auto rest = [&](float dx, int n) {
			for (int k = 0; k < n; ++k) {
				h.ui->pointer(900.0f + dx, 1000.0f, false);
				h.frames(1);
			}
		};
		rest(0.0f, 4);
		h.ui->focus("square:41,18");
		rest(0.0f, 4);
		h.ui->key(lab::Ui::KeyEnter);
		rest(0.0f, 10);
		h.ui->focus("square:22,20");
		rest(0.0f, 10);
		h.ui->key(lab::Ui::KeyMenu);
		rest(0.0f, 10);
		float x = 0.0f, y = 0.0f;
		CHECK(h.ui->locate("bar:pour", x, y));
		rest(moved, 90);
		const auto takers = h.ui->escape_takers();
		const auto held = std::find_if(takers.begin(), takers.end(), [](const auto &t) { return t.first == "pour held by keys"; });
		REQUIRE(held != takers.end());
		CHECK_MESSAGE(held->second == (moved < 4.0f), moved << " px");
	}
}
