// (Stage 1758, GAME_SPEC §13.5 "A goal's share") the percent on the goal's row, with the hover card's words: ONE rule for
// every limit (a term that began over its limit is progress; one that began within it is held, and broken it reads 0 %),
// the weakest of several terms, none on a bench that keeps what its terms read, and every
// goal of every shipped puzzle worded whole.
#include "lab/lab.hpp"
#include "lab/play.hpp"
#include "lab/tables.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <cmath>
#include <cstdlib>
#include <fstream>
#include <map>
#include <memory>
#include <optional>
#include <regex>
#include <set>
#include <string>
#include <vector>

namespace {

// two cups of water: A holds 20 g and its goal asks for at most 10 (it BEGINS over its limit: progress), B holds 5 g and
// its goal asks for at most 8 (it begins within it: held, and 0 % when broken); a third goal asks of both at once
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

void must(lab::Ui &ui, const std::string &command) {
	std::string why;
	REQUIRE_MESSAGE(ui.lab().command(command, why), why << ": " << command);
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

bool any_text_of(lab::Ui &ui, const std::string &part) {
	for (const std::string &t : texts(ui)) {
		if (t.find(part) != std::string::npos) {
			return true;
		}
	}
	return false;
}

} // namespace

TEST_CASE("goal share: one rule for every limit: a limit a term began over is progress, one it began within is met, and broken it reads 0 %, not nearly there (Stage 1758)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pair_bench(), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	frames(*ui, 30);
	// at the start: A has 20 g of the 10 it may hold (0 % of the way), B's 5 g is within its 8 (met)
	CHECK(element(*ui, "goals:over")->value == "0 %");
	CHECK(element(*ui, "goals:within")->value == "met");
	// 5 mL out of A into B: A is half the way (15 g from 20 to 10), B has 10 g, over its 8: 0 %, as it began within
	must(*ui, R"({"do": "pour", "from": "a", "to": "b", "ml": 5})");
	must(*ui, R"({"do": "wait", "seconds": 1})");
	frames(*ui, 60);
	const std::string over = element(*ui, "goals:over")->value;
	CHECK_MESSAGE((over == "49 %" || over == "50 %" || over == "51 %"), over);
	CHECK(element(*ui, "goals:within")->value == "0 %");
	CHECK_FALSE(any_text_of(*ui, "too "));
	CHECK(drawn(*ui, over)); // A's half is drawn as a percent
	// poured back: the goal is met again
	must(*ui, R"({"do": "pour", "from": "b", "to": "a", "ml": 5})");
	must(*ui, R"({"do": "wait", "seconds": 1})");
	frames(*ui, 60);
	CHECK(element(*ui, "goals:within")->value == "met");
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

TEST_CASE("goal share: at a person's pace: the percent comes in by frames beside the bar, and nothing on the row moves or widens (Stage 1758)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pair_bench(), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	frames(*ui, 30);
	float x = 0.0f, y = 0.0f;
	REQUIRE(ui->locate("goals:over", x, y));
	must(*ui, R"({"do": "pour", "from": "a", "to": "b", "ml": 5})");
	must(*ui, R"({"do": "wait", "seconds": 1})");
	int steps = 0, jumps = 0, last = 0;
	for (int f = 0; f < 90; ++f) {
		ui->frame(1.0 / 60.0);
		const int a = percent_alpha(*ui);
		steps += a > 0 && a < 250 ? 1 : 0;
		jumps += std::abs(a - last) > 90 ? 1 : 0;
		last = a;
	}
	CHECK_MESSAGE(steps >= 3, "the percent comes in over " << steps << " part-way frames");
	CHECK_MESSAGE(jumps == 0, jumps << " frames jumped the percent's strength by more than a third");
	float x2 = 0.0f, y2 = 0.0f;
	REQUIRE(ui->locate("goals:over", x2, y2));
	CHECK(x2 == doctest::Approx(x)); // the row has not moved or widened for it
	CHECK(y2 == doctest::Approx(y));
}

TEST_CASE("goal share: the card tells a line a term, its limit and its figure now, the unit once and no phase mark: \"water: at most 8 g, now 10 g\", and its state \"#2: 0 %\" (Stage 1758)") {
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
		state = state || t == "#2: 0 %";
	}
	CHECK(line);
	CHECK(state);
}

TEST_CASE("goal share: at a person's pace: a percent eases IN from nothing and OUT as the way is lost, neither in one frame (Stage 1758, review)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pair_bench(), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	frames(*ui, 30);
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
	CHECK(percent_alpha(*ui) > 200);
	// poured back to where it began: the way is 0 again, and the percent goes out over frames
	must(*ui, R"({"do": "pour", "from": "b", "to": "a", "ml": 3})");
	int out_jumps = 0, out_part = 0, prev = percent_alpha(*ui);
	for (int f = 0; f < 120; ++f) {
		ui->frame(1.0 / 60.0);
		const int a = percent_alpha(*ui);
		out_jumps += std::abs(a - prev) > 90 ? 1 : 0;
		out_part += a > 0 && a < 250 ? 1 : 0;
		prev = a;
	}
	CHECK_MESSAGE(out_jumps == 0, out_jumps << " frames jumped the percent's strength by more than a third as it went");
	CHECK_MESSAGE(out_part >= 3, "the percent goes over " << out_part << " part-way frames");
}

namespace {
std::unique_ptr<lab::Ui> puzzle(const std::string &name) {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/puzzles/" + name + ".json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	frames(*ui, 40);
	return ui;
}
bool any_text(lab::Ui &ui, const std::string &part) {
	for (const std::string &t : texts(ui)) {
		if (t.find(part) != std::string::npos) {
			return true;
		}
	}
	return false;
}
std::string tipping(const char *from, const char *to, const char *species) {
	return std::string(R"({"do": "tip", "from": ")") + from + R"(", "to": ")" + to + R"(", "all": true, "species": ")" + species + R"("})";
}
void hover(lab::Ui &ui, const std::string &goal) {
	float x = 0.0f, y = 0.0f;
	REQUIRE(ui.locate("goals:" + goal, x, y));
	ui.pointer(x, y, false);
	frames(ui, 40);
}
} // namespace

TEST_CASE("goal share: a solid lying there is not gone yet: too_much_salt reads the way its ions come while the salt dissolves, rising and never held at 0 (Stage 1758, the Judge's rule)") {
	std::unique_ptr<lab::Ui> ui = puzzle("too_much_salt");
	must(*ui, tipping("salt", "cup", "sodium_chloride"));
	int last = -1, falls = 0, rises = 0, matched = 0;
	for (int k = 0; k < 40; ++k) {
		must(*ui, R"({"do": "wait", "seconds": 0.25})");
		frames(*ui, 3);
		const std::string row = element(*ui, "goals:all_salt")->value;
		double ions = 0.0; // the sodium ion's mol, by hand: its grams over 22.98977
		for (const lab::ItemView &it : ui->lab().view().items) {
			ions += it.id == "cup" ? lab::grams(it, "sodium_ion") / 22.98977 : 0.0;
		}
		if (row == "met") {
			break;
		}
		REQUIRE_MESSAGE(row.size() > 2, row);
		const int pct = std::atoi(row.c_str());
		const int expect = static_cast<int>(std::floor(100.0 * std::min(1.0, ions / 0.17)));
		matched += std::abs(pct - expect) <= 2 && ions > 0.0 ? 1 : 0;
		falls += last >= 0 && pct < last ? 1 : 0;
		rises += last >= 0 && pct > last ? 1 : 0;
		last = pct;
		CHECK_MESSAGE(row.find("too ") == std::string::npos, row);
	}
	CHECK_MESSAGE(rises >= 3, "the percent rose " << rises << " times while the salt dissolved");
	CHECK_MESSAGE(falls == 0, "the percent fell " << falls << " times");
	CHECK_MESSAGE(matched >= 3, matched << " readings of the row stood within 2 % of the ions' way (ions / 0.17 mol)");
	hover(*ui, "all_salt");
	CHECK(any_text(*ui, "table salt: at most"));
}

TEST_CASE("goal share: a solid alone unmet is not nearly there, and a broken limit on a dissolved ion holds the percent down: chalk lying in the salt cup (ions enough) 0 % (Stage 1758, the Judge's rule)") {
	std::unique_ptr<lab::Ui> ui = puzzle("nothing_takes");
	must(*ui, tipping("salt", "water", "sodium_chloride"));
	must(*ui, tipping("chalk", "water", "calcium_carbonate"));
	must(*ui, R"({"do": "wait", "seconds": 5})");
	frames(*ui, 60);
	double ions = 0.0, chalk = 0.0;
	for (const lab::ItemView &it : ui->lab().view().items) {
		ions += it.id == "water" ? lab::grams(it, "sodium_ion") / 22.98977 : 0.0;
		chalk += it.id == "water" ? lab::grams(it, "calcium_carbonate") : 0.0;
	}
	REQUIRE_MESSAGE(ions >= 0.016, "the salt cup's ions: " << ions << " mol (the goal asks 0.016)");
	REQUIRE_MESSAGE(chalk > 0.025, "the chalk lying in the salt cup: " << chalk << " g (the limit 0.025)");
	CHECK(element(*ui, "goals:salt_in")->value == "0 %"); // the ions are enough, the chalk lies there: not nearly there
	CHECK_FALSE(any_text(*ui, "too much"));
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
	std::string table = "| puzzle | goal | secret | term | kind | starts | limit | the row's value at the start (the element tree's; the row draws no percent below 1 %) | halfway through the right play, by the term's kind (worked out, not played) |\n|---|---|---|---|---|---|---|---|---|\n";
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
								   : lab::meets(t.comparison, t.from, std::nullopt)
									 ? "held (began within its limit: 0 % when broken)"
									 : "progress (began outside its limit)";
				const bool within = t.started && lab::meets(t.comparison, t.from, std::nullopt);
				const char *halfway = !t.started ? "-"
									  : !within  ? "50 % (the weakest term sets the row)"
									  : lab::solid_upper_limit(lab::builtin_table(), t)
										? "left out while another term is unmet (a solid lying there is not gone yet); 0 % if it alone is unmet"
										: "met (the term holds; 0 % while the play breaks it for a while)";
				table += "| " + path.substr(path.rfind('/') + 1) + " | " + g.id + " | " + (secret ? "yes" : "") + " | " + t.quantity.what + " " + t.quantity.measure + " | " + kind + " | " +
						 (t.started ? lab::shown(t.quantity, t.from) : std::string("-")) + " | " + lab::op_name(t.comparison.op) + " " + lab::shown(t.quantity, t.comparison.a) + " | " + e->value + " | " + halfway + " |\n";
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
