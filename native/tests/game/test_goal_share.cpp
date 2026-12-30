// (Stage 1758, GAME_SPEC §13.5 "A goal's share") the percent on the goal's row, with the hover card's words: ONE rule for
// every limit (a term that began over its limit is progress; one that began within it is held or broken, a FAULT that
// takes the percent's place), the weakest of several terms, none on a bench that keeps what its terms read, and every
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

// the shipped puzzles' upper limits (at most, below) on a solid, written by hand from data/species.json (phase "s"), not asked of
// the code: the goals that have one, with how many; a card says "solid ..." for exactly these (Stage 1758)
const std::map<std::string, int> &solid_limits() {
	static const std::map<std::string, int> held{
		{ "puzzles/ammonia_keeps_copper.json rust", 2 },
		{ "puzzles/base_leaves.json salt", 1 },
		{ "puzzles/both_alone.json saltpetre", 1 },
		{ "puzzles/both_alone.json salt", 1 },
		{ "puzzles/chalk_off_rust.json rust", 1 },
		{ "puzzles/chalk_with_acid.json chalk", 1 },
		{ "puzzles/clean_chalk.json chalk", 1 },
		{ "puzzles/cloud.json clear", 1 },
		{ "puzzles/copper_from_blue.json copper", 2 },
		{ "puzzles/copper_from_dust.json copper", 1 },
		{ "puzzles/copper_round.json red", 3 },
		{ "puzzles/count_the_acid.json small_gone", 1 },
		{ "puzzles/count_the_acid.json big_gone", 1 },
		{ "puzzles/everything_back.json salt", 2 },
		{ "puzzles/everything_back.json chalk", 2 },
		{ "puzzles/everything_back.json rust", 2 },
		{ "puzzles/filter_hot.json sand", 1 },
		{ "puzzles/heavier_for_size.json al", 2 },
		{ "puzzles/heavier_for_size.json fe", 2 },
		{ "puzzles/heavier_for_size.json pb", 2 },
		{ "puzzles/hot_without_fire.json dissolved", 1 },
		{ "puzzles/make_solids.json chalk", 4 },
		{ "puzzles/make_solids.json barium_white", 4 },
		{ "puzzles/make_solids.json blue_flakes", 4 },
		{ "puzzles/make_solids.json rust", 4 },
		{ "puzzles/make_solids.json zinc_white", 4 },
		{ "puzzles/no_room.json chalk_gone", 1 },
		{ "puzzles/no_room.json water_kept", 1 },
		{ "puzzles/not_that_one.json magnesium", 1 },
		{ "puzzles/nothing_takes.json salt_in", 2 },
		{ "puzzles/nothing_takes.json chalk_in", 1 },
		{ "puzzles/nothing_takes.json sand_out", 2 },
		{ "puzzles/one_burner.json salt_dissolved", 1 },
		{ "puzzles/one_burner.json saltpetre_dissolved", 1 },
		{ "puzzles/pink_saved.json pink_saved", 2 },
		{ "puzzles/pink_washed.json pink_kept", 1 },
		{ "puzzles/red_out_of_black.json copper", 2 },
		{ "puzzles/rust_clean.json rust", 1 },
		{ "puzzles/same_room.json al", 2 },
		{ "puzzles/same_room.json fe", 2 },
		{ "puzzles/same_room.json pb", 2 },
		{ "puzzles/same_weight.json al", 2 },
		{ "puzzles/same_weight.json fe", 2 },
		{ "puzzles/same_weight.json pb", 2 },
		{ "puzzles/sharp_or_deep.json dissolved", 1 },
		{ "puzzles/spend_the_acid.json chalk", 1 },
		{ "puzzles/swap.json chalk_in", 1 },
		{ "puzzles/swap.json salt_in", 1 },
		{ "puzzles/three_metals.json brown", 2 },
		{ "puzzles/three_metals.json blue", 2 },
		{ "puzzles/three_metals.json white", 2 },
		{ "puzzles/too_little_water.json all_saltpetre", 1 },
		{ "puzzles/too_much.json rust", 1 },
		{ "puzzles/too_much.json white", 1 },
		{ "puzzles/too_much_salt.json all_salt", 1 },
		{ "puzzles/two_in_one.json both_gone", 2 },
		{ "puzzles/two_small_cups.json cup_1_clear", 2 },
		{ "puzzles/two_small_cups.json cup_2_clear", 2 },
		{ "puzzles/two_small_cups.json salt_used", 1 },
		{ "puzzles/two_small_cups.json saltpetre_used", 1 },
		{ "puzzles/wait_pour.json chalk_clean", 1 },
		{ "puzzles/wrong_kept.json dry_salt", 1 },
	};
	return held;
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
std::string pouring(const char *from, const char *to, int ml) {
	return std::string(R"({"do": "pour", "from": ")") + from + R"(", "to": ")" + to + R"(", "ml": )" + std::to_string(ml) + "}";
}
void hover(lab::Ui &ui, const std::string &goal) {
	float x = 0.0f, y = 0.0f;
	REQUIRE(ui.locate("goals:" + goal, x, y));
	ui.pointer(x, y, false);
	frames(ui, 40);
}
} // namespace

TEST_CASE("goal share: a solid that lies there is no fault: too_much_salt with the salt tipped in reads no red, and its card says \"solid table salt\" (Stage 1758, review)") {
	std::unique_ptr<lab::Ui> ui = puzzle("too_much_salt");
	must(*ui, tipping("salt", "cup", "sodium_chloride"));
	must(*ui, R"({"do": "wait", "seconds": 5})");
	frames(*ui, 60);
	const std::string row = element(*ui, "goals:all_salt")->value;
	CHECK_MESSAGE(row.find("too much") == std::string::npos, row);
	CHECK_FALSE(any_text(*ui, "too much"));
	hover(*ui, "all_salt");
	CHECK(any_text(*ui, "solid table salt: at most"));
	CHECK_FALSE(any_text(*ui, "undissolved"));
}

TEST_CASE("goal share: the faults that stay: oil in the acid cup (Stage 1758, review)") {
	std::unique_ptr<lab::Ui> apart = puzzle("pour_apart");
	must(*apart, pouring("layers", "cup_a", 5));
	must(*apart, R"({"do": "wait", "seconds": 2})");
	frames(*apart, 60);
	CHECK(element(*apart, "goals:acid_in_a")->value.find("too much") == 0);
	hover(*apart, "acid_in_a");
	CHECK(any_text(*apart, "oil: at most 1.500 g"));
	CHECK(any_text(*apart, "#1: too much oil"));
}

TEST_CASE("goal share: the faults that stay: a total mass over its limit says \"too heavy\" (Stage 1758, review)") {
	// a cup of 5 g of water on an 80 g wall asked to hold at most 20 g (its wall not counted); 30 g more poured in is 35 g
	const std::string bench = R"({"format": "chem-bench/2", "room": {"celsius": 20}, "items": [
		{"id": "a", "at": [0, 0], "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "contents": {"water": {"g": 5}}},
		{"id": "b", "at": [4, 0], "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "contents": {"water": {"g": 30}}}],
	"goals": [{"id": "light", "name": "kept light", "slot": 1, "item": "a", "terms": [
		{"quantity": {"what": "mass_g"}, "compare": "at_most", "value": 20}]}]})";
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(bench, why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	frames(*ui, 30);
	CHECK(element(*ui, "goals:light")->value == "met");
	must(*ui, pouring("b", "a", 30));
	must(*ui, R"({"do": "wait", "seconds": 1})");
	frames(*ui, 60);
	CHECK(element(*ui, "goals:light")->value == "too heavy");
	CHECK(drawn(*ui, "too heavy"));
}

TEST_CASE("goal share: the words read the term that broke, never a solid: chalk lying in the water, salt tipped in the acid (Stage 1758, review)") {
	std::unique_ptr<lab::Ui> ui = puzzle("nothing_takes");
	must(*ui, tipping("chalk", "water", "calcium_carbonate"));
	must(*ui, tipping("salt", "acid", "sodium_chloride"));
	must(*ui, R"({"do": "wait", "seconds": 5})");
	frames(*ui, 60);
	double chalk = 0.0; // the chalk is still lying in the water, over its 0.02 g limit, or this case judges nothing
	for (const lab::ItemView &i : ui->lab().view().items) {
		chalk += i.id == "water" ? lab::grams(i, "calcium_carbonate") : 0.0;
	}
	CHECK_MESSAGE(chalk > 0.02, "chalk in the water: " << chalk << " g");
	hover(*ui, "chalk_in"); // the acid cup, the salt's sodium over its limit: the words name the sodium, never a solid
	CHECK(any_text(*ui, "#2: too much sodium"));
	CHECK_FALSE(any_text(*ui, "too much solid"));
	hover(*ui, "salt_in"); // the water cup, the chalk lying there over its limit: a solid's limit is no fault, the card tells it, the way counts 0
	CHECK(any_text(*ui, "solid chalk: at most 0.025 g, now 0."));
	CHECK(any_text(*ui, "#1: 0 %"));
	CHECK_FALSE(any_text(*ui, "#1: too"));
	CHECK_FALSE(any_text(*ui, "too much chalk"));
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
	int goals = 0, cards = 0, secret_goals = 0, solid_checked = 0;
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
									 ? (lab::solid_upper_limit(lab::builtin_table(), t) ? "held, a solid's upper limit (never a fault: counts 0)" : "held (began within its limit: a fault when broken)")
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
			// (Stage 1758) a card line says "solid ..." for exactly the limits on a solid, counted by hand in solid_limits(): on the
			// card of THIS goal (its last line begins "#k:" for its place k), whichever else the pointer left fading
			{
				std::size_t place = 0;
				const std::vector<lab::Goal> &list = ui->lab().view().goals;
				for (std::size_t k = 0; k < list.size(); ++k) {
					place = list[k].id == g.id ? k + 1 : place;
				}
				int solid_lines = 0;
				bool this_card = false;
				for (const std::string &t : texts(*ui)) {
					solid_lines += t.rfind("solid ", 0) == 0 ? 1 : 0;
					this_card = this_card || t.rfind("#" + std::to_string(place) + ": ", 0) == 0;
				}
				if (this_card && !secret) { // (a secret bench shows its name and state alone)
					++solid_checked;
					const auto want = solid_limits().find(path + " " + g.id);
					const int expected = want == solid_limits().end() ? 0 : want->second;
					CHECK_MESSAGE(solid_lines == expected, path << " " << g.id << ": " << solid_lines << " card lines say solid, the list says " << expected);
				}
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
	CHECK(solid_checked >= goals * 7 / 10); // (the card of the goal itself was read for most: the rest are secret benches or a card the pointer did not reach)
	if (const char *to = std::getenv("CHEM_GOAL_TABLE")) {
		std::ofstream(to) << table;
	}
}
