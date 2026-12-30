// (Stage 1758, GAME_SPEC §13.5 "A goal's share") the percent on the goal's row, with the hover card's words: ONE rule for
// every limit (a term that began over its limit is progress; one that began within it is held or broken, a FAULT that
// takes the percent's place), the weakest of several terms, none on a bench that keeps what its terms read, and every
// goal of every shipped puzzle worded whole.
#include "lab/lab.hpp"
#include "lab/play.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <cmath>
#include <cstdlib>
#include <fstream>
#include <memory>
#include <optional>
#include <regex>
#include <set>
#include <string>
#include <vector>

namespace {

// two cups of water: A holds 20 g and its goal asks for at most 10 (it BEGINS over its limit: progress), B holds 5 g and
// its goal asks for at most 8 (it begins within it: held, and a fault when broken); a third goal asks of both at once
std::string pair_bench() {
	return R"({"format": "chem-bench/2", "room": {"celsius": 20}, "items": [
		{"id": "a", "at": [0, 0], "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "contents": {"water": {"g": 20}}},
		{"id": "b", "at": [4, 0], "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "contents": {"water": {"g": 5}}}],
	"goals": [
		{"id": "over", "name": "less water in A", "slot": 1, "item": "a", "terms": [
			{"quantity": {"what": "water", "measure": "g"}, "compare": "at_most", "value": 10}]},
		{"id": "within", "name": "B kept small", "slot": 2, "item": "b", "terms": [
			{"quantity": {"what": "water", "measure": "g"}, "compare": "at_most", "value": 8}]},
		{"id": "both", "name": "A lighter and warm", "slot": 3, "item": "a", "terms": [
			{"quantity": {"what": "water", "measure": "g"}, "compare": "at_most", "value": 10},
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

std::vector<std::string> texts(lab::Ui &ui) {
	std::vector<std::string> out;
	const lab::DrawList &d = ui.draw();
	for (const lab::DrawCommand &c : d.commands) {
		if (c.type == lab::DrawCommand::Text && (c.color & 0xffu) != 0) {
			out.emplace_back(d.text.c_str() + c.first);
		}
	}
	return out;
}

bool drawn(lab::Ui &ui, const std::string &text) {
	for (const std::string &t : texts(ui)) {
		if (t == text) {
			return true;
		}
	}
	return false;
}

// the strongest alpha the text is drawn at (0 where it is not drawn)
int alpha_of(lab::Ui &ui, const std::string &text) {
	int most = 0;
	const lab::DrawList &d = ui.draw();
	for (const lab::DrawCommand &c : d.commands) {
		if (c.type == lab::DrawCommand::Text && std::string(d.text.c_str() + c.first) == text) {
			most = std::max(most, static_cast<int>(c.color & 0xffu));
		}
	}
	return most;
}

void must(lab::Ui &ui, const std::string &command) {
	std::string why;
	REQUIRE_MESSAGE(ui.lab().command(command, why), why << ": " << command);
}

} // namespace

TEST_CASE("goal share: one rule for every limit: a limit a term began over is progress, one it began within is met, and broken it is a fault in the percent's place, never a percent (Stage 1758)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pair_bench(), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	frames(*ui, 30);
	// at the start: A has 20 g of the 10 it may hold (0 % of the way), B's 5 g is within its 8 (met)
	CHECK(element(*ui, "goals:over")->value == "0 %");
	CHECK(element(*ui, "goals:within")->value == "met");
	// 5 mL out of A into B: A is half the way (15 g from 20 to 10), B has 10 g, over its 8: a fault, not a percent
	must(*ui, R"({"do": "pour", "from": "a", "to": "b", "ml": 5})");
	must(*ui, R"({"do": "wait", "seconds": 1})");
	frames(*ui, 60);
	const std::string over = element(*ui, "goals:over")->value;
	CHECK_MESSAGE((over == "49 %" || over == "50 %" || over == "51 %"), over);
	CHECK(element(*ui, "goals:within")->value == "too much water");
	// the fault is drawn in the percent's place on its row, and A's half is drawn as a percent
	CHECK(drawn(*ui, "too much"));
	CHECK(drawn(*ui, over));
	// B is the fault: its bar and its percent are not both told
	CHECK_FALSE(drawn(*ui, "0 %"));
	// poured back: the fault is gone and the goal is met again, the percent returns on the other
	must(*ui, R"({"do": "pour", "from": "b", "to": "a", "ml": 5})");
	must(*ui, R"({"do": "wait", "seconds": 1})");
	frames(*ui, 60);
	CHECK(element(*ui, "goals:within")->value == "met");
	CHECK_FALSE(drawn(*ui, "too much"));
}

TEST_CASE("goal share: several measures: the weakest, and a term that has no way counts 0 or 100: A's water half way is held to 0 by the warmth asked beside it, never a hundred while one is open (Stage 1758)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pair_bench(), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	frames(*ui, 30);
	must(*ui, R"({"do": "pour", "from": "a", "to": "b", "ml": 10})");
	must(*ui, R"({"do": "wait", "seconds": 1})");
	frames(*ui, 60);
	// A holds 10 g now: its water term is met, its warmth (20 C of the 40 asked, from 20) has not moved: the least is 0
	const std::string both = element(*ui, "goals:both")->value;
	CHECK_MESSAGE(both == "0 %", both);
	for (const lab::a11y::Element &e : ui->elements()) {
		if (e.name.rfind("goals:", 0) == 0 && e.value != "met") {
			CHECK_MESSAGE(e.value != "100 %", e.name);
		}
	}
}

TEST_CASE("goal share: at a person's pace: the percent and the fault cross over by frames, the one fading as the other comes in, and nothing on the row moves (Stage 1758)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pair_bench(), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	frames(*ui, 30);
	float x = 0.0f, y = 0.0f;
	REQUIRE(ui->locate("goals:within", x, y));
	must(*ui, R"({"do": "pour", "from": "a", "to": "b", "ml": 5})");
	must(*ui, R"({"do": "wait", "seconds": 1})");
	int first_alpha = -1, steps = 0, jumps = 0, last = 0;
	for (int f = 0; f < 40; ++f) {
		ui->frame(1.0 / 60.0);
		const int a = alpha_of(*ui, "too much");
		if (a > 0 && first_alpha < 0) {
			first_alpha = a;
		}
		if (a > 0 && a < 250) {
			++steps;
		}
		jumps += std::abs(a - last) > 90 ? 1 : 0;
		last = a;
	}
	CHECK_MESSAGE(first_alpha > 0, "the fault comes in");
	CHECK_MESSAGE(steps >= 4, "the fault comes in over " << steps << " part-way frames");
	CHECK_MESSAGE(jumps == 0, jumps << " frames jumped the fault's strength by more than a third");
	float x2 = 0.0f, y2 = 0.0f;
	REQUIRE(ui->locate("goals:within", x2, y2));
	CHECK(x2 == doctest::Approx(x)); // the row has not moved or widened for it
	CHECK(y2 == doctest::Approx(y));
}

TEST_CASE("goal share: the card tells a line a term, its limit and its figure now, the unit once and no phase mark: \"water: at most 8 g, now 10 g\" (Stage 1758)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pair_bench(), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	frames(*ui, 30);
	must(*ui, R"({"do": "pour", "from": "a", "to": "b", "ml": 5})");
	must(*ui, R"({"do": "wait", "seconds": 1})");
	frames(*ui, 60);
	float x = 0.0f, y = 0.0f;
	REQUIRE(ui->locate("goals:within", x, y));
	ui->pointer(x, y, false);
	frames(*ui, 40);
	bool line = false, state = false;
	for (const std::string &t : texts(*ui)) {
		line = line || t.rfind("water: at most 8", 0) == 0;
		state = state || t == "#2: too much water";
	}
	CHECK(line);
	CHECK(state);
}

// (the review) the strongest alpha of any "NN %" text on the screen (the number moves as the bar eases; its strength is what is followed)
int percent_alpha(lab::Ui &ui) {
	static const std::regex pct(R"(^\d+ %$)");
	int most = 0;
	const lab::DrawList &d = ui.draw();
	for (const lab::DrawCommand &c : d.commands) {
		if (c.type == lab::DrawCommand::Text && std::regex_match(std::string(d.text.c_str() + c.first), pct)) {
			most = std::max(most, static_cast<int>(c.color & 0xffu));
		}
	}
	return most;
}

TEST_CASE("goal share: at a person's pace: a fault eases OUT as it is mended, and a percent eases IN from nothing, neither in one frame (Stage 1758, review)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pair_bench(), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	frames(*ui, 30);
	// the percent of "over" (A at 20 g, at most 10) comes in from nothing as A is poured down
	CHECK(percent_alpha(*ui) == 0);
	must(*ui, R"({"do": "pour", "from": "a", "to": "b", "ml": 3})");
	int last = 0, jumps = 0, part = 0;
	for (int f = 0; f < 90; ++f) {
		ui->frame(1.0 / 60.0);
		const int a = percent_alpha(*ui);
		jumps += std::abs(a - last) > 90 ? 1 : 0;
		part += a > 0 && a < 250 ? 1 : 0;
		last = a;
	}
	CHECK_MESSAGE(jumps == 0, jumps << " frames jumped the percent's strength by more than a third");
	CHECK_MESSAGE(part >= 3, "the percent comes in over " << part << " part-way frames");
	// the fault: break B's limit, then mend it by pouring back, and follow the words out
	must(*ui, R"({"do": "pour", "from": "a", "to": "b", "ml": 5})");
	must(*ui, R"({"do": "wait", "seconds": 1})");
	frames(*ui, 40);
	CHECK(alpha_of(*ui, "too much") > 200);
	must(*ui, R"({"do": "pour", "from": "b", "to": "a", "ml": 7})");
	must(*ui, R"({"do": "wait", "seconds": 1})");
	int out_jumps = 0, out_part = 0, prev = alpha_of(*ui, "too much");
	for (int f = 0; f < 60; ++f) {
		ui->frame(1.0 / 60.0);
		const int a = alpha_of(*ui, "too much");
		out_jumps += std::abs(a - prev) > 90 ? 1 : 0;
		out_part += a > 0 && a < 250 ? 1 : 0;
		prev = a;
	}
	CHECK_MESSAGE(out_jumps == 0, out_jumps << " frames jumped the fault's strength by more than a third as it went");
	CHECK_MESSAGE(out_part >= 3, "the fault goes over " << out_part << " part-way frames");
	CHECK(alpha_of(*ui, "too much") == 0);
}

TEST_CASE("goal share: the words of a broken temperature: \"too hot\", never \"too much\" (Stage 1758, review)") {
	// a cup of water at 20 C asked to stay at most 30 C (began within), on a burner
	const std::string bench = R"({"format": "chem-bench/2", "room": {"celsius": 20}, "items": [
		{"id": "cup", "at": [0, 0], "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "contents": {"water": {"g": 20}}},
		{"id": "burner", "at": [8, 0], "kind": "burner", "celsius": 1927, "conductance": 0.25}],
	"goals": [{"id": "cool", "name": "kept cool", "slot": 1, "item": "cup", "terms": [
		{"quantity": {"what": "celsius"}, "compare": "at_most", "value": 30}]}]})";
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(bench, why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	frames(*ui, 30);
	CHECK(element(*ui, "goals:cool")->value == "met");
	must(*ui, R"({"do": "heat", "burner": "burner", "vessel": "cup"})");
	must(*ui, R"({"do": "valve", "burner": "burner", "to": 1})");
	must(*ui, R"({"do": "wait", "seconds": 20})");
	frames(*ui, 60);
	CHECK(element(*ui, "goals:cool")->value == "too hot");
	CHECK(drawn(*ui, "too hot"));
	CHECK_FALSE(drawn(*ui, "too much"));
}

TEST_CASE("goal share: the card's whole line: the term, its limit, its figure now, the unit once (Stage 1758, review)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pair_bench(), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	frames(*ui, 30);
	must(*ui, R"({"do": "pour", "from": "a", "to": "b", "ml": 5})");
	must(*ui, R"({"do": "wait", "seconds": 1})");
	frames(*ui, 60);
	float x = 0.0f, y = 0.0f;
	REQUIRE(ui->locate("goals:within", x, y));
	ui->pointer(x, y, false);
	frames(*ui, 40);
	std::string joined;
	for (const std::string &t : texts(*ui)) {
		if (t.rfind("water:", 0) == 0 || t.rfind("now ", 0) == 0) {
			joined += (joined.empty() ? "" : " | ") + t;
		}
	}
	CHECK_MESSAGE(std::regex_match(joined, std::regex(R"(water: at most 8(\.0+)? g, now (9|10)(\.\d+)? g)")), joined);
}

// every goal of every shipped puzzle, its row at the start and its card, held to the wording rules; with
// CHEM_GOAL_TABLE=path the table of them (kind of each term, where it starts, its limit, what the row says) is written
TEST_CASE("goal share: every goal of every shipped puzzle: its row at the start never says 100 %, its card holds no phase mark, no doubled unit and no empty or broken line (Stage 1758)") {
	const nlohmann::json all = nlohmann::json::parse(pupil::read("data/puzzles.json"));
	const std::regex phase(R"(\((s|l|g|aq)\))");
	const std::regex unit_twice(R"(\((g|mol|mL|C|kPa|%|nm)\))");
	std::string table = "| puzzle | goal | secret | term | kind | starts | limit | the row's value at the start (the element tree's; the row draws no percent below 1 %) |\n|---|---|---|---|---|---|---|---|\n";
	int goals = 0, cards = 0, secret_goals = 0;
	std::set<std::string> secret_files;
	for (const nlohmann::json &p : all["experiments"]) {
		const std::string path = p["bench"];
		std::string why;
		std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/" + path), why);
		REQUIRE_MESSAGE(ui != nullptr, path << ": " << why);
		frames(*ui, 40);
		const lab::LabView v = ui->lab().view();
		const bool secret = v.secret;
		for (const lab::Goal &g : v.goals) {
			if (!g.game) {
				continue;
			}
			const std::optional<lab::a11y::Element> e = element(*ui, "goals:" + g.id);
			if (!e) {
				continue;
			}
			++goals;
			CHECK_MESSAGE(e->value != "100 %", path << " " << g.id << " reads 100 % while open");
			// a secret bench is decided by what its goal's own terms read (the bench's hidden classes), never a list of files: a
			// moving percent there would be a hint, so none of its rows tells one
			if (secret) {
				++secret_goals;
				secret_files.insert(path);
				CHECK_MESSAGE(e->value.find('%') == std::string::npos, path << " " << g.id << " is a secret bench and tells \"" << e->value << "\"");
			}
			for (const lab::GoalTerm &t : g.terms) {
				const char *kind = !t.started                                  ? "not begun"
								   : lab::meets(t.comparison, t.from, std::nullopt) ? "held (began within its limit: a fault when broken)"
																				 : "progress (began outside its limit)";
				table += "| " + path.substr(path.rfind('/') + 1) + " | " + g.id + " | " + (secret ? "yes" : "") + " | " + t.quantity.what + " " + t.quantity.measure + " | " + kind + " | " +
						 (t.started ? lab::shown(t.quantity, t.from) : std::string("-")) + " | " + lab::op_name(t.comparison.op) + " " + lab::shown(t.quantity, t.comparison.a) + " | " + e->value + " |\n";
			}
			float x = 0.0f, y = 0.0f;
			if (!ui->locate("goals:" + g.id, x, y)) {
				continue;
			}
			ui->pointer(x, y, false);
			frames(*ui, 40);
			bool card = false;
			for (const std::string &t : texts(*ui)) {
				card = card || t.rfind("#", 0) == 0;
				CHECK_MESSAGE(!std::regex_search(t, phase), path << " " << g.id << ": a phase mark in \"" << t << "\"");
				CHECK_MESSAGE(!std::regex_search(t, unit_twice), path << " " << g.id << ": a unit in brackets (doubled) in \"" << t << "\"");
				const bool cut_short = !t.empty() && t.back() == ':';
				CHECK_MESSAGE(!cut_short, path << " " << g.id << ": a line cut short: \"" << t << "\"");
			}
			// (review) "undissolved" is said only of a limit on a solid in a goal that asks for its ions dissolved
			bool asks_ions = false;
			for (const lab::GoalTerm &t : g.terms) {
				asks_ions = asks_ions || lab::dissolving_toward(t);
			}
			for (const std::string &t : texts(*ui)) {
				CHECK_MESSAGE((asks_ions || t.find("undissolved") == std::string::npos), path << " " << g.id << ": undissolved without its ions asked: " << t);
			}
			cards += card ? 1 : 0;
			ui->pointer(960.0f, 540.0f, false);
			frames(*ui, 30);
		}
	}
	CHECK(goals > 80);
	CHECK(secret_goals >= 12);
	CHECK(secret_files.size() == 12); // (the twelve secret benches the stage was told of)
	CHECK(cards >= goals * 9 / 10);
	if (const char *to = std::getenv("CHEM_GOAL_TABLE")) {
		std::ofstream(to) << table;
	}
}
