// (Stage 1882, GAME_SPEC §13.5 "A sorting goal"; the review after landing, F31) "start again" over a failed rectangle begins the bench
// again at once: where a panel lies over it, a press is the panel's and the bench stands.
#include "lab/a11y.hpp"
#include "lab/lab.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace {

const std::string BENCH = "data/puzzles/hold_salt.json";

void must(lab::Lab &l, const nlohmann::json &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c.dump(), why), c.dump() << ": " << why);
}
lab::ItemView item(const lab::Lab &l, const std::string &id) {
	for (const lab::ItemView &v : l.view().items) {
		if (v.id == id) {
			return v;
		}
	}
	FAIL("no " << id);
	return {};
}
lab::Goal goal(const lab::Lab &l, const std::string &id) {
	for (const lab::Goal &g : l.view().goals) {
		if (g.id == id) {
			return g;
		}
	}
	FAIL("no goal " << id);
	return {};
}
// `cup` stood in the rectangle's place `n`, from its left
void put(lab::Lab &l, const std::string &cup, const std::string &place, int n) {
	const lab::ItemView c = item(l, cup), r = item(l, place);
	must(l, { { "do", "move" }, { "items", { cup } }, { "by", { r.col + 1 + 4 * n - c.col, r.row + 1 - c.row } } });
	must(l, { { "do", "wait" }, { "seconds", 0.5 } }); // (the lab looks each quarter of a second)
}

std::map<std::string, std::string> told(lab::Ui &ui) {
	std::map<std::string, std::string> out;
	for (const lab::a11y::Element &e : ui.elements()) {
		out[e.name] = e.value;
	}
	return out;
}

} // namespace

TEST_CASE("start again: with the notebook open over it, a click there is the notebook's and the bench stands; not told there either; the notebook closed, the button is back and works (Stage 1882)") {
	std::string why;
	auto ui = lab::Ui::open(pupil::read(BENCH), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	float px = 960.0f, py = 540.0f;
	const auto frames = [&](int n) {
		for (int f = 0; f < n; ++f) {
			ui->frame(1.0 / 60.0);
			ui->draw();
		}
	};
	const auto walk = [&](float x, float y) { // in half a second
		const float x0 = px, y0 = py;
		for (int f = 1; f <= 30; ++f) {
			px = x0 + (x - x0) * static_cast<float>(f) / 30.0f;
			py = y0 + (y - y0) * static_cast<float>(f) / 30.0f;
			ui->pointer(px, py, false);
			frames(1);
		}
	};
	const auto click = [&](float x, float y) { // walked to, and pressed
		walk(x, y);
		ui->pointer(px, py, true);
		frames(1);
		ui->pointer(px, py, false);
		frames(40);
	};
	const auto notebook = [&] { // (its button is in the clock's menu: the hand rests on the clock first), and the hand gone from there after
		float cx = 0.0f, cy = 0.0f;
		REQUIRE(ui->locate("booknote:clock", cx, cy));
		walk(cx, cy);
		frames(40);
		REQUIRE(ui->locate("notebook", cx, cy));
		click(cx, cy);
		walk(300.0f, 500.0f);
		frames(60);
	};
	ui->whole_view();
	frames(30);
	put(ui->lab(), "cup_1", "place_water", 0);
	put(ui->lab(), "cup_2", "place_water", 1);
	put(ui->lab(), "cup_4", "place_water", 2);
	frames(60);
	REQUIRE(goal(ui->lab(), "water").lost);
	float x = 0.0f, y = 0.0f, nx = 0.0f, ny = 0.0f;
	REQUIRE(ui->locate("sorted:again", x, y));
	CHECK(told(*ui).count("sorted:again") == 1);
	notebook();
	CHECK_FALSE(ui->locate("sorted:again", nx, ny)); // (the notebook lies over it)
	CHECK(told(*ui).count("sorted:again") == 0);
	click(x, y);
	CHECK(goal(ui->lab(), "water").lost); // (the bench stands as it was)
	CHECK(goal(ui->lab(), "water").sort.in.size() == 3);
	notebook();
	REQUIRE(ui->locate("sorted:again", x, y));
	click(x, y);
	CHECK_FALSE(goal(ui->lab(), "water").lost);
	CHECK(goal(ui->lab(), "water").sort.standing.empty());
}
