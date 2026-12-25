// A solution measured in mL is the whole solution, what is dissolved in it too (Stage 1468,
// docs/TDD_1468_SOLUTION_VOLUME.md)
#include <doctest/doctest.h>

#include "lab/conditions.hpp"
#include "lab/lab.hpp"

#include <cmath>
#include <memory>
#include <string>

namespace {

// brine of 26 % salt by weight: 26.58 g of water and 0.15975 mol (9.336 g) of salt, 35.92 g. The CRC Handbook's density
// of 26 % sodium chloride at 20 C is 1.1972 g/mL (Concentrative Properties of Aqueous Solutions): 30.00 mL
const char *const BRINE = R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000}, "items": [
	{"id": "brine", "kind": "vessel", "glassware": "beaker", "volume_ml": 50, "wall": "glass", "wall_g": 30, "at": [14, 23],
		"contents": {"water": {"g": 26.58}, "sodium_chloride_aq": {"mol": 0.15975}}},
	{"id": "empty", "kind": "vessel", "glassware": "beaker", "volume_ml": 50, "wall": "glass", "wall_g": 30, "at": [40, 23]}]})";

const lab::ItemView &item(const lab::LabView &v, const std::string &id) {
	for (const lab::ItemView &i : v.items) {
		if (i.id == id) {
			return i;
		}
	}
	FAIL("no item " << id);
	return v.items.front();
}

double held_g(const lab::ItemView &i) {
	return lab::grams(i, "water") + lab::grams(i, "sodium_ion") + lab::grams(i, "chloride_ion");
}

} // namespace

TEST_CASE("pour so many mL of a brine and so many mL of brine go over, by weight its own density's (Stage 1468)") {
	// "pour 10 ml" of the 26 % brine: 10 mL of it weigh 11.97 g (1.1972 g/mL). The lab measured a liquid's volume as its
	// water's alone, so 10 mL of water went with the salt it held: 13.49 g, 11.3 mL of brine. Held to 1 % (the kernel's
	// own density of the brine against the CRC's, and the pour's last drop)
	std::string why;
	auto l = lab::Lab::open(BRINE, why);
	REQUIRE_MESSAGE(l != nullptr, why);
	REQUIRE(held_g(item(l->view(), "brine")) == doctest::Approx(35.916).epsilon(1e-3));
	REQUIRE_MESSAGE(l->command(R"({"do": "pour", "from": "brine", "to": "empty", "ml": 10})", why), why);
	REQUIRE_MESSAGE(l->command(R"({"do": "wait", "seconds": 20})", why), why);
	const lab::LabView v = l->view();
	const double over = held_g(item(v, "empty")), left = held_g(item(v, "brine"));
	MESSAGE("10 mL of 26 % brine asked: " << over << " g went over (11.97 g is 10 mL), " << left << " g stayed");
	CHECK(over == doctest::Approx(11.972).epsilon(0.01));
	CHECK(over + left == doctest::Approx(35.916).epsilon(1e-3));
}

TEST_CASE("a beaker's marks read its solution's level, what is dissolved in it too (Stage 1468)") {
	// five times the brine, 179.6 g, in a 250 mL beaker (its marks every 25 mL): it stands to 150.0 mL, and is drawn so;
	// its marks read 133, the water's own volume. A beaker's marks are true to a twentieth (ISO 3819's 5 %): held to 5 %
	// of 150.0
	std::string why;
	auto l = lab::Lab::open(R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "brine", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100, "at": [23, 23],
			"contents": {"water": {"g": 132.9}, "sodium_chloride_aq": {"mol": 0.79875}}}]})", why);
	REQUIRE_MESSAGE(l != nullptr, why);
	const lab::LabView v = l->view();
	const lab::ItemView &b = item(v, "brine");
	REQUIRE(b.read_ml.has_value());
	MESSAGE("the brine's marks read " << *b.read_ml << " mL; its liquids alone take " << b.liquid_ml << " mL");
	CHECK(*b.read_ml == doctest::Approx(150.0).epsilon(0.05));
}
