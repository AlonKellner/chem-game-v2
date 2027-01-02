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

TEST_CASE("goal share: several measures: every one counts (Stage 1814: their geometric mean), and a term that has no way counts 0 or 100: A's water half way is held to 0 by the warmth asked beside it, never a hundred while one is open (Stage 1758)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pair_bench(), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	frames(*ui, 30);
	must(*ui, R"({"do": "pour", "from": "a", "to": "b", "ml": 10})");
	must(*ui, R"({"do": "wait", "seconds": 1})");
	frames(*ui, 60);
	// A holds 10 g now: its water term is met, its warmth (20 C of the 40 asked, from 20) has not moved: a part at nothing holds the whole at 0
	const std::string both = element(*ui, "goals:both")->value;
	CHECK_MESSAGE(both.starts_with("0 %"), both); // (Stage 1814: and the part furthest from met after it)
	for (const lab::a11y::Element &e : ui->elements()) {
		if (e.name.rfind("goals:", 0) == 0 && e.value != "met") {
			CHECK_FALSE_MESSAGE(e.value.starts_with("100 %"), e.name);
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
std::unique_ptr<lab::Ui> puzzle(const std::string &name, const std::string &from = "", const std::string &to = "") {
	std::string why;
	// (Stage 1854: "Too much salt" is a tap and its sink now; its bench before, two cups of water, kept for the rules this file holds)
	std::string text = pupil::read(name == "too_much_salt" ? std::string("native/tests/data/too_much_salt_two_cups.json") : "data/puzzles/" + name + ".json");
	if (!from.empty()) {
		const size_t at = text.find(from, text.find("\"sodium_chloride\"", text.find("\"contents\"")));
		REQUIRE_MESSAGE(at != std::string::npos, "the bench has no " << from);
		text.replace(at, from.size(), to);
	}
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(text, why);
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

// (the Judge's rule, round 2) the row of too_much_salt read at every step from the tip to met, with `grams` of salt tipped in: the
// percent never falls, among them the steps where the ions are enough and the last grains still lie there (0.17 mol is met with
// about 0.06 g of 10 g left: the solid alone is unmet, and its way is how much of what came in has gone)
static void salt_rises_every_step(const std::string &grams) {
	std::unique_ptr<lab::Ui> ui = puzzle("too_much_salt", "\"g\": 10,", std::string("\"g\": ") + grams + ",");
	must(*ui, tipping("salt", "cup", "sodium_chloride"));
	int last = -1, falls = 0, steps = 0, alone = 0, peak = 0;
	bool met = false;
	for (int k = 0; k < 4000 && !met; ++k) {
		if (k == 450) { // the cup is saturated by then (20 g of water holds about 7 g of the salt): the player pours the second cup in
			must(*ui, R"({"do": "pour", "from": "more", "to": "cup", "ml": 20})");
		}
		must(*ui, k < 400 ? R"({"do": "wait", "seconds": 0.05})" : R"({"do": "wait", "seconds": 0.5})");
		frames(*ui, 1);
		const std::string row = element(*ui, "goals:all_salt")->value;
		met = row == "met";
		double ions = 0.0;
		for (const lab::ItemView &it : ui->lab().view().items) {
			ions += it.id == "cup" ? lab::grams(it, "sodium_ion") / 22.98977 : 0.0;
		}
		if (met) {
			break;
		}
		CHECK_MESSAGE(row.find(" %") != std::string::npos, grams << " g, step " << k << ": the row says \"" << row << "\", not a percent");
		const int pct = std::atoi(row.c_str());
		peak = std::max(peak, pct);
		CHECK_MESSAGE(row.find("too ") == std::string::npos, row);
		if (last >= 0 && pct < last) {
			++falls;
			MESSAGE(grams << " g: step " << k << " the row fell from " << last << " % to " << pct << " % (ions " << ions << " mol)");
		}
		alone += ions >= 0.17 ? 1 : 0;
		last = pct;
		++steps;
	}
	{
		double ions = 0.0, salt = 0.0;
		for (const lab::ItemView &it : ui->lab().view().items) {
			ions += it.id == "cup" ? lab::grams(it, "sodium_ion") / 22.98977 : 0.0;
			salt += it.id == "cup" ? lab::grams(it, "sodium_chloride") : 0.0;
		}
		MESSAGE(grams << " g: at the end the row reads " << element(*ui, "goals:all_salt")->value << ", ions " << ions << " mol, salt lying " << salt << " g, " << steps << " steps");
	}
	CHECK_MESSAGE(met, grams << " g of salt: the goal was met in the end");
	CHECK_MESSAGE(peak >= 90, grams << " g: the row reached " << peak << " % before it was met (it climbs as the salt goes)");
	CHECK_MESSAGE(falls == 0, grams << " g: the percent fell " << falls << " times in " << steps << " steps");
	CHECK_MESSAGE(alone >= 1, grams << " g: " << alone << " steps had the ions enough and the salt still over its limit: the moment the rule is for");
}

TEST_CASE("goal share: a solid lying there is not gone yet: too_much_salt, 10 g and 12 g tipped in, read at every step from the tip to met, the percent never falls (Stage 1758, the Judge's rule)") {
	salt_rises_every_step("10");
	salt_rises_every_step("12");
}

TEST_CASE("goal share: salt in two portions: 5 g dissolved, then 5 g more, read at every step: the percent never falls while a portion dissolves, and once as the second is tipped in, a solid to dissolve again (Stage 1758, the Judge's rule; Stage 1814)") {
	std::unique_ptr<lab::Ui> ui = puzzle("too_much_salt");
	const auto read = [&](int &last, int &falls, const char *when) {
		const std::string row = element(*ui, "goals:all_salt")->value;
		if (row == "met") {
			return true;
		}
		const int pct = std::atoi(row.c_str());
		if (last >= 0 && pct < last) {
			++falls;
			MESSAGE(when << ": the row fell from " << last << " % to " << pct << " %");
		}
		last = pct;
		return false;
	};
	int last = -1, falls = 0;
	must(*ui, R"({"do": "tip", "from": "salt", "to": "cup", "species": "sodium_chloride", "g": 5})");
	for (int k = 0; k < 400; ++k) { // the first 5 g dissolves
		must(*ui, R"({"do": "wait", "seconds": 0.05})");
		frames(*ui, 1);
		read(last, falls, "first portion");
	}
	const int after_first = last, falls_first = falls;
	int at_tip = -1, falls_tip = 0; // (the first reading after the second tip)
	must(*ui, R"({"do": "tip", "from": "salt", "to": "cup", "species": "sodium_chloride", "g": 5})");
	bool met = false;
	int before_met = 0;
	for (int k = 0; k < 4000 && !met; ++k) {
		if (k == 100) { // 20 g of water holds about 7 g of the salt: the player pours the second cup in
			must(*ui, R"({"do": "pour", "from": "more", "to": "cup", "ml": 20})");
		}
		must(*ui, k < 400 ? R"({"do": "wait", "seconds": 0.05})" : R"({"do": "wait", "seconds": 0.5})");
		frames(*ui, 1);
		met = read(last, falls, "second portion");
		if (k == 5) { // (0.3 s: the goals are read every quarter of a lab second, so this is the first reading after the tip)
			at_tip = last;
			falls_tip = falls - falls_first;
		}
		before_met = met ? before_met : last;
	}
	MESSAGE("after the first portion " << after_first << " %");
	CHECK(after_first > 0);
	CHECK(met);
	CHECK(falls_first == 0);
	// (Stage 1814, the Judge) it falls at the tip alone, once; from the next reading on never while the portion dissolves; and ends above where it stood
	CHECK(falls_tip == 1);
	CHECK(at_tip < after_first);
	CHECK_MESSAGE(falls - falls_first - falls_tip == 0, "the percent fell " << falls << " times");
	CHECK_MESSAGE(before_met > after_first, before_met << " % just before it was met");
}

TEST_CASE("goal share: a saved lab with a salt dissolving saves again as the same text once loaded (Stage 1758, review)") {
	std::unique_ptr<lab::Ui> ui = puzzle("too_much_salt");
	must(*ui, R"({"do": "tip", "from": "salt", "to": "cup", "species": "sodium_chloride", "g": 5})");
	must(*ui, R"({"do": "wait", "seconds": 0.37})"); // between two detections (a quarter lab-second apart)
	const std::string saved = ui->lab().save();
	std::string why;
	std::unique_ptr<lab::Lab> back = lab::Lab::load(saved, why);
	REQUIRE_MESSAGE(back != nullptr, why);
	CHECK(back->save() == saved);
}

TEST_CASE("goal share: a solid alone unmet is not nearly there, and a broken limit on a dissolved ion holds the percent down: chalk lying in the salt cup (ions enough) under half, and the chalk is named (Stage 1758, the Judge's rule; Stage 1814)") {
	std::string why; // (Stage 1801: the puzzle has one goal now; its bench before, kept for this rule)
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("native/tests/data/two_cups_two_goals.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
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
	const std::string row = element(*ui, "goals:salt_in")->value;
	CHECK_MESSAGE(std::atoi(row.c_str()) < 50, row);
	CHECK(row != "met");
	CHECK_MESSAGE(row.find("furthest from met: chalk") != std::string::npos, row); // the ions are enough, the chalk lies there: not nearly there
	CHECK_FALSE(any_text(*ui, "too much"));
	// (Stage 1814) half as much chalk in it: nearer, not met either (the bench has no filter to take it out of the water by)
	std::unique_ptr<lab::Ui> less = lab::Ui::open(pupil::read("native/tests/data/two_cups_two_goals.json"), why);
	REQUIRE_MESSAGE(less != nullptr, why);
	must(*less, tipping("salt", "water", "sodium_chloride"));
	must(*less, R"({"do": "tip", "from": "chalk", "to": "water", "species": "calcium_carbonate", "g": 0.5})");
	must(*less, R"({"do": "wait", "seconds": 5})");
	frames(*less, 60);
	const std::string after = element(*less, "goals:salt_in")->value;
	CHECK_MESSAGE(after != "met", after);
	CHECK_MESSAGE(std::atoi(after.c_str()) > std::atoi(row.c_str()), row << ", then " << after);
}

TEST_CASE("goal share: every other broken limit holds the percent down: oil poured in the acid cup of pour_apart, under half, and the oil is named (Stage 1758, the Judge's rule; Stage 1814)") {
	std::unique_ptr<lab::Ui> ui = puzzle("pour_apart");
	must(*ui, R"({"do": "pour", "from": "acid", "to": "cup_a", "ml": 10})");
	must(*ui, R"({"do": "pour", "from": "layers", "to": "cup_a", "ml": 10})");
	must(*ui, R"({"do": "wait", "seconds": 3})");
	frames(*ui, 60);
	double oil = 0.0;
	for (const lab::ItemView &it : ui->lab().view().items) {
		oil += it.id == "cup_a" ? lab::grams(it, "cyclohexane") : 0.0;
	}
	REQUIRE_MESSAGE(oil > 1.5, "the oil in cup A: " << oil << " g (the limit 1.5)");
	const std::string row = element(*ui, "goals:acid_in_a")->value;
	CHECK_MESSAGE(std::atoi(row.c_str()) < 50, row);
	CHECK_MESSAGE(row.find("furthest from met: oil") != std::string::npos, row);
	CHECK(row != "met");
	hover(*ui, "acid_in_a");
	CHECK(any_text(*ui, ("#1: " + row.substr(0, row.find(';'))).c_str())); // the card tells it too
	CHECK_FALSE(any_text(*ui, "too much"));
	// (Stage 1814) some of the oil taken out again, it pours first: nearer, not met yet
	must(*ui, R"({"do": "pour", "from": "cup_a", "to": "cup_c", "ml": 4})");
	must(*ui, R"({"do": "wait", "seconds": 3})");
	frames(*ui, 60);
	const std::string after = element(*ui, "goals:acid_in_a")->value;
	CHECK_MESSAGE(after != "met", after);
	CHECK_MESSAGE(std::atoi(after.c_str()) > std::atoi(row.c_str()), row << ", then " << after);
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
	std::string table = "| puzzle | goal | secret | term | kind | starts | limit | the row's value at the start (the element tree's; the row draws no percent below 1 %) | halfway through the right play, by the term's kind (WORKED OUT from the kind, not played) |\n|---|---|---|---|---|---|---|---|---|\n";
	int goals = 0, cards = 0, secret_goals = 0;
	std::set<std::string> secret_files, secret_declared;
	for (const nlohmann::json &p : all["experiments"]) {
		const std::string path = p["bench"];
		std::string why;
		const nlohmann::json file = nlohmann::json::parse(pupil::read("data/" + path));
		if (const auto limits = file.find("limits"); limits != file.end() && limits->contains("secret") && limits->at("secret") != false) {
			secret_declared.insert(path);
		}
		std::unique_ptr<lab::Ui> ui = lab::Ui::open(file.dump(), why);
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
			CHECK_FALSE_MESSAGE(e->value.starts_with("100 %"), path << " " << g.id << " reads 100 % while open");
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
										? "how much of what came in has gone, the weakest term with the others (a solid lying there is not gone yet); 0 % if it just lies there"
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
	CHECK(secret_files == secret_declared); // (every bench whose own file says it is secret, and no other)
	CHECK(secret_files.size() >= 13); // (twelve at Stage 1758; 63a at Stage 1760)
	CHECK(cards >= goals * 9 / 10);
	if (const char *to = std::getenv("CHEM_GOAL_TABLE")) {
		std::ofstream(to) << table;
	}
}
