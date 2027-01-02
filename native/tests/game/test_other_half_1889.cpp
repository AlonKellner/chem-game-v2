// (Stage 1889, docs/TDD_1889_THE_OTHER_HALF.md) puzzle 61a: three salts in water, named by the dye and by barium water together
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

const std::string BENCH = "data/puzzles/other_half.json";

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
	must(l, { { "do", "move" }, { "items", { cup } }, { "by", { r.col + (r.w - c.w) / 2 - c.col, r.row + r.h - c.h - c.row } } });
	wait(l, 0.5);
}
double white(const lab::Lab &l, const std::string &tube) {
	return lab::grams(item(l, tube), "barium_sulfate") + lab::grams(item(l, tube), "barium_carbonate");
}
// the share of the dye in its blue form
double blue(const lab::Lab &l, const std::string &tube) {
	const double b = lab::grams(item(l, tube), "bromothymol_blue_dianion"), y = lab::grams(item(l, tube), "bromothymol_blue_ion");
	return b / (b + y);
}

} // namespace

TEST_CASE("other half: the dye turns blue in washing soda alone, barium water stays clear in table salt alone, and neither alone names all three (Stage 1889)") {
	auto l = bench();
	for (const char *n : { "1", "2", "3" }) {
		pour(*l, std::string("cup_") + n, std::string("t") + n, 3);
		pour(*l, "dye", std::string("t") + n, 1);
	}
	const std::map<std::string, std::string> tube = { { "cup_1", "t4" }, { "cup_2", "t5" }, { "cup_3", "t6" } };
	for (const auto &[cup, t] : tube) {
		pour(*l, cup, t, 3);
		pour(*l, "barium", t, 2);
	}
	wait(*l, 60);
	MESSAGE("blue: sulfate " << blue(*l, "t1") << ", soda " << blue(*l, "t2") << ", table salt " << blue(*l, "t3"));
	MESSAGE("white with barium: sulfate " << white(*l, "t4") << " g, soda " << white(*l, "t5") << " g, table salt " << white(*l, "t6") << " g");
	CHECK(blue(*l, "t2") > 0.95);
	CHECK(blue(*l, "t1") < 0.5);
	CHECK(blue(*l, "t3") < 0.5);
	CHECK(white(*l, "t4") > 0.1);
	CHECK(white(*l, "t5") > 0.08);
	CHECK(white(*l, "t6") < 1e-6);
	put(*l, "cup_2", "place_soda");
	CHECK(goal(*l, "soda").met);
	CHECK_FALSE(l->view().solved);
	put(*l, "cup_1", "place_sulfate");
	put(*l, "cup_3", "place_salt");
	CHECK(l->view().solved);
	for (const lab::Goal &s : l->view().spoils) {
		CHECK_FALSE(s.met);
	}
}

TEST_CASE("other half: of the six ways to put three cups down, one solves it, and a wrong cup loses its rectangle at once (Stage 1889)") {
	std::vector<std::string> cups = { "cup_1", "cup_2", "cup_3" };
	int solved = 0;
	do {
		auto l = bench();
		put(*l, cups[0], "place_soda");
		CHECK(goal(*l, "soda").met == (cups[0] == "cup_2"));
		CHECK(goal(*l, "soda").lost == (cups[0] != "cup_2"));
		put(*l, cups[1], "place_sulfate");
		put(*l, cups[2], "place_salt");
		solved += l->view().solved ? 1 : 0;
	} while (std::next_permutation(cups.begin(), cups.end()));
	CHECK(solved == 1);
}

TEST_CASE("other half: a cup with under half left is told as used up and is wrong in its own rectangle (Stage 1889)") {
	auto l = bench();
	for (const char *t : { "t1", "t2", "t3" }) {
		pour(*l, "cup_3", t, 4);
	}
	wait(*l, 5);
	std::vector<std::string> told;
	for (const lab::Goal &s : l->view().spoils) {
		if (s.met || s.reached) {
			told.push_back(s.id);
		}
	}
	CHECK(told == std::vector<std::string>{ "used_3" });
	put(*l, "cup_3", "place_salt");
	CHECK(goal(*l, "salt").lost);
}

TEST_CASE("other half: pointed at, a cup says the same, word for word, whichever of the three salts it holds (Stage 1889)") {
	const json first = json::parse(pupil::read(BENCH));
	std::map<std::string, std::vector<std::vector<std::string>>> said;
	for (size_t turn = 0; turn < 3; ++turn) {
		json b = first;
		for (size_t k = 0; k < 3; ++k) {
			REQUIRE(b["items"][k]["id"] == "cup_" + std::to_string(k + 1));
			b["items"][k]["contents"] = first["items"][(k + turn) % 3]["contents"];
		}
		std::string why;
		auto ui = lab::Ui::open(b.dump(), why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		for (const char *cup : { "cup_1", "cup_2", "cup_3" }) {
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
		REQUIRE(turns.size() == 3);
		CHECK_FALSE(turns[0].empty());
		CHECK(turns[1] == turns[0]);
		CHECK(turns[2] == turns[0]);
	}
}
