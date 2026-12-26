// (Stage 1609) Puzzle 27a, full or not (docs/roadmap/PUZZLE_WALKTHROUGHS.md, iteration 4, the user's round 3): four cups of
// different heights (as 27's), two of full salt water and two of thin; a pinch of salt into a few drops of each vanishes in the
// thin and lies in the full. A full liquid says so by refusing more. The weights are told, as in 27 (the Inbox's answer).
#include "lab/actions.hpp"
#include "lab/lab.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <memory>
#include <regex>
#include <set>
#include <sstream>
#include <string>
#include <vector>

namespace {

const char *const BENCH = "data/puzzles/full_or_not.json";
const char *const CUPS[] = { "cup_1", "cup_2", "cup_3", "cup_4" };
const bool FULL[] = { false, true, true, false };
const char *const TUBES[] = { "t1", "t2", "t3", "t4" };
// the limits, set before any run: a pinch of 20 mg; "lies there" is at least 15 mg of it left, "vanishes" under 0.5 mg
constexpr double PINCH_G = 0.02, LIES_G = 0.015, GONE_G = 0.0005;

std::unique_ptr<lab::Lab> bench() {
	std::string why;
	auto l = lab::Lab::open(pupil::read(BENCH), why);
	REQUIRE_MESSAGE(l != nullptr, why);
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
nlohmann::json stir(const std::string &vessel, bool on) {
	return { { "do", "stir" }, { "vessel", vessel }, { "on", on } };
}
nlohmann::json pinch(const std::string &to, double g = PINCH_G) {
	return { { "do", "tip" }, { "from", "salt" }, { "to", to }, { "species", "sodium_chloride" }, { "g", g } };
}
// the pipette drawn full from a cup, and let out into a tube: a few drops (Stage 1451's)
void drops(lab::Lab &l, const std::string &from, const std::string &to) {
	must(l, { { "do", "fill" }, { "item", "pipette" }, { "from", from } });
	must(l, wait_s(5));
	must(l, pour_all("pipette", to));
	must(l, wait_s(5));
}
// a pinch into a vessel, stirred for `s` seconds: the salt still lying there
double pinch_left(lab::Lab &l, const std::string &vessel, double s, double g = PINCH_G) {
	const double was = grams_in(l, vessel, "sodium_chloride");
	must(l, pinch(vessel, g));
	must(l, stir(vessel, true));
	must(l, wait_s(s));
	must(l, stir(vessel, false));
	return grams_in(l, vessel, "sodium_chloride") - was;
}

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
	ui.pointer(x, y, false, lab::Ui::ModRight);
	ui.pointer(x, y, true, lab::Ui::ModRight);
	ui.pointer(x, y, false, lab::Ui::ModRight);
}
std::string lower(std::string s) {
	std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
	return s;
}
// what a chosen vessel adds to the screen: no word of how full it is, no room, no pH (the mystery tag's own words,
// "full salt water", taken out first, as test_puzzle_mysteries does; "full" itself is the jugs' and the goals' word, on the
// screen before)
void tells_nothing(lab::Ui &ui, const std::string &id, const std::set<std::string> &before) {
	CAPTURE(id);
	choose(ui, "item:" + id);
	for (std::string line : said(ui)) {
		if (before.count(line) > 0 || line.rfind("supplies", 0) == 0) {
			continue;
		}
		for (size_t at = line.find("full salt water"); at != std::string::npos; at = line.find("full salt water")) {
			line.erase(at, 15);
		}
		for (const char *w : { "saturat", "thin", "dilute", "sodium", "chloride", "nacl" }) {
			CHECK_MESSAGE(lower(line).find(w) == std::string::npos, "\"" << w << "\" in: " << line);
		}
		CHECK_MESSAGE(line.find("solids and liquids") == std::string::npos, "a room told in: " << line);
		CHECK_MESSAGE(!std::regex_search(line, std::regex("pH -?[0-9]")), "a pH told in: " << line);
	}
	ui.key(lab::Ui::KeyEscape);
	ui.frame(1.0 / 60.0);
}

} // namespace

TEST_CASE("puzzles: 27a, full or not: the four cups stand at different heights, and the full ones grow no salt of their own in half an hour (Stage 1609)") {
	auto l = bench();
	double lo = 1e9, hi = 0.0;
	for (const char *c : CUPS) {
		lo = std::min(lo, item(*l, c).liquid_ml);
		hi = std::max(hi, item(*l, c).liquid_ml);
	}
	MESSAGE("the cups: " << lo << " to " << hi << " mL");
	CHECK(hi - lo > 10.0); // (different heights, as 27's: neither height nor a cup's place tells)
	must(*l, wait_s(1800));
	for (int i = 0; i < 4; ++i) {
		MESSAGE(CUPS[i] << " after half an hour: " << grams_in(*l, CUPS[i], "sodium_chloride") * 1000 << " mg of salt solid");
		CHECK(grams_in(*l, CUPS[i], "sodium_chloride") < 0.001); // (a full cup that grew crystals would tell itself by eye)
	}
}

TEST_CASE("puzzles: 27a, full or not: a few drops of each in a tube and a pinch of salt stirred in: it vanishes in two, lies in two; each cup to its jug (Stage 1609)") {
	auto l = bench();
	double taken = 0.0;
	for (int i = 0; i < 4; ++i) {
		const double was = item(*l, CUPS[i]).liquid_ml;
		drops(*l, CUPS[i], TUBES[i]);
		taken += was - item(*l, CUPS[i]).liquid_ml;
		const double left = pinch_left(*l, TUBES[i], 300);
		MESSAGE(CUPS[i] << ": " << item(*l, TUBES[i]).liquid_ml << " mL in the tube, " << left * 1000 << " mg of the 20 mg pinch lies there at " << item(*l, TUBES[i]).celsius << " C");
		if (FULL[i]) {
			CHECK(left >= LIES_G);
		} else {
			CHECK(left < GONE_G);
		}
		must(*l, pour_all(CUPS[i], left >= LIES_G ? "jug_full" : "jug_thin"));
	}
	MESSAGE("taken from the four cups: " << taken << " mL");
	must(*l, wait_s(10));
	MESSAGE("the jugs: full " << grams_in(*l, "jug_full", "water") << " g of water, the rest " << grams_in(*l, "jug_thin", "water") << " g");
	CHECK(all_met(*l));
}

TEST_CASE("puzzles: 27a, full or not: unstirred, the pinch in the thin drops is gone or nearly by ten minutes; in the full ones it lies (Stage 1609)") {
	// (the walk-through stirs; a player who does not should see the same, only slower: a record of the pace, no goal)
	auto l = bench();
	for (int i = 0; i < 4; ++i) {
		drops(*l, CUPS[i], TUBES[i]);
		must(*l, pinch(TUBES[i]));
	}
	for (int k = 1; k <= 6; ++k) {
		must(*l, wait_s(100));
		MESSAGE("at " << 100 * k << " s: " << grams_in(*l, "t1", "sodium_chloride") * 1000 << ", " << grams_in(*l, "t2", "sodium_chloride") * 1000 << ", " << grams_in(*l, "t3", "sodium_chloride") * 1000 << ", " << grams_in(*l, "t4", "sodium_chloride") * 1000 << " mg");
	}
	for (int i = 0; i < 4; ++i) {
		if (FULL[i]) {
			CHECK(grams_in(*l, TUBES[i], "sodium_chloride") >= LIES_G);
		} else {
			CHECK(grams_in(*l, TUBES[i], "sodium_chloride") < GONE_G); // (as the title says: a player who does not stir sees the same)
		}
	}
}

TEST_CASE("puzzles: 27a, full or not: sorted wrong, a full cup and a thin one in each jug, or all in one, no goal is met (Stage 1609)") {
	{
		auto l = bench();
		must(*l, pour_all("cup_1", "jug_full")); // (thin)
		must(*l, pour_all("cup_2", "jug_full")); // (full)
		must(*l, pour_all("cup_3", "jug_thin")); // (full)
		must(*l, pour_all("cup_4", "jug_thin")); // (thin)
		must(*l, wait_s(10));
		const auto &g = l->view().goals;
		CHECK_FALSE(g[0].met);
		CHECK_FALSE(g[1].met);
	}
	{
		auto l = bench();
		for (const char *c : CUPS) {
			must(*l, pour_all(c, "jug_full"));
		}
		must(*l, wait_s(10));
		CHECK_FALSE(all_met(*l));
	}
}

TEST_CASE("puzzles: 27a, full or not: a pinch straight into each whole cup tells the same, and spoils no goal (Stage 1609)") {
	// (Puzzle's question 2: accepted as a road, the lesson the same; the pipette spares the cup a few grains)
	auto l = bench();
	for (int i = 0; i < 4; ++i) {
		const double left = pinch_left(*l, CUPS[i], 300, 0.1); // (a whole full cup has about 15 to 20 mg of room: the pinch is 0.1 g, so it lies there however long it is stirred)
		MESSAGE(CUPS[i] << " whole: " << left * 1000 << " mg of the 100 mg pinch lies there");
		CHECK((left >= LIES_G) == FULL[i]);
		must(*l, pour_all(CUPS[i], FULL[i] ? "jug_full" : "jug_thin"));
	}
	must(*l, wait_s(10));
	CHECK(all_met(*l));
}

TEST_CASE("puzzles: 27a, full or not: on the screen, a cup, the pipette drawn from it and its tube with a pinch, chosen, tell no room and no word of how full (Stage 1609)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read(BENCH), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->frame(1.0 / 60.0);
	ui->whole_view();
	ui->frame(1.0 / 60.0);
	const std::set<std::string> before = said(*ui);
	for (const char *c : CUPS) {
		tells_nothing(*ui, c, before);
	}
	// a full cup's few drops in the pipette, then in a tube with a pinch lying in them
	std::string no;
	REQUIRE_MESSAGE(ui->lab().command(nlohmann::json{ { "do", "fill" }, { "item", "pipette" }, { "from", "cup_2" } }.dump(), no), no);
	for (int k = 0; k < 120; ++k) {
		ui->frame(1.0 / 60.0);
	}
	CHECK(item(ui->lab(), "pipette").liquid_ml > 0.1);
	tells_nothing(*ui, "pipette", before);
	REQUIRE_MESSAGE(ui->lab().command(pour_all("pipette", "t2").dump(), no), no);
	REQUIRE_MESSAGE(ui->lab().command(pinch("t2").dump(), no), no);
	for (int k = 0; k < 120; ++k) {
		ui->frame(1.0 / 60.0);
	}
	tells_nothing(*ui, "t2", before);
	// no action offered between a cup and anything on the bench names how full it is (Stage 1362's check)
	const lab::LabView view = ui->lab().view();
	for (const lab::ItemView &cup : view.items) {
		if (cup.id.rfind("cup_", 0) != 0) {
			continue;
		}
		for (const lab::ItemView &other : view.items) {
			if (other.id == cup.id) {
				continue;
			}
			for (const lab::PairAction &a : lab::actions(cup, other, true)) {
				for (const char *w : { "saturat", "thin", "dilute" }) {
					CHECK_MESSAGE(lower(a.name + " " + a.label).find(w) == std::string::npos, cup.id << " onto " << other.id << ": " << a.label);
				}
			}
		}
	}
}
