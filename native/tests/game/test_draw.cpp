// A draw by height (GAME_SPEC §13 `fill` at a height, §18 DR1; Stage 474, T-SEP-4; docs/TDD_474_COLUMN_READ_BY_HEIGHT.md):
// a pipette draws where its tip stands, each layer by its profile, a suspension's solids by its zones.
#include "lab/draw.hpp"
#include "lab/lab.hpp"
#include "lab/tables.hpp"
#include "lab/ui.hpp"
#include "reach.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace {

using nlohmann::json;

std::unique_ptr<lab::Lab> open(const std::string &text) {
	std::string why;
	auto l = lab::Lab::open(text, why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l;
}
void ok(lab::Lab &l, const json &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c.dump(), why), c.dump() << ": " << why);
}
lab::ItemView item(const lab::Lab &l, const std::string &id) {
	for (const lab::ItemView &v : l.view().items) {
		if (v.id == id) {
			return v;
		}
	}
	FAIL("no item " << id);
	return {};
}
// mol of each species an item holds, by its id
std::map<std::string, double> mol_of(const lab::ItemView &v) {
	std::map<std::string, double> out;
	for (const lab::SubstanceView &s : v.contents) {
		if (!s.wall) {
			out[s.species] += s.mol;
		}
	}
	return out;
}
double mol(const lab::ItemView &v, const std::string &species) {
	const auto m = mol_of(v);
	const auto at = m.find(species);
	return at == m.end() ? 0.0 : at->second;
}
// mol of a metal or of chloride, however it stands in the solution (its salt, its ion)
double ion(const lab::ItemView &v, const std::string &name) {
	double n = mol(v, name + "_ion");
	for (const char *salt : { "_sulfate_aq", "_chloride_aq" }) {
		n += mol(v, name + salt);
	}
	return n;
}
// a bench of a 5 mL pipette and the items given
std::string bench(const std::string &items) {
	return R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000}, "items": [{"id": "pipette", "kind": "vessel", "glassware": "pipette", "volume_ml": 5, "wall": "glass", "wall_g": 10, "at": [4, 0]}, )" +
		items + "]}";
}
const std::string LAYERED = R"({"id": "beaker", "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80, "at": [26, 22],
	"layers": [{"water": {"g": 80.0}, "nickel_sulfate_aq": {"mol": 0.064}}, {"water": {"g": 80.0}, "copper_sulfate_aq": {"mol": 0.112}}]})";

} // namespace

TEST_CASE("invariant DR1: a draw takes what is there: never more than a cell held, never a wall, and the whole of it where its slab is the whole; it fires on each (Stage 474)") {
	const chem::SpeciesTable &t = lab::builtin_table();
	const chem::SpeciesId water = t.find("water"), salt = t.find("sodium_chloride_aq"), glass = t.find("glass");
	REQUIRE(water.index >= 0);
	REQUIRE(salt.index >= 0);
	REQUIRE(glass.index >= 0);
	std::vector<int64_t> amount(t.species_count(), 0);
	amount[static_cast<size_t>(water.index)] = 1000;
	amount[static_cast<size_t>(salt.index)] = 10;
	amount[static_cast<size_t>(glass.index)] = 50;
	const std::vector<lab::draw::Held> held{ { 3, amount } };
	const std::vector<bool> none(t.species_count(), false);
	const auto take = [](chem::SpeciesId s, int64_t q) { return chem::SpeciesAmount{ s, chem::Amount{ q } }; };
	CHECK(lab::draw::check_DR1(t, held, { { 3, { take(water, 500), take(salt, 5) } } }, false, none).empty());
	CHECK(lab::draw::check_DR1(t, held, { { 3, { take(water, 1000), take(salt, 10) } } }, true, none).empty());
	// corrupted: a quantum more than it held; a wall; a cell it does not draw from; a whole draw that leaves a quantum
	CHECK(lab::draw::check_DR1(t, held, { { 3, { take(water, 1001) } } }, false, none).find("DR1") == 0);
	CHECK(lab::draw::check_DR1(t, held, { { 3, { take(glass, 1) } } }, false, none).find("DR1") == 0);
	CHECK(lab::draw::check_DR1(t, held, { { 4, { take(water, 1) } } }, false, none).find("DR1") == 0);
	CHECK(lab::draw::check_DR1(t, held, { { 3, { take(water, 1000), take(salt, 9) } } }, true, none).find("DR1") == 0);
}

TEST_CASE("draw: a pipette's tip at the foot of a layered beaker draws its lower liquid, at its top the upper, nothing made or lost (Stage 474)") {
	for (const auto &[at_mm, lower] : std::vector<std::pair<double, bool>>{ { 2.0, true }, { 1000.0, false } }) {
		auto l = open(bench(LAYERED));
		const lab::ItemView before = item(*l, "beaker");
		ok(*l, json{ { "do", "fill" }, { "item", "pipette" }, { "from", "beaker" }, { "at_mm", at_mm } });
		const lab::ItemView p = item(*l, "pipette"), after = item(*l, "beaker");
		const double copper = ion(p, "copper"), nickel = ion(p, "nickel");
		INFO("at " << at_mm << " mm: copper " << copper << ", nickel " << nickel);
		CHECK(p.condensed_ml == doctest::Approx(5.0).epsilon(0.01));
		if (lower) {
			CHECK(copper > 0.0);
			CHECK(nickel < 1e-3 * copper);
		} else {
			CHECK(nickel > 0.0);
			CHECK(copper < 1e-3 * nickel);
		}
		// what left the beaker is what the pipette holds (each metal, and water)
		for (const std::string metal : { "copper", "nickel" }) {
			CAPTURE(metal);
			CHECK(ion(after, metal) + ion(p, metal) == doctest::Approx(ion(before, metal)).epsilon(1e-9));
		}
		CHECK(mol(after, "water") + mol(p, "water") == doctest::Approx(mol(before, "water")).epsilon(1e-9));
	}
}

TEST_CASE("draw: from a solution mixed through, a pipette draws the same wherever its tip stands, as the draw from its top does (Stage 474)") {
	const std::string beaker = R"({"id": "beaker", "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80, "at": [26, 22], "contents": {"water": {"g": 150}, "sodium_chloride_aq": {"mol": 0.15}}})";
	double share = -1.0;
	for (const double at_mm : { -1.0, 1.0, 20.0, 1000.0 }) {
		auto l = open(bench(beaker));
		ok(*l, at_mm < 0.0 ? json{ { "do", "fill" }, { "item", "pipette" }, { "from", "beaker" } }
						   : json{ { "do", "fill" }, { "item", "pipette" }, { "from", "beaker" }, { "at_mm", at_mm } });
		const lab::ItemView p = item(*l, "pipette");
		const double s = ion(p, "sodium") / mol(p, "water");
		REQUIRE(s > 0.0);
		INFO("at " << at_mm << " mm: " << s);
		if (share < 0.0) {
			share = s;
		}
		CHECK(s == doctest::Approx(share).epsilon(1e-6));
		CHECK(p.condensed_ml == doctest::Approx(5.0).epsilon(0.01));
	}
}

TEST_CASE("draw: in a settling suspension a pipette's tip in the cloud draws the cloud's share of its solids; settled, a draw from the top takes of its bed only what the slab reaches (Stage 474)") {
	const std::string tube = R"({"id": "tube", "kind": "vessel", "glassware": "centrifuge_tube", "volume_ml": 15, "wall": "glass", "wall_g": 15, "at": [20, 22], "contents": {"water": {"g": 10}, "copper_sulfate_aq": {"mol": 0.002}}},
		{"id": "base", "kind": "vessel", "glassware": "beaker", "volume_ml": 50, "wall": "glass", "wall_g": 50, "at": [30, 22], "contents": {"water": {"g": 4.5}, "sodium_hydroxide_aq": {"mol": 0.0045}}})";
	auto l = open(bench(tube));
	ok(*l, json{ { "do", "pour" }, { "from", "base" }, { "to", "tube" }, { "all", true } });
	ok(*l, json{ { "do", "wait" }, { "seconds", 2.0 } });
	const lab::ItemView v = item(*l, "tube");
	const double solid = mol(v, "copper_hydroxide");
	REQUIRE(solid > 0.0);
	REQUIRE(v.suspended > 0.5);
	// held up through it: a draw from its middle takes about its share (5 mL of some 14.5)
	auto mid = l->copy();
	ok(*mid, json{ { "do", "fill" }, { "item", "pipette" }, { "from", "tube" }, { "at_mm", 50.0 } });
	const double drawn = mol(item(*mid, "pipette"), "copper_hydroxide");
	CHECK(drawn > 0.2 * solid);
	CHECK(drawn < 0.5 * solid);
	// let it settle (some hours at most): over its cloud's top a draw is clear
	for (int k = 0; k < 12 && item(*l, "tube").suspended > 0.05; ++k) {
		ok(*l, json{ { "do", "wait" }, { "seconds", 1800.0 } });
	}
	const lab::ItemView settled = item(*l, "tube");
	INFO("suspended " << settled.suspended);
	REQUIRE(settled.suspended <= 0.05);
	// its bed: its solids (3.93 g/cm^3) fill bed_share of it; a gel's bed is most of the tube. A 5 mL slab from the top
	// reaches into it by what the clear liquid over it falls short of 5 mL, and takes the bed's share of that
	const double solid_ml = solid * 97.561 / 3.93, bulk_ml = settled.liquid_ml + solid_ml, bed_ml = solid_ml / settled.bed_share;
	const double reaches = std::clamp((5.0 - (bulk_ml - bed_ml)) / bed_ml, 0.0, 1.0);
	ok(*l, json{ { "do", "fill" }, { "item", "pipette" }, { "from", "tube" }, { "at_mm", 1000.0 } });
	const double top = mol(item(*l, "pipette"), "copper_hydroxide");
	MESSAGE("settled: its bed " << bed_ml << " mL of " << bulk_ml << "; a draw from its top takes " << top / solid << " of its solids, the slab's reach " << reaches);
	CHECK(top / solid == doctest::Approx(reaches).epsilon(0.05));
	CHECK(top / solid < drawn / solid);
}

TEST_CASE("draw: a salt solution spun for a day is graded: a pipette at its foot draws it saltier than one at its top, each from where its tip stood, read by the profile of the layer it is in (Stage 474)") {
	// a 50 mL tube of 1 mol/kg sodium chloride, and its balance of water across the rotor, spun at 4000 rpm for a day
	// (its windage off: the salt's own gradient alone)
	const std::string items = R"({"id": "spinner", "kind": "centrifuge", "at": [30, 20]},
		{"id": "salt", "kind": "vessel", "glassware": "centrifuge_tube", "volume_ml": 50, "wall": "glass", "wall_g": 30, "at": [14, 22], "contents": {"water": {"g": 40}, "sodium_chloride_aq": {"mol": 0.04}}},
		{"id": "water", "kind": "vessel", "glassware": "centrifuge_tube", "volume_ml": 50, "wall": "glass", "wall_g": 30, "at": [18, 22], "contents": {"water": {"g": 42.3}}})";
	auto l = open(bench(items));
	ok(*l, json{ { "do", "knob" }, { "id", "rotor.windage" }, { "on", false } });
	ok(*l, json{ { "do", "load" }, { "centrifuge", "spinner" }, { "item", "salt" } });
	ok(*l, json{ { "do", "load" }, { "centrifuge", "spinner" }, { "item", "water" }, { "place", 4 } });
	ok(*l, json{ { "do", "lid" }, { "centrifuge", "spinner" }, { "open", false } });
	ok(*l, json{ { "do", "spin" }, { "centrifuge", "spinner" }, { "rpm", 4000 } });
	ok(*l, json{ { "do", "wait" }, { "seconds", 86400.0 } });
	ok(*l, json{ { "do", "stop" }, { "centrifuge", "spinner" } });
	ok(*l, json{ { "do", "wait" }, { "seconds", 60.0 } });
	ok(*l, json{ { "do", "lid" }, { "centrifuge", "spinner" }, { "open", true } });
	ok(*l, json{ { "do", "unload" }, { "centrifuge", "spinner" }, { "item", "salt" } });
	const lab::ItemView spun = item(*l, "salt");
	const double mean = ion(spun, "sodium") / mol(spun, "water");
	REQUIRE(mean > 0.0);
	MESSAGE("its layers: " << spun.layers.size());
	std::array<double, 2> share{};
	for (int k = 0; k < 2; ++k) {
		auto drawn = l->copy();
		ok(*drawn, json{ { "do", "fill" }, { "item", "pipette" }, { "from", "salt" }, { "at_mm", k == 0 ? 0.0 : 1000.0 } });
		const lab::ItemView p = item(*drawn, "pipette");
		share[static_cast<size_t>(k)] = ion(p, "sodium") / mol(p, "water");
	}
	for (const double mm : { 0.0, 3.0, 6.0, 10.0, 15.0, 20.0, 30.0, 45.0, 60.0, 80.0, 100.0, 1000.0 }) { // TMP1041
		auto drawn = l->copy();
		ok(*drawn, json{ { "do", "fill" }, { "item", "pipette" }, { "from", "salt" }, { "at_mm", mm } });
		const lab::ItemView p = item(*drawn, "pipette");
		MESSAGE("TMP1041 at " << mm << " mm: " << (ion(p, "sodium") / mol(p, "water") / mean - 1.0) << " sodium " << ion(p, "sodium") << " water " << mol(p, "water"));
	}
	{ // TMP1041: the original, not a copy
		ok(*l, json{ { "do", "fill" }, { "item", "pipette" }, { "from", "salt" }, { "at_mm", 0.0 } });
		const lab::ItemView p = item(*l, "pipette");
		MESSAGE("TMP1041 original at its foot: " << (ion(p, "sodium") / mol(p, "water") / mean - 1.0));
	}
	MESSAGE("salt a mole of water: at its foot " << share[0] << ", at its top " << share[1] << ", through it " << mean);
	// (a day is some half of its slowest mode's time, h^2 / (pi^2 D): its ends a tenth of a per cent from its mean)
	CHECK(share[0] > mean * (1.0 + 5e-4));
	CHECK(share[1] < mean * (1.0 - 5e-4));
	CHECK(share[0] > share[1] * (1.0 + 1.5e-3));
}

TEST_CASE("draw: by hand at a person's pace, an empty pipette carried over a layered beaker shows its tip's height and, put down with its tip low, draws the lower liquid; high, the upper (Stage 474)") {
	for (const bool low : { true, false }) {
		std::string why;
		auto ui = lab::Ui::open(bench(LAYERED), why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		ui->whole_view();
		float px = 0, py = 0, foot_y = 0, fx = 0, bx = 0, by = 0, top_y = 0;
		REQUIRE(reach::locate(*ui, "item:pipette", px, py));
		REQUIRE(reach::locate(*ui, "item:pipette@0.5,1", fx, foot_y)); // (its tip, under where it is held)
		REQUIRE(reach::locate(*ui, "item:beaker@0.5,0.97", bx, by)); // (just over the beaker's floor)
		REQUIRE(reach::locate(*ui, "item:beaker@0.5,0.55", fx, top_y)); // (in its upper liquid)
		const float tip_below = foot_y - py, to_y = (low ? by : top_y) - tip_below;
		ui->pointer(px, py, false);
		ui->pointer(px, py, true);
		ui->pointer(px, py, false);
		for (int k = 1; k <= 30; ++k) { // (a second carrying it over)
			const float s = static_cast<float>(k) / 30.0f;
			ui->pointer(px + s * (bx - px), py + s * (to_y - py), false);
			ui->frame(1.0 / 30.0);
		}
		ui->pointer(bx, to_y, true);
		ui->pointer(bx, to_y, false);
		for (int k = 0; k < 10; ++k) {
			ui->frame(1.0 / 30.0);
		}
		const lab::ItemView p = item(ui->lab(), "pipette");
		const double copper = ion(p, "copper"), nickel = ion(p, "nickel");
		INFO((low ? "low" : "high") << ": said '" << ui->message() << "', copper " << copper << ", nickel " << nickel);
		CHECK(p.condensed_ml == doctest::Approx(5.0).epsilon(0.01));
		if (low) {
			CHECK(copper > 0.0);
			CHECK(nickel < 1e-3 * copper);
		} else {
			CHECK(nickel > 0.0);
			CHECK(copper < 1e-3 * nickel);
		}
	}
}
