// (Stage 1513, GAME_SPEC §13.5 "The goal strip"; the user's q1559: B, the corner stack, dark chips, a percent, only the
// goals handed in) a bench's handed-in goals on the HUD, and the lab's one change under it: a handed-in amount
// measured from an empty slot's 0
#include "lab/lab.hpp"
#include "lab/play.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <cmath>
#include <fstream>
#include <sstream>
#include <memory>
#include <optional>
#include <string>

namespace {

// a slot goal asking for at least 0.9 g of copper, pure, and a dish of 0.54 g; a second, a box, and a vessel's own goal
std::string copper_bench() {
	return R"({"format": "chem-bench/2", "room": {"celsius": 20}, "items": [
		{"id": "dish", "at": [0, 0], "kind": "vessel", "volume_ml": 50, "wall": "glass", "wall_g": 20, "loss": 0.3,
		 "contents": {"copper": {"g": 0.54, "particles": 10000000}}},
		{"id": "sand", "at": [3, 0], "kind": "vessel", "volume_ml": 50, "wall": "glass", "wall_g": 20, "loss": 0.3,
		 "contents": {"quartz": {"g": 1.0, "particles": 10000000}}},
		{"id": "cup", "at": [6, 0], "kind": "vessel", "volume_ml": 50, "wall": "glass", "wall_g": 20, "loss": 0.3, "contents": {"water": {"g": 20}}}],
	"goals": [
		{"id": "red", "name": "the copper, pure", "slot": 1, "terms": [
			{"quantity": {"what": "copper", "measure": "g"}, "compare": "at_least", "value": 0.9},
			{"quantity": {"what": "iron", "measure": "g"}, "compare": "at_most", "value": 0.005}]},
		{"id": "grit", "name": "all the sand, and nothing else", "slot": 2, "shown": "box", "terms": [
			{"quantity": {"what": "quartz", "measure": "g"}, "compare": "at_least", "value": 0.99},
			{"quantity": {"what": "copper", "measure": "g"}, "compare": "at_most", "value": 0.001}]},
		{"id": "warm", "name": "the cup warm", "slot": 3, "item": "cup", "terms": [
			{"quantity": {"what": "celsius"}, "compare": "above", "value": 40}]}]})";
}

void frames(lab::Ui &ui, int n) {
	for (int f = 0; f < n; ++f) {
		ui.frame(1.0 / 60.0);
	}
}

std::optional<lab::a11y::Element> element(lab::Ui &ui, const std::string &name) {
	for (const lab::a11y::Element &e : ui.elements()) {
		if (e.name == name) {
			return e;
		}
	}
	return std::nullopt;
}

bool drawn(lab::Ui &ui, const std::string &text) {
	const lab::DrawList &d = ui.draw();
	for (const lab::DrawCommand &c : d.commands) {
		if (c.type == lab::DrawCommand::Text && std::string(d.text.c_str() + c.first) == text) {
			return true;
		}
	}
	return false;
}

bool drawn_at(lab::Ui &ui, const std::string &text, float x, float y) {
	const lab::DrawList &d = ui.draw();
	for (const lab::DrawCommand &c : d.commands) {
		if (c.type == lab::DrawCommand::Text && std::string(d.text.c_str() + c.first) == text && std::abs(c.x - x) < 1.0f && std::abs(c.y - y) < 1.0f && (c.color & 0xffu) != 0) {
			return true;
		}
	}
	return false;
}

void hand_in(lab::Ui &ui, const std::string &item, int slot) {
	std::string why;
	REQUIRE_MESSAGE(ui.lab().command(R"({"do": "submit", "item": ")" + item + R"(", "slot": )" + std::to_string(slot) + "}", why), why);
}

} // namespace

TEST_CASE("goal strip: a slot goal asking for at least an amount measures from the empty slot's 0: 0.54 g of the 0.9 asked, handed in first, is 60 % (Stage 1513)") {
	std::string why;
	std::unique_ptr<lab::Lab> l = lab::Lab::open(copper_bench(), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	REQUIRE(l->command(R"({"do": "submit", "item": "dish", "slot": 1})", why));
	REQUIRE(l->command(R"({"do": "wait", "seconds": 1})", why));
	const lab::LabView v = l->view();
	const lab::Goal &g = v.goals[0];
	CHECK(g.terms[0].from == 0.0); // (where its first hand-in stood: 0.54, and 0 % until then)
	CHECK(g.progress == doctest::Approx(0.6).epsilon(0.02));
	CHECK(l->view().goals[1].shown == "box");
	CHECK(l->view().goals[0].shown == "bar");
	nlohmann::json bad = nlohmann::json::parse(copper_bench());
	bad["goals"][1]["shown"] = "dial";
	CHECK(lab::Lab::open(bad.dump(), why) == nullptr); // (a bar or a box)
}

TEST_CASE("goal strip: at a person's pace: the handed-in goals stand as chips in the room's top-left corner, each told; the copper's fills to 60 % by frames, never at once; the box tells only not met; a press opens Storage at its slot and the strip fades out under it (Stage 1513)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(copper_bench(), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	frames(*ui, 30);
	// the two handed-in goals, not the cup's own (its label carries it)
	const std::optional<lab::a11y::Element> red = element(*ui, "goals:red"), grit = element(*ui, "goals:grit");
	REQUIRE(red);
	REQUIRE(grit);
	CHECK(element(*ui, "goals:warm")); // (Stage 1722: a vessel's goal is a row of the list too, its #3)
	CHECK(red->label == "the copper, pure");
	CHECK(red->value == "open");
	CHECK(red->group == "goals");
	CHECK(red->role == lab::a11y::Role::Item);
	float x = 0.0f, y = 0.0f;
	REQUIRE(ui->locate("goals:red", x, y));
	CHECK(x == doctest::Approx(12.0f + 156.0f)); // the corner list: at x 12, its top at y 76, rows 312 by 22
	CHECK(y == doctest::Approx(76.0f + 11.0f));
	float gx = 0.0f, gy = 0.0f;
	REQUIRE(ui->locate("goals:grit", gx, gy));
	CHECK(gx == doctest::Approx(x));
	CHECK(gy == doctest::Approx(y + 24.0f)); // (2 px apart)
	CHECK(drawn_at(*ui, "the copper, pure", 12.0f + 42.0f, 76.0f + 16.0f));
	CHECK(drawn(*ui, "#1"));
	// handed in: told at once (the target), drawn by frames (the fill eased, never a jump)
	hand_in(*ui, "dish", 1);
	hand_in(*ui, "sand", 2);
	ui->frame(1.0 / 60.0);
	CHECK(element(*ui, "goals:red")->value == "60 %");
	CHECK(element(*ui, "goals:grit")->value == "met");
	frames(*ui, 60);
	CHECK(element(*ui, "goals:red")->value == "60 %");
	// a press on the chip at a person's pace: Storage opens, pinned, and the strip fades out under it (its slots show
	// the same goals in full)
	float px = 960.0f, py = 540.0f;
	for (int f = 1; f <= 24; ++f) {
		const float s = static_cast<float>(f) / 24.0f;
		ui->pointer(px + (x - px) * s, py + (y - py) * s, false);
		ui->frame(1.0 / 60.0);
	}
	frames(*ui, 6);
	ui->pointer(x, y, true);
	ui->frame(1.0 / 60.0);
	ui->pointer(x, y, false);
	ui->frame(1.0 / 60.0);
	CHECK(ui->name_at(x, y) != "goals:red"); // (Storage over it now: the chip neither told nor pressed)
	CHECK_FALSE(element(*ui, "goals:red"));
	float sx = 0.0f, sy = 0.0f;
	CHECK(ui->locate("slot:1", sx, sy)); // Storage open at the copper's slot
	frames(*ui, 30);
	CHECK_FALSE(drawn_at(*ui, "the copper, pure", 12.0f + 42.0f, 76.0f + 16.0f)); // the chip faded out under Storage (its slot shows it)
}

TEST_CASE("goal strip: a box tells open, not met or met, and nothing between: the sand's goal with the copper's dish handed in reads not met, its bar empty (Stage 1513)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(copper_bench(), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	frames(*ui, 10);
	hand_in(*ui, "dish", 2);
	frames(*ui, 30);
	CHECK(element(*ui, "goals:grit")->value == "not met");
	CHECK_FALSE(drawn(*ui, "0 %"));
}

TEST_CASE("goal strip: on a secret bench a goal reading what the bench keeps is counted by terms met, never an amount: puzzle 52's chalk handed in reads 0 of 2, the acid's cup 1 of 2 (Stage 1513, Puzzle's rule)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/puzzles/sharp_or_deep.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	frames(*ui, 10);
	REQUIRE(element(*ui, "goals:dissolved"));
	hand_in(*ui, "chalk", 1);
	frames(*ui, 30);
	CHECK(element(*ui, "goals:dissolved")->value == "0 of 2 terms met");
	CHECK_FALSE(drawn(*ui, "0 %"));
}

TEST_CASE("goal strip: with a shadow lab standing the strip stands under its switch, so \"both\" is pressed at a person's pace and the pair goes side by side; the chips are told where they are drawn (Stage 1574, Playtest's find on 1513)") {
	std::string text = copper_bench();
	text.insert(text.find("\"items\""), R"("shadow": {"preset": "no_losses"}, )");
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(text, why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	REQUIRE(ui->lab().ideal() != nullptr);
	frames(*ui, 30);
	float bx = 0.0f, by = 0.0f, cx = 0.0f, cy = 0.0f;
	REQUIRE(ui->locate("shadow:both", bx, by));
	REQUIRE(ui->locate("goals:red", cx, cy));
	CHECK(cy - 11.0f >= by + 14.0f + 8.0f); // the first chip's top under the switch's row, 8 px apart
	CHECK(ui->name_at(bx, by) == "shadow:both");
	CHECK(drawn_at(*ui, "the copper, pure", 12.0f + 42.0f, cy - 11.0f + 16.0f));
	CHECK(ui->side_screen(0) == nullptr);
	float px = 960.0f, py = 540.0f;
	for (int f = 1; f <= 24; ++f) {
		const float s = static_cast<float>(f) / 24.0f;
		ui->pointer(px + (bx - px) * s, py + (by - py) * s, false);
		ui->frame(1.0 / 60.0);
	}
	frames(*ui, 6);
	ui->pointer(bx, by, true);
	ui->frame(1.0 / 60.0);
	ui->pointer(bx, by, false);
	frames(*ui, 2);
	CHECK(ui->side_screen(0) != nullptr); // side by side
	float sx = 0.0f, sy = 0.0f;
	CHECK_FALSE(ui->locate("slot:1", sx, sy)); // and Storage not opened under it
}

TEST_CASE("goal strip: a panel opened over the strip's corner takes the presses on it at once, before the strip has eased aside: the debug panel's export exports (Stage 1513)") {
	// (the train's Godot smoke, test_the_debug_panels_export_is_written_to_user_saves: the debug panel opened and its
	// export pressed with no frame between, the strip still where it stood, its chip under the export took the press)
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/data/benches/lab.json");
	std::ostringstream text;
	text << in.rdbuf();
	std::string why;
	auto ui = lab::Ui::open(text.str(), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	frames(*ui, 2);
	REQUIRE(element(*ui, "goals:co2").has_value()); // (the bench's goals handed in: the strip stands)
	for (const char *what : { "debug", "debug:export" }) {
		float x = 0, y = 0;
		const bool seen = lab::bring_into_sight(*ui, what) && ui->locate(what, x, y); // (as the host's reveal does: cg_ui_reveal)
		REQUIRE_MESSAGE(seen, what);
		ui->pointer(x, y, true);
		ui->pointer(x, y, false);
	}
	ui->frame(0.0);
	CHECK_FALSE(ui->take_export().empty());
}

TEST_CASE("goal strip: a hover card: the pointer on a row brings, over 0.15 s by frames, a card with the goal's whole name and its state, and leaving it takes it away (Stage 1722)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(copper_bench(), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	frames(*ui, 30);
	float x = 0.0f, y = 0.0f;
	REQUIRE(ui->locate("goals:grit", x, y));
	ui->pointer(960.0f, 540.0f, false);
	frames(*ui, 3);
	CHECK_FALSE(drawn(*ui, "#2: open"));
	// no card yet: the name is the row's own words, drawn once (at the row)
	ui->pointer(x, y, false);
	ui->frame(1.0 / 60.0);
	ui->frame(1.0 / 60.0);
	frames(*ui, 12);
	CHECK(drawn(*ui, "#2: open"));
	ui->pointer(960.0f, 540.0f, false);
	frames(*ui, 12);
	CHECK_FALSE(drawn(*ui, "#2: open"));
}

TEST_CASE("goal strip: a double click on a vessel goal's row moves the view to its vessel by frames; a single click moves nothing (Stage 1722)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(copper_bench(), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	frames(*ui, 30);
	ui->zoom(1500.0f, 800.0f, 3.0f); // a closer view of the bench's far side
	frames(*ui, 120);
	float x = 0.0f, y = 0.0f;
	REQUIRE(ui->locate("goals:warm", x, y));
	const lab::View before = ui->view();
	ui->pointer(x, y, false);
	frames(*ui, 3);
	ui->pointer(x, y, true);
	ui->frame(1.0 / 60.0);
	ui->pointer(x, y, false);
	frames(*ui, 10);
	CHECK(ui->view() == before); // one click: nothing moves
	ui->pointer(x, y, true);
	ui->frame(1.0 / 60.0);
	ui->pointer(x, y, false);
	frames(*ui, 2);
	CHECK_FALSE(ui->view() == before); // the second: the view is on its way
}
