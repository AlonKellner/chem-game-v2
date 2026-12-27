// (Stage 1559, GAME_SPEC §13.24 "A marked place on the bench"; puzzle 2a, the user's "a general place goal, reusable
// later"): a bench's mark, a goal that a vessel stands on it, and the hand the lab is told of (lift, set_down)
#include "chem/optics.hpp"
#include "lab/conditions.hpp"
#include "lab/lab.hpp"
#include "lab/library.hpp"
#include "lab/procedure.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <iterator>
#include <memory>
#include <optional>
#include <string>

namespace {

std::unique_ptr<lab::Lab> opened(const std::string &text);

// the row a 50 mL beaker is placed at so that its foot row (where its body stands) is row 10, the marks' row
int cup_row() {
	const auto l = opened(R"({"format": "chem-bench/2", "room": {"celsius": 20}, "items": [
		{"id": "cup", "at": [2, 2], "kind": "vessel", "volume_ml": 50, "wall": "glass", "wall_g": 20, "loss": 0.3}]})");
	return 11 - l->view().items[0].h;
}

// a beaker on the bench, its foot on row 10, a mark "A" on row 10 six squares to its right, and a goal: the beaker set
// down on the mark for 2 s
std::string marked_bench() {
	return R"({"format": "chem-bench/2", "room": {"celsius": 20}, "items": [
		{"id": "cup", "at": [2, )" + std::to_string(cup_row()) + R"(], "kind": "vessel", "volume_ml": 50, "wall": "glass", "wall_g": 20, "loss": 0.3, "contents": {"water": {"g": 20}}},
		{"id": "spot_a", "at": [8, 10], "kind": "mark", "label": "A"}],
	"goals": [{"id": "placed", "name": "the cup on A", "slot": 1, "item": "cup", "for_s": 2, "terms": [
		{"quantity": {"what": "on_mark", "measure": "spot_a"}, "compare": "at_least", "value": 1}]}]})";
}

std::unique_ptr<lab::Lab> opened(const std::string &text) {
	std::string why;
	auto l = lab::Lab::open(text, why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l;
}

void ok(lab::Lab &l, const std::string &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c, why), c << ": " << why);
}

std::string refused(lab::Lab &l, const std::string &c) {
	std::string why;
	CHECK_FALSE(l.command(c, why));
	return why;
}

std::optional<double> read(const lab::Lab &l, const std::string &item, const std::string &what, const std::string &measure = "") {
	lab::Quantity q;
	q.item = item;
	q.what = what;
	q.measure = measure;
	return lab::measure(l.view(), q);
}

// (a copy: Lab::view() makes its items anew, and they are gone with it)
std::optional<lab::ItemView> item(const lab::Lab &l, const std::string &id) {
	for (const lab::ItemView &v : l.view().items) {
		if (v.id == id) {
			return v;
		}
	}
	return std::nullopt;
}

} // namespace

TEST_CASE("marks: a cup carried over a mark and held there does not stand on it; set down it does, and the goal is met after its time; lifted, it stands on it no more (Stage 1559)") {
	auto l = opened(marked_bench());
	REQUIRE(read(*l, "cup", "on_mark", "spot_a") == 0.0);
	REQUIRE(read(*l, "cup", "in_hand") == 0.0);
	ok(*l, R"({"do": "lift", "item": "cup"})");
	CHECK(read(*l, "cup", "in_hand") == 1.0);
	CHECK(item(*l, "cup")->in_hand);
	ok(*l, R"({"do": "move", "items": ["cup"], "by": [6, 0]})"); // (over the mark, still in the hand)
	CHECK(read(*l, "cup", "on_mark", "spot_a") == 0.0);
	CHECK_FALSE(read(*l, "cup", "square_x").has_value()); // (Stage 1550's: nothing read of what is carried)
	ok(*l, R"({"do": "wait", "seconds": 3})");
	CHECK_FALSE(l->view().goals[0].met);
	ok(*l, R"({"do": "set_down", "item": "cup"})");
	CHECK(read(*l, "cup", "in_hand") == 0.0);
	CHECK(read(*l, "cup", "on_mark", "spot_a") == 1.0);
	CHECK(read(*l, "cup", "square_x") == 8.0);
	ok(*l, R"({"do": "wait", "seconds": 1})");
	CHECK_FALSE(l->view().goals[0].met); // (not yet its 2 s)
	ok(*l, R"({"do": "wait", "seconds": 1.5})");
	CHECK(l->view().goals[0].met);
	ok(*l, R"({"do": "lift", "item": "cup"})");
	CHECK(read(*l, "cup", "on_mark", "spot_a") == 0.0);
}

TEST_CASE("marks: a mark is the bench's: never lifted, moved or put away; a lift is refused twice, a set_down of what is not in the hand too (Stage 1559)") {
	auto l = opened(marked_bench());
	CHECK_FALSE(refused(*l, R"({"do": "lift", "item": "spot_a"})").empty());
	CHECK_FALSE(refused(*l, R"({"do": "move", "items": ["spot_a"], "by": [1, 0]})").empty());
	CHECK_FALSE(refused(*l, R"({"do": "set_down", "item": "cup"})").empty());
	ok(*l, R"({"do": "lift", "item": "cup"})");
	CHECK_FALSE(refused(*l, R"({"do": "lift", "item": "cup"})").empty());
	CHECK(item(*l, "spot_a")->label == "A");
	CHECK(item(*l, "spot_a")->kind == "mark");
	// a quantity naming no mark, or a mark of no such id, reads nothing
	CHECK_FALSE(read(*l, "cup", "on_mark", "no_such").has_value());
	CHECK_FALSE(read(*l, "cup", "on_mark", "cup").has_value());
}

TEST_CASE("marks: what the hand holds is the lab's, saved: a bench saved with a cup in the hand opens again with it in the hand (not on its mark, its goal unmet), and a hand that only held moves no digest (Stage 1559)") {
	auto l = opened(marked_bench());
	const std::string stood = l->digest();
	ok(*l, R"({"do": "lift", "item": "cup"})");
	CHECK(read(*l, "cup", "in_hand") == 1.0);
	CHECK(l->digest() == stood); // (held, nothing else changed)
	std::string why;
	auto again = lab::Lab::load(l->save(), why);
	REQUIRE_MESSAGE(again != nullptr, why);
	CHECK(read(*again, "cup", "in_hand") == 1.0); // (goes on as it would have: its goals read the hand)
	CHECK_FALSE(read(*again, "cup", "square_x").has_value());
	CHECK(again->digest() == l->digest());
	ok(*l, R"({"do": "set_down", "item": "cup"})");
	CHECK(read(*l, "cup", "in_hand") == 0.0);
	CHECK(l->digest() == stood);
	auto fresh = lab::Lab::load(l->save(), why); // (and a save with nothing in the hand writes no hand: as before 1559)
	REQUIRE_MESSAGE(fresh != nullptr, why);
	CHECK(l->save().find("in_hand") == std::string::npos);
}

TEST_CASE("marks: anything may stand over a mark, listed before it or after; a cup stands on a mark only by its foot (its body's row), not by the room above it; a mark's quantities are said without a unit, by name (Stage 1559)") {
	auto l = opened(R"({"format": "chem-bench/2", "room": {"celsius": 20}, "items": [
		{"id": "cup", "at": [8, )" + std::to_string(cup_row()) + R"(], "kind": "vessel", "volume_ml": 50, "wall": "glass", "wall_g": 20, "loss": 0.3},
		{"id": "high", "at": [12, 10], "kind": "vessel", "volume_ml": 50, "wall": "glass", "wall_g": 20, "loss": 0.3},
		{"id": "spot_a", "at": [8, 10], "kind": "mark", "label": "A"},
		{"id": "spot_b", "at": [12, 10], "kind": "mark", "label": "B"}]})");
	CHECK(read(*l, "cup", "on_mark", "spot_a") == 1.0);
	REQUIRE(item(*l, "high")->h > 1);
	CHECK(read(*l, "high", "on_mark", "spot_b") == 0.0); // (its top row over B: it stands rows below it)
	lab::Quantity q;
	q.item = "cup";
	q.what = "on_mark";
	q.measure = "spot_a";
	CHECK(lab::unit(q).empty());
	CHECK(lab::label(l->view(), q).find("on mark spot_a") != std::string::npos);
	q.what = "in_hand";
	q.measure.clear();
	CHECK(lab::unit(q).empty());
	CHECK(lab::label(l->view(), q).find("in the hand") != std::string::npos);
}

TEST_CASE("measured: a mark's yellow tape reflects as the BabelColor average of the ColorChecker's yellow, within 0.015 from 380 to 730 nm (Stage 1559)") {
	// Pascale, BabelColor, the average of 30 ColorChecker Classic charts, patch 16 "yellow", every 10 nm (as colour-science
	// carries it, DATA_BABELCOLOR_AVERAGE): a yellow pigment's, dark in the blue, its edge near 515 nm
	const double measured[] = { 0.058, 0.054, 0.052, 0.052, 0.053, 0.054, 0.056, 0.059, 0.067, 0.081, 0.107, 0.152, 0.225, 0.336, 0.462, 0.559, 0.616, 0.650,
		0.672, 0.694, 0.710, 0.723, 0.731, 0.739, 0.746, 0.752, 0.758, 0.764, 0.769, 0.771, 0.776, 0.782, 0.790, 0.796, 0.799, 0.804 };
	const chem::optics::Spectrum *tape = chem::optics::surface("tape_yellow");
	REQUIRE(tape != nullptr);
	for (size_t k = 0; k < std::size(measured); ++k) {
		const int nm = 380 + 10 * static_cast<int>(k);
		CAPTURE(nm);
		CHECK(std::abs((*tape)[static_cast<size_t>(nm - chem::optics::FIRST_NM)] - measured[k]) <= 0.015);
	}
}

namespace {

void walk(lab::Ui &ui, float &px, float &py, float x, float y, int frames = 24, bool held = false) {
	for (int f = 1; f <= frames; ++f) {
		const float s = static_cast<float>(f) / static_cast<float>(frames);
		ui.pointer(px + (x - px) * s, py + (y - py) * s, held);
		ui.frame(1.0 / 60.0);
	}
	px = x;
	py = y;
}

void click(lab::Ui &ui, float x, float y) {
	ui.pointer(x, y, true);
	ui.frame(1.0 / 60.0);
	ui.pointer(x, y, false);
	ui.frame(1.0 / 60.0);
}

std::optional<lab::a11y::Element> element(lab::Ui &ui, const std::string &name) {
	for (const lab::a11y::Element &e : ui.elements()) {
		if (e.name == name) {
			return e;
		}
	}
	return std::nullopt;
}

bool letter_drawn(lab::Ui &ui, const std::string &text, float x, float y) {
	const lab::DrawList &d = ui.draw();
	for (const lab::DrawCommand &c : d.commands) {
		if (c.type == lab::DrawCommand::Text && std::string(d.text.c_str() + c.first) == text && std::abs(c.x - x) < 20.0f && std::abs(c.y - y) < 20.0f) {
			return true;
		}
	}
	return false;
}

} // namespace

TEST_CASE("marks: at a person's pace: the cup picked up is in the hand, carried over the mark it is not on it and the goal waits; put down on it, it stands on it and the goal is met after its 2 s; the letter A stays A, told and drawn, whatever stands there (Stage 1559)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(marked_bench(), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	for (int f = 0; f < 30; ++f) {
		ui->frame(1.0 / 60.0);
	}
	const std::optional<lab::a11y::Element> mark = element(*ui, "item:spot_a");
	REQUIRE(mark);
	CHECK(mark->label == "mark A");
	CHECK(mark->value == "nothing stands on it");
	float mx = 0.0f, my = 0.0f;
	REQUIRE(ui->locate("item:spot_a", mx, my));
	CHECK(letter_drawn(*ui, "A", mx - 6.0f, my + 6.0f));
	float cx = 0.0f, cy = 0.0f, from_x = 0.0f, from_y = 0.0f, to_x = 0.0f, to_y = 0.0f;
	REQUIRE(ui->locate("item:cup", cx, cy));
	const std::string r = std::to_string(cup_row());
	REQUIRE(ui->locate("square:2," + r, from_x, from_y));
	REQUIRE(ui->locate("square:8," + r, to_x, to_y));
	float px = 960.0f, py = 540.0f;
	walk(*ui, px, py, cx, cy);
	click(*ui, cx, cy); // picked up
	CHECK(read(ui->lab(), "cup", "in_hand") == 1.0);
	walk(*ui, px, py, cx + (to_x - from_x), cy + (to_y - from_y), 60); // carried over the mark, a second
	for (int f = 0; f < 180; ++f) { // and held there 3 s
		ui->frame(1.0 / 60.0);
	}
	CHECK(read(ui->lab(), "cup", "on_mark", "spot_a") == 0.0);
	CHECK_FALSE(ui->lab().view().goals[0].met);
	CHECK(element(*ui, "item:spot_a")->value == "nothing stands on it");
	click(*ui, px, py); // put down
	ui->frame(1.0 / 60.0);
	CHECK(read(ui->lab(), "cup", "in_hand") == 0.0);
	CHECK(read(ui->lab(), "cup", "on_mark", "spot_a") == 1.0);
	CHECK(element(*ui, "item:spot_a")->value == "on it: cup");
	CHECK(element(*ui, "item:spot_a")->label == "mark A");
	CHECK(letter_drawn(*ui, "A", mx - 6.0f, my + 6.0f)); // the same letter where it was
	for (int f = 0; f < 150; ++f) {
		ui->frame(1.0 / 60.0);
	}
	CHECK(ui->lab().view().goals[0].met);
}

TEST_CASE("marks: the tape is seen: drawn flat, a yellow band over its square's top, in the measured tape's colour (Stage 1559)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(marked_bench(), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->set_flat(true);
	for (int f = 0; f < 10; ++f) {
		ui->frame(1.0 / 60.0);
	}
	float sx = 0.0f, sy = 0.0f;
	REQUIRE(ui->locate("item:spot_a", sx, sy)); // (its drawn square's middle)
	const lab::DrawList &d = ui->draw();
	bool yellow = false;
	for (const lab::DrawCommand &c : d.commands) {
		const unsigned r = c.color >> 24, g = (c.color >> 16) & 0xffu, b = (c.color >> 8) & 0xffu;
		yellow = yellow || (c.type == lab::DrawCommand::Rect && r > 150 && g > 120 && b < 0.6 * g && c.x <= sx && c.x + c.w >= sx && c.y < sy - 10.0f && c.y > sy - 60.0f); // (its top band)
	}
	if (!yellow) { // (what is drawn about the square, to see why)
		for (const lab::DrawCommand &c : d.commands) {
			if (c.type != lab::DrawCommand::Text && std::abs(c.x + 0.5f * c.w - sx) < 60.0f && std::abs(c.y + 0.5f * c.h - sy) < 60.0f) {
				MESSAGE("type " << c.type << " colour " << std::hex << c.color << std::dec << " at " << c.x << "," << c.y << " " << c.w << "x" << c.h);
			}
		}
		MESSAGE("the square's middle " << sx << "," << sy << "; " << d.commands.size() << " commands");
	}
	CHECK(yellow);
}

TEST_CASE("marks: at a person's pace: a rectangle drawn over two cups and a mark takes the cups and never the mark; the two carried together are both in the hand and neither stands on the mark; put down, neither is; the report has no lift or set_down; a press on a mark takes nothing and is refused nothing (Stage 1559)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(R"({"format": "chem-bench/2", "room": {"celsius": 20}, "items": [
		{"id": "cup", "at": [2, )" + std::to_string(cup_row()) + R"(], "kind": "vessel", "volume_ml": 50, "wall": "glass", "wall_g": 20, "loss": 0.3},
		{"id": "cup2", "at": [5, )" + std::to_string(cup_row()) + R"(], "kind": "vessel", "volume_ml": 50, "wall": "glass", "wall_g": 20, "loss": 0.3},
		{"id": "spot_a", "at": [8, 10], "kind": "mark", "label": "A"}]})", why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->record("test_marks"); // (a journal: the report read at the end)
	for (int f = 0; f < 30; ++f) {
		ui->frame(1.0 / 60.0);
	}
	float ax = 0.0f, ay = 0.0f, bx = 0.0f, by = 0.0f, mx = 0.0f, my = 0.0f;
	REQUIRE(ui->locate("square:1,8", ax, ay));
	REQUIRE(ui->locate("square:10,12", bx, by));
	REQUIRE(ui->locate("item:spot_a", mx, my));
	float px = 960.0f, py = 540.0f;
	walk(*ui, px, py, mx, my); // a press on the mark alone
	click(*ui, mx, my);
	CHECK(ui->selection().empty());
	CHECK(ui->message().empty());
	walk(*ui, px, py, ax, ay); // the rectangle, drawn at a person's pace
	ui->pointer(ax, ay, true);
	ui->frame(1.0 / 60.0);
	walk(*ui, px, py, bx, by, 40, true); // (the button held)
	ui->pointer(bx, by, false);
	ui->frame(1.0 / 60.0);
	const std::vector<std::string> taken = ui->selection();
	CHECK(std::find(taken.begin(), taken.end(), "spot_a") == taken.end());
	REQUIRE(std::find(taken.begin(), taken.end(), "cup") != taken.end());
	REQUIRE(std::find(taken.begin(), taken.end(), "cup2") != taken.end());
	float cx = 0.0f, cy = 0.0f, s2 = 0.0f, s3 = 0.0f, sy = 0.0f;
	REQUIRE(ui->locate("item:cup", cx, cy));
	REQUIRE(ui->locate("square:2,9", s2, sy));
	REQUIRE(ui->locate("square:3,9", s3, sy));
	cx -= 0.25f * (s3 - s2); // (held a quarter of a square off its middle, which lies on a line between two columns)
	walk(*ui, px, py, cx, cy);
	ui->pointer(cx, cy, true); // the group carried by its first cup
	ui->frame(1.0 / 60.0);
	walk(*ui, px, py, cx + 40.0f, cy - 30.0f, 30, true);
	CHECK(read(ui->lab(), "cup", "in_hand") == 1.0);
	CHECK(read(ui->lab(), "cup2", "in_hand") == 1.0); // (carried with it: told the lab too)
	CHECK_FALSE(read(ui->lab(), "cup2", "square_x").has_value());
	CHECK(read(ui->lab(), "cup2", "on_mark", "spot_a") == 0.0);
	const int was = item(ui->lab(), "cup")->col;
	walk(*ui, px, py, cx + (s3 - s2), cy, 30, true); // and let go a square to the right of where they stood
	ui->pointer(px, py, false);
	ui->frame(1.0 / 60.0);
	ui->frame(1.0 / 60.0);
	CHECK(read(ui->lab(), "cup", "in_hand") == 0.0);
	CHECK(read(ui->lab(), "cup2", "in_hand") == 0.0);
	CHECK(ui->message().empty());
	CHECK(item(ui->lab(), "cup")->col == was + 1); // (a square to the right)
	REQUIRE_FALSE(ui->procedure().empty()); // (the carry's move is in it)
	for (const lab::ProcedureEntry &e : ui->procedure()) {
		CHECK_MESSAGE(e.command.find("lift") == std::string::npos, e.command);
		CHECK_MESSAGE(e.command.find("set_down") == std::string::npos, e.command);
	}
	ui->mark_journal(); // the replay library's chapters (procedure_steps) read from the journal, which keeps the hand
	const std::string journal = ui->take_journal();
	REQUIRE(journal.find("\"set_down\"") != std::string::npos);
	lab::ReplaySummary summary;
	REQUIRE_MESSAGE(lab::summarize_journal(journal, summary, why), why);
	REQUIRE_FALSE(summary.chapters.empty());
	for (const lab::ReplayChapter &c : summary.chapters) {
		CHECK_MESSAGE(c.words.rfind("lift", 0) != 0, c.words);
		CHECK_MESSAGE(c.words.rfind("set_down", 0) != 0, c.words);
	}
}

TEST_CASE("marks: a cup lifted and trashed is set down there: set_down names what is in the trash (Stage 1559)") {
	auto l = opened(marked_bench());
	ok(*l, R"({"do": "lift", "item": "cup"})");
	ok(*l, R"({"do": "trash", "item": "cup"})");
	ok(*l, R"({"do": "set_down", "item": "cup"})"); // (named in the trash: still the hand's to let go)
	CHECK(read(*l, "cup", "in_hand") == 0.0);
}

TEST_CASE("marks: at a person's pace: a timer and a clamped flask dragged about are no things a hand lifts: never asked of the lab, so nothing is refused a frame; a cup standing on the tape is taken by a press on the tape and let go with the pointer on it, and stands on it again (Stage 1559)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(R"({"format": "chem-bench/2", "room": {"celsius": 20}, "items": [
		{"id": "cup", "at": [8, )" + std::to_string(cup_row()) + R"(], "kind": "vessel", "volume_ml": 50, "wall": "glass", "wall_g": 20, "loss": 0.3},
		{"id": "flask", "at": [14, )" + std::to_string(cup_row()) + R"(], "kind": "vessel", "volume_ml": 50, "wall": "glass", "wall_g": 20, "loss": 0.3, "clamped": true},
		{"id": "spot_a", "at": [8, 10], "kind": "mark", "label": "A"}]})", why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "part", "kind": "timer", "at": [3, 8]})", why), why);
	for (int f = 0; f < 30; ++f) {
		ui->frame(1.0 / 60.0);
	}
	std::string timer;
	for (const lab::ItemView &v : ui->lab().view().items) {
		timer = v.kind == "timer" ? v.id : timer;
	}
	REQUIRE_FALSE(timer.empty());
	float px = 960.0f, py = 540.0f;
	for (const std::string &id : { timer, std::string("flask") }) {
		CAPTURE(id);
		float x = 0.0f, y = 0.0f;
		REQUIRE(ui->locate("item:" + id, x, y));
		walk(*ui, px, py, x, y);
		ui->pointer(x, y, true);
		ui->frame(1.0 / 60.0);
		walk(*ui, px, py, x + 50.0f, y + 10.0f, 30, true); // dragged half a second
		CHECK_FALSE(ui->lab().refusal().has_value()); // (no lift asked, none refused)
		CHECK(read(ui->lab(), id, "in_hand").value_or(0.0) == 0.0);
		walk(*ui, px, py, x, y, 20, true);
		ui->pointer(x, y, false);
		ui->frame(1.0 / 60.0);
	}
	float mx = 0.0f, my = 0.0f;
	REQUIRE(ui->locate("item:spot_a", mx, my)); // (the tape, under the cup's foot)
	REQUIRE(read(ui->lab(), "cup", "on_mark", "spot_a") == 1.0);
	walk(*ui, px, py, mx, my);
	click(*ui, mx, my); // the cup taken by a press on the tape
	CHECK(read(ui->lab(), "cup", "in_hand") == 1.0);
	CHECK(read(ui->lab(), "cup", "on_mark", "spot_a") == 0.0);
	walk(*ui, px, py, mx + 60.0f, my, 30);
	walk(*ui, px, py, mx, my, 30);
	click(*ui, mx, my); // and let go with the pointer on the tape
	ui->frame(1.0 / 60.0);
	CHECK(read(ui->lab(), "cup", "in_hand") == 0.0);
	CHECK(read(ui->lab(), "cup", "on_mark", "spot_a") == 1.0);
	CHECK(ui->message().empty());
}

TEST_CASE("marks: at a person's pace: a cup picked up by its middle and let go with the pointer on the tape stands on the mark; carried to the trash it is let go there, and so is a pair carried together; nothing refused (Stage 1559)") {
	std::string why;
	const std::string row = std::to_string(cup_row());
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(R"({"format": "chem-bench/2", "room": {"celsius": 20}, "items": [
		{"id": "cup", "at": [2, )" + row + R"(], "kind": "vessel", "volume_ml": 50, "wall": "glass", "wall_g": 20, "loss": 0.3},
		{"id": "cup2", "at": [12, )" + row + R"(], "kind": "vessel", "volume_ml": 50, "wall": "glass", "wall_g": 20, "loss": 0.3},
		{"id": "cup3", "at": [15, )" + row + R"(], "kind": "vessel", "volume_ml": 50, "wall": "glass", "wall_g": 20, "loss": 0.3},
		{"id": "spot_a", "at": [8, 10], "kind": "mark", "label": "A"}]})", why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	for (int f = 0; f < 30; ++f) {
		ui->frame(1.0 / 60.0);
	}
	float px = 960.0f, py = 540.0f, x = 0.0f, y = 0.0f, mx = 0.0f, my = 0.0f;
	REQUIRE(ui->locate("item:cup", x, y)); // (its drawn middle: held by it)
	REQUIRE(ui->locate("item:spot_a", mx, my));
	walk(*ui, px, py, x, y);
	click(*ui, x, y);
	REQUIRE(read(ui->lab(), "cup", "in_hand") == 1.0);
	walk(*ui, px, py, mx, my, 40);
	click(*ui, mx, my); // let go on the tape
	ui->frame(1.0 / 60.0);
	CHECK(read(ui->lab(), "cup", "in_hand") == 0.0);
	CHECK(read(ui->lab(), "cup", "on_mark", "spot_a") == 1.0);
	CHECK(element(*ui, "item:spot_a")->value == "on it: cup");
	CHECK(ui->message().empty());
	float tx = 0.0f, ty = 0.0f;
	// the trash, at the foot of the Supplies card the pointer opens over its booknote, carrying (held or not)
	const auto to_trash = [&](bool held) {
		float bx = 0.0f, by = 0.0f;
		REQUIRE(ui->locate("booknote:supplies", bx, by));
		walk(*ui, px, py, bx, by, 40, held);
		for (int f = 0; f < 20; ++f) {
			ui->pointer(px, py, held);
			ui->frame(1.0 / 60.0);
		}
		REQUIRE(ui->locate("trash", tx, ty));
		walk(*ui, px, py, tx, ty, 30, held);
	};
	REQUIRE(ui->locate("item:cup2", x, y)); // one cup carried to the trash
	walk(*ui, px, py, x, y);
	click(*ui, x, y);
	REQUIRE(read(ui->lab(), "cup2", "in_hand") == 1.0);
	to_trash(false);
	click(*ui, tx, ty);
	for (int f = 0; f < 3; ++f) {
		ui->frame(1.0 / 60.0);
	}
	CHECK(item(ui->lab(), "cup2")->place == "trash");
	CHECK(read(ui->lab(), "cup2", "in_hand") == 0.0);
	CHECK_FALSE(ui->lab().refusal().has_value());
	float ax = 0.0f, ay = 0.0f; // and a pair: cup (on A) and cup3 chosen, carried by cup3, let go on the trash
	REQUIRE(ui->locate("item:cup3", ax, ay));
	walk(*ui, px, py, ax, ay);
	click(*ui, ax, ay);
	click(*ui, ax, ay); // (picked up and put back: chosen)
	REQUIRE(ui->locate("item:cup", x, y));
	walk(*ui, px, py, x, y);
	ui->pointer(x, y, true, lab::Ui::ModShift);
	ui->frame(1.0 / 60.0);
	ui->pointer(x, y, false, lab::Ui::ModShift);
	ui->frame(1.0 / 60.0);
	const std::vector<std::string> pair = ui->selection();
	REQUIRE(pair.size() == 2);
	walk(*ui, px, py, ax, ay);
	ui->pointer(ax, ay, true);
	ui->frame(1.0 / 60.0);
	walk(*ui, px, py, ax + 30.0f, ay - 20.0f, 20, true);
	CHECK(read(ui->lab(), "cup", "in_hand") == 1.0);
	CHECK(read(ui->lab(), "cup3", "in_hand") == 1.0);
	to_trash(true);
	ui->pointer(tx, ty, false);
	for (int f = 0; f < 3; ++f) {
		ui->frame(1.0 / 60.0);
	}
	CHECK(read(ui->lab(), "cup", "in_hand") == 0.0);
	CHECK(read(ui->lab(), "cup3", "in_hand") == 0.0);
	CHECK_FALSE(ui->lab().refusal().has_value());
	CHECK(item(ui->lab(), "cup")->place == "trash");
	CHECK(item(ui->lab(), "cup3")->place == "trash");
}

TEST_CASE("marks: at a person's pace: a chosen pair carried by a cup's middle and let go with the pointer on the tape: that cup stands on the mark, the other moved with it; a cup standing a row low over the tape, taken through the tape and let go on it again, is set on the mark (Stage 1612)") {
	std::string why;
	const int low = cup_row() + 1, high = cup_row() - 2; // (its foot on row 11, a row below the tape; and on row 8)
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(R"({"format": "chem-bench/2", "room": {"celsius": 20}, "items": [
		{"id": "cup", "at": [2, )" + std::to_string(high) + R"(], "kind": "vessel", "volume_ml": 50, "wall": "glass", "wall_g": 20, "loss": 0.3},
		{"id": "cup2", "at": [4, )" + std::to_string(high) + R"(], "kind": "vessel", "volume_ml": 50, "wall": "glass", "wall_g": 20, "loss": 0.3},
		{"id": "low", "at": [14, )" + std::to_string(low) + R"(], "kind": "vessel", "volume_ml": 50, "wall": "glass", "wall_g": 20, "loss": 0.3},
		{"id": "spot_a", "at": [8, 10], "kind": "mark", "label": "A"},
		{"id": "spot_b", "at": [14, 10], "kind": "mark", "label": "B"}]})", why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	for (int f = 0; f < 30; ++f) {
		ui->frame(1.0 / 60.0);
	}
	REQUIRE(read(ui->lab(), "low", "on_mark", "spot_b") == 0.0);
	float px = 960.0f, py = 540.0f, x = 0.0f, y = 0.0f, x2 = 0.0f, y2 = 0.0f, mx = 0.0f, my = 0.0f;
	REQUIRE(ui->locate("item:cup2", x2, y2));
	walk(*ui, px, py, x2, y2);
	ui->pointer(x2, y2, true, lab::Ui::ModShift);
	ui->frame(1.0 / 60.0);
	ui->pointer(x2, y2, false, lab::Ui::ModShift);
	ui->frame(1.0 / 60.0);
	REQUIRE(ui->locate("item:cup", x, y));
	walk(*ui, px, py, x, y);
	ui->pointer(x, y, true, lab::Ui::ModShift);
	ui->frame(1.0 / 60.0);
	ui->pointer(x, y, false, lab::Ui::ModShift);
	ui->frame(1.0 / 60.0);
	REQUIRE(ui->selection().size() == 2);
	const int cup2_was = item(ui->lab(), "cup2")->col, cup_was = item(ui->lab(), "cup")->col;
	REQUIRE(ui->locate("item:spot_a", mx, my));
	x -= 4.0f; // (by its middle, a little off the line between its columns)
	walk(*ui, px, py, x, y);
	ui->pointer(x, y, true); // the pair dragged by cup
	ui->frame(1.0 / 60.0);
	walk(*ui, px, py, mx, my, 40, true);
	ui->pointer(mx, my, false); // let go on the tape
	for (int f = 0; f < 3; ++f) {
		ui->frame(1.0 / 60.0);
	}
	CHECK(read(ui->lab(), "cup", "on_mark", "spot_a") == 1.0);
	CHECK(item(ui->lab(), "cup2")->col - cup2_was == item(ui->lab(), "cup")->col - cup_was); // (moved with it)
	CHECK(item(ui->lab(), "cup2")->row == item(ui->lab(), "cup")->row);
	CHECK(ui->message().empty());
	float bx = 0.0f, by = 0.0f;
	REQUIRE(ui->locate("item:spot_b", bx, by)); // the low cup, through the tape it covers
	walk(*ui, px, py, bx, by);
	click(*ui, bx, by);
	REQUIRE(read(ui->lab(), "low", "in_hand") == 1.0);
	walk(*ui, px, py, bx + 40.0f, by, 20);
	walk(*ui, px, py, bx, by, 20);
	click(*ui, bx, by); // and let go on the tape where it was taken
	ui->frame(1.0 / 60.0);
	CHECK(read(ui->lab(), "low", "in_hand") == 0.0);
	CHECK(read(ui->lab(), "low", "on_mark", "spot_b") == 1.0);
}
