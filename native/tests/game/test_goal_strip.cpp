// (Stage 1513, GAME_SPEC §13.5 "The goal strip"; the user's q1559: B, the corner stack, dark chips, a percent, only the
// goals handed in) a bench's handed-in goals on the HUD, and the lab's one change under it: a handed-in amount
// measured from an empty slot's 0
#include "lab/lab.hpp"
#include "lab/play.hpp"
#include "lab/text_metrics.hpp"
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
	CHECK(x == doctest::Approx(12.0f + 176.0f)); // the corner list: at x 12, its top at y 76, rows 22 high; (Stage 1758: 352 wide, 40 px more than main's 312, for the percent)
	CHECK(y == doctest::Approx(76.0f + 11.0f));
	float gx = 0.0f, gy = 0.0f;
	REQUIRE(ui->locate("goals:grit", gx, gy));
	CHECK(gx == doctest::Approx(x));
	CHECK(gy == doctest::Approx(y + 27.0f)); // (5 px apart, Stage 1772)
	CHECK(drawn_at(*ui, "the copper, pure", 12.0f + 48.0f, 76.0f + 16.0f));
	CHECK(drawn(*ui, "#1"));
	// handed in: told at once (the target), drawn by frames (the fill eased, never a jump)
	hand_in(*ui, "dish", 1);
	hand_in(*ui, "sand", 2);
	ui->frame(1.0 / 60.0);
	CHECK(element(*ui, "goals:red")->value == "60 %");
	CHECK(element(*ui, "goals:grit")->value == "met");
	frames(*ui, 60);
	CHECK(element(*ui, "goals:red")->value == "60 %");
	// the share is DRAWN as the row's lower edge filling up (Stage 1772: 0.6 of its track, within 2 px: as a share of what is drawn the tolerance is tighter now, 2/310 against 2/40)...
	float fill = 0.0f;
	const float track = 352.0f - 40.0f - 2.0f;
	for (const lab::DrawCommand &c : ui->draw().commands) {
		if (c.type == lab::DrawCommand::Rect && c.h > 3.5f && c.h < 4.5f && c.x > 12.0f + 40.0f && c.x < 12.0f + 44.0f && c.y > 76.0f + 15.0f && c.y < 76.0f + 22.0f && (c.color & 0xffu) > 0x80u && c.w < track - 1.0f) {
			fill = std::max(fill, c.w);
		}
	}
	CHECK_MESSAGE(std::fabs(fill - 0.6f * track) < 2.0f, "the red row's lower edge fill is " << fill << " px of " << track);
	// ...and in its hover card once the pointer rests on the row and the card stands
	ui->pointer(x, y, false);
	frames(*ui, 30);
	CHECK(drawn(*ui, "#1: 60 %"));
	ui->pointer(960.0f, 540.0f, false);
	frames(*ui, 30);
	CHECK_FALSE(drawn(*ui, "#1: 60 %"));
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
	CHECK_FALSE(drawn_at(*ui, "the copper, pure", 12.0f + 48.0f, 76.0f + 16.0f)); // the chip faded out under Storage (its slot shows it)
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
	CHECK(drawn_at(*ui, "the copper, pure", 12.0f + 48.0f, cy - 11.0f + 16.0f));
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
	// by frames: part-way views are drawn, each frame's step small, and it stops with the vessel nearer the room's middle
	float cx0 = 0.0f, cy0 = 0.0f, cx1 = 0.0f, cy1 = 0.0f;
	REQUIRE(ui->locate("item:cup", cx0, cy0));
	lab::View was = ui->view();
	int part = 0;
	float biggest = 0.0f;
	for (int f = 0; f < 90; ++f) {
		ui->frame(1.0 / 60.0);
		const lab::View now = ui->view();
		biggest = std::max(biggest, std::fabs(now.x - was.x));
		part += now != was ? 1 : 0;
		was = now;
	}
	CHECK(part >= 8); // (a jump is one frame)
	CHECK(biggest < 600.0f);
	frames(*ui, 30);
	CHECK(ui->view() == was); // at rest
	REQUIRE(ui->locate("item:cup", cx1, cy1));
	const float d0 = std::hypot(cx0 - 960.0f, cy0 - 540.0f), d1 = std::hypot(cx1 - 960.0f, cy1 - 540.0f);
	CHECK_MESSAGE(d1 < d0 + 1.0f, "the vessel went from " << d0 << " to " << d1 << " px from the middle");
}

TEST_CASE("goal strip: the pointer moving from one row to the next crossfades their cards: the first fades out as the second comes in, no frame's jump (Stage 1722, review)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(copper_bench(), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	frames(*ui, 30);
	float x1 = 0.0f, y1 = 0.0f, x2 = 0.0f, y2 = 0.0f;
	REQUIRE(ui->locate("goals:red", x1, y1));
	REQUIRE(ui->locate("goals:grit", x2, y2));
	ui->pointer(x1, y1, false);
	frames(*ui, 20);
	const auto strength = [&](const std::string &words) {
		float most = 0.0f;
		const lab::DrawList &d = ui->draw();
		for (const lab::DrawCommand &c : d.commands) {
			if (c.type == lab::DrawCommand::Text && std::string(d.text.c_str() + c.first) == words) {
				most = std::max(most, static_cast<float>(c.color & 0xffu) / 255.0f);
			}
		}
		return most;
	};
	CHECK(strength("#1: open") > 0.9f);
	float was1 = 1.0f, was2 = 0.0f;
	int part = 0;
	ui->pointer(x2, y2, false);
	for (int f = 0; f < 20; ++f) {
		ui->frame(1.0 / 60.0);
		const float a = strength("#1: open"), b = strength("#2: open");
		CHECK_MESSAGE(std::fabs(a - was1) < 0.4f, "the first card went " << was1 << " to " << a << " in one frame");
		CHECK_MESSAGE(std::fabs(b - was2) < 0.4f, "the second card went " << was2 << " to " << b << " in one frame");
		part += a > 0.05f && a < 0.95f && b > 0.05f ? 1 : 0;
		was1 = a;
		was2 = b;
	}
	CHECK(part >= 2); // both are on the screen part-way together
	CHECK(was1 < 0.05f);
	CHECK(was2 > 0.9f);
}

TEST_CASE("goal strip: a vessel's goal on a bench that keeps what its cups hold secret tells open, not met or met, never a count of terms or a percent (Stage 1722, review)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/puzzles/acid_or_water.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	frames(*ui, 30);
	int rows = 0;
	for (const lab::a11y::Element &e : ui->elements()) {
		if (e.name.rfind("goals:", 0) == 0) {
			++rows;
			CHECK_MESSAGE((e.value == "open" || e.value == "not met" || e.value == "met"), e.name << " reads " << e.value);
		}
	}
	CHECK(rows >= 2);
}

TEST_CASE("goal strip: a player's zoom, pan or grab ends a double click's easing of the view at once: the two never pull against each other (Stage 1722, review)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(copper_bench(), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	frames(*ui, 30);
	float x = 0.0f, y = 0.0f;
	REQUIRE(ui->locate("goals:warm", x, y));
	for (const char *how : { "zoom", "zoom out", "pan" }) {
		ui->zoom(960.0f, 540.0f, std::string(how) == "zoom out" ? 4.0f : 1.0f); // (a zoom out from well above the grid's floor has no pull to pay) away from the vessel, so the double click has somewhere to go
		frames(*ui, 40);
		ui->pan(400.0f, 0.0f);
		frames(*ui, 40);
		ui->pointer(x, y, false);
		frames(*ui, 20);
		for (int k = 0; k < 2; ++k) {
			ui->pointer(x, y, true);
			ui->frame(1.0 / 60.0);
			ui->pointer(x, y, false);
			ui->frame(1.0 / 60.0);
		}
		frames(*ui, 3);
		const lab::View moving = ui->view();
		frames(*ui, 3);
		REQUIRE_MESSAGE(!(ui->view() == moving), how << ": the double click's ease did not start (nothing to cancel)");
		if (std::string(how) == "zoom") {
			ui->zoom(960.0f, 540.0f, 1.3f); // (Stage 1669: a zoom in; a zoom out is pulled onto the grid over a quarter second, an ease of its own)
		} else if (std::string(how) == "zoom out") {
			ui->zoom(960.0f, 540.0f, 0.8f); // (held by main: a zoom out above the grid's floor ends the ease too)
		} else {
			ui->pan(30.0f, 0.0f);
		}
		ui->frame(1.0 / 60.0);
		const lab::View theirs = ui->view();
		frames(*ui, 20);
		CHECK_MESSAGE(ui->view() == theirs, how << ": the ease went on pulling the view after the player's own hand moved it");
	}
}

TEST_CASE("goal strip: a shipped puzzle's row element tells the goal's name and then its label, \"name: label\" (Stage 1722)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/puzzles/lighter.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	frames(*ui, 30);
	const std::optional<lab::a11y::Element> row = element(*ui, "goals:lighter");
	REQUIRE(row);
	CHECK(row->label == "what is on the scales 2 g lighter: 2 g lighter, 49 g water kept");
}

// (Stage 1722, the inbox's ruling on request 1986) the list is as wide as its widest label, in the screen's own font: over EVERY
// goal of every shipped puzzle, the row's words are drawn whole (never cut, none ending in "..." or the ellipsis) and sit within
// the row's own box, before its bar. (The design's pixel space: the interface scale and window size move all of it alike.)
TEST_CASE("goal strip: every shipped puzzle's every goal row shows its label whole, inside its box, none ending in \"...\" (Stage 1722)") {
	const nlohmann::json all = nlohmann::json::parse(pupil::read("data/puzzles.json"));
	int rows = 0, widest = 0;
	std::vector<std::pair<std::string, std::string>> benches; // (path, bench text)
	for (const nlohmann::json &p : all["experiments"]) {
		const std::string path = p["bench"];
		benches.emplace_back(path, pupil::read("data/" + path));
	}
	{ // (Stage 1772, the Judge) one bench made more, its goal's label about 400 px: no puzzle needs the list to grow now, and the growth is still tested
		nlohmann::json made = nlohmann::json::parse(copper_bench());
		made["goals"][0]["label"] = "MMMMMMMMMMWWWWWWWWWWMMMMMMMMMMWWWWWWWWWW";
		benches.emplace_back("(made: a long label)", made.dump());
	}
	for (const auto &[path, bench_text] : benches) {
		std::string why;
		std::unique_ptr<lab::Ui> ui = lab::Ui::open(bench_text, why);
		REQUIRE_MESSAGE(ui != nullptr, path << ": " << why);
		frames(*ui, 40);
		const lab::DrawList &d = ui->draw();
		for (const lab::a11y::Element &e : ui->elements()) {
			if (e.name.rfind("goals:", 0) != 0) {
				continue;
			}
			// the row's words: the label of the bench's goal (else its name), as the element's name carries them after the goal's name
			std::string words;
			const nlohmann::json bench = nlohmann::json::parse(bench_text);
			for (const nlohmann::json &g : bench["goals"]) {
				if (("goals:" + g["id"].get<std::string>()) == e.name) {
					words = g.value("label", g.value("name", std::string()));
				}
			}
			if (words.empty()) { // (a row the lab makes itself, not a bench's goal: the gear's)
				continue;
			}
			++rows;
			float text_x = -1.0f;
			for (const lab::DrawCommand &c : d.commands) {
				if (c.type == lab::DrawCommand::Text && std::string(d.text.c_str() + c.first) == words) {
					text_x = c.x;
				}
			}
			CHECK_MESSAGE(text_x >= 0.0f, path << ": " << e.name << " is drawn whole: " << words);
			CHECK_MESSAGE((words.size() < 3 || words.substr(words.size() - 3) != "..."), path << " " << words);
			if (text_x < 0.0f) {
				continue;
			}
			// its box: the widest Rect command that starts 48 px left of its words and is as tall as a row
			float box_w = 0.0f;
			for (const lab::DrawCommand &c : d.commands) {
				if (c.type == lab::DrawCommand::Rect && std::abs(c.x - (text_x - 48.0f)) < 1.5f && c.h >= 21.0f && c.h <= 23.0f) {
					box_w = std::max(box_w, c.w);
				}
			}
			const float need = 48.0f + static_cast<float>(lab::typeset::width(words, 13.0f)) + 64.0f; // (Stage 1772: the tab and gap 48, the share and its gap 64)
			CHECK_MESSAGE(box_w + 0.5f >= need, path << ": " << words << " needs " << need << " px, its row is " << box_w);
			widest = std::max(widest, static_cast<int>(need));
		}
	}
	CHECK(rows > 100);
	CHECK(widest > 352); // some label is wider than the new row: the list grew to it (Stage 1758: 352, was 312)
}

TEST_CASE("goal strip: the hover card tells the label, each term with its limit, and what is there now; a secret bench's card keeps name and state (Stage 1722)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(copper_bench(), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	frames(*ui, 30);
	float x = 0.0f, y = 0.0f;
	REQUIRE(ui->locate("goals:warm", x, y));
	ui->pointer(x, y, false);
	frames(*ui, 30);
	const auto has = [&](const std::string &part) {
		const lab::DrawList &d = ui->draw();
		for (const lab::DrawCommand &c : d.commands) {
			if (c.type == lab::DrawCommand::Text && std::string(d.text.c_str() + c.first).find(part) != std::string::npos && (c.color & 0xffu) != 0) {
				return true;
			}
		}
		return false;
	};
	CHECK(has("the cup warm"));
	CHECK(has("above 40"));
	CHECK(has("now "));
	CHECK(has("#3: "));
}

// (Stage 1722, review) a card on a secret bench, or on a bench that hides live values, tells no limit and no "now"
TEST_CASE("goal strip: a secret bench's card and a bench with card_values false keep name and state: no limit, no \"now\" (Stage 1722)") {
	struct Bench {
		std::string json;
		std::string row;
	};
	std::vector<Bench> benches;
	benches.push_back({ pupil::read("data/puzzles/acid_or_water.json"), "" });
	nlohmann::json hidden = nlohmann::json::parse(copper_bench());
	hidden["limits"]["card_values"] = false;
	benches.push_back({ hidden.dump(), "goals:warm" });
	for (const Bench &b : benches) {
		std::string why;
		std::unique_ptr<lab::Ui> ui = lab::Ui::open(b.json, why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		frames(*ui, 30);
		std::string row = b.row;
		if (row.empty()) {
			for (const lab::a11y::Element &e : ui->elements()) {
				if (e.name.rfind("goals:", 0) == 0) {
					row = e.name;
					break;
				}
			}
		}
		float x = 0.0f, y = 0.0f;
		REQUIRE(ui->locate(row, x, y));
		ui->pointer(x, y, false);
		frames(*ui, 30);
		bool state = false;
		const lab::DrawList &d = ui->draw();
		for (const lab::DrawCommand &c : d.commands) {
			if (c.type != lab::DrawCommand::Text || (c.color & 0xffu) == 0) {
				continue;
			}
			const std::string t = d.text.c_str() + c.first;
			CHECK_MESSAGE(t.find("now ") == std::string::npos, row << ": " << t);
			if (b.row.empty()) { // a secret bench: no limit either (an amount would tell)
				CHECK_MESSAGE(t.find("at least") == std::string::npos, row << ": " << t);
				CHECK_MESSAGE(t.find("above ") == std::string::npos, row << ": " << t);
			}
			state = state || (t.rfind("#", 0) == 0 && t.find(": ") != std::string::npos); // the card's own line "#k: state"
		}
		CHECK_MESSAGE(state, row << " shows its state line");
		if (b.row.empty()) { // the goal's name leads the secret card
			int named = 0; // the row (no label: its name) and the card each draw the name whole
			for (const lab::DrawCommand &c : d.commands) {
				named += c.type == lab::DrawCommand::Text && (c.color & 0xffu) != 0 && std::string(d.text.c_str() + c.first) == "the acid, and nothing in it" ? 1 : 0;
			}
			CHECK_MESSAGE(named >= 2, row << " shows its name on the row and on the card");
		}
	}
}

TEST_CASE("goal strip: a limit's words are true: a person's bar in %, a small amount with its digits (Stage 1722)") {
	lab::Quantity hands;
	hands.what = "hands";
	CHECK(lab::shown(hands, 0.99) == "99 %");
	CHECK(lab::shown(hands, 0.985) == "98.5 %");
	CHECK(lab::shown(hands, 0.9895) == "98.9 %");
	CHECK(lab::shown(hands, 0.285) == "28.5 %"); // 28.499999999999996 in doubles
	lab::Quantity dye;
	dye.what = "blue_dye";
	dye.measure = "mol";
	CHECK(lab::shown(dye, 4.5e-6).find("0.00000") == std::string::npos);
	CHECK(lab::shown(dye, 0.045) == "0.04500 mol");
}

TEST_CASE("goal strip: a card tells a yes/no term as yes or no, never \"at least 1.00\" (Stage 1722)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("native/tests/data/carry_safely_main_1799.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	frames(*ui, 30);
	float x = 0.0f, y = 0.0f;
	REQUIRE(ui->locate("goals:gear_on", x, y));
	ui->pointer(x, y, false);
	frames(*ui, 30);
	bool yes = false;
	const lab::DrawList &d = ui->draw();
	for (const lab::DrawCommand &c : d.commands) {
		if (c.type == lab::DrawCommand::Text && (c.color & 0xffu) != 0) {
			const std::string t = d.text.c_str() + c.first;
			CHECK_MESSAGE(t.find("at least worn") == std::string::npos, t);
			yes = yes || t.find(": yes") != std::string::npos;
		}
	}
	CHECK(yes);
	REQUIRE(ui->locate("goals:empty_on_a", x, y));
	ui->pointer(x, y, false);
	frames(*ui, 30);
	bool mark = false;
	const lab::DrawList &e = ui->draw();
	for (const lab::DrawCommand &c : e.commands) {
		if (c.type == lab::DrawCommand::Text && (c.color & 0xffu) != 0) {
			const std::string t = e.text.c_str() + c.first;
			mark = mark || t.find("on mark spot_a: yes") != std::string::npos;
			CHECK_MESSAGE(t.find("at least 1.00") == std::string::npos, t);
		}
	}
	CHECK(mark);
}

// (Stage 1804, the Judge 01-01) a plate under the bars' panel points at what its goal is about: the tip of each arrow lies within the
// bars' panel (or over the gear), never beside it, where #5's arrow once pointed at the clock
TEST_CASE("goal look: each plate's arrow ends within the panel it points at (Stage 1804)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("native/tests/data/carry_safely_main_1799.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	frames(*ui, 90);
	float lo = 1e9f, hi = -1e9f;
	for (const char *b : { "safety:lungs", "safety:eyes", "safety:body", "safety:hands" }) {
		float x = 0.0f, y = 0.0f;
		REQUIRE(ui->locate(b, x, y));
		lo = std::min(lo, x);
		hi = std::max(hi, x);
	}
	int tips = 0;
	for (const lab::DrawCommand &c : ui->draw().commands) { // the arrow head's two strokes: 4 across, 6 down, meeting at the tip
		if (c.type == lab::DrawCommand::Line && std::fabs(c.width - 1.5f) < 0.01f && std::fabs(std::fabs(c.w - c.x) - 4.0f) < 0.01f && std::fabs(c.h - c.y - 6.0f) < 0.01f) {
			++tips;
			CHECK_MESSAGE((c.x >= lo - 40.0f && c.x <= hi + 40.0f), "an arrow's tip at " << c.x << " beside the bars' panel (" << lo << ".." << hi << ")");
		}
	}
	CHECK(tips >= 2); // the self-test: there are arrows to hold
}

// (Stage 1772, the user's pick "C") the checklist's row and the bench's label of one goal are ONE drawing: a blue tab (the
// row's 40 px, the label's 50) with the target sign and #n, a white field, and the lower edge a track that fills up
TEST_CASE("goal look: the row of the checklist and the label on the bench are one drawing: a blue tab with its #n, a white field, a lower edge that fills up (Stage 1772)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("native/tests/data/carry_safely_main_1799.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	frames(*ui, 90);
	const lab::DrawList &d = ui->draw();
	const auto count = [&](float w, float h, uint32_t colour) {
		int n = 0;
		for (const lab::DrawCommand &c : d.commands) {
			n += c.type == lab::DrawCommand::Rect && std::fabs(c.w - w) < 0.6f && std::fabs(c.h - h) < 0.6f && (c.color >> 8) == (colour >> 8) ? 1 : 0;
		}
		return n;
	};
	CHECK(count(40.0f, 22.0f, 0x1f6ba5ffu) == 5); // the checklist's four rows' tabs (Stage 1799: and the gear goal's plate under the bars' panel, meant)
	CHECK(count(50.0f, 30.0f, 0x1f6ba5ffu) >= 2); // the labels on the bench: the beaker's and the hot water's
	int tracks = 0;
	for (const lab::DrawCommand &c : d.commands) {
		tracks += c.type == lab::DrawCommand::Rect && std::fabs(c.h - 4.0f) < 0.1f && (c.color >> 8) == 0xd9e5f0u && c.w > 200.0f ? 1 : 0;
	}
	CHECK(tracks >= 6); // a track under each row (310 px) and each label
	for (const lab::DrawCommand &c : d.commands) { // and none of the old second line or tick box on a goal's label
		CHECK_FALSE((c.type == lab::DrawCommand::Rect && std::fabs(c.w - 16.0f) < 0.1f && std::fabs(c.h - 16.0f) < 0.1f && c.y > 400.0f && c.color == 0xffffffffu));
	}
}

// (Stage 1772, rules 2 and 3 of the TDD) met: a green tab and "done"; the pointer on a row: its edge goes orange; on the bench's label of a goal: the row's
TEST_CASE("goal look: a met goal's tab is green and says done; the pointer on a row, or on the goal's label on the bench, makes the row's edge orange (Stage 1772)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(copper_bench(), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	frames(*ui, 30);
	const auto has = [&](lab::DrawCommand::Type type, uint32_t colour) {
		for (const lab::DrawCommand &c : ui->draw().commands) {
			if (c.type == type && (c.color >> 8) == (colour >> 8) && (c.color & 0xffu) == 0xffu) {
				return true;
			}
		}
		return false;
	};
	CHECK_FALSE(has(lab::DrawCommand::Rect, 0x1d8a3affu)); // nothing met: no green tab
	hand_in(*ui, "dish", 1);
	hand_in(*ui, "sand", 2); // (the sand's goal is the one met)
	frames(*ui, 90);
	CHECK(has(lab::DrawCommand::Rect, 0x1d8a3affu)); // the sand's goal met: its tab green (the dish's stands at 60 %)
	CHECK(drawn(*ui, "done"));
	CHECK_FALSE(has(lab::DrawCommand::Outline, 0xe8832affu)); // nothing lit
	float x = 0.0f, y = 0.0f;
	REQUIRE(ui->locate("goals:red", x, y));
	ui->pointer(x, y, false);
	frames(*ui, 30);
	CHECK(has(lab::DrawCommand::Outline, 0xe8832affu)); // the row under the pointer: an orange edge
	ui->pointer(900.0f, 900.0f, false);
	frames(*ui, 60);
	CHECK_FALSE(has(lab::DrawCommand::Outline, 0xe8832affu));
	// the bench's label of a goal lights its row: carry_safely's labels are goals
	std::unique_ptr<lab::Ui> carry = lab::Ui::open(pupil::read("native/tests/data/carry_safely_main_1799.json"), why);
	REQUIRE_MESSAGE(carry != nullptr, why);
	frames(*carry, 90);
	float lx = 0.0f, ly = 0.0f;
	for (const lab::DrawCommand &c : carry->draw().commands) {
		if (c.type == lab::DrawCommand::Rect && std::fabs(c.w - 50.0f) < 0.6f && std::fabs(c.h - 30.0f) < 0.6f) {
			lx = c.x + c.w / 2.0f; // (Stage 1790: on the tab itself: a label under its foot may stand in its short form, the tab alone)
			ly = c.y + c.h / 2.0f;
		}
	}
	REQUIRE(lx > 0.0f);
	carry->pointer(lx, ly, false);
	frames(*carry, 30);
	bool lit = false;
	for (const lab::DrawCommand &c : carry->draw().commands) {
		lit = lit || (c.type == lab::DrawCommand::Outline && (c.color >> 8) == (0xe8832affu >> 8) && c.h > 21.0f && c.h < 23.0f);
	}
	CHECK(lit);
}

// (Stage 1772, the review's major) a label under an open panel is not painted and lights no row: the pointer on the panel over it is the panel's
TEST_CASE("goal look: the pointer over a goal's label that an open panel covers lights no row (Stage 1772)") {
	{ // (Stage 1781) the labels stand aside from an open panel: the pointer where one stood, on the panel, lights no row; a control with the panel shut
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("native/tests/data/carry_safely_main_1799.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	frames(*ui, 90);
	const auto tabs = [&](lab::Ui &u) { // the labels' tabs (30 px high)
		std::vector<std::pair<float, float>> at;
		for (const lab::DrawCommand &c : u.draw().commands) {
			if (c.type == lab::DrawCommand::Rect && std::fabs(c.w - 50.0f) < 0.6f && std::fabs(c.h - 30.0f) < 0.6f) {
				at.push_back({ c.x + c.w / 2.0f, c.y + c.h / 2.0f });
			}
		}
		return at;
	};
	const auto row_lit = [&](lab::Ui &u) {
		for (const lab::DrawCommand &c : u.draw().commands) {
			if (c.type == lab::DrawCommand::Outline && (c.color >> 8) == (0xe8832affu >> 8) && c.h > 21.0f && c.h < 23.0f) {
				return true;
			}
		}
		return false;
	};
	const std::vector<std::pair<float, float>> before = tabs(*ui);
	REQUIRE(!before.empty());
	ui->pointer(before[0].first, before[0].second, false); // the control: the panel shut, the pointer on a label lights its row
	frames(*ui, 30);
	CHECK_MESSAGE(row_lit(*ui), "the control: the pointer on a label with no panel lit no row");
	ui->pointer(900.0f, 900.0f, false);
	frames(*ui, 30);
	REQUIRE(ui->press("booknote:supplies")); // (the cabinet, at the left)
	frames(*ui, 90);
	const std::vector<std::pair<float, float>> after = tabs(*ui);
	lab::a11y::Element cabinet; // (Stage 1781) a label no longer waits under the panel: it stands aside, clear of it; what was under it is where the old label was
	for (const lab::a11y::Element &e : ui->elements()) {
		if (e.name == "cabinet") {
			cabinet = e;
		}
	}
	REQUIRE(cabinet.w > 0.0f);
	int covered = 0;
	for (const auto &[bx, by] : before) {
		bool still = false;
		for (const auto &[ax, ay] : after) {
			still = still || (std::fabs(ax - bx) < 1.0f && std::fabs(ay - by) < 1.0f);
		}
		if (still || bx > cabinet.x + cabinet.w) {
			continue;
		}
		++covered; // (the panel lies over where a label stood: the pointer there lights no row)
		ui->pointer(bx, by, false);
		frames(*ui, 30);
		CHECK_MESSAGE(!row_lit(*ui), "the pointer at " << bx << "," << by << " on the panel over a label lit a row");
		ui->pointer(900.0f, 900.0f, false);
		frames(*ui, 30);
	}
	CHECK_MESSAGE(covered > 0, "no label stood under the panel: the case did not reach what it holds");
	}
}

// (Stage 1772, the review's blocker) in the author mode the strip has no rows, and a vessel's goal label stands on the bench all the same: it draws no
// "#n" (there is none), and its tick and lost share come from the label itself, so a goal met at the opening is a green tab
TEST_CASE("goal look: in the author mode a goal's label on the bench draws no #n and is green once its goal is met, from the label's own tick (Stage 1772)") {
	nlohmann::json bench = nlohmann::json::parse(copper_bench());
	bench["goals"][2]["terms"][0]["compare"] = "above";
	bench["goals"][2]["terms"][0]["value"] = -100; // the cup is above -100 C from the first: met
	const nlohmann::json catalogue = { { "format", "chem-experiments/1" }, { "experiments", { { { "id", "copper" }, { "title", "Copper" }, { "bench", bench } } } } };
	pupil::Pupil p;
	std::string why;
	REQUIRE_MESSAGE(p.ui->experiments(catalogue.dump(), why), why);
	REQUIRE_MESSAGE(p.ui->author("copper", why), why);
	REQUIRE(p.ui->authoring());
	p.frames(90);
	CHECK(p.ui->elements().size() > 0);
	for (const lab::a11y::Element &e : p.ui->elements()) {
		CHECK_MESSAGE(e.name.rfind("goals:", 0) != 0, e.name << ": the author mode's strip has no rows");
	}
	CHECK(drawn(*p.ui, "the cup warm")); // (the label stands, its words without a number)
	CHECK_FALSE(drawn(*p.ui, "#0"));
	CHECK_FALSE(drawn(*p.ui, "#3"));
	bool green = false;
	for (const lab::DrawCommand &c : p.ui->draw().commands) {
		green = green || (c.type == lab::DrawCommand::Rect && std::fabs(c.w - 50.0f) < 0.6f && std::fabs(c.h - 30.0f) < 0.6f && (c.color >> 8) == (0x1d8a3affu >> 8));
	}
	CHECK(green);
}
