// (Stage 1890, docs/TDD_1890_SHARP_AND_DEEP.md) puzzle 54a: four acids, strong or weak by rust, thin or thick by chalk
#include "lab/conditions.hpp"
#include "lab/lab.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <map>
#include <memory>
#include <string>
#include <vector>

using nlohmann::json;

namespace {

const std::string BENCH = "data/puzzles/sharp_and_deep.json";

void must(lab::Lab &l, const json &c) {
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
	const lab::LabView v = l.view();
	const lab::ItemView *i = lab::item_of(v, id);
	REQUIRE_MESSAGE(i != nullptr, id);
	return *i;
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
void pour(lab::Lab &l, const std::string &from, const std::string &to, double ml) {
	must(l, { { "do", "pour" }, { "from", from }, { "to", to }, { "ml", ml } });
}
void wait(lab::Lab &l, double s) {
	must(l, { { "do", "wait" }, { "seconds", s } });
}
void put(lab::Lab &l, const std::string &cup, const std::string &place) {
	const lab::ItemView c = item(l, cup), r = item(l, place);
	must(l, { { "do", "move" }, { "items", { cup } }, { "by", { r.col + 3 - c.col, r.row + 1 - c.row } } });
	wait(l, 0.5);
}
} // namespace

TEST_CASE("sharp and deep: rust goes in the two strong acids alone, 0.3 g of chalk in the two thick ones alone, and the two answers name every cup (Stage 1890)") {
	auto l = bench();
	for (int n = 1; n <= 4; ++n) {
		const std::string cup = "cup_" + std::to_string(n), a = "t" + std::to_string(n), b = "t" + std::to_string(n + 4);
		pour(*l, cup, a, 4);
		must(*l, { { "do", "tip" }, { "from", "rust" }, { "to", a }, { "species", "iron_iii_hydroxide" }, { "g", 0.05 } });
		pour(*l, cup, b, 4);
		must(*l, { { "do", "tip" }, { "from", "chalk" }, { "to", b }, { "species", "calcium_carbonate" }, { "g", 0.3 } });
	}
	for (int k = 1; k <= 6; ++k) {
		wait(*l, 150);
		std::string line;
		for (int n = 1; n <= 4; ++n) {
			line += " cup_" + std::to_string(n) + ": rust " + std::to_string(lab::grams(item(*l, "t" + std::to_string(n)), "iron_iii_hydroxide")) + " g, chalk " + std::to_string(lab::grams(item(*l, "t" + std::to_string(n + 4)), "calcium_carbonate")) + " g;";
		}
		MESSAGE(150 * k << " s:" << line);
	}
	const auto rust = [&](int n) { return lab::grams(item(*l, "t" + std::to_string(n)), "iron_iii_hydroxide"); };
	const auto chalk = [&](int n) { return lab::grams(item(*l, "t" + std::to_string(n + 4)), "calcium_carbonate"); };
	for (const int strong : { 2, 3 }) {
		CHECK(rust(strong) < 0.001);
	}
	for (const int weak : { 1, 4 }) {
		CHECK(rust(weak) > 0.045);
	}
	for (const int thick : { 1, 3 }) {
		CHECK(chalk(thick) < 0.002);
	}
	for (const int thin : { 2, 4 }) {
		CHECK(chalk(thin) > 0.08);
	}
	put(*l, "cup_2", "place_thin_strong");
	CHECK(goal(*l, "thin_strong").met);
	put(*l, "cup_3", "place_thick_strong");
	put(*l, "cup_4", "place_thin_vinegar");
	CHECK_FALSE(l->view().solved);
	put(*l, "cup_1", "place_thick_vinegar");
	CHECK(l->view().solved);
	for (const lab::Goal &s : l->view().spoils) {
		CHECK_FALSE(s.met);
	}
}

// a hand does not weigh its pinch (docs/TDD_1890: a press of a second drops 0.05 to 0.1 g of rust): the answers are the same for more of each
TEST_CASE("sharp and deep: a hand's large pinch tells the same: 0.1 g of rust is gone from the thin strong acid, and 0.5 g of chalk from a thick one (Stage 1890)") {
	auto l = bench();
	for (int n = 1; n <= 4; ++n) {
		const std::string cup = "cup_" + std::to_string(n), a = "t" + std::to_string(n), b = "t" + std::to_string(n + 4);
		pour(*l, cup, a, 4);
		must(*l, { { "do", "tip" }, { "from", "rust" }, { "to", a }, { "species", "iron_iii_hydroxide" }, { "g", 0.1 } });
		pour(*l, cup, b, 4);
		must(*l, { { "do", "tip" }, { "from", "chalk" }, { "to", b }, { "species", "calcium_carbonate" }, { "g", 0.5 } });
	}
	wait(*l, 300);
	for (const int n : { 1, 2, 3, 4 }) {
		CAPTURE(n);
		const double rust = lab::grams(item(*l, "t" + std::to_string(n)), "iron_iii_hydroxide"), chalk = lab::grams(item(*l, "t" + std::to_string(n + 4)), "calcium_carbonate");
		const bool strong = n == 2 || n == 3, thick = n == 1 || n == 3;
		CHECK((strong ? rust < 0.001 : rust > 0.09));
		CHECK((thick ? chalk < 0.002 : chalk > 0.2));
	}
}

TEST_CASE("sharp and deep: of the 24 ways to put four cups down, one solves it, and a wrong cup loses its rectangle at once (Stage 1890)") {
	std::vector<std::string> cups = { "cup_1", "cup_2", "cup_3", "cup_4" };
	int solved = 0;
	do {
		auto l = bench();
		put(*l, cups[0], "place_thin_strong");
		CHECK(goal(*l, "thin_strong").met == (cups[0] == "cup_2"));
		CHECK(goal(*l, "thin_strong").lost == (cups[0] != "cup_2"));
		put(*l, cups[1], "place_thick_strong");
		put(*l, cups[2], "place_thin_vinegar");
		put(*l, cups[3], "place_thick_vinegar");
		solved += l->view().solved ? 1 : 0;
	} while (std::next_permutation(cups.begin(), cups.end()));
	CHECK(solved == 1);
}

TEST_CASE("sharp and deep: a cup with under half left is told as used up and is wrong in its own rectangle (Stage 1890)") {
	auto l = bench();
	for (const char *t : { "t1", "t2", "t3", "t4" }) {
		pour(*l, "cup_3", t, 3.5);
	}
	wait(*l, 5);
	std::vector<std::string> told;
	for (const lab::Goal &s : l->view().spoils) {
		if (s.met || s.reached) {
			told.push_back(s.id);
		}
	}
	CHECK(told == std::vector<std::string>{ "used_3" });
	put(*l, "cup_3", "place_thick_strong");
	CHECK(goal(*l, "thick_strong").lost);
}

TEST_CASE("sharp and deep: pointed at, a cup says the same, word for word, whichever of the four acids it holds (Stage 1890)") {
	const json first = json::parse(pupil::read(BENCH));
	std::map<std::string, std::vector<std::vector<std::string>>> said;
	for (size_t turn = 0; turn < 4; ++turn) {
		json b = first;
		for (size_t k = 0; k < 4; ++k) {
			REQUIRE(b["items"][k]["id"] == "cup_" + std::to_string(k + 1));
			b["items"][k]["contents"] = first["items"][(k + turn) % 4]["contents"];
		}
		std::string why;
		auto ui = lab::Ui::open(b.dump(), why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		for (const char *cup : { "cup_1", "cup_2", "cup_3", "cup_4" }) {
			for (int k = 0; k < 90; ++k) {
				float x = 0.0f, y = 0.0f;
				REQUIRE(ui->locate(std::string("item:") + cup, x, y));
				ui->pointer(x, y, false);
				ui->frame(1.0 / 60.0);
				ui->draw();
			}
			const lab::DrawList &d = ui->draw();
			std::vector<std::string> texts;
			for (const lab::DrawCommand &c : d.commands) {
				if (c.type == lab::DrawCommand::Text) {
					texts.emplace_back(d.text.c_str() + c.first);
				}
			}
			said[cup].push_back(texts);
		}
	}
	for (const auto &[cup, turns] : said) {
		CAPTURE(cup);
		REQUIRE(turns.size() == 4);
		CHECK_FALSE(turns[0].empty());
		CHECK(turns[1] == turns[0]);
		CHECK(turns[2] == turns[0]);
		CHECK(turns[3] == turns[0]);
	}
}
