// The notebook's reaction log (GAME_SPEC §13.29, docs/TDD_1173_REACTION_LOG_AND_METAL_CHART.md): each net process seen
// running, once, with its equation and heat, kept with progress, shown as rows of text runs (the arrow a drawn mark),
// newest first, scrolled with no frame's jump.
#include "lab/lab.hpp"
#include "lab/reaction_log.hpp"
#include "lab/tables.hpp"
#include "lab/text_spans.hpp"
#include "lab/ui.hpp"
#include "reach.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace {

using lab::typeset::Mark;
using lab::typeset::Run;

// a flask of 1 M hydrochloric acid and a jar of chalk (Stage 1165's bench)
const char *const CHALK_BENCH = R"({"format": "chem-bench/2", "room": {"celsius": 20}, "items": [
	{"id": "flask", "at": [0, 0], "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100, "contents": {"water": {"g": 100}, "hydrochloric_acid_aq": {"mol": 0.1}}},
	{"id": "jar", "at": [10, 0], "kind": "vessel", "volume_ml": 100, "wall": "glass", "wall_g": 60, "loss": 0.9, "contents": {"calcium_carbonate": {"g": 20, "particles": 20000}}}]})";

std::unique_ptr<lab::Ui> screen() {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(CHALK_BENCH, why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->frame(1.0 / 60.0);
	return ui;
}

void must(lab::Ui &ui, const std::string &command) {
	std::string why;
	REQUIRE_MESSAGE(ui.lab().command(command, why), command << ": " << why);
}

std::optional<lab::a11y::Element> element(lab::Ui &ui, const std::string &name) {
	for (const lab::a11y::Element &e : ui.elements()) {
		if (e.name == name) {
			return e;
		}
	}
	return std::nullopt;
}

// the element whose words begin so (a row of the log, wherever it now stands)
std::optional<lab::a11y::Element> row_saying(lab::Ui &ui, const std::string &start) {
	for (const lab::a11y::Element &e : ui.elements()) {
		if (e.name.rfind("notebook:reaction:", 0) == 0 && e.value.rfind(start, 0) == 0) {
			return e;
		}
	}
	return std::nullopt;
}

nlohmann::json logged(lab::Ui &ui) {
	const nlohmann::json p = nlohmann::json::parse(ui.progress());
	return p.contains("reactions") ? p.at("reactions") : nlohmann::json::array();
}

// the cursor carried a frame at a time to a name, then a click (the inbox's 1113: new controls at a person's pace)
struct Hand {
	lab::Ui &ui;
	float x = 960.0f, y = 540.0f;
	void to(const std::string &what) {
		float tx = 0.0f, ty = 0.0f;
		float cx = 0.0f, cy = 0.0f; // (Stage 779) a control in the clock's menu: the hand rests on its pill first, as a person's does
		if (!ui.locate(what, tx, ty) && ui.locate("booknote:clock", cx, cy)) {
			for (int f = 1; f <= 24; ++f) {
				const float s = static_cast<float>(f) / 24.0f;
				ui.pointer(x + (cx - x) * s, y + (cy - y) * s, false);
				ui.frame(1.0 / 60.0);
			}
			for (int f = 0; f < 24; ++f) {
				ui.frame(1.0 / 60.0);
			}
			x = cx;
			y = cy;
		}
		REQUIRE_MESSAGE(reach::locate(ui, what, tx, ty), "not on the screen: " << what);
		for (int f = 1; f <= 30; ++f) {
			const float s = static_cast<float>(f) / 30.0f;
			ui.pointer(x + (tx - x) * s, y + (ty - y) * s, false);
			ui.frame(1.0 / 60.0);
		}
		x = tx;
		y = ty;
	}
	void click(const std::string &what) {
		to(what);
		ui.pointer(x, y, true);
		ui.frame(1.0 / 60.0);
		ui.pointer(x, y, false);
		ui.frame(1.0 / 60.0);
	}
};

// rows of the log for progress: `n` made-up processes, the oldest first
std::string progress_with(int n) {
	nlohmann::json rows = nlohmann::json::array();
	for (int k = 0; k < n; ++k) {
		rows.push_back({ { "equation", "A" + std::to_string(k) + "(aq) + B(aq) -> C(s)" }, { "heat_kj_mol", -10.0 - k }, { "vessel", "cup" }, { "bench", "" }, { "ticks", k * 60000000 } });
	}
	return nlohmann::json{ { "format", "chem-progress/1" }, { "done", nlohmann::json::array() }, { "reactions", rows } }.dump();
}

} // namespace

TEST_CASE("the reaction log: an equation's runs, its arrow a mark whose width is part of the line's measured width; TX1 holds (Stage 1173)") {
	const std::vector<Run> runs = lab::equation_runs("CaCO3(s) + 2 HCl(aq) -> CO2(g) + CaCl2(aq) + H2O(l)", 0xffffffffu, lab::builtin_table());
	const auto arrow = std::find_if(runs.begin(), runs.end(), [](const Run &r) { return r.mark == Mark::Arrow; });
	REQUIRE(arrow != runs.end());
	CHECK(arrow->text.empty());
	CHECK(std::count_if(runs.begin(), runs.end(), [](const Run &r) { return r.mark == Mark::Arrow; }) == 1);
	// its counts lowered, its coefficient glued to its formula, its phase after
	CHECK(std::any_of(runs.begin(), runs.end(), [](const Run &r) { return r.text == "3" && r.level == 1; }));
	CHECK(std::any_of(runs.begin(), runs.end(), [](const Run &r) { return r.text == "(aq)" && r.glued; }));
	const auto two = std::find_if(runs.begin(), runs.end(), [](const Run &r) { return r.text == "2"; });
	REQUIRE(two != runs.end());
	CHECK((two + 1)->glued);
	CHECK((two + 1)->text == "HCl");
	// the mark's width: its fixed ems at its size, counted in the line's width and in each placing after it
	const float size = 15.0f;
	CHECK(lab::typeset::width_of(*arrow, size) == doctest::Approx(lab::typeset::ARROW_EM * size).epsilon(0.01));
	double sum = 0.0;
	for (const Run &r : runs) {
		sum += static_cast<double>(r.gap_em) * size + (r.mark == Mark::Arrow ? lab::typeset::width_of(r, size) : lab::typeset::width(r.text, lab::typeset::size_of(r, size), r.face));
	}
	CHECK(lab::typeset::width_of(runs, size) == doctest::Approx(sum));
	const std::vector<lab::typeset::Placed> laid = lab::typeset::lay(runs, 100.0f, 200.0f, size);
	CHECK(lab::typeset::check_TX1(runs, laid, 100.0f, size).empty());
	const size_t a = static_cast<size_t>(arrow - runs.begin());
	CHECK(laid[a + 1].x == doctest::Approx(laid[a].x + laid[a].w));
	CHECK(laid[a].w == doctest::Approx(lab::typeset::width_of(*arrow, size)));
	// TX1 fires where the mark is laid narrower than its ems
	std::vector<lab::typeset::Placed> narrow = laid;
	narrow[a].w -= 3.0f;
	CHECK(lab::typeset::check_TX1(runs, narrow, 100.0f, size).rfind("TX1", 0) == 0);
	// the arrow is drawn within its box: its shaft, then its head
	const lab::typeset::ArrowShape s = lab::typeset::arrow_of(laid[a]);
	CHECK(s.x0 > laid[a].x);
	CHECK(s.x1 < laid[a].x + laid[a].w);
	CHECK(s.hx < s.x1);
	CHECK(s.y < laid[a].y);
	// wrapped, the mark is a word of its own: never split, its width in the line it is on
	for (const std::vector<Run> &line : lab::typeset::wrap(runs, size, 160.0f)) {
		CHECK(lab::typeset::width_of(line, size) <= 160.0 + lab::typeset::width_of(*arrow, size));
	}
	// an ion's charge as chem::written puts it, back in the table's spelling
	CHECK(lab::table_formula("Ca2+", lab::builtin_table()) == "Ca+2");
	CHECK(lab::table_formula("SO4 2-", lab::builtin_table()) == "SO4-2");
	CHECK(lab::table_formula("H+", lab::builtin_table()) == "H+1");
	CHECK(lab::table_formula("HCO3-", lab::builtin_table()) == "HCO3-1");
	CHECK(lab::table_formula("CO2", lab::builtin_table()) == "CO2");
}

TEST_CASE("the reaction log: kept with progress, written only when it holds a row; an old file is written back as it was; a broken one refused (Stage 1173)") {
	std::unique_ptr<lab::Ui> ui = screen();
	CHECK(ui->progress() == R"({"done":[],"format":"chem-progress/1"})");
	std::string why;
	REQUIRE_MESSAGE(ui->set_progress(R"({"format": "chem-progress/1", "done": ["a"]})", why), why);
	CHECK(ui->progress() == R"({"done":["a"],"format":"chem-progress/1"})");
	const std::string two = progress_with(2);
	REQUIRE_MESSAGE(ui->set_progress(two, why), why);
	CHECK(nlohmann::json::parse(ui->progress()) == nlohmann::json::parse(two));
	CHECK_FALSE(ui->set_progress(R"({"format": "chem-progress/1", "done": [], "reactions": [{"heat_kj_mol": 1}]})", why));
	CHECK_FALSE(ui->set_progress(R"({"format": "chem-progress/1", "done": [], "reactions": {}})", why));
	CHECK_FALSE(ui->set_progress(R"({"format": "chem-progress/1", "done": [], "met": {"elements": [1]}})", why));
	CHECK(nlohmann::json::parse(ui->progress()) == nlohmann::json::parse(two)); // (a refused file changes nothing)
	// a heat not known is null, and read back so
	lab::ReactionLog log;
	log.rows.push_back(lab::LoggedReaction{ "X(s) -> Y(g)", std::nullopt, "tube", "", 5, {}, {}, lab::Hidden::None });
	lab::ReactionLog back;
	REQUIRE(lab::log_from_json(lab::log_json(log), back, why));
	CHECK(back == log);
	CHECK(lab::heat_said(back.rows[0]) == "not known");
	CHECK(lab::heat_said(lab::LoggedReaction{ "", -17800.0, "", "", 0, {}, {}, lab::Hidden::None }) == "\u221217.8 kJ/mol");
}

TEST_CASE("the reaction log: at a person's pace: chalk tipped into acid is logged once, the reactions tab shows its equation and heat, it survives a progress round-trip, and the log scrolls with no jump (Stage 1173)") {
	std::unique_ptr<lab::Ui> ui = screen();
	must(*ui, R"({"do": "wait", "seconds": 5})");
	ui->frame(1.0 / 60.0);
	CHECK(logged(*ui).empty()); // (acid standing: nothing running)
	must(*ui, R"({"do": "tip", "from": "jar", "to": "flask", "species": "calcium_carbonate", "g": 2})");
	for (int f = 0; f < 60; ++f) {
		ui->frame(1.0 / 60.0);
	}
	const auto chalk = [&] {
		int n = 0;
		for (const nlohmann::json &r : logged(*ui)) {
			n += r.at("equation").get<std::string>().rfind("CaCO3(s) + 2 HCl(aq) -> ", 0) == 0 ? 1 : 0;
		}
		return n;
	};
	MESSAGE("logged: ", logged(*ui).dump());
	REQUIRE(chalk() == 1);
	for (int f = 0; f < 120; ++f) { // (still running, two seconds on: logged once)
		ui->frame(1.0 / 60.0);
	}
	CHECK(chalk() == 1);
	nlohmann::json row;
	for (const nlohmann::json &r : logged(*ui)) {
		if (r.at("equation").get<std::string>().rfind("CaCO3", 0) == 0) {
			row = r;
		}
	}
	CHECK(row.at("vessel") == "flask");
	REQUIRE(row.at("heat_kj_mol").is_number());
	CHECK(row.at("heat_kj_mol").get<double>() < -14.0); // (Stage 1165's: -15.3 to -20 kJ/mol, it gives heat)
	CHECK(row.at("heat_kj_mol").get<double>() > -21.0);
	CHECK(row.at("ticks").get<int64_t>() > 0);

	// the notebook opened, its reactions tab: the row, its equation and its heat
	Hand hand{ *ui };
	hand.click("notebook");
	CHECK_FALSE(element(*ui, "notebook:reaction:0")); // (the notebook's own tab)
	hand.click("notebook:tab:reactions");
	const std::string equation = row.at("equation").get<std::string>();
	std::optional<lab::a11y::Element> shown = row_saying(*ui, equation);
	REQUIRE(shown);
	CHECK(shown->value.find("kJ/mol") != std::string::npos);
	CHECK(shown->value.find("flask") != std::string::npos);
	CHECK(shown->role == lab::a11y::Role::Row);
	// drawn as runs: "CaCO" and its lowered "3", and the arrow a Line and a Polygon within its row
	const lab::DrawList &d = ui->draw();
	bool calcium = false, three = false, head = false;
	const auto in_row = [&](float x, float y) { return x >= shown->x - 1.0f && x <= shown->x + shown->w + 1.0f && y >= shown->y - 4.0f && y <= shown->y + shown->h + 4.0f; };
	for (const lab::DrawCommand &c : d.commands) {
		if (c.type == lab::DrawCommand::Text && in_row(c.x, c.y)) {
			const std::string t(d.text.c_str() + c.first);
			calcium = calcium || t == "CaCO";
			three = three || (t == "3" && c.w == 1.0f && c.h < 15.0f);
		}
		if (c.type == lab::DrawCommand::Polygon && c.count == 3) {
			const size_t p = static_cast<size_t>(c.first) * 2;
			head = head || (p + 5 < d.points.size() && in_row(d.points[p], d.points[p + 1]) && in_row(d.points[p + 2], d.points[p + 3]));
		}
	}
	CHECK(calcium);
	CHECK(three);
	CHECK(head);

	// progress round-trip: another screen given it shows the same row
	const std::string kept = ui->progress();
	std::unique_ptr<lab::Ui> again = screen();
	std::string why;
	REQUIRE_MESSAGE(again->set_progress(kept, why), why);
	CHECK(again->progress() == kept);
	Hand other{ *again };
	other.click("notebook");
	other.click("notebook:tab:reactions");
	CHECK(row_saying(*again, equation));

	// a long log: the wheel scrolls it, a notch at a time, eased: no row moves more than a quarter notch in a frame
	REQUIRE_MESSAGE(again->set_progress(progress_with(40), why), why);
	again->frame(1.0 / 60.0);
	REQUIRE(row_saying(*again, "A39(aq)")); // (the newest on top)
	CHECK_FALSE(row_saying(*again, "A0(aq)")); // (the oldest far below)
	other.to("notebook:list");
	const std::string watched = "A35(aq)";
	std::optional<lab::a11y::Element> was = row_saying(*again, watched);
	REQUIRE(was);
	const float start = was->y;
	float most = 0.0f;
	for (int notch = 0; notch < 3; ++notch) {
		again->zoom(other.x, other.y, 0.8f); // (a notch down)
		for (int f = 0; f < 8; ++f) {
			again->frame(1.0 / 60.0);
			const std::optional<lab::a11y::Element> now = row_saying(*again, watched);
			if (now && was) {
				most = std::max(most, std::fabs(now->y - was->y));
			}
			was = now;
		}
	}
	for (int f = 0; f < 90; ++f) {
		again->frame(1.0 / 60.0);
		const std::optional<lab::a11y::Element> now = row_saying(*again, watched);
		if (now && was) {
			most = std::max(most, std::fabs(now->y - was->y));
		}
		was = now;
	}
	MESSAGE("the most a row moved in a frame by the wheel (three notches): ", most, " px");
	CHECK(most > 0.0f);
	CHECK(most <= 15.0f);
	REQUIRE(was);
	CHECK(start - was->y == doctest::Approx(180.0f).epsilon(0.01)); // (three notches of 60 px, settled)
	// a process seen while the tab is open: it comes on top, and what was shown eases down to make room
	std::unique_ptr<lab::Ui> live = screen();
	REQUIRE_MESSAGE(live->set_progress(progress_with(3), why), why);
	Hand third{ *live };
	third.click("notebook");
	third.click("notebook:tab:reactions");
	std::optional<lab::a11y::Element> newest = row_saying(*live, "A2(aq)");
	REQUIRE(newest);
	must(*live, R"({"do": "tip", "from": "jar", "to": "flask", "species": "calcium_carbonate", "g": 2})");
	float moved = 0.0f;
	for (int f = 0; f < 90; ++f) {
		live->frame(1.0 / 60.0);
		const std::optional<lab::a11y::Element> now = row_saying(*live, "A2(aq)");
		if (now && newest) {
			moved = std::max(moved, std::fabs(now->y - newest->y));
		}
		newest = now;
	}
	MESSAGE("the most a row moved in a frame as a new row came on top (the push-down): ", moved, " px");
	CHECK(row_saying(*live, equation));
	CHECK(moved > 0.0f);
	CHECK(moved <= 15.0f);
}

TEST_CASE("the reaction log: at a person's pace: the notebook's close, a 40 by 30 \"\u00d7\" read as \"close\", shuts the notebook from the reactions tab (Stage 1173)") {
	std::unique_ptr<lab::Ui> ui = screen();
	Hand hand{ *ui };
	hand.click("notebook");
	hand.click("notebook:tab:reactions");
	const std::optional<lab::a11y::Element> close = element(*ui, "notebook:close");
	REQUIRE(close);
	CHECK(close->label == "close");
	CHECK(close->role == lab::a11y::Role::Button);
	CHECK(close->w >= 40.0f); // (its press area the drawn rect itself)
	CHECK(close->h >= 30.0f);
	// drawn as "×" within it, at no squeezed size; no word "close" drawn there
	bool cross = false, word = false;
	const lab::DrawList &d = ui->draw();
	for (const lab::DrawCommand &c : d.commands) {
		if (c.type != lab::DrawCommand::Text || c.x < close->x - 1.0f || c.x > close->x + close->w + 1.0f || c.y < close->y - 1.0f || c.y > close->y + close->h + 1.0f) {
			continue;
		}
		const std::string t(d.text.c_str() + c.first);
		cross = cross || (t == "\u00d7" && c.h >= 18.0f);
		word = word || t == "close";
	}
	CHECK(cross);
	CHECK_FALSE(word);
	// the hand goes to it at a person's pace (half a second), presses: the notebook shuts
	hand.click("notebook:close");
	for (int f = 0; f < 30; ++f) {
		ui->frame(1.0 / 60.0);
	}
	CHECK_FALSE(element(*ui, "notebook:close"));
	CHECK_FALSE(element(*ui, "notebook:tab:reactions"));
	float x = 0.0f, y = 0.0f;
	CHECK_FALSE(reach::locate(*ui, "notebook:tab:reactions", x, y));
	CHECK(reach::locate(*ui, "notebook", x, y)); // (its button back where it opens from, to open it again: Stage 779, in the clock's menu)
}

TEST_CASE("the reaction log: a row an older file spelt H-first is read as the table spells it, one row with the new spelling (Stage 1633)") {
	// before the stage a sign wrote CaCO3(s) + 2 HCH3COO(aq) -> ...: a file with that row, and the row the same reaction is now
	// seen as, holds one reaction; a row of any other text is as it was
	const nlohmann::json rows = nlohmann::json::array({
		{ { "equation", "CaCO3(s) + 2 HCH3COO(aq) -> CO2(g) + Ca(CH3COO)2(aq) + H2O(l)" }, { "heat_kj_mol", -20.0 }, { "vessel", "flask" }, { "bench", "" }, { "ticks", 5 } },
		{ { "equation", "CaCO3(s) + 2 CH3COOH(aq) -> CO2(g) + Ca(CH3COO)2(aq) + H2O(l)" }, { "heat_kj_mol", -20.0 }, { "vessel", "cup" }, { "bench", "" }, { "ticks", 9 }, { "hidden", "products" } },
		{ { "equation", "NaCH3COO(aq) + HCl(aq) -> NaCl(aq) + CH3COOH(aq)" }, { "heat_kj_mol", nullptr }, { "vessel", "cup" }, { "bench", "" }, { "ticks", 11 } },
		{ { "equation", "X(s) -> Y(g)" }, { "heat_kj_mol", nullptr }, { "vessel", "tube" }, { "bench", "" }, { "ticks", 12 } },
	});
	lab::ReactionLog log;
	std::string why;
	REQUIRE_MESSAGE(lab::log_from_json(rows, log, why), why);
	REQUIRE(log.rows.size() == 3);
	CHECK(log.rows[0].equation == "CaCO3(s) + 2 CH3COOH(aq) -> CO2(g) + Ca(CH3COO)2(aq) + H2O(l)");
	CHECK(log.rows[0].vessel == "flask"); // (the first seen is kept, where and when it was)
	CHECK(log.rows[0].hidden == lab::Hidden::None); // (the less kept of the two)
	CHECK(log.rows[1].equation == "CH3COONa(aq) + HCl(aq) -> NaCl(aq) + CH3COOH(aq)");
	CHECK(log.rows[2].equation == "X(s) -> Y(g)");
	CHECK(log.has("CaCO3(s) + 2 CH3COOH(aq) -> CO2(g) + Ca(CH3COO)2(aq) + H2O(l)"));
	CHECK_FALSE(log.has("CaCO3(s) + 2 HCH3COO(aq) -> CO2(g) + Ca(CH3COO)2(aq) + H2O(l)"));
}
