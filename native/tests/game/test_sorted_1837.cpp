// (Stage 1837, GAME_SPEC §13.5 "A sorting goal"; the user, 2027-01-01T21:13Z: "I placed 3 in each goal rectangles, but they didn't fail and point
// me to my mistakes") three that stand in a rectangle are always judged: by their middles, and whatever they still hold.
#include "lab/a11y.hpp"
#include "lab/conditions.hpp"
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
std::unique_ptr<lab::Lab> bench() {
	std::string why;
	auto l = lab::Lab::open(pupil::read(BENCH), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l;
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

TEST_CASE("sorting goal: three cups are judged though one has too little left: it is wrong for that, said apart from one that does not belong, and a save keeps it so (Stage 1837)") {
	const auto after = [](const std::vector<std::string> &cups, const std::vector<std::pair<std::string, double>> &poured) {
		auto l = bench();
		for (const auto &[cup, ml] : poured) {
			must(*l, { { "do", "pour" }, { "from", cup }, { "to", "dish" }, { "ml", ml } });
		}
		for (size_t k = 0; k < cups.size(); ++k) {
			put(*l, cups[k], "place_salt", static_cast<int>(k));
		}
		return l;
	};
	auto l = after({ "cup_1", "cup_3", "cup_5" }, { { "cup_5", 26 } }); // the right three, one over half gone
	lab::Goal g = goal(*l, "salt");
	CHECK(g.lost);
	CHECK_FALSE(g.met);
	CHECK(g.lost_says == "2 of these belong here, 1 has too little left. Start the puzzle again.");
	CHECK(g.sort.few == std::vector<std::string>{ "cup_5" });
	CHECK_FALSE(g.sort.fits("cup_5"));
	CHECK(g.sort.fits("cup_1"));
	std::string why;
	auto again = lab::Lab::load(l->save(), why);
	REQUIRE_MESSAGE(again != nullptr, why);
	CHECK(goal(*again, "salt").lost_says == g.lost_says);
	CHECK(goal(*again, "salt").sort.few == g.sort.few);
	CHECK(again->save() == l->save());
	CHECK(goal(*after({ "cup_1", "cup_2", "cup_5" }, { { "cup_5", 26 } }), "salt").lost_says == "1 of these belongs here, 1 does not, 1 has too little left. Start the puzzle again.");
	CHECK(goal(*after({ "cup_4", "cup_2", "cup_5" }, { { "cup_5", 26 } }), "salt").lost_says == "2 of these do not belong here, 1 has too little left. Start the puzzle again.");
	CHECK(goal(*after({ "cup_4", "cup_2", "cup_6" }, {}), "salt").lost_says == "None of these belongs here. Start the puzzle again.");
	// a third of the smallest cup spent on a test is no harm
	CHECK(goal(*after({ "cup_1", "cup_3", "cup_5" }, { { "cup_1", 7 }, { "cup_3", 10 } }), "salt").met);
}

TEST_CASE("sorting goal: a save of a bench with three in a rectangle and not judged, as Stage 1825 could leave one, is judged at the first look after it is loaded, and said then (Stage 1837)") {
	auto l = bench();
	put(*l, "cup_1", "place_salt", 0);
	put(*l, "cup_3", "place_salt", 1);
	put(*l, "cup_2", "place_salt", 2);
	nlohmann::json save = nlohmann::json::parse(l->save());
	int undone = 0;
	const std::function<void(nlohmann::json &)> undo = [&](nlohmann::json &j) { // the judgement taken out of the save
		if (j.is_object() && j.contains("place") && j.contains("right") && j.contains("judged") && j.at("judged") == true) {
			j["judged"] = false;
			j["in"] = nlohmann::json::array();
			++undone;
		}
		for (auto &x : j) {
			if (x.is_structured()) {
				undo(x);
			}
		}
	};
	undo(save);
	REQUIRE(undone == 1);
	std::string why;
	auto again = lab::Lab::load(save.dump(), why);
	REQUIRE_MESSAGE(again != nullptr, why);
	CHECK_FALSE(goal(*again, "salt").sort.judged); // (not by the load itself)
	CHECK(goal(*again, "salt").sort.standing.size() == 3);
	must(*again, { { "do", "wait" }, { "seconds", 0.5 } });
	CHECK(goal(*again, "salt").lost);
	CHECK(goal(*again, "salt").lost_says == "2 of these belong here, 1 does not. Start the puzzle again.");
}

TEST_CASE("sorting goal: a cup stands in the rectangle its middle is in: over an edge it counts, by its middle outside it does not, and of two rectangles that touch it is in one (Stage 1837)") {
	const lab::ItemView r = item(*bench(), "place_salt"), c = item(*bench(), "cup_1");
	const auto counted = [&](int col, int row) {
		auto l = bench();
		must(*l, { { "do", "move" }, { "items", { "cup_1" } }, { "by", { col - c.col, row - c.row } } });
		must(*l, { { "do", "wait" }, { "seconds", 0.5 } });
		return goal(*l, "salt").sort.standing.size() == 1;
	};
	REQUIRE((c.w == 2 && c.h == 6));
	CHECK(counted(r.col, r.row));
	CHECK(counted(r.col - 1, r.row)); // one square over its left edge
	CHECK_FALSE(counted(r.col - 2, r.row));
	CHECK(counted(r.col + r.w - 2, r.row));
	CHECK_FALSE(counted(r.col + r.w - 1, r.row)); // (its middle on the edge: the next one's)
	CHECK(counted(r.col, r.row + r.h - 4)); // its foot three squares under the rectangle's
	CHECK_FALSE(counted(r.col, r.row + r.h - 3));
	CHECK(counted(r.col, r.row - 3));
	CHECK_FALSE(counted(r.col, r.row - 4));
	CHECK(lab::middle_in(5, 0, 2, 2, 6, 0, 4, 4)); // the middle at column 6: of the squares from 6 on, not of those before
	CHECK_FALSE(lab::middle_in(5, 0, 2, 2, 2, 0, 4, 4));
}

// what the user did, at a person's pace: a test poured, a cup boiled at, three cups put in each rectangle, not all of them square in it
TEST_CASE("sorting goal at a person's pace: three cups put down in each rectangle by hand, one over its edge, one half poured away, one back from the burner: both are judged, each wrong cup wears its cross and says why (Stage 1837)") {
	std::string why;
	auto ui = lab::Ui::open(pupil::read(BENCH), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->whole_view();
	float px = 960.0f, py = 540.0f;
	const auto frames = [&](int n) {
		for (int f = 0; f < n; ++f) {
			ui->frame(1.0 / 60.0);
			ui->draw();
		}
	};
	const auto walk = [&](float x, float y) {
		const float x0 = px, y0 = py;
		for (int f = 1; f <= 30; ++f) {
			px = x0 + (x - x0) * static_cast<float>(f) / 30.0f;
			py = y0 + (y - y0) * static_cast<float>(f) / 30.0f;
			ui->pointer(px, py, false);
			frames(1);
		}
	};
	const auto click = [&] {
		ui->pointer(px, py, true);
		frames(1);
		ui->pointer(px, py, false);
		frames(10);
	};
	const auto to_square = [&](const std::string &cup, int col, int row) { // picked up, carried over, put down
		const lab::ItemView c = item(ui->lab(), cup);
		float cx = 0, cy = 0, ax = 0, ay = 0, bx = 0, by = 0;
		REQUIRE(ui->locate("item:" + cup, cx, cy));
		REQUIRE(ui->locate("square:" + std::to_string(c.col) + "," + std::to_string(c.row), ax, ay));
		REQUIRE(ui->locate("square:" + std::to_string(col) + "," + std::to_string(row), bx, by));
		walk(cx, cy);
		click();
		walk(px + bx - ax, py + by - ay);
		click();
	};
	frames(30);
	must(ui->lab(), { { "do", "pour" }, { "from", "cup_6" }, { "to", "dish" }, { "ml", 9 } }); // (its 15 mL tested too freely)
	frames(30);
	const lab::ItemView salt = item(ui->lab(), "place_salt"), water = item(ui->lab(), "place_water"), fire = item(ui->lab(), "burner");
	to_square("cup_1", fire.col, fire.row - 6); // stood over the burner for a while, and taken from there
	frames(120);
	to_square("cup_1", salt.col - 1, salt.row + 1);
	to_square("cup_3", salt.col + 5, salt.row + 1);
	frames(30);
	CHECK_FALSE(goal(ui->lab(), "salt").sort.judged);
	to_square("cup_2", salt.col + 9, salt.row + 2);
	frames(40);
	CHECK(goal(ui->lab(), "salt").lost);
	to_square("cup_4", water.col + 1, water.row + 1);
	to_square("cup_5", water.col + 5, water.row + 3);
	to_square("cup_6", water.col + 9, water.row + 1);
	frames(40);
	CHECK(goal(ui->lab(), "water").lost);
	auto seen = told(*ui);
	const auto says = [&](const std::string &cup, const std::string &word) { return seen["item:" + cup].find(word) != std::string::npos; };
	CHECK(says("cup_1", "right"));
	CHECK(says("cup_3", "right"));
	CHECK(says("cup_2", "wrong"));
	CHECK(says("cup_4", "right"));
	CHECK(says("cup_5", "wrong"));
	CHECK_FALSE(says("cup_5", "too little"));
	CHECK(says("cup_6", "wrong: too little left"));
	CHECK(ui->draw().text.find("too little left") != std::string::npos);
	float x = 0, y = 0;
	CHECK(ui->locate("sorted:again", x, y));
}
