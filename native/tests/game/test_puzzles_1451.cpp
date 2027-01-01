// (Stage 1451) The pipette (a few drops), a tool (docs/roadmap/PUZZLE_WALKTHROUGHS.md, iteration 4, "Tools"): the 0.2 mL
// pipette on puzzles 27 and 37, to take a little of a cup with nothing wasted. Each puzzle is solved with it in place of
// pours; on their secret benches it tells no more of what it drew than the cup did, and the cup keeps its tag.
#include "lab/lab.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <memory>
#include <regex>
#include <set>
#include <sstream>
#include <string>

namespace {

std::unique_ptr<lab::Lab> bench_of(const std::string &path) {
	std::string why;
	auto l = lab::Lab::open(pupil::read(path), why);
	REQUIRE_MESSAGE(l != nullptr, path << ": " << why);
	return l;
}
void must(lab::Lab &l, const nlohmann::json &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c.dump(), why), c.dump() << ": " << why);
}
lab::ItemView item(const lab::Lab &l, const std::string &id) {
	const lab::LabView v = l.view();
	const auto it = std::find_if(v.items.begin(), v.items.end(), [&](const lab::ItemView &x) { return x.id == id; });
	REQUIRE(it != v.items.end());
	return *it;
}
double grams_in(const lab::Lab &l, const std::string &id, const std::string &species) {
	return lab::grams(item(l, id), species);
}
bool all_met(const lab::Lab &l) {
	const auto &g = l.view().goals;
	return !g.empty() && std::all_of(g.begin(), g.end(), [](const lab::Goal &x) { return x.met; });
}
nlohmann::json wait_s(double s) {
	return { { "do", "wait" }, { "seconds", s } };
}
nlohmann::json pour_all(const std::string &from, const std::string &to) {
	return { { "do", "pour" }, { "from", from }, { "to", to }, { "all", true } };
}
// the pipette drawn full from a cup, and let out into another: a few drops
void drops(lab::Lab &l, const std::string &from, const std::string &to) {
	must(l, { { "do", "fill" }, { "item", "pipette" }, { "from", from } });
	must(l, wait_s(5));
	must(l, pour_all("pipette", to));
	must(l, wait_s(5));
}

// every line the screen paints and every element's words
std::set<std::string> said(lab::Ui &ui) {
	ui.frame(1.0 / 60.0);
	std::set<std::string> out;
	std::istringstream painted(ui.draw().text);
	for (std::string line; std::getline(painted, line);) {
		out.insert(line);
	}
	for (const lab::a11y::Element &e : ui.elements()) {
		out.insert(e.name + " | " + e.label + " | " + e.value);
	}
	return out;
}
std::string lower(std::string s) {
	std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
	return s;
}

// (Stage 1825) a cup of puzzle 27 stood in its rectangle, in the place the cup's own number gives it
nlohmann::json put_in(const std::string &cup, bool salt) {
	const int k = cup.back() - '1';
	return nlohmann::json{ { "do", "move" }, { "items", { cup } }, { "by", { (salt ? 7 : 29) + 4 * (k / 2) - 3 * (k + 1), -11 } } };
}

} // namespace

TEST_CASE("pipette (a few drops): puzzle 27 solved with it, a pipette of each cup boiled dry on the dish, nothing else taken from the cups (Stage 1451)") {
	auto l = bench_of("data/puzzles/hold_salt.json");
	CHECK(item(*l, "pipette").label == "pipette (a few drops)");
	const std::string cups[] = { "cup_1", "cup_2", "cup_3", "cup_4", "cup_5", "cup_6" };
	const bool salt[] = { true, false, true, false, true, false };
	double taken = 0.0;
	for (int i = 0; i < 6; ++i) {
		const double crust = grams_in(*l, "dish", "sodium_chloride"), was = item(*l, cups[i]).liquid_ml;
		drops(*l, cups[i], "dish");
		taken += was - item(*l, cups[i]).liquid_ml;
		must(*l, { { "do", "heat" }, { "burner", "burner" }, { "vessel", "dish" } });
		must(*l, { { "do", "valve" }, { "burner", "burner" }, { "to", 0.1 } });
		must(*l, { { "do", "wait_until" }, { "item", "dish" }, { "species", "water" }, { "below_g", 0.001 }, { "timeout", 3000 } });
		must(*l, { { "do", "valve" }, { "burner", "burner" }, { "to", 0 } });
		must(*l, { { "do", "unheat" }, { "burner", "burner" } });
		must(*l, wait_s(60));
		const double got = grams_in(*l, "dish", "sodium_chloride") - crust;
		MESSAGE(cups[i] << ": " << (was - item(*l, cups[i]).liquid_ml) << " mL drawn, " << got * 1000 << " mg of crust");
		CHECK((got > 0.005) == salt[i]);
		must(*l, put_in(cups[i], salt[i]));
	}
	MESSAGE("taken from the six cups: " << taken << " mL");
	CHECK(taken < 1.5); // (a pipette of each, 0.2 mL: the 2 mL pours took 12)
	must(*l, wait_s(10));
	CHECK(all_met(*l));
}

TEST_CASE("pipette (a few drops): puzzle 37 solved with it, a pipette of each cup on a crumb in its tube: the acid's eaten, the water's not (Stage 1451)") {
	auto l = bench_of("data/puzzles/acid_or_water.json");
	const std::string cups[] = { "c1", "c2", "c3", "c4", "c5", "c6" };
	const bool acid[] = { false, true, false, true, true, false };
	for (int i = 0; i < 6; ++i) {
		const std::string tube = "t" + std::to_string(i + 1);
		drops(*l, cups[i], tube);
		must(*l, { { "do", "tip" }, { "from", "chalk" }, { "to", tube }, { "species", "calcium_carbonate" }, { "g", 0.005 } });
		must(*l, wait_s(300));
		const double left = grams_in(*l, tube, "calcium_carbonate");
		MESSAGE(cups[i] << ": the crumb " << left * 1000 << " mg of 5");
		CHECK((left < 0.004) == acid[i]);
		must(*l, pour_all(cups[i], acid[i] ? "jug_acid" : "jug_water"));
	}
	must(*l, wait_s(10));
	CHECK(all_met(*l));
}

TEST_CASE("pipette (a few drops): on a secret bench, the pipette drawn from a cup, chosen, tells nothing the cup did not; the cup keeps its tag (Stage 1451)") {
	const struct {
		const char *puzzle, *cup;
		std::vector<std::string> words;
	} benches[] = { { "hold_salt", "cup_1", { "sodium", "chloride", "nacl", "salt" } },
		{ "acid_or_water", "c2", { "hydrochloric", "chloride", "hcl", "acid" } } };
	for (const auto &b : benches) {
		CAPTURE(b.puzzle);
		std::string why;
		std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read(std::string("data/puzzles/") + b.puzzle + ".json"), why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		ui->frame(1.0 / 60.0);
		ui->whole_view();
		const std::string tag = item(ui->lab(), b.cup).label;
		const std::set<std::string> before = said(*ui);
		std::string no;
		REQUIRE_MESSAGE(ui->lab().command(nlohmann::json{ { "do", "fill" }, { "item", "pipette" }, { "from", b.cup } }.dump(), no), no);
		for (int k = 0; k < 120; ++k) {
			ui->frame(1.0 / 60.0);
		}
		CHECK(item(ui->lab(), "pipette").liquid_ml > 0.1);
		CHECK(item(ui->lab(), b.cup).label == tag);
		float x = 0, y = 0;
		REQUIRE(ui->locate("item:pipette", x, y));
		ui->pointer(x, y, false, lab::Ui::ModRight);
		ui->pointer(x, y, true, lab::Ui::ModRight);
		ui->pointer(x, y, false, lab::Ui::ModRight);
		for (const std::string &line : said(*ui)) {
			if (before.count(line) > 0 || line.rfind("supplies", 0) == 0) {
				continue;
			}
			for (const std::string &w : b.words) {
				CHECK_MESSAGE(lower(line).find(w) == std::string::npos, "\"" << w << "\" in: " << line);
			}
			CHECK_MESSAGE(!std::regex_search(line, std::regex("pH -?[0-9]")), "a pH as told in: " << line);
		}
	}
}
