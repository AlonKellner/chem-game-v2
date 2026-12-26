// (Stage 1528) Puzzle 41 with its fifth cup (GAME_SPEC §13.7 Puzzles; docs/roadmap/PUZZLE_WALKTHROUGHS.md, iteration 4,
// round 3): saltpetre water, told by the cold. Replaces Stage 1335's 41 case (the bench it played changed). Each puzzle
// stage's tests in a file of their own.
#include "lab/lab.hpp"
#include "lab/conditions.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <memory>
#include <string>
#include <vector>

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
nlohmann::json pour(const std::string &from, const std::string &to) {
	return nlohmann::json{ { "do", "pour" }, { "from", from }, { "to", to }, { "all", true } };
}
nlohmann::json pour_ml(const std::string &from, const std::string &to, double ml) {
	return nlohmann::json{ { "do", "pour" }, { "from", from }, { "to", to }, { "ml", ml } };
}
nlohmann::json wait_s(double s) {
	return nlohmann::json{ { "do", "wait" }, { "seconds", s } };
}
nlohmann::json tip_g(const std::string &from, const std::string &to, const char *species, double g) {
	return nlohmann::json{ { "do", "tip" }, { "from", from }, { "to", to }, { "species", species }, { "g", g } };
}
nlohmann::json stir(const std::string &vessel, bool on) {
	return nlohmann::json{ { "do", "stir" }, { "vessel", vessel }, { "on", on } };
}
nlohmann::json stand_in(const std::string &item_id, const char *in) {
	return nlohmann::json{ { "do", "stand" }, { "item", item_id }, { "in", in } };
}
lab::ItemView item(const lab::Lab &l, const std::string &id) { // (a copy: view() is made anew each call)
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
void heat(lab::Lab &l, const std::string &vessel, double valve) {
	must(l, nlohmann::json{ { "do", "heat" }, { "burner", "burner" }, { "vessel", vessel } });
	must(l, nlohmann::json{ { "do", "valve" }, { "burner", "burner" }, { "to", valve } });
}
void off(lab::Lab &l) {
	must(l, nlohmann::json{ { "do", "valve" }, { "burner", "burner" }, { "to", 0 } });
	must(l, nlohmann::json{ { "do", "unheat" }, { "burner", "burner" } });
}
// heated until less than `left` g of water is left, then the burner off
void boil_down(lab::Lab &l, const std::string &vessel, double left, double valve) {
	heat(l, vessel, valve);
	must(l, nlohmann::json{ { "do", "wait_until" }, { "item", vessel }, { "species", "water" }, { "below_g", left }, { "timeout", 3000 } });
	off(l);
}

constexpr const char *BENCH = "data/puzzles/four_clear_cups.json";
const std::vector<std::string> CUPS = { "cup_a", "cup_b", "cup_c", "cup_d", "cup_e" };
const std::vector<std::string> TUBES = { "t1", "t2", "t3", "t4", "t5", "t6" };

double solids(const lab::Lab &l, const std::string &id) {
	return grams_in(l, id, "sodium_chloride") + grams_in(l, id, "potassium_nitrate");
}
// a crumb of chalk into a tube: whether it fizzes (goes) within two minutes
bool fizzes(lab::Lab &l, const std::string &tube) {
	const double before = grams_in(l, tube, "calcium_carbonate");
	if (before < 0.015) {
		must(l, tip_g("chalk", tube, "calcium_carbonate", 0.02));
	}
	must(l, wait_s(120));
	return grams_in(l, tube, "calcium_carbonate") < 0.015;
}
// a few drops boiled dry on the dish: whether they leave a crust (the dish keeps the crusts before)
bool crust(lab::Lab &l, const std::string &cup) {
	const double before = solids(l, "dish");
	must(l, pour_ml(cup, "dish", 2));
	boil_down(l, "dish", 0.01, 0.1);
	must(l, wait_s(60));
	return solids(l, "dish") > before + 0.01;
}
// 5 mL boiled down in a tube to under `left` g of water, cooled 5 minutes, stood in the ice and stirred 20 minutes:
// the grams of crystals in it
double cold_back(lab::Lab &l, const std::string &cup, const std::string &tube, double left) {
	must(l, pour_ml(cup, tube, 5));
	if (left > 0.0) {
		boil_down(l, tube, left, 0.04);
		MESSAGE("  " << cup << " boiled down: " << grams_in(l, tube, "water") << " g of water, " << solids(l, tube) << " g solid at " << item(l, tube).celsius << " C");
		for (const lab::ItemView &it : l.view().items) {
			const double na = lab::grams(it, "sodium_ion") + lab::grams(it, "potassium_ion") + lab::grams(it, "sodium_chloride") + lab::grams(it, "potassium_nitrate");
			if (na > 1e-4) {
				MESSAGE("  salt " << na << " g in " << it.id << " (" << it.kind << ")");
			}
		}
		for (int k = 0; k < 1; ++k) {
			must(l, wait_s(30));
			for (const lab::ItemView &it : l.view().items) {
				const double na = lab::grams(it, "sodium_ion") + lab::grams(it, "potassium_ion") + lab::grams(it, "sodium_chloride") + lab::grams(it, "potassium_nitrate");
				if (na > 1e-4) {
					MESSAGE("  after 30 s: salt " << na << " g in " << it.id << " (" << it.kind << ")");
				}
			}
			{
				std::string all;
				for (const lab::SubstanceView &sv : item(l, tube).contents) {
					all += sv.species + (sv.wall ? "[wall]" : "") + sv.phase + "=" + std::to_string(sv.g) + " ";
				}
				MESSAGE("  contents: " << all);
			} // (glass rated to a 100 K quench: cooled first)
			MESSAGE("    +" << 30 * (k + 1) << " s: water " << grams_in(l, tube, "water") << ", kno3 " << grams_in(l, tube, "potassium_nitrate") << ", nacl " << grams_in(l, tube, "sodium_chloride") << ", " << item(l, tube).celsius << " C");
		}
		MESSAGE("  " << cup << " cooled: " << grams_in(l, tube, "water") << " g of water, ice " << grams_in(l, tube, "ice") << ", saltpetre " << grams_in(l, tube, "potassium_nitrate") << " g at " << item(l, tube).celsius << " C");
	}
	must(l, stand_in(tube, "bath"));
	must(l, stir(tube, true));
	for (const double s : { 300.0, 300.0, 600.0 }) {
		must(l, wait_s(s));
		MESSAGE("  " << cup << " in the ice: " << grams_in(l, tube, "potassium_nitrate") << " g of saltpetre, " << grams_in(l, tube, "sodium_chloride") << " g of salt, water " << grams_in(l, tube, "water") << " g, ice " << grams_in(l, tube, "ice") << " at " << item(l, tube).celsius << " C");
	}
	must(l, stir(tube, false));
	CHECK(grams_in(l, tube, "water") > 0.3); // (nothing ran out of a cracked tube)
	return solids(l, tube);
}

} // namespace

TEST_CASE("puzzles: 41, five clear cups: chalk finds the acid; the acid and a crumb find the caustic soda; drops boiled dry find the water; boiled down and cooled, only the saltpetre water gives crystals (Stage 1528)") {
	auto guess = bench_of(BENCH); // by height: the tallest the caustic soda, and so on
	must(*guess, pour("cup_e", "jug_soda"));
	must(*guess, pour("cup_b", "jug_saltpetre"));
	must(*guess, pour("cup_c", "jug_acid"));
	must(*guess, pour("cup_a", "jug_salt"));
	must(*guess, pour("cup_d", "jug_water"));
	must(*guess, wait_s(10));
	CHECK_FALSE(all_met(*guess));

	auto l = bench_of(BENCH);
	// 1. a crumb in a little of each: the acid fizzes
	std::string acid;
	for (size_t i = 0; i < CUPS.size(); ++i) {
		must(*l, pour_ml(CUPS[i], TUBES[i], 3));
		const bool f = fizzes(*l, TUBES[i]);
		MESSAGE(CUPS[i] << ": " << (f ? "fizzes" : "lies still"));
		acid = f ? CUPS[i] : acid;
	}
	REQUIRE(!acid.empty());
	// 2. a little of the acid found into the same tubes, where the crumb lay still: still in the caustic soda
	std::string soda;
	std::vector<std::string> rest;
	for (size_t i = 0; i < CUPS.size(); ++i) {
		if (CUPS[i] == acid) {
			continue;
		}
		must(*l, pour_ml(acid, TUBES[i], 2));
		const bool f = fizzes(*l, TUBES[i]);
		MESSAGE(CUPS[i] << " with the acid: " << (f ? "fizzes" : "lies still"));
		if (!f) {
			soda = CUPS[i];
		} else {
			rest.push_back(CUPS[i]);
		}
	}
	REQUIRE(!soda.empty());
	REQUIRE(rest.size() == 3);
	// 3. a few drops of each of the three boiled dry: nothing from the water
	std::string water;
	std::vector<std::string> salts;
	for (const std::string &c : rest) {
		const bool k = crust(*l, c);
		MESSAGE(c << " on the dish: " << (k ? "a crust" : "nothing"));
		if (k) {
			salts.push_back(c);
		} else {
			water = c;
		}
	}
	REQUIRE(!water.empty());
	REQUIRE(salts.size() == 2);
	// 4. a little of each crusting cup boiled down to a third and stood in the ice: crystals from the saltpetre alone
	const double first = cold_back(*l, salts[0], "pan_1", 1.5), second = cold_back(*l, salts[1], "pan_2", 1.5);
	MESSAGE("boiled down and cooled: " << salts[0] << " " << first << " g, " << salts[1] << " " << second << " g of crystals");
	CHECK(std::max(first, second) > 0.1); // (some 0.29 g by the sums)
	CHECK(std::min(first, second) < 0.005);
	const std::string saltpetre = first > second ? salts[0] : salts[1], salt = first > second ? salts[1] : salts[0];
	must(*l, pour(acid, "jug_acid"));
	must(*l, pour(soda, "jug_soda"));
	must(*l, pour(salt, "jug_salt"));
	must(*l, pour(saltpetre, "jug_saltpetre"));
	must(*l, pour(water, "jug_water"));
	must(*l, wait_s(10));
	for (const lab::Goal &g : l->view().goals) {
		CHECK_MESSAGE(g.met, g.id);
	}
	CHECK(all_met(*l));
}

TEST_CASE("puzzles: 41's wrong ways: the dish leaves a crust from both salts; the cold alone brings nothing back from either; saltpetre water called water fails (Stage 1528)") {
	auto l = bench_of(BENCH);
	// cup_c is the salt water and cup_e the saltpetre water (the bench's own; the player does not know it)
	CHECK(crust(*l, "cup_c"));
	CHECK(crust(*l, "cup_e"));
	const double salt = cold_back(*l, "cup_c", "t1", 0.0), saltpetre = cold_back(*l, "cup_e", "t2", 0.0);
	MESSAGE("the cold alone: salt water " << salt << " g, saltpetre water " << saltpetre << " g of crystals");
	CHECK(salt < 0.005);
	CHECK(saltpetre < 0.005); // (1 mol/kg: under what water holds at 0 C, 1.30)

	auto swapped = bench_of(BENCH); // the right road but the saltpetre water and the water swapped
	must(*swapped, pour("cup_a", "jug_acid"));
	must(*swapped, pour("cup_b", "jug_soda"));
	must(*swapped, pour("cup_c", "jug_salt"));
	must(*swapped, pour("cup_d", "jug_saltpetre"));
	must(*swapped, pour("cup_e", "jug_water"));
	must(*swapped, wait_s(10));
	CHECK_FALSE(all_met(*swapped));
	const auto &g = swapped->view().goals;
	const auto w = std::find_if(g.begin(), g.end(), [](const lab::Goal &x) { return x.id == "water"; });
	REQUIRE(w != g.end());
	CHECK_FALSE(w->met); // (no chloride, no sodium: only its nitrate and potassium keep it out)
}

TEST_CASE("probe: a hot pan stood in the ice (Stage 1528, not kept)") {
	auto l = bench_of(BENCH);
	must(*l, pour_ml("cup_c", "pan_1", 5));
	heat(*l, "pan_1", 0.1);
	must(*l, wait_s(60));
	off(*l);
	must(*l, wait_s(20));
	MESSAGE("before: water " << grams_in(*l, "pan_1", "water") << " g at " << item(*l, "pan_1").celsius << " C");
	must(*l, stand_in("pan_1", "bath"));
	for (int k = 0; k < 6; ++k) {
		must(*l, wait_s(5));
		MESSAGE("  +" << 5 * (k + 1) << " s: water " << grams_in(*l, "pan_1", "water") << " g, Na " << grams_in(*l, "pan_1", "sodium_ion") << " at " << item(*l, "pan_1").celsius << " C; bath water " << grams_in(*l, "bath", "water") << " g, Na " << grams_in(*l, "bath", "sodium_ion"));
	}
}
