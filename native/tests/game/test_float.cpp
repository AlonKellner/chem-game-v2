// Floating and banding (GAME_SPEC §6 A settling suspension, Floating and banding; Stage 485, T-SEP-11;
// docs/TDD_485_FLOATING_AND_BANDING.md): the plastics' data at their sources' conditions.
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
			const bool floats = density_of(PLASTICS[p]) < rho;
			CHECK_MESSAGE(floats == expected[k][p], PLASTICS[p] << " (" << density_of(PLASTICS[p]) << ") in " << std::string(liquids[k].name));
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
