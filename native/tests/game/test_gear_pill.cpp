// (Stage 1570, GAME_SPEC §13.24 "The person's pill"; the user's q1664 A) the person's four bars, each beside the gear
// that guards it (goggles and eyes, the lab coat and body, gloves and hands, the gas mask and lungs): a click wears a
// piece or takes it off, worn solid with a tick, not worn its outline, a piece the bench has not put out greyed; the
// room's air in a pill apart. Played at a person's pace: the pointer walks to each piece, frame by frame.
#include "lab/lab.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace {

std::string bench(const std::string &gear) {
	return R"({"format": "chem-bench/2", "grid": [28, 15], )" + gear + R"("room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "cup", "at": [4, 6], "kind": "vessel", "volume_ml": 50, "wall": "glass", "wall_g": 20, "loss": 0.3, "contents": {"water": {"g": 20}}}]})";
}

std::optional<lab::a11y::Element> element(lab::Ui &ui, const std::string &name) {
	for (const lab::a11y::Element &e : ui.elements()) {
		if (e.name == name) {
			return e;
		}
	}
	return std::nullopt;
}

bool worn(lab::Ui &ui, const std::string &piece) {
	const std::vector<std::string> &w = ui.lab().view().worn;
	return std::find(w.begin(), w.end(), piece) != w.end();
}

// the pointer walked to a place at a person's pace (about 0.4 s, a frame at a time), then a click there
struct Hand {
	lab::Ui &ui;
	float x = 960.0f, y = 540.0f;
	void walk(float tx, float ty) {
		for (int f = 1; f <= 24; ++f) {
			const float t = static_cast<float>(f) / 24.0f;
			ui.pointer(x + (tx - x) * t, y + (ty - y) * t, false, 0);
			ui.frame(1.0 / 60.0);
		}
		x = tx;
		y = ty;
	}
	void reach(const std::string &name) {
		float tx = 0, ty = 0;
		REQUIRE_MESSAGE(ui.locate(name, tx, ty), name);
		walk(tx, ty);
	}
	void press(double dt = 1.0 / 60.0) { // a click where the hand is (dt 0: the lab's clock stands)
		ui.pointer(x, y, true, 0);
		ui.frame(dt);
		ui.pointer(x, y, false, 0);
		ui.frame(dt);
	}
	void click(const std::string &name) {
		reach(name);
		press();
	}
};

} // namespace

TEST_CASE("gear pill: a click on a piece wears it, a second takes it off, at a person's pace; the tree says each piece and whether it is worn, each bar whose it is (Stage 1570)") {
	std::string why;
	auto ui = lab::Ui::open(bench(R"("gear": ["goggles", "lab_coat", "gloves", "gas_mask"], )"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->frame(1.0 / 60.0);
	Hand hand{ *ui };
	for (const char *piece : { "goggles", "lab_coat", "gloves", "gas_mask" }) {
		CAPTURE(piece);
		const std::string name = std::string("gear:") + piece;
		REQUIRE(element(*ui, name).has_value());
		CHECK(element(*ui, name)->value == "not worn");
		CHECK_FALSE(worn(*ui, piece));
		hand.click(name);
		CHECK(worn(*ui, piece));
		CHECK(element(*ui, name)->value == "worn");
	}
	hand.click("gear:goggles");
	CHECK_FALSE(worn(*ui, "goggles"));
	CHECK(worn(*ui, "gas_mask"));
	// the four bars and the room's, each told whose it is
	for (const auto &[name, said] : std::vector<std::pair<std::string, std::string>>{ { "safety:eyes", "your eyes' health" }, { "safety:body", "your body's health" },
				 { "safety:hands", "your hands' health" }, { "safety:lungs", "your lungs' health" }, { "safety:room", "the room's air" } }) {
		CAPTURE(name);
		REQUIRE(element(*ui, name).has_value());
		CHECK(element(*ui, name)->label == said);
		CHECK(element(*ui, name)->value.find("100 %") == 0);
	}
}

TEST_CASE("gear pill: a piece this bench has not put out is greyed and a click on it changes nothing; a bench with none puts out none (Stage 1570)") {
	std::string why;
	auto ui = lab::Ui::open(bench(R"("gear": ["gas_mask"], )"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->frame(1.0 / 60.0);
	Hand hand{ *ui };
	CHECK(element(*ui, "gear:goggles")->value == "not on this bench");
	hand.reach("gear:goggles");
	const std::string stood = ui->lab().digest();
	hand.press(0.0);
	CHECK(ui->lab().view().worn.empty());
	CHECK(ui->lab().digest() == stood);
	hand.click("gear:gas_mask");
	CHECK(worn(*ui, "gas_mask"));
	auto none = lab::Ui::open(bench(""), why);
	REQUIRE_MESSAGE(none != nullptr, why);
	none->frame(1.0 / 60.0);
	for (const char *piece : { "goggles", "lab_coat", "gloves", "gas_mask" }) {
		CHECK(element(*none, std::string("gear:") + piece)->value == "not on this bench");
	}
}

TEST_CASE("gear pill: the pills stand clear of each other and of the clock's, every piece and bar inside its own (Stage 1570)") {
	std::string why;
	auto ui = lab::Ui::open(bench(R"("gear": ["goggles"], )"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->frame(1.0 / 60.0);
	std::vector<lab::a11y::Element> placed;
	for (const char *name : { "gear:goggles", "gear:lab_coat", "gear:gloves", "gear:gas_mask", "safety:eyes", "safety:body", "safety:hands", "safety:lungs", "safety:room" }) {
		const std::optional<lab::a11y::Element> e = element(*ui, name);
		REQUIRE_MESSAGE(e.has_value(), name);
		CHECK(e->y >= 10.0f);
		CHECK(e->y + e->h <= 62.0f);
		placed.push_back(*e);
	}
	for (size_t a = 0; a < placed.size(); ++a) { // nothing overlaps another
		for (size_t b = a + 1; b < placed.size(); ++b) {
			const lab::a11y::Element &p = placed[a], &q = placed[b];
			CAPTURE(p.name);
			CAPTURE(q.name);
			CHECK((p.x + p.w <= q.x || q.x + q.w <= p.x || p.y + p.h <= q.y || q.y + q.h <= p.y));
		}
	}
	float cx = 0, cy = 0;
	REQUIRE(ui->locate("clock", cx, cy)); // (its pill's middle; the pill is 220 px wide: its left edge 110 px before)
	CHECK(cx - 110.0f >= element(*ui, "safety:lungs")->x + element(*ui, "safety:lungs")->w); // (the person's pills end left of the clock's)
}
