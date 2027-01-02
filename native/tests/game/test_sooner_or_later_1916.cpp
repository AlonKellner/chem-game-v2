// (Stage 1916, docs/TDD_1916_SOONER_OR_LATER.md) puzzle 69a: three waters alike, each with another metal, told apart by the colour their
// dye has as the first white comes; each cup put in its rectangle and judged once.
#include "lab/conditions.hpp"
#include "lab/lab.hpp"
#include "lab/smell.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace {

const std::string BENCH = "data/puzzles/sooner_or_later.json";
const std::vector<std::string> CUPS = { "cup_1", "cup_2", "cup_3" };
const std::map<std::string, std::string> METAL = { { "cup_1", "zinc" }, { "cup_2", "magnesium" }, { "cup_3", "aluminium" } };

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
void wait(lab::Lab &l, double s) {
	must(l, { { "do", "wait" }, { "seconds", s } });
}
void pour(lab::Lab &l, const char *from, const std::string &to, double ml) {
	must(l, { { "do", "pour" }, { "from", from }, { "to", to }, { "ml", ml } });
	wait(l, 10);
}
void put(lab::Lab &l, const std::string &cup, const std::string &place) {
	const lab::ItemView c = item(l, cup), r = item(l, place);
	must(l, { { "do", "move" }, { "items", { cup } }, { "by", { r.col + (r.w - c.w) / 2 - c.col, r.row + r.h - c.h - c.row } } });
	wait(l, 0.5);
}
double white(const lab::Lab &l, const std::string &cup) {
	return lab::grams(item(l, cup), METAL.at(cup) + "_hydroxide");
}
// how much of the dye is in its blue form: none is yellow, half is green, all is blue
double blue(const lab::Lab &l, const std::string &cup) {
	double b = 0.0, all = 0.0;
	for (const lab::SubstanceView &s : item(l, cup).contents) {
		if (s.species == "bromothymol_blue_dianion" || s.species == "bromothymol_blue_ion") {
			all += s.mol;
			b += s.species == "bromothymol_blue_dianion" ? s.mol : 0.0;
		}
	}
	REQUIRE(all > 0.0);
	return b / all;
}
// the metal the dye and the white name together, as a player reads them off the two tables
std::string named(const lab::Lab &l, const std::string &cup) {
	const double b = blue(l, cup);
	return white(l, cup) < 0.002 ? "clear" : b < 0.05 ? "aluminium" : b > 0.95 ? "magnesium" : b > 0.3 && b < 0.7 ? "zinc" : "between";
}
std::vector<std::string> told(const lab::Lab &l) {
	std::vector<std::string> out;
	for (const lab::Goal &s : l.view().spoils) {
		if (s.met || s.reached) {
			out.push_back(s.id);
		}
	}
	return out;
}

} // namespace

TEST_CASE("sooner or later: at every half millilitre of soda from the first to 4.5 each cup's white and dye name its own metal; the cups in their rectangles solve it (Stage 1916)") {
	auto l = bench();
	for (const std::string &cup : CUPS) {
		CHECK(named(*l, cup) == "clear");
		for (int half = 1; half <= 9; ++half) {
			pour(*l, "soda", cup, 0.5);
			CHECK_MESSAGE(named(*l, cup) == METAL.at(cup), cup << " at " << 0.5 * half << " mL: " << white(*l, cup) << " g of white, " << blue(*l, cup) << " of the dye blue");
		}
	}
	CHECK(told(*l).empty());
	for (const std::string &cup : CUPS) {
		CHECK_FALSE(l->view().solved);
		put(*l, cup, "place_" + METAL.at(cup));
	}
	CHECK(l->view().solved);
}

TEST_CASE("sooner or later: acid brings each cup back to clear and yellow, twice over, and it names its metal again (Stage 1916)") {
	auto l = bench();
	for (const std::string &cup : CUPS) {
		for (int turn = 0; turn < 2; ++turn) {
			pour(*l, "soda", cup, 3.0);
			CHECK(named(*l, cup) == METAL.at(cup));
			pour(*l, "acid", cup, 3.5);
			wait(*l, 20);
			CHECK_MESSAGE(white(*l, cup) < 1e-4, cup << ", turn " << turn);
			CHECK(blue(*l, cup) < 0.01);
		}
		pour(*l, "soda", cup, 3.0);
		CHECK_MESSAGE(named(*l, cup) == METAL.at(cup), cup << ", the third time: " << blue(*l, cup));
	}
}

TEST_CASE("sooner or later: plenty of soda at once parts the aluminium only: its white is gone, the other two are white in blue alike (Stage 1916)") {
	auto l = bench();
	for (const std::string &cup : CUPS) {
		pour(*l, "soda", cup, 13.0);
		wait(*l, 20);
		CHECK(blue(*l, cup) > 0.99);
	}
	CHECK(white(*l, "cup_3") < 1e-4);
	CHECK(white(*l, "cup_1") > 0.05);
	CHECK(white(*l, "cup_2") > 0.05);
}

TEST_CASE("sooner or later: of the six ways to put three cups down, one solves it, and a wrong cup loses its rectangle at once (Stage 1916)") {
	std::vector<std::string> cups = CUPS;
	int solved = 0;
	do {
		auto l = bench();
		const char *places[] = { "zinc", "magnesium", "aluminium" };
		for (size_t k = 0; k < 3; ++k) {
			put(*l, cups[k], std::string("place_") + places[k]);
			for (const lab::Goal &g : l->view().goals) {
				if (g.id == places[k]) {
					CHECK(g.met == (METAL.at(cups[k]) == places[k]));
					CHECK(g.lost == (METAL.at(cups[k]) != places[k]));
				}
			}
		}
		solved += l->view().solved ? 1 : 0;
	} while (std::next_permutation(cups.begin(), cups.end()));
	CHECK(solved == 1);
}

TEST_CASE("sooner or later: the soda all gone with a cup that has had none is told, and not while every cup has had some (Stage 1916)") {
	auto l = bench();
	pour(*l, "soda", "cup_1", 20.0);
	must(*l, { { "do", "pour" }, { "from", "soda" }, { "to", "cup_2" }, { "all", true } });
	wait(*l, 5);
	CHECK(told(*l) == std::vector<std::string>{ "no_soda_3" });
	auto m = bench();
	pour(*m, "soda", "cup_3", 2.0);
	pour(*m, "soda", "cup_1", 20.0);
	must(*m, { { "do", "pour" }, { "from", "soda" }, { "to", "cup_2" }, { "all", true } });
	wait(*m, 5);
	CHECK(told(*m).empty());
}

TEST_CASE("sooner or later: the three cups begin alike: in grams, in mL to a tenth, in the dye's colour, and word for word when pointed at, whichever metal each holds (Stage 1916)") {
	const nlohmann::json first = nlohmann::json::parse(pupil::read(BENCH));
	auto l = bench();
	double least_g = 1e9, most_g = 0.0, least_ml = 1e9, most_ml = 0.0;
	for (const std::string &cup : CUPS) {
		double g = 0.0;
		for (const lab::SubstanceView &s : item(*l, cup).contents) {
			g += s.wall ? 0.0 : s.g;
		}
		least_g = std::min(least_g, g);
		most_g = std::max(most_g, g);
		least_ml = std::min(least_ml, item(*l, cup).liquid_ml);
		most_ml = std::max(most_ml, item(*l, cup).liquid_ml);
		CHECK(blue(*l, cup) < 0.002);
	}
	CHECK(most_g - least_g < 0.001);
	CHECK(most_ml - least_ml < 0.1);
	// (the waters changed about between the cups: what differs by where a cup stands is then the same)
	std::map<std::string, std::vector<std::vector<std::string>>> said;
	for (size_t turn = 0; turn < 3; ++turn) {
		nlohmann::json b = first;
		for (size_t k = 0; k < 3; ++k) {
			REQUIRE(b["items"][k]["id"] == CUPS[k]);
			b["items"][k]["contents"] = first["items"][(k + turn) % 3]["contents"];
		}
		std::string why;
		auto ui = lab::Ui::open(b.dump(), why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		for (const std::string &cup : CUPS) {
			for (int k = 0; k < 90; ++k) {
				float x = 0.0f, y = 0.0f;
				REQUIRE(ui->locate("item:" + cup, x, y));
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
			CHECK(std::count(texts.begin(), texts.end(), "20.4") == 1); // its grams, told
			said[cup].push_back(texts);
		}
	}
	for (const auto &[cup, turns] : said) {
		CAPTURE(cup);
		REQUIRE(turns.size() == 3);
		CHECK(turns[1] == turns[0]);
		CHECK(turns[2] == turns[0]);
	}
}

TEST_CASE("sooner or later: no nose tells the three cups apart: over each, just above its mouth, nothing smells (Stage 1916)") {
	std::string why;
	const auto smells = lab::Smells::read(pupil::read("data/smell/table.json"), why);
	REQUIRE_MESSAGE(smells != nullptr, why);
	// the smell's strength over CUP's mouth, two seconds after the bench opens
	const auto over = [&](const nlohmann::json &b, const std::string &cup) {
		auto ui = lab::Ui::open(b.dump(), why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		ui->whole_view();
		for (int k = 0; k < 120; ++k) {
			ui->frame(1.0 / 60.0);
			(void)ui->optics();
		}
		float x = 0.0f, y = 0.0f;
		REQUIRE(ui->locate("item:" + cup, x, y));
		double most = 0.0;
		for (int up = 0; up <= 120; up += 10) {
			most = std::max(most, ui->smell_at(x, y - static_cast<float>(up), 0.0f, smells.get()).intensity);
		}
		return most;
	};
	nlohmann::json b = nlohmann::json::parse(pupil::read(BENCH));
	for (const std::string &cup : CUPS) {
		const double smelled = over(b, cup);
		MESSAGE(cup << " smells " << smelled);
		CHECK(smelled < 1e-9); // (some 1e-15: the acid's trace)
	}
	// it fires: a gram of acetone in one cup is smelled over it
	b["items"][0]["contents"]["acetone"] = { { "g", 1.0 } };
	const double smelled = over(b, CUPS[0]);
	MESSAGE("with acetone " << smelled);
	CHECK(smelled > 0.01);
}
