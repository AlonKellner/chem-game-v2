// A refractometer and a density meter (GAME_SPEC §13 refractometer, density meter; Stage 474, T-SEP-4;
// docs/TDD_474_COLUMN_READ_BY_HEIGHT.md): a sample drawn into each one's own cell, what each reads of it at its source's
// conditions, and its sample emptied.
#include "lab/instruments.hpp"
#include "lab/lab.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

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
// every species' mol on the bench, by its id (what is made or lost)
std::map<std::string, double> all_mol(const lab::Lab &l) {
	std::map<std::string, double> out;
	for (const lab::ItemView &v : l.view().items) {
		for (const lab::SubstanceView &s : v.contents) {
			if (!s.wall && s.phase != 'g') {
				out[s.species] += s.mol;
			}
		}
	}
	return out;
}
// a bench of the two instruments and a beaker of 100 g of water and `mol` of sodium chloride, at 20 C
std::string bench(double mol, const std::string &readings = "truth") {
	return R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000}, "readings": ")" + readings +
		R"(", "items": [{"id": "refractometer", "kind": "refractometer", "at": [10, 18]}, {"id": "meter", "kind": "density_meter", "at": [16, 20]},
		{"id": "beaker", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [26, 22], "contents": {"water": {"g": 100})" +
		(mol > 0.0 ? R"(, "sodium_chloride_aq": {"mol": )" + std::to_string(mol) + "}" : std::string()) + "}}]}";
}
// the CRC's sodium chloride at 20 C (Stage 460's rows, docs/DATA_SOURCES.md): mass per cent, g/cm3, nD
const std::vector<std::array<double, 3>> CRC_SODIUM{ { 2, 1.0125, 1.3365 }, { 5, 1.0340, 1.3418 }, { 10, 1.0707, 1.3505 }, { 14, 1.1008, 1.3576 } };
double sodium_mol(double w) { // in 100 g of water
	return 100.0 * w / ((100.0 - w) * 58.443);
}

} // namespace

TEST_CASE("measured: an Abbe refractometer reads water 1.3330 at 20 C (Daimon and Masumura's 1.333349 over Ciddor's air), and sodium chloride solutions as the CRC measured them at 20 C, within the index's model (Stage 474)") {
	// the air: Ciddor's standard air at 20 C and 101325 Pa, at the D line, (n - 1) 2.72e-4
	const lab::instruments::Refractometer r = lab::instruments::refractometer();
	CHECK(lab::instruments::air_index(r, 293.15, 101325.0) - 1.0 == doctest::Approx(2.7242e-4).epsilon(1e-3));
	auto l = open(bench(0.0));
	ok(*l, json{ { "do", "sample" }, { "refractometer", "refractometer" }, { "from", "beaker" } });
	const lab::ItemView water = item(*l, "refractometer");
	REQUIRE(water.sample.nd);
	MESSAGE("water reads " << *water.sample.nd << " (" << water.sample.ml << " mL on its prism)");
	CHECK(water.sample.ml == doctest::Approx(0.15).epsilon(0.02));
	CHECK(std::fabs(*water.sample.nd - 1.3330) < 1.5e-4); // (IAPWS's 1.33299 against air: its accuracy)
	for (const auto &[w, rho, n] : CRC_SODIUM) {
		auto s = open(bench(sodium_mol(w)));
		ok(*s, json{ { "do", "sample" }, { "refractometer", "refractometer" }, { "from", "beaker" } });
		const lab::ItemView v = item(*s, "refractometer");
		REQUIRE(v.sample.nd);
		MESSAGE(w << " %: reads " << *v.sample.nd << ", the CRC " << n);
		CHECK(std::fabs(*v.sample.nd - n) < 5.0e-4); // (Stage 460's model at the lab's volumes: the CRC to 5e-4)
	}
}

TEST_CASE("measured: a density meter reads water 0.9982 at 20 C (Tanaka et al. 2001: 0.998207) and sodium chloride solutions as the CRC measured them at 20 C, within its accuracy (Stage 474)") {
	auto l = open(bench(0.0));
	ok(*l, json{ { "do", "sample" }, { "density_meter", "meter" }, { "from", "beaker" } });
	const lab::ItemView water = item(*l, "meter");
	REQUIRE(water.sample.g_cm3);
	REQUIRE(water.sample.celsius);
	MESSAGE("water reads " << *water.sample.g_cm3 << " g/cm3 at " << *water.sample.celsius << " C");
	CHECK(water.sample.ml == doctest::Approx(2.0).epsilon(1e-6));
	CHECK(std::fabs(*water.sample.g_cm3 - 0.998207) < 1.0e-3);
	CHECK(*water.sample.celsius == doctest::Approx(20.0).epsilon(0.01));
	for (const auto &[w, rho, n] : CRC_SODIUM) {
		auto s = open(bench(sodium_mol(w)));
		ok(*s, json{ { "do", "sample" }, { "density_meter", "meter" }, { "from", "beaker" } });
		const lab::ItemView v = item(*s, "meter");
		REQUIRE(v.sample.g_cm3);
		MESSAGE(w << " %: reads " << *v.sample.g_cm3 << ", the CRC " << rho);
		CHECK(std::fabs(*v.sample.g_cm3 - rho) < 1.0e-3);
	}
}

TEST_CASE("lab: a sample into a refractometer and a density meter and out again: drops on drops mix, a second pump pushes the first out onto the tray, nothing made or lost; read by instruments, to their steps (Stage 474)") {
	auto l = open(bench(sodium_mol(10), "instruments"));
	const auto before = all_mol(*l);
	ok(*l, json{ { "do", "sample" }, { "refractometer", "refractometer" }, { "from", "beaker" } });
	ok(*l, json{ { "do", "sample" }, { "refractometer", "refractometer" }, { "from", "beaker" } });
	CHECK(item(*l, "refractometer").sample.ml == doctest::Approx(0.30).epsilon(0.02));
	const std::optional<double> nd = item(*l, "refractometer").sample.nd;
	REQUIRE(nd);
	CHECK(std::fabs(*nd * 1e4 - std::round(*nd * 1e4)) < 1e-6); // (to its 1e-4)
	ok(*l, json{ { "do", "sample" }, { "density_meter", "meter" }, { "from", "beaker" } });
	ok(*l, json{ { "do", "sample" }, { "density_meter", "meter" }, { "from", "beaker" } });
	CHECK(item(*l, "meter").sample.ml == doctest::Approx(2.0).epsilon(1e-6)); // (the first pushed out)
	CHECK(item(*l, "tray").condensed_ml == doctest::Approx(2.0).epsilon(0.01)); // (the bench's tray: what lands on it goes on to the floor as a step comes)
	ok(*l, json{ { "do", "empty" }, { "refractometer", "refractometer" } });
	ok(*l, json{ { "do", "empty" }, { "density_meter", "meter" }, { "into", "beaker" } });
	CHECK(item(*l, "refractometer").sample.ml == 0.0);
	CHECK(!item(*l, "refractometer").sample.nd);
	CHECK(item(*l, "meter").sample.ml == 0.0);
	std::string why;
	CHECK(!l->command(json{ { "do", "empty" }, { "density_meter", "meter" } }.dump(), why));
	const auto after = all_mol(*l);
	for (const auto &[species, mol] : before) {
		CAPTURE(species);
		CHECK(after.at(species) == doctest::Approx(mol).epsilon(1e-9));
	}
}
