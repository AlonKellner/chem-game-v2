// (Stage 1470) Puzzle 19a, heavier water (docs/roadmap/PUZZLE_WALKTHROUGHS.md, iteration 4): four cups alike, 50 mL each, two
// of salt water and two of water; their weight on the scale tells them, and nothing else on the bench does.
#include "lab/lab.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <memory>
#include <optional>
#include <set>
#include <sstream>
#include <string>

namespace {

const char *BENCH = "data/puzzles/heavier_water.json";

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
bool met(const lab::Lab &l) {
	const auto &g = l.view().goals;
	return !g.empty() && std::all_of(g.begin(), g.end(), [](const lab::Goal &x) { return x.met; });
}
// the cup on the scale: what it reads
double weighed(lab::Lab &l, const std::string &cup) {
	must(l, { { "do", "weigh" }, { "balance", "scale" }, { "vessel", cup } });
	must(l, { { "do", "wait" }, { "seconds", 2 } });
	const double g = item(l, "scale").display_g.value_or(-1.0);
	must(l, { { "do", "unweigh" }, { "balance", "scale" } });
	return g;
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
void choose(lab::Ui &ui, const std::string &what) {
	float x = 0, y = 0;
	REQUIRE_MESSAGE(ui.locate(what, x, y), what);
	for (int k = 0; k < 20; ++k) {
		ui.pointer(x, y, false, 0);
		ui.frame(1.0 / 60.0);
	}
	ui.pointer(x, y, true, lab::Ui::ModRight);
	ui.frame(1.0 / 60.0);
	ui.pointer(x, y, false, lab::Ui::ModRight);
	for (int k = 0; k < 20; ++k) {
		ui.frame(1.0 / 60.0);
	}
}

} // namespace

TEST_CASE("puzzles: 19a, heavier water: each cup on the scale; the heavier two are salt water, and every cup goes to its jug (Stage 1470)") {
	std::string why;
	auto l = lab::Lab::open(pupil::read(BENCH), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	const char *cups[] = { "cup_1", "cup_2", "cup_3", "cup_4" };
	double g[4] = {};
	for (int i = 0; i < 4; ++i) {
		g[i] = weighed(*l, cups[i]);
		MESSAGE(std::string(cups[i]) << ": " << g[i] << " g, " << item(*l, cups[i]).liquid_ml << " mL as the lab reads it");
	}
	const double middle = (*std::min_element(g, g + 4) + *std::max_element(g, g + 4)) / 2.0;
	for (int i = 0; i < 4; ++i) {
		must(*l, { { "do", "pour" }, { "from", cups[i] }, { "to", g[i] > middle ? "jug_salt" : "jug_water" }, { "all", true } });
	}
	must(*l, { { "do", "wait" }, { "seconds", 10 } });
	CHECK(g[0] > middle);
	CHECK(g[3] > middle);
	CHECK(g[0] - g[1] == doctest::Approx(3.63).epsilon(0.02)); // (53.54 g against 49.91)
	CHECK(met(*l));
}

TEST_CASE("puzzles: 19a, heavier water: a cup chosen tells neither what it holds nor its weight; on the scale, the scale tells its weight (Stage 1470)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read(BENCH), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->frame(1.0 / 60.0);
	ui->whole_view();
	const std::set<std::string> before = said(*ui);
	choose(*ui, "item:cup_1");
	for (const std::string &line : said(*ui)) {
		if (before.count(line) > 0 || line.rfind("supplies", 0) == 0) {
			continue;
		}
		std::string low = line;
		std::transform(low.begin(), low.end(), low.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
		for (const char *w : { "salt", "sodium", "chloride", "nacl", "53.5", "133.5" }) {
			CHECK_MESSAGE(low.find(w) == std::string::npos, "\"" << w << "\" in: " << line);
		}
	}
	REQUIRE(ui->lab().command(nlohmann::json{ { "do", "weigh" }, { "balance", "scale" }, { "vessel", "cup_1" } }.dump(), why));
	for (int k = 0; k < 120; ++k) {
		ui->frame(1.0 / 60.0);
	}
	choose(*ui, "item:scale");
	bool told = false;
	for (const std::string &line : said(*ui)) {
		told = told || line.find("reads 133.4") != std::string::npos;
	}
	CHECK(told);
}

TEST_CASE("puzzle numbers: a puzzle put between two in the docs has the label \"19a\" (not shown: the screen numbers by place, Stage 1648); any other string is refused (Stage 1470)") {
	const auto data_file = [](const std::string &path) -> std::optional<std::string> { return pupil::read("data/" + path); };
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	nlohmann::json catalogue = nlohmann::json::parse(pupil::read("data/puzzles.json"));
	REQUIRE_MESSAGE(ui->puzzles(catalogue.dump(), why, data_file), why);
	const auto listed = ui->puzzle_list();
	const auto mine = std::find_if(listed.begin(), listed.end(), [](const lab::PuzzleView &v) { return v.id == "heavier_water"; });
	REQUIRE(mine != listed.end());
	CHECK(mine->title.find("a. Heavier water") == std::string::npos); // (Stage 1648) the docs' label is not shown
	CHECK(mine->title.rfind(std::to_string(mine - listed.begin() + 1) + ". Heavier water", 0) == 0);
	for (const char *bad : { "19A", "a", "19ab", "" }) {
		CAPTURE(bad);
		for (nlohmann::json &e : catalogue["experiments"]) {
			if (e["id"] == "heavier_water") {
				e["number"] = bad;
			}
		}
		std::unique_ptr<lab::Ui> other = lab::Ui::open(pupil::read("data/benches/lab.json"), why);
		REQUIRE(other != nullptr);
		CHECK_FALSE(other->puzzles(catalogue.dump(), why, data_file));
	}
}
