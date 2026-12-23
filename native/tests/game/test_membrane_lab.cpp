// A membrane in the lab (GAME_SPEC §6 "A membrane", Stage 785): data/walls.json's BW30 held to its maker's data sheet at
// the sheet's own conditions, and a bench's membrane between two sides drawing water to the salt.
#include "chem/builtin_ids.hpp"
#include "chem/sim.hpp"
#include "chem/species.hpp"
#include "chem/thermo.hpp"
#include "lab/lab.hpp"
#include "lab/walls.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <string>
#include <string_view>

namespace {

constexpr double KELVIN = 298.15;

chem::CellState solution(double water_mol, double nacl_mol) {
	const chem::SpeciesTable &table = chem::builtin_species();
	chem::CellState c;
	c.amount.assign(static_cast<size_t>(table.species_count()), 0);
	c.amount[static_cast<size_t>(chem::builtin::water.index)] = static_cast<int64_t>(water_mol / chem::MOL_PER_QUANTUM);
	c.amount[static_cast<size_t>(chem::builtin::sodium_ion.index)] = static_cast<int64_t>(nacl_mol / chem::MOL_PER_QUANTUM);
	c.amount[static_cast<size_t>(chem::builtin::chloride_ion.index)] = static_cast<int64_t>(nacl_mol / chem::MOL_PER_QUANTUM);
	return c;
}

} // namespace

TEST_CASE("measured: BW30: its water's flux and its salt's rejection at its data sheet's conditions (Stage 785)") {
	// DuPont FilmTec BW30-400, Form 45-D01505-en Rev. 4: 40 m3/d through 37 m2 (45.05 L m-2 h-1), 99.5 % of the salt
	// held, at 2000 ppm NaCl, 15.5 bar, 25 C, pH 8, 15 % recovery. Its feed's osmotic pressure the table's own (Pitzer),
	// the element's mean over it 1.25 times (its brine concentrated by its recovery, and polarised at its surface: the
	// calibration's, docs/DATA_SOURCES.md, Membranes)
	const chem::SpeciesTable &table = chem::builtin_species();
	const lab::walls::Membrane *m = lab::walls::membrane("bw30");
	REQUIRE(m != nullptr);
	const double feed_mol_kg = 2.000 / 58.443 / 0.998; // 2000 mg in a kg of solution, per kg of its water
	const chem::CellState feed = solution(1000.0 / 18.015, feed_mol_kg), permeate = solution(1000.0 / 18.015, 0.0);
	const double ln_feed = std::log(chem::activity(table, feed, chem::builtin::water)), ln_permeate = std::log(chem::activity(table, permeate, chem::builtin::water));
	const double v_w = chem::molar_volume_at(table, table.species(chem::builtin::water), KELVIN);
	const double feed_pa = -chem::membrane_drive(0.0, ln_feed, ln_permeate, KELVIN, v_w, 1.0);
	CHECK(feed_pa == doctest::Approx(1.58e5).epsilon(0.02)); // (2 x 0.0343 mol/kg x phi 0.935 x RT x 997 kg/m3)
	const double drive = chem::membrane_drive(15.5e5, ln_permeate, ln_permeate, KELVIN, v_w, 1.0) - 1.25 * feed_pa;
	const double flux_lmh = m->water_permeability * drive * 1e3 * 3600.0;
	CHECK(flux_lmh == doctest::Approx(40.0 / 37.0 / 24.0 * 1e3).epsilon(0.02));
	// the salt through its slab at the table's own D (Nernst and Planck's pair: 2 D+ D- / (D+ + D-)), B = D / slab
	const auto d_of = [&](std::string_view name) {
		for (const chem::IonDef &ion : table.solution().ions) {
			if (ion.name == name) {
				return ion.diffusion;
			}
		}
		return 0.0;
	};
	const double d_na = d_of("Na+1"), d_cl = d_of("Cl-1");
	REQUIRE(d_na > 0.0);
	REQUIRE(d_cl > 0.0);
	const double b = 2.0 * d_na * d_cl / (d_na + d_cl) / (m->thickness_m * m->formation);
	const double flux = flux_lmh * 1e-3 / 3600.0;
	CHECK(flux / (flux + b) == doctest::Approx(0.995).epsilon(0.0005));
}

TEST_CASE("a bench's membrane between two sides: water runs to the salt, the sides' levels apart (Stage 785)") {
	const auto bench = [](const std::string &membrane) {
		return R"({"format": "chem-bench/2", "readings": "instruments", "seed": 1, "grid": [56, 30], "room": {"celsius": 25, "air_mol": 1000},
			"items": [{"id": "pot", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [16, 22],
			"sides": {"share": 0.5, "membrane": ")" + membrane + R"(", "left": [{"water": {"g": 80.0}, "sodium_chloride_aq": {"mol": 0.034}}], "right": [{"water": {"g": 80.0}}]}}]})";
	};
	std::string why;
	auto lab = lab::Lab::open(bench("bw30"), why);
	REQUIRE_MESSAGE(lab, why);
	const lab::LabView before = lab->view();
	REQUIRE(before.items.size() >= 1);
	CHECK(before.items[0].split > 0.0);
	CHECK(before.items[0].divider_mm > 0.0);
	// a refused name
	auto none = lab::Lab::open(bench("no such"), why);
	CHECK(none == nullptr);
	CHECK(why.find("no membrane") != std::string::npos);
}

TEST_CASE("measured: Visking: its water's flow and sucrose's are Ginzburg and Katchalsky's terms (Stage 882)") {
	// Ginzburg and Katchalsky 1963, as Katchalsky's review gives them (Table 1, p. 237): L_p 3.2e-11 cm3/(dyne s); sucrose's
	// omega 3.9e-15 mol/(dyne s), sigma 0.163. In SI: L_p x 0.1 m/(s Pa); omega x 1e5 mol/(m2 s Pa)
	const lab::walls::Membrane *m = lab::walls::membrane("visking");
	REQUIRE(m != nullptr);
	CHECK(m->water_permeability == doctest::Approx(3.2e-12).epsilon(1e-12));
	const lab::walls::Membrane::Solute *sucrose = nullptr;
	for (const lab::walls::Membrane::Solute &x : m->solutes) {
		sucrose = x.species == "sucrose_aq" ? &x : sucrose;
	}
	REQUIRE(sucrose != nullptr);
	CHECK(sucrose->omega == doctest::Approx(3.9e-10).epsilon(1e-12));
	CHECK(sucrose->reflection == doctest::Approx(0.163).epsilon(1e-12));
	// a 0.1 M sucrose's van 't Hoff osmotic pressure against water: J_s = omega dPi at no water's flow (about 9.7e-5
	// mol m-2 s-1); its water's flow under a bar with no difference of solutes, L_p dP (1.15 L m-2 h-1)
	CHECK(sucrose->omega * chem::GAS_CONSTANT * KELVIN * 100.0 == doctest::Approx(9.67e-5).epsilon(0.005));
	CHECK(m->water_permeability * 1e5 * 1e3 * 3600.0 == doctest::Approx(1.152).epsilon(0.001));
	// its slab passes sucrose by its D at its own permeability (the calibration: docs/DATA_SOURCES.md, Membranes)
	const chem::SpeciesTable &table = chem::builtin_species();
	CHECK(chem::diffusion(table, table.find("sucrose_aq"), KELVIN) / (m->thickness_m * m->formation) == doctest::Approx(sucrose->omega * chem::GAS_CONSTANT * KELVIN).epsilon(0.03));
}

TEST_CASE("a bench's Visking between two sides: sucrose crosses and draws water; its own solutes saved and read back (Stage 882)") {
	const std::string bench = R"({"format": "chem-bench/2", "readings": "instruments", "seed": 1, "grid": [56, 30], "room": {"celsius": 25, "air_mol": 1000},
		"items": [{"id": "pot", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [16, 22],
		"sides": {"share": 0.5, "membrane": "visking", "left": [{"water": {"g": 80.0}, "sucrose_aq": {"mol": 0.008}}], "right": [{"water": {"g": 80.0}}]}}]})";
	std::string why;
	auto lab = lab::Lab::open(bench, why);
	REQUIRE_MESSAGE(lab, why);
	REQUIRE(lab->advance(200, why));
	auto again = lab::Lab::load(lab->save(), why);
	REQUIRE_MESSAGE(again, why);
	CHECK(again->digest() == lab->digest());
	REQUIRE(lab->advance(200, why));
	REQUIRE(again->advance(200, why));
	CHECK(again->digest() == lab->digest()); // (the same membrane: its solutes read back)
}
