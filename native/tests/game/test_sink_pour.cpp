// (Stage 1844, GAME_SPEC §13 water tap: its sink; docs/TDD_1844_SINK_IN_HAND.md) the user, 2026-12-27: "Holding over the
// sink should trigger a pour interaction where the held object is pouring, holding over the tap itself should trigger a
// pour interaction where the held object is the target."
#include <doctest/doctest.h>

#include "lab/hand.hpp"
#include "lab/lab.hpp"
#include "lab/ui.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <memory>
#include <string>

using nlohmann::json;

namespace {

std::string bench(double salt_g = 0.0) {
	json contents = { { "water", { { "g", 150 } } } };
	if (salt_g > 0.0) {
		contents["sodium_chloride"] = { { "g", salt_g } };
	}
	return json{ { "format", "chem-bench/2" }, { "grid", { 56, 30 } }, { "room", { { "celsius", 20 }, { "air_mol", 1000 } } },
		{ "items", { { { "id", "water_tap" }, { "kind", "water_tap" }, { "at", { 20, 12 } }, { "hangs", true } }, { { "id", "beaker" }, { "kind", "vessel" }, { "glassware", "beaker" }, { "volume_ml", 250 }, { "wall", "glass" }, { "wall_g", 100 }, { "at", { 40, 16 } }, { "contents", contents } } } } }
			.dump();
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
