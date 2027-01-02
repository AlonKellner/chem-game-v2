// The list's lines stand apart (Stage 1855, GAME_SPEC §13.7; Playtest's picture round of 2026-12-31: the summary of puzzle 1 ran
// into its section's title, and the line that counts the solved lay under the tabs). Over every row of both lists, as the font
// measures it: no text on another, none out of its panel, none on a button that is not its own.
#include "lab/lab.hpp"
#include "lab/text_metrics.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"
#include "reach.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <cmath>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace {

struct Box {
	float x0, y0, x1, y1;
	std::string what;
	bool on(const Box &b) const { return x0 < b.x1 && b.x0 < x1 && y0 < b.y1 && b.y0 < y1; }
	bool has(float x, float y) const { return x >= x0 && x < x1 && y >= y0 && y < y1; }
};

std::optional<std::string> data_file(const std::string &path) {
	return pupil::read("data/" + path);
}

std::unique_ptr<lab::Ui> screen() {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	REQUIRE_MESSAGE(ui->experiments(pupil::read("data/experiments.json"), why, data_file), why);
	REQUIRE_MESSAGE(ui->puzzles(pupil::read("data/puzzles.json"), why, data_file), why);
	ui->frame(1.0 / 60.0);
	return ui;
}

constexpr float PANEL_X = 460.0f, PANEL_Y = 64.0f, PANEL_W = 1000.0f;

// the texts of the open list: each from its first character to its last, a capital's height over its line to a tail's depth under it
std::vector<Box> texts(const lab::DrawList &d, Box &panel) {
	size_t from = d.commands.size();
	for (size_t k = 0; k < d.commands.size(); ++k) {
		const lab::DrawCommand &c = d.commands[k];
		if (c.type == lab::DrawCommand::Rect && c.x == PANEL_X && c.y == PANEL_Y && c.w == PANEL_W && c.h > panel.y1 - panel.y0) { // (the tallest: in look B the tabs' strip, drawn after it, has its corner and its width)
			from = k;
			panel = Box{ c.x, c.y, c.x + c.w, c.y + c.h, "the panel" };
		}
	}
	REQUIRE(from < d.commands.size());
	REQUIRE(panel.y1 - panel.y0 > 800.0f);
	std::vector<Box> out;
	for (size_t k = from; k < d.commands.size(); ++k) {
		const lab::DrawCommand &c = d.commands[k];
		const std::string s = c.type == lab::DrawCommand::Text ? std::string(d.text.c_str() + c.first) : std::string();
		if (s.empty() || !panel.has(c.x, c.y)) {
			continue;
		}
		const auto w = static_cast<float>(lab::typeset::width(s, c.h, c.width == 2.0f ? lab::typeset::Face::Bold : lab::typeset::Face::Regular));
		out.push_back(Box{ c.x, c.y - 0.74f * c.h, c.x + w, c.y + 0.24f * c.h, s });
	}
	return out;
}

// what is wrong on the screen as it stands
std::set<std::string> faults(lab::Ui &ui) {
	Box panel{};
	const std::vector<Box> all = texts(ui.draw(), panel);
	std::vector<Box> buttons;
	for (const lab::a11y::Element &e : ui.elements()) {
		if (e.name.rfind("menu:", 0) == 0 || e.name.rfind("trust:", 0) == 0 || e.name.rfind("summary:", 0) == 0 || e.name == "experiments:search") {
			if (panel.has(e.x + e.w / 2, e.y + e.h / 2) && e.h > 0.0f) {
				buttons.push_back(Box{ e.x, e.y, e.x + e.w, e.y + e.h, e.name });
			}
		}
	}
	std::set<std::string> out;
	for (size_t a = 0; a < all.size(); ++a) {
		for (size_t b = a + 1; b < all.size(); ++b) {
			if (all[a].on(all[b])) {
				out.insert("\"" + all[a].what + "\" lies on \"" + all[b].what + "\"");
			}
		}
		if (all[a].x1 > panel.x1 || all[a].y1 > panel.y1) {
			out.insert("\"" + all[a].what + "\" leaves the panel");
		}
		for (const Box &b : buttons) {
			const bool own = b.has(all[a].x0, (all[a].y0 + all[a].y1) / 2);
			if (own ? all[a].x1 > b.x1 : all[a].on(b)) {
				out.insert("\"" + all[a].what + "\" " + (own ? "is wider than " : "lies on ") + b.what);
			}
		}
	}
	for (size_t a = 0; a < buttons.size(); ++a) {
		for (size_t b = a + 1; b < buttons.size(); ++b) {
			if (buttons[a].on(buttons[b])) {
				out.insert(buttons[a].what + " lies on " + buttons[b].what);
			}
		}
	}
	return out;
}

// the list from its first row to its last, scrolled as a wheel does; which rows were seen
std::set<std::string> read_through(lab::Ui &ui, size_t rows) {
	float x = 0.0f, y = 0.0f;
	REQUIRE(ui.locate("experiments:search", x, y));
	ui.pointer(x, y + 300.0f, false);
	for (int k = 0; k < 200; ++k) {
		ui.pan(0.0f, 84.0f); // (to its top)
	}
	std::set<std::string> seen;
	for (size_t k = 0; k <= rows; ++k) {
		ui.frame(1.0 / 60.0);
		for (const std::string &f : faults(ui)) {
			CHECK_MESSAGE(false, f);
		}
		for (const lab::a11y::Element &e : ui.elements()) {
			if (e.name.rfind("experiment:", 0) == 0) {
				seen.insert(e.name);
			}
		}
		ui.pan(0.0f, -84.0f);
	}
	return seen;
}

void puzzles_shown(lab::Ui &ui, bool puzzles) {
	float x = 0.0f, y = 0.0f;
	if (!ui.locate("experiments:search", x, y)) {
		ui.press("menu:experiments");
		ui.frame(1.0 / 60.0);
	}
	if (ui.locate("menu:puzzles:order", x, y) != puzzles) {
		ui.press(puzzles ? "menu:puzzles" : "menu:list"); // (Stage 1865: a tab each)
		ui.frame(1.0 / 60.0);
	}
	REQUIRE(ui.locate("menu:puzzles:order", x, y) == puzzles);
}

} // namespace

TEST_CASE("list lines: no text of the puzzles' list lies on another or on a button, over all the puzzles; none solved, in order, all solved (Stage 1855)") {
	std::unique_ptr<lab::Ui> ui = screen();
	const size_t count = ui->puzzle_list().size();
	REQUIRE(count >= 80);
	nlohmann::json all = nlohmann::json::array();
	for (const lab::PuzzleView &p : ui->puzzle_list()) {
		all.push_back(p.id);
	}
	for (const nlohmann::json &progress : { nlohmann::json{ { "done", nlohmann::json::array() }, { "in_order", false } }, nlohmann::json{ { "done", nlohmann::json::array() }, { "in_order", true } },
				 nlohmann::json{ { "done", all }, { "in_order", false } } }) {
		nlohmann::json p = progress;
		p["format"] = "chem-progress/1";
		std::string why;
		REQUIRE_MESSAGE(ui->set_progress(p.dump(), why), why);
		ui->frame(1.0 / 60.0);
		puzzles_shown(*ui, true);
		CHECK(read_through(*ui, count).size() == count);
	}
}

TEST_CASE("list lines: nor does one of the experiments' list, whose summaries are longer than their rows (Stage 1855)") {
	std::unique_ptr<lab::Ui> ui = screen();
	const size_t count = nlohmann::json::parse(pupil::read("data/experiments.json")).at("experiments").size();
	puzzles_shown(*ui, false);
	CHECK(read_through(*ui, count).size() == count);
}

TEST_CASE("list lines: puzzle 1's summary is told whole, and the line that counts stands under the tabs, between the search and the order's button (Stage 1855)") {
	std::unique_ptr<lab::Ui> ui = screen();
	puzzles_shown(*ui, true);
	Box panel{};
	std::string said;
	const Box *count = nullptr;
	const std::vector<Box> all = texts(ui->draw(), panel);
	for (const Box &b : all) {
		said += b.what + " ";
		count = b.what.rfind("Puzzles: ", 0) == 0 ? &b : count;
	}
	const std::string summary = nlohmann::json::parse(pupil::read("data/puzzles.json")).at("experiments").at(0).at("summary");
	CHECK_MESSAGE(said.find(summary) != std::string::npos, said);
	REQUIRE(count != nullptr);
	for (const lab::a11y::Element &e : ui->elements()) {
		if (e.name == "menu:packs") {
			CHECK(count->y0 >= e.y + e.h);
		} else if (e.name == "experiments:search") {
			CHECK(count->x0 >= e.x + e.w); // (Stage 1865: beside it, one row)
		} else if (e.name == "menu:puzzles:order") {
			CHECK(count->x1 <= e.x);
		}
	}
}

TEST_CASE("list lines: the order's button and the search, where they stand now, by a hand at a person's pace (Stage 1855)") {
	std::unique_ptr<lab::Ui> ui = screen();
	puzzles_shown(*ui, true);
	float hx = 960.0f, hy = 1000.0f;
	const auto click = [&](const std::string &what) { // half a second's glide, a press of a tenth, a rest
		float x = 0.0f, y = 0.0f;
		REQUIRE_MESSAGE(ui->locate(what, x, y), what);
		for (int f = 1; f <= 30; ++f) {
			ui->pointer(hx + (x - hx) * static_cast<float>(f) / 30.0f, hy + (y - hy) * static_cast<float>(f) / 30.0f, false);
			ui->frame(1.0 / 60.0);
		}
		for (int f = 0; f < 16; ++f) {
			ui->pointer(x, y, f < 6);
			ui->frame(1.0 / 60.0);
		}
		hx = x;
		hy = y;
	};
	const auto value = [&](const std::string &what) {
		for (const lab::a11y::Element &e : ui->elements()) {
			if (e.name == what) {
				return e.value;
			}
		}
		return std::string();
	};
	CHECK(value("menu:puzzles:order").find("off") != std::string::npos);
	click("menu:puzzles:order");
	CHECK(value("menu:puzzles:order").find("on") != std::string::npos);
	click("menu:puzzles:order");
	CHECK(value("menu:puzzles:order").find("off") != std::string::npos);
	click("experiments:search");
	for (const char c : std::string("carry it")) {
		ui->key(lab::Ui::KeyText, static_cast<uint32_t>(c));
		for (int f = 0; f < 8; ++f) {
			ui->frame(1.0 / 60.0);
		}
	}
	float x = 0.0f, y = 0.0f;
	REQUIRE(ui->locate("experiment:carry_safely", x, y));
	for (const std::string &f : faults(*ui)) {
		CHECK_MESSAGE(false, f);
	}
	click("experiment:carry_safely");
	CHECK(ui->experiment() == "carry_safely");
}
