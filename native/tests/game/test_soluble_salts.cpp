// The soluble salts on the bench (GAME_SPEC §8 "A salt by its solubility", "An acid by its constant", "A substance that stands
// in water whole"; Stage 563, docs/TDD_563_FAMILIES.md): a solution boiled down is dry at its end, a hot one cooled grows its
// crystals, iodine goes into potassium iodide, and a metal's solution is a little acid.
#include "lab/lab.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <cmath>
#include <cstdio>
#include <memory>
#include <string>

namespace {

using nlohmann::json;

std::unique_ptr<lab::Lab> bench(const json &contents, double celsius, int ml, bool burner = false) {
	json items = json::array({ { { "id", "dish" }, { "kind", "vessel" }, { "glassware", "beaker" }, { "volume_ml", ml }, { "wall", "glass" },
			{ "wall_g", ml == 50 ? 30 : 80 }, { "celsius", celsius }, { "at", { 26, 22 } }, { "contents", contents } } });
	if (burner) {
		items.push_back({ { "id", "burner" }, { "kind", "burner" }, { "celsius", 1927 }, { "conductance", 0.05 } });
	}
	const json j = { { "format", "chem-bench/2" }, { "note", "x" }, { "grid", { 56, 30 } }, { "room", { { "celsius", 20 }, { "air_mol", 1000 } } }, { "items", items } };
	std::string why;
	auto out = lab::Lab::open(j.dump(), why);
	REQUIRE_MESSAGE(out != nullptr, why);
	return out;
}
void must(lab::Lab &l, const json &command) {
	std::string why;
	REQUIRE_MESSAGE(l.command(command.dump(), why), why);
}
lab::ItemView dish(const lab::LabView &view) {
	for (const lab::ItemView &i : view.items) {
		if (i.id == "dish") {
			return i;
		}
	}
	FAIL("no dish");
	return {};
}
double mol(const lab::ItemView &item, const std::string &species) {
	double out = 0.0;
	for (const lab::SubstanceView &s : item.contents) {
		out += s.species == species ? s.mol : 0.0;
	}
	return out;
}

} // namespace

TEST_CASE("soluble salts: a solution boiled down on a burner is dry at its end, its salt a solid (Stage 563)") {
	const struct {
		const char *from;
		double g;
	} tried[] = { { "potassium_nitrate_aq", 5 }, { "calcium_chloride_aq", 4 }, { "iron_ii_sulfate_aq", 4 }, { "silver_nitrate_aq", 5 }, { "magnesium_sulfate_aq", 5 }, { "potassium_iodide_aq", 5 }, { "barium_chloride_aq", 5 } };
	for (const auto &t : tried) {
		CAPTURE(t.from);
		const auto l = bench({ { "water", { { "g", 20 } } }, { t.from, { { "g", t.g } } } }, 20, 50, true);
		must(*l, { { "do", "heat" }, { "burner", "burner" }, { "vessel", "dish" } });
		must(*l, { { "do", "valve" }, { "burner", "burner" }, { "to", 0.1 } });
		std::string line;
		for (int k = 0; k < 12; ++k) {
			if (k == 6) {
				must(*l, { { "do", "valve" }, { "burner", "burner" }, { "to", 0.0 } });
			}
			must(*l, { { "do", "wait" }, { "seconds", 240 } });
			const lab::LabView v = l->view();
			char b[96];
			std::snprintf(b, sizeof b, " [%.1f C %.2f mL %.2f mL]", dish(v).celsius, dish(v).liquid_ml, dish(v).solid_ml);
			line += b;
		}
		INFO(line);
		const lab::LabView v = l->view();
		CHECK(dish(v).liquid_ml < 0.05);
		CHECK(dish(v).solid_ml > 1.0);
	}
}

TEST_CASE("soluble salts: a hot potassium nitrate solution, stirred over a crystal, cools down its measured curve (Stage 563)") {
	const auto l = bench({ { "water", { { "g", 100 } } }, { "potassium_nitrate_aq", { { "g", 80 } } }, { "potassium_nitrate", { { "g", 2 }, { "particles", 20000 } } } }, 40, 250);
	must(*l, { { "do", "stir" }, { "vessel", "dish" }, { "on", true } });
	std::string line;
	for (int k = 0; k < 8; ++k) {
		must(*l, { { "do", "wait" }, { "seconds", 1800 } });
		const lab::LabView v = l->view();
		const double molality = mol(dish(v), "nitrate_ion") / (mol(dish(v), "water") * 0.018015);
		char b[96];
		std::snprintf(b, sizeof b, " [%.1f C %.3f mol out, %.3f mol/kg]", dish(v).celsius, mol(dish(v), "potassium_nitrate"), molality);
		line += b;
	}
	INFO(line);
	const lab::LabView v = l->view();
	const double molality = mol(dish(v), "nitrate_ion") / (mol(dish(v), "water") * 0.018015);
	// (docs/DATA_SOURCES.md: 31.6 g in 100 g of water at 20 C, 45.8 at 30: 3.13 and 4.53 mol/kg)
	const double curve = 3.13 + (4.53 - 3.13) * (dish(v).celsius - 20.0) / 10.0;
	CHECK(molality == doctest::Approx(curve).epsilon(0.06));
}

TEST_CASE("soluble salts: a heap stirred in its water dissolves until the water holds what is measured, and cools it (Stage 563)") {
	// the molality at 20 C (docs/DATA_SOURCES.md), and how warm the water is after an hour from 25 C at the most
	const struct {
		const char *solid, *ion;
		double g, at_20, warmest;
	} tried[] = { { "potassium_iodide", "iodide_ion", 200, 8.67, 18.5 }, { "sodium_nitrate", "nitrate_ion", 120, 10.3, 18.0 } };
	for (const auto &t : tried) {
		CAPTURE(t.solid);
		const auto l = bench({ { "water", { { "g", 100 } } }, { t.solid, { { "g", t.g }, { "particles", 50000 } } } }, 25, 1000);
		must(*l, { { "do", "stir" }, { "vessel", "dish" }, { "on", true } });
		for (int k = 0; k < 5; ++k) {
			must(*l, { { "do", "wait" }, { "seconds", 1800 } });
			if (k == 1) {
				CHECK(dish(l->view()).celsius < t.warmest);
			}
		}
		const lab::LabView v = l->view();
		CHECK(mol(dish(v), t.solid) > 0.1);
		CHECK(mol(dish(v), t.ion) / (mol(dish(v), "water") * 0.018015) == doctest::Approx(t.at_20).epsilon(0.03));
	}
}

TEST_CASE("soluble salts: iodine hardly goes into water, and goes into potassium iodide as triiodide within minutes, not at once (Stage 563)") {
	double held[2] = {};
	for (const bool iodide : { false, true }) {
		json contents = { { "water", { { "g", 100 } } }, { "iodine", { { "g", 1.0 }, { "particles", 500 } } } };
		if (iodide) {
			contents["potassium_iodide_aq"] = { { "g", 2.0 } };
		}
		const auto l = bench(contents, 20, 250);
		must(*l, { { "do", "stir" }, { "vessel", "dish" }, { "on", true } });
		std::string line;
		for (int k = 0; k < 8; ++k) {
			must(*l, { { "do", "wait" }, { "seconds", k < 5 ? 30 : 600 } });
			const lab::LabView v = l->view();
			char b[96];
			held[iodide ? 1 : 0] = mol(dish(v), "iodine_aq") + mol(dish(v), "triiodide_ion");
			std::snprintf(b, sizeof b, " [%.3f mmol in, %.3f left]", held[iodide ? 1 : 0] * 1e3, mol(dish(v), "iodine") * 1e3);
			line += b;
		}
		INFO(std::string(iodide ? "iodide" : "water") << line);
		CHECK(mol(dish(l->view()), "iodine") > 0.0); // (not at once, nor all of it)
	}
	CHECK(held[1] > 10.0 * held[0]);
}

TEST_CASE("soluble salts: a metal's sulfate makes water a little acid, the more its ion lets a proton go (Stage 563)") {
	double before = 7.0;
	for (const char *from : { "magnesium_sulfate_aq", "manganese_sulfate_aq", "nickel_sulfate_aq", "iron_ii_sulfate_aq", "zinc_sulfate_aq", "copper_sulfate_aq" }) {
		const auto l = bench({ { "water", { { "g", 100 } } }, { from, { { "mol", 0.01 } } } }, 25, 250);
		must(*l, { { "do", "wait" }, { "seconds", 1 } });
		const lab::LabView v = l->view();
		CAPTURE(from);
		const double ph = dish(v).ph.value_or(99.0);
		CHECK(ph < before);
		CHECK(ph > 4.5);
		before = ph;
	}
}
