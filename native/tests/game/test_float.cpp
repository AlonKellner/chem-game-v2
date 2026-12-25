// Floating and banding (GAME_SPEC §6 A settling suspension, Floating and banding; Stage 485, T-SEP-11;
// docs/TDD_485_FLOATING_AND_BANDING.md): the plastics' data at their sources' conditions.
#include "lab/contents.hpp"
#include "lab/glassware.hpp"
#include "lab/lab.hpp"
#include "lab/tables.hpp"

#include <chem/species.hpp>

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <cmath>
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
// a liquid's density as a density meter reads it at 20 C: a beaker of `contents` (a JSON object of species)
double read_density(const std::string &contents) {
	const std::string bench = R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000}, "readings": "truth", "items": [
		{"id": "meter", "kind": "density_meter", "at": [16, 20]},
		{"id": "beaker", "kind": "vessel", "glassware": "beaker", "volume_ml": 2000, "wall": "glass", "wall_g": 80, "at": [26, 22], "contents": )" +
		contents + "}]}";
	auto l = open(bench);
	ok(*l, json{ { "do", "sample" }, { "density_meter", "meter" }, { "from", "beaker" } });
	const lab::ItemView v = item(*l, "meter");
	REQUIRE(v.sample.g_cm3);
	return *v.sample.g_cm3;
}
// a plastic's density as the table holds it, g/cm3
double density_of(const std::string &id) {
	const chem::SpeciesTable &t = *lab::builtin_tables().species;
	const chem::SpeciesId s = t.find(id);
	REQUIRE(s.index >= 0);
	return static_cast<double>(t.molar_mass_ug(s)) * 1e-9 / t.species(s).molar_volume * 1e-3;
}

const std::vector<std::string> PLASTICS{ "polypropylene", "polyethylene", "polystyrene", "nylon_66", "pmma", "pet" };

} // namespace

TEST_CASE("float: each plastic floats or sinks in the RSC's liquids as the RSC finds it (Stage 485)") {
	// RSC Education, Identifying polymers by density: its liquids at 20 C, 0.91 (471 g of ethanol in 439 cm3 of water),
	// 0.94 (354 g in 586 cm3), water; its 1.15 a sodium chloride solution here (20 % by mass, the CRC's 1.1478; the RSC's
	// is potassium carbonate's). Its ranges: PP 0.89-0.91, HDPE 0.94-0.96, PS 1.04-1.11 ("PS floats in 1.15 and sinks in
	// 1.00"), PET 1.38-1.40; nylon 6,6 and PMMA by AmesWeb's 1.135 and 1.190
	struct Liquid {
		const char *name, *contents;
		double rsc;
	};
	const std::vector<Liquid> liquids{
		{ "0.91", R"({"ethanol": {"g": 471}, "water": {"g": 438.2}})", 0.91 },
		{ "0.94", R"({"ethanol": {"g": 354}, "water": {"g": 584.9}})", 0.94 },
		{ "water", R"({"water": {"g": 1000}})", 1.00 },
		{ "sodium chloride 20 %", R"({"water": {"g": 800}, "sodium_chloride_aq": {"mol": 3.4222}})", 1.15 },
	};
	// floats (true) or sinks, as the RSC's ranges and AmesWeb's values have them, by liquid
	const std::vector<std::vector<bool>> expected{
		{ true, false, false, false, false, false }, // 0.91: PP (0.89-0.91) floats, HDPE sinks
		{ true, false, false, false, false, false }, // 0.94: HDPE (0.94-0.96) sinks
		{ true, true, false, false, false, false },	 // water: PE and PP float, the rest sink
		{ true, true, true, true, false, false },	 // 1.15: PS floats, nylon 6,6 (1.135) floats, PMMA and PET sink
	};
	for (size_t k = 0; k < liquids.size(); ++k) {
		const double rho = read_density(liquids[k].contents);
		MESSAGE(liquids[k].name << ": reads " << rho << " g/cm3 (the RSC's " << liquids[k].rsc << ")");
		CHECK(std::fabs(rho - liquids[k].rsc) < 0.01);
		for (size_t p = 0; p < PLASTICS.size(); ++p) {
			// (worked out before the message: density_of checks too, and a check inside a message being printed waits for ever)
			const double plastic = density_of(PLASTICS[p]);
			CHECK_MESSAGE((plastic < rho) == expected[k][p], PLASTICS[p] << " (" << plastic << ") in " << std::string(liquids[k].name));
		}
	}
}

TEST_CASE("float: a plastic's heat capacity is the ATHAS data bank's (Stage 485)") {
	// Gaur and Wunderlich, J. Phys. Chem. Ref. Data 10-12 (1981-83), recommended data at 298.15 K, J/(K mol of repeat
	// unit): polyethylene a CH2 21.70 crystalline, 30.81 amorphous (HDPE taken 70 % crystalline, a C2H4); polypropylene
	// 67.76 and 88.07 (half crystalline); amorphous polystyrene 126.5, PMMA 137.0, PET 223.8; nylon 6,6 below its glass
	// transition 329.2
	const chem::SpeciesTable &t = *lab::builtin_tables().species;
	const auto cp = [&](const char *id) { return t.species(t.find(id)).cp; };
	CHECK(cp("polyethylene") == doctest::Approx(2.0 * (0.7 * 21.70 + 0.3 * 30.81)).epsilon(1e-3));
	CHECK(cp("polypropylene") == doctest::Approx(0.5 * (67.76 + 88.07)).epsilon(1e-3));
	CHECK(cp("polystyrene") == doctest::Approx(126.5).epsilon(1e-6));
	CHECK(cp("pmma") == doctest::Approx(137.0).epsilon(1e-6));
	CHECK(cp("pet") == doctest::Approx(223.8).epsilon(1e-6));
	CHECK(cp("nylon_66") == doctest::Approx(329.2).epsilon(1e-6));
}

namespace {

// a 250 mL beaker of 200 g of water at 20 C (`at` its column on a 28 x 15 bench) with `contents` more
std::string beaker_bench(const std::string &more) {
	return R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "beaker", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [10, 7], "contents": {"water": {"g": 200})" +
		more + "}}]}";
}
void wait(lab::Lab &l, double seconds) {
	ok(l, json{ { "do", "wait" }, { "seconds", seconds } });
}
// the foot of what it holds up of its rising solids, a share of its condensed height from its floor: its lowest sample
// holding a twentieth of their mean (none held up: 1)
double cloud_foot(const lab::ItemView &v) {
	for (size_t k = 0; k < v.rise_by_height.size(); ++k) {
		if (v.rise_by_height[k] > 0.05f) {
			return static_cast<double>(k) / static_cast<double>(v.rise_by_height.size());
		}
	}
	return v.rise_by_height.empty() && v.suspended > 0.0 ? 0.0 : 1.0;
}

} // namespace

TEST_CASE("float: a fine plastic powder stirred into water rises once the stirrer stops, its cloud's foot at its grains' hindered rise, into a cream under the surface; none rises in a liquid it sinks in (Stage 485)") {
	// 2 g of polyethylene powder, grains some 100 um (4 million of them), in 200 g of water: lighter than the water by
	// some 48 kg/m^3, they rise at Stokes's 0.26 mm/s alone
	auto l = open(beaker_bench(R"(, "polyethylene": {"g": 2, "particles": 4000000})"));
	const lab::ItemView set = item(*l, "beaker");
	MESSAGE("set out: held up " << set.suspended << ", its cream " << set.cream_ml << " mL");
	CHECK(set.suspended == 0.0); // (as a bench sets them out: all in its cream)
	CHECK(set.cream_ml > 2.0);
	ok(*l, json{ { "do", "stir" }, { "vessel", "beaker" }, { "on", true } });
	wait(*l, 30);
	const lab::ItemView stirred = item(*l, "beaker");
	MESSAGE("stirred: held up " << stirred.suspended);
	CHECK(stirred.suspended > 0.9);
	ok(*l, json{ { "do", "stir" }, { "vessel", "beaker" }, { "on", false } });
	wait(*l, 20); // (its swirl dies down)
	const double bulk_ml = item(*l, "beaker").condensed_ml;
	double foot_was = cloud_foot(item(*l, "beaker"));
	const double t0 = 20.0;
	double foot_50 = 0.0, foot_140 = 0.0;
	for (int k = 1; k <= 40; ++k) {
		wait(*l, 15);
		const lab::ItemView v = item(*l, "beaker");
		const double foot = cloud_foot(v);
		if (k <= 4 || k % 8 == 0) {
			MESSAGE((t0 + 15 * k) << " s: held up " << v.suspended << ", its cloud's foot at " << foot << " of its depth, its cream " << v.cream_ml << " mL");
		}
		CHECK(foot >= foot_was - 1e-9); // (it rises, never sinks)
		foot_was = foot;
		foot_50 = k == 2 ? foot : foot_50;
		foot_140 = k == 8 ? foot : foot_140;
	}
	// its foot rose through the beaker's body (ISO 3819's 250 mL: 70 mm across, 1.1 mm walls, 36.1 cm2 inside) at the
	// grains' speed, hindered at their share (1 % of the liquid: (1 - 0.01)^4.65 of Ferguson and Church's 0.253 mm/s):
	// 0.241 mm/s
	const double speed = (foot_140 - foot_50) * bulk_ml / 36.1 * 10.0 / 90.0;
	MESSAGE("from 50 s to 140 s its foot rose at " << speed << " mm/s");
	CHECK(speed == doctest::Approx(0.241).epsilon(0.1));
	const lab::ItemView end = item(*l, "beaker");
	CHECK(end.suspended < 0.01);
	CHECK(end.cream_ml > 2.0);
	// polystyrene's powder sinks in water: none of it rises
	auto s = open(beaker_bench(R"(, "polystyrene": {"g": 2, "particles": 4000000})"));
	ok(*s, json{ { "do", "stir" }, { "vessel", "beaker" }, { "on", true } });
	wait(*s, 30);
	CHECK(item(*s, "beaker").rise_by_height.empty());
	CHECK(item(*s, "beaker").cream_ml == 0.0);
}

namespace {

// a 250 mL beaker of 100 g of water over 100 g of a 20 % sodium chloride solution (1.148 g/cm3), the water's layer
// with `top` more and the solution's with `bottom` more
std::string layered_bench(const std::string &top, const std::string &bottom) {
	return R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "beaker", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [10, 7],
		"layers": [{"water": {"g": 100})" + top + R"(}, {"water": {"g": 80}, "sodium_chloride_aq": {"mol": 0.34222})" + bottom + "}]}]}";
}

} // namespace

TEST_CASE("float: in water over a salt solution a powder rests at its band: polystyrene's bed on the interface, PET's on the floor, polypropylene's cream under the surface (Stage 485)") {
	const auto steps = [](lab::Lab &l) { wait(l, 1); };
	// the salt solution's own bulk: 100 g at 1.148 g/cm3, some 87 mL
	auto ps = open(layered_bench(R"(, "polystyrene": {"g": 1, "particles": 2000000})", ""));
	steps(*ps);
	const lab::ItemView a = item(*ps, "beaker");
	// (the solution's share of the liquid: 87 mL of 188; the interface a little blurred by then, polystyrene resting where
	// the liquid is as dense as it)
	MESSAGE("polystyrene: its bed's foot at " << a.bed_base << " of its bulk, held up " << a.suspended);
	CHECK(a.bed_base > 0.40);
	CHECK(a.bed_base < 0.48);
	CHECK(a.suspended == 0.0);
	CHECK(a.cream_ml == 0.0);
	auto pet = open(layered_bench(R"(, "pet": {"g": 1, "particles": 2000000})", ""));
	steps(*pet);
	const lab::ItemView b = item(*pet, "beaker");
	MESSAGE("PET: its bed's foot at " << b.bed_base);
	CHECK(b.bed_base == 0.0);
	auto pp = open(layered_bench("", R"(, "polypropylene": {"g": 1, "particles": 2000000})"));
	steps(*pp);
	const lab::ItemView c = item(*pp, "beaker");
	MESSAGE("polypropylene: its cream " << c.cream_ml << " mL, its top at " << c.cream_top << " of its bulk");
	CHECK(c.cream_ml > 1.0);
	CHECK(c.cream_top == doctest::Approx(1.0));
	// (each one's mark, where it rests: polystyrene on the solution, some 87 mL up; PET on the floor; polypropylene at
	// the surface)
	const auto rests = [](const lab::ItemView &v, const std::string &id) {
		for (const lab::SubstanceView &s : v.contents) {
			if (s.species == id) {
				return s.rests_ml;
			}
		}
		return -2.0;
	};
	MESSAGE("rest at: polystyrene " << rests(a, "polystyrene") << " mL, PET " << rests(b, "pet") << " mL, polypropylene " << rests(c, "polypropylene") << " mL of " << c.condensed_ml);
	CHECK(rests(a, "polystyrene") > 80.0);
	CHECK(rests(a, "polystyrene") < 95.0);
	CHECK(rests(b, "pet") == 0.0);
	CHECK(rests(c, "polypropylene") == doctest::Approx(c.condensed_ml).epsilon(0.02));
}

TEST_CASE("float: a pipette's tip under the surface of a creamed powder draws its cream, at the foot only water (Stage 485)") {
	// polyethylene's powder in its cream under the surface, as a bench sets it out (draw by height, Stage 474: a rising
	// set's bed at the top of its region)
	const std::string bench = R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "pipette", "kind": "vessel", "glassware": "pipette", "volume_ml": 5, "wall": "glass", "wall_g": 10, "at": [4, 0]},
		{"id": "beaker", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [26, 22], "contents": {"water": {"g": 200}, "polyethylene": {"g": 2, "particles": 4000000}}}]})";
	const auto held = [](const lab::ItemView &v, const std::string &id) {
		double m = 0.0;
		for (const lab::SubstanceView &s : v.contents) {
			m += s.species == id ? s.mol : 0.0;
		}
		return m;
	};
	double at_top = 0.0, at_foot = 0.0;
	for (const double at_mm : { 2.0, 1000.0 }) {
		auto l = open(bench);
		REQUIRE(item(*l, "beaker").cream_ml > 2.0);
		const double before = held(item(*l, "beaker"), "polyethylene");
		ok(*l, json{ { "do", "fill" }, { "item", "pipette" }, { "from", "beaker" }, { "at_mm", at_mm } });
		const double drawn = held(item(*l, "pipette"), "polyethylene");
		CHECK(drawn + held(item(*l, "beaker"), "polyethylene") == doctest::Approx(before).epsilon(1e-9));
		(at_mm > 100.0 ? at_top : at_foot) = drawn / before;
	}
	MESSAGE("drawn of its polyethylene: at the top " << at_top << ", at the foot " << at_foot);
	CHECK(at_foot == 0.0);
	CHECK(at_top > 0.99); // (its cream some 4 mL: a 5 mL draw from the top takes it whole)
}

TEST_CASE("float: a pile floats clear only where the liquid fills the pores of what it sinks: with less it stands on the floor, its underside coming down to it without a jump (Stage 485)") {
	// 110 g of crushed ice (2,000 pieces) and water at 0 C: it displaces its own weight, 110 mL, its pores among that at half
	// packing as much again: in a trace of meltwater, 10 g and 100 g it stands on the floor; in 120 g and more it floats
	const auto ice = [](double water) {
		const json contents = water > 0.0 ? json{ { "ice", { { "g", 110 }, { "particles", 2000 } } }, { "water", { { "g", water } } } } : json{ { "ice", { { "g", 110 }, { "particles", 2000 } } } };
		auto l = open(json{ { "format", "chem-bench/2" }, { "grid", { 28, 15 } }, { "room", { { "celsius", 0 }, { "air_mol", 1000 } } }, { "items", { { { "id", "beaker" }, { "kind", "vessel" }, { "glassware", "beaker" }, { "volume_ml", 1000 }, { "wall", "glass" }, { "wall_g", 80 }, { "celsius", 0 }, { "at", { 12, 4 } }, { "contents", contents } } } } }.dump());
		ok(*l, json{ { "do", "wait" }, { "seconds", 1 } });
		return item(*l, "beaker");
	};
	for (const double water : { 0.0, 10.0, 60.0, 100.0 }) {
		const lab::ItemView v = ice(water);
		CAPTURE(water);
		CHECK(v.slabs.empty());
		CHECK(v.off_ml == 0.0);
		for (const lab::SubstanceView &s : v.contents) {
			if (s.species == "ice" && !s.wall) { // (Stage 441: not the frost on its glass)
				CHECK(s.rests_ml == 0.0);
			}
		}
	}
	for (const double water : { 120.0, 200.0, 400.0 }) {
		const lab::ItemView v = ice(water);
		CAPTURE(water);
		REQUIRE(v.slabs.size() == 1);
		CHECK(v.off_ml > 100.0);
		// its underside: where the rule lets it go it is a little over the floor, higher with more water
		MESSAGE(water << " g: its pile from " << v.slabs[0].from_ml << " to " << v.slabs[0].to_ml << " mL");
		CHECK(v.slabs[0].from_ml < v.slabs[0].to_ml);
	}
}

TEST_CASE("float: a powder over a denser liquid too thin to bear it stands on the floor; over a deeper one it is a band (Stage 485)") {
	// 4 g of nylon 6,6 in water over 20 % salt water: it displaces of the brine (1.135 - 1) / (1.148 - 1) of its volume
	const auto band = [](double brine_g) {
		auto l = open(json{ { "format", "chem-bench/2" }, { "grid", { 28, 15 } }, { "room", { { "celsius", 20 }, { "air_mol", 1000 } } }, { "items", { { { "id", "cylinder" }, { "kind", "vessel" }, { "glassware", "measuring_cylinder" }, { "volume_ml", 100 }, { "wall", "glass" }, { "wall_g", 120 }, { "at", { 12, 4 } },
			{ "layers", { { { "water", { { "g", 40 } } }, { "nylon_66", { { "g", 4 }, { "particles", 6700 } } } }, { { "water", { { "g", 0.8 * brine_g } } }, { "sodium_chloride_aq", { { "mol", 0.2 * brine_g / 58.44 } } } } } } } } } }.dump());
		ok(*l, json{ { "do", "wait" }, { "seconds", 30 } });
		return item(*l, "cylinder");
	};
	const lab::ItemView thin = band(2.0), deep = band(30.0);
	CHECK(thin.off_ml == 0.0);
	CHECK(deep.off_ml == doctest::Approx(4.0 / density_of("nylon_66")).epsilon(0.02));
}

TEST_CASE("float: what floats stands over its liquid by the share of it that is lighter than what it displaces, and lifts off where it stood (Stage 645)") {
	// 110 g of crushed ice and water at 0 C (as Stage 485's): floating, its solids are under the surface by their density
	// over the water's (0.917 / 1.000: Archimedes), the rest over it; at the depth that first bears it, it is on the floor
	const auto ice = [](double water) {
		auto l = open(json{ { "format", "chem-bench/2" }, { "grid", { 28, 15 } }, { "room", { { "celsius", 0 }, { "air_mol", 1000 } } }, { "items", { { { "id", "beaker" }, { "kind", "vessel" }, { "glassware", "beaker" }, { "volume_ml", 1000 }, { "wall", "glass" }, { "wall_g", 80 }, { "celsius", 0 }, { "at", { 12, 4 } }, { "contents", json{ { "ice", { { "g", 110 }, { "particles", 2000 } } }, { "water", { { "g", water } } } } } } } } }.dump());
		ok(*l, json{ { "do", "wait" }, { "seconds", 1 } });
		return item(*l, "beaker");
	};
	const double under = density_of("ice") / 0.99984; // (water's at 0 C, g/mL)
	for (const double water : { 120.0, 200.0, 400.0 }) {
		const lab::ItemView v = ice(water);
		CAPTURE(water);
		REQUIRE(v.slabs.size() == 1);
		MESSAGE(water << " g: from " << v.slabs[0].from_ml << " to " << v.slabs[0].to_ml << " mL, over its surface " << v.over_ml << " mL of " << v.off_ml);
		CHECK(v.over_ml == doctest::Approx((1.0 - under) * v.off_ml).epsilon(0.02));
	}
	// across the depth that first bears it, a gram of water at a time: its underside leaves the floor from the floor
	double first = -1.0;
	for (double water = 100.0; water <= 125.0 && first < 0.0; water += 1.0) {
		const lab::ItemView v = ice(water);
		if (!v.slabs.empty()) {
			first = v.slabs[0].from_ml;
			MESSAGE("it floats first in " << water << " g, its underside " << first << " mL up");
		}
	}
	REQUIRE(first >= 0.0);
	CHECK(first < 2.0); // (within a gram's step of the floor)
}

TEST_CASE("float: what comes off its floor rises to where it floats over its rise time, a picture showing no more of it than a pixel's move (Stage 650)") {
	// 110 g of crushed ice in 100 g of water at 0 C stands on its floor (Stage 645: too shallow to bear it); 300 g more
	// poured in bears it, and it comes off its floor at once for every reading. The picture shows it rising: from its
	// floor's strata as they lay to where it floats, by the clock, but no more of it between two pictures than SM1's reach
	// (a pixel) over the depth it rises through at the bench's fit (Item::Lift)
	const auto bench = [] {
		return open(json{ { "format", "chem-bench/2" }, { "grid", { 28, 15 } }, { "room", { { "celsius", 0 }, { "air_mol", 1000 } } },
			{ "items", { { { "id", "beaker" }, { "kind", "vessel" }, { "glassware", "beaker" }, { "volume_ml", 1000 }, { "wall", "glass" }, { "wall_g", 80 }, { "celsius", 0 }, { "at", { 12, 4 } },
								 { "contents", json{ { "ice", { { "g", 110 }, { "particles", 2000 } } }, { "water", { { "g", 100 } } } } } },
					{ { "id", "jug" }, { "kind", "vessel" }, { "glassware", "beaker" }, { "volume_ml", 1000 }, { "wall", "glass" }, { "wall_g", 80 }, { "celsius", 0 }, { "at", { 4, 4 } },
						{ "contents", json{ { "water", { { "g", 300 } } } } } } } } }
						.dump());
	};
	const auto solids = [](const lab::ItemView &v) { return v.sediment_ml() + v.off_ml; };
	auto l = bench();
	ok(*l, json{ { "do", "wait" }, { "seconds", 1 } });
	const lab::ItemView on = item(*l, "beaker");
	REQUIRE(on.off_ml == 0.0);
	const double all = solids(on);
	MESSAGE("on its floor: " << on.sediment_ml() << " mL");
	ok(*l, json{ { "do", "pour" }, { "from", "jug" }, { "to", "beaker" }, { "all", true } });
	// every picture after: a little more of it where it floats, its floor's the rest, none of it lost or doubled
	std::vector<double> shown{ item(*l, "beaker").off_ml };
	for (int k = 0; k < 400 && shown.back() < 0.999 * solids(item(*l, "beaker")); ++k) {
		ok(*l, json{ { "do", "wait" }, { "seconds", 0.05 } });
		const lab::ItemView v = item(*l, "beaker");
		CHECK(solids(v) == doctest::Approx(all).epsilon(0.03));
		shown.push_back(v.off_ml);
	}
	const lab::ItemView up = item(*l, "beaker");
	MESSAGE("risen over " << shown.size() << " pictures to " << up.off_ml << " mL where it floats, " << up.sediment_ml() << " mL on its floor");
	CHECK(shown.front() < 0.05 * up.off_ml);
	CHECK(up.off_ml > 0.9 * all);
	CHECK(shown.size() > 20); // (none of it at once)
	CHECK(shown.size() < 400); // (and it gets there)
	double most = 0.0;
	for (size_t k = 1; k < shown.size(); ++k) {
		CHECK(shown[k] >= shown[k - 1] - 1e-9);
		most = std::max(most, shown[k] - shown[k - 1]);
	}
	CHECK(most < 0.1 * up.off_ml);
	// (Stage 1208) what it leaves on its floor and what it heaps where it floats are each drawn as high as the cube root of their
	// bulk: neither moves at once at its end, no more than a tenth of its whole height a picture (by the clock's share, the
	// last of it on its floor, a 27th, went in one picture: a third of the floor's heap; freezing_point 11)
	std::vector<double> floor_ml{ all - shown.front() };
	for (size_t k = 1; k < shown.size(); ++k) {
		floor_ml.push_back(std::max(all - shown[k], 0.0));
	}
	double floor_most = 0.0, float_most = 0.0;
	for (size_t k = 1; k < shown.size(); ++k) {
		floor_most = std::max(floor_most, std::fabs(std::cbrt(floor_ml[k]) - std::cbrt(floor_ml[k - 1])));
		float_most = std::max(float_most, std::fabs(std::cbrt(std::max(shown[k], 0.0)) - std::cbrt(std::max(shown[k - 1], 0.0))));
	}
	MESSAGE("of a heap's height (its bulk's cube root) a picture at most: on its floor " << floor_most / std::cbrt(all) << ", where it floats " << float_most / std::cbrt(up.off_ml));
	CHECK(floor_most < 0.1 * std::cbrt(all));
	CHECK(float_most < 0.1 * std::cbrt(up.off_ml));
	// one long run is one picture: it shows no more of the rise than a short one
	auto m = bench();
	ok(*m, json{ { "do", "wait" }, { "seconds", 1 } });
	ok(*m, json{ { "do", "pour" }, { "from", "jug" }, { "to", "beaker" }, { "all", true } });
	ok(*m, json{ { "do", "wait" }, { "seconds", 30 } });
	CHECK(item(*m, "beaker").off_ml < 0.1 * up.off_ml);
	// (Stage 1208) a look that is no picture draws nothing on: a guided wait's checks, one a lab's second at a frame's many
	// (freezing_point 11: 37 of them a frame showed half the rise in one)
	auto g = bench();
	ok(*g, json{ { "do", "wait" }, { "seconds", 1 } });
	ok(*g, json{ { "do", "pour" }, { "from", "jug" }, { "to", "beaker" }, { "all", true } });
	for (int k = 0; k < 40; ++k) {
		ok(*g, json{ { "do", "wait" }, { "seconds", 0.05 } });
		(void)g->glance();
	}
	const auto glanced = [](const lab::LabView &v) {
		for (const lab::ItemView &i : v.items) {
			if (i.id == "beaker") {
				return i.off_ml;
			}
		}
		return -1.0;
	};
	CHECK(glanced(g->glance()) < 0.1 * up.off_ml);
	CHECK(item(*g, "beaker").off_ml < 0.1 * up.off_ml); // (and the picture after it, one picture's share)
}

TEST_CASE("float: a heap leaving its floor moves neither its floor's heap nor the one afloat by more than a pixel a picture, its last part and its first over as many pictures as their height asks (Stage 693)") {
	// contents::heap_passes: each heap's height its free cone's, h = (3 s^2 V / pi)^(1/3); from any share passed, the
	// share that may pass next moves neither by more than `cm`, and some always may
	const double s = lab::contents::REPOSE, bulk = 240.0, cm = 0.1;
	const auto h = [&](double v) { return std::cbrt(3.0 * s * s * std::max(v, 0.0) / 3.14159265358979323846); };
	for (const double from : { 0.0, 1e-6, 0.01, 0.3, 0.5, 0.9, 0.99, 0.999999 }) {
		const double next = lab::contents::heap_passes(bulk, s, from, cm);
		CHECK(next > 0.0);
		CHECK(next <= 1.0 - from + 1e-15);
		CHECK(h((from + next) * bulk) - h(from * bulk) <= cm * (1.0 + 1e-9));
		CHECK(h((1.0 - from) * bulk) - h((1.0 - from - next) * bulk) <= cm * (1.0 + 1e-9));
	}
	CHECK(lab::contents::heap_passes(bulk, 0.0, 0.25, cm) == 0.75); // (level: nothing bounds it here)
	// the lab: 110 g of crushed ice coming off its beaker's floor (Stage 650's bench), each picture's floor heap and the heap
	// afloat read from the view; their free cones' heights at SM1's reach at the bench's fit (28 x 15: 11.75 px a cm)
	auto l = open(json{ { "format", "chem-bench/2" }, { "grid", { 28, 15 } }, { "room", { { "celsius", 0 }, { "air_mol", 1000 } } },
		{ "items", { { { "id", "beaker" }, { "kind", "vessel" }, { "glassware", "beaker" }, { "volume_ml", 1000 }, { "wall", "glass" }, { "wall_g", 80 }, { "celsius", 0 }, { "at", { 12, 4 } },
							 { "contents", json{ { "ice", { { "g", 110 }, { "particles", 2000 } } }, { "water", { { "g", 100 } } } } } },
				{ { "id", "jug" }, { "kind", "vessel" }, { "glassware", "beaker" }, { "volume_ml", 1000 }, { "wall", "glass" }, { "wall_g", 80 }, { "celsius", 0 }, { "at", { 4, 4 } },
					{ "contents", json{ { "water", { { "g", 300 } } } } } } } } }
					.dump());
	ok(*l, json{ { "do", "wait" }, { "seconds", 1 } });
	const double px_cm = 1.0 / lab::glass::fit_px_per_cm(28, 15);
	const auto heights = [&](const lab::ItemView &v) { return std::pair{ h(v.sediment_ml() / lab::contents::PACKING), h(v.off_ml / lab::contents::PACKING) }; };
	ok(*l, json{ { "do", "pour" }, { "from", "jug" }, { "to", "beaker" }, { "all", true } });
	std::vector<std::pair<double, double>> shown{ heights(item(*l, "beaker")) };
	for (int k = 0; k < 600 && item(*l, "beaker").sediment_ml() > 1e-3; ++k) {
		ok(*l, json{ { "do", "wait" }, { "seconds", 0.05 } });
		shown.push_back(heights(item(*l, "beaker")));
	}
	double floor_most = 0.0, afloat_most = 0.0;
	for (size_t k = 1; k < shown.size(); ++k) {
		floor_most = std::max(floor_most, shown[k - 1].first - shown[k].first);
		afloat_most = std::max(afloat_most, shown[k].second - shown[k - 1].second);
	}
	MESSAGE(shown.size() << " pictures; the floor's heap " << shown.front().first << " cm high at first, falling by " << floor_most << " cm a picture at most; the heap afloat rising by "
						 << afloat_most << " cm at most; a pixel " << px_cm << " cm");
	CHECK(item(*l, "beaker").sediment_ml() <= 1e-3); // (it gets there)
	CHECK(shown.front().second <= 1.05 * px_cm); // (the first picture: no heap afloat taller than a pixel)
	CHECK(floor_most <= 1.05 * px_cm); // (within the view's own rounding of what it shows)
	CHECK(afloat_most <= 1.05 * px_cm);
	CHECK(shown.size() > shown.front().first / px_cm); // (its height in pixels: a picture a pixel at most)
}

TEST_CASE("float: a heap that dissolves away on its floor is drawn going, its height falling by no more than a pixel a picture, and nothing but the picture holds what is drawn of it (Stage 701)") {
	// contents::heap_least: a free cone's least bulk a picture later, its height fallen by no more than `cm`
	const double s = lab::contents::REPOSE, cm = 0.1;
	const auto h = [&](double v) { return std::cbrt(3.0 * s * s * std::max(v, 0.0) / 3.14159265358979323846); };
	for (const double bulk : { 1e-6, 0.01, 0.2, 5.0, 240.0 }) {
		const double least = lab::contents::heap_least(bulk, s, cm);
		CHECK(least >= 0.0);
		CHECK(least < bulk);
		CHECK(h(bulk) - h(least) <= cm * (1.0 + 1e-9));
	}
	CHECK(lab::contents::heap_least(0.2, 0.0, cm) == 0.0); // (level: nothing drawn past what is)
	// the lab: 20 g of salt on the floor of 300 g of water at 60 C, dissolving; each picture's floor heap, as drawn, at the
	// bench's fit (what melts is drawn by the same rule: heating_curve's last ice, walked)
	auto l = open(json{ { "format", "chem-bench/2" }, { "grid", { 28, 15 } }, { "room", { { "celsius", 20 }, { "air_mol", 1000 } } },
		{ "items", { { { "id", "beaker" }, { "kind", "vessel" }, { "glassware", "beaker" }, { "volume_ml", 1000 }, { "wall", "glass" }, { "wall_g", 80 }, { "celsius", 60 }, { "at", { 12, 4 } },
				{ "contents", json{ { "water", { { "g", 300 } } }, { "sodium_chloride", { { "g", 20 }, { "particles", 100000 } } } } } } } } }
					.dump());
	const double px_cm = 1.0 / lab::glass::fit_px_per_cm(28, 15);
	const auto drawn = [&](const lab::ItemView &v) { return h((v.sediment_ml() + v.going_ml) / lab::contents::PACKING); };
	const auto ice_g = [&](const lab::ItemView &v) { // (its solid's grams, as conditions read them)
		double g = 0.0;
		for (const lab::SubstanceView &x : v.contents) {
			g += x.phase == 's' && !x.wall ? x.g : 0.0;
		}
		return g;
	};
	ok(*l, json{ { "do", "wait" }, { "seconds", 0.05 } });
	std::vector<double> shown{ drawn(item(*l, "beaker")) };
	bool went = false, held_apart = true;
	for (int k = 0; k < 12000 && (ice_g(item(*l, "beaker")) > 0.0 || item(*l, "beaker").going_ml > 0.0); ++k) {
		ok(*l, json{ { "do", "wait" }, { "seconds", 1 } }); // (a picture a second: the heap falls faster than a pixel between two)
		const lab::ItemView v = item(*l, "beaker");
		shown.push_back(drawn(v));
		went = went || (v.going_ml > 0.0 && ice_g(v) == 0.0);
		held_apart = held_apart && (v.going_ml == 0.0 || v.going.empty() || ice_g(v) == 0.0 || v.sediment_ml() > 0.0); // (what goes is no part of its contents)
	}
	double most = 0.0;
	for (size_t k = 1; k < shown.size(); ++k) {
		most = std::max(most, shown[k - 1] - shown[k]);
	}
	MESSAGE(shown.size() << " pictures; the heap " << shown.front() << " cm high at first, falling by " << most << " cm a picture at most; a pixel " << px_cm << " cm");
	CHECK(ice_g(item(*l, "beaker")) == 0.0); // (it dissolves)
	CHECK(item(*l, "beaker").going_ml == 0.0); // (and is drawn gone in the end)
	CHECK(went); // (drawn going past its last ice: the rule acted)
	CHECK(held_apart);
	CHECK(most <= 1.05 * px_cm);
}
