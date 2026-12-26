// (Stage 1540) Puzzle 18 in three sets (GAME_SPEC §13.7 Puzzles; docs/roadmap/PUZZLE_WALKTHROUGHS.md 18, the user's round 3):
// set A, the same room (17a), set B, the same weight (17b), set C, neither (18, Stage 1324's five lumps), each a bench of its
// own on the density jar (Stage 1460), given in turn by the list's order. Each set is met when sorted right, and a lump in a
// tray not its metal spoils it (Stage 1209) with the set's hint.
#include "lab/a11y.hpp"
#include "lab/lab.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <memory>
#include <regex>
#include <sstream>
#include <string>
#include <vector>

namespace {

const char *SAME_ROOM = "data/puzzles/same_room.json";
const char *SAME_WEIGHT = "data/puzzles/same_weight.json";
const char *HEAVIER = "data/puzzles/heavier_for_size.json";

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
lab::ItemView item(const lab::Lab &l, const std::string &id) { // (a copy: view() is made anew each call)
	const lab::LabView v = l.view();
	const auto it = std::find_if(v.items.begin(), v.items.end(), [&](const lab::ItemView &x) { return x.id == id; });
	REQUIRE(it != v.items.end());
	return *it;
}
nlohmann::json tip(const std::string &from, const std::string &to, const std::string &species) {
	return nlohmann::json{ { "do", "tip" }, { "from", from }, { "to", to }, { "species", species }, { "all", true } };
}
nlohmann::json wait_s(double s) {
	return nlohmann::json{ { "do", "wait" }, { "seconds", s } };
}
// the lump's metal (the test knows; the player does not)
std::string metal_in(const lab::Lab &l, const std::string &lump) {
	for (const char *m : { "aluminium", "iron", "lead" }) {
		if (lab::grams(item(l, lump), m) > 0.0) {
			return m;
		}
	}
	return "";
}
bool all_met(const lab::Lab &l) {
	const auto &g = l.view().goals;
	return !g.empty() && std::all_of(g.begin(), g.end(), [](const lab::Goal &x) { return x.met; });
}
bool spoilt(const lab::Lab &l, const std::string &id) {
	for (const lab::Goal &s : l.view().spoils) {
		if (s.id == id) {
			return s.spoilt;
		}
	}
	FAIL("no spoil " << id);
	return false;
}
int spoils_met(const lab::Lab &l) {
	const auto &s = l.view().spoils;
	return static_cast<int>(std::count_if(s.begin(), s.end(), [](const lab::Goal &x) { return x.spoilt; }));
}

struct Reading {
	double g = 0.0, ml = 0.0;
};
// the lump into the tared jar: what the scale reads and how far the jar's level rose since the tare, by its marks
Reading weigh_in(lab::Lab &l, const std::string &lump, const std::string &metal) {
	must(l, tip(lump, "cylinder", metal));
	must(l, wait_s(5));
	const lab::ItemView scale = item(l, "scale"), jar = item(l, "cylinder");
	REQUIRE(scale.display_g.has_value());
	REQUIRE(scale.tare_ml.has_value());
	REQUIRE(jar.read_ml.has_value());
	return { *scale.display_g, *jar.read_ml - *scale.tare_ml };
}
// between the trays' labels (2.70, 7.87, 11.34 g in each mL)
std::string tray_for(double per_ml) {
	return per_ml < 5.3 ? "tray_al" : (per_ml < 9.6 ? "tray_fe" : "tray_pb");
}
// the walk-through's way: each lump into the jar, weight over rise, out of the jar into that tray
std::vector<Reading> sorted_by_the_jar(lab::Lab &l, const std::vector<std::string> &lumps) {
	std::vector<Reading> out;
	for (const std::string &lump : lumps) {
		const std::string m = metal_in(l, lump);
		REQUIRE(!m.empty());
		const Reading r = weigh_in(l, lump, m);
		REQUIRE(r.ml >= 1.0);
		const std::string tray = tray_for(r.g / r.ml);
		MESSAGE(lump << ": reads " << r.g << " g, +" << r.ml << " mL: " << r.g / r.ml << " g in each mL, to " << tray);
		must(l, tip("cylinder", tray, m));
		must(l, wait_s(5));
		out.push_back(r);
	}
	return out;
}

} // namespace

TEST_CASE("puzzles: 17a, the same room: each lump raises the jar's water 5 mL and the scale tells them apart; sorted by it, met, nothing spoilt (Stage 1540)") {
	auto l = bench_of(SAME_ROOM);
	const std::vector<Reading> r = sorted_by_the_jar(*l, { "lump_1", "lump_2", "lump_3" }); // lead, aluminium, iron
	for (const Reading &x : r) {
		CHECK(x.ml == doctest::Approx(5.0).epsilon(0.05)); // the same room, to the jar's 1 mL marks
	}
	CHECK(r[0].g == doctest::Approx(56.70).epsilon(0.002));
	CHECK(r[1].g == doctest::Approx(13.50).epsilon(0.002)); // (13.496: the balance reads conventional mass)
	CHECK(r[2].g == doctest::Approx(39.37).epsilon(0.002));
	CHECK(all_met(*l));
	CHECK(spoils_met(*l) == 0);
	// the jar given back as it was: nothing on the scale, nothing risen
	CHECK(item(*l, "scale").display_g.value_or(-1.0) == doctest::Approx(0.0).epsilon(0.001));
}

TEST_CASE("puzzles: 17a, the extremes swapped: the lead into aluminium's tray spoils the bench with the set's hint, and no goal there is met (Stage 1540)") {
	auto l = bench_of(SAME_ROOM);
	REQUIRE(l->view().spoils.size() == 2); // (the extremes swapped: lead in aluminium's tray, aluminium in lead's)
	must(*l, tip("lump_1", "tray_al", "lead"));
	must(*l, wait_s(5));
	CHECK(spoilt(*l, "pb_in_al"));
	CHECK(spoils_met(*l) == 1);
	CHECK_FALSE(all_met(*l));
	for (const lab::Goal &s : l->view().spoils) {
		CHECK(s.hint.find("same room") != std::string::npos); // (the set's own hint, on every one of its spoils)
	}
}

TEST_CASE("puzzles: 17b, the same weight: the scale reads the same for each; the water rises 1.9, 5.6 and 1.3 mL; by the rise, met (Stage 1540)") {
	auto l = bench_of(SAME_WEIGHT);
	const std::vector<Reading> r = sorted_by_the_jar(*l, { "lump_1", "lump_2", "lump_3" }); // iron, aluminium, lead
	// weight cannot sort them: the same to the scale's last digit (each lump's mass the one that reads 15.00 g in the room's air: aluminium 15.004, iron 15.000, lead 14.999)
	CHECK(std::lround(r[0].g * 100.0) == std::lround(r[1].g * 100.0));
	CHECK(std::lround(r[1].g * 100.0) == std::lround(r[2].g * 100.0));
	CHECK(r[0].g == doctest::Approx(15.0).epsilon(0.001));
	CHECK(r[0].ml == doctest::Approx(1.91).epsilon(0.1)); // (read from the jar's marks)
	CHECK(r[1].ml == doctest::Approx(5.56).epsilon(0.1));
	CHECK(r[2].ml == doctest::Approx(1.32).epsilon(0.15));
	// readable: the jar's reading tells iron from lead, 2.1 from 1.4 mL, even as a person rounds it to half a mL (the marks are 1 mL)
	CHECK(r[0].ml - r[2].ml >= 0.5);
	CHECK(tray_for(r[0].g / (std::round(r[0].ml * 2.0) / 2.0)) == "tray_fe");
	CHECK(tray_for(r[1].g / (std::round(r[1].ml * 2.0) / 2.0)) == "tray_al");
	CHECK(tray_for(r[2].g / (std::round(r[2].ml * 2.0) / 2.0)) == "tray_pb");
	CHECK(all_met(*l));
	CHECK(spoils_met(*l) == 0);
}

TEST_CASE("puzzles: 17b, big is heavy: the biggest lump into lead's tray spoils the bench with the set's hint (Stage 1540)") {
	auto l = bench_of(SAME_WEIGHT);
	must(*l, tip("lump_2", "tray_pb", "aluminium")); // (5.6 mL of aluminium, the biggest)
	must(*l, wait_s(5));
	CHECK(spoilt(*l, "al_in_pb"));
	CHECK_FALSE(all_met(*l));
	CHECK(l->view().spoils.size() == 2); // (the biggest in lead's tray, the smallest in aluminium's)
	CHECK(l->view().spoils.front().hint.find("weigh the same") != std::string::npos);
}

TEST_CASE("puzzles: 18, by weight as in set A: iron goes to aluminium's tray and lead to iron's, and the bench is spoilt; by weight over rise, met, nothing spoilt (Stage 1540)") {
	auto weight = bench_of(HEAVIER);
	const char *by_weight[] = { "lump_3", "lump_1", "lump_4", "lump_5", "lump_2" }; // 2.7, 15.75, 34.02, 39.37, 45.36 g (1, 2, 3, 5 and 4 mL): the two lightest in aluminium's tray, the two middle in iron's, the heaviest in lead's: the same two ways wrong as before
	const char *trays[] = { "tray_al", "tray_al", "tray_fe", "tray_fe", "tray_pb" };
	for (int i = 0; i < 5; ++i) {
		must(*weight, tip(by_weight[i], trays[i], metal_in(*weight, by_weight[i])));
	}
	must(*weight, wait_s(5));
	CHECK_FALSE(all_met(*weight));
	CHECK(spoilt(*weight, "fe_in_al"));
	CHECK(spoilt(*weight, "pb_in_fe"));
	auto l = bench_of(HEAVIER);
	sorted_by_the_jar(*l, { "lump_1", "lump_2", "lump_3", "lump_4", "lump_5" });
	CHECK(all_met(*l));
	CHECK(spoils_met(*l) == 0);
}

TEST_CASE("puzzles: 18 in three sets: given in turn, 17a, 17b, 18 one after another in the list, each a secret bench whose trays read the data's densities (Stage 1540)") {
	const nlohmann::json catalogue = nlohmann::json::parse(pupil::read("data/puzzles.json"));
	std::vector<std::string> ids;
	for (const nlohmann::json &e : catalogue.at("experiments")) {
		ids.push_back(e.at("id").get<std::string>());
	}
	const auto at = [&](const char *id) { return std::find(ids.begin(), ids.end(), id) - ids.begin(); };
	CHECK(at("same_weight") == at("same_room") + 1);
	CHECK(at("heavier_for_size") == at("same_weight") + 1);
	for (const char *path : { SAME_ROOM, SAME_WEIGHT, HEAVIER }) {
		CAPTURE(path);
		auto l = bench_of(path);
		CHECK(l->view().secret);
		CHECK(item(*l, "tray_al").label == "aluminium: 2.70 g in each mL");
		CHECK(item(*l, "tray_fe").label == "iron: 7.87 g in each mL");
		CHECK(item(*l, "tray_pb").label == "lead: 11.34 g in each mL");
		CHECK(item(*l, "scale").tare_ml.has_value()); // (the jar on the scale, tared)
	}
}

namespace {

std::unique_ptr<lab::Ui> open_ui(const std::string &path) {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read(path), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->frame(1.0 / 60.0);
	ui->whole_view();
	ui->frame(1.0 / 60.0);
	return ui;
}
// an item chosen as a person does (pointed at, the right button): its details' rows
std::string details(lab::Ui &ui, const std::string &id) {
	float x = 0, y = 0;
	REQUIRE(ui.locate("item:" + id, x, y));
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
	std::string rows;
	for (const lab::a11y::Element &e : ui.elements()) {
		rows = e.name == "readout:rows" ? e.value : rows;
	}
	std::istringstream painted(ui.draw().text); // (and the readout's painted line, as Stage 1460's test reads it)
	for (std::string line; std::getline(painted, line);) {
		rows += line.find("reads ") != std::string::npos ? "\n" + line : "";
	}
	ui.key(lab::Ui::KeyEscape);
	ui.frame(1.0 / 60.0);
	return rows;
}

} // namespace

TEST_CASE("puzzles: 17a and 17b at a person's pace: a lump tells neither weight nor room; the hand reads only the scale's \"reads 56.7 g, +5 mL\" and sorts them (Stage 1540)") {
	for (const char *path : { SAME_ROOM, SAME_WEIGHT }) {
		CAPTURE(path);
		std::unique_ptr<lab::Ui> ui = open_ui(path);
		for (const char *lump : { "lump_1", "lump_2", "lump_3" }) {
			CAPTURE(lump);
			const std::string of_lump = details(*ui, lump);
			CHECK_MESSAGE(of_lump.find(" g in it") == std::string::npos, of_lump);
			CHECK_MESSAGE(of_lump.find("mL solids and liquids") == std::string::npos, of_lump);
			const std::string m = metal_in(ui->lab(), lump); // (the chip "Tip the solid" names none; the test needs its id)
			std::string why;
			REQUIRE(ui->lab().command(tip(lump, "cylinder", m).dump(), why));
			for (int k = 0; k < 300; ++k) {
				ui->frame(1.0 / 60.0);
			}
			const std::string said = details(*ui, "scale");
			std::smatch r;
			REQUIRE_MESSAGE(std::regex_search(said, r, std::regex("reads ([0-9.]+) g, \\+([0-9]+) mL")), said);
			const double g = std::stod(r[1].str()), ml = std::stod(r[2].str());
			const std::string tray = tray_for(g / ml);
			MESSAGE(lump << ": " << r[0].str() << ", to " << tray);
			REQUIRE(ui->lab().command(tip("cylinder", tray, m).dump(), why));
			for (int k = 0; k < 300; ++k) {
				ui->frame(1.0 / 60.0);
			}
		}
		CHECK(all_met(ui->lab()));
	}
}
