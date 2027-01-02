// (Stage 1864, docs/TDD_1864_PINCH_OF_EACH.md) puzzle 14a: three white powders, told apart by a pinch in water, each jar put in its
// rectangle and judged once; and a jar of powder "used up" by its mass, as a cup is.
#include "lab/lab.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace {

const std::string BENCH = "data/puzzles/pinch_of_each.json";
const std::map<std::string, std::string> HOLDS = { { "jar_1", "potassium_nitrate" }, { "jar_2", "calcium_carbonate" }, { "jar_3", "sodium_chloride" } };

void must(lab::Lab &l, const nlohmann::json &c) {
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
	for (const lab::ItemView &v : l.view().items) {
		if (v.id == id) {
			return v;
		}
	}
	FAIL("no " << id);
	return {};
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
void tip(lab::Lab &l, const std::string &jar, const std::string &cup, double g) {
	must(l, { { "do", "tip" }, { "from", jar }, { "to", cup }, { "species", HOLDS.at(jar) }, { "g", g } });
}
void put(lab::Lab &l, const std::string &jar, const std::string &place) {
	const lab::ItemView c = item(l, jar), r = item(l, place);
	must(l, { { "do", "move" }, { "items", { jar } }, { "by", { r.col + (r.w - c.w) / 2 - c.col, r.row + r.h - c.h - c.row } } });
	must(l, { { "do", "wait" }, { "seconds", 0.5 } });
}

} // namespace

TEST_CASE("pinch of each: a gram in its cup tells the three apart, with room between; each jar in its rectangle solves it (Stage 1864)") {
	auto l = bench();
	for (const char *n : { "1", "2", "3" }) {
		tip(*l, std::string("jar_") + n, std::string("water_") + n, 1.0);
		must(*l, { { "do", "stir" }, { "vessel", std::string("water_") + n }, { "on", true } });
	}
	must(*l, { { "do", "wait" }, { "seconds", 60 } });
	const double nitre = item(*l, "water_1").celsius, salt = item(*l, "water_3").celsius;
	MESSAGE("saltpetre's water ", nitre, " C, the salt's ", salt, " C");
	CHECK(nitre < salt - 2.0); // (told to a tenth on pointing)
	CHECK(nitre > 15.0);
	CHECK(lab::grams(item(*l, "water_2"), "calcium_carbonate") > 0.99);
	CHECK(lab::grams(item(*l, "water_1"), "potassium_nitrate") == 0.0);
	CHECK(lab::grams(item(*l, "water_3"), "sodium_chloride") == 0.0);
	put(*l, "jar_3", "place_salt");
	CHECK(goal(*l, "salt").met);
	CHECK_FALSE(l->view().solved);
	put(*l, "jar_1", "place_nitre");
	put(*l, "jar_2", "place_chalk");
	CHECK(l->view().solved);
}

TEST_CASE("pinch of each: of the six ways to put three jars down, one solves it, and a wrong jar loses its rectangle at once (Stage 1864)") {
	std::vector<std::string> jars = { "jar_1", "jar_2", "jar_3" };
	int solved = 0;
	do {
		auto l = bench();
		put(*l, jars[0], "place_salt");
		CHECK(goal(*l, "salt").met == (jars[0] == "jar_3"));
		CHECK(goal(*l, "salt").lost == (jars[0] != "jar_3"));
		CHECK(goal(*l, "salt").lost_says == (jars[0] == "jar_3" ? "" : "This does not belong here. Start the puzzle again."));
		put(*l, jars[1], "place_nitre");
		put(*l, jars[2], "place_chalk");
		solved += l->view().solved ? 1 : 0;
	} while (std::next_permutation(jars.begin(), jars.end()));
	CHECK(solved == 1);
}

TEST_CASE("pinch of each: a jar with under half of its powder left says so and is wrong in its own rectangle, and the mistake is told; with over half it is right (Stage 1864)") {
	auto l = bench();
	tip(*l, "jar_3", "water_3", 1.9);
	tip(*l, "jar_1", "water_1", 2.5);
	must(*l, { { "do", "wait" }, { "seconds", 5 } });
	std::vector<std::string> told;
	for (const lab::Goal &s : l->view().spoils) {
		if (s.met || s.reached) {
			told.push_back(s.id);
		}
	}
	CHECK(told == std::vector<std::string>{ "used_1" });
	put(*l, "jar_3", "place_salt");
	CHECK(goal(*l, "salt").met);
	put(*l, "jar_1", "place_nitre");
	CHECK(goal(*l, "nitre").lost);
	CHECK(goal(*l, "nitre").lost_says.find("too little left") != std::string::npos);
}

TEST_CASE("pinch of each: pointed at, a jar says the same, word for word, whichever of the three powders it holds (Stage 1864)") {
	// (the powders changed about between the jars: what differs by where a jar stands, its neighbours' labels under its card, is the same)
	const nlohmann::json first = nlohmann::json::parse(pupil::read(BENCH));
	std::map<std::string, std::vector<std::vector<std::string>>> said;
	for (size_t turn = 0; turn < 3; ++turn) {
		nlohmann::json b = first;
		for (size_t k = 0; k < 3; ++k) {
			REQUIRE(b["items"][k]["id"] == "jar_" + std::to_string(k + 1));
			b["items"][k]["contents"] = first["items"][(k + turn) % 3]["contents"];
		}
		std::string why;
		auto ui = lab::Ui::open(b.dump(), why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		for (const char *jar : { "jar_1", "jar_2", "jar_3" }) {
			for (int k = 0; k < 90; ++k) {
				float x = 0.0f, y = 0.0f;
				REQUIRE(ui->locate(std::string("item:") + jar, x, y));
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
			CHECK_MESSAGE(std::count(texts.begin(), texts.end(), "4.00") == 1, jar << " tells its grams");
			said[jar].push_back(texts);
		}
	}
	for (const auto &[jar, turns] : said) {
		CAPTURE(jar);
		REQUIRE(turns.size() == 3);
		CHECK(turns[1] == turns[0]);
		CHECK(turns[2] == turns[0]);
	}
}
